"""Masonry, outdoor lighting and riparian planting, appended by Forge.py."""
random.seed(9702)
limestone=color("c0af95",3)
marble=color("ded0aa",3)
keystone=color("8d7566",3)
cobalt=color("213d71",5)
# Spring points sit on the existing piers. The underside remains open to the water.
def vault(rx,ry,thickness,depth,segments):
    for k in range(segments):
        a=k*pi/segments
        b=(k+1)*pi/segments
        r=thickness*(1.32 if k==segments//2 else 1.)
        front=[]
        for angle,extend in ((a,0),(a,r),(b,r),(b,0)):
            front.append(((rx+extend)*cos(angle),(ry+extend)*sin(angle)))
        for side in (-1,1):
            poly([(x,y,side*depth) for x,y in front],tint(marble,R(.87,1.02)))
        for i in range(4):
            poly([(front[j][0],front[j][1],z*depth) for j,z in ((i-1,-1),(i,-1),(i,1),(i-1,1))],limestone)
        for side in (-1,1):
            z=side*(depth-.06)
            poly([(x,y,z) for x,y in front[1:3]]+[(front[j][0],ry+thickness+.34,z) for j in (2,1)],keystone)
for side in (-1,1):
    z=3.02*side
    for y,r,h,c in ((-.57,.89,1.9,limestone),(.12,.96,.21,marble),(.39,.8,.34,keystone),(.66,.9,.2,marble)):
        cyl((0,y,z),r,h,c,8)
    box((0,1.62,z), (1.68,2.18,.19),keystone)
save("buttress")
vault(2.06,1.86,.395,3.14,19)
for s in (-1,1):
    for y in (1.94,2.28):
        box((0,y,3.15*s),(6,.125,.14),marble)
    box((0,1.96,s*3.19),(.51,.51,.18),cobalt,Z(pi/4))
    star((0,1.96,s*3.305),.32,.075,gold)
save("viaduct")

# Two-sided gatehouse with heraldic stonework.
vault(2.35,2.13,.52,1.4,21)
for s in (-1,1):
    for x in (-2.64,2.64):
        box((x,-1.82,0),(.57,3.94,2.74),limestone)
        for y in (-3.35,-.09,.23):
            box((x,y,0),(.72,.23,2.96),marble)
        z=s*1.72
        beam((x,.72,z),(x,2.97,z),.037,gold)
        lathe((x,.46,z),[(-.44,.08,.08),(-.24,.235,.235),(.19,.288,.288),(.45,.07,.07)],glow,8)
        for y in (.181,.68):cyl((x,y,z),.292,.096,copper,8)
    for y,thick,c in ((2.85,.18,marble),(3.07,.19,cobalt),(3.27,.12,gold),(5.95,.19,marble)):
        box((0,y,s*1.35),(9,thick,.29),c)
    for x in range(-3,4):
        box((x,3.97,s*1.47),(.61,1.62,.37),limestone)
        box((x,4.83,s*1.47),(.74,.2,.48),marble)
    for y,r,d,c in ((3.89,1.17,1.79,gold),(3.89,1.036,1.89,cobalt)):
        box((0,y,d*s),(r*1.42,r*1.42,.168),c,Z(pi/4))
    star((0,3.89,s*2.017),.933,.17,gold)
    orb((0,3.89,s*2.063),(.18,.24,.135),aqua)
    for k in (-1,1):
        x=5.98*k
        z=s*3.835
        box((x,2.6,z),(1.52,4.7,.06),color("1e3e81",14))
        poly([(x-.76,.26,z),(x+.76,.26,z),(x,-.64,z)],color("1e3e81",14))
        for side in (-1,1):
            beam((x+.69*side,4.99,z+s*.06),(x+.69*side,.27,z+s*.06),.038,gilt)
            beam((x+.69*side,.27,z+s*.06),(x,-.58,z+s*.06),.037,gilt)
        beam((x-1,5.06,z),(x+1,5.06,z),.067,gilt)
        star((x,2.72,z+s*.116),.722,.146,gilt)
        for j in range(3):
            box((x,1.45+j*.29,z+s*.11),(.127,.127,.07),gilt,Z(pi/4))
save("gatehouse")

# A catenary of pennants and hanging lanterns with alternating cuts.
for j in range(2):
    span=3.85
    def wire(t):return V((span*t,.67*(math.cosh(1.47*t)-1),0))
    for k in range(32):beam(wire(k/16-1),wire((k+1)/16-1),.014,dark,N=5)
    for k in range(-7,8):
        p=wire(k/8)
        if j and k%3==0:
            x,y,z=p
            beam(p,p+V((0,-.175,0)),.02,gold)
            lathe(p, [(-.6,.091,.091),(-.53,.17,.17),(-.27,.17,.17),(-.186,.08,.08)],glow,8)
            for h in (-.225,-.559):cyl((x,y+h,z),.151,.05,gold,8)
            for n in range(4):
                a=tau*n/4
                beam((x+.17*sin(a),y-.262,.17*cos(a)),(x+.17*sin(a),y-.548,.17*cos(a)),.013,copper)
            cyl((x,y-.69,z),.033,.162,gold,6)
        else:
            c=color(['21658c','de5143','ebb43f','298277','c33256'][(k+j*3)%5],24)
            a,b=wire(k/8-.049),wire(k/8+.049)
            v=p+V((.074,-.48-R(0,.14),.068))
            poly([a,b,v],c)
            poly([a.lerp(v,.10),b.lerp(v,.10),b.lerp(v,.18),a.lerp(v,.18)],color("fbe7a1",24))
    for s in (-1,1):
        x=span*s
        cyl((x,-1.69,0),.056,5.64,wood,8,.046)
        orb((x,1.086,0),(.074,.097,.074),gold)
    save("festoon"+str(j))

# Cattails with long bent blades and a lily rosette.
for i in range(16):
    a=i*2.4
    base=V((R(-.29,.29),-.15,R(-.27,.27)))
    h=R(.47,1.15)
    f=V((sin(a),0,cos(a)))
    side=V((cos(a),0,-sin(a)))*R(.026,.052)
    mid=base+V((0,h*.61,0))+f*.15
    tip=base+V((0,h,0))+f*.385
    c=tint(color("729a49"),R(.6,1.26))
    poly([base-side*.5,base+side*.5,mid+side,mid-side],c)
    poly([mid-side,mid+side,tip],tint(c,1.17))
    if i%5==0:
        x,y,z=base+V((0,h+.16,0))
        beam(base,(x,y,z),.013,color("947637"))
        cyl((x,y+.091,z),.034,.194,color("8f4523"),7)
save('rushes')
for i in range(5):
    x,z=.265*sin(i*2.4),.256*cos(i*2.4)
    r=R(.135,.247)
    for k in range(12):
        a=i+k*.504
        poly([(x,.02,z),(x+cos(a)*r,.017,z+sin(a)*r),(x+cos(a+.504)*r,.018,z+sin(a+.504)*r)],tint(color('367d51'),R(.92,1.11)))
for j in range(2):
    for k in range(8):
        a=k*tau/8+j*.39
        orb((.046*cos(a),.067+j*.037,.046*sin(a)),(.092-j*.03,.017,.034),color("ffc3d2" if not j else "fff2df"),8,6,Y(-a)@Z(.41+j*.44))
orb((0,.129,0),(.035,.027,.035),gold)
save('lotus')

# A gallery, braced windows and an oak door for the existing mill shell.
band(0,4.74,0,2.94,.61,.153,color('91502d',4),28)
band(0,5.66,0,3.139,.078,.096,wood,28)
band(0,5.29,0,3.139,.062,.07,wood,28)
for i in range(28):
    a=i*tau/28
    radial=V((sin(a),0,cos(a)))
    if cos(a)>.7:continue
    beam(radial*3.14+V((0,4.76,0)),radial*3.14+V((0,5.72,0)),.045,dark,N=6)
    beam(radial*2.54+V((0,4,0)),radial*3.16+V((0,4.72,0)),.076,wood,N=6)
for i in range(10):
    a=tau*i/10
    rot=Y(a)
    if i:
        p=V((2.43*sin(a),6.74,2.43*cos(a)))
        box(p,(.835,1.42,.224),dark,rot)
        for s in (-1,1):
            for t in (-1,1):
                box(p+rot@V((s*.168,t*.272,.142)),(.283,.46,.065),glow,rot)
    if i not in [0,5]:continue
    door=V((3.11*sin(a),1.16,3.11*cos(a)))
    box(door,(1.68,2.51,.31),dark,rot)
    for k in range(-3,4):
        box(door+rot@V((k*.198,0,.181)),(.18,2.31,.085),honey,rot)
    for sign in (-1,1):
        box(door+rot@V((0,.68*sign,.243)),(1.46,.113,.085),iron,rot)
    orb(door+rot@V((.461,.05,.32)),(.112,)*3,gold)
beam((0,7.6,1.89),(0,7.6,4.11),.272,dark,N=14)
for z in (2.52,3.03,3.51,3.75): beam((0,7.6,z),(0,7.6,z+.091),.319,copper,N=14)
save('millwork')

# Clumps hanging over shaded ledges of the waterfall.
for k in range(15):
    x=R(-1.22,1.22)
    length=R(.27,1.88)
    c=color(random.choice(['749944','438253','387963','8fa642']))
    orb((x,.079,R(-.26,.24)),(.51,.28,.414),c,9,6,sm=False,chaos=.24)
    for n in range(11):
        pos=V((x+.081*sin(n*1.2),.076-length*n*.1,-.28+.056*sin(n*.94)))
        s=(1-n*.074)*.19
        poly([pos+V((-s,.06,0)),pos+V((s,-.019,.011)),pos+V((s*.67,-s*1.81,-.105))],tint(c,R(.79,1.24)))
save('cascadeFern')
