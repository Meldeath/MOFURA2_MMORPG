"""The lunar orchard. Forge provides the Blender mesh builders in Y-up world space."""
random.seed(30421)
porcelain=color('e0ddc1',26)
quartz=color('7b93a3',26)
obsidian=color('252849',26)
aurum=color('efa949',6)
teal=color('20445d',26)
ember=color('ffd78c',29)
frost=color('abf9ff',29)
opal=color('78ebff',32)
amethyst=color('ef9bff',32)
bark=color('6c5971',33)

def branch(points,widths,c,sides=9):
    """Sweep a tapering branch with a continuous frame along the centreline."""
    prev=None
    ref=V((.4,0,1))
    points=[V(p) for p in points]
    for j,(p,w) in enumerate(zip(points,widths)):
        axis=(points[min(j+1,len(points)-1)]-points[max(0,j-1)]).normalized()
        u=axis.cross(ref).normalized()
        ref=u.cross(axis).normalized()
        ring=[]
        for k in range(sides):
            a=tau*k/sides
            ring.append(add(p+w*(u*sin(a)+ref*cos(a))*(.98+.091*sin(k*3+j*.33))))
        if prev:
            for k in range(sides):
                face((prev[k-1],prev[k],ring[k],ring[k-1]),tint(c,.93+.098*sin(k*4)),True)
        prev=ring

def hoop(radius,width,c,segments=48,centre=(0,0,0),angle=0):
    for j in range(segments):
        a=tau*(j+.5)/segments
        box(V(centre)+Y(angle)@V((radius*cos(a),radius*sin(a),0)),
            (width,2*(radius+width*.45)*math.tan(pi/segments),width),c,Y(angle)@Z(a))

# A silver-barked tree with two generations of forked, curving limbs.
tips=[]
for j in range(11):
    a=tau*j/11
    r=R(3.2,6.2)
    branch([(cos(a+b)*d,y,sin(a+b)*d) for d,y,b in ((.43,3.7,.28),(1.12,1.32,.087),(2.05,.54,0),(r*.69,.32,-.081),(r,-.42,.16))],
           [.82,.86,.51,.33,.09],bark)
branch([(0,-.37,0),(-.07,1.24,.15),(.58,3.36,.35),(-.41,5.97,.16),(-.944,8.61,.41),(-.38,11.38,1),(.94,13.46,.2),(1.53,15.87,0)],
       [2.07,1.66,1.31,1.15,.82,.51,.25,.047],bark,17)
for j in range(14):
    a=j*2.4
    y=3.4+j*.638
    s=R(6.6,10.36)*(1-.038*j)
    f=V((cos(a),0,sin(a))); side=V((-sin(a),0,cos(a)))
    p=V((-.29,y,.3))
    crook=R(-2.24,2.24)
    elbow=p+f*s*.52+side*crook*.55+V((0,2.34,0))
    end=p+f*s+side*crook+V((0,4.78+R(-1.17,1.33),0))
    branch([p,p+f*1.99+V((0,1.78,0)),elbow,end.lerp(elbow,.32)-V((0,.57,0)),end],
           [.893-.032*j,.558,.39,.284,.096],bark)
    tips.append(end)
    for k in (-1,1):
        dest=end+side*k*R(1.61,3.55)-f*R(.45,3.68)+V((0,R(.43,2.22),0))
        branch([elbow,elbow.lerp(dest,.53)+side*.64*k,dest],[.331,.216,.059],bark,7)
        tips.append(dest)
    for b in (-1,1):
        v=p+f*2.09+side*.64*b
        branch([v,v+f*1.42+V((0,1.65,0)),v+f*2+side*1.36*b+V((0,2.69,0))],[.2,.129,.033],bark,6)
# Inlaid veins run up the main trunk.
for j in range(7):
    a=tau*j/7
    pts=[]
    for i in range(13):
        y=i*.62
        r=1.91-i*.081+.064*sin(i*1.4)
        pts.append((r*cos(a+y*.45)+.52*sin(y*.74),y,r*sin(a+y*.45)+.18))
    branch(pts,[.035]*13,opal,4)
save('moonWood')

for j,p in enumerate(tips):
    r=R(1.71,3.42)
    hue=random.choice(['8551bb','9477de','615bbf','7464d0','c98ce4','9875d8','7697db'])
    orb(p,(r,r*.502,r*.847),color(hue,34),10,6,Y(j),False,.246)
    for i in range(69):
        a=R(0,tau);b=R(-1.07,1.29)
        f=V((cos(a),0,sin(a)))
        pos=p+V((r*cos(a)*cos(b),r*.54*sin(b),r*.884*sin(a)*cos(b)))
        u=V((-sin(a),0,cos(a)))*R(.133,.339)
        v=V((0,1,0))*R(.129,.379)+f*.199
        c=tint(color(hue,34),R(.78,1.34))
        poly([pos-u,pos-v,pos+u,pos+v],c)
        if i%9==0:
            length=R(1.26,4.56)
            for k in range(13):
                anchor=pos+V((.1*sin(k*.83+j),-length*k/13,.063*cos(k*.82)))
                w=.226*(1-.062*k)
                col=tint(color('c789ed' if i%3 else '7cb5ed',34),R(.81,1.09))
                poly([anchor-u*w*3,anchor+u*w*3,anchor+V((w*.31,-.357,w*.81))],col)
            if i%4==0:
                gem=pos+V((0,-length-.073,0))
                lathe(gem,[(-.19,.01,.01),(.03,.087,.087),(.18,.012,.012)],ember,5)
save('moonBloom')

# A sequence of pale stone arches and slender brass lines, seen from both sides.
for s in (-1,1):
    x=2.978*s
    lathe((x,0,0),[(-.51,.84,.84),(.294,.84,.84),(.51,.592,.592),(.735,.52,.52),(4.54,.35,.35),(4.98,.59,.59),(5.24,.74,.74)],porcelain,10)
    for y,r,w,c in ((.25,.864,.19,teal),(.467,.751,.072,aurum),(.88,.53,.18,obsidian),(.978,.56,.089,aurum),
                    (4.48,.411,.109,aurum),(4.915,.668,.189,teal),(5.24,.775,.101,aurum)):
        cyl((x,y,0),r,w,c,10)
    for n in range(6):
        a=n*tau/6
        beam((x+.531*cos(a),1,.531*sin(a)),(x+.357*cos(a),4.452,.357*sin(a)),.027,aurum,N=5)
    cyl((x,6.24,0),.56,2,quartz,8,.34)
    cyl((x,7.37,0),.39,.122,aurum,8)
    lathe((x,7.5,0),[(-.1,.081,.081),(.365,.26,.26),(1.12,.01,.01)],opal,6)
for i in range(23):
    a=pi*(i+.5)/23
    x,y=2.98*cos(a),5.27+2.98*sin(a)
    box((x,y,0),(.637,.459,.724),tint(porcelain,R(.8,1.06)),Z(a))
    for side in (-1,1):
        box((x,y,.38*side),(.279,.274,.074),teal,Z(a+pi/4))
        box((x,y,.429*side),(.125,.126,.057),aurum,Z(a+pi/4))
    for r in (2.626,3.335):
        box((r*cos(a),5.27+r*sin(a),0),(.102,.48,.799),aurum,Z(a))
for sign in (-1,1):
    z=.485*sign
    box((0,8.29,z),(1.082,1.082,.169),aurum,Z(pi/4))
    box((0,8.29,z*1.23),(.904,.904,.129),teal,Z(pi/4))
    star((0,8.29,z*1.41),.534,.102,frost)
    for k in range(-5,6):
        x=k*.41
        y=5.16+math.sqrt(2.64**2-x*x)
        l=1+.414*cos(k*2.34)
        beam((x,y,z*.57),(x,y-l,z*.57),.011,aurum,N=4)
        lathe((x,y-l,z*.57),[(-.25,.005,.005),(0,.111,.111),(.184,.005,.005)],ember if k%2 else frost,5)
save('moonArch')

for y,r,h,c in ((.017,1.002,.294,quartz),(.15,.963,.079,aurum),(.256,.811,.135,obsidian),(.353,.713,.076,aurum),
                (.42,.644,.115,teal),(1.08,.484,.091,aurum),(1.169,.607,.128,quartz),(1.265,.645,.087,aurum)):
    cyl((0,y,0),r,h,c,12)
cyl((0,.756,0),.492,.662,porcelain,12,.396)
for k in range(8):
    a=k*tau/8
    p=V((.474*sin(a),.754,.474*cos(a)))
    box(p,(.213,.515,.063),teal,Y(a))
    box(p+Y(a)@V((0,0,.054)),(.123,.123,.04),ember,Y(a)@Z(pi/4))
save("moonBase")
hoop(.736,.083,aurum,32)
hoop(.631,.037,porcelain,32)
for j in range(8):
    rot=Z(j*pi*.25)
    box(rot@V((0,.754,0)),(.224,.224,.152),teal,rot@Z(pi/4))
    box(rot@V((0,.763,0)),(.146,.146,.174),aurum,rot@Z(pi/4))
for s in (-1,1):
    beam((s*.532,-.72,0),(s*.759,-.053,0),.071,aurum)
    beam((s*.747,-.037,.03),(s*.36,.02,.486),.035,aurum)
    beam((s*.36,.02,.486),(0,0,.744),.042,aurum)
    box((s*.224,.728,0),(.081,.773,.093),aurum,Z(-s*.583))
lathe((0,0,0),[(-.598,.01,.01),(-.079,.33,.19),(.153,.329,.18),(.59,.01,.01)],color('ffffff',35),7)
orb((0,0,.706),(.089,)*3,color("ffffff",35),7,5)
save("moonMirror")

# The floating armillary and its eight-lobed support.
for i in range(3):
    cyl((0,.102*i,0),1.853-i*.157,.15,quartz if i!=1 else aurum,28)
for i in range(8):
    r=Y(i*pi/4)
    branch([r@V(pt) for pt in [(0,.194,.95),(0,.38,.62),(0,.883,.48),(0,1.34,.838),(0,1.54,.956)]],
           [.278,.18,.124,.072,.019],aurum,6)
    lathe(r@V((0,1.53,.956)),[(-.111,.016,.016),(.039,.078,.078),(.305,.001,.001)],opal,6)
cyl((0,.582,0),.629,.738,obsidian,12,.351)
cyl((0,.991,0),.613,.119,aurum,12)
save("moonAltar")
hoop(1,.045,aurum,56)
hoop(.927,.018,ember,48)
for k in range(32):
    a=tau*k/32
    box((1.061*cos(a),1.061*sin(a),0),(.194 if k%4==0 else .058,.043,.053),aurum,Z(a))
    if k%4==0:box((1.177*cos(a),1.177*sin(a),0),(.146,.146,.155),frost,Z(a+pi/4))
save("moonOrbit")
orb((0,0,0),(.723,)*3,color('ffffff',36),24,17)
save("moonPearl")


for j in range(23):
    a=R(0,tau)
    p=V((.41*cos(a),-.051,.41*sin(a)))
    tip=p+V((.276*cos(a),R(.241,.74),.276*sin(a)))
    u=V((-sin(a),0,cos(a)))*R(.081,.149)
    m=p.lerp(tip,.53)+V((0,.085,0))
    poly([p,m+u,tip,m-u],color(random.choice(['197478','244979','377090','35687e']),27))
for j in range(6):
    p=V((R(-.41,.41),.05,R(-.41,.41)))
    s=R(.137,.357)
    h=1.24*s+R(.1,.312)
    cyl(p+V((0,h*.5,0)),s*.211,h,porcelain,6,s*.144)
    lathe(p+V((0,h,0)),[(-s*.16,s,s),(.03,s*.94,s*.94),(s*.594,s*.6,s*.6),(s*.744,.01,.01)],opal if j%3 else amethyst,10,True)
    cyl(p+V((0,h-.053,0)),s*.933,.034,frost,10)
save("moonCaps")
for j in range(9):
    a=R(0,tau)
    p=V((cos(a)*.5,0,sin(a)*.5))
    f=V((cos(a),0,sin(a)))
    end=p+V((0,R(.24,.74),0))+f*.21
    beam(p,end,.016,color('388d83',27),N=4)
    for k in range(5):
        rot=Y(1.257*k)
        poly([end,end+rot@V((.064,.09,.103)),end+rot@V((0,.148,.172)),end+rot@V((-.064,.09,.103))],amethyst if j%2 else opal)
    orb(end+V((0,.072,0)),(.056,)*3,ember,6,4)
save("moonFlowers")
# Glowing waystones and broken basalt outcrops on the perimeter.
for h,r,c in ((.176,.631,obsidian),(.365,.513,porcelain),(.535,.436,aurum),(1.79,.327,aurum)):
    cyl((0,h,0),r,.19,c,8)
cyl((0,1.08,0),.392,1.29,teal,8,.236)
for a in range(4):
    rot=Y(a*pi/2)
    box(rot@V((0,1.143,.315)),(.058,.866,.06),opal,rot@X(-.138))
lathe((0,1.861,0),[(0,.068,.068),(.402,.268,.268),(.924,.012,.012)],frost,7)
save('moonPost')
for j in range(6):
    h=R(2.34,6.54)
    p=(R(-1.18,1.12),0,R(-.67,.91))
    r=R(.467,1.08)
    lathe(p,[(-1,r,r),(h-.339,.84*r,.84*r),(h,.684*r,.684*r)],tint(quartz,R(.42,.78)),6,False,Z(R(-.344,.321)))
save('moonCrag')

