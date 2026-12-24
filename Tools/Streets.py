"""Outdoor architectural fittings and river planting. Loaded by Forge after Landscape."""
random.seed(34091)
chalk=color("eadbb6",26)
basalt=color("454963",26)
ashlar=color("b6a58c",26)
ocher=color("ae7040",4)
brassEdge=color("e6ae55",6)
lapis=color("193965",26)
cypress=color("325f51",4)

def arcwork(x,y,z,rx,ry,w,depth,c,n=23,whole=False,variation=0):
    """Individual voussoirs in the XY plane, including a solid intrados."""
    angle=(tau if whole else pi)/n
    for k in range(n):
        a=k*angle
        b=(k+1)*angle
        d=depth*(1+R(-variation,variation))
        col=tint(c,R(1-variation,1+variation))
        pts=[V((x+(rx+q)*cos(ang),y+(ry+q)*sin(ang),z))
             for ang,q in ((a,0),(a,w),(b,w),(b,0))]
        f=V((0,0,d*.5))
        poly([p+f for p in pts],col)
        poly([p-f for p in pts[::-1]],col)
        for j in range(4):
            poly([pts[j-1]-f,pts[j]-f,pts[j]+f,pts[j-1]+f],tint(col,.81))

def trail(origin,length,width,heading=0,palette=0,flowers=False):
    """Unequal trailing stems with folded paired leaves and small bell flowers."""
    rot=Y(heading)
    origin=V(origin)
    colors=[['276454','46783b','84a944','96ad4d'],['204c48','447843','57934c','6d9d37'],
            ['417747','5b8e37','8da638','b5c13d']][palette]
    for j in range(max(3,int(width*6))):
        x=R(-.5,.5)*width
        l=length*R(.33,1.)
        m=max(4,int(l*7))
        phase=R(0,tau)
        shade=random.choice(colors)
        for k in range(m):
            t=k/m
            p=origin+rot@V((x+.069*sin(phase+4*t),-l*t,.087+.046*cos(5*t+phase)))
            s=(1-.37*t)*R(.078,.166)
            if k==0:orb(p,(.24,.137,.163),color(shade,27),6,4,rot,False,.16)
            for side in (-1,1):
                a=rot@V((s*side,-s*.13,.021))
                b=rot@V((s*side*.57,-s*1.66,s*.5))
                c=tint(color(shade,27),R(.76,1.26))
                poly([p,p+a,p+b,p-a*.46],c)
            if flowers and k<m*.67 and R(0,1)<.32:
                bloom=color(random.choice(['ff9751','ffc370','f7a8ca','ed5360']),27)
                orb(p+rot@V((0,-.07,.103)),(.055,.075,.065),bloom,5,3,None,False)
def colonnette(x,y,z,h,r):
    profile=[(0,1.56),(.084,1.56),(.086,1.21),(.14,1.21),(.185,.97),(.78,.89),
             (.81,1.05),(.844,1.05),(.91,1.59),(1.,1.59)]
    lathe((x,y,z),[(v*h,q*r,q*r) for v,q in profile],chalk,10)
    for f in (.143,.781,.933):
        cyl((x,y+h*f,z),r*(1.64 if f>.9 else 1.25),.064,brassEdge,10)

# A double row of stone voussoirs with recessed joints and a brass archivolt.
for side in (-1,1):
    arcwork(0,0,side*1.432,2.34,2.14,.53,.148,ashlar,27,variation=.123)
    arcwork(0,0,side*1.521,2.327,2.118,.073,.118,chalk,32)
    arcwork(0,0,side*1.557,2.435,2.222,.038,.082,brassEdge,32)
    arcwork(0,0,side*1.51,2.81,2.60,.077,.104,basalt,32)
    for k in range(1,14):
        a=(k-.5)*pi/13
        box((2.64*cos(a),2.414*sin(a),side*1.572),(.103,.103,.099),brassEdge,Z(a+pi/4))
    for s in (-1,1):
        colonnette(2.555*s,-3.68,1.53*side,3.67,.176)
        colonnette(2.977*s,-3.68,1.543*side,3.67,.122)
        box((s*2.79,0,side*1.52),(.91,.155,.6),basalt)
        box((s*2.79,-.14,side*1.52),(.95,.1,.627),chalk)
        for row in range(4):
            box((2.67*s,1.39+row*.329,side*1.558),(.15,.15,.106),brassEdge,Z(pi/4))
        trail((s*1.96,3.015,side*1.528),1.345,1.3,pi if side==-1 else 0,0,True)
        trail((s*2.76,5.89,side*1.49),1.595,1.48,pi if side==-1 else 0,1)
save("archTrim")

# Belfry galleries on the two sizes of turret. Mounted locally so all tower scales fit.
for high in (0,1):
    h=13+8*high
    for y,r,w,d,c in ((h-.948,3.52,.15,.179,basalt),(h-1.081,3.533,.09,.061,brassEdge),
                      (h-3.96,3.518,.161,.152,basalt),(h-4.089,3.513,.107,.079,brassEdge),
                      (.89,3.53,.144,.097,basalt),(h*.46+.24,3.59,.14,.095,brassEdge)):
        band(0,y,0,r,w,d,c,32)
    for i in range(12):
        a=i*tau/12
        rot=Y(a)
        def mount(x,y,r):return rot@V((x,h+y,r))
        for sign in (-1,1):
            box(mount(sign*.325,-2.19,3.537),(.103,1.81,.22),chalk,rot)
            for dy in (-3.041,-1.443):
                box(mount(sign*.334,dy,3.565),(.164,.128,.265),brassEdge,rot)
        for k in (-1,1):
            beam(mount(.35*k,-1.414,3.568),mount(0,-1.073,3.568),.102,chalk,square=True)
        box(mount(0,-3.199,3.537),(.988,.201,.45),chalk,rot)
        box(mount(0,-2.207,3.607),(.51,.06,.053),iron,rot)
        box(mount(0,-2.235,3.607),(.046,1.576,.046),iron,rot)
        for offset in (-.47,.47):
            lathe(mount(offset,-4.95,3.378),[(0,.124,.075),(.65,.225,.365),(.865,.249,.372)],ashlar,8,False,rot)
        if i%2:
            trail(mount(0,-4.012,3.585),R(1.48,3.11),1.56,a,1)
    save("balcony"+str(high))

# Roaming ivy at the top and foot of the fortified curtain wall.
for s in (-1,1):
    for dx,l in ((-3.49,2.33),(-.9,1.055),(2.745,3.24)):
        trail((dx,7.713,1.476*s),l,2.87,pi if s<0 else 0,1)
    for i in range(5):
        x=i*2-4
        box((x,7.112,1.401*s),(.44,.57,.367),ashlar)
        box((x,7.30,1.438*s),(.56,.225,.441),chalk)
        box((x,1.56,1.385*s),(.77,3.445,.458),ashlar)
        box((x,3.259,1.380*s),(.85,.207,.58),chalk)
save("wallGarden")

# Royal observatory front. The existing double door remains accessible below the rose.
for radius,z,depth,w,c in ((2.87,-.57,.33,.357,ashlar),(2.783,-.76,.23,.123,brassEdge),
                           (2.647,-.752,.20,.127,basalt),(.62,-.85,.18,.091,gold)):
    arcwork(0,9.146,z,radius,radius,w,depth,c,48,True)
cyl((0,9.146,-.395),2.819,.30,lapis,48,None,X(pi/2))
for k in range(12):
    a=k*pi/6
    def point(r,da=0,d=-.766):return V((r*cos(a+da),9.146+r*sin(a+da),d))
    petal=['33bee4','456ff5','e78238','7386fd'][k%4]
    for r0,r1,span,col in ((.69,1.91,.188,petal),(1.72,2.612,.109,'ffb84a')):
        poly([point(r0),point(.56*r0+.44*r1,span),point(r1),point(.56*r0+.44*r1,-span)],color(col,29))
    beam(point(.665,pi/12),point(2.69,pi/12),.036,gold,N=6)
    orb(point(2.227,pi/12,-.795),(.111,)*3,ice,6,4)
star((0,9.146,-.939),.58,.097,lightgold)
# The roundel sits on a solid, stepped frontage ahead of the central tower.
box((0,6.308,.387),(7.68,12.612,1.246),basalt)
for s in (-1,1):
    for x in (2.676,3.083):
        colonnette(s*x,.023,-.499,5.32,.14)
    for y in (.318,2.7,4.84):
        box((s*2.86,y,-.412),(1.073,.133,.569),chalk)
    trail((s*3.12,12.56,-.92),1.7,1.85,pi,1)
for s in (-1,1):
    for x in (3.53,4.3):
        colonnette(s*x,-.115,-.46,12.44,.259)
    for level in (5.48,12.44,12.76):
        box((s*3.9,level,-.56),(1.54,.244,.99),chalk)
    for j in range(3):
        x=s*(5.55+2.36*j)
        for y in (1.72,7.66,13.42):
            box((x,y,-.21),(1.32,2.724,.35),basalt)
            box((x,y,-.435),(.899,2.421,.18),color('ffac53' if j%2 else '69bbff',29))
            for sign in (-1,1):
                box((x+sign*.58,y,-.549),(.122,2.786,.189),chalk)
            box((x,y,-.586),(.08,2.45,.082),iron)
            for dy in (-.43,.43):box((x,y+dy,-.587),(.96,.066,.086),iron)
            box((x,y-1.473,-.535),(1.659,.21,.559),chalk)
            arcwork(x,y+1.334,-.54,.525,.529,.154,.21,chalk,10)
for y in (5.475,12.594,16.863):
    box((0,y,-.348),(24,.309,.661),ashlar)
    box((0,y+.237,-.384),(24,.104,.765),brassEdge)
arcwork(0,8.926,-.47,4.62,4.777,.218,.41,chalk,34)
save('roseFront')

# Front, side and gable joinery. Upper casements have hinged board shutters.
for variant,paint in enumerate((cypress,wine,color('2c6383',4))):
    for s in (-1,1):
        x=s*2.44
        for side in (-1,1):
            cx=x+.854*side
            box((cx,4.62,3.453),(.456,1.757,.115),dark)
            for k in (-1,0,1):
                box((cx+k*.132,4.62,3.527),(.123,1.721,.082),tint(paint,1+.143*k))
            for y in (4.046,5.194):
                box((cx,y,3.586),(.43,.087,.054),ocher)
                box((cx+.119*side,y,3.64),(.051,.051,.038),brassEdge)
        box((x,3.693,3.62),(1.47,.218,.37),paint)
        box((x,3.799,3.62),(1.592,.076,.421),ocher)
        trail((x,3.788,3.823),.393,1.415,0,2,True)
        for z in (-2,0,2):
            for y,r in ((1.60,3.775),(4.62,4.0)):
                box((s*r,y+.121,z),(.088,.076,1.082),ocher)
                box((s*r,y-.809,z),(.395,.171,1.414),ocher)
                box((s*r,y+.806,z),(.239,.153,1.382),wood)
            for dx in (-.492,.492):
                beam((s*3.991,5.313,z+dx),(s*3.991,4.768,z),.044,ocher,square=True)
        for z in (-2.95,-2,-1,0,1,2,2.95):
            beam((s*3.776,5.595,z),(s*4.14,5.843,z),.16,wood,square=True)
        # Layered scalloped rake and decorative raised ridge.
        for i in range(11):
            x=s*(.216+.371*i)
            y=9.818-abs(x)
            box((x,y,3.817),(.538,.109,.166),ocher,Z(-s*pi/4))
            box((x,y-.092,3.798),(.158,.164,.145),wood,Z(pi/4))
        beam((s*.271,9.115,3.371),(s*2.557,6.389,3.371),.138,wood,square=True)
    box((2.34,8.10,-1.718),(1.281,.192,1.169),chalk)
    box((0,8.978,3.389),(.18,1.583,.174),dark)
    box((0,8.627,3.377),(.683,.683,.121),paint,Z(pi/4))
    star((0,8.627,3.456),.397,.066,gold)
    for i in range(14):
        z=-3.719+i*.554
        beam((0,10.026,z),(0,10.026,z+.548),.201,paint,N=8)
    for x in (-.487,.487):
        box((x,1.432,3.284),(.04,2.227,.025),light)
    orb((.413,1.242,3.349),(.097,)*3,gold)
    for x in (-3.14,3.14):
        for y,r in ((.442,.246),(.595,.216),(2.483,.185),(2.775,.216)):
            cyl((x,y,4.61),r,.129,ocher,8)
        beam((x,2.717,4.725),(x,2.404,4.725),.025,iron)
        lathe((x,2.256,4.788),[(-.221,.091,.091),(-.122,.153,.153),(.121,.172,.172),(.217,.084,.084)],glow,7)
        for y in (2.1,2.391):cyl((x,y,4.788),.177,.078,copper,7)
        trail((x,3.022,4.995),.654,.99,0,variant,True)
    # Projecting trade sign with a raised eight-point star, legible from both directions.
    s=1 if variant==0 else -1
    x=s*2.258
    beam((x,5.447,3.36),(x,5.447,5.83),.062,iron,N=6)
    beam((x,5.367,3.44),(x,5.062,4.526),.042,copper,N=6)
    for z in (4.805,5.434):
        beam((x,5.472,z),(x,4.77,z),.022,iron)
    for r,w,c in ((.652,.141,wood),(.586,.17,brassEdge),(.523,.202,paint)):
        cyl((x,4.473,5.12),r,w,c,10,None,Z(pi/2))
    for d in (-1,1):
        star((x+d*.117,4.473,5.12),.403,.077,lightgold,Y(pi/2))
    save('joinery'+str(variant))

# The bridge and waterfall use separate foliage so the arches stay clear.
for s in (-1,1):
    for k in (-1,1):
        trail((2.457*k,2.255,3.251*s),1.09,1.15,pi if s<0 else 0,1)
    for k in range(17):
        angle=(k+.5)*pi/17
        box((2.236*cos(angle),2.029*sin(angle),3.178*s),(.326,.335,.131),tint(chalk,R(.71,.99)),Z(angle))
    arcwork(0,0,s*3.153,2.056,1.837,.064,.127,basalt,22)
save("bridgeIvy")

def fronds(base,scale,palette):
    for n in range(11):
        a=2.4*n
        f=V((cos(a),0,sin(a)))
        side=V((-sin(a),0,cos(a)))
        r=scale*R(.47,1.18)
        c=color(random.choice(palette),27)
        p=V(base)
        p1=p+r*(.376*f+V((0,.54,0)))
        p2=p+r*(f+V((0,.234,0)))
        b=side*r*.114
        poly([p,p1+b,p2,p1-b],tint(c,.78))
        poly([p,p1+V((0,.052,0)),p2,p1-b],c)
        for j in range(4):
            q=p1.lerp(p2,j*.22)
            for s in (-1,1):
                poly([q-b*.4,q+s*b*(1.81-j*.21)+f*.064,q+f*r*.174],tint(c,1.09))
def ledge(size,z):
    lathe((0,0,z),[(-.8,.52*size,.38),(-.421,.96*size,.94),(-.096,size,1.09),(.095,size*.878,.976),(.131,size*.76,.84)],color('666a67',30),9)
    orb((0,.067,z),(size*.871,.225,1.048),color('557435',27),10,5,None,False,.19)
for i in range(2):
    ledge(1.726,-.07)
    for j in range(6):
        p=R(-1.41,1.41),.197,R(-.744,.52)
        fronds(p,R(.409,.89),['427236','658d38','377254','87a53d'])
        if j%2:
            x,y,z=p
            for n in range(5):
                a=R(0,tau)
                end=(x+.185*cos(a),y+R(.61,1.03),z+.185*sin(a))
                beam(p,end,.013,color('708933',27),N=4)
                orb(end,(.084,.146,.084),color('f3c55b' if i else 'bd93f0',27),5,3,None,False)
    trail((0,.128,-1.021),R(1.641,2.411),2.323,pi,1,i)
    save('ledge'+str(i))
for i in range(2):
    for j in range(15):
        a=R(0,tau);d=R(0,.86)
        s=.228*(1-.76*d)*R(.611,1.93)
        orb((d*cos(a),-.019,d*sin(a)),(s,.68*s,.859*s),color(random.choice(['999486','77766c','73706b','a5a19b']),30),7,4,None,True,.166)
    if i:
        for j in range(3):
            fronds((.28*sin(j*2.4),.08,.28*cos(j*2.4)),R(.29,.79),['326746','658b33','4c8c4b','95b747'])
    save('shingle'+str(i))


# Rear facade and attic face the mill. Keep the ground floor for storage.
for s in (-1,1):
    beam((0,9.803,-3.785),(4.37*s,5.51,-3.785),.187,wood,square=True)
    beam((0,9.39,-3.327),(2.61*s,6.32,-3.327),.133,wood,square=True)
    beam((1.415*s,3.505,-3.36),(3.661*s,5.88,-3.36),.159,wood,square=True)
    beam((3.661*s,3.505,-3.36),(1.415*s,5.88,-3.36),.159,wood,square=True)
    box((s*1.92,1.581,-3.097),(1.07,1.48,.226),dark)
    for col in (-1,1):
        box((s*1.92+col*.196,1.63,-3.221),(.334,1.106,.073),glow)
    box((s*1.92,1.68,-3.287),(.92,.078,.07),wood)
    trail((s*2.57,3.373,-3.504),1.271,1.514,pi,2,True)
for s in (-1,1):
    box((s*.681,4.67,-3.39),(1.254,1.739,.203),dark)
    for j in range(3):
        box((s*.68+(j-1)*.344,4.742,-3.499),(.285,1.31,.127),glow)
box((0,4.77,-3.619),(2.46,.096,.104),wood)
box((0,3.746,-3.584),(2.845,.173,.73),wood)
trail((0,3.827,-3.953),.79,2.38,pi,0,True)
cyl((0,7.334,-3.487),.633,.267,glow,24,None,X(pi/2))
arcwork(0,7.334,-3.668,.586,.586,.117,.187,dark,24,True)
for k in range(2):
    box((0,7.334,-3.657),(.093,1.27,.09),wood,Z(k*pi/2))
save('rearWork')

# Painted sail hems and a concentric brass windshaft cap, animated with the rotor.
for j in range(4):
    a=Z(j*pi/2)
    for y,thick,c in ((6.45,.493,wine),(5.991,.094,wine),(2.31,.086,wine),(2.602,.081,wine),(6.796,.124,gold)):
        box(a@V((.64,y,.063)),(1.264,thick,.031),c,a)
    for x in (.07,1.266):
        box(a@V((x,4.337,.057)),(.057,5.23,.11),ocher,a)
    for k in range(7):
        box(a@V((.056,2+k*.799,.128)),(.073,.103,.045),brassEdge,a)
    beam(a@V((0,.532,0)),a@V((1.249,1.727,.045)),.036,copper)
    beam(a@V((1.25,1.724,0)),a@V((1.26,6.887,.057)),.047,wood,N=5)
    box(a@V((.671,4.268,.137)),(.672,.672,.046),wine,a@Z(pi/4))
    star(a@V((.671,4.268,.201)),.423,.069,gold,a)
for r,z,d,c in ((.759,.261,.33,wood),(.635,.471,.217,gold),(.555,.611,.118,lapis),(.269,.74,.168,copper)):
    cyl((0,0,z),r,d,c,20,None,X(pi/2))
for a in range(10):
    orb((.445*cos(a*pi/5),.445*sin(a*pi/5),.691),(.056,)*3,gold,6,4)
star((0,0,.839),.23,.048,lightgold)
save('sailTrim')

for y,r,c in ((1.58,3.281,brassEdge),(4.419,2.993,wood),(4.57,3.119,ocher),(5.08,2.843,brassEdge),
              (9.24,2.297,wood),(9.366,2.388,brassEdge),(9.717,2.45,lapis)):
    band(0,y,0,r,.138,.123,c,28)
for k in range(14):
    a=k*pi/7
    rot=Y(a)
    for s in (-1,1):
        beam(rot@V((0,4.56,2.947)),rot@V((s*.543,3.806,2.747)),.123,ocher,square=True)
    if k%2:
        box(rot@V((0,3.159,2.995)),(.74,1.236,.184),dark,rot)
        for s in (-1,1):
            box(rot@V((s*.15,3.18,3.114)),(.243,.953,.055),glow,rot)
        box(rot@V((0,3.18,3.165)),(.61,.064,.054),wood,rot)
for s in (-1,1):
    box((s*1.01,1.197,3.342),(.219,2.64,.359),wood)
    cyl((s*1.038,2.086,3.583),.146,.32,glow,6)
    for y in (1.911,2.268):cyl((s*1.038,y,3.583),.167,.064,copper,7)
box((0,2.602,3.371),(2.566,.189,1.124),wine,X(.214))
trail((1.726,4.753,2.931),1.241,1.697,-.246,0,True)
trail((-1.662,4.71,2.862),1.027,1.216,.275,2,True)
save('millTrim')

# Low polygon sprays to break the triangular silhouettes of nearby pines.
for tier in range(6):
    for j in range(13):
        a=j*tau/13+tier*.59
        f=V((cos(a),0,sin(a)))
        side=V((-sin(a),0,cos(a)))
        h=.637+1.05*tier
        origin=V((0,h,0))
        r=(2-tier*.23)*R(1.07,1.31)
        c=color(random.choice(['3c7961','376f61','537e69','4a7761']),27)
        main=origin+f*r+V((0,R(-.23,.096),0))
        twig=origin+V((0,1.77,0))+f*r*.2
        for s in (-1,1):
            p=twig
            for k in range(5):
                q=twig.lerp(main,(k+1)*.20)
                tip=q+side*s*r*(.22-.02*k)+V((0,-.287,0))
                poly([p,q,tip],tint(c,R(.71,1.27)))
                p=q
save("firTips")


# A curved, lobed leaf with a raised midrib. The runtime rotates each blade
# independently as it drifts from the crown and comes to rest on the path.
for side in (-1,1):
    contour=[(0,-.074),(.066,-.091),(.052,-.046),(.11,.011),(.054,.017),(.068,.08),(.023,.06),(0,.145)]
    for j in range(len(contour)-1):
        def tip(pt):
            x,z=pt
            return (side*x,-.29*x+.014*sin(17*z),z)
        poly([(0,.011,-.013),tip(contour[j]),tip(contour[j+1])],tint(color('ffdf91',31),R(.77,1.18)))
beam((0,.012,-.006),(0,-.012,-.138),.0042,color('9c6830',31),.0027,4)
save('sycamoreLeaf')
