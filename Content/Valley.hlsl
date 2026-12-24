cbuffer Scene : register(b0) {
 row_major float4x4 vp, lightVP;
 float4 eyeTime, sunlight, rightRay, upRay, forwardRay, frame;
 float4 flares[8],feet,weather,cloudLight,winter;
 float4 tracks[24];
};
Texture2D<float> shadowTex : register(t0);
Texture2D<float4> hdr : register(t1);
Texture2D<float> depthTex : register(t2);
SamplerComparisonState cmp : register(s0);
SamplerState linearClamp : register(s1);
#define time eyeTime.w
#define day sunlight.w
#define sun sunlight.xyz

float hash(float2 p) {
 float3 a=frac(p.xyx*float3(.1031,.103,.0973));
 a+=dot(a,a.yzx+33.33);
 return frac((a.x+a.y)*a.z);
}
float noise(float2 p) {
 float2 i=floor(p),u=frac(p);u=u*u*(3-2*u);
 return lerp(lerp(hash(i),hash(i+float2(1,0)),u.x),lerp(hash(i+float2(0,1)),hash(i+1),u.x),u.y);
}
float fb(float2 p) {
 float2x2 m=float2x2(1.71,1.21,-1.21,1.71);
 float t=.54*noise(p);p=mul(m,p);
 t+=.27*noise(p);p=mul(m,p);
 t+=.13*noise(p);p=mul(m,p);return t+.06*noise(p);
}
float dusk(){return 4*day*(1-day);}
float3 horizon() {
 return lerp(lerp(float3(.049,.082,.188),float3(.63,.824,1.06),day),
             float3(1.36,.472,.216),dusk()*.87);
}
float3 hazeColor() {
 float3 air=lerp(float3(.046,.095,.194),float3(.49,.66,.81),day)*(1-.39*weather.y);
 return lerp(air,lerp(float3(.389,.24,.322),float3(.87,.49,.294),day),dusk()*(1-.77*weather.y));
}
// Sample altitude and moving wisps along the line of sight. Nothing
// accumulates in the immediate foreground where action takes place.
float veil(float3 p,float dist){
 [branch]if(weather.x<=0||dist<5)return 0;
 float3 ray=(p-eyeTime.xyz)/max(.1,dist);
 float span=min(78,dist-5);
 float density=0;
 [unroll]for(int k=0;k<4;k++){
   float3 q=eyeTime.xyz+ray*(5+span*(.125+.25*k));
   float n=noise(q.xz*float2(.097,.061)+float2(-.064,.018)*time);
   density+=.007+(.011+.036*n)*(1-smoothstep(3,19,q.y-5*n));
 }
 return 1-exp(-weather.x*(.25*span*density+max(0,dist-83)*.008));
}
// A staggered second layer hides the cells of the first. Each impact
// expands from one point and dies before crossing its cell boundary.
float dropWave(float2 uv,float speed){
 float2 cell=floor(uv);
 float seed=hash(cell);
 float2 d=frac(uv)-.5+.29*(float2(seed,hash(cell+57.1))-.5);
 float t=frac(time*speed*(.73+.53*hash(cell+6.1))+seed*33.7);
 float r=length(d);
 float x=(r-.314*t)*72;
 float alive=smoothstep(0,.11,t)*(1-t)*smoothstep(seed*.92,seed*.92+.08,weather.y);
 return sin(x)*exp(-.106*x*x)*alive*(.4+.73*hash(cell+.073));
}
float impacts(float2 q,float dist){
 [branch]if(weather.y<.01||dist>19)return 0;
 q+=.038*noise(q*6.8+time*.71);
 return (dropWave(q*1.31,1.54)+dropWave(q*2.29+39.13,1.97))*(1-smoothstep(6,19,dist));
}
float3 sky(float3 r) {
 if(frame.w>1.5){
   float2 xy=r.xz/(max(r.y,-.22)+.45);
   float2 s=xy*76;
   float3 base=lerp(float3(.067,.10,.39),float3(.003,.012,.071),smoothstep(0,.7,r.y));
   float g=fb(xy*.98+float2(.016*time,0));
   float w=r.y-.456+.167*sin(5*r.x+g*4+time*.17)+.071*cos(r.z*14+time*.13);
   float stripe=noise(r.xz*float2(101,83)+time*.13);
   float shimmer=exp(-abs(w)*(w<0?29:5))*(.34+.66*stripe);
   base+=shimmer*lerp(float3(.043,.544,.56),float3(.36,.072,.63),smoothstep(.13,.78,g));
   base+=float3(.087,.047,.19)*smoothstep(.41,.72,g);
   float2 cell=frac(s)-.5;
   base+=pow(hash(floor(s)),33)*saturate(1-length(cell)*5)*float3(2.9,3.56,4.67);
   float moon=distance(r,normalize(float3(-.29,.38,1)));
   base+=float3(.52,.79,1)*(exp(-moon*12)*1.28+2.72*(1-smoothstep(.104,.108,moon)));
   return base;
 }
 float u=saturate(r.y),b=saturate(dot(r,sun));
 float3 zenith=lerp(float3(.005,.013,.061),float3(.028,.204,.58),day);
 zenith=lerp(zenith,float3(.083,.048,.264),dusk()*.88);
 float3 c=lerp(horizon(),zenith,pow(u,.54));
 float3 west=normalize(float3(-.36,.155,.93));
 float ember=distance(r,west);
 c+=dusk()*float3(1.62,.611,.185)*(.037+exp(-5.6*ember)+3.9*(1-smoothstep(.043,.045,ember)));
 float3 disc=lerp(float3(.27,.51,.97),float3(1,.71,.46),day);
 c+=disc*(pow(b,15)*(.07+.44*day)+pow(b,207)*(.21+1.59*day)+smoothstep(.9996,.99992,b)*4)*(1-dusk());
 float2 uv=r.xz/(u+.042)*1.54+float2(time*.009,0);
 float f=fb(uv+fb(uv*2.16)*.58);
 float cloud=smoothstep(.465,.67,f)*smoothstep(.006,.109,u);
 float3 vapour=lerp(float3(.036,.055,.127),lerp(float3(.51,.64,.87),float3(1.49,1.41,1.2),smoothstep(.49,.76,f)),day);
 vapour=lerp(vapour,lerp(float3(1.29,.466,.254),float3(.37,.179,.326),smoothstep(.49,.74,f)),dusk());
 c=lerp(c,vapour,cloud*(.74+.26*day));
 float belt=r.y-.32+.183*sin(4*r.x+1.4*f)+.07*cos(9*r.z);
 c+=(1-day)*(1-day)*float3(.076,.127,.26)*exp(-abs(belt)*8)*f;
 float moon=distance(r,normalize(float3(.274,.264,1)));
 c+=float3(.58,.8,1)*(exp(-moon*14)*.92+3*(1-smoothstep(.039,.041,moon)))*(1-smoothstep(.02,.22,day));
 float2 stars=r.xz/(u+.26)*220;
 c+=step(.996,hash(floor(stars)))*saturate(1-length(frac(stars)-.5)*3)*1.7*(1-day)*saturate(6*u);
 if(weather.x>0||weather.y>0){
   float3 veilColor=hazeColor();
   float cap=fb(uv*.57+float2(-.046*time,.015*time)+.62*f);
   float3 grey=lerp(veilColor*.94,lerp(float3(.006,.018,.048),float3(.034,.08,.17),day),smoothstep(.02,.52,u));
   grey*=.47+.87*smoothstep(.28,.76,cap);
   float glow=pow(saturate(dot(r,normalize(float3(.16,.39,1)))),5);
   grey+=float3(.36,.56,.92)*cloudLight.x*(.14+.86*glow)*smoothstep(.15,.74,cap);
   c=lerp(c,grey,.937*weather.y);
   c=lerp(c,veilColor,weather.x*(1-smoothstep(.0,.48,u))*.83);
 }
 if(winter.x>0){
    float air=fb(r.xz*2.13+float2(.017*time,.061*time));
    float3 frost=lerp(float3(.044,.103,.219),float3(.67,.82,.94),day);
    c=lerp(c,frost,(.17+.23*winter.y)*(1-smoothstep(.01,.68,r.y)));
    float h=r.y-.39-.142*sin(r.x*5.46+air*2.37+time*.11)-.12*sin(r.z*6.3-time*.143);
    float a=atan2(r.z,r.x+.00001);
    float curtains=noise(float2(a*54+time*.57+2.75*air+r.y*2.48,r.y*4+air));
    float g=exp(-abs(h)*(h<0?34:6.4))*(.137+.414*curtains)*(1-smoothstep(.761,.981,r.y));
    c+=(1-day)*(1-day)*g*lerp(float3(.031,.699,.601),float3(.532,.113,.627),smoothstep(.22,.76,air))*smoothstep(.07,.31,r.y);
 }
 if(cloudLight.y>.001){
   float2 k=r.xz/(max(.12,r.y)+.39);
   float3 night=lerp(float3(.097,.141,.321),float3(.016,.021,.113),smoothstep(.02,.69,r.y));
   float glow=fb(k*2.1+float2(time*.034,.13));
   float stripe=abs(r.y-.45-.163*sin(5.14*r.x+glow*3+.153*time));
   float wave=exp(-stripe*8.9)*smoothstep(.12,.67,glow);
   night+=float3(.078,.48,.56)*wave*(.43+cloudLight.z*.76);
   night+=float3(.26,.084,.253)*smoothstep(.34,.75,glow);
   float2 field=k*175;
   night+=step(.991,hash(floor(field)))*saturate(1-length(frac(field)-.5)*3.1)*2.1;
   c=lerp(c,night,cloudLight.y*.95);
 }
 return c;
}
struct Full {float4 p:SV_Position;float2 uv:TEXCOORD0;};
Full screen(uint i:SV_VertexID){
 Full o; o.uv=float2((i<<1)&2,i&2);o.p=float4(o.uv*float2(2,-2)+float2(-1,1),1,1);return o;
}
float4 atmosphere(Full i):SV_Target{
 float2 q=i.uv*float2(2,-2)+float2(-1,1);
 return float4(sky(normalize(forwardRay.xyz+rightRay.xyz*q.x+upRay.xyz*q.y)),1);
}
struct Input {
 float3 p:POSITION;float3 n:NORMAL;float4 c:COLOR;
 float4 a:ROW0;float4 b:ROW1;float4 d:ROW2;float4 dye:TINT;
};
struct Pixel {
 float4 p:SV_Position;float3 wp:WPOS;float3 n:NORMAL;float4 col:COLOR;
 nointerpolation uint id:MAT;
 float2 corner:TEXCOORD0;
};
float3 transform(Input i) {
 float4 v=float4(i.p,1);
 float3 p=float3(dot(i.a,v),dot(i.b,v),dot(i.d,v));
 uint id=round(i.c.w*255);
 if(winter.x>0 && i.dye.a<0 && id==1)p.y-=max(i.p.y,0)*.61;
 if(id==34) {
   float scale=smoothstep(3.5,15,i.p.y);
   p.x+=scale*(.164*sin(time*1.06+p.z*.31)+.079*sin(p.y*3.3+time*1.66));
 }
 if(id==24) {
   float fold=saturate(( .67*cosh(i.p.x*.382)-.67-i.p.y)*2.3);
   p.z+=fold*(.092*sin(i.p.x*3.6+time*3.7)+.061*sin(time*5+i.p.x*2));
 }
 if(id==1||id==2||id==14) {
   float sway=sin(p.x*1.4+p.z*.76+time*2.4)+sin(p.x*.55-p.z*.51+time*1.74);
   if(id!=14)p.x+=sway*(1+weather.y*.62)*(id==1?max(i.p.y,0)*.16:.054);
   if(id==14)p.z+=.055*sin(time*2.2+i.p.x*2)*(4.48-i.p.y);
 }
 return p;
}
// Stable, texel-aligned coordinates. Follow the average wind vector
// from a surface back up to the first roof, bridge or tree canopy.
float3 rainProjection(float3 p){
 float2 drift=winter.x>0?float2(.165,.048):float2(.243,.039);
 float2 anchor=floor((eyeTime.xz+eyeTime.y*drift)*16)/16;
 return float3((p.xz+p.y*drift-anchor)/32,(112-p.y)/160);
}
float4 rainVS(Input i):SV_Position {return float4(rainProjection(transform(i)),1);}
float exposed(float3 p){
 float3 proj=rainProjection(p);
 if(any(abs(proj.xy)>.998))return 1;
 float2 uv=proj.xy*float2(.5,-.5)+.5;
 return depthTex.SampleCmpLevelZero(cmp,uv,proj.z-.0012);
}
float4 shadowVS(Input i):SV_Position {return mul(float4(transform(i),1),lightVP);}
Pixel sceneVS(Input i) {
 Pixel o;
 o.wp=transform(i);
 o.corner=i.p.xy;
 if(round(i.c.w*255)==15){
    float3 pivot=float3(i.a.w,i.b.w,i.d.w);
    o.wp=pivot+normalize(rightRay.xyz)*i.p.x*length(i.a.xyz)+normalize(upRay.xyz)*i.p.y*length(i.b.xyz);
 }
 o.p=mul(float4(o.wp,1),vp);
 o.n=normalize(float3(dot(i.a.xyz,i.n),dot(i.b.xyz,i.n),dot(i.d.xyz,i.n))+1e-7);
 o.id=round(i.c.w*255);
 o.col=float4(i.c.xyz*(o.id==11||o.id==0||o.id==1||o.id==2||o.id==7||o.id==12||o.id==15||o.id==19||o.id==20||o.id==31||o.id==35||o.id==36?i.dye.rgb:1),i.dye.a);
 if(o.id==17||o.id==18)o.col=i.dye;
 if(o.id==25 && winter.x>0){
    float3 size=float3(33,24,33);
    float3 wind=float3(.257+i.c.y*.206,-1.21-.91*i.c.x,.073+i.c.y*.07);
    float wave=time*(1.11+.87*i.c.y)+i.c.z*65;
    float3 travel=i.p*size+time*wind+float3(.357*sin(wave)+.39*sin(time*.73),.126*sin(wave*.91),.366*cos(wave*.671));
    float3 offset=(frac((travel-eyeTime.xyz)/size+.5)-.5)*size;
    float dist=length(offset);
    float width=(.012+.025*i.c.y)*(.73+.044*dist);
    float2 corner=float2(i.n.x,2*i.n.y-1);
    float3 wp=eyeTime.xyz+offset+width*(normalize(rightRay.xyz)*corner.x+normalize(upRay.xyz)*corner.y*1.25);
    float fade=smoothstep(.81,2.27,dist)*(1-smoothstep(8.87,12,dist));
    float density=smoothstep(i.c.b*.91,.09+i.c.b*.91,winter.y);
    o.wp=wp;
    o.p=mul(float4(wp,1),vp);
    o.corner=corner;
    o.col=float4(.83,.936,1,fade*density*(.45+.62*i.c.y)*(.84+.16*cos(wave))*(1-.24*weather.w));
 }
 else if(o.id==25){
    float3 size=float3(32,28,32);
    float3 speed=float3(2.64+i.c.y*.79,-10.4-4.3*i.c.x,.48);
    float3 travel=i.p*size+time*speed;
    float3 offset=(frac((travel-eyeTime.xyz)/size+.5)-.5)*size;
    float dist=length(offset);
    float3 edge=normalize(cross(speed,offset)+.00001);
    float width=clamp(.00074*dist,.0031,.011);
    float3 wp=eyeTime.xyz+offset+edge*width*i.n.x+speed*(.011+.011*i.c.z)*(i.n.y-.5);
    float fade=smoothstep(1.11,3.4,dist)*(1-smoothstep(10,14,dist));
    float density=smoothstep(i.c.b*.91,.09+i.c.b*.91,weather.y);
    o.wp=wp;
    o.p=mul(float4(wp,1),vp);
    o.corner=i.n.xy;
    o.col=float4(.42,.62,.86,fade*density*(.064+.205*i.c.y)*(.64+.36*day)*(1-.31*weather.w));
 }
 return o;
}
float pcf(float3 p,float3 n){
 float3 q=mul(float4(p+n*.023,1),lightVP).xyz;
 float2 uv=q.xy*float2(.5,-.5)+.5;
 float occ=0;
 [unroll]for(int i=-1;i<=1;i+=2)
 [unroll]for(int j=-1;j<=1;j+=2)
 occ+=shadowTex.SampleCmpLevelZero(cmp,uv+float2(i,j)*.65/3072.,q.z-.00023);
 return lerp(1,occ*.25,saturate((.498-max(abs(uv.x-.5),abs(uv.y-.5)))*25));
}
// Mirror the world in the horizontal water plane. Keep shading in world space.
Pixel mirrorVS(Input i,out float plane:SV_ClipDistance0){
 Pixel o=sceneVS(i);
 plane=o.wp.y+.004;
 o.p=mul(float4(o.wp*float3(1,-1,1),1),vp);
 return o;
}
float4 mirrorAtmosphere(Full i):SV_Target {
 float2 q=i.uv*float2(2,-2)+float2(-1,1);
 float3 ray=normalize(forwardRay.xyz+rightRay.xyz*q.x+upRay.xyz*q.y);
 return float4(sky(ray*float3(1,-1,1)),1);
}
float3 cascade(Pixel i){
 float3 p=i.wp;
 float age=i.col.g; // flight time, proportional to square root of drop height
 float2 flow=float2(p.x*1.76,age*5.42-time*2.46);
 float current=fb(flow*float2(.52,1.15));
 float filament=fb(flow*float2(5.72,1.37)+current);
 float core=sin(i.col.r*3.14159);
 float edge=smoothstep(.0,.21,core+filament*.26-.133);
 clip(edge-.018);
 float froth=1-smoothstep(.1,4.9,p.y-(filament-.4)*2.4);
 float ribbon=smoothstep(.31,.72,current*.7+.3*filament);
 float3 body=lerp(float3(.012,.17,.215),float3(.092,.496,.67),.34+.5*ribbon+.16*core);
 float lace=saturate(.18+.97*ribbon+.24*filament-.32*core+.72*froth+.37*pow(1-age,10));
 return lerp(body,float3(1.12,1.56,1.68),lace*lace)*(.129+.786*day);
}
// Directional accumulation with wind-scoured ridges and softer drifts.
float snowLayer(float3 p,float3 n,uint m,float detail){
 if(m==7||m==23||m==29||m==32||m==34||m==35||m==36||m==38||m==39)return 0;
 float slope=n.y;
 if(m==2||m==27||m==40)slope=.43+.7*n.y;
 if(m==1)slope=.63;
 if(m==37)return 1;
 float v=noise(p.xz*.82+p.y*.42)*.44+detail*.29;
 float pack=smoothstep(.39,.96,slope+v-.235);
 if(m==5)pack=max(pack,smoothstep(.13,.52,abs(slope))*.86);
 if(m==6||m==26)pack*=.48;
 if(m==40)pack*=.33;
 return pack;
}
float4 mirrorPS(Pixel i):SV_Target{
 if (i.id==9) return float4(cascade(i),1);
 float3 p=i.wp,n=normalize(i.n);
 float3 albedo=i.col.rgb*i.col.rgb;
 if(winter.x>0 && i.col.a<0)albedo=lerp(albedo,float3(.777,.861,.984),snowLayer(p,n,i.id,.53));
 float diff=saturate(dot(n,sun));
 float3 reflected=albedo*(lerp(float3(.061,.063,.17),float3(.23,.34,.52),day)+
                   lerp(float3(.12,.21,.46),float3(1.15,.91,.67),day)*diff*pcf(p,n));
 if (i.id==7||i.id==23||i.id==29)reflected=albedo*float3(2.82,2.07,1.4);
 if(i.id==32||i.id==35||i.id==36||i.id==38)reflected=albedo*2.26;
 if(i.id==34)reflected=albedo*float3(.881,.646,1.46);
 float fog=smoothstep(31,187,distance(p,eyeTime.xyz*float3(1,-1,1)));
 reflected*=1-.45*weather.y;
 reflected=lerp(reflected,horizon()*.64,fog);
 return float4(lerp(reflected,hazeColor(),veil(p,distance(p,eyeTime.xyz))),1);
}
float3 riverSurface(Pixel i,float3 v){
 float3 p=i.wp;
 float depth=saturate((i.col.r-.497)*2.79);
 float2 q=p.xz;
 float dist=distance(eyeTime.xyz,p);
 float2 pool=q-float2(32,59.35);
 pool.x=sign(pool.x)*max(0,abs(pool.x)-3.54);
 float radius=length(pool);
 float3 tint=lerp(float3(.43,.515,.26),float3(.024,.36,.302),smoothstep(.0,.46,depth));
 tint=lerp(tint,float3(.008,.119,.172),smoothstep(.3,1,depth));
 float2 waves=q*float2(1.84,4.1)+float2(-.36,1.42)*time;
 float a=noise(waves*.47+noise(q*.87+time*.26))-.5;
 float b=noise(waves*float2(.83,1.21)+float2(1.3,-.55)*time)-.5;
 float c=noise(q*float2(7.4,13.1)+time*2.44)-.5;
 float impact=exp(-radius*.47);
 float ripple=sin(radius*5.05-time*5.1+2*a)*impact;
 float2 slope=float2(a+.46*b+.36*c,b+.48*c+.3*a+ripple*.92);
 float drops=impacts(p.xz,dist);
 if(weather.y>0) drops*=exposed(p);
 slope+=float2(.81,-.98)*drops;
 float3 normal=normalize(float3(slope.x*.125,1,slope.y*.156));
 float3 ray=reflect(-v,normal);
 float4 screenPos=mul(float4(p,1),vp);
 float2 uv=screenPos.xy/screenPos.w*float2(.5,-.5)+.5;
 float fade=1-smoothstep(16,59,dist);
 float2 offset=float2(dot(normal.xz,normalize(rightRay.xz)),slope.y*.137);
 offset*=float2(.19,.48)*(.19+.81*fade)*smoothstep(0,.15,depth);
 float3 reflection=hdr.SampleLevel(linearClamp,uv+offset,0).rgb;
 float fresnel=.16+.76*pow(1-saturate(dot(v,normal)),3.3);
 float veins=abs(noise(q*3.37+float2(a,.18*time))+noise(q*1.87+float2(.12*time,b))-.94);
 float shallows=(1-smoothstep(.024,.097,veins))*(1-depth)*fade;
 float sunlit=pcf(p,float3(0,1,0));
 float3 water=tint*(.128+.92*day)*(.47+.53*sunlit)*(1+.72*shallows+.14*b);
 water=lerp(water,reflection*float3(.78,.944,1.01),fresnel);
 float highlight=saturate(dot(ray,sun));
 water+=float3(1,.84,.62)*(pow(highlight,109)*.58+pow(highlight,674)*3.9)*sunlit*day;
 float foamNoise=fb(q*2.04+float2(-.18,time*.81)+a*1.15);
 float arc=depth+.08*a+.055*sin(11*depth-time*1.82+noise(q*.8)*5);
 float shore=1-smoothstep(.026,.101,abs(arc-.093)+.11*(.42-foamNoise));
 float breakers=smoothstep(.61,.94,impact*1.3+foamNoise*.78+ripple*.23);
 float ring=impact*smoothstep(.72,.91,foamNoise+.42*ripple);
 float foam=saturate(.81*shore+breakers+.94*ring);
 water=lerp(water,float3(.73,1.08,1.19)*(.12+.88*day)*(.65+.36*sunlit),foam);
 if(p.x< -30){
    float radial=length(q-float2(-48,55));
    float caustic=pow(saturate(1-5.74*veins),2);
    float streak=pow(saturate(1-abs(sin(radial*3.34-time*1.7+1.5*b))*3.2),2);
    float3 poolColor=lerp(float3(.046,.52,.518),float3(.006,.085,.217),smoothstep(.12,.99,depth));
    water=lerp(poolColor,reflection*float3(.819,1.01,1.27),.31+fresnel*.56);
    water+=float3(.09,.81,1.07)*(.178*caustic+.342*shore+cloudLight.z*.52*streak);
 }
 if(winter.x>0){
    float edge=1-smoothstep(.116,.417,depth+.174*(foamNoise-.39));
    water=lerp(water*float3(.873,.937,1.17),float3(.497,.786,.963)*(.18+.83*day)*(.53+.5*sunlit),edge*.74);
 }
 water*=1-.34*weather.y;
 water+=abs(drops)*float3(.25,.42,.57)*(.43+.57*day);
 return lerp(water,horizon()*.68,smoothstep(50,144,dist));
}
// The sockets and lips are shallow curved geometry fitted to the same facial profile.
// Gaze and expression parameters are independent per character instance.
float4 irisSurface(Pixel i) {
 float side=sign(i.corner.x);
 float2 uv=(float2(abs(i.corner.x),i.corner.y)-float2(.059,.010))/float2(.052,.036);
 float u=uv.x, v=uv.y;
 float lid=saturate(i.col.w);
 float arc=saturate(1-1.38*u*u);
 float edge=.084*u-.16*(1-lid)*arc;
 float upper=edge+lid*(.63*pow(arc,.7)-.025);
 float lower=edge-lid*(.51*pow(arc,.78)+.018);
 float curveBase=.072+.051*(.5+u*.5)+.104*smoothstep(.46,.86,u);
 float wing=saturate((u-.765)*5);
 upper+=wing*.234;
 clip(min(.969-u,u+.865));
 float top=upper+curveBase*(1-wing);
 float bottom=lerp(lower-.029,edge+.225,wing*wing);
 clip(min(v-bottom,top-v));
 float3 ink=float3(.019,.008,.021);
 if(u>.85||v>=upper||v<lower||lid<.09)return float4(ink,1);
 float2 cen=float2(-.053+i.col.x*side,.023+i.col.y);
 float2 p=(uv-cen)*float2(2.452,1.684);
 float r=length(p);
 float3 shade=lerp(float3(.44,.28,.24),float3(.861,.844,.79),smoothstep(0,.28,upper-v));
 float3 iris=i.col.z<.5?float3(.032,.65,.56):
             i.col.z<1.5?float3(1,.411,.035):
             i.col.z<2.5?float3(.028,.426,1):
             i.col.z<3.5?float3(.53,.205,.99):
             i.col.z<4.5?float3(.92,.126,.24):float3(.51,.66,.79);
 float angle=atan2(p.y,p.x+.00001);
 float striations=.065*sin(angle*29+r*4)+.047*sin(angle*51-r*6);
 float3 disc=iris*(.081+.884*smoothstep(.16,.94,-p.y)+striations+.236*smoothstep(-.8,.6,-p.y));
 disc=lerp(disc,ink,.89*smoothstep(.788,.98,r));
 disc=lerp(disc,ink,1-smoothstep(.433,.506,length(p-float2(0,.112))));
 disc+=float3(.053,.067,.124)*(1-smoothstep(.064,.33,upper-v));
 shade=lerp(shade,disc,1-smoothstep(.97,1.032,r));
 float2 q=p*float2(side,1);
 shade+=1.89*(1-smoothstep(.119,.19,length(q-float2(.311,.313))));
 shade+=.87*(1-smoothstep(.055,.104,length(q-float2(-.389,-.391))));
 return float4(shade*(.78+.19*day),1);
}
float4 lipSurface(Pixel i){
 float2 p=(i.corner-float2(0,-.078))/float2(.059,.032);
 float open=saturate(i.col.w),wide=i.col.x,roundness=i.col.y,smile=i.col.z;
 float u=p.x/(wide-.28*roundness);
 float arc=saturate(1-u*u);
 float curveBase=.209*smile*(u*u-.25)+.013;
 float a=pow(arc,.77-.24*roundness);
 float top=curveBase+a*(.062+.119*open);
 float low=curveBase-a*(.034+open*(.55+.124*roundness));
 float feather=clamp(.58*fwidth(p.y),.004,.046);
 clip(min(1-abs(u),min(top+.047*a-p.y,p.y-low+.081*a)));
 float3 c=float3(.091,.013,.025);
 float tongue=low+.225*a*open,teeth=top-.182*open*a;
 c=lerp(c,float3(.486,.071,.109),smoothstep(.11,.27,open)*(1-smoothstep(tongue-feather,tongue+feather,p.y)));
 c=lerp(c,float3(.969,.824,.667),smoothstep(.18,.32,open)*smoothstep(teeth-feather,teeth+feather,p.y));
 c=lerp(c,float3(.292,.054,.054),smoothstep(top-feather,top+feather,p.y));
 c=lerp(c,float3(.638,.166,.137),1-smoothstep(low-feather,low+feather,p.y));
 return float4(c*(.78+.22*day),1);
}
// A loose stone set with uneven joints. Keep the two nearest sites so
// mortar width and the rounded shoulders follow the stone's actual outline.
void track(float3 p,float dist,float grit,float earth,inout float3 base,inout float3 n,inout float rough) {
 float x=p.x+2.45*sin(p.z*.095)+smoothstep(46,75,p.z)*4;
 float crossroad=abs(p.z-32)+max(0,max(-33-p.x,p.x-68));
 float path=min(abs(x),crossroad);
 float inn=max(abs(p.z-12.36)+1.09,abs(p.x+5.72)-1.33);
 path=min(path,inn);
 float cover=(1-smoothstep(1.98,2.58,path+earth*.59-.25))*
    smoothstep(.2,.9,p.y)*(1-smoothstep(31,54,dist));
 if(abs(p.z-32)<3.4 && p.x>12 && p.x<44)cover=0;
 if(cover<.01)return;
 float2 q=(p.xz+float2(.031*earth,.019*grit))*float2(2.12,2.73);
 float2 grid=floor(q),local=frac(q);
 float nearest=6,second=6,variation=0;
 float2 centre=0;
 [unroll]for(int a=-1;a<=1;a++)
 [unroll]for(int b=-1;b<=1;b++) {
   float2 cell=float2(a,b);
   float2 v=grid+cell;
   float2 dp=local-cell-.5+.74*(float2(hash(v),hash(v+32.6))-.5);
   float r2=dot(dp,dp);
   if(r2<nearest) {second=nearest;nearest=r2;centre=dp;variation=hash(v+5.21);}
   else second=min(second,r2);
 }
 float jointGap=sqrt(second)-sqrt(nearest);
 float grain=fb(p.xz*float2(.81,.51));
 float width=lerp(.074,.012,smoothstep(6,12,dist));
 float stone=smoothstep(.027,.104,jointGap+grit*width);
 float polish=1-smoothstep(.095,.23,abs((crossroad<abs(x)?crossroad:abs(x))-.859)+.086*earth);
 float patch=smoothstep(.27,.62,grain+.36*(variation-.36)+.17*polish+.124*step(63,p.z));
 float presence=cover*patch;
 float3 rock=lerp(float3(.52,.459,.419),float3(.89,.781,.587),variation);
 rock*=.879+.242*earth+.105*grit;
 float3 joint=base*float3(.596,.615,.587);
 float ridge=smoothstep(.035,.14,jointGap)*(1-smoothstep(.14,.29,jointGap));
 rock+=.073*ridge*(.55-centre.x-centre.y);
 base=lerp(base,lerp(joint,rock,stone),presence*.94);
 base*=1-.063*cover*polish;
 float2 tilt=centre*(.19+.592*ridge)*presence;
 n=normalize(n+float3(tilt.x,0,tilt.y));
 rough=lerp(rough,.104,presence);
}
// Pale limestone courses on the castle walls and a contrasting stone
// border following the royal market's main axis.
void courses(float3 p,float2 uv,float dist,float grain,float f,inout float3 base,inout float3 n,inout float rough){
 bool floorFace=n.y>.77;
 bool market=floorFace && p.z>73 && abs(p.y-8.8)<.24;
 float lane=abs(p.x+4);
 float2 size=market?float2(1.68,2.64):float2(1.145,2.37);
 float2 pos=uv*size;
 if(market){
    float stripe=abs(lane-2.79);
    if(stripe<.46) {
        base*=float3(.44,.49,.597);
        pos=float2((lane-2.33)/.46,p.z*3.55);
        float diamond=abs(stripe-.22)+abs(frac(p.z*.887)-.5);
        float inlay=max(1-smoothstep(.026,.056,abs(stripe-.368)),1-smoothstep(.09,.132,diamond));
        base=lerp(base,float3(.849,.614,.294),inlay);
    }
    if(lane<2.33)base*=lerp(float3(.887,.902,.939),float3(1,1,1),smoothstep(.0,.158,abs(lane-2.194)));
 }
 float aa=smoothstep(16,64,dist);
 pos+=.068*(f-.5)+.016*grain;
 float row=floor(pos.y);
 pos.x+=.52*row+.266*(hash(float2(row,37.134))-.5);
 float2 delta=frac(pos)-.5;
 float2 corner=abs(delta)-float2(.379,.344);
 float edge=length(max(corner,0))+min(max(corner.x,corner.y),0);
 float gap=.123-edge+.041*abs(delta.y)+.057*max(0,abs(delta.y)-.27);
 float reveal=smoothstep(.001,.041+.092*aa,gap);
 float bevel=(1-smoothstep(.014,.088+.06*aa,gap))*reveal;
 float2 slope=sign(delta)*normalize(max(corner,0)+.0001);
 float tint=hash(floor(pos));
 base*=.84+.18*tint+.119*f+.094*grain;
 base*=lerp(.61+.23*aa,1.,reveal);
 base+=float3(.097,.081,.056)*bevel*saturate(.57-.58*slope.x+.68*slope.y);
 float2 lean=slope*bevel*.49+float2(f-.5,grain)*.137;
 n=normalize(n+(floorFace?float3(lean.x,0,lean.y):abs(n.x)>abs(n.z)?float3(0,lean.y,lean.x):float3(lean.x,lean.y,0))*(1-aa));
 rough=.104+.08*tint;
}
float4 world(Pixel i):SV_Target{
 float3 p=i.wp,N=normalize(i.n),v=eyeTime.xyz-p;
 float dist=length(v);v/=max(.001,dist);
 uint m=i.id;
 if(m==8)return float4(lerp(riverSurface(i,v),hazeColor(),veil(p,dist)),1);
 if(m==9)return float4(lerp(cascade(i)*(1-.36*weather.y),hazeColor(),veil(p,dist)),1);
 if(m==17)return irisSurface(i);
 if(m==18)return lipSurface(i);
 float3 base=i.col.rgb;
 if(m==16||m==22){
    float2 q=float2(abs(i.corner.x),i.corner.y);
    float2 cheek=(q-float2(.086,-.029))/float2(.041,.024);
    float blush=exp(-dot(cheek,cheek));
    float tip=length((q-float2(0,-.035))/float2(.024,.014));
    base=lerp(base,base*float3(1.081,.672,.719),blush*.44+.164*exp(-tip*tip));
    float2 hollow=(q-float2(.061,.033))/float2(.051,.018);
    base*=1-.14*exp(-dot(hollow,hollow));
    if(m==22&&dist<5){
       float2 field=i.corner*173+1.7;
       float freckles=smoothstep(.864,.901,hash(floor(field)))*(1-smoothstep(.096,.22,length(frac(field)-.5)));
       base*=1-.36*freckles*blush;
    }
 }
 if(m==19){
    float shine=sin(41*i.corner.y+sin(22*i.corner.x)*.66);
    base*=.964+.093*shine;
 }
 float2 uv=abs(N.y)>.67?p.xz:float2(abs(N.x)>abs(N.z)?p.z:p.x,p.y);
 float f=fb(uv*1.47);
 float grain=noise(uv*29)-.5;
 float rough=.23;
 if(m==1) {N=float3(0,1,0);base*=.92+.24*noise(p.xz*.46);}
 if(m==2) {N=normalize(N+float3(0,.69,0));base*=.96+.17*grain;}
 if(m==26) {
    base*=.871+.226*f+.09*grain;
    N=normalize(N+.103*float3(f-.5,grain,.5-f));
    rough=.13;
 }
 if(m==31){N=normalize(float3(N.x,.69,N.z));rough=.06;}
 if(m==27) {
    N=normalize(float3(N.x,max(.43,abs(N.y)),N.z));
    base*=.86+.32*f+.08*grain;
    rough=.054;
 }
 if(m==3 && frame.w==0){
    courses(p,uv,dist,grain,f,base,N,rough);
    float riverLine=(1-smoothstep(.07,.92,p.y+.36*(f-.5)))*smoothstep(9,16,p.x);
    base*=lerp(float3(1,1,1),float3(.38,.525,.442),riverLine);
 }
 else if(m==5 && abs(N.y)>.103 && frame.w==0){
    float2 shingle=float2(abs(N.x)>abs(N.z)?p.z:p.x,p.y*1.46)*float2(2.56,2.46);
    shingle.x+=.5*floor(shingle.y);
    float2 c=frac(shingle)-.5;
    float lip=abs(frac(shingle.y-.39*c.x*c.x)-.5);
    float ridge=smoothstep(.31,.44,lip)*(1-smoothstep(.431,.49,lip));
    float shade=saturate(.98-.36*smoothstep(.437,.491,max(abs(c.x),lip))+.175*ridge);
    base*=lerp(shade,.95,smoothstep(18,62,dist))*(.817+.256*hash(floor(shingle))+.12*f);
    rough=.119;
 }
 else if(m==3||m==5) {
    float2 cell=uv*(m==3?float2(1.03,2.13):float2(3.1,2.9));
    cell.x+=.5*floor(cell.y);float2 t=abs(frac(cell)-.5);
    float edge=smoothstep(.442,.5,max(t.x,t.y));
    base*=1.09-.2*edge+.16*(hash(floor(cell))-.5)+grain*.09+f*.13-.15;
 }
 if(m==4 && frame.w==0){
    float burl=fb(uv*float2(14,1.14));
    float ring=sin(uv.x*91+f*7+burl*14);
    base*=.784+.125*f+.31*burl+.058*ring+.116*grain;
    rough=.087;
 }
 else if(m==4||m==11)base*=.88+.19*noise(uv*float2(45,3)+f*3)+grain*.12;
 if(m==6){rough=1.1;base*=.97+.056*grain;}
 if(m==12||m==10){
    float b=fb(uv*8);
    base*=.67+.42*f+.21*b+.145*grain;
    N=normalize(N+float3(f-.5,b-.5,grain)*.23);
    if(m==10)base*=.84+.31*noise(uv*.34);
 }

 if(frame.w==0 && m==10 && dist<55)
    track(p,dist,grain,f,base,N,rough);
 if((m==12||m==30) && frame.w==0 && dist<94 && p.x>14 && p.x<55 && p.z>-25 && p.z<68){
    float2 stoneUv=float2(p.x+p.z*.65,p.y+.127*p.x);
    float strata=fb(stoneUv*float2(.618,3.76)+.65*f);
    float wet=1-smoothstep(-.16,1.43,p.y+.57*(f-.44));
    float bank=1-smoothstep(6,19,abs(p.x-32));
    float tuft=fb(p.xz*.844+p.y*.316)+.152*grain;
    float moss=smoothstep(.424,.695,tuft+.232*N.y+.207*wet-.072);
    float3 slateTone=base*float3(.77,.858,.951)*(.58+.745*strata+.087*grain);
    float3 mossTint=lerp(float3(.112,.225,.134),float3(.471,.59,.227),saturate(.214+.62*f+.23*grain+.222*N.y));
    base=lerp(base,lerp(slateTone,mossTint,moss)*(.997-.34*wet),bank);
    rough=lerp(.084,.499,wet)*(.91-.72*moss);
    N=normalize(N+bank*float3(.147*(tuft-.5),.25*(strata-.5),.159*grain));
 }
 if(m==10 && p.x< -32 && abs(p.z-55)<21) {
    float2 dp=p.xz-float2(-48,55);
    float r=length(dp);
    float mask=max(max(1-smoothstep(1.16,1.61,abs(r-10.29)),1-smoothstep(2.27,2.62,r)),
             (1-smoothstep(1.15,1.48,abs(dp.x)))*step(dp.y,0));
    float2 pav=abs(r-10.29)<1.83 && abs(dp.x)>1.49 ? float2(atan2(dp.x,dp.y)*10.18592,r) : p.xz;
    float2 brick=pav*float2(1.312,2.27);
    brick.x+=floor(brick.y)*.5;
    float mortar=smoothstep(.421,.502,max(abs(frac(brick)-.5).x,abs(frac(brick)-.5).y)+.048*grain);
    base=lerp(base,float3(.47,.546,.674)*(.725+.36*hash(floor(brick))+.22*f-.38*mortar),mask);
    float trim=1-smoothstep(.025,.064,min(abs(abs(r-10.29)-1.19),abs(r-2.35)));
    base=lerp(base,float3(.99,.657,.226),trim);
 }
 float powder=0,stamp=0;
 [branch]if(winter.x>0&&i.col.w<0){
    powder=snowLayer(p,N,m,f);
    if(m==10||m==3){
       float trail=m==10?smoothstep(-.037,.036,i.col.r-i.col.g):.58;
       float scuff=fb(p.xz*.663)+.24*grain;
       if(m==10&&abs(p.z-69)<12&&abs(p.x-72)<12)trail=.86;
       powder*=1-trail*(.89-.81*smoothstep(.226,.733,scuff));
       if(dist<30)powder*=lerp(.168,1.,exposed(p));
       if(winter.w>0&&dist<23&&N.y>.64){
          [loop]for(int j=0;j<(int)winter.w;j++){
             float2 q=p.xz-tracks[j].xy;
             [branch]if(dot(q,q)<.095){
                float2 axis=float2(sin(tracks[j].z),cos(tracks[j].z));
                float2 sole=float2(dot(q,float2(axis.y,-axis.x)),dot(q,axis));
                float toe=length((sole-float2(0,.059))*float2(11.42,7.23));
                float heel=length((sole+float2(0,.128))*float2(13.5,15.1));
                stamp=max(stamp,(1-smoothstep(.69,1.072,min(toe,heel)+.14*grain))*tracks[j].w);
             }
          }
       }
    }
    float3 flakes=float3(.849,.937,1.03)*(.924+.11*f+.047*grain);
    if(m==2||m==27||m==1)base=lerp(base,float3(.18,.298,.352)*(.79+.43*f),.825);
    base=lerp(base,flakes,powder);
    base=lerp(base,base*float3(.486,.626,.781),stamp);
    rough=lerp(rough,.067,powder);
 }
 float vis=pcf(p,N);
 float ndl=saturate(dot(N,sun));
 if(m==2)ndl=saturate(.46+.57*dot(N,sun));
 float cloud=.71+.37*noise(p.xz*.028+time*.018);
 float3 direct=lerp(float3(.24,.41,.81),float3(1.39,1.169,.86),day);
 if(frame.w<.5)direct=lerp(direct,float3(1.68,.594,.224),dusk()*.89);
 float3 ambient=lerp(float3(.16,.131,.31),float3(.306,.387,.565),day)*(.66+.32*N.y);
 ambient+=float3(.23,.153,.088)*saturate(-N.y+.22)*day;
 direct*=1-.73*weather.y-.23*weather.x;
 ambient*=lerp(float3(1,1,1),float3(.58,.76,.92),weather.y);
 ambient+=float3(.081,.149,.256)*cloudLight.x*saturate(N.y+.38);
 float3 spec=rough*pow(saturate(dot(normalize(v+sun),N)),m==6?48:28)*direct*vis;
 float3 lit=base*base*(ambient+direct*ndl*vis*cloud)+spec;
 if(m==10&&p.z<73)lit*=.88+.28*noise(p.xz*3.3);
 if(m==11)lit*=.78+.34*noise(float2(p.x*35,p.y*2)+f*1.94);
 float rim=pow(1-saturate(dot(N,v)),3);
 lit+=rim*(.037+rough*.06)*float3(.79,.84,1)*(.39+.61*day);
 if(m==2)lit+=base*base*float3(.5,.41,.12)*pow(saturate(dot(-v,sun)),3)*vis;
 if(m==6)lit+=base*base*rim*.73;
 if(frame.w>.5){
    if(frame.w<1.5){
       // Side windows cast narrow pools of cold light across the trestles.
       float slot=abs(frac((p.z+p.x*.36)/4.57)-.5)*2;
       float spill=smoothstep(1.8,7.4,abs(p.x))*(1-smoothstep(.54,.82,slot));
       lit=base*base*(float3(.368,.205,.153)*(.68+.31*N.y)+float3(.115,.3,.72)*spill);
       lit+=float3(.08,.16,.34)*spill*pow(1-saturate(dot(N,v)),2);
    }else{
       lit=base*base*(float3(.275,.35,.62)*(.87+.18*N.y)+float3(.31,.51,.97)*ndl*vis);
       if(m==10&&N.y>.8)lit+=.045*sky(reflect(-v,float3(0,1,0)));
    }
    lit+=.55*spec+rim*.049*float3(.6,.77,1);
 }
 if(m==16||m==22||m==19||m==20){
    float3 key=normalize(-forwardRay.xyz*.69+float3(-.63,.79,.1));
    float soft=saturate(dot(key,N)*.62+.38);
    float3 fill=lerp(float3(.32,.356,.6),float3(.93,.795,.741),day);
    float3 light=fill*(.28+.78*soft)+float3(.18,.21,.34)*saturate(N.y);
    float3 tinted=base*base*(light+.19*vis*ndl*direct);
    if(m==19){
        float a=pow(saturate(dot(N,normalize(key+v))),14);
        tinted+=.079*base*a+rim*.115*(base+float3(.17,.24,.39));
    }else if(m==20)tinted=base*base*.59;
    else{
        float vertical=smoothstep(-.206,-.08,i.corner.y);
        tinted*=.56+.44*vertical;
        tinted+=rim*base*float3(.24,.17,.18)+.035*pow(saturate(dot(N,normalize(key+v))),29);
    }
    lit=lerp(lit,tinted,frame.z>.1?.968:.73);
 }
 float damp=0;
 [branch]if(weather.z>0 && (m==3||m==10) && N.y>.81){
    float path=m==3?1:smoothstep(-.06,.07,i.col.r-i.col.g);
    path*=exposed(p)*step(p.y,eyeTime.y+.04);
    if(weather.w>.5 && distance(p.xz,float2(72,69))<13) path*=.35;
    float basin=fb(p.xz*.87)+.07*grain;
    damp=path*weather.z*(.17+.79*smoothstep(.4,.61,basin))*smoothstep(.81,.96,N.y);
    lit*=1-.51*path*weather.z;
    float splatter=impacts(p.xz,dist);
    if(weather.w>.5)damp*=.73;
    lit+=abs(splatter)*float3(.21,.34,.46)*damp;
    lit+=hazeColor()*.31*damp*pow(1-saturate(dot(N,v)),2.5);
 }
 if(m==31)lit+=.49*base*base*(.38+.62*day);
 if(m==35){
    float2 gem=i.corner*float2(1.48,.89);
    float flash=fb(gem*6.72+N.xz*1.87+time*.37);
    float edge=pow(1-saturate(dot(N,v)),1.73);
    float glint=pow(saturate(dot(normalize(float3(-.44,.69,-.52)),reflect(-v,N))),17);
    float trail=pow(saturate(1-abs(sin(gem.y*12.3+gem.x*5.72-time*1.87+flash*3.4))),6);
    lit=base*base*(.21+flash*.95+.67*edge+trail*.62)+.44*glint;
    lit+=float3(.068,.11,.41)*smoothstep(.3,.63,flash);
 }
 if(winter.x>0&&i.col.w<0){
    lit+=float3(.082,.127,.196)*powder*(.38+.62*day)*(.83+.14*grain)*(1-stamp);
    float sparkle=pow(saturate(grain+.51),22)*powder;
    lit+=sparkle*(.6+.4*sin(time*2.41+p.x*14.6+p.z*8.72))*vis*1.75;
    if(m==38)lit=base*base*(2.07+.78*sin(time*2.52+p.x*4.33+p.y*7));
    if(m==39)lit=lerp(lit,float3(.18,.53,.87)*(.26+.61*day)+rim*float3(.73,.91,1),.7)+.118*grain;
 }
 if(m==32)lit=base*base*(.948+.197*sin(time*2.1+p.x*.476+p.z*.41)+.538*rim);
 if(m==33){
    float vein=fb(float2(p.y*.7,(p.x+p.z)*6.37)+2.36*f);
    lit=base*base*float3(.68,.73,1.13)*(.421+.789*vein+.29*ndl);
    lit+=float3(.136,.582,.78)*smoothstep(.636,.88,vein)*cloudLight.z;
 }
 if(m==34){
    float bright=.549+.367*f+.46*saturate(N.y)+.084*sin(p.y*4+time);
    lit=base*base*float3(1.14,.94,1.51)*bright*(.57+cloudLight.z*.573);
    float leaf=fb(p.xz*1.64+p.y*.8+float2(time*.043,0));
    lit*=.74+.62*leaf;
    lit+=float3(.662,.291,.519)*rim*.19;
    lit+=float3(.64,.29,.087)*smoothstep(.61,.79,leaf)*cloudLight.z;
 }
 if(m==36){
    float band=fb(uv*5.24+time*.446);
    lit=base*base*(.93+1.47*band)+float3(.11,.28,.374)*rim;
 }
 if(m==29)lit=base*base*(2.23-.88*day)*(.89+.38*f);
 if(m==7||m==23)lit=base*base*(2.2-.98*day);
 [unroll]for(int k=0;k<8;k++){
    float3 q=flares[k].xyz-p;
    float3 tint=float3(1,.431,.134);
    if(cloudLight.y>0 && k<6){
      float3 cool=k==0?float3(.1,.91,1):k==1?float3(1,.481,.159):k==2?float3(.91,.264,1):float3(.278,.731,1);
      tint=lerp(tint,cool,cloudLight.y);
    }
    if(frame.w>1.5&&k>0)tint=k==2?float3(1,.51,.14):k==3?float3(.69,.29,1):float3(.21,.59,1);
    float d2=dot(q,q);
    float3 L=q*rsqrt(d2+.001);
    lit+=base*tint*max(.1,dot(L,N))*flares[k].w/(1+d2)*(m>=16?.24:1);
    if(damp>0)lit+=damp*tint*pow(saturate(dot(N,normalize(v+L))),55)*flares[k].w*4/(2+d2);
    if(frame.w>.5)lit+=tint*rough*pow(saturate(dot(N,normalize(L+v))),32)*flares[k].w/(1+d2);
 }
 if(frame.w>.5 && p.y<.12){
    float2 dp=p.xz-feet.xy;
    float ao=feet.z*(.52*exp(-dot(dp,dp)*4)+.18*exp(-dot(dp,dp)*.91));
    if(frame.w<1.5){
       float2 dr=abs(p.xz)-float2(4.61,3.48);
       float2 edges=max(abs(dr)-float2(1.39,1.55),0);
       ao+=.245*exp(-dot(edges,edges)*2.3);
       float2 bench=float2(abs(dr.x)-1.396,max(abs(dr.y)-1.57,0));
       ao+=.26*exp(-dot(bench,bench)*8.);
       float2 q=abs(p.xz)-float2(2.36,2.85);
       float2 l=abs(p.xz)-float2(4.7,0);
       ao+=.47*(exp(-dot(q,q)*3)+exp(-dot(l,l)*3));
    }else{
       float2 key=abs(p.xz)-float2(.78,.96);
       float2 key2=abs(p.xz)-float2(2.34,1.3);
       ao+=.44*(exp(-dot(key,key)*1.95)+exp(-dot(key2,key2)*1.95));
       ao+=.42*exp(-abs(length(p.xz-float2(0,4.19))-2.14)*2.5);
    }
    lit*=1-min(.79,ao);
 }
 float fog=1-exp(-.00235*dist-.000009*dist*dist);
 if(frame.w<.5) {
   float low=1-smoothstep(2,23,p.y);
   float drift=.6+.4*noise(p.xz*.064+time*.026);
   fog+= (1-fog)*smoothstep(21,125,dist)*(.22+low*.43*drift)*(.79+.21*day);
 }
 lit=lerp(lit,horizon()*.73,fog);
 if(cloudLight.y>0){
    float depth=smoothstep(13,57,dist);
    float3 mist=lerp(float3(.054,.111,.209),float3(.111,.066,.244),smoothstep(4,19,p.y));
    lit=lerp(lit,mist,depth*cloudLight.y*.944);
 }
 lit=lerp(lit,hazeColor(),veil(p,dist));
 return float4(lit,1-damp);
}
float4 effect(Pixel i):SV_Target {
 if(i.id==25){
    if(winter.x>0){
       float flake=1-smoothstep(.21,.964,length(i.corner));
       return float4(i.col.rgb,i.col.a*flake*exposed(i.wp));
    }
    float s=(1-abs(i.corner.x))*saturate(1-abs(2*i.corner.y-1));
    return float4(i.col.rgb,i.col.a*s*exposed(i.wp));
 }
 if(i.id==15){
   float d=saturate(1-dot(i.corner,i.corner));
   return float4(i.col.rgb*i.col.rgb*2.2,i.col.a*d*d*d);
 }
 return float4(i.col.rgb*i.col.rgb*2.4,i.col.a);
}
float zAt(float2 uv){return .09/max(.00015,1-depthTex.SampleLevel(linearClamp,uv,0)*.999827);}
// The opaque pass encodes wet pavement in HDR alpha. Follow the
// reflected eye ray up from the puddle to the first visible surface.
float3 pavement(float2 uv,float z,float3 c,float mask){
 [branch]if(mask<.018 || z>31)return c;
 float3 ray=forwardRay.xyz+rightRay.xyz*(uv.x*2-1)+upRay.xyz*(1-2*uv.y);
 if(ray.y>-.021)return c;
 float3 p=eyeTime.xyz+ray*z;
 float2 grain=float2(noise(p.xz*float2(2.9,12)),noise(p.xz*float2(9,14)+4))-.5;
 grain+=.19*(noise(p.xz*47)-.5);
 float3 rd=reflect(normalize(ray),normalize(float3(grain.x*.052,1,grain.y*.076)));
 float3 light=hazeColor()*.5;
 float last=.09;
 [loop] for(int j=0;j<20;j++){
    float travel=.23+j*(.15+.075*j);
    float4 clipP=mul(float4(p+rd*travel,1),vp);
    float2 at=clipP.xy/clipP.w*float2(.5,-.5)+.5;
    if(any(at<0)||any(at>1)||clipP.w<.09) break;
    float delta=clipP.w-zAt(at);
    if(delta>.035){
        if(delta<.6+.22*travel){
           [unroll]for(int b=0;b<3;b++){
              float mid=(last+travel)*.5;
              clipP=mul(float4(p+rd*mid,1),vp);
              at=clipP.xy/clipP.w*float2(.5,-.5)+.5;
              if(clipP.w>zAt(at)) travel=mid; else last=mid;
           }
           float fade=saturate((.5-max(abs(at.x-.5),abs(at.y-.5)))*9);
           float2 spread=float2(0,frame.y*(2.4+travel*.42));
           float3 reflected=hdr.SampleLevel(linearClamp,at,0).rgb*.5;
           reflected+=hdr.SampleLevel(linearClamp,at-spread,0).rgb*.25;
           reflected+=hdr.SampleLevel(linearClamp,at+spread,0).rgb*.25;
           light=lerp(light,reflected,fade);
        }
        break;
    }
    last=travel;
 }
 float fresnel=.21+.64*pow(1-saturate(rd.y),2);
 return lerp(c,light,mask*fresnel*(1-smoothstep(18,31,z)));
}
float4 finish(Full i):SV_Target {
 float2 uv=i.uv,px=frame.xy;
 float4 src=hdr.SampleLevel(linearClamp,uv,0);
 float3 c=src.rgb;
 float z=zAt(uv),oc=0;
 float3 glow=0,aa=0,blur=0;
 [unroll]for(int k=0;k<12;k++){
    float2 d=float2(cos(k*2.4),sin(k*2.4));
    float dz=z-zAt(uv+d*px*clamp(154/z,3,29)*(.26+.071*k));
    oc+=smoothstep(.017,.11,dz)*saturate(1-dz*.96);
    float3 s=hdr.SampleLevel(linearClamp,uv+d*px*(2.+k*1.3),0).rgb;
    glow+=max(s-1.08,0);
    if(frame.z>0)blur+=hdr.SampleLevel(linearClamp,uv+d*px*(1.+k*.51),0).rgb;
    if(k<4)aa+=hdr.SampleLevel(linearClamp,uv+d*px*.71,0).rgb;
 }
 c=lerp(c,aa*.25,.27)*(1-.042*oc)+glow*.042;
 if(weather.z>0)c=pavement(uv,z,c,1-src.a);
 if(frame.z>0)c=lerp(c,blur*.046,frame.z>1.5?smoothstep(2.82,6.4,z):smoothstep(5.4,9,z));
 float2 q=uv-.5;
 if(frame.z>2.5){
    float3 wash=lerp(float3(.012,.033,.093),float3(.038,.176,.203),saturate(1.2-2.15*length(q)));
    wash+=float3(.52,.232,.074)*pow(saturate(1.1-length(q-float2(-.18,-.3))),4);
    c=lerp(c,c*.162+wash*.838,smoothstep(3.1,6.2,z));
 }
 c*=1.04-.75*dot(q,q);
 c=pow(max(0,c*(2.51*c+.03)/(c*(2.43*c+.59)+.14)),.4545);
 c=(c-.4)*1.085+.373; c=lerp(dot(c,float3(.24,.62,.14)),c,1.115);
 return float4(c+(.5-hash(i.p.xy))*.003,1);
}

