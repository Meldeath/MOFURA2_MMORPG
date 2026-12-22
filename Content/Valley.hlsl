cbuffer Scene : register(b0) {
 row_major float4x4 vp, lightVP;
 float4 eyeTime, sunlight, rightRay, upRay, forwardRay, frame;
 float4 flares[8],feet;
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
float3 horizon() {return lerp(float3(.083,.123,.237),float3(.73,.9,1.06),day);}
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
 float3 c=lerp(horizon(),lerp(float3(.005,.013,.061),float3(.048,.31,.78),day),pow(u,.59));
 float3 disc=lerp(float3(.27,.51,.97),float3(1,.71,.46),day);
 c+=disc*(pow(b,15)*(.07+.44*day)+pow(b,207)*(.21+1.59*day)+smoothstep(.9996,.99992,b)*4);
 float2 uv=r.xz/(u+.042)*1.54+float2(time*.009,0);
 float f=fb(uv+fb(uv*2.16)*.58);
 float cloud=smoothstep(.465,.67,f)*smoothstep(.006,.109,u);
 c=lerp(c,lerp(float3(.048,.073,.162),lerp(float3(.67,.78,.98),float3(1.57,1.46,1.26),smoothstep(.48,.78,f)),day),cloud);
 float2 stars=r.xz/(u+.26)*220;
 c+=step(.996,hash(floor(stars)))*saturate(1-length(frac(stars)-.5)*3)*1.7*(1-day)*saturate(6*u);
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
 if(id==1||id==2||id==14) {
   float sway=sin(p.x*1.4+p.z*.76+time*2.4)+sin(p.x*.55-p.z*.51+time*1.74);
   if(id!=14)p.x+=sway*(id==1?max(i.p.y,0)*.16:.054);
   if(id==14)p.z+=.055*sin(time*2.2+i.p.x*2)*(4.48-i.p.y);
 }
 return p;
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
 o.col=float4(i.c.xyz*(o.id==11||o.id==0||o.id==1||o.id==2||o.id==7||o.id==12||o.id==15||o.id==19||o.id==20?i.dye.rgb:1),i.dye.a);
 if(o.id==17||o.id==18)o.col=i.dye;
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
float4 world(Pixel i):SV_Target{
 float3 p=i.wp,N=normalize(i.n),v=eyeTime.xyz-p;
 float dist=length(v);v/=max(.001,dist);
 uint m=i.id;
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
 if(m==3||m==5) {
    float2 cell=uv*(m==3?float2(1.03,2.13):float2(3.1,2.9));
    cell.x+=.5*floor(cell.y);float2 t=abs(frac(cell)-.5);
    float edge=smoothstep(.442,.5,max(t.x,t.y));
    base*=1.09-.2*edge+.16*(hash(floor(cell))-.5)+grain*.09+f*.13-.15;
 }
 if(m==4||m==11)base*=.88+.19*noise(uv*float2(45,3)+f*3)+grain*.12;
 if(m==6){rough=1.1;base*=.97+.056*grain;}
 if(m==12||m==10){
    float b=fb(uv*8);
    base*=.67+.42*f+.21*b+.145*grain;
    N=normalize(N+float3(f-.5,b-.5,grain)*.23);
    if(m==10)base*=.84+.31*noise(uv*.34);
 }
 if(m==8) {
   float2 w=p.xz*float2(2,5);
   float a=fb(w+float2(time,-time*1.51));
   float b=fb(w*.7+time*1.03);
   N=normalize(float3(a-.5,1.93,b-.5));
   float3 r=reflect(-v,N);
   float f0=.08+.72*pow(1-saturate(dot(N,v)),3);
   float3 water=lerp(float3(.015,.29,.325)*(.26+day*.78),sky(r),f0);
   water+=pow(saturate(dot(r,sun)),200)*3+smoothstep(.736,.826,a)*.49;
   return float4(water,1);
 }
 if(m==9) {
   float a=fb(float2(p.x*2.7,p.y*.19+time*3));
   float b=fb(float2(p.x*8,p.y*.24+time*4.5));
   float ribbon=smoothstep(.33,.74,a*.69+b*.31);
   float froth=1-smoothstep(.12,2.78,p.y-b*1.8);
   return float4(lerp(float3(.07,.34,.53),float3(1.27,1.83,2.1),saturate(ribbon+.75*froth))*(.24+.76*day),1);
 }
 float vis=pcf(p,N);
 float ndl=saturate(dot(N,sun));
 if(m==2)ndl=saturate(.46+.57*dot(N,sun));
 float cloud=.71+.37*noise(p.xz*.028+time*.018);
 float3 direct=lerp(float3(.24,.41,.81),float3(1.39,1.169,.86),day);
 float3 ambient=lerp(float3(.16,.131,.31),float3(.306,.387,.565),day)*(.66+.32*N.y);
 ambient+=float3(.23,.153,.088)*saturate(-N.y+.22)*day;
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
 if(m==7||m==23)lit=base*base*(2.2-.98*day);
 [unroll]for(int k=0;k<8;k++){
    float3 q=flares[k].xyz-p;
    float3 tint=float3(1,.431,.134);
    if(frame.w>1.5&&k>0)tint=k==2?float3(1,.51,.14):k==3?float3(.69,.29,1):float3(.21,.59,1);
    float d2=dot(q,q);
    float3 L=q*rsqrt(d2+.001);
    lit+=base*tint*max(.1,dot(L,N))*flares[k].w/(1+d2)*(m>=16?.24:1);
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
 lit=lerp(lit,horizon()*.73,fog);
 return float4(lit,1);
}
float4 effect(Pixel i):SV_Target {
 if(i.id==15){
   float d=saturate(1-dot(i.corner,i.corner));
   return float4(i.col.rgb*i.col.rgb*2.2,i.col.a*d*d*d);
 }
 return float4(i.col.rgb*i.col.rgb*2.4,i.col.a);
}
float zAt(float2 uv){return .09/max(.00015,1-depthTex.SampleLevel(linearClamp,uv,0)*.999827);}
float4 finish(Full i):SV_Target {
 float2 uv=i.uv,px=frame.xy;
 float3 c=hdr.SampleLevel(linearClamp,uv,0).rgb;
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

