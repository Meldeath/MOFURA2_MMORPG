"""The sun court. Local +Z points from the landing towards the apse."""
random.seed(7702)
marble=color('efdcb9',61); alabaster=color('fff6da',61); rose=color('ac7266',61)
shadow=color('332742',62); lapis=color('142449',62); jade=color('155465',62)
metal=color('e09832',63); edge=color('ffd874',63); dark=color('6b342a',63)
goldlit=color('ffd672',64); ice=color('48deef',64)
ruby=color('db2c4d',65); blue=color('226ace',65); lilac=color('9346ce',65)
coral=color('ff7754',65); cream=color('ffdf76',65); teal=color('22c9ba',65); cobalt=color('272885',65)
def lat(levels,c,n=20):
    lathe((0,0,0),[(y,r,r) for y,r in levels],c,n)
def hoop(p,r,r2,c,N=64):
    for j in range(N):
        def f(a):return V(p)+V((r*sin(a),r*cos(a),0))
        beam(f(j*tau/N),f((j+1)*tau/N),r2,c,N=6)
def ray(a,r,d=0):return V((r*sin(a),r*cos(a),d))
def frame(q,w,c):
    for a,b in zip(q,q[1:]+q[:1]):beam(a,b,w,c,N=5)
# Pearl limestone facade and triumphal arch. The double doors fit the six metre opening.
for s in [-1,1]:
    box((s*7.39,8,0),(8.78,16,.84),marble)
    for y,h,w,c in [(.32,.64,1.56,rose),(.68,.12,1.68,metal),(1.04,.52,1.14,alabaster),
                    (6.81,.25,1.06,metal),(13.62,.37,1.49,rose),(14.05,.65,1.7,marble),(14.58,.38,1.96,metal)]:
        box((s*7.41,y,0),(8.69,h,w),c)
    for x in [3.42,4.12,10.38,11.3]:
        for d in [-.47,.47]:
            cyl((s*x,6.92,d),.32,13.84,alabaster,12,.264)
            for y in [1.54,6.83,13.27]:cyl((s*x,y,d),.366,.24,metal,12)
    box((s*7.32,7.58,-.451),(5.14,11.72,.28),lapis)
    for x in [4.78,9.86]:
        box((x*s,7.58,-.621),(.11,11.72,.18),edge)
box((0,11.95,0),(6,8.1,.87),lapis)
for z in [-.58,.58]:
    for k in range(24):
        a=pi*k/24;b=pi*(k+1)/24
        def arch(u,r):return V((r*cos(u),7.74+r*sin(u),z))
        poly([arch(a,3),arch(b,3),arch(b,4.61),arch(a,4.61)],alabaster if k%2 else marble)
        for r,w,c in [(3,.085,edge),(3.33,.21,metal),(3.69,.031,goldlit),(4.55,.156,edge)]:
            beam(arch(a,r),arch(b,r),w,c,N=6)
        if k%2:orb(arch((a+b)/2,4.06),(.19,.19,.16),jade,6,4)
    for x in [-2.99,2.99]:beam((x,0,z),(x,7.74,z),.113,edge,N=8)
box((0,15.77,0),(24.1,1.02,1.85),rose)
box((0,16.33,0),(24.6,.24,2.12),metal)
save('solGate')
# One leaf with recessed lozenges, hammered bosses and a half solar disc.
box((1.51,3.98,0),(3.04,7.96,.36),lapis)
for d in [-1,1]:
    for x in [.108,2.887]:
        box((x,3.97,.23*d),(.176,7.94,.139),metal)
    for y in [.18,3.78,7.78]:
        box((1.49,y,.239*d),(2.98,.201,.133),edge)
    for y in [1.84,5.94]:
        def diamond(x,y,w,h,z):
            return [V((x+w*sin(k*pi/2),y+h*cos(k*pi/2),z)) for k in range(4)]
        for k,c in enumerate([metal,jade,lapis]):
            q=diamond(1.5,y,1.25-.17*k,1.65-.22*k,(.236+.021*k)*d)
            poly(q,c);frame(q,.036,edge)
        orb((1.5,y,.31*d),(.177,.349,.145),goldlit,7,5)
    for j in range(11):
        orb((2.87,.57+j*.686,.341*d),(.072,.072,.073),edge,7,4)
    for j in range(18):
        a=j*pi/18;b=(j+1)*pi/18
        def point(u,r):return V((r*sin(u),3.78+r*cos(u),.396*d))
        poly([point(a,0),point(a,1.31),point(b,1.31)],jade)
        for r in [.65,1.31]:
            beam(point(a,r),point(b,r),.064,edge,N=6)
        poly([point(a,.62),point((a+b)/2,1.17),point(b,.62)],goldlit)
save('solDoor')
# Balusters on the landing. Local Z spans four metres.
for y,w,h,c in [(0,.47,.19,rose),(.123,.41,.117,alabaster),(.94,.375,.14,marble),(1.046,.361,.069,metal)]:
    box((0,y,0),(w,h,4.01),c)
for j in range(8):
    p=(0,0,-1.75+j*.5)
    lathe(p,[(.17,.123,.123),(.31,.079,.079),(.49,.14,.14),(.78,.055,.055),(.91,.116,.116)],marble,8)
box((0,.567,-2),(.46,1.231,.46),alabaster)
box((0,1.184,-2),(.515,.133,.515),metal)
orb((0,1.44,-2),(.13,.221,.13),goldlit,8,6)
save('solRail')
# Fluted columns and gilded lotus capitals.
lat([(0,.98),(.29,.98),(.43,.79),(.75,.72),(1.03,.66),(9.68,.529),(10,.727),
     (10.92,1.17),(11.33,1.17),(11.56,.77),(13,.68)],alabaster,24)
for j in range(12):
    a=j*tau/12
    beam((.639*cos(a),1.04,.639*sin(a)),(.534*cos(a),9.73,.534*sin(a)),.046,metal,.038,5)
    def arc(b,r,y):return V((cos(b)*r,y,sin(b)*r))
    for s in [-1,1]:
        poly([arc(a,.69,9.88),arc(a+s*.244,.95,10.58),arc(a,1.23,11.02),arc(a,1.04,10.67)],
             jade if s<0 else lapis)
        beam(arc(a+s*.244,.95,10.58),arc(a,1.23,11.02),.036,metal,N=5)
for y,r,h,c in [(.31,1,.086,metal),(.8,.83,.15,metal),(1.06,.782,.199,jade),(1.24,.74,.09,edge),
                 (9.36,.612,.29,lapis),(9.59,.657,.14,edge),(9.84,.689,.15,metal),(11.08,1.24,.14,metal),
                 (11.36,1.24,.193,goldlit),(11.55,1.24,.139,metal)]:
    cyl((0,y,0),r,h,c,24)
save('solPillar')
# Leaded windows. Each lancet is split into small panes with a central medallion.
def glass(p,r,N,theme):
    p=V(p)
    for j in range(N):
        a=tau*j/N;b=tau*(j+1)/N
        def tile(u,w):return p+ray(u,w*r,0)
        q=[tile(a,.19),tile(a,.67),tile((a+b)/2,.95),tile(b,.67),tile(b,.19)]
        poly(q,theme[j%len(theme)])
        frame(q,r*.016,metal)
    for v in [.17,.95,1.0]:hoop(p,v*r,.027*r,edge,32)
    orb(p,(.175*r,.175*r,.09),cream,9,5)
for j in [-1,0,1]:
    x=j*1.74
    h=8.2-1.42*abs(j)
    def crown(u,v):return V((x+u*.797,1.1+v*h+.86*max(0,v)**6*(1-abs(u)),0))
    for row in range(9):
        for col in range(4):
            u=col*.5-1;v=row/9
            points=[crown(u,v),crown(u+.5,v),crown(u+.5,v+1/9),crown(u,v+1/9)]
            poly(points,[blue,teal,lilac,cobalt][(row+col+j)%4])
            frame(points,.021,shadow)
    for s in [-1,1]:
        beam(crown(s,0),crown(s,1),.075,metal)
        beam(crown(s,1),crown(0,1),.075,metal)
    glass((x,4.1+.64*j,-.124),.719,8,[coral,cream,ruby])
glass((0,11.671,0),1.66,16,[lilac,blue,teal,cream])
save('solGlass')
# Ribbed barrel vault. Brass diagonal ribs intersect at a hanging lantern.
def roof(u,z,r=6.91):
    return V((cos(u)*r,11.56+sin(u)*r,z))
for j in range(28):
    a=j*pi/28;b=(j+1)*pi/28
    poly([roof(a,-4),roof(b,-4),roof(b,4),roof(a,4)],lapis if j%2 else shadow)
    for z in [-4,0]:
        beam(roof(a,z),roof(b,z),.16 if z else .065,metal,N=6)
        if z:beam(roof(a,z,6.76),roof(b,z,6.76),.058,edge,N=5)
    for sign in [1,-1]:
        beam(roof(a,sign*(j/3.5-4)),roof(b,sign*((j+1)/3.5-4)),.071,metal,N=5)
    beam(roof(a,-4),roof(a,4),.026,dark,N=5)
for j in range(238):
    p=roof(R(.04,3.1),R(-3.98,3.98),6.853)
    r=R(.016,.055)
    orb(p,(r,r,r),goldlit,4,3)
for sign in [-1,1]:
    box((sign*8.731,12.77,0),(3.66,.31,8),lapis)
    box((sign*6.94,11.61,0),(.41,.295,8),metal)
    box((sign*6.94,12.22,0),(.34,1,8),jade)
save('solVault')
# A six-armed oil lamp, with pinched necks and a lower crystal.
beam((0,1.1,0),(0,6.55,0),.043,metal)
lat([(-1.69,.01),(-.8,.48),(.17,.593),(1.35,.127)],cream,10)
for j in range(6):
    a=j*tau/6
    q=V((1.22*cos(a),0,1.22*sin(a)))
    beam((0,1.89,0),q,.033,metal,N=5)
    beam((0,-.87,0),q,.058,metal,N=6)
    beam(q,(1.22*cos(a+pi/3),0,1.22*sin(a+pi/3)),.103,metal,N=6)
    cyl(q+V((0,.121,0)),.127,.342,alabaster)
    orb(q+V((0,.467,0)),(.121,.28,.121),goldlit,8,5)
    orb(q+V((0,-.316,0)),(.143,.349,.143),ice,6,4)
save('solLamp')
# Oculus and rectangular spandrels. Keep the central circle physically open.
for j in range(96):
    a=j*tau/96;b=(j+1)*tau/96
    def p(u,r,d=0):return ray(u,r,d)
    def outer(u):return p(u,min(10.88/max(.001,abs(sin(u))), (12.14 if cos(u)>0 else 8.09)/max(.001,abs(cos(u)))))
    poly([p(a,6.23),p(b,6.23),outer(b),outer(a)],shadow if j%2 else lapis)
    for w in [6.4,7.6]:
        poly([p(a,w,-.05),p(b,w,-.05),p(b,w+.23,-.05),p(a,w+.23,-.05)],metal if j%2 else edge)
    if j%2==0:
        q=[p(a,6.71,-.1),p(a+.04,7.07,-.1),p(a,7.51,-.1),p(a-.04,7.07,-.1)]
        poly(q,teal if j%4 else cream)
        frame(q,.029,edge)
for w,c in [(6.28,edge),(6.63,metal),(7.51,edge),(7.89,metal)]:hoop((0,0,-.12),w,.096,c,96)
save('solFrame')
# Sixteen independent shutters hinged at the circumference of the window.
def pane(k,r):return ray(k*pi/16,r,-.042*sin(pi*r/6.33))
for k in range(6):
    u=k/3-1;v=u+1/3
    for j,(ra,rb) in enumerate(zip([.017,1,1.51,2.47,4.23,4.72,5.78],[1,1.51,2.47,4.23,4.72,5.78,6.53])):
        def tile(b,r):
            return pane(b,r*(1-.099*b*b*sin(r*1.008)**2))
        q=[tile(u,ra),tile(v,ra),tile(v,rb),tile(u,rb)]
        c=([cream,coral,ruby,lilac,teal,blue,cobalt] if k in (0,5) else
            [cream,ruby,coral,blue,lilac,teal,blue] if k in (1,4) else
            [coral,cream,ruby,teal,cream,lilac,coral])[j]
        poly(q,c);frame(q,.027,metal)
for s in [-1,1]:
    beam(pane(s,.1),pane(s,6.47),.063,edge)
    beam(pane(0,1.61),pane(s*.61,3.29),.053,metal)
    beam(pane(s*.61,3.29),pane(0,4.31),.053,metal)
orb((0,3.22,-.144),(.22,.71,.12),cream,7,6)
save('solShutter')
# Light lenses carried by the two side pedestals.
lat([(0,.79),(.21,.79),(.32,.61),(.46,.56),(.916,.38),(1.27,.71),(1.45,.69)],lapis)
for y,r,h,c in [(.13,.838,.125,metal),(.41,.64,.14,edge),(.62,.557,.087,jade),(1.26,.76,.19,metal),(1.453,.74,.1,edge)]:
    cyl((0,y,0),r,h,c,24)
for j in range(12):
    a=j*tau/12
    p=V((.68*sin(a),1.44,.68*cos(a)))
    q=V((.61*sin(a),1.82,.61*cos(a)))
    beam(p,q,.075,edge,.017,5)
    orb(q,(.067,.109,.067),goldlit,6,4)
save('solPlinth')
# Matte exterior sea, reflected floor geometry is built separately in the renderer.
poly([(-258,0,-258),(258,0,-258),(258,0,258),(-258,0,258)],color('478cab',66))
save('solSea')

