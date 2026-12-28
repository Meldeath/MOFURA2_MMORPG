"""An enamel star atlas. The six landscapes stand on miniature navigational instruments."""
random.seed(14071)
gold=color('ffcf70',75)
bronze=color('b66937',75)
blue=color('112854',76)
black=color('0a1b32',76)
jade=color('3ef8ef',77)
ivory=color('ffe4a5',77)
opal=color('fff4e0',78)
def pt(a,r,z=0):
    return V((sin(a)*r,cos(a)*r,z))
def band(r,s,z,c,n=128):
    for k in range(n):
        a=k*tau/n;b=(k+1)*tau/n
        poly([pt(a,r,z),pt(b,r,z),pt(b,s,z),pt(a,s,z)],c)
def hoop(r,z,w,c,n=128):
    for j in range(n):beam(pt(j*tau/n,r,z),pt((j+1)*tau/n,r,z),w,c,N=6)
# An astrolabe with openwork tracery, a measuring limb and separate moving scales.
band(3.08,3.6,0,blue);band(2.54,2.71,0,blue)
for r,w,c in [(2.49,.022,gold),(2.71,.042,bronze),(3.08,.052,gold),(3.57,.062,gold),(3.73,.016,ivory)]:
    hoop(r,-.04,w,c)
for j in range(120):
    a=tau*j/120
    beam(pt(a,3.19 if j%5==0 else 3.36,-.057),pt(a,3.53,-.056),.034 if j%5==0 else .013,gold,N=4)
    if j%5==0:
        for s in [-1,1]:
            poly([pt(a,3.99,-.08),pt(a+s*.062,3.64,-.08),pt(a,3.29,-.17)],gold if s<0 else bronze)
        orb(pt(a,3.65,-.16),(.056,.083,.04),jade,7,4,Z(-a))
    for m in (-1,1):
        def lace(u):
            return pt(tau*u/120,2.90+m*.172*sin(tau*u/10),-.053)
        beam(lace(j),lace(j+1),.022,gold,N=5)
save('atlasLimb')
hoop(2.21,0,.051,gold)
hoop(2.09,.01,.021,jade)
for j in range(12):
    a=tau*j/12
    for s in (-1,1):
        p=pt(a,2.51)
        for k in range(10):
            t=(k+1)/10
            q=pt(a+s*.237*sin(t*pi*.81),2.51-1.48*t,-.18*sin(pi*t))
            beam(p,q,.03,gold,.024,5); p=q
    orb(pt(a,2.21,-.084),(.081,.144,.094),ivory,7,4,Z(-a))
save('atlasLace')
# A compass rose of solid, sharply bevelled spear points.
for i in range(16):
    a=tau*i/16
    length=2.0 if not i%4 else 1.36 if not i%2 else .89
    for s in (-1,1):
        base=pt(a+s*.349,.57,.015)
        shoulder=pt(a,.65,-.31)
        poly([pt(a,.3,.02),base,shoulder],bronze)
        poly([shoulder,base,pt(a,length,-.016)],gold if s>0 else ivory)
        beam(pt(a,length,-.016),base,.018,gold,N=4)
hoop(.58,-.32,.074,gold,36)
orb((0,0,-.37),(.492,.492,.352),opal,12,7,sm=False)
save('atlasRose')
# A single kite, hinged independently in the final sequence.
for s in (-1,1):
    rim=[V((0,.82,0)),V((s*.53,1.35,-.15)),V((s*.73,2.76,-.42)),
         V((s*.49,3.57,-.33)),V((0,4.86,0))]
    for k in range(4):
        p,q=rim[k:k+2]
        poly([p,q,V((0,2.79,-.7))],opal if k%2 else blue)
        beam(p,q,.057,gold,N=6)
        beam(p,(0,2.79,-.7),.026,ivory,N=5)
    poly([(0,2.11,-.81),(s*.25,2.81,-.73),(0,3.81,-.57)],jade)
beam((0,.82,0),(0,4.86,0),.046,gold,N=6)
save('atlasWing')
# Pocket worlds on polished brass pedestals with glass insets.
for y,r,h,rt,c in [(-.88,.16,.44,.97,bronze),(-.53,1,.28,1.87,blue),(-.31,1.88,.16,2.04,gold),
                   (-.126,2.04,.23,2.11,black),(-.024,2.124,.084,2.14,gold),(.021,1.99,.054,1.93,blue)]:
    cyl((0,y,0),r,h,c,56,rt)
for j in range(32):
    a=j*tau/32
    v=V((sin(a),0,cos(a)))
    beam(v*2.052+V((0,-.24,0)),v*2.112+V((0,-.102,0)),.037,gold,N=4)
    if j%4==0:
        orb(v*2.089+V((0,-.206,0)),(.11,.11,.12),opal,6,4)
        beam(v*1.29+V((0,-.55,0)),v*1.29+V((0,-.98,0)),.068,gold,.002,5)
orb((0,-1.05,0),(.186,.321,.186),opal,8,5,sm=False)
save('atlasPlinth')
# Inner and outer navigation tracks. The counter-rotating teeth are separate from the fixed bearings.
for r,w,c in [(1,.009,gold),(.924,.005,bronze),(.898,.002,jade)]:
    hoop(r,0,w,c,192)
for j in range(144):
    a=tau*j/144
    beam(pt(a,.93),pt(a,.987 if j%4==0 else .953),.0023,gold,N=4)
save('atlasTrack')
# Crescent on the end of each course marker.
for j in range(24):
    a=j*pi/24;b=(j+1)*pi/24
    q=lambda t:V((.218*sin(t),.48*cos(t),0))
    poly([pt(a,.48),pt(b,.48),q(b),q(a)],ivory)
save('atlasMoon')
