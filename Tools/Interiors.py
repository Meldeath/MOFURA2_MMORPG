"""Interior scene kit. Executed at the end of Forge.py, using its Blender mesh writer."""
random.seed(7231)
wine=color('922a3a',4)
plaster=color('e9ad72',10)
honey=color('cb8143',4)
slate=color('283258',3)
gilt=color('eab767',6)
ocean=color('1b5260',4)
ice=color('80cbff',7)
lightgold=color('ffd884',7)
resin=color('412329',4)
mid=color('905337',4)
def band(x,y,z,r,w,h,c,n=64):
    for i in range(n):
        a=tau*i/n
        box((x+sin(a)*r,y,z+cos(a)*r),(2*(r+w*.42)*math.tan(pi/n),h,w),c,Y(a))
def candle(x,y,z,s=1):
    cyl((x,y+.029*s,z),.104*s,.058*s,copper,10,.128*s)
    cyl((x,y+.21*s,z),.071*s,.36*s,ivory)
    lathe((x,y+.38*s,z),[(0,.015*s,.015*s),(.068*s,.044*s,.044*s),(.195*s,.003,.003,.036*s)],lightgold,6,True)
def star(p,r,thick,c,rot=None):
    for k in range(4):
        a=k*pi/4
        d=V((cos(a),sin(a),0))
        f=V((-sin(a),cos(a),0))
        for s in (-1,1):
            q=[s*r*(1 if k%2==0 else .63)*d,thick*f,V((0,0,-thick)), -thick*f]
            q=[V(p)+(rot@v if rot else v) for v in q]
            poly([q[0],q[1],q[2]],c);poly([q[0],q[2],q[3]],c)
def arch(cx,cy,cz,r,depth,c):
    for i in range(18):
        a=pi*(i+.5)/18
        box((cx+cos(a)*r,cy+sin(a)*r,cz),(depth,pi*(r+.1)/18,depth),c,Z(a))
# A double door with keystone, bronze hinges and diamond panes. Faces -Z.
for j in range(2):
    trim=stone if j else honey
    base=slate if j else wood
    box((0,1.25,0),(2.74,2.5,.2),dark)
    cyl((0,2.46,0),1.365,.16,dark,32,None,X(pi/2))
    for i in range(12):
        x=(i-5.5)*.205
        h=2.38+math.sqrt(1.24**2-x*x)
        box((x,h/2,-.119),(.198,h,.102),tint(base,R(.78,1.12)))
    for s in (-1,1):
        box((s*1.36,1.23,-.1),(.26,2.46,.36),trim)
        for y in (.12,2.42):
            box((s*1.36,y,-.14),(.42,.23,.48),copper)
        for y in (.5,2.05):
            box((s*.72,y,-.206),(1,.116,.06),iron)
            for a in range(4):orb((s*(.32+.255*a),y,-.244),(.037,)*3,gilt,6,4)
        orb((s*.209,1.26,-.28),(.084,)*3,gold,10,6)
    arch(0,2.45,-.08,1.36,.27,trim)
    arch(0,2.45,-.21,1.2,.085,copper)
    box((0,1.64,-.19),(.064,3.28,.09),gilt)
    box((0,2.79,-.22),(.72,.72,.09),gilt,Z(pi/4))
    box((0,2.79,-.275),(.58,.58,.09),ice if j else lightgold,Z(pi/4))
    star((0,2.79,-.34),.37,.066,iron)
    save('door'+str(j))
# Warm timber great room. 15.2 x 19 metres, 8m ridge.
for j in range(48):
    z=(j-23.5)*.4
    for i in range(5):
        x=(i-2)*4.2+(j%3-1)*1.1
        box((x,-.096,z),(4.189,.19,.39),tint(mid,R(.79,1.16)))
for s in (-1,1):
    box((s*7.75,3,0),(.3,6.2,19.4),plaster)
    box((0,3,s*9.65),(15.6,6.2,.3),plaster)
    for y in (.25,1.05,4.68,5.92):
        box((s*7.56,y,0),(.24,.24,19.2),wood)
        box((0,y,s*9.41),(15.24,.24,.25),wood)
    for i in range(5):
        z=(i-2)*4.57
        box((s*7.42,3,z),(.45,6.2,.46),resin)
        for y in (.21,1.13,4.39,5.55):
            box((s*7.42,y,z),(.59,.18,.56),copper if y>1 else shadow)
        beam((s*7.44,4.02,z),(s*5.66,5.79,z),.25,wood,square=True)
        beam((s*7.65,5.96,z),(0,8.34,z),.38,wood,square=True)
        if s==1:box((0,5.84,z),(15.1,.33,.33),wood)
    for j in range(4):
        z=(j-1.5)*4.57
        box((s*7.54,2.92,z),(.25,3.45,2.88),dark)
        box((s*7.37,2.92,z),(.13,3.17,2.62),color('6caed6',7))
        for y in (1.36,2.1,2.92,3.74,4.48):
            box((s*7.23,y,z),(.115,.078,2.72),mid)
        for k in range(5):
            box((s*7.23,2.92,z+(k-2)*.655),(.12,3.24,.079),wood)
        for k in (-1,1):
            for m in range(5):
                dz=k*(1.34+.116*m)
                lathe((s*(7.17+.058*(m%2)),0,z+dz),[(.58,.161,.19), (2.04,.12,.072,.16*k),(4.66,.22,.16,-.2*k)],tint(wine,1+.061*m),8)
            box((s*7.04,2.11,z+1.79*k),(.22,.113,.61),gold)
        box((s*7.26,4.76,z),(.47,.27,4.18),mid)
    for j in range(3):
        box((s*(2.26+2.22*j),2.89,9.38),(.23,5.9,.31),wood)
    box((s*3.85,7.19,0),(8.44,.29,19.8),dark,Z(-.304*s))
    for z in (-9.54,9.54):box((0,7.7,z),(15.6,3.52,.28),dark)
# Runner and embroidered paths.
box((0,.006,-1.69),(3.55,.016,14.98),wine)
for s in (-1,1):
    for x in (1.39,1.64): box((s*x,.022,-1.69),(.053,.009,14.98),gilt)
    for j in range(31):
        box((s*1.514,.023,j*.48-8.88),(.111,.011,.111),ivory,Y(pi/4))
for z in (-5,-1,3):
    for r in (1.04,1.17):band(0,.022,z,r,.029,.008,gilt,24)
    star((0,.038,z),.89,.128,gilt,X(pi/2))
save('tavern')
# Stone hearth with antler crest and copper pot.
box((0,3.8,.49),(4.6,7.6,1.22),shadow)
box((0,1.32,-.188),(3.16,2.6,.14),color('1e1019'))
for s in (-1,1):
    for y in range(5):
        box((s*1.87,.266+.53*y,-.42),(.77,.514,1.08),tint(stone,R(.71,.96)))
    for j in range(3):candle(s*(1.1+j*.4),2.98,-.99,.86+.18*((j+int(s))%3))
    for i in range(4):
        a=(.23+.38*i)*s
        b=a+.38*s
        y=4.3+.34*i
        beam((a,y,-.7),(b,y+.34,-.7),.107,ivory,.084)
        beam((b,y+.34,-.7),(b-.07*s,y+.86,-.7),.085,ivory,.01)
box((0,2.62,-.46),(4.61,.29,1.21),stone)
box((0,2.87,-.59),(5,.22,1.32),wood)
box((0,.14,-.41),(4.82,.28,1.88),shadow)
box((0,4.44,-.25),(2.18,2.18,.2),honey,Z(pi/4))
box((0,4.44,-.38),(1.99,1.99,.16),wine,Z(pi/4))
orb((0,4.34,-.67),(.46,.63,.39),gilt,10,5,sm=False)
star((0,4.4,-1.09),.33,.05,lightgold)
for i in range(5):
    beam((-1.24,.4+i*.073,-.61+(.22 if i%2 else -.22)),(1.24,.39+i*.073,-.61+(-.22 if i%2 else .22)),.162,resin)
beam((0,2.5,-.91),(0,1.66,-.91),.035,iron)
lathe((0,0,-.91),[(1.26,.24,.24),(1.48,.402,.402),(1.69,.31,.31),(1.78,.36,.36)],iron,14)
cyl((0,1.76,-.91),.369,.04,gilt)
save('hearth')
# Treated oak trestle with runner, bread, soup, goblets, candles and benches.
for s in (-1,1):
    box((s*1.39,.48,0),(.45,.142,3.31),honey)
    for z in (-1.27,1.27):
        box((s*1.39,.233,z),(.296,.466,.26),resin)
        box((s*.631,.47,z),(.203,.94,.204),wood)
for i in range(5):
    box(((i-2)*.334,1,0),(.327,.16,3.8),tint(honey,R(.71,1.16)))
box((0,1.093,0),(.57,.026,3.87),ocean)
for z in (-1.42,0,1.42):candle(0,1.108,z,1.22)
for s in (-1,1):
    for z in (-1.14,0,1.14):
        cyl((s*.529,1.11,z),.218,.055,ivory,16,.252)
        if z==0:
            cyl((s*.529,1.18,z),.149,.127,stone,16,.211)
            cyl((s*.529,1.248,z),.18,.01,color('b34014'))
        else:
            orb((s*.519,1.21,z),(.127,.1,.194),honey,10,6)
            for k in (-1,0,1):box((s*.53,1.303-.009*abs(k),z+k*.075),(.127,.014,.019),ivory,Y(.33))
        cyl((s*.49,1.228,z+.337),.077,.24,copper)
        cyl((s*.49,1.352,z+.337),.081,.03,ivory)
save('supper')
band(0,0,0,1.49,.138,.19,copper,24)
band(0,.09,0,1.49,.17,.025,gilt,24)
for i in range(12):
    a=i*tau/12
    x=1.49*cos(a);z=1.49*sin(a)
    candle(x,.11,z,1.14)
    if i%3==0:beam((x,0,z),(0,1.4,0),.035,copper)
beam((0,1.4,0),(0,4,0),.06,iron)
save('chandelier')

# Bookshelves with separately bound volumes, ink and brass fittings.
for y in (.12,.78,1.44,2.1,2.76,3.42):
    box((0,y,0),(3.02,.107,.62),wood)
    box((0,y,-.318),(2.98,.03,.022),gilt)
    if y>3:continue
    for i in range(19):
        x=(i-9)*.141
        c=color(random.choice(['642734','4a7068','b87840','283968','684379','7d483b','315671']))
        h=R(.357,.565)
        box((x,y+.058+h*.5,-.011),(.129,h,.474),c)
        for t in (.087,h-.066):box((x,y+.056+t,-.251),(.12,.021,.022),gilt)
for s in (-1,1):box((s*1.446,1.76,0),(.186,3.52,.644),resin)
save('library')
# Observatory with a pierced vault. The sky is visible between the columns.
obs=color('243464',10)
azure=color('467aaa',6)
cyl((0,-.18,0),10.57,.36,slate,64)
cyl((0,.002,0),8.7,.012,obs,64)
for r in (2.41,2.56,4.99,5.24,7.66,7.87,8.3,8.56,9.52):
    band(0,.015,0,r,.047,.016,gilt if r!=7.87 else ice,96)
for i in range(64):
    a=tau*i/64
    box((sin(a)*7.45,.016,cos(a)*7.45),(.059,.018,.33 if i%4 else .89),gilt,Y(a))
    if i%4==0:
        for r in (3.6,5.98):
            box((sin(a)*r,.019,cos(a)*r),(.241,.02,.241),ice,Y(a+pi/4))
        box((sin(a)*6.41,.013,cos(a)*6.41),(.03,.01,2.28),azure,Y(a))
star((0,.032,0),2.35,.27,gilt,X(pi/2))
for y,r,w,h,c in ((.19,10,.38,.38,slate),(1.13,10,.35,.126,gilt),(7.62,10,.68,.65,obs),(8,10,.77,.14,gilt),(10,8.02,.48,.13,gilt),(12,5,.34,.105,gilt),(13,2.25,.24,.13,ice)):
    band(0,y,0,r,w,h,c,32)
for i in range(16):
    a=(i+.5)*tau/16
    x=9.95*sin(a);z=9.95*cos(a)
    cyl((x,3.8,z),.32,7.6,azure,12,.256)
    for y,r,h,c in ((.39,.51,.78,slate),(.77,.531,.11,gilt),(1.26,.376,.14,gilt),(5.47,.356,.19,gilt),(6.86,.354,.156,gilt),(7.27,.523,.6,obs)):
        cyl((x,y,z),r,h,c,12)
    for s in (-1,1):
        beam((x,5.26,z),(9.92*sin(a+s*.195),7.48,9.92*cos(a+s*.195)),.144,gilt)
    pts=[(sin(a)*r,y,cos(a)*r) for r,y in ((10,7.72),(8,10),(5,12),(2.22,13))]
    for m in range(3):beam(pts[m],pts[m+1],.104,gilt,.071)
    for j in range(4):
        b=a+.0982*j
        beam((10*sin(b),.36,10*cos(b)),(10*sin(b),1.07,10*cos(b)),.047,copper)
    if i%2==0:
        beam((x*.92,6.88,z*.92),(x*.92,4.75,z*.92),.029,gilt)
        lathe((x*.92,4.08,z*.92),[(0,.01,.01),(.46,.222,.222),(.73,.01,.01)],ice,6)
        cyl((x*.92,4.5,z*.92),.239,.068,gilt,8)
save('rotunda')
# Engraved pedestal and a separate rotating armillary.
for y,r,h,c in ((.13,2.18,.26,slate),(.276,2.12,.06,gilt),(.343,1.822,.094,azure),(.431,1.694,.086,ice),(.52,1.589,.14,obs),(.62,1.532,.079,gilt)):
    cyl((0,y,0),r,h,c,40)
lathe((0,0,0),[(.62,1.4,1.4),(.82,.84,.84),(1.16,.48,.48),(1.36,.74,.74)],gilt,16)
cyl((0,1.39,0),.84,.12,slate,32)
cyl((0,1.474,0),.71,.067,ice,32)
save('meridian')
band(0,0,0,1,.036,.045,gilt,64)
for i in range(24):
    a=i*tau/24
    box((sin(a),0,cos(a)),(.027,.087 if i%3 else .174,.048),lightgold if i%3==0 else copper,Y(a))
save('orbit')
for i in range(4):
    cyl((0,.1,0),.427,.2,slate,8)
    cyl((0,.23,0),.42,.066,gilt,8)
    cyl((0,.66,0),.27,.82,azure,8,.159)
    cyl((0,1.087,0),.188,.133,gilt,8,.373)
    cyl((0,1.176,0),.38,.076,obs,8)
    for j in range(i+1):
        box(((j-i*.5)*.098,.55,-.26),(.052,.177,.048),lightgold)
    save('chime'+str(i))
# A pocket-sized celestial whale, flukes to the rear and luminous whiskers.
whale=color('345d91')
belly=color('9ce4ec')
lathe((0,0,0),[(-.884,.047,.046,.062),(-.661,.082,.082,.004),(-.425,.174,.169),(-.176,.294,.247),(.143,.351,.314),(.397,.32,.29),(.57,.208,.206),(.618,.076,.088)],whale,16,True,X(pi/2))
orb((0,-.143,.239),(.303,.191,.383),belly,16,10)
for s in (-1,1):
    orb((s*.304,.004,.31),(.055,.068,.058),black)
    orb((s*.335,.022,.331),(.026,.026,.026),lightgold)
    orb((s*.194,-.041,-.851),(.236,.049,.121),whale,12,7,Y(-.46*s))
    for i in range(4):
        orb((s*(.318-.044*i),.091,.109-.142*i),(.022,)*3,ice,6,4)
    beam((s*.22,.174,.41),(s*.31,.31,.271),.049,gilt,.016)
orb((0,.339,.149),(.112,.03,.118),gilt)
lathe((0,.35,.15),[(0,.016,.016),(.102,.082,.082),(.23,.003,.003)],lightgold,5)
save('whale')
orb((.188,0,-.066),(.249,.045,.114),azure,12,6,Y(.33))
orb((.354,.002,-.126),(.063,.028,.07),ice,10,5)
save('flipper')

