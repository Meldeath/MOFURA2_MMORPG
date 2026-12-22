cbuffer Scene : register(b0) {
 row_major float4x4 vp, lightVP;
 float4 eyeTime, sunlight, rightRay, upRay, forwardRay, frame;
 float4 flares[8];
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
 float u=saturate(r.y),b=saturate(dot(r,sun));
 float3 c=lerp(horizon(),lerp(float3(.005,.013,.061),float3(.048,.31,.78),day),pow(u,.59));
 c+=float3(1,.71,.46)*(pow(b,15)*.51+pow(b,207)*1.8+smoothstep(.9996,.99992,b)*4);
 float2 uv=r.xz/(u+.042)*1.54+float2(time*.009,0);
 float f=fb(uv+fb(uv*2.16)*.58);
 float cloud=smoothstep(.465,.67,f)*smoothstep(.006,.109,u);
 c=lerp(c,(.115+.94*day)*lerp(float3(.67,.78,.98),float3(1.57,1.46,1.26),smoothstep(.48,.78,f)),cloud);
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
 o.col=float4(i.c.xyz*(o.id==11||o.id==0||o.id==1||o.id==2||o.id==7||o.id==12||o.id==15?i.dye.rgb:1),i.dye.a);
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
float4 world(Pixel i):SV_Target{
 float3 p=i.wp,N=normalize(i.n),v=eyeTime.xyz-p;
 float dist=length(v);v/=max(.001,dist);
 uint m=i.id;
 float3 base=i.col.rgb;
 float2 uv=abs(N.y)>.67?p.xz:float2(abs(N.x)>abs(N.z)?p.z:p.x,p.y);
 float f=fb(uv*1.47);
 float grain=noise(uv*29)-.5;
 float rough=.23; float emit=0;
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
 if(m==7)emit=2.2;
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
 if(m==7)lit=base*base*(emit-.98*day);
 [unroll]for(int k=0;k<8;k++){
    float3 q=flares[k].xyz-p;
    lit+=base*float3(1,.431,.134)*max(.1,dot(normalize(q),N))*flares[k].w/(1+dot(q,q));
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
 if(frame.z>0)c=lerp(c,blur*.046,smoothstep(5.4,9,z));
 float2 q=uv-.5;
 c*=1.04-.75*dot(q,q);
 c=pow(max(0,c*(2.51*c+.03)/(c*(2.43*c+.59)+.14)),.4545);
 c=(c-.4)*1.085+.373; c=lerp(dot(c,float3(.24,.62,.14)),c,1.115);
 return float4(c+(.5-hash(i.p.xy))*.003,1);
}

