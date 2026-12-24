"""Brass, lacquer and sailcloth for the Starwind mooring. Units are metres."""
navy = color('10365b', 11)
bluebell = color('197391', 11)
silk = color('ffe1a0', 11)
ruby = color('bb3937', 11)
brass = color('eb9f39', 6)
trim = color('ffe382', 6)
engine = color('213653', 6)
enamel = color('166076', 6)
lantern = color('ffce65', 7)
glass = color('58e0fa', 7)
cord = color('805135', 4)
teak = color('883f23', 4)

def band(center, radius, width, col, rot, n=32):
    last = V(center) + rot @ V((radius,0,0))
    for k in range(1,n+1):
        a = tau*k/n
        p = V(center)+rot@V((radius*cos(a),radius*sin(a),0))
        beam(last,p,width,col,N=5)
        last=p

def compass(center, size, rot):
    def p(a,r,depth):
        return V(center)+rot@V((r*size*cos(a),r*size*sin(a),depth))
    for k in range(8):
        a = k*tau/8
        tip = p(a,1 if k%2==0 else .59,.022)
        for s in (-1,1):
            tri=[tip,p(a+s*pi/8,.29,.03),p(a,0,.14*size)]
            poly(tri,trim if s>0 else brass)
    orb(p(0,0,.12*size),(.126*size,)*3,glass,10,5)

# A tapered gas cell with 24 independent stitched gores.
equator = 7.38
def surface(u,a,offset=0):
    r = 4.24*(max(0,1-u*u)**.54)*(1+.128*u)
    r = r*(.984+.016*cos(24*a))+offset
    return V((r*cos(a),equator+r*sin(a),u*10.98))
intervals = [-1,-.99,-.966,-.938,-.903,-.87,-.81,-.74,-.68,-.63,-.565,
             -.49,-.412,-.33,-.23,-.12,0,.12,.23,.33,.412,.49,.565,.63,.68,.74,.81,.87,.903,.938,.966,.99,1]
for k in range(48):
    a=k*tau/48
    gore=k//2
    for u,v in zip(intervals,intervals[1:]):
        r=abs((u+v)/2)
        belt=abs(sin(a+pi/48))
        dye=bluebell if gore%2==0 else navy
        if r<.49:
            dye = silk if belt>.7 else navy if belt<.28 else bluebell
        if .565<r<.68:
            dye=ruby if gore%2 else silk
        if .74<r<.87:
            dye=silk
        if .87<r<.94:
            dye=ruby
        if r>.966 or .68<r<.74 or .49<r<.565:
            dye=brass
        b=a+tau/48
        poly([surface(u,a),surface(v,a),surface(v,b),surface(u,b)],tint(dye,1 if k%2 else .92))
for i in range(24):
    a=i*tau/24
    for u,v in zip(intervals,intervals[1:]):
        beam(surface(u,a),surface(v,a),.032,brass,N=4)
for u in [-.873,-.68,-.49,-.265,.265,.49,.68,.873]:
    for i in range(48):
        beam(surface(u,i*tau/48,.023),surface(u,(i+1)*tau/48,.023),.071,trim,N=5)
for s in (-1,1):
    # Star compass on each side of the gas cell.
    rot=Y(s*pi/2)
    beam((s*3.71,equator,0),(s*4.31,equator,0),1.92,navy,1.8,36)
    band((s*4.32,equator,0),1.8,.072,brass,rot)
    band((s*4.34,equator,0),1.35,.038,trim,rot)
    compass((4.36*s,equator,0),1.71,rot)
    for j in range(16):
        a=j*tau/16
        orb((s*4.34,equator+1.6*sin(a),1.6*cos(a)),(.052,)*3,lantern,6,4)
    for z in [-7.5,-5.39,-2.89,2.89,5.39,7.5]:
        a=pi*1.5+s*.65
        p=surface(z/10.98,a)
        # Terminate the outer lines in sockets on the gunwales.
        post = (1.19*s,.376,z*.665)
        beam(p,post,.052,cord,N=5)
        orb(post,(.114,.146,.114),brass,7,4)
        beam(p,(-.23*s,1.73,z*.39-.366),.028,brass,N=5)
# Swept fins meet a gold counterweight on the tail.
for i in range(4):
    rot=Z(i*pi/2+pi/4)
    pts=[(0,1.4,-10.1),(0,5.3,-12.22),(0,5.4,-10.91),(0,3.46,-6.11)]
    hull=[rot@V(p)+V((0,equator,0)) for p in pts]
    # Real thickness prevents shimmer where the front and back share the depth buffer.
    offset=rot@V((.041,0,0))
    poly([p+offset for p in hull],ruby)
    poly([p-offset for p in hull[::-1]],ruby)
    for j,p in enumerate(hull):
        q=hull[j-1]
        poly([p-offset,q-offset,q+offset,p+offset],brass)
    for j,q in enumerate(hull):
        beam(hull[j-1],q,.112,brass,N=7)
    beam(hull[0].lerp(hull[1],.73),hull[3].lerp(hull[2],.73),.156,trim)
for s in (-1,1):
    beam((0,equator,s*10.5),(0,equator,s*11.42),.82,brass,.19,16)
    orb((0,equator,s*11.37),(.31,)*3,glass)
save('aeroCell')

# Clinker-built keel with stepped galleries, leaded windows and a lookout.
for i,(y,h,x,z) in enumerate([(-1.52,.42,.66,3.36),(-1.1,.52,1.02,4.57),(-.58,.48,1.36,5.46),(-.1,.36,1.69,6.08)]):
    lathe((0,y,0),[(0,x,z),(h,x+.34,z+.65)],teak if i%2==0 else navy,24)
    lathe((0,y,0),[(h-.09,x+.38,z+.71),(h+.02,x+.38,z+.71)],brass,24)
lathe((0,0,0),[(.23,2.13,6.79),(.38,2.16,6.86)],light,24)
box((0,1.02,-.46),(2.69,1.34,6.91),teak)
for s in (-1,1):
    for j in range(8):
        z=-3.52+j*.87
        box((s*1.355,1.06,z),(.085,.79,.63),lantern)
        box((s*1.403,1.12,z),(.06,.895,.052),brass)
        box((s*1.403,1.12,z),(.06,.048,.71),brass)
    for j in range(10):
        a=(j+1)*pi/11
        p=(s*2.13*sin(a),.34,6.68*cos(a))
        q=(p[0],.95,p[2])
        beam(p,q,.043,brass)
        if j:beam(last,q,.056,brass)
        last=q
    for j in range(8):
        z=-3.92+j*1.11
        x=1.72*(1-(z/6.32)**2)**.5
        beam((s*(x-.21),-.2,z),(s*(x+.03),-.2,z),.208,brass,N=12)
        beam((s*x,-.2,z),(s*(x+.052),-.2,z),.147,glass,N=12)
    beam((0,.66,-3),(3.36*s,.62,-3.28),.185,engine,N=8)
    beam((s*1.26,-.72,-1.78),(3.36*s,.62,-3.28),.096,brass,N=7)
    for z,r,d,c in [(-4.26,.25,.37,brass),(-3.79,.46,.48,engine),(-3.12,.5,1.06,enamel),(-2.49,.49,.19,brass),(-2.33,.39,.14,glass)]:
        cyl((3.36*s,.62,z),r,d,c,16,rot=X(pi/2))
    for j in range(6):
        beam((3.36*s,.62,-3.76+j*.178),(3.36*s,.62,-3.7+j*.178),.51,brass,N=14)
box((0,1.065,3.037),(2.2,.85,.069),lantern)
for i in range(5):box((-.94+i*.47,1.065,3.09),(.062,1.18,.054),brass)
box((0,1.73,-.47),(3.25,.22,7.6),brass)
box((0,1.926,-.47),(3.13,.21,7.38),enamel)
for z in (-3,-1.72):
    cyl((0,2.56,z),.3,1.66,engine)
    cyl((0,3.21,z),.4,.24,brass)
    cyl((0,3.36,z),.29,.13,glass)
for s in (-1,1):
    for j in range(6):
        z=4.1+j*.475
        x=s*1.76*(1-(z/6.83)**2)**.5
        beam((x,.4,z),(x,.79,z),.041,brass)
        if j:beam(prev,(x,.79,z),.059,brass)
        prev=(x,.79,z)
for j in range(13):
    z=3.5+j*.251
    l=1.76*(1-(z/6.83)**2)**.5
    box((0,.389,z),(2*l,.017,.226),teak)
beam((0,-.91,4.05),(0,.91,7.78),.27,brass,.092)
compass((0,.92,7.78),.86,X(0))
orb((0,-1.49,0),(.4,.31,.4),lantern)
save('aeroCabin')

# Twin counter-rotating, variable-chord airscrews.
for i in range(3):
    rot=Z(tau*i/3)
    for k in range(9):
        a=k/9
        p=rot@V((.31*a*a,.174+1.26*a,0))
        box(p,(.17+.21*sin(pi*a),.21,.082),brass if k>=7 else enamel,rot@Y(.45-.31*a)@Z(-.41*a))
cyl((0,0,0),.26,.51,brass,12,rot=X(pi/2))
orb((0,0,-.24),(.14,)*3,glass)
save('aeroProp')


# Octagonal harbour tower with wraparound balcony and four clock faces.
lathe((0,0,0),[(-1,3.05,3.05),(.81,3.05,3.05),(1.06,2.54,2.54),
               (9.05,2.07,2.07),(10.01,3.03,3.03)],stone,8,phase=pi/8)
for i in range(8):
    a=tau*i/8
    r=Y(a)
    def side(x,y,z):
        return r@V((x,y,z))
    beam(side(.995,.77,2.36),side(.799,9.13,1.9),.13,teak)
    for j in range(2):
        p=side(0,3.7+3.24*j,2.24-j*.17)
        box(p,(1.07,2.05,.24),teak,r)
        box(p+side(0,0,.134),(.76,1.73,.123),lantern,r)
        box(p+side(0,0,.21),(.07,1.73,.094),brass,r)
        box(p+side(0,.253,.21),(.83,.09,.094),brass,r)
    for k in (-1,0,1):
        p=side(k*.77,9.87,2.88)
        beam(p,p+V((0,1.25,0)),.059,brass)
    beam(side(-1.19,11,2.88),side(1.19,11,2.88),.094,brass)
    beam(side(0,7.86,1.93),side(0,9.68,2.96),.21,teak)
    if i%2==0:
        box(side(0,11.57,1.97),(1.74,1.98,.21),navy,r)
        beam(side(0,11.61,2.02),side(0,11.61,2.22),.923,brass,N=24)
        beam(side(0,11.61,2.23),side(0,11.61,2.26),.784,lantern,N=24)
        for j in range(12):
            ang=tau*j/12
            beam(side(.55*sin(ang),11.61+.55*cos(ang),2.27),side(.72*sin(ang),11.61+.72*cos(ang),2.27),.035,engine)
        beam(side(-.34,11.89,2.284),side(0,11.61,2.284),.069,engine)
        beam(side(0,11.61,2.284),side(.5,11.99,2.284),.052,engine)
    else:
        box(side(0,11.57,1.98),(1.32,1.74,.15),glass,r)
        for s in [-1,0,1]:
            box(side(s*.61,11.57,2.12),(.092,2.08,.12),teak,r)
for y,r,h,c in [(1.1,2.69,.3,shadow),(5.36,2.54,.27,brass),(9.9,3.36,.42,teak),
                (10.04,3.42,.115,brass),(11.43,2.1,2.83,navy),(12.86,3.1,.22,brass)]:
    cyl((0,y,0),r,h,c,8)
lathe((0,12.96,0),[(0,3.12,3.12),(.7,2.22,2.22),(2.37,1.09,1.09),(3.75,.28,.28)],enamel,8)
for j in range(8):
    a=j*pi/4
    for y,h,u,v in [(12.98,.71,3.12,2.22),(13.69,1.65,2.22,1.09),(15.34,1.35,1.09,.28)]:
        beam((u*cos(a),y,u*sin(a)),(v*cos(a),y+h,v*sin(a)),.084,brass)
cyl((0,17.19,0),.106,2.15,brass)
orb((0,16.8,0),(.46,)*3,glass)
compass((0,18.3,0),1.21,Y(-pi/2))
save('aeroTower')

# Round landing pad. All upper faces lie within 2 cm of the walking surface.
cyl((0,-.22,0),10.1,.38,shadow,64)
for i in range(49):
    z=(i-24)*.4
    w=2*math.sqrt(100-(abs(z)+.19)**2)
    box((0,-.032,z),(w,.073,.389),tint(light,.81+.19*(.5+.5*sin(i*4.1))))
for r in (9.68,9.23,6.83,4.02):
    band((0,.002,0),r,.033,brass,X(pi/2),96)
for i in range(32):
    a=i*tau/32
    box((8.96*cos(a),.01,8.96*sin(a)),(.72 if i%4==0 else .31,.018,.135),trim,Y(-a))
for i in range(8):
    a=tau*i/8
    for s in (-1,1):
        b=a+s*.333
        poly([(0,.013,0),(cos(b)*2.53,.013,sin(b)*2.53),(cos(a)*(6.51 if i%2==0 else 4.94),.013,sin(a)*(6.51 if i%2==0 else 4.94))],navy if s>0 else brass)
save('aeroApron')

# Dock lamps, woven cables and hoist.
cyl((0,.05,0),.57,.42,shadow)
cyl((0,1.02,0),.242,1.94,enamel,10,.153)
for y in (.34,1.58,1.88,2.62):
    cyl((0,y,0),.34,.13,brass)
cyl((0,2.26,0),.294,.67,lantern,8)
cyl((0,2.87,0),.5,.43,navy,8,.05)
orb((0,3.16,0),(.11,)*3,glass,8,4)
for i in range(4):
    x,z=.23*cos(i*pi/2),.23*sin(i*pi/2)
    box((x,2.27,z),(.06,.71,.06),brass)
save('aeroBeacon')

cyl((0,.84,0),1.14,1.82,shadow)
for s in (-1,1):
    for t in (-1,1):
        beam((s*.61,1,t*.61),(s*.43,8,t*.43),.36,teak,square=True)
        for j in range(3):
            y=1.63+j*2.1
            beam((s*.51,y,t*.51),(-s*.51,y+2.1,t*.51),.16,brass,square=True)
    beam((s*.52,6.54,-2.28),(s*.52,8.41,5.37),.28,teak,square=True)
    beam((s*.51,3.95,0),(s*.51,7.61,3.21),.23,brass,square=True)
    beam((s*.51,9.66,0),(s*.51,8.41,5.37),.053,engine,N=6)
cyl((0,8.88,0),.28,2.34,brass)
box((0,6.2,-1.9),(1.61,1.43,1.4),engine)
cyl((0,8.37,5.28),.47,1.3,brass,14,rot=Z(pi/2))
for s in (-1,1):
    beam((s*.41,8.31,5.3),(s*.4,4.7,5.3),.061,cord)
box((0,4.17,5.3),(1.53,1.47,1.53),light)
for s in (-1,1):
    box((s*.53,4.17,5.3),(.16,1.53,1.59),engine)
    box((0,4.17+s*.58,5.3),(1.59,.124,1.56),teak)
save('aeroHoist')

for i,(x,y,z) in enumerate([(-.71,.67,.12),(.77,.67,0),(.19,2,-.03)]):
    box((x,y,z),(1.31,1.31,1.31),light)
    for s in (-1,1):
        box((x+s*.49,y,z),(.131,1.35,1.38),teak)
        box((x,y+s*.512,z),(1.35,.125,1.42),teak)
        box((x,y,z+s*.67),(.136,1.44,.05),brass,Z(.77))
save('aeroCargo')

