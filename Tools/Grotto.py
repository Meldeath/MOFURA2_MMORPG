"""The submerged orrery. Tunnel coordinates are relative to (32, 0, 99)."""
random.seed(15851)
def ease(x):
    t=min(1,max(0,x))
    return t*t*(3-2*t)
def path(z):
    return -.3+3.2*sin((z-64)*.145)*ease((z-64)/8)*ease((112-z)/10)
def width(z):
    return 6.95+.57*sin(z*.73)+5.86*ease((z-102)/13)
def height(z):
    return 8.94+.45*cos(z*.4)+8.44*ease((z-101)/14)
def here(x,y,z):
    return V((path(z)+x,y,z-99))
stone=color('5d73aa',41); shale=color('374573',41); flint=color('627990',41)
bronze=color('b26839',44); gold=color('ffc056',44); brass=color('ffd889',44)
ink=color('23345b',46); lapis=color('286182',46); rim=color('789db2',46)
lit=color('ffbe49',43); pearl=color('fff4af',43); ice=color('5afde8',43)
def cable(points,r,c,n=6):
    for a,b in zip(points,points[1:]):beam(a,b,r,c,N=n)
def ring(p,r,r2,rr,c,steps=56,orient=None):
    def pos(a):
        q=V((cos(a)*r,sin(a)*r2,0))
        return V(p)+(orient@q if orient else q)
    cable([pos(tau*j/steps) for j in range(steps+1)],rr,c)
def star(p,r,c,rot=None):
    for i in range(8):
        a=i*pi/4
        v=V((cos(a),sin(a),0))
        beam(p,V(p)+(rot@v if rot else v)*r*(.59 if i%2 else 1),r*.148,c,.004,4)
def stoneRing(p,r,h,c,s=8):
    lathe(p,[(-.58*h,r*.81,r*.81),(-.33*h,r,r),(.37*h,r,r),(.47*h,.91*r,.91*r),(.53*h,.55*r,.55*r)],c,s)
# Split triangular clefts in the ceiling and blue schist ledges at water level.
last=[]
for j in range(65):
    z=59+j*1.25
    pts=[]
    for i in range(28):
        a=pi*(i/27*1.18-.09)
        r=R(.95,1.17)
        q=here(cos(a)*width(z)*r,sin(a)*height(z)*r,z+(R(-.41,.41) if 0<j<64 else 0))
        pts.append(q)
        if last and i:
            c=tint(random.choice([stone,shale,flint]),R(.59,1.17))
            poly([last[i-1],last[i],pts[i]],c)
            poly([pts[i],pts[i-1],last[i-1]],tint(c,R(.62,1.23)))
    last=pts
box(here(0,6.2,139),(34,33,1.45),shale)
for side in (-1,1):
    for i in range(62):
        z=60+i*1.26
        x=width(z)
        for y in (-.2,1.05,3.33):
            r=R(.65,1.63)
            stoneRing(here(side*(x+R(-.18,.83)),y,z),r,R(1.47,4.63),tint(stone,R(.61,1.16)),random.randint(5,8))
        for j in range(4):
            a=R(.33,1.57)
            n=R(.06,.49)
            p=here(side*x*cos(a),height(z)*sin(a),z)
            d=min(R(1.61,6.18)*n,max(.72,p.y-4.34))
            beam(p+V((0,1.8,0)),p-V((R(-.37,.37),d,0)),n*1.9,tint(stone,R(.73,1.16)),.021,5)
save('vaultRock')
# Basalt gardens of prismatic quartz, broken geodes and small luminescent caps.
for group,hue in enumerate(('47f5ef','ab81ff','f375af')):
    for j in range(9):
        t=R(0,tau);r=R(.13,.98) if j else 0
        h=R(.49,2.29)*(1-r*.51) if j else 2.63
        w=R(.095,.285) if j else .352
        p=V((cos(t)*r,-.23,sin(t)*r))
        rot=Y(pi*.5-t)@X(r*.85)
        c=tint(color(hue,42),R(.73,1.15))
        lathe(p,[(0,w*.93,w*.93),(.36*h,w,w),(.79*h,w*.93,w*.93),(h,.002,.002)],c,6,False,rot)
        tip=p+rot@V((0,h,0))
        beam(p+rot@V((0,h*.76,-.865*w)),tip,.023,color(hue,43),.003,4)
    save('geode'+str(group))
for j in range(16):
    a=2.39996*j
    p=V((cos(a)*R(.17,.9),0,sin(a)*R(.17,.9)))
    h=R(.16,.75)
    q=p+V((.14*cos(a),h,.14*sin(a)))
    beam(p,q,.023,lapis,.014,5)
    w=R(.07,.22)
    lathe(q,[(0,w,w),(.058,.87*w,.87*w),(.627*w,.32*w,.32*w)],color('75f7db',43) if j%3 else color('ffad5b',43),8)
save('glowcaps')
# The star locks have a fixed load-bearing arch and two sliding half-discs.
for s in (-1,1):
    for j in range(7):
        stoneRing((s*3.98,j*.53,0),.816 if j in (1,5) else .661,.56,lapis,8)
    for y in (.39,1.27,2.94,3.23):cyl((s*3.98,y,0),.77,.136,gold,8)
    box((s*5.84,2.93,0),(3.21,8.26,1.07),ink)
    for i in range(4):
        box((s*(4.81+i*.67),3.46,-.67),(.062,7.93,.084),bronze)
    for y in (1.64,4.68):
        star((s*3.98,y,-.79),.56,lit)
        orb((s*3.98,y,-.8),(.17,.17,.12),pearl,8,4)
for i in range(23):
    a=(i+.5)*pi/23
    p=V((cos(a)*4.04,2.63+sin(a)*4.04,0))
    box(p,(1.28,.532,1.627),tint(rim,.61+.21*cos(i*1.75)),Z(a))
    box(p+V((0,0,-.811)),(.933,.452,.155),ink,Z(a))
    box(p+V((0,0,-.916)),(.16,.16,.09),lit if i%2 else gold,Z(a+.7854))
for r,w,c in ((3.38,.083,gold),(3.56,.032,ice),(4.57,.059,bronze)):
    cable([(r*cos(i*pi/60),2.63+r*sin(i*pi/60),-.89) for i in range(61)],w,c)
star((0,6.68,-1.1),.86,gold)
orb((0,6.68,-1.09),(.224,.224,.193),pearl)
save('tideArch')
for i in range(9):
    x=.231+i*.461
    box((x,2.679,0),(.457,9.09,.449),tint(ink,1+.09*cos(i)))
    box((x-.23,2.679,-.232),(.018,9.09,.063),bronze)
for r,w,c in ((.923,.084,gold),(1.185,.021,lit),(1.31,.034,gold),(2.69,.048,bronze),(2.82,.025,lit),(3.13,.08,gold)):
    cable([(r*sin(i*pi/48),2.32+r*cos(i*pi/48),-.32) for i in range(49)],w,c)
for j in range(9):
    a=(j+.5)*pi/9
    v=V((sin(a),cos(a),0))
    p=V((0,2.32,-.31))
    beam(p+v*1.365,p+v*2.631,.033,gold,N=5)
    box(p+v*2,(.31,.53,.101),lapis,Z(-a))
    box(p+v*2+V((0,0,-.082)),(.165,.165,.07),lit,Z(.7854-a))
    beam(p,p+v*.916,.061,brass,.009,4)
box((.046,2.55,-.35),(.093,9.59,.088),gold)
save('tideDoor')
# Celestial brasswork, meridians and a suspended faceted sun.
for r,w,c in ((.948,.011,lit),(1,.023,gold),(1.038,.006,brass)):
    ring((0,0,0),r,r,w,c,72)
for j in range(36):
    a=j*tau/36
    box((cos(a),sin(a),0),(.185 if j%3==0 else .089,.022,.057),brass,Z(a))
    if j%9==0:
        orb((cos(a),sin(a),0),(.089,.089,.089),pearl)
        star((cos(a),sin(a),.012),.216,lit)
save('sunDial')
for j in range(12):
    a=j*tau/12
    v=V((sin(a),cos(a),0))
    beam(v*.719,v*(1.627 if j%3==0 else 1.219),.159,gold,.002,4)
    orb(v*.78,(.149,.149,.149),lit,6,4)
orb((0,0,0),(.748,.748,.748),color('ffd684',42),12,7,sm=False)
ring((0,0,0),.804,.804,.02,pearl)
save('heartStar')
for j in range(9):
    r=4.37-j*.236
    cyl((0,.141*j,0),r,.15,lapis if j%2 else gold,32)
for i in range(12):
    a=i*tau/12
    p=V((3.46*cos(a),.806,3.46*sin(a)))
    beam(p,p+V((0,1.56,0)),.193,gold,.068,8)
    orb(p+V((0,1.58,0)),(.156,.34,.156),ice,6,4)
save('astralBase')

# Separate seals share the same inset. The three emblems read moon, diamond, sun.
for j in range(3):
    glowline=color('ffffff',47)
    cyl((0,0,0),.731,.093,ink,48,rot=X(pi/2))
    ring((0,0,-.06),.71,.71,.029,gold)
    ring((0,0,-.063),.661,.661,.015,glowline)
    if j==0:
        for i in range(32):
            def moonPt(k,inner):
                a=(k/32-.5)*pi
                return (.05+(.33 if inner else -.543)*cos(a),.52*sin(a),-.097)
            def cut(k):
                x,y,z=moonPt(k,True)
                return (.05-.22*cos((k/32-.5)*pi)**2,y,z)
            poly([moonPt(i,False),moonPt(i+1,False),cut(i+1),cut(i)],glowline)
        star((.22,.087,-.104),.212,glowline)
    elif j==1:
        for r in (.36,.55):
            cable([(sin(pi*i/2)*r*.73,cos(pi*i/2)*r,-.101) for i in range(5)],.035,glowline)
        orb((0,0,-.12),(.118,.22,.08),glowline,6,4)
    else:
        orb((0,0,-.107),(.227,.227,.07),glowline,16,6)
        for k in range(12):
            v=V((cos(k*pi/6),sin(k*pi/6),0))
            p=V((0,0,-.098))
            beam(p+v*.29,p+v*(.59 if k%2==0 else .458),.076,glowline,.002,4)
    save('lockSigil'+str(j))
