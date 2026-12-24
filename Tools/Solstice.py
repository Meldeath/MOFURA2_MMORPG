"""Winter fittings. Run inside Forge's private copy of the mesh namespace."""
random.seed(9604)
snow=color("eef8ff",37)
ice=color("88d7ef",39)
pine=color("155348",40)
fir=color("187461",40)
red=color("cb2437",26)
ruby=color("ca2445",6)
brass=color("ffbe57",6)
ribbon=color("ed3741",26)
gem=color("ffda73",38)
pearl=color("ccfaff",38)
lightset=[gem,gem,pearl,color("ff552a",38),color("37ebed",38)]
goldfoil=color("ffd582",26)

def bauble(p,r,c,lit=False):
    orb(p,(r,r,r),c,7,4,None,True)
    if not lit:cyl(V(p)+V((0,r*.94,0)),r*.39,r*.34,brass,6)

def bow(pos,scale):
    p=V(pos)
    for s in (-1,1):
        rot=Z(-s*.27)
        orb(p+V((s*.23,.035,0))*scale,(.26*scale,.162*scale,.091*scale),red,8,4,rot)
        orb(p+V((s*.24,.025,.05))*scale,(.195*scale,.091*scale,.06*scale),ribbon,7,3,rot)
        local=lambda x,y,z=0:p+V((s*x,y,z))*scale
        poly([local(.045,.02),local(.19,.012),local(.388,-.455),local(.23,-.403),local(.177,-.535)],ribbon)
        beam(local(.053,-.035,.008),local(.174,-.52,.008),.011*scale,brass,N=4)
    orb(p+V((0,.02,.076))*scale,(.129*scale,.117*scale,.083*scale),brass,7,4)

def star(p,r,n=5,glow=gem):
    p=V(p)
    for side in (-1,1):
        apex=p+V((0,0,r*.21*side))
        for j in range(n*2):
            def at(k):
                a=k*pi/n
                return p+V((sin(a),cos(a),0))*r*(.426 if k%2 else 1)
            a,b=at(j),at(j+1)
            poly([a,b,apex] if side>0 else [a,apex,b],glow if j%2 else brass)
            if side>0:beam(a,b,r*.051,brass,N=5)
    bauble(p,.241*r,pearl,True)

def spray(a,b,width,shade):
    a,b=V(a),V(b)
    mid=a.lerp(b,.63)+V((0,.112,0))
    d=(b-a).normalized()
    side=V((d.z,0,-d.x))*width
    for s in (-1,1):
        poly([a,mid+side*s,b,mid+V((0,width*.44,0))],shade)
    for k in range(3):
        point=mid.lerp(b,k*.31)-d*.233
        for s in (-1,1):
            h=side*s*(1-k*.175)
            poly([point,point+d*.091+h*.22,point+d*.287+h*1.123-V((0,.144,0)),point+h*.4],tint(shade,R(.72,1.25)))

def garland(points,width,bulbs=True):
    for k,(a,b) in enumerate(zip(points,points[1:])):
        beam(a,b,width*.58,tint(pine,R(.65,1.3)),width*.41,N=6)
        if bulbs and k%2==0:bauble((a+b)*.5+V((0,-width*.38,width*.88)),width*.342,random.choice(lightset),True)
        if k%3==1:orb(a+V((0,width*.37,0)),(width*.75,width*.448,width*.67),snow,6,3)
        if k%4==1:bauble(b+V((0,-width*.865,width*.61)),width*.65,random.choice((ruby,brass)),False)
        for j in range(2):
            off=V((R(-.75,.75),R(-.97,.98),R(.2,1.21)))*width
            poly([a,b,a+off],tint(fir,R(.61,1.35)))

def wreath(p,r):
    p=V(p)
    points=[p+V((cos(i*tau/32),sin(i*tau/32),0))*r for i in range(33)]
    garland(points,r*.368)
    bow(p+V((0,-r*.89,r*.47)),r*1.3)
    star(p,r*.598)

# Boughs grow thinner, steeper and less numerous near the crown.
cyl((0,4.26,0),.303,8.76,wood,9,.078)
for k in range(10):
    y=1.77+.706*k
    r=2.674-k*.21
    lathe((0,y,0),[(-.29,r*.91,r*.91),(.23,r*.74,r*.74),(1.633,r*.114,r*.114)],tint(pine,R(.7,1)),13)
    count=22-k
    for j in range(count):
        a=tau*j/count+k*2.048
        d=V((sin(a),0,cos(a)))
        side=V((-d.z,0,d.x))
        tip=V((0,y+R(-.61,-.214),0))+d*r*R(.92,1.08)
        start=V((0,y+.584,0))+d*r*.364
        spray(start,tip,.546-.024*k,tint(fir,R(.61,1.18)))
        for sign in (-1,1):
            twig=tip.lerp(start,.07)+sign*side*(.336-k*.014)
            spray(start.lerp(tip,.36),twig,.276-.011*k,tint(pine,R(.76,1.4)))
        if j%3!=1:
            mid=tip.lerp(start,.435)+V((0,.115,0))
            orb(mid,(.346-k*.012,.131,r*.268),snow,7,4,Y(a)@X(.42),True,.115)
        if j%2==0:
            bauble(tip+V((0,-.113,0)),R(.071,.135),random.choice((brass,ruby,gem,pearl)),False)
        if j%4==0:bauble(tip+d*.046,.055,random.choice(lightset),True)
# Golden chains drawn in scallops, with pendant stars and jewel bulbs.
for k in range(7):
    r=2.73-k*.29
    points=[]
    for j in range(81):
        a=tau*j/80
        pos=V((r*sin(a),1.99+.994*k+.241*cos(5*a+k*.754),r*cos(a)))
        if j:beam(points[-1],pos,.016,brass,N=4)
        points.append(pos)
        if j%2==1:bauble(pos,.052,random.choice(lightset),True)
        if j%16==7:
            beam(pos,pos-V((0,.185,0)),.009,brass,N=4)
            star(pos-V((0,.294,0)),.188)
            if j==39:bow(pos,.647)
for a in (0,pi*.5):
    start=len(verts)
    star((0,9.746,0),.974)
    for q in range(start,len(verts)):verts[q]=Y(a)@verts[q]
cyl((0,.42,0),.814,.831,wood,11,.766)
for h in (.11,.671,.83):cyl((0,h,0),.835,.076,brass,11)
save('frostFir')

for i in range(9):
    a=i*tau/9
    w=R(.473,.767)
    p=V((.968*sin(a),0,1.13*cos(a)))
    rot=Y(a+R(-.273,.267))
    h=R(.43,.868)
    c=[red,color('1c8390',26),color('26416b',26),color('e4a74c',26)][i%4]
    box(p+V((0,h*.5,0)),(w,h,w*.859),c,rot)
    box(p+V((0,h-.031,0)),(w+.038,.128,w*.859+.038),tint(c,1.34),rot)
    for dims in ((w+.052,h+.088,.11),(.121,h+.096,w*.859+.052)):
        box(p+V((0,h*.5,0)),dims,red if i%4==3 else goldfoil,rot)
    bow(p+V((0,h+.105,0)),.432)
save('frostParcel')

def spear(p,r,length):
    lathe(p,[(-length,.002,.002),(-.27*length,r*.58,r*.58),(0,r,r)],ice,6)
def eaves(x0,x1,y,z):
    for j in range(32):
        x=x0+(x1-x0)*(j+.5)/32
        r=(x1-x0)/32
        if j%2==0:orb((x,y,z),(r*1.68,.094,.138),snow,6,4,None,True,.15)
        if random.random()<.7:spear((x,y-.025,z+.041),R(.032,.087),R(.153,.767))
eaves(-3.868,3.868,3.029,5.179)
for s in (-1,1):
    for j in range(18):
        x=(j+.5)*.239
        spear((s*x,9.99-x,3.742),R(.032,.094),R(.176,.69))
    garland([V((s*(.06+j*.235),6.19-.51*sin(j*pi/16),3.592)) for j in range(17)],.196)
    bow((s*3.71,6.035,3.754),.854)
wreath((0,7.32,3.792),.783)
save('frostInn')
eaves(-1.76,1.76,2.202,1.228)
for s in (-1,1):bow((s*1.6,1.931,1.264),.597)
garland([V(((j-12)*.143,2.26-.188*cos(j*pi/12),1.307)) for j in range(25)],.117)
save('frostMarket')
cyl((0,3.822,0),.396,.217,snow,8,.112)
for j in range(6):spear((.34*sin(j*tau/6),3.722,.34*cos(j*tau/6)),.044,R(.116,.314))
for s in (-1,1):
    start=len(verts)
    wreath((0,2.475,.142),.306)
    if s==-1:
        for i in range(start,len(verts)):verts[i]=Y(pi)@verts[i]
save('frostLamp')
# Snowflakes hang from the same cable as the town's pennants.
for k in range(-4,5):
    x=k*.878
    y=.67*math.cosh(x*.382)-.67
    h=.556+.361*cos(k*2.36)
    beam((x,y,0),(x,y-h,0),.016,brass,N=4)
    p=V((x,y-h-.251,0))
    for j in range(6):
        rot=Z(j*pi/3)
        beam(p,p+rot@V((0,.306,0)),.02,pearl,N=4)
        for s in (-1,1):beam(p+rot@V((0,.151,0)),p+rot@V((.088*s,.236,0)),.016,gem,N=4)
    bauble(p,.067,gem,True)
save('frostStar')
# Sheets of blue ice at the shoulders of the waterfall.
for j in range(34):
    x=R(-2.84,2.84)
    r=R(.048,.237)
    h=R(.81,4.43)
    spear((x,R(-.09,.13),R(-.356,.363)),r,h)
    orb((x,.018,0),(r*2,.208,r*2.71),snow,6,4)
save('frostShelf')

