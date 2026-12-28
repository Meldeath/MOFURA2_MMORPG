"""Moon, lozenge and sun astrolabe. Separate rigid enamel panels hinge at the calyx."""
random.seed(10961)
gold=color('efae54',44); edge=color('ffd988',44)
brass=color('ae6935',44); black=color('0d2138',46)
sky=color('162446',50); enamel=color('197378',46)
lamp=color('fff2bf',43); electrum=color('ffffff',51)
def radial(a,r,z=0):
    return V((sin(a)*r,cos(a)*r,z))
def hoop(r,z,rr,c,N=72):
    for i in range(N):
        beam(radial(i*tau/N,r,z),radial((i+1)*tau/N,r,z),rr,c,N=6)
def band(r,w,z,c,N=96):
    for j in range(N):
        a=j*tau/N;b=(j+1)*tau/N
        poly([radial(a,r-w,z),radial(a,r+w,z),radial(b,r+w,z),radial(b,r-w,z)],c)
# The midnight blue field and chased bezel.
cyl((0,0,.185),4.53,.22,sky,96,rot=X(pi/2))
for r,sz,c in ((4.54,.096,brass),(4.437,.026,edge),(4.35,.019,gold),(4.07,.04,brass),
               (3.039,.023,gold),(1.94,.023,gold),(.811,.064,brass)):
    hoop(r,.036,sz,c)
for j in range(96):
    a=j*tau/96
    box(radial(a,4.228,.047),(.022,.166 if j%4==0 else .079,.048),edge,Z(-a))
    if j%8==0:
        for s in (-1,1):
            p=radial(a,4.54,0)
            q=radial(a+s*.047,4.29,.021)
            e=radial(a,4.08,.023)
            poly([p,q,e],brass if s>0 else gold)
            beam(p,q,.021,edge,N=5);beam(q,e,.017,gold,N=5)
        orb(radial(a,4.331,-.038),(.063,.119,.061),lamp,6,4,Z(-a))
for j in range(194):
    a=R(0,tau); r=R(.6,4.08)
    h=R(.007,.024)
    orb(radial(a,r,.055),(h,h,.015),edge,5,2)
save('nightPlate')
for k,r in enumerate((3.56,2.47,1.38)):
    band(r,.17,0,black)
    band(r,.077,-.019,enamel)
    for side in (-1,1):
        hoop(r+side*.162,-.014,.031,gold,72)
        hoop(r+side*.092,-.021,.012,edge,72)
    hoop(r,-.023,.015,electrum,72)
    for j in range(48):
        a=j*tau/48
        if j%4:
            box(radial(a,r,-.036),(.018,.103,.042),edge,Z(-a))
        else:
            box(radial(a,r,-.04),(.24,.24,.07),brass,Z(.7854-a))
            box(radial(a,r,-.083),(.167,.167,.043),black,Z(.7854-a))
            box(radial(a,r,-.111),(.081,.081,.037),electrum,Z(.7854-a))
    for s in (-1,1):
        p=radial(0,r,-.09)
        for j in range(10):
            a=(.3+j*.049)/r*s;b=(.3+(j+1)*.049)/r*s
            beam(radial(a,r+.264*cos(j*pi/19),-.116),radial(b,r+.264*cos((j+1)*pi/19),-.116),.029,edge,N=5)
    save('skyWheel'+str(k))
# A stationary quatrefoil marks the destination on each turning rail.
for j in range(4):
    a=j*pi/2
    for i in range(12):
        def notch(k):
            b=a+(k-6)*.086
            return radial(b,.464+.071*(1-abs(k-6)/6),0)
        beam(notch(i),notch(i+1),.032,electrum,N=6)
    beam(radial(a,.478),radial(a,.615),.057,edge,.001,5)
save('skySocket')
# Radial petals. The local +Z axis runs from the pivot out to the point.
def leaf(u,v):
    r=sin(u*pi)**.76
    return V((v*.911*r, .21*sin(pi*u)+.59*u**3+.285*v*v*r+.079*(1-abs(v))*r, .24+u*4.18))
for j in range(16):
    u=j/16;v=(j+1)/16
    for k in range(-4,4):
        a=k/4;b=(k+1)/4
        poly([leaf(u,a),leaf(u,b),leaf(v,b),leaf(v,a)],color('dcfeff',48) if abs(k+.5)<1 else color('97ccf8',48))
    for a in (-1,0,1):
        beam(leaf(u,a),leaf(v,a),.024 if a else .018,edge if a else lamp,N=6)
    if j in (4,8,12):
        for s in (-1,1):
            beam(leaf(u,0),leaf(u+.154,s*.79),.012,gold,N=5)
p=leaf(.849,0)+V((0,.06,0))
orb(p,(.133,.089,.274),electrum,6,5,X(-.21),sm=False)
orb(leaf(1,0),(.061,.061,.081),lamp,6,4)
save('prismLeaf')
for i in range(16):
    a=i*tau/16
    x,z=cos(a),sin(a)
    p=(x*.48,0,z*.48);q=(x*.81,.45,z*.81);e=(x*.89,.68+.31*(i%2),z*.89)
    beam(p,q,.033,gold,N=6)
    beam(q,e,.023,edge,N=6)
    orb(e,(.077,.122,.077),lamp,6,4)
save('calyx')
# One metre between the endpoints. Local Z is the optical axis.
beam((0,0,0),(0,0,1),.012,electrum,N=5)
save('starThread')
for i in range(4):
    a=i*pi/2
    beam((0,0,0),radial(a,1 if i%2==0 else .71),.18,electrum,.002,4)
orb((0,0,0),(.212,.212,.212),lamp,8,5)
save('starPoint')
