"""Bake the wind range's height field and linked expeditions. Coordinates are metres, north is +z."""
from pathlib import Path
import numpy as np
import struct, sys
east="--redmoon" in sys.argv
rng=np.random.default_rng(821453 if east else 95431)
out=Path(__file__).resolve().parents[1]/'Content'/('Redmoon.land' if east else 'Highlands.land')
axis=np.arange(-4096,4097,4,dtype=np.float32)
x,z=np.meshgrid(axis,axis)
def ease(a):
    a=np.clip(a,0,1)
    return a*a*(3-2*a)
def noise(period):
    a=(axis+4096)/period
    k=a.astype(int)
    t=ease(a-k.astype('f'))
    v=rng.uniform(-1,1,(k[-1]+2,k[-1]+2)).astype('f')
    v=v[:,k]*(1-t)+v[:,k+1]*t
    return v[k]*(1-t[:,None])+v[k+1]*t[:,None]
def hill(cx,cz,rx,rz):
    return np.exp(-((x-cx)/rx)**2-((z-cz)/rz)**2)
def sample(v,px,pz):
    return v[round((pz+4096)/4),round((px+4096)/4)]
if east:
    from RedmoonMap import relief
    towns,xx,zz,h,links,initial=relief(x,z,ease,noise,hill)
else:
    links=[(0,1),(0,2),(2,8),(8,1),(8,7),(7,6),(1,6),(6,5),(5,4),(4,3),(0,3),(4,1)]
    initial={1:(-224,-1552),3:(38,-1676),6:(-84,-1588),8:(136,-1492)}
    towns=[(0,-1760),(-156,-272),(-2040,-1372),(2200,-2452),(2132,-364),(2576,1716),(312,2664),(-2352,2128),(-2664,240)]
    swell=noise(1170)
    roll=noise(510)
    wrinkle=noise(215)
    fine=noise(84)
    grain=noise(35)
    micro=noise(15)
    xx=x+140*roll+62*wrinkle
    zz=z+173*swell+102*fine
    edge=np.maximum(np.abs(xx),np.abs(zz))*.56+np.sqrt(xx**2+zz**2)*.44
    rugged=ease((z+340-220*swell)/1700)+.52*ease((abs(x)-2400)/900)
    h=112+70*swell+53*roll+20*wrinkle+7*fine+2.1*grain+.54*micro
    h+=rugged*(114+92*roll+101*wrinkle+21*fine+6*grain+1.2*micro)
    h+=189*hill(-30,-1980,722,399)+136*hill(-2530,-1690,765,922)
    h+=251*hill(-2410,2370,1250,784)+272*hill(2550,2000,911,1390)
    for a,b,c,r in [(0,3350,731,590),(-484,2992,475,340),(715,2830,642,397),(-1200,2440,385,430),(1370,1960,395,431),(-1830,1130,380,364),(-3380,-402,325,414),(3370,1000,406,576),(1152,-1920,182,421)]:
        h+=c*np.exp(-((xx-a)/r)**2-((zz-b)/r)**2)
    # Ravines, tidal marshes, the inlet below the overlook and two arms of the sea.
    h-=216*hill(515,-695,703,599)+163*hill(-1070,375,611,1063)
    h-=193*hill(2480,-2470,1280,960)+202*hill(-289,-3390,1071,631)
    h+=106*hill(2270,-2440,487,379)+102*hill(2960,-2750,238,286)+117*hill(1670,-2850,297,486)
    h-=144*hill(1970,895,382,858)
    channel=np.abs(x-(1420+300*np.sin(z/427)+89*wrinkle))
    h-=ease((221-channel)/171)*ease((1510-z)/730)*(81+.70*np.maximum(h,0))
    h+=175*ease((np.abs(wrinkle+.36*fine)-.32)/.32)*ease((x-1350)/810)*ease((z-830)/610)
    h=h*(1-ease((edge-3280)/820))-ease((edge-3380)/620)*141
    h=np.maximum(h,-110)
# Each territory has a major tower, two small waystones, three caches, two sentinels and two updrafts.
best=np.full_like(x,1e10)
zone=np.zeros_like(x,dtype='u1')
for i,(a,b) in enumerate(towns):
    d=(xx-a)**2+(zz-b)**2
    zone[d<best]=i
    best=np.minimum(best,d)
sites=[]
for j,(a,b) in enumerate(towns):
    sites.append((a,b,0,j))
    for i in range(1,10):
        if j==0 and i in initial:
            p=initial[i]
        else:
            opts=[]
            for k in range(230):
                d=rng.uniform(560,1130) if i<=2 else rng.uniform(176,1260)
                u=rng.random()*6.283
                px,pz=round((a+np.sin(u)*d)/4)*4,round((b+np.cos(u)*d)/4)*4
                if max(abs(px),abs(pz))>3680 or sample(h,px,pz)<14 or sample(zone,px,pz)!=j:continue
                sep=min((px-c)**2+(pz-e)**2 for c,e in (towns+[(s[0],s[1]) for s in sites]))
                slope=max(abs(sample(h,px+dx,pz+dz)-sample(h,px,pz)) for dx,dz in ((32,0),(-32,0),(0,32),(0,-32)))
                opts.append((min(sep**.5,525)-slope*4,(px,pz)))
            p=max(opts)[1]
        sites.append((*p,1 if i<=2 else 2 if i<=5 else 3 if i<=7 else 4,j))
# Flatten every usable platform, including the combat space.
for j,(a,b,t,r) in enumerate(sites):
    rad=[39,18,7,30,12][t]
    H=max(sample(h,a,b),24)
    if j==10:H=max(H,71)
    R=rad+max(46,2.4*abs(H-sample(h,a,b)))
    sl=np.s_[int((b+4096-R)/4):int((b+4096+R)/4)+1,int((a+4096-R)/4):int((a+4096+R)/4)+1]
    h[sl]+=(H-h[sl])*ease((R-np.hypot(x[sl]-a,z[sl]-b))/(R-rad))
# Roads follow the main ridges. The two smaller outposts share spurs with the local tower.
trail=np.zeros_like(x)
def road(a,b,c,d):
    n=max(1,round(np.hypot(c-a,d-b)/39))
    bend=rng.uniform(-.075,.075)
    m=np.array([a,b])
    for i in range(1,n+1):
        u=i/n
        q=np.array([a+(c-a)*u,b+(d-b)*u])+np.array([b-d,c-a])*bend*np.sin(u*np.pi)*np.cos(u*8)
        sl=np.s_[int((min(m[1],q[1])+4060)/4):int((max(m[1],q[1])+4132)/4),int((min(m[0],q[0])+4060)/4):int((max(m[0],q[0])+4132)/4)]
        dx,dz=x[sl]-m[0],z[sl]-m[1]
        v=q-m
        t=np.clip((dx*v[0]+dz*v[1])/np.dot(v,v),0,1)
        trail[sl]=np.maximum(trail[sl],ease((9.1-np.hypot(dx-t*v[0],dz-t*v[1]))/6.8))
        m=q
for a,b in links:
    road(*towns[a],*towns[b])
for i,v in enumerate(towns):
    for j in [1,2]:road(*v,*sites[10*i+j][:2])
for px,pz,typ,region in sites:
    assert sample(zone,px,pz)==region and sample(h,px,pz)>0,(px,pz,region)
cells=np.zeros(h.shape,dtype=[('y','<i2'),('region','u1'),('path','u1')])
cells['y']=np.round(h*16).astype('<i2')
cells['region']=zone
cells['path']=np.round(trail*255)
with out.open('wb') as f:
    f.write(b'MOON3401' if east else b'WIND3301')
    for pt in sites:f.write(struct.pack('<hhBB',*pt))
    cells.tofile(f)
print(out, out.stat().st_size, len(sites),'sites, height range',h.min(),h.max(),'dry area km2',(cells['y'][:-1,:-1]>0).sum()*16e-6)
for i,(a,b) in enumerate(towns):print(i,a,b,round(sample(h,a,b),2),zone[round((b+4096)/4),round((a+4096)/4)])
