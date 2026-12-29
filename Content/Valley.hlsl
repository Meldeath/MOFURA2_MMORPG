cbuffer Scene : register(b0) {
 row_major float4x4 vp, lightVP;
 float4 eyeTime, sunlight, rightRay, upRay, forwardRay, frame;
 float4 flares[8],feet,weather,cloudLight,winter;
 float4 tracks[24],vault,orrery,dawn,palace,transit,optics;
};
Texture2D<float> shadowTex : register(t0);
Texture2D<float4> hdr : register(t1);
Texture2D<float> depthTex : register(t2);
Texture2DArray<float4> vistaTex : register(t4);
Texture2DArray<float4> groveTex : register(t5);
SamplerState vistaWrap : register(s2);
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
// The day breaks over a ringed moon. Planet, rings and clouds are
// evaluated along the same direction for both the sky and its reflection.
float3 dawnHorizon(){
 return lerp(float3(1.07,.343,.27),float3(1.55,.83,.415),dawn.y);
}
// A high layer of cirrus over a lower cloud deck. Use world space below
// the horizon so near clouds move faster as the player flies past.
float3 canopySky(float3 r) {
 float night=1-smoothstep(.08,.96,dawn.y);
 float h=saturate(r.y);
 float3 horizonTint=lerp(float3(1.56,.72,.41),float3(.313,.092,.238),night);
 float3 zenith=lerp(float3(.018,.102,.426),float3(.009,.008,.089),night);
 float3 c=lerp(horizonTint,lerp(float3(.097,.418,.832),float3(.043,.037,.293),night),smoothstep(-.03,.32,h));
 c=lerp(c,zenith,smoothstep(.23,.78,h));
 float2 q=r.xz/max(.12,h+.13);
 float2 coord=q*1.41+float2(-time*.017,time*.004);
 float swirl=fb(coord);
 float density=fb(coord*float2(.87,1.49)+swirl*.84);
 float3 duskCloud=lerp(float3(1.62,1.2,.85),float3(.195,.082,.347),night);
 float3 cloud=lerp(duskCloud,lerp(float3(.504,.611,.98),float3(.092,.039,.229),night),smoothstep(.47,.74,density));
 c=lerp(c,cloud,smoothstep(.45,.72,density)*smoothstep(-.03,.21,h));
 float2 stars=q*142;
 float id=hash(floor(stars));
 float strength=pow(id,46)*(1-smoothstep(.027,.205,length(frac(stars)-.5)));
 c+=strength*night*smoothstep(.06,.38,h)*(.97+.47*sin(81*id+time*2.7));
 // Folded curtains of light above the elder.
 float curtain=h-.37-.147*sin(r.x*5.41+r.z*3+time*.23)-.14*swirl;
 float intensity=exp(-abs(curtain)*8.9)*(.54+.46*noise(float2(174*r.x+time*.93,r.z*46)));
 c+=night*intensity*lerp(float3(.01,.819,.762),float3(.367,.062,.58),smoothstep(-.012,.16,curtain));
 float3 disc=normalize(lerp(float3(-.524,.236,1),float3(-.72,.423,1),night));
 float d=length(r-disc);
 float radius=.071+.071*night;
 float3 bright=lerp(float3(1.93,.814,.32),float3(.454,1.17,1.6),night);
 c+=bright*(.341*exp(-d*3.2)+.71*exp(-d*8.32));
 c=lerp(c,bright*(1.67+swirl*.28),1-smoothstep(radius-.001,radius+.001,d));
 if(r.y<.012) {
    float2 p=eyeTime.xz+r.xz*(19+eyeTime.y)/max(.014,-r.y);
    float2 uv=p*.032-float2(time*.029,.01*time);
    float n=fb(uv);
    float depth=fb(uv*2.14+n*1.98);
    float3 lower=lerp(float3(.331,.373,.722),float3(.036,.028,.144),night);
    float3 cloudTop=lerp(float3(1.44,1.15,.85),float3(.267,.181,.419),night);
    float3 deck=lerp(lower,cloudTop,smoothstep(.26,.71,.64*n+.36*depth));
    c=lerp(c,deck,smoothstep(-.012,.28,-r.y));
 }
 return c;
}
// The atlas is suspended against a dust lane. Fixed stars and the slower
// cloud layer are sampled separately so the silhouette stays legible.
float3 atlasSky(float3 r){
 float2 q=float2(r.x,r.y+.21)/max(.2,r.z);
 float2 uv=q*float2(1.3,1.95);
 float t=time*.018;
 float2 drift=float2(t,-.29*t);
 float m=fb(uv*2.84+drift*.36);
 float wisps=fb(uv*6.8+1.69*m-drift);
 float dust=fb(uv*19+2.1*wisps+drift);
 float lane=exp(-abs(uv.y-.56*uv.x+.53*(m-.52)+.12*sin(uv.x*4+t))*4.39);
 float3 sky=float3(.004,.009,.033)+float3(.007,.022,.055)*smoothstep(-.51,.91,uv.y);
 float3 stardust=lerp(float3(.052,.129,.422),float3(.334,.066,.287),smoothstep(.13,.8,uv.x*.6+wisps));
 float nebula=lane*(.13+wisps*wisps*1.77+dust*.21)*smoothstep(.17,.65,m);
 sky+=stardust*nebula+float3(.013,.093,.146)*pow(abs(m),2)*smoothstep(.16,.86,1-lane);
 sky+=float3(.023,.18,.29)*pow(saturate(1-length(uv)),4);
 [unroll]for(int j=0;j<3;j++){
    float2 sp=(q+j*1.41)*(51+104*j);
    float2 cell=floor(sp);
    float seed=hash(cell);
    float2 st=frac(sp)-.5+.42*float2(hash(cell+18)-.5,hash(cell+5)-.5);
    float glow=pow(seed,19+21*j)*exp(-length(st)*(25-5*j));
    sky+=lerp(float3(1.34,.83,.29),float3(.312,.617,1),hash(cell+3))*glow*(2.41+.84*sin(3*time+cell.x));
 }
 float2 p=uv*float2(1.56,1.0);
 sky+=float3(.19,.071,.021)*dawn.z*exp(-length(p)*2.36)*(.17+.57*dust);
 return sky;
}
float3 dawnSky(float3 r){
 [branch]if(dawn.x>2.5)return atlasSky(r);
 [branch]if(dawn.x>1.5)return canopySky(r);
 float h=saturate(r.y);
 float morning=dawn.y;
 float3 air=lerp(float3(.085,.053,.263),float3(.041,.256,.571),morning);
 float3 upper=lerp(float3(.012,.021,.125),float3(.012,.106,.327),morning);
 float3 c=lerp(lerp(dawnHorizon(),air,smoothstep(-.09,.39,h)),upper,smoothstep(.36,.97,h));
 float3 west=normalize(float3(-.71,.115+.16*morning,.78));
 float d=distance(r,west);
 c+=float3(1.43,.59,.19)*(.34*exp(-d*2.71)+.74*exp(-d*9.5)+2.72*(1-smoothstep(.052,.054,d)));
 float2 star=r.xz/(h+.268)*129;
 float flicker=.84+.16*sin(hash(floor(star)+1)*79+time*2);
 c+=pow(hash(floor(star)),68)*(1-smoothstep(.02,.22,length(frac(star)-.5)))*flicker*2*smoothstep(.1,.51,h)*(1-.93*morning);
 float3 centre=normalize(float3(.52,.36,1));
 float3 u=normalize(cross(float3(0,1,0),centre));
 float3 v=cross(centre,u);
 float2 xy=float2(dot(r,u),dot(r,v))/.152;
 float radius=length(xy);
 if(dot(r,centre)>0 && radius<3.8) {
    float2 ring=float2(.951*xy.x+.31*xy.y,-.31*xy.x+.951*xy.y);
    float arc=length(ring*float2(1,4.8));
    float band=smoothstep(1.27,1.37,arc)*(1-smoothstep(2.18,2.26,arc));
    band*=.58+.21*cos(arc*34)+.16*sin(arc*105);
    band+=.48*(1-smoothstep(.014,.035,abs(arc-2.39)));
    float3 dust=float3(1.46,.772,.48)*band;
    float3 n=float3(xy,sqrt(saturate(1-radius*radius)));
    float tex=fb(float2(xy.x*2.6,12*ring.y+3*n.z));
    float f=saturate(dot(n,normalize(float3(-1,.4,.19))));
    float3 surface=lerp(float3(.18,.105,.35),float3(1,.548,.37),f)*(.62+.85*tex);
    surface+=pow(saturate(radius),7)*float3(.39,.58,.96)*(.38+f);
    float disk=1-smoothstep(.987,1.007,radius);
    float3 orb=lerp(c,surface,disk)+dust*(ring.y<0?1:1-disk);
    orb+=float3(.38,.365,.64)*exp(-abs(radius-1)*3.8)*.46;
    c=lerp(c,orb,1-morning*.32);
 }
 float2 q=r.xz/(h+.089)*1.49;
 float g=fb(q+float2(time*.012,-time*.006));
 float cloud=fb(q*float2(1.38,1.83)+g*.95+float2(time*.022,0));
 float density=smoothstep(.47,.68,cloud)*smoothstep(.01,.18,h);
 float3 shadow=lerp(float3(.205,.158,.402),float3(.411,.562,.82),morning);
 float3 edge=lerp(float3(1.13,.455,.267),float3(1.55,1.21,.97),morning);
 c=lerp(c,lerp(edge,shadow,smoothstep(.48,.65,cloud+h*.069)),density*(.55+.42*g));
 if(palace.x>0){
    float3 disc=normalize(float3(-.134,.346,1));
    float angle=distance(disc,r);
    float bloom=exp(-angle*4.6);
    float band=h-.29-.084*sin(r.x*8+g*4+time*.16);
    float3 sunset=lerp(float3(.962,.223,.091),float3(.041,.027,.212),smoothstep(.043,.621,h));
    sunset+=.71*float3(.34,.091,.32)*exp(-abs(band)*9);
    sunset+=float3(.17,.48,.81)*pow(saturate(g),2)*smoothstep(.21,.61,h);
    c=lerp(c,sunset+.15*c,palace.z*.94*smoothstep(.02,.27,r.z));
    c+=float3(.52,.141,.034)*palace.z*(bloom+.59*exp(-angle*19)+1.14*(1-smoothstep(.084,.087,angle)));
 }
 return lerp(dawnHorizon(),c,smoothstep(-.019,.035,r.y));
}
// Cloud-light channels are the four continental lighting keys in cyclic order.
float3 periodColor(float3 noon,float3 sunset,float3 midnight,float3 dawnColor){
    return noon*cloudLight.x+sunset*cloudLight.y+midnight*cloudLight.z+dawnColor*cloudLight.w;
}
float3 lunarAxis(float east){
    return normalize(lerp(float3(-.365,.305,.91),float3(1,.335,.27),east));
}
float3 coastHorizon(float east){
    float3 horizonColor=periodColor(float3(.45,.67,.802),float3(1.12,.41,.225),
                                     float3(.038,.105,.186),float3(.89,.592,.547));
    return lerp(horizonColor,periodColor(float3(.89,.473,.37),float3(1.055,.284,.145),
                 float3(.166,.052,.123),float3(.803,.372,.37)),east);
}
float starLayer(float2 uv,float scale,float t){
    float2 tile=floor(uv*scale);
    float phase=hash(tile+18.3),hot=hash(tile);
    float2 delta=frac(uv*scale)-.14-.72*float2(phase,hash(tile+97));
    float d2=dot(delta,delta);
    return pow(hot,16)*exp2(-d2*146)*(.62+.38*sin(phase*71+t));
}
float3 windSky(float3 r){
    float y=saturate(r.y),east=smoothstep(3540,5190,eyeTime.x);
    float night=cloudLight.z;
    float3 rim=coastHorizon(east);
    float3 top=periodColor(float3(.019,.143,.37),float3(.044,.053,.199),
                           float3(.002,.006,.035),float3(.096,.21,.405));
    top=lerp(top,top*float3(1.35,.61,.85),east);
    float3 c=lerp(rim,top,1-exp(-y*4.21));
    float horizonMask=smoothstep(.002,.119,y);
    float2 starUV=r.xz/(1.08+y);
    float3 axis=lunarAxis(east);
    float3 moonTint=lerp(float3(.42,.86,1.17),float3(1.29,.235,.099),east);
    float d=distance(r,axis);
    float3 sunColor=periodColor(float3(1,.829,.56),float3(1,.38,.128),
                                 float3(0,0,0),float3(1,.62,.398));
    float alignment=saturate(dot(sun,r));
    c+=sunColor*(.46*pow(alignment,12)+2.22*pow(alignment,174)+
                 3.7*smoothstep(.9982,.9987,alignment));
    // A broken, inclined halo. It is attached to the lunar pole, with no screen-space drift.
    float3 tangent=normalize(cross(float3(0,1,0),axis));
    float2 orbUV=float2(dot(r,tangent),dot(r,cross(axis,tangent)));
    float2 ringP=float2(.95*orbUV.x+.312*orbUV.y,-.312*orbUV.x+.95*orbUV.y);
    float radius=lerp(.088,.132,east);
    float size=d/radius;
    float2 plane=ringP/float2(radius*2.04,radius*.416);
    float ring=length(plane);
    float foil=abs(ring-1);
    float angle=atan2(plane.y,plane.x+.00001);
    float gap=smoothstep(.043,.24,frac(angle*1.75+time*.003));
    float wire=.84*exp(-foil*88)+.37*exp(-abs(foil-.11)*161);
    wire+=.128*exp(-foil*15)*gap;
    float disk=1-smoothstep(.991,1.006,size);
    float maria=fb(orbUV*39)+.32*noise(orbUV*217);
    float limb=smoothstep(.52,1,size);
    float carved=distance(orbUV/radius,float2(.32,.19));
    float3 sphere=moonTint*(.68+.78*limb+.44*maria)*(.33+.67*smoothstep(.72,.81,carved));
    sphere+=moonTint*.72*exp(-abs(size-.988)*77);
    float power=.114+.125*cloudLight.y+night*.821+east*.69;
    c+=moonTint*(.216*exp(-2.96*max(0,size-1))+.086*exp(-.77*size))*power;
    c=lerp(c,sphere,disk*saturate(power+.12));
    c+=moonTint*wire*power*gap*step(0,dot(axis,r))*(ringP.y<0?1:1-disk);
    // Fine stars, a luminous magnetic curtain and a higher violet fold in the night sky.
    [branch]if(night>.001){
        float stars=starLayer(starUV,142,time*1.64)+.38*starLayer(starUV,256,time*1.1);
        float2 field=starUV*float2(4,1.8)+float2(.016*time,.001*time);
        float band=.238+.078*sin(field.x*3.1+field.y)+.127*fb(field*1.84);
        float height=y-band;
        float veil=exp(-abs(height)*lerp(42,8,smoothstep(-.034,.05,height)));
        float curtains=fb(field*float2(22,2)+float2(1.53*y,-.044*time));
        float filaments=noise(field*float2(103,1.7)+float2(y*3.57,0));
        float glow=veil*(.24+.93*curtains+.35*filaments)*(.42+.58*sin(field.x*.72+1.1));
        float3 rays=lerp(float3(.012,.64,.476),float3(.523,.095,.33),east);
        rays=lerp(rays,float3(.264,.147,.85),smoothstep(-.02,.16,height));
        c+=night*horizonMask*(1-disk)*(stars*float3(.764,.917,1.23)+rays*max(0,glow)*.37);
    }
    float2 p=r.xz/(y+.098)+float2(.013*time,.003*time)+eyeTime.xz*.00033;
    p.y*=1.28;
    float body=fb(p*.69+fb(p*.83)*.48);
    float layer=body*.79+.21*fb(p*3.6+body);
    float mask=smoothstep(.49,.648,layer)*horizonMask;
    float high=smoothstep(.552,.674,layer);
    float sunScatter=pow(alignment,8);
    float3 base=periodColor(float3(.27,.423,.622),float3(.24,.124,.265),float3(.012,.025,.078),float3(.33,.365,.553));
    float3 crest=periodColor(float3(1.42,1.39,1.33),float3(1.45,.602,.297),float3(.076,.136,.212),float3(1.25,.889,.781));
    float3 cloud=lerp(base,crest,high);
    cloud+=.173*sunColor*(1-high)*smoothstep(.63,.713,body);
    cloud+=sunColor*(.12+.77*sunScatter)*(1-high);
    cloud=lerp(cloud,cloud*float3(1.18,.71,.76),east);
    c=lerp(c,cloud,mask*(.898-.42*night-.17*east));
    float wisps=smoothstep(.518,.73,fb(p*float2(.47,4.37)+1.14*body));
    c=lerp(c,crest,.21*wisps*horizonMask);
    return lerp(rim,c,smoothstep(-.018,.045,r.y));
}
float3 sky(float3 r) {
 if(transit.w < -10)return windSky(r);
 if(dawn.x>0)return dawnSky(r);
 if(vault.x>1.5)return float3(.023,.047,.11);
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
 uint id=round(i.c.w*255);
 if(id==81||id==82){
    float span=smoothstep(-.64,1.94,v.x);
    float flick=time*(4.69+3.6*dawn.w)-v.x*1.94+i.a.w*.27;
    v.z+=span*sin(flick)*(.39+.18*dawn.w);
    v.y+=span*.068*cos(.68*flick);
 }
 float3 p=float3(dot(i.a,v),dot(i.b,v),dot(i.d,v));
 if(winter.x>0 && i.dye.a<0 && id==1)p.y-=max(i.p.y,0)*.61;
 if(id==69 || id==70){
    float wind=sin(1.5*time+p.z*.4+p.x*.36)+.32*sin(time*3.42+p.x*1.42);
    p.x+=wind*(id==69?.089:.064)*smoothstep(.0,.47,p.y);
    p.z+=.044*cos(time+p.y+p.z*.72)*smoothstep(.0,.47,p.y);
 }
 if(id==60){
   float t=saturate(-i.p.y/4.68);
   p.z+=t*(.21*sin(time*2.4+i.p.y*2.8+p.x*.62)-.24);
   p.x+=.28*t*t*sin(time*1.84+2.81*i.p.y+p.x*.76);
 }
 if(id==34) {
   float scale=smoothstep(3.5,15,i.p.y);
   p.x+=scale*(.164*sin(time*1.06+p.z*.31)+.079*sin(p.y*3.3+time*1.66));
 }
 if(id==24) {
   float fold=saturate(( .67*cosh(i.p.x*.382)-.67-i.p.y)*2.3);
   p.z+=fold*(.092*sin(i.p.x*3.6+time*3.7)+.061*sin(time*5+i.p.x*2));
 }
 if(transit.w < -10 && (id==1||id==102||id==103)){
   float wave=sin(p.x*.478+p.z*.273-time*1.743)+.53*sin(p.x*1.74-p.z*.62-time*2.42);
   float bend=max(0,i.p.y);
   p.xz+=float2(.154,.066)*bend*bend*(.73+wave);
   p.y-=bend*.027*wave*wave;
 }
 if((id>=176&&id<=186)||id==199){
    // Bend the branch and its foliage with the same wave and a fixed root.
    float3 root=float3(i.a.w,i.b.w,i.d.w);
    float h=max(0,p.y-root.y);
    float gust=sin(time*1.174+root.x*.32+root.z*.43)+.53*sin(time*1.83-root.x*.21);
    float flutter=sin(dot(p,float3(1.8,.86,.72))+time*3.27);
    float bend=.011*h*gust+.049*flutter*smoothstep(.11,1.85,h);
    p.xz+=float2(.90,.43)*bend*(1+.77*weather.y);
 }
 if(id==190||id==191||id==202){
    float drop=max(0,-i.p.y);
    p.xz+=drop*float2(.042,.016)*sin(time*1.82+i.a.w*.43+i.d.w);
 }
 if(id==104||id==105){
   float sway=sin(time*1.56+p.x*.62+p.z*.37)+.38*sin(time*3.29+p.x*1.73);
   p.xz+=float2(.083,.044)*sway*smoothstep(1.9,6.7,i.p.y);
   if(id==105)p.y+=.036*sin(3.61*time+p.x*3+p.z);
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
 // Terrain uses normal magnitude for its interpolated road mask.
 if(round(i.c.w*255)==100)o.corner.x=saturate(length(i.n)-1);
 if(round(i.c.w*255)==15){
    float3 pivot=float3(i.a.w,i.b.w,i.d.w);
    o.wp=pivot+normalize(rightRay.xyz)*i.p.x*length(i.a.xyz)+normalize(upRay.xyz)*i.p.y*length(i.b.xyz);
 }
 o.p=mul(float4(o.wp,1),vp);
 o.n=normalize(float3(dot(i.a.xyz,i.n),dot(i.b.xyz,i.n),dot(i.d.xyz,i.n))+1e-7);
 o.id=round(i.c.w*255);
 o.col=float4(i.c.xyz*(o.id==11||o.id==0||o.id==1||o.id==2||o.id==7||o.id==12||o.id==15||o.id==19||o.id==20||o.id==31||o.id==35||o.id==36?i.dye.rgb:1),i.dye.a);
 if(o.id>=128&&o.id<208){
    // UV and base occlusion in NORMAL. Signed local normal in RGB8.
    float3 local=i.c.xyz*2-1;
    float3 r0=i.a.xyz,r1=i.b.xyz,r2=i.d.xyz;
    float3 inv=1/max(r0*r0+r1*r1+r2*r2,.000001);
    float3 normal=local*inv;
    o.n=normalize(float3(dot(r0,normal),dot(r1,normal),dot(r2,normal)));
    o.corner=i.n.xy;
    o.col.rgb=i.n.z*i.dye.rgb;
 }
 if(o.id==69||o.id==78)o.col.rgb*=i.dye.rgb;
 if(o.id==17||o.id==18)o.col=i.dye;
 if(o.id==40){o.corner=i.p.xz; o.col=i.dye;}
 if(o.id==59)o.corner=float2(i.p.x,sqrt(saturate(-i.p.y)));
 if(o.id==47||o.id==51)o.col.rgb=i.dye.rgb;
 if(o.id==48){o.col.rgb*=i.dye.rgb;o.corner=float2(i.p.x,i.p.z/4.42);}
 if((o.id==43||o.id==44)&&i.dye.g<.999){
    float intensity=max(i.c.r,max(i.c.g,i.c.b));
    o.col.rgb=i.dye.rgb*intensity;
 }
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
// Subterranean light is shared by the direct view and the reflected pass.
float3 vaultLight(Pixel i,float3 v){
 float3 p=i.wp,n=normalize(i.n);
 if(dot(n,v)<0)n=-n;
 float3 base=i.col.rgb;
 float side=saturate((p.x-30)*.21+.5);
 float2 map=p.xz+float2(.56,1.19)*p.y;
 float vein=noise(map*2.21);
 float facet=fb(map*1.04+vein*.42);
 float3 blue=float3(.041,.49,.78);
 float3 lilac=float3(.45,.094,.78);
 float3 skyLight=lerp(lerp(blue,lilac,.5+.5*sin((p.z-74)*.183)),float3(.058,.4,.84),smoothstep(100,119,p.z));
 float3 lamp=float3(1.0,.34,.075);
 float3 key=normalize(float3(-.41,.82,-.47));
 float edge=pow(1-saturate(dot(n,v)),3);
 float gleam=pow(saturate(dot(n,normalize(v+key))),27);
 float3 albedo=base*base;
 float ring=smoothstep(107,125,p.z);
 float offset=abs(p.z-74);
 offset=min(offset,min(abs(p.z-90),abs(p.z-105)));
 float bronze=1-smoothstep(0,5,offset);
 float3 torch=lamp*bronze;
 float3 c;
 if(i.id==41){
   float2 caustic=map*.93+float2(.081,-.11)*time;
   float ray=abs(noise(caustic*2.31+sin(.86*time+map.x))+.86*noise(caustic*1.34+.18*time)-.94);
   float light=.21+.79*saturate(dot(n,key)*.5+.56);
   float seam=smoothstep(.38,.71,facet);
   c=albedo*(skyLight*1.44+.13+torch*.66)*light*(.13+seam*.78);
   c+=edge*skyLight*.058+skyLight*gleam*.34;
   c+=float3(.04,.49,.63)*(.25+.94*(1-smoothstep(.003,.069,ray)))*exp(-abs(p.y)*.71)*(.3+.72*vein);
   c*=1-.41*smoothstep(6,14,p.y);
   if(orrery.w>0){
      float3 space=p-float3(31.7,5.8,125.6);
      float arc=atan2(space.x,space.z);
      float lat=space.y/max(.1,length(space));
      float ribbon=.29*sin(arc*3.4+.39*time)+.15*sin(arc*6-.36*time)+.48;
      float lace=exp(-abs(lat-ribbon)*5.1);
      float comb=.51+.49*noise(float2(arc*64+.61*time,lat*3+.51*time));
      float3 color=lerp(float3(.014,.86,.74),float3(.446,.061,.83),saturate(.5+.58*sin(arc*4+time*.36)+lat*.31));
      float starlight=pow(saturate(noise(map*3.94)),19);
      float f=orrery.w*smoothstep(-.39,.26,lat);
      c=lerp(c,float3(.004,.009,.052)+lace*color*comb*.46+starlight*.75,.85*f);
   }
 }else if(i.id==48){
    float tip=saturate(i.corner.y);
    float rib=abs(i.corner.x);
    float sparkle=noise(map*17+time*.22);
    float vein=pow(saturate(.5+.5*cos(27*tip+4*rib+1.27*time)),11);
    float3 coat=lerp(albedo*.22,albedo*1.17,saturate(.16+tip*.88+.21*vein));
    float3 hot=lerp(float3(1,.46,.08),float3(.76,.89,1),tip);
    c=.78*coat+hot*(edge*.27+gleam*1.14+.041*sparkle+.26*pow(tip,5))+.18*albedo*vein;
 }else if(i.id==50){
    float2 d=p.xy-float2(31.7,6.04);
    float grain=fb(d*.91+float2(.09,.15)*time);
    c=lerp(float3(.003,.008,.033),float3(.033,.086,.19),grain*grain);
    c+=float3(.008,.029,.066)*pow(.5+.5*sin(6.24*length(d)+1.37*grain),7);
 }else if(i.id==51){
    c=albedo*(1.38+.28*sin(.72*time+1.9*p.y))+.042*edge;
 }else if(i.id==42){
   float d=saturate(dot(n,key)*.57+.52);
   float flicker=.54+.46*sin(p.y*7.14+time*1.44+map.x*.48+vein);
   c=albedo*(.44+1.74*d*d+flicker*.24+edge*1.68)+gleam*1.97;
   c+=base*.43*pow(flicker,4);
 }else if(i.id==47){
   c=albedo*(1.97+.34*sin(2.3*time));
 }else if(i.id==43||i.id==7){
   c=albedo*(2.11+.31*sin(.7*p.x+2.1*time));
   if(i.id==43)c*=1-.58*ring;
 }else{
   float metal=i.id==44||i.id==6?1:0;
   float3 halfRay=normalize(normalize(float3(.71,.9,-.77))+v);
   float spec=pow(saturate(dot(n,halfRay)),32);
   float3 direct=skyLight*(.27+.86*saturate(dot(key,n)))+float3(.92,.56,.31)*(.19+.64*saturate(dot(n,normalize(float3(.27,.6,-.91)))));
   c=albedo*(direct+.17+torch*.42+metal*.34)+(.18+metal)*(.54*gleam+1.03*spec+.16*edge);
   if(i.id==46)c*=.82+.33*facet;
 }
 float3 core=float3(31.7,5.1,125.6)-p;
 c+=lamp*(.21+vault.z*.41)*albedo*ring/(1+.062*dot(core,core));
 if(i.id==44||i.id==42)c*=1-.35*ring;
 float d=distance(p,eyeTime.xyz);
 float3 mist=lerp(float3(.036,.102,.217),float3(.163,.078,.26),smoothstep(99,129,p.z));
 return lerp(c,mist,.87*smoothstep(4,47,d));
}
float3 atlasLight(Pixel i,float3 v) {
 float3 p=i.wp,n=normalize(i.n);
 if(dot(n,v)<0)n=-n;
 float3 c=i.col.rgb;
 float3 light=normalize(float3(-.57,.84,-.38));
 float edge=pow(1-saturate(dot(n,v)),3);
 float d=saturate(dot(light,n));
 float spec=pow(saturate(dot(n,normalize(light+v))),32);
 float rim=saturate(dot(n,normalize(float3(.3,.82,.54))));
 float3 metal=float3(1,.56,.18);
 uint m=i.id;
 if(m==75||m==54||m==6||m==44||m==63){
     float fleck=noise(float2(p.x+.27*p.y,p.z+.63*p.y)*28);
     float gleam=pow(.5+.5*cos(p.x*1.3+p.y*.53-time*.46),4);
     return c*c*(.18+.75*d+.16*fleck+.31*gleam)+metal*(.091+edge*.69+spec*1.67)+rim*.21;
 }
 if(m==76||m==53)return c*c*(.48+1.27*d)+float3(.091,.24,.39)*(.61*edge+spec+.37*rim);
 if(m==78)return c*c*(1.27+1.11*d)+float3(.23,.41,.55)*(edge+.65*spec);
 if(m==77)return c*c*1.31;
 if(m==7||m==55||m==51||m==43||m==68||m==73)return c*c*2.35;
 float3 col=c*c*(float3(.37,.42,.67)+float3(1.28,1.04,.71)*d);
 if(m==42)col+=c*c*(.49+.53*rim);
 if(m==69)col+=float3(.48,.047,.133)*(.7+n.y*.24);
 return col+float3(.047,.209,.356)*edge+float3(.143,.16,.21)*rim;
}
float3 dawnLight(Pixel i,float3 v){
 float3 p=i.wp,n=normalize(i.n);
 if(dot(n,v)<0)n=-n;
 float dist=distance(p,eyeTime.xyz);
 float2 uv=abs(n.y)>.63?p.xz:float2(p.x+p.z*.79,p.y);
 float grain=noise(uv*32);
 float pat=fb(uv*1.73+grain*.04);
 float3 base=i.col.rgb;
 float shine=0;
 if(i.id==52){
    float2 block=uv*float2(1.14,2.23);
    block.x+=.5*floor(block.y);
    float2 edge=abs(frac(block)-.5);
    float mortar=smoothstep(.448,.5,max(edge.x,edge.y));
    base*=.891+.17*pat+.046*grain-.145*mortar*(1-smoothstep(18,44,dist));
 }
 if(i.id==53) {
    float tile=.5+.5*cos(20*p.y+pat*.52);
    base*=.86+.3*tile;
    shine=.37;
 }
 if(i.id==54||i.id==6)shine=1;
 if(i.id==60)base*=.81+.22*grain+.097*sin(7*i.corner.x+.9*time);
 if(i.id==57) {
    float strata=fb(uv*float2(.68,2.8)+pat*.67);
    base*=.57+.79*strata;
    base=lerp(base,float3(.085,.312,.299),smoothstep(.57,.78,pat+.23*n.y));
 }
 if(i.id==58) {
    base*=.61+.67*pat+.106*grain;
    n=normalize(n+float3(.12,.46,.08));
 }
 float3 key=normalize(float3(-.74,.52+dawn.y*.31,-.39));
 float shadow=pcf(p,n);
 float fill=.59+.41*shadow;
 float diff=saturate(dot(n,key)) * fill;
 float fresnel=pow(1-saturate(dot(n,v)),3);
 float spec=pow(saturate(dot(n,normalize(v+key))),32);
 float3 ambient=lerp(float3(.16,.197,.426),float3(.221,.328,.511),dawn.y);
 float3 direct=lerp(float3(1.39,.612,.302),float3(1.65,1.14,.697),dawn.y);
 float3 c=base*base*(ambient*(.71+.236*n.y)+direct*diff);
 c+=fresnel*float3(.172,.29,.541)*(.196+shine);
 c+=shine*(base*base*.36+spec*direct*1.25);
 c+=float3(.85,.315,.089)*base*pow(saturate(dot(n,normalize(float3(-.6,.3,.61)))),3)*.5;
 if(i.id==81||i.id==82){
    float scales=.5+.5*cos(i.corner.y*127+2.69*sin(i.corner.x*87));
    c=base*base*(.51+diff*1.12+.089*scales)+base*fresnel*.43;
    c+=spec*.57+float3(.083,.206,.328)*fresnel;
    if(i.id==82)c+=base*base*.56+spec*.81;
 }
 if(i.id==55||i.id==7||i.id==23||i.id==43||i.id==51)c=base*base*2.71;
 if(i.id==44)c+=base*base;
 if(i.id==59) {
    float2 water=i.corner;
    float flow=noise(float2(water.x*10,water.y*14-time*4));
    float foam=noise(float2(water.x*48+flow,water.y*35-time*8));
    float lace=smoothstep(.33,.78,foam*.42+flow*.58+.25*exp(-abs(p.y)*.89));
    c=lerp(float3(.057,.337,.494),float3(.857,1.27,1.59),lace);
 }
 [unroll]for(int j=0;j<3;j++){
    float3 tone=j==0?float3(.064,.9,.91):j==1?float3(.72,.19,1):float3(1,.415,.057);
    float3 d=p-flares[j].xyz-float3(0,8.72,0);
    c+=tone*(.35+flares[j].w*2.68)*base/(1+.19*dot(d,d));
 }
 [branch]if(dawn.x>1.5){
    float night=1-smoothstep(.08,.96,dawn.y);
    float pulse=.5+.5*sin(2.9*time-p.y*1.7);
    float3 moon=float3(.154,.273,.79);
    c*=lerp(float3(1,.98,1),float3(.36,.296,.651),night);
    if(i.id==67) {
        float w=fb(float2(uv.x*6,uv.y*1.2)+.84*pat);
        c*=.76+.69*w;
        c+=float3(.191,.051,.109)*fresnel;
    }
    if(i.id==68)c=base*base*(1.94+.91*pulse+night*.51);
    if(i.id==69||i.id==71){
        float petals=smoothstep(1.08,5.6,p.y);
        float local=fb(p.xz*.39+p.y*.14);
        float edge=pow(1-saturate(dot(n,v)),3);
        float light=.19+.22*n.y+.25*pat+.33*shadow+.34*local;
        float3 flower=lerp(base*base,float3(1,.42,.65),.13);
        float3 bud=lerp(flower,float3(.43,.082,.27),petals*(1-dawn.z)*.55);
        float hue=smoothstep(.23,.75,local+.14*n.y);
        bud*=lerp(float3(.786,.209,.63),float3(1.19,.782,.9),hue);
        c=bud*light*(.76+.48*dawn.z)*lerp(.64,1,petals);
        c+=float3(.181,.022,.062)*edge+float3(.176,.071,.096)*pow(saturate(n.y),4);
        if(i.id==71)c=base*base*1.68;
    }
    if(i.id==70||i.id==72){
        float g=fb(p.xz*.63);
        c+=float3(.017,.074,.046)*(.43+.88*g);
        c*=.89+.33*pat;
    }
    if(i.id==73)c=float3(2.96,1.18,.193)*(.72+.41*n.y+.17*pulse);
    float tree=exp(-length(p.xz-float2(0,106))*.107);
    c+=base*float3(.47,.161,.23)*tree*(.23+.74*night);
    if(i.id==55||i.id==7)c=base*base*1.98;
    if(i.id==74)c=base*base*1.37+float3(.002,.11,.23)*fresnel;
    float3 farTint=lerp(float3(.671,.696,.982),moon*.53,night);
    farTint=lerp(farTint,lerp(float3(1.26,.673,.467),float3(.294,.097,.246),night),
                  1-smoothstep(-9,18,p.y));
    float fog=saturate(1-exp(-dist*.0032-dist*dist*.000045)+.89*smoothstep(2,32,-p.y));
    return lerp(c,farTint,fog);
 }
 float fog=1-exp(-dist*.0026-.000039*dist*dist);
 float3 haze=lerp(float3(.462,.241,.376),float3(.49,.647,.815),dawn.y);
 haze=lerp(haze,dawnHorizon(),.35*(1-smoothstep(0,17,p.y)));
 c*=.84+.16*smoothstep(.01,.81,abs(p.y));
 return lerp(c,haze,.812*fog);
}
// Shared stone, stained glass and metal response for the direct view and mirror.
float3 palaceLight(Pixel i,float3 v) {
 float3 p=i.wp, n=normalize(i.n);
 if(dot(n,v)<0)n=-n;
 float amount=palace.z;
 float depth=smoothstep(-1.36,3.5,p.z);
 float3 base=i.col.rgb;
 float2 uv=float2(p.x+.71*p.z,p.y+.35*p.z);
 float grit=noise(uv*51);
 float stone=fb(uv*.98);
 float edge=pow(1-saturate(dot(n,v)),3);
 float3 key=normalize(float3(-.62,.89,-.52));
 float spec=pow(saturate(dot(n,normalize(v+key))),35);
 if(i.id==66){
    float2 w=p.xz*float2(.69,1.73)+time*float2(.04,.42);
    float glitter=noise(w*4.7);
    float3 sea=lerp(float3(.009,.129,.287),float3(.127,.541,.63),fb(w*.17));
    float3 ray=reflect(-v,normalize(float3(.14*noise(w),1,.11*glitter)));
    return lerp(sea,dawnSky(ray),.12+.7*edge)+pow(glitter,24)*.35;
 }
 if(i.id>=52 && i.id<=60 && p.z<-.74)return dawnLight(i,v);
 float3 toSun=float3(0,8,31.7)-p;
 float3 toKey=normalize(toSun+.001);
 float radius=length(toSun);
 float3 azure=float3(.19,.44,.98);
 float3 gold=float3(1,.454,.128);
 float3 rose=float3(1,.137,.176);
 float3 tint=lerp(azure,rose,.45+.44*sin(.53*p.z+p.x*.14));
 float falloff=1/(1+.019*radius*radius);
 float theater=.5+.5*sin(p.z*.7854);
 float transmission=pow(saturate(cos((p.z+1.4*p.y-.37*p.x)*.7854)),3);
 float3 keyLight=lerp(float3(1.45,1.02,.67),float3(.42,.264,.177),depth);
 float3 ambient=lerp(float3(.36,.401,.6),float3(.125,.139,.304),depth);
 float3 lit=ambient*(.81+.185*n.y)+keyLight*saturate(dot(n,key));
 float3 projected=tint*transmission*(.2+.75*theater)*smoothstep(.2,7.2,abs(p.x));
 lit+=depth*(projected+azure*(.041+.15*edge));
 lit+=float3(1,.532,.171)*(amount*.94+.31)*(.28+falloff*2.1)*(.18+.92*saturate(dot(n,toKey)));
 float3 color=base*base*lit;
 if(i.id==61 || i.id==62) {
    float m=pow(saturate(.5+.5*sin(uv.y*6+uv.x*1.6+stone*15)),12);
    color*=.793+.28*stone+.107*grit-.143*m;
    color+=.079*spec+.021*edge;
    if(i.id==62)color+=float3(.016,.014,.037);
 }
 if(i.id==63 || i.id==6 || i.id==54 || i.id==44){
    float gloss=pow(saturate(dot(reflect(-v,n),float3(.33,.6,-.721))),14);
    color+=base*base*(.19+.21*stone+.37*edge)+float3(1,.74,.34)*(1.36*gloss+1.1*spec);
 }
 if(i.id==65 || i.id==64 || i.id==7 || i.id==55 || i.id==43 || i.id==51) {
    float facet=fb(uv*3.61+grit*.42);
    float vein=smoothstep(.12,.86,facet);
    float strength=i.id==65?.609+1.34*vein:1.78;
    color=base*base*strength*(.77+.28*grit+.24*edge);
    if(p.z>30)color*=.91+amount*.21;
 }
 [unroll]for(int k=0;k<2;k++){
    float3 d=p-flares[k].xyz;
    float3 hue=k==0?float3(.067,.87,1):float3(1,.33,.047);
    color+=base*hue*(.14+1.98*flares[k].w)/(1+dot(d,d));
 }
 float3 rim=lerp(float3(.011,.026,.074),float3(.058,.047,.101),stone);
 color+=rim*edge + gold*(.032+amount*.058)*falloff;
 if(i.id==63||i.id==54)color*=float3(.81,.62,.42);
 float dist=distance(eyeTime.xyz,p);
 float haze=1-exp(-dist*.0064);
 return lerp(color,lerp(float3(.043,.046,.151),float3(.266,.114,.154),amount*.64),haze);
}
float3 palaceFloor(Pixel i,float3 v){
 float2 p=i.wp.xz;
 float interior=smoothstep(-.64,1.7,p.y);
 float tex=fb(p*float2(.99,1.89));
 float vein=pow(.5+.5*sin(3.41*p.x+p.y*4.3+tex*14),12);
 float grit=noise(p*27);
 float2 cell=abs(frac(p*.6667)-.5);
 float grout=smoothstep(.486,.499,max(cell.x,cell.y));
 float3 stone=lerp(float3(.454,.306,.21),float3(.033,.064,.139),interior);
 stone*=.68+.35*tex+.11*grit+.27*vein-.37*grout;
 float stripe=abs(p.x);
 float border=max(1-smoothstep(.025,.048,abs(stripe-2.17)),1-smoothstep(.012,.034,abs(stripe-2.48)));
 float2 inlay=float2(stripe-2.324,frac(p.y*1.8)*.556-.278);
 border=max(border,1-smoothstep(.011,.027,abs(abs(inlay.x)+abs(inlay.y)*.5-.096)));
 float2 delta=p-float2(0,20.4);
 float radial=length(delta);
 float a=atan2(delta.x,delta.y+.00001);
 float star=2.35+1.28*pow(.5+.5*cos(a*8),3);
 border=max(border,1-smoothstep(.018,.046,min(abs(radial-4.06),abs(radial-star))));
 border=max(border,1-smoothstep(.012,.038,min(abs(radial-3.88),abs(radial-1.53))));
 border=max(border,smoothstep(.966,.99,cos(a*32))*(1-smoothstep(.15,.29,abs(radial-3.58))));
 float3 brass=float3(.95,.511,.124)*(.63+palace.z*1.28+grit*.35);
 float4 screenPos=mul(float4(i.wp,1),vp);
 float2 uv=screenPos.xy/screenPos.w*float2(.5,-.5)+.5;
 float2 ripple=float2(tex-.41,grit-.5)*.0025;
 float2 spread=float2(.00083,.0027);
 float3 reflected=hdr.SampleLevel(linearClamp,uv+ripple,0).rgb*.53;
 reflected+=hdr.SampleLevel(linearClamp,uv+ripple+spread,0).rgb*.235;
 reflected+=hdr.SampleLevel(linearClamp,uv+ripple-spread,0).rgb*.235;
 float slant=pow(1-saturate(v.y),3);
 float fresnel=lerp(.19,.37,interior)+slant*.394;
 float3 color=lerp(stone,reflected*float3(.83,.92,1),fresnel);
 float2 shade=abs(p)-float2(6.89,0);
 shade.y=frac(p.y/8+.5)*8-4;
 color*=1-.63*exp(-dot(shade,shade)/2.15);
 float light=pow(saturate(.45+.55*sin(.84*p.y+1.71*p.x)),6);
 color+=float3(.42,.119,.27)*light*interior*.19;
 color+=float3(.741,.371,.137)*palace.z*exp(-abs(p.x)*.61)*smoothstep(.2,24,p.y);
 return lerp(color,brass,.81*border);
}
// The same source layers supply the ground, settlement meshes and reflected scenery.
float3 sceneryTile(float2 uv,float layer){
 return vistaTex.Sample(vistaWrap,float3(uv,layer)).rgb;
}
float3 vistaColor(Pixel i){
 float3 n=normalize(i.n);
 float3 c=sceneryTile(i.corner,i.id-128);
 if(i.id==160){
    // Project a second, metre-scale rock pattern over the full cliff UVs.
    float3 p=i.wp*.148;
    float3 weight=pow(abs(n),4);
    weight/=max(.001,dot(weight,float3(1,1,1)));
    float3 detail=sceneryTile(p.zy,35)*weight.x+sceneryTile(p.xz,35)*weight.y+sceneryTile(p.xy,35)*weight.z;
    float moss=smoothstep(.39,.88,n.y+.28*(detail.g-.5));
    float3 slate=c*float3(.83,.966,1.078)*(.49+detail*1.14);
    float3 cover=sceneryTile(p.xz*.68,33)*float3(1.07,1.32,1.15);
    c=lerp(slate,cover,moss*.87);
 }else{
    c*=1.15;
    if(i.id==135||i.id==148)c*=float3(.71,.94,1.19);
    if(i.id==133||i.id==157||i.id==140)c*=float3(1.02,1.,.974);
 }
 return c*i.col.rgb;
}
float3 marketStone(float3 p){
 float lane=abs(p.x+4);
 float2 q=float2(lane,p.z-75);
 float3 tile=sceneryTile(q*.211,39)*float3(1.36,1.35,1.37);
 float3 spine=sceneryTile(q/4.5,37)*float3(1.32,1.39,1.49);
 float3 bands=sceneryTile(q*float2(.74,.38),36)*float3(.70,.86,1.13);
 float3 inlay=sceneryTile(q*.36,38)*float3(1.12,1.19,1.29);
 float aa=max(.008,fwidth(lane)*.64);
 float3 c=lerp(spine,tile,smoothstep(2.25-aa,2.25+aa,lane));
 c=lerp(c,inlay,smoothstep(3.4,3.5,lane));
 float stripe=abs(lane-2.64);
 c=lerp(c,bands,1-smoothstep(.36-aa,.36+aa,stripe));
 float brass=(1-smoothstep(.019,.019+aa,abs(stripe-.36)))*saturate(.046/aa);
 return lerp(c,float3(.86,.66,.343),brass);
}
// Material 176-183 and 199 contain leaf masks. Sample the same coverage in all four passes.
bool leafCard(uint id){return (id>=176&&id<=183)||id==199;}
struct LeafDepth {
 float4 p:SV_Position;
 float2 uv:TEXCOORD0;
 nointerpolation uint id:MAT;
};
LeafDepth crownVS(Input i){
 LeafDepth o;
 o.p=shadowVS(i); o.uv=i.n.xy; o.id=round(i.c.w*255);
 return o;
}
LeafDepth shelterVS(Input i){
 LeafDepth o=crownVS(i);
 o.p=rainVS(i);
 return o;
}
void crownDepth(LeafDepth i){
 if(leafCard(i.id))clip(groveTex.Sample(vistaWrap,float3(i.uv,i.id-176)).a-.395);
}

float4 grovePS(Pixel i):SV_Target {
 uint id=i.id;
 float4 sampleColor=groveTex.Sample(vistaWrap,float3(i.corner,id-176));
 bool leaf=leafCard(id);
 if(leaf)clip(sampleColor.a-.395);
 float3 p=i.wp,n=normalize(i.n),ray=eyeTime.xyz-p;
 float d=length(ray);
 float3 v=ray/max(.001,d);
 bool continent=transit.w < -10;
 float east=smoothstep(3540,5190,eyeTime.x);
 float3 c=sampleColor.rgb*i.col.rgb;
 if(leaf){
    if(id==179)c*=float3(1.2,1.41,1.53);
    else if(id==181||id==182||id==183||id==199)c*=1.55;
    else c*=1.145;
 }else if(id>=184&&id<=186){
    c=sampleColor.rgb*float3(.93,.924,1);
    if(id==186)c*=float3(1.29,1.51,1.7);
 }else c*=1.18;
 float shadow=pcf(p,n);
 float lambert=dot(n,sun);
 float3 lightColor=lerp(float3(.24,.41,.81),float3(1.39,1.169,.86),day);
 lightColor=lerp(lightColor,float3(1.68,.594,.224),.89*dusk())*(1-.73*weather.y-.23*weather.x);
 float3 ambient=lerp(float3(.16,.131,.31),float3(.306,.387,.565),day);
 ambient*=lerp(float3(1,1,1),float3(.58,.76,.92),weather.y);
 if(continent){
    ambient=periodColor(float3(.284,.399,.541),float3(.19,.205,.38),
                        float3(.048,.097,.196),float3(.211,.317,.482));
    lightColor=periodColor(float3(1.03,.925,.716),float3(1.35,.537,.224),
                           float3(.094,.322,.544),float3(1.04,.644,.471));
    ambient=lerp(ambient,ambient*float3(1.32,.712,.949),east);
    lightColor=lerp(lightColor,lightColor*float3(1.28,.749,.787),east);
 }
 if(!continent&&winter.x>0&&i.col.a<0)
    c=lerp(c,float3(.849,.937,1.03),winter.x*snowLayer(p,n,leaf?2:id,.48));
 float glow=0;
 if(id==190||id==191){
    glow=smoothstep(.44,.91,sampleColor.r)*(.19+.71*sampleColor.g);
    c*=float3(1.1,.793,.556);
 }
 if(id==202){
    glow=max(sampleColor.a*1.24,smoothstep(.42,.79,sampleColor.r)*.7);
    c*=float3(1.06,.86,.77);
 }
 if(id==200||id==203||id==205)glow+=sampleColor.a*.78;
 float facing=leaf?saturate(lambert*.66+.36):saturate(lambert);
 float3 lighting=ambient*(.75+.29*n.y)+lightColor*(facing*shadow);
 if(leaf){
    float through=pow(saturate(dot(-v,sun)),4);
    lighting+=ambient*.36+lightColor*(.066+(.39*through+.17*saturate(-lambert))*shadow);
    lighting*=.85+.25*saturate(n.y);
 }else{
    lighting+=float3(.11,.135,.17)*(.57+.43*day);
 }
 float3 color=c*c*lighting;
 color+=glow*float3(1.21,.426,.075)*(1.54-.72*day);
 if(!continent){
    if(d<42 && (leaf||id>=187)){
       [unroll] for(int j=0;j<8;j++){
          float3 delta=flares[j].xyz-p;
          color+=c*float3(.61,.32,.121)*flares[j].w/(1+dot(delta,delta));
       }
    }
    color=lerp(color,hazeColor(),veil(p,d));
 }else{
    float fog=1-exp(-max(0,d-16)*(.00016+.000238*saturate((365-p.y)/342)));
    color=lerp(color,coastHorizon(east),fog);
 }
 return float4(color,1);
}
float4 mirrorPS(Pixel i):SV_Target{
 if(i.id>=176&&i.id<208)return grovePS(i);
 if(i.id>=128&&i.id<176)i.col.rgb=vistaColor(i);
 if(palace.x>0)return float4(palaceLight(i,normalize(eyeTime.xyz*float3(1,-1,1)-i.wp)),1);
 if(dawn.x>0)return float4(dawnLight(i,normalize(eyeTime.xyz*float3(1,-1,1)-i.wp)),1);
 if(vault.x>1.5)return float4(vaultLight(i,normalize(eyeTime.xyz*float3(1,-1,1)-i.wp)),1);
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
 if(dawn.x>0){
    float3 depthColor=lerp(float3(.007,.057,.152),float3(.013,.23,.267),dawn.y);
    float3 sea=lerp(depthColor,reflection*float3(.83,.936,1.08),.295+.68*fresnel);
    float2 rip=q*float2(1.94,5.71)+.16*time;
    float sparkle=pow(saturate(noise(rip)+.22*b),17);
    sea+=float3(.164,.579,.648)*sparkle*.31;
    float3 west=normalize(float3(-.71,.115+.16*dawn.y,.78));
    sea+=float3(1.31,.588,.24)*pow(saturate(dot(ray,west)),150)*(.41+.79*noise(rip));
    // Race buoys and tide rings use the same XZ coordinates as helm collision checks.
    [branch]if(dawn.x>.68 && dawn.x<.74){
       float4 keel=tracks[0], finish=tracks[1];
       float radial=length(q);
       float2 flow=q*float2(.28,.39)+time*float2(.067,.13);
       float shimmer=noise(flow+float2(b,a)*.37);
       float lagoon=saturate(.25+shimmer*.89+.28*cos(radial*.17));
       float3 deep=lerp(float3(.009,.066,.137),float3(.021,.294,.309),lagoon);
       float3 col=lerp(deep,sea,.24+.44*fresnel);
       col+=float3(.13,.38,.44)*(1-smoothstep(.012,.103,veins))*lagoon*.43*fade;
       col+=float3(.82,.77,.56)*sparkle*(.27+shimmer)*fade;
       float2 d=q-keel.xy;
       float2 bearing=float2(sin(keel.z),cos(keel.z));
       float aft=-dot(d,bearing);
       float side=abs(dot(d,bearing.yx*float2(-1,1)));
       float wake=abs(side-.71-.215*aft-.29*a);
       col+=float3(.48,.84,1.12)*(exp(-wake*4)*.97+exp(-side*1.46)*.64)
         *saturate(aft-.24)*exp(-.197*max(aft,0))*keel.w*(.68+shimmer);
       if(finish.z>0){
           float r=length(q-finish.xy);
           float ring=exp(-abs(r-finish.z)*4.31);
           col+=float3(.15,1.35,1.46)*(ring*.86+.21*exp(-abs(r-frac(time*.56)*finish.z)*4.18));
       }
       [unroll]for(int k=0;k<3;++k){
           float4 eddy=tracks[2+k];
           float2 rel=q-eddy.xy;
           float r=length(rel);
           if(eddy.z>0 && r<eddy.z*1.45){
              float stripe=sin(r*5.7+atan2(rel.y,rel.x)*3-time*6.5+.51*a);
              float amt=1-smoothstep(.13,eddy.z,r);
              col=lerp(col,float3(.067,.008,.19),amt*.94);
              col+=float3(1.24,.103,.046)*(.86*exp(-abs(r-eddy.z)*7)+amt*pow(saturate(stripe),3));
           }
       }
       col+=float3(.31,.88,.86)*exp(-abs(radial-105)*1.41);
       return lerp(col,dawnHorizon()*.78,smoothstep(91,203,dist));
    }
    [branch]if(dawn.x>.81 && dawn.x<.87){
       float morning=1-smoothstep(.04,.94,dawn.z);
       float night=smoothstep(1.01,1.99,dawn.z);
       float3 shoal=lerp(float3(.055,.183,.242),float3(.009,.36,.328),morning);
       shoal=lerp(shoal,float3(.025,.048,.253),night);
       float mist=fb(q*.22+float2(time*.07,time*.12));
       float3 water=lerp(shoal,sea,.29+.43*smoothstep(11,30,dist));
       water*=.76+.29*mist;
       float3 gleam=lerp(float3(1.12,.53,.212),float3(.23,.9,.96),morning);
       gleam=lerp(gleam,float3(.33,.48,1.12),night);
       float band=exp(-abs(q.x+.57*q.y-1.5+1.21*a)*.39);
       water+=gleam*(.21+.69*band)*pow(saturate(noise(q*float2(.81,2.99)+b)+.33*a),7);
       water+=gleam*.082*(1-smoothstep(.008,.06,veins))*(1-smoothstep(11,24,dist));
       [unroll]for(int j=0;j<3;++j){
           float4 pond=tracks[j];
           float2 local=q-pond.xy;
           float r=length(local);
           if(pond.z>0 && r<3.4){
               float phase=frac(time*.67+j*.23);
               float glimmer=exp(-abs(r-pond.z)*12)*(.44+.19*sin(time*3.7-j));
               float wave=exp(-abs(r-phase*2.81)*7)*(1-phase);
               water+=lerp(float3(.53,.71,.88),gleam,pond.w)*(.48*wave+glimmer);
               float2 fish=local-float2(cos(time*1.43+j),sin(time*1.43+j)*.67)*.59;
               float2 axis=float2(-sin(time*1.43+j),cos(time*1.43+j));
               water*=1-.5*exp(-pow(abs(dot(fish,axis))*1.73,2)-pow(abs(dot(fish,axis.yx*float2(-1,1)))*5,2));
           }
       }
       float4 lineTip=tracks[3];
       if(lineTip.z>0){
           float r=length(q-lineTip.xy);
           float f=frac(time*1.19);
           water+=float3(.29,.91,1.3)*exp(-abs(r-(.23+1.71*f))*16)*(1-f)*lineTip.z;
           float s=lineTip.w;
           water+=float3(.61,.83,1.34)*exp(-abs(r-3.1*s)*9)*.82*(1-s);
       }
       return lerp(water,dawnHorizon()*.7,smoothstep(45,100,dist));
    }
    // The channel is in the transport's moving frame. The tide scrolls below both hulls.
    [branch]if(dawn.x>1.07 && dawn.x<1.15){
       float4 course=tracks[0], ward=tracks[1], player=tracks[2];
       float2 drift=q+float2(0,course.w);
       float current=noise(drift*float2(.46,1.84)+float2(a,time*.28));
       float shoal=smoothstep(11,23,abs(q.x)+current*2.7);
       float sunlit=exp(-abs(q.x+5.2+.26*q.y+a*5.4)*.19);
       float3 edgeColor=float3(.061,.49,.51);
       float3 amber=float3(1.94,.59,.148), ice=float3(.091,1.57,1.25);
       float3 ocean=lerp(float3(.009,.079,.155),edgeColor,shoal*.7+.29*current);
       ocean+=float3(.052,.088,.22)*(.68+sin(drift.y*.42+current*.8))*(1-dawn.y);
       ocean+=amber*sunlit*(.14+pow(saturate(current*1.2+.19*b),7)*.71);
       ocean=lerp(ocean,sea,.23+.41*smoothstep(37,79,dist));
       ocean+=edgeColor*pow(saturate(noise(drift*1.9+a)+.29*b),9)*.63;
       if(course.z<.5){
           float bound=max(abs(q.x)-course.x,abs(q.y-2.5)-course.y);
           ocean+=float3(.12,.69,.62)*exp(-abs(bound)*6.3)*(.51+.35*sin(3*drift.y));
           ocean*=1-.39*smoothstep(0,1.56,bound);
           float aft=-q.y-2.7;
           float foam=abs(abs(q.x)-1.32-.24*aft-.33*a);
           ocean+=float3(.44,.84,1.21)*exp(-foam*3.15)*saturate(aft*1.4)*exp(-max(0,aft)*.21)*(.4+current);
           float d=length((q-float2(0,-1.4))*float2(1,.59));
           ocean+=ice*exp(-abs(d-2.42)*7)*.33;
           if(player.z>0){
               float2 delta=q-player.xy;
               float r=abs(length(delta)-player.z);
               if(r<.25){
                   float dash=smoothstep(-.15,.16,sin(atan2(delta.y,delta.x)*36-time));
                   ocean+=lerp(amber,ice,player.w)*dash*exp(-r*15)*.85;
               }
           }
           if(ward.z>0){
               float r=length(q-ward.xy)-ward.z;
               ocean+=ice*(exp(-abs(r)*5)*1.29+exp(-abs(r+.36)*13)*.43);
               if(r<0)ocean+=float3(.012,.14,.12)*(.76+.24*sin(6*r-time*5));
           }
           [unroll]for(int j=0;j<2;++j){
              float4 shot=tracks[j+3];
              if(shot.z>0){
                 float r=length(q-shot.xy);
                 float ring=abs(r-shot.z);
                 ocean+=float3(2.56,.092,.024)*(.32*(1-smoothstep(shot.z-.07,shot.z,r))
                      +.89*exp(-ring*12)+.63*exp(-abs(r-shot.z*shot.w)*14));
              }
           }
           ocean+=float3(.2,.79,1.28)*exp(-abs(length(q-player.xy)-1.53)*7)*.57;
       }
       return lerp(ocean,dawnHorizon()*.79,smoothstep(59,145,dist));
    }
    [branch]if(dawn.x>1.39 && dawn.x<1.49){
       float4 bay=tracks[0], ping=tracks[1], keel=tracks[6];
       float r=length(q);
       float3 cyan=float3(.052,1.61,1.38), gold=float3(2.14,1.08,.23);
       float reef=fb(q*.157+float2(a,b)*.26);
       float lace=1-smoothstep(.0,.077,veins);
       float shallow=saturate(.17+.85*smoothstep(23,45,r)+.61*(reef-.5));
       float3 water=lerp(float3(.006,.032,.119),float3(.012,.39,.36),shallow);
       water+=float3(.012,.175,.142)*lace*(.3+.7*shallow);
       water+=float3(.03,.13,.17)*sparkle+(.074+.25*shallow)*sea;
       water=lerp(water,sea, .13+.67*smoothstep(28,77,dist));
       if(bay.z>.5) return lerp(water+.37*sea,dawnHorizon()*.76,smoothstep(54,153,dist));
       water+=gold*(.1+.3*lace)*exp(-abs(r-bay.x)*5);
       water*=1-.51*smoothstep(bay.x,bay.x+2,r);
       float angle=atan2(q.y,q.x);
       float edge=abs(r-bay.y);
       water+=cyan*(.79*exp(-edge*6)+.21*exp(-abs(edge-.44)*13));
       water+=gold*exp(-abs(r-3.39-.63*cos(8*angle+.39*time))*12)*.52;
       water+=cyan*exp(-r*.43)*.46;
       [unroll]for(int j=0;j<4;++j){
           float4 core=tracks[2+j];
           if(core.w>.5){
               float2 local=q-core.xy;
               float radial=length(local);
               float vortex=saturate(1-radial/bay.w);
               float turn=atan2(local.y,local.x)*(j%2==0?1:-1);
               float spiral=pow(saturate(.5+.5*sin(4*turn+radial*3.29+time*6.1+a*1.56)),5);
               water=lerp(water,float3(.053,.002,.093),saturate(1.63*vortex));
               water+=float3(1.74,.25,.37)*vortex*(.21+spiral*1.23)*smoothstep(.55,2.9,radial);
               water+=float3(2.54,.33,.059)*exp(-abs(radial-core.z)*9);
               water+=float3(.21,.29,.49)*vortex*lace;
           }
       }
       if(ping.w>0){
           float d=length(q-ping.xy)-ping.z;
           water+=cyan*min(1,ping.w*8)*(1.45*exp(-abs(d)*5)+.23*exp(-abs(d+1.3)*1.1));
       }
       water+=cyan*exp(-abs(length(q-keel.xy)-1.73)*8)*(.18+.72*keel.z+.38*keel.w);
       return lerp(water,dawnHorizon()*.61,smoothstep(66,160,dist));
    }
    // Storm sea. World-space warnings use exactly the raid's collision coordinates.
    [branch]if(dawn.x>1.2 && dawn.x<1.3){
       float4 arena=tracks[0];
       float boundary=max(abs(q.x)-arena.x,max(arena.y-q.y,q.y-arena.z));
       float2 rel=q-float2(0,10);
       float radiusCore=length(rel);
       float3 aqua=float3(.035,1.54,1.49), fire=float3(2.85,.135,.046);
       float streak=sin(3.54*radiusCore-3.25*time+4.0*atan2(rel.y,rel.x)+2.2*b);
       sea=sea*float3(.48,.74,.88)+float3(.004,.013,.048);
       sea+=lerp(float3(.31,.018,.49),float3(.16,.014,.06),saturate(dawn.z*.51))*
           exp(-.11*radiusCore)*(.9+.42*streak);
       sea+=lerp(fire,aqua,dawn.y)*exp(-abs(radiusCore-3.92)*1.53)*(.41+.38*streak);
       sea+=aqua*(.16+.5*pow(saturate(.5+streak*.5),5))*exp(-abs(boundary)*7);
       sea+=aqua*.08*exp(-abs(boundary-.34)*19);
       sea*=1-.34*smoothstep(0,2,boundary);
       float4 lane=tracks[1];
       if(lane.z>0 && boundary<.34){
          float side=abs(q.x-lane.y)-arena.w;
          float moving=1-smoothstep(.39,.69,abs(q.y-lane.x));
          float warningLine=.075+.16*pow(saturate(.5+.5*sin(q.y*4+time*9)),9);
          float transparency=lane.z>1.5?warningLine:moving;
          sea=lerp(sea,side>0?fire:aqua,transparency);
          sea+=aqua*exp(-abs(side)*11)*.68;
       }
       [unroll]for(int k=0;k<3;k++){
          float4 strike=tracks[2+k],rune=tracks[5+k];
          if(strike.z>0){
             float d=length(q-strike.xy);
             float fuse=saturate(-strike.w/1.16);
             float ring=abs(d-strike.z);
             if(strike.w<0){
                sea=lerp(sea,fire,(1-smoothstep(strike.z-.1,strike.z,d))*(.22+.25*(1-fuse)));
                sea+=fire*(exp(-ring*14)+.62*exp(-abs(d-strike.z*fuse)*15));
             } else sea+=fire*(1-saturate(strike.w*2.45))*exp(-d*.43)*2;
          }
          if(rune.z>0){
             float d=length(q-rune.xy);
             sea+=aqua*(exp(-d*1.17)*.8+.58*exp(-abs(d-rune.z)*11));
          }
       }
       float4 ship=tracks[8];
       float dShip=distance(q,ship.xy);
       sea+=lerp(float3(.04,.51,.8),fire,ship.w)*exp(-abs(dShip-1.28)*6)*(.61+ship.z);
       return lerp(sea,dawnHorizon()*.7,smoothstep(55,150,dist));
    }
    [unroll]for(int j=0;j<3;j++){
       float3 hue=j==0?float3(.03,.77,.96):j==1?float3(.69,.19,.98):float3(1,.39,.038);
       float r=distance(q,flares[j].xz)+a*.33;
       float pulse=pow(saturate(.5+.5*cos(5.3*r-3.1*time+1.16*b)),5);
       sea+=hue*(.1+flares[j].w*.43)*exp(-abs(r-4.3)*.37)*(.34+pulse);
       sea+=float3(.24,.49,.51)*exp(-abs(r-3.69)*2.16)*(.25+noise(rip));
    }
    float boundary=length(q);
    sea+=float3(.109,.46,.548)*exp(-abs(boundary-49)*3.72)*(.4+.6*noise(rip));
    float wave=distance(q,float2(0,82))+a;
    sea+=float3(.37,.761,.87)*exp(-abs(wave-7-5*(dawn.w-1.7))*.92)*smoothstep(2,4,dawn.w)*(1-smoothstep(9,13,dawn.w));
    return lerp(sea,dawnHorizon()*.83,smoothstep(95,262,dist));
 }
 if(vault.x>1.5){
    float band=.5+.5*sin(q.y*.47+time*.83)*cos(q.x+.57*time);
    float3 aqua=lerp(float3(.004,.047,.12),float3(.006,.26,.34),band*.47+.38*shallows);
    float3 poolLight=lerp(aqua,reflection*float3(.87,.99,1.05),.31+.58*fresnel)+float3(.006,.028,.049)*a;
    if(orrery.z>0){
       float r=length(q-float2(31.7,125.6))+.087*b;
       float pulse=pow(saturate(.5+.5*cos(4.4*r-2.9*time)),15);
       poolLight+=orrery.z*float3(.019,.283,.35)*exp(-abs(r-6.8)*.33)*pulse;
    }
    return poolLight;
 }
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
// Hash integer corners so neighbouring cells agree at large eastern coordinates.
float seaCorner(int2 cell){
    uint2 k=asuint(cell);
    uint bits=k.x*0x8da6b343u ^ k.y*0xd8163841u;
    bits^=bits>>16;
    bits*=0x7feb352du;
    bits^=bits>>15;
    return float(bits&0x00ffffffu)/16777216.0;
}
float seaNoise(float2 p){
    int2 b=int2(floor(p));
    float2 u=frac(p);u=u*u*(3-2*u);
    return lerp(lerp(seaCorner(b),seaCorner(b+int2(1,0)),u.x),
                lerp(seaCorner(b+int2(0,1)),seaCorner(b+int2(1,1)),u.x),u.y);
}
float seaSwell(float2 p){
    float2x2 spin=float2x2(1.71,1.21,-1.21,1.71);
    float value=.56*seaNoise(p);
    p=mul(spin,p);value+=.28*seaNoise(p);
    return value+.16*seaNoise(mul(spin,p));
}
float3 windLight(Pixel i,float3 v,float d){
 float3 p=i.wp, n=normalize(i.n),c=i.col.rgb;
 float2 q=p.xz;
 float east=smoothstep(3540,5190,eyeTime.x);
 float sh=pcf(p,n);
 float sunDot=saturate(dot(n,sun));
 if(i.id==101){
     if(transit.w < -33.5){
         // Intersect the camera ray with the mean sea plane. Absolute X at the eastern
         // islands is about 10 km, so the noise phase must not depend on triangle interpolation.
         float2 ndc=i.p.xy*frame.xy*2-1;
         float3 ray=forwardRay.xyz+rightRay.xyz*ndc.x-upRay.xyz*ndc.y;
         float3 offset=ray*(eyeTime.y/max(.00001,-ray.y));
         q=eyeTime.xz+offset.xz;
         d=length(offset);
         v=-normalize(offset);
     }
     float shore=saturate((i.col.r-.5)*2);
     float f=transit.w < -33.5 ? seaSwell(q*.053+time*.05) : fb(q*.053+time*.05);
     float2 smallWave=q*float2(.6,1.85)+float2(f*4,time*.64);
     float ripples=transit.w < -33.5 ? seaNoise(smallWave) : noise(smallWave);
     // Average unresolved wavelets before specular highlights turn into distant noise.
     float pixelSpan=max(d*frame.y, length(fwidth(q)));
     float visibleRipples=1-smoothstep(.147,1.71,pixelSpan);
     ripples=lerp(.49+.149*(f-.5),ripples,.052+.948*visibleRipples);
     float foam=1-smoothstep(.004,.065,shore+f*.058+.023*sin(shore*83-time*3));
     c=lerp(float3(.045,.74,.77),float3(.014,.18,.41),smoothstep(.1,.68,shore+f*.22));
     c*=.85+.25*f;
     c=lerp(c,float3(.56,.86,1),.64*pow(1-saturate(v.y),3));
     c+=foam*(.45+.66*ripples)+smoothstep(.81,.99,ripples)*(.18+.27*f);
     c+=pow(saturate(dot(normalize(v+sun+float3(f-.5,0,ripples-.5)*.25),float3(0,1,0))),84)*1.8;
     // At deck height, resolve crossing swells and the two Kelvin wakes on the sea surface.
     if(transit.w < -33.5){
         float2 st=float2(.8*q.x+.6*q.y,.8*q.y-.6*q.x);
         float drift=seaSwell(st*float2(.074,.145)+float2(.23,-.14)*time);
         float chop=seaNoise(st*float2(.18,.41)+float2(-.33,.28)*time+f*2.1)*2-1;
         float longWave=sin(.62*st.y+7.6*drift+5.4*f+1.77*time);
         float crest=saturate(.41+.17*longWave+.26*chop+.32*(ripples-.5)+.44*(drift-.43));
         float detail=1-smoothstep(55,255,d);
         crest=lerp(.48,crest,.27+.73*detail);
         float3 depthTint=lerp(float3(.006,.058,.163),float3(.012,.32,.434),saturate(.63*f+.63*crest));
         float grazing=pow(1-saturate(v.y+(.054*longWave+.124*chop+.14*(ripples-.5))*detail),3);
         float3 sky=lerp(float3(.32,.67,.91),float3(.83,.45,.37),east*.72);
         float3 swell=lerp(depthTint,sky,.62*grazing);
         float bright=pow(saturate(dot(normalize(v+sun+float3(.28*chop,.03,.18*longWave+.31*(ripples-.5))),float3(0,1,0))),147);
         swell+=float3(1,.74,.4)*bright*(.26+detail*.86);
         swell+=float3(.37,.87,.91)*smoothstep(.71,.96,crest)*(.25+.83*ripples);
         c=lerp(c,swell,.94*smoothstep(.06,.44,shore));
         // A soft waterline reflection stays stable as the shadow cascade moves.
         float2 disturbance=float2(chop*.89+longWave*.44,3.8*(ripples-.5));
         [unroll]for(int j=0;j<2;j++){
             float4 keel=tracks[j];
             float2 r=q-keel.xy;
             float2 heading=float2(sin(keel.z),cos(keel.z));
             float aft=-dot(r,heading)+4;
             float beam=abs(dot(r,float2(heading.y,-heading.x)));
             float2 contact=(float2(beam,aft-4)+disturbance*.34)/float2(4.5,9);
             c*=1-.62*exp(-dot(contact,contact));
             float2 echo=r-(eyeTime.xz-keel.xy)*.14+disturbance;
             c=lerp(c,j==1?float3(.033,.35,.33):float3(.3,.27,.17),.44*exp(-.041*dot(echo,echo)));
             float span=max(0,aft);
             float edge=beam-(2+.244*span+1.5*(f-.5));
             float band=exp(-abs(edge)*1.5)+.55*exp(-abs(edge+2.5+.69*chop)*1.32);
             float turbulence=exp(-beam*.19)*smoothstep(5,13,aft);
             float trail=smoothstep(-2,9,aft)*(1-smoothstep(7,62,aft))*keel.w;
             c+=float3(.42,.85,.93)*trail*(band+.68*turbulence)*(.17+1.48*ripples*ripples);
         }
     }
    float night=cloudLight.z;
    float3 waterTint=periodColor(float3(.724,.892,.853),float3(.467,.381,.53),
                                 float3(.066,.139,.29),float3(.691,.736,.832));
    float3 reflection=normalize(reflect(-v,float3(0,1,0)));
    float2 moon=lunarAxis(east).xz;
    float2 ripple=reflection.xz+float2(ripples-.5,f-.5)*float2(.164,.035);
    float alignMoon=saturate(dot(normalize(ripple),normalize(moon)));
    float alignSun=saturate(dot(normalize(ripple),normalize(sun.xz)));
    float streak=lerp(.052,1.51,smoothstep(.33,.72,ripples))*smoothstep(.04,.24,1-saturate(v.y));
    streak*=.38+.62*visibleRipples;
    float3 glints=periodColor(float3(.44,.46,.41),float3(1.25,.428,.105),float3(0,0,0),float3(.94,.51,.31));
    float3 shimmer=lerp(float3(.096,.61,.776),float3(1.124,.137,.061),east);
    c=c*waterTint+pow(1-saturate(v.y),4)*coastHorizon(east)*.39;
    c+=streak*(pow(alignSun,172)*glints+pow(alignMoon,143)*night*shimmer);
    c+=float3(.025,.259,.33)*night*(foam+smoothstep(.87,.965,ripples));
 }else{
    if(i.id==100){
        float n1=noise(q*.062),n2=noise(q*.273+.5*n1),grain=noise(q*2.66);
        float slope=1-smoothstep(.64,.87,n.y+.15*(n1-.5));
        float rock=.56*noise(float2(q.x+q.y*.58,p.y*2+n1)*.033)+.44*noise(float2(q.x-q.y*.25,p.y*5+n1)*.094);
        c=lerp(c,float3(.37,.38,.46)*(.71+.42*rock+.14*n2),slope);
        c*=.84+.20*n1+.13*n2+(grain-.5)*.13;
        if(p.x>4096){
            c=lerp(c,float3(.515,.274,.281)*(.58+.59*rock+.18*n2),slope*.88);
            float layer=sin(p.y*.67+2.4*n1+1.13*n2)*.68*(1-smoothstep(.8,3.5,fwidth(p.y)));
            c*=.953+.103*layer*slope;
            float caldera=length(q-float2(8964,2288));
            float lava=(1-smoothstep(237,338,caldera))*(1-smoothstep(.38,.54,n2));
            c+=lava*float3(1.38,.31,.05);
        }
        float3 grassTex=sceneryTile(q*.154,east>.5?34:33);
        float3 hillTex=sceneryTile(float2(q.x+.37*q.y,q.y+p.y*.8)*.148,35);
        float3 grit=lerp(grassTex*float3(2.16,2.02,2.48),hillTex*2,slope);
        c*=lerp(1,clamp(grit,.57,1.39),.81*(1-smoothstep(70,260,d))*(1-.83*i.corner.x));
        c=lerp(c,float3(.16,.59,.58),1-smoothstep(-2.6,1,p.y));
    }
    // Use cooler shadow planes, warm illuminated facets and a thin grazing highlight.
    float edge=pow(1-saturate(dot(n,v)),3);
    float up=saturate(.5+.5*n.y);
    float field=1-smoothstep(92,295,d);
    float3 ambient=periodColor(float3(.284,.399,.541),float3(.19,.205,.38),
                               float3(.048,.097,.196),float3(.211,.317,.482));
    float3 direct=periodColor(float3(1.03,.925,.716),float3(1.35,.537,.224),
                              float3(.094,.322,.544),float3(1.04,.644,.471));
    ambient=lerp(ambient,ambient*float3(1.32,.712,.949),east);
    direct=lerp(direct,direct*float3(1.28,.749,.787)+float3(.29,.008,.003)*cloudLight.z,east);
    float cloudShadow=.48+.52*smoothstep(.28,.65,noise(q*.00238+.009*time));
    float terminator=lerp(sunDot,smoothstep(.21,.36,sunDot),.196);
    float3 albedo=c*c;
    float3 lit=albedo*(ambient*(.47+.53*up)+direct*(.045+.955*terminator)*sh*cloudShadow);
    if(i.id==100){
        // Coloured strata, dappled light and fine, broken soil flecks.
        float patch=noise(q*.073+noise(q*.029)*1.8);
        float grass=smoothstep(.018,.13,c.g-c.r);
        float3 shift=lerp(float3(.78,.93,1.04),float3(1.29,1.04,.85),patch);
        lit*=lerp(1,shift,grass)*lerp(.68,1.095,smoothstep(.18,.69,noise(q*.0097)));
        float speck=noise(q*float2(4.65,6.3)+.38*patch);
        lit*=1+field*(.12*(speck-.5)-.155*smoothstep(.731,.86,speck));
        // Worn stone fragments in the centre of the paths. Every mark stays
        // in world coordinates so the texture stays in place across LOD changes.
        float2 tileUV=q*float2(.938,1.64);
        float footprint=length(fwidth(tileUV));
        float road=smoothstep(.47,.91,i.corner.x+.173*(patch-.47))*(1-smoothstep(.05,.38,footprint));
        [branch]if(road>.001){
            tileUV+=float2(.064,-.083)*(speck-.51)+.136*float2(patch,noise(q*.85));
            tileUV.x+=hash(float2(floor(tileUV.y),14.67));
            float2 local=frac(tileUV)-.5;
            float variation=hash(floor(tileUV));
            float2 gap=.5-abs(local);
            float seam=min(gap.x,gap.y*.716);
            float wear=smoothstep(.028,.164,variation+.18*patch-.094);
            float foundation=1-smoothstep(.005,.03+footprint*.21,seam);
            float lip=smoothstep(.009,.04,seam)*(1-smoothstep(.041,.082+footprint*.21,seam));
            float face=(local.y>.0?.15:-.091)*lip;
            float mineral=.87+.17*variation+face-.307*foundation;
            float3 stone=lit*mineral*float3(.942,1.012,1.164);
            lit=lerp(lit,stone,road*wear*.84);
        }
        if(cloudLight.z>.03 && d<47){
            [unroll]for(int j=0;j<8;j++){
                float3 delta=p-flares[j].xyz;
                lit+=albedo*float3(1.71,.662,.187)*flares[j].w*cloudLight.z*exp2(-dot(delta,delta)*.032);
            }
        }
    }
    if(i.id==1||i.id==2||i.id==102||i.id==103){
        float scatter=saturate(dot(-v,sun));
        lit+=albedo*(.16*ambient+(.095+.235*scatter)*direct*sh);
        if(i.id==1||i.id==102)lit*=lerp(.48,1.043,smoothstep(.0,.317,i.corner.y));
        if(i.id==103)lit+=lerp(float3(.148,.314,.428),float3(.528,.184,.141),east)*
                      (.032+.37*cloudLight.z)*smoothstep(.41,1,c.b);
    }
    if(i.id==6)lit+=pow(saturate(dot(n,normalize(v+sun))),37)*.87*sh*direct;
    if(i.id==55||i.id==11)lit+=albedo*(.39+.22*day);
    if(i.id==7)lit+=albedo*(.49+2.1*(1-day));
    // Flower clusters, loose petals, paper windows and glazed eaves.
    if(i.id==104||i.id==105){
        float3 petalLight=albedo*(.82*ambient+.56*direct*(.43+.57*sh));
        float blossom=i.id==105?1:.0;
        float front=saturate(dot(sun,-v));
        lit=lerp(lit,petalLight,.38+.36*blossom);
        lit+=albedo*float3(.174,.066,.112)*(.21+cloudLight.z+.54*cloudLight.y);
        lit*=.88+.25*noise(p.xz*3.41+p.y);
        lit+=albedo*front*front*blossom*.19;
    }
    if(i.id==106){
        float paper=.92+.14*noise(p.xz*2.64+float2(13.1,1.72)*p.y);
        lit=lit*.42+albedo*paper*(.49+.72*(1-day));
    }
    if(i.id==107){
        float shine=pow(saturate(dot(n,normalize(sun+v))),21);
        lit+=sh*direct*shine*.095+edge*ambient*float3(.041,.11,.17);
    }
    if(i.id==1||i.id==100||i.id==102){
        float3 delta=p-feet.xyz;
        float radius=dot(delta.xz,delta.xz)+delta.y*delta.y*.43;
        lit*=1-feet.w*(.49*exp(-radius*5.24)+.167*exp(-radius*.93));
    }
    c=lit+edge*ambient*.059;
 }
 float facing=saturate(dot(sun,-v));
 float air=saturate((365-p.y)/342);
 float fog=1-exp(-max(d-16,0)*(.00016+.000238*air)-.000000018*d*d);
 float3 horizonTint=coastHorizon(east);
 float3 mid=periodColor(float3(.127,.28,.457),float3(.405,.143,.183),float3(.018,.052,.123),float3(.338,.392,.613));
 mid=lerp(mid,mid*float3(1.89,.76,.83),east);
 float aurora=cloudLight.z;
 float3 mist=lerp(mid,horizonTint,smoothstep(180,3930,d));
 // Mist settles in the hollows, leaving peaks and the close combat plane visible.
 float bank=smoothstep(113,991,d)*exp(-max(0,p.y)*.008)*(.31+.37*cloudLight.w);
 mist+=pow(facing,7)*(.081+.19*cloudLight.y)*lerp(float3(1,.599,.362),float3(.21,.46,1),aurora);
 float3 graded=lerp(c,mist,saturate(fog+bank*(1-fog)));
 return graded;
}
float4 world(Pixel i):SV_Target{
 float3 p=i.wp,N=normalize(i.n),v=eyeTime.xyz-p;
 float dist=length(v);v/=max(.001,dist);
 uint m=i.id;
 if(m>=128&&m<176)i.col.rgb=vistaColor(i);
 if(transit.w < -10)return float4(windLight(i,v,dist),1);
 if(dawn.x>2.5)return float4(atlasLight(i,v),1);
 if(palace.x>0){
    if(m==8)return float4(palaceFloor(i,v),1);
    return float4(palaceLight(i,v),1);
 }
 if(dawn.x>0){
    if(m==8)return float4(riverSurface(i,v),1);
    return float4(dawnLight(i,v),1);
 }
 if(vault.x>1.5){
    if(m==8)return float4(riverSurface(i,v),1);
    return float4(vaultLight(i,v),1);
 }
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
 if(m==3 && frame.w==0 && N.y>.77 && p.z>73 && abs(p.y-8.8)<.24){
    base=marketStone(p)*(.94+.092*f+.05*grain);
    rough=.16;
 }else if(m==3 && frame.w==0){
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

 if(frame.w==0 && m==10){
    float3 grassTex=sceneryTile(p.xz*.169,33);
    float3 stoneTex=sceneryTile(float2(p.x+.46*p.z,p.z+p.y*.773)*.215,35);
    float pasture=smoothstep(.008,.074,base.g-base.r);
    float steep=1-smoothstep(.61,.92,N.y);
    float3 blades=lerp(base*float3(.81,.99,1.14),grassTex*float3(1.11,1.26,1.24),.64);
    base=lerp(base,blades,pasture);
    base=lerp(base,stoneTex*float3(.9,1,1.075),steep*.92);
 }
 if(frame.w==0 && m==10 && dist<55)
    track(p,dist,grain,f,base,N,rough);
 // Inlaid apron of the east watch and the wet stone trail to the seal.
 if(frame.w==0 && m==10 && p.x>37 && p.x<59 && p.z>21 && p.z<54){
    float2 delta=p.xz-float2(43,48);
    float bank=length(delta);
    float along=saturate((p.z-32)/16);
    float cx=45+1.12*sin(3.141593*along)-2*smoothstep(.13,1,along);
    float foot=abs(p.x-cx);
    float trail=(1-smoothstep(1.04,1.34,foot+.29*(f-.42)))*smoothstep(32,35,p.z)*(1-smoothstep(47.9,48.1,p.z));
    float gate=max(abs(p.z-32)-2.47,abs(p.x-49.5)-6.45);
    float apron=1-smoothstep(-.04,.08,gate);
    float3 pave=sceneryTile(p.xz*.237,39)*float3(1.14,1.24,1.38);
    float3 band=sceneryTile(p.zx*.391,36)*float3(.61,.78,1.12);
    float3 slate=sceneryTile(float2(p.x-cx,p.z)*float2(.39,.355),37)*float3(1.25,1.29,1.31);
    float ring=abs(bank-2.27);
    float stripe=min(abs(gate+.31),abs(ring-.19));
    float edge=max(.009,.75*fwidth(stripe));
    float3 inlay=lerp(pave,band,1-smoothstep(.15,.2,min(abs(gate+.31),ring)));
    float brass=(1-smoothstep(.014,.014+edge,stripe))*saturate(.048/edge);
    inlay=lerp(inlay,float3(.90,.72,.39),brass);
    base=lerp(base,slate*(.94+.11*f),trail);
    base=lerp(base,inlay*(.93+.13*f),max(apron,1-smoothstep(2.75,3.08,bank)));
    rough=lerp(rough,.38,max(trail,apron));
 }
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
 if(m>=128&&m<176){
    lit+=base*base*float3(.135,.177,.195)*(.57+.43*day);
    if(m==158||m==133||m==157||m==168){
       float lights=smoothstep(.112,.32,base.r-base.b)*smoothstep(.48,.87,base.r);
       lit+=float3(1,.555,.131)*lights*(m==158?1.33:.41)*(1.45-.87*day);
    }
 }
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
 if(i.id==40){
   float2 q=i.wp.xz+float2(.03,.17)*time;
   float swirl=noise(q*3.4+.44*time);
   float froth=noise(q*19.3+swirl*3.4)+.31*noise(q*48.4-time*.35);
   float rim=1-smoothstep(.07,1,dot(i.corner,i.corner));
   return float4(i.col.rgb*(.27+day*.89),i.col.a*rim*smoothstep(.35,.88,froth));
 }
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
// Use the depth under the focus mark. Integrate a disk in HDR space so out-of-focus
// lanterns keep their brightness. Reject near silhouettes on an out-of-focus background.
float3 studioFocus(float2 uv, float z, float3 c) {
 float focal=zAt(optics.xy);
 float aperture=optics.z*3.8;
 float coc=saturate(abs(rcp(max(z,.5))-rcp(max(focal,.5)))*min(focal,32)*1.32-.036);
 float radius=aperture*coc;
 if(radius<.25)return c;
 float3 sum=c;
 float weight=1;
 [loop] for(int n=0;n<32;n++){
    float a=2.399963*n;
    float2 d=float2(cos(a),sin(a))*sqrt((n+.5)/32.);
    float2 at=uv+d*(radius/900.)*float2(frame.x/frame.y,1);
    float other=zAt(at);
    float3 taps=hdr.SampleLevel(linearClamp,at,0).rgb;
    float w=1-smoothstep(.05,.31,(z-other)/max(z,.1));
    w*=1+.34*saturate(max(taps.r,max(taps.g,taps.b))-1);
    sum+=taps*w;
    weight+=w;
 }
 return lerp(c,sum/weight,smoothstep(.24,1.6,radius)*.96);
}
float3 studioPrint(float3 c,float2 p) {
 float l=dot(c,float3(.2126,.7152,.0722));
 float3 shade=1-smoothstep(0,.6,l);
 float light=smoothstep(.4,1,l);
 if(transit.z>3.5) {
    float y=smoothstep(-.06,1.045,l);
    c=lerp(float3(.032,.043,.072),float3(1,.985,.929),y);
 } else if(transit.z>2.5) {
    c=lerp(l,c,.8)*.935+float3(.047,.052,.073);
    c+=float3(.042,.012,-.036)*light;
    c+=(hash(floor(p))-.5)*.027;
 } else if(transit.z>1.5) {
    c=lerp(l,c,.91)*float3(.884,.978,1.025);
    c+=shade*float3(.005,.034,.087)+light*float3(.036,.032,.028);
 } else if(transit.z>.5) {
    c=lerp(l,c,.96)*float3(1.032,.98,.894);
    c+=shade*float3(.026,.008,.037)+light*float3(.031,.014,-.018);
 }
 return c;
}
float4 finish(Full i):SV_Target {
 float2 uv=i.uv,px=frame.xy;
 float4 src=hdr.SampleLevel(linearClamp,uv,0);
 // The inspection pass supplies display colors and a flat backdrop.
 [branch]if(frame.z<0)return float4(src.rgb,1);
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
 c=lerp(c,aa*.25,.27)*(1-.042*oc)+glow*(vault.x>1.5?.024:.042);
 if(weather.z>0)c=pavement(uv,z,c,1-src.a);
 if(frame.z>0)c=lerp(c,blur*.046,frame.z>1.5?smoothstep(2.82,6.4,z):smoothstep(5.4,9,z));
 float2 q=uv-.5;
 if(frame.z>2.5){
    float3 wash=lerp(float3(.012,.033,.093),float3(.038,.176,.203),saturate(1.2-2.15*length(q)));
    wash+=float3(.52,.232,.074)*pow(saturate(1.1-length(q-float2(-.18,-.3))),4);
    c=lerp(c,c*.162+wash*.838,smoothstep(3.1,6.2,z));
 }
 [branch]if(palace.x>0 && palace.z>.01 && eyeTime.z>0){
    float3 ray=forwardRay.xyz+rightRay.xyz*q.x*2-upRay.xyz*q.y*2;
    float3 beam=0;
    float span=min(z,34);
    // Sample light passing through the rotating iris, stopping at the first opaque surface.
    [unroll]for(int k=0;k<8;k++){
        float3 p=eyeTime.xyz+ray*span*(k+.51)/8;
        float depth=31.7-p.z;
        float2 at=p.xy-float2(0,8)+depth*float2(-.087,.334);
        float a=atan2(at.x,at.y+.0001);
        float rad=length(at);
        float rays=pow(saturate(.5+.5*cos(16*a+.38*time)),8);
        float mask=smoothstep(1.5,3.41,rad)*(1-smoothstep(3.92,5.74,rad))*smoothstep(.36,5,depth);
        beam+=float3(1,.43,.117)*mask*(.071+.53*rays);
    }
    c+=beam*(span*.0023*palace.z);
 }
 if(vault.x>0){
    float spray=1-smoothstep(.21,2.13,abs(eyeTime.z-59.5));
    float froth=fb(uv*float2(11.3,6.7)+float2(.48,-4.42)*time);
    c=lerp(c,float3(.43,.87,1.23)*(.6+froth*.76),spray);
 }
 [branch]if(optics.w>0) {
    [branch]if(optics.z>.5)c=studioFocus(uv,z,c);
    c*=exp2(transit.y);
 }
 if(transit.w < -10){
    // The same film curve resolves both the landscape and its player.
    c*=1.042-.523*dot(q,q);
    c+=float3(.0027,.0047,.0092);
 }else c*=1.04-.75*dot(q,q);
 c=pow(max(0,c*(2.51*c+.03)/(c*(2.43*c+.59)+.14)),.4545);
 c=(c-.4)*1.085+.373;
 c=lerp(dot(c,float3(.24,.62,.14)),c,transit.w < -10?.968:1.115);
 [branch]if(optics.w>0 && transit.z>.5)c=studioPrint(c,i.p.xy);
 // Sweep the same gold edge over the old and new scenes. The swap happens
 // with the gate shut. The opacity is also used for text in the live atlas.
 if(transit.x>0) {
    float2 v=q*float2(frame.y/frame.x,1);
    float r=length(v)/length(float2(.5*frame.y/frame.x,.5));
    float a=atan2(v.y,v.x+.00001);
    float rim=r+.043*sin(6*a+2.9*r)*r-(1.17-transit.x*1.35);
    float3 veil=float3(.016,.037,.096)+float3(.06,.18,.26)*exp(-r*4);
    c=lerp(c,veil,smoothstep(-.068,.079,rim));
    c+=float3(.89,.572,.19)*exp(-abs(rim)*52)*(.49+.51*pow(cos(6*a),4));
 }
 return float4(c+(.5-hash(i.p.xy))*.003,1);
}

