"""Blender 4.5+ asset forge for Starfall. Run from the project root."""
import bpy, math, struct, random
from pathlib import Path
from mathutils import Vector, Matrix
from math import sin, cos, pi, tau
random.seed(431)
R=random.uniform
V=Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
root=Path(__file__).resolve().parents[1]
out=open(root/'Content'/'Lumen.mesh','wb')
verts=[]; faces=[]; mats=[]
def color(s,m=0):
    return tuple(bytes.fromhex(s))+(m,)
def tint(c,k):
    return tuple(min(255,int(x*k)) for x in c[:3])+c[3:]
def face(points,c,smooth=False):
    faces.append(tuple(points)); mats.append((c,smooth))
def add(v):
    verts.append(V(v))
    return len(verts)-1
def poly(p,c): face([add(v) for v in p],c)
def save(name):
    assert name not in bpy.data.objects, name
    # Blender Z-up, local forward +Y. Runtime uses left-handed Y-up coordinates.
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata([(v.x,v.z,v.y) for v in verts],[],faces)
    mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    obj.location=((len(bpy.data.objects)-1)%8*14, (len(bpy.data.objects)-1)//8*16,0)
    attr=mesh.color_attributes.new(name='Dye',type='BYTE_COLOR',domain='CORNER')
    codes=mesh.attributes.new('Surface','INT','FACE')
    for f,(col,sm) in zip(mesh.polygons,mats):
        f.use_smooth=sm
        codes.data[f.index].value=col[3]
        for l in f.loop_indices: attr.data[l].color_srgb=(*[x/255 for x in col[:3]],1)
    mesh.calc_loop_triangles()
    data=bytearray()
    for tri in mesh.loop_triangles:
        c,sm=mats[tri.polygon_index]
        for i in tri.vertices:
            v=mesh.vertices[i]; n=v.normal if sm else tri.normal
            data.extend(struct.pack('<6f4B', v.co.x,v.co.z,v.co.y,n.x,n.z,n.y,*c))
    out.write(struct.pack('<32sI',name.encode(),len(data)//28)); out.write(data)
    verts.clear(); faces.clear(); mats.clear()
def lathe(p,levels,c,N=12,smooth=False,rot=None,phase=0):
    rings=[]
    for row in levels:
        y,rx,rz,*shift=row
        o=V(p)+(rot@V((0,y,shift[0] if shift else 0)) if rot else V((0,y,shift[0] if shift else 0)))
        ring=[]
        for j in range(N):
            a=j*tau/N+phase
            d=V((cos(a)*rx,0,sin(a)*rz))
            ring.append(add(o+(rot@d if rot else d)))
        if rings:
            for i in range(N):
                # Winding compensates for the coordinate swap.
                face((rings[-1][i-1],rings[-1][i],ring[i],ring[i-1]),c,smooth)
        rings.append(ring)
    face(reversed(rings[0]),c); face(rings[-1],c)
def box(p,size,c,rot=None):
    x,y,z=[s/2 for s in size]
    lathe(p,[(-y,x*2**.5,z*2**.5),(y,x*2**.5,z*2**.5)],c,4,False,rot,pi/4)
def cyl(p,r,h,c,N=12,rt=None,rot=None):
    t=rt if rt!=None else r
    lathe(p,[(-h*.5,r,r),(h*.5,t,t)],c,N,False,rot)
def beam(a,b,r,c,t=None,N=8,square=False):
    a,b=V(a),V(b);d=b-a
    if d.length<.00001:return
    rot=V((0,1,0)).rotation_difference(d).to_matrix()
    if square: box((a+b)*.5,(r,d.length,r),c,rot)
    else:cyl((a+b)*.5,r,d.length,c,N,t,rot)
def orb(p,size,c,N=10,K=7,rot=None,sm=True,chaos=0):
    rings=[]
    for i in range(K+1):
        a=pi*(i/K-.5);ring=[]
        for j in range(N):
            b=(j+(i%2)*.45)*tau/N
            d=V((cos(b)*cos(a)*size[0],sin(a)*size[1],sin(b)*cos(a)*size[2]))*R(1-chaos,1+chaos)
            ring.append(add(V(p)+(rot@d if rot else d)))
        if i:
            for j in range(N):
                face((rings[-1][j-1],rings[-1][j],ring[j],ring[j-1]),tint(c,R(.91,1.07)) if chaos else c,sm)
        rings.append(ring)
def X(a):return Matrix.Rotation(a,3,'X')
def Y(a):return Matrix.Rotation(a,3,'Y')
def Z(a):return Matrix.Rotation(a,3,'Z')
wood=color('73432a',4);dark=color('3f2930',4);light=color('af7041',4)
ivory=color('fce6af');stone=color('c0ac90',3);shadow=color('73696b',3)
blue=color('274571',5);clay=color('aa4731',5)
gold=color('f5b54d',6);copper=color('b47132',6);iron=color('27374e',6)
glow=color('ffac47',7);aqua=color('42edff',7);cloth=color('ffffff',11)
silver=color('becfda',6);steel=color('506688',6);black=color('121425')
for name,c in [('block',stone),('wood',wood),('light',glow),('dye',color('ffffff'))]:
    box((0,0,0),(1,1,1),c);save(name)
orb((0,0,0),(1,1,1),color('ffffff'),10,6);save('sphere')
orb((0,0,0),(1,1,1),color('ffffff',7),8,5);save('spark')
orb((0,0,0),(1,1,1),color('ffffff',12),10,7,None,False,.21);save('rock')
lathe((0,0,0),[(-.5,.001,.001),(-.25,.52,.52),(.1,.59,.59),(.5,.008,.008)],color('ffffff',7),6);save('crystal')
for j in range(2):
    # Branching, tiered crowns with a carpet of small leaves.
    trunk=color('69402c',4)
    lathe((0,0,0),[(-.6,.78,.73),(.3,.52,.53), (2,.37,.39,.16),(3.6,.28,.29,-.12),(5.5,.105,.135,.37)],trunk,9)
    for i in range(6):
        a=i*2.4
        beam((0,1.4,0),(1.5*cos(a),-.2,1.5*sin(a)),.28,trunk,.04,6)
    for i in range(13):
        a=i*2.4;d=2.42-i*.17
        x,z=d*cos(a),d*sin(a);y=3.75+i*.26+R(-.33,.33)
        beam((0,1.7+i*.28,0),(x*.8,y-.9,z*.8),.19,trunk,.1,6)
        beam((x*.8,y-.9,z*.8),(x,y,z),.12,trunk,.04,5)
        leaf=tint(color('ddddbb',2),R(.72,1.05))
        orb((x,y,z),(1.68,1.17,1.5) if not j else (1.92,1.4,1.75),leaf,11,7,None,True,.13)
        if not j:
            for k in range(204):
                a=R(0,tau);b=R(-1.35,1.35)
                n=V((cos(a)*cos(b),sin(b),sin(a)*cos(b)))
                p=V((x,y,z))+V((n.x*1.84,n.y*1.32,n.z*1.65))
                l=R(.115,.24)
                u=V((-sin(a),0,cos(a)))*l;v=u.cross(n)*1.2
                # Leaf sprays in tangential planes break up the silhouette.
                for theta in (-.91,0,.93):
                    side=(u*cos(theta)+v*sin(theta))*.47
                    stem=(v*cos(theta)-u*sin(theta))*.84
                    poly([p-stem*.44,p-side+stem*.53,p+stem*1.53+n*.11,p+side+stem*.53],
                         tint(leaf,R(.66,1.26)*(.91+n.y*.23)))
    save('oak'+str(j))
cyl((0,2,0),.24,6,wood,7,.1)
for i in range(6):
    r=2-i*.23
    cyl((0,2+i*1.05,0),r,3,color('608665',2),9,.03)
    for j in range(7):
        a=j*tau/7+i
        beam((r*.96*cos(a),.4+i*1.05,r*.96*sin(a)),(r*.55*cos(a),1.56+i*1.05,r*.55*sin(a)),r*.28,color('568671',2),.03,6)
save('pine')
for i in range(3):
    for j in range(11):
        x,z=R(-.43,.43),R(-.43,.43);h=R(.18,.48); a=R(0,tau)
        u=V((cos(a),0,sin(a)))*.036
        p=V((x,0,z));q=p+V((-.14*sin(a),h,.14*cos(a)))
        poly([p-u,p+u,q],tint(color('d3e190',1),R(.65,1)))
        if j<3:
            petal=[color('fff2d1',1),color('fead28',1),color('ae87ff',1)][i]
            for k in range(5):
                a=k*tau/5
                u=V((cos(a),0,sin(a)))*.074;v=V((-sin(a),0,cos(a)))*.032
                poly([q,q+u-v+V((0,.036,0)),q+u+v+V((0,.036,0))],petal)
            orb(q,(.029,.028,.029),gold,5,3)
    save('flower'+str(i))
def window(x,y,z,w=1,h=1.55):
    box((x,y,z),(w+.24,h+.32,.17),dark)
    box((x,y,z+.095),(w,h,.06),glow)
    for i in (-1,0,1):box((x+i*w*.49,y,z+.15),(.07,h+.1,.1),wood)
    for i in (-1,0,1):box((x,y+i*h*.5,z+.15),(w+.12,.068,.1),wood)
    box((x,y-h*.5-.13,z+.15),(w+.5,.15,.46),light)
def gable(x,y,z,w,h,depth,roof):
    for s in (-1,1):
        poly([(x-w,y,z+s*depth),(x+w,y,z+s*depth),(x,y+h,z+s*depth)],ivory)
        a=math.atan(h/w);l=math.hypot(h,w)
        for j in range(7):
            f=(j+.4)/6
            box((x+w*f*s,y+h*(1-f)+.13,z),(l*.207,.16,depth*2+.88),tint(roof,R(.9,1.08)),Z(-a*s))
        beam((x,y+h+.23,z+depth+.48),(x+s*w*1.16,y-.16*h,z+depth+.48),.19,dark,square=True)
    box((x,y+h+.19,z),(.28,.29,depth*2+1.12),wood)
for i in range(3):
    roof=[clay,blue,color('5e6852',5)][i]
    box((0,1.58,0),(7,3.35,6),stone)
    box((0,4.61,0),(7.5,2.9,6.5),ivory)
    gable(0,6,0,3.8,3.8,3.26,roof)
    for y in (3.1,3.4,5.95,6.25):
        box((0,y,0),(7.9,.18,6.85),wood)
    for s in (-1,1):
        for x in (-3.65,-1.4,1.4,3.65):
            box((x,4.65,s*3.29),(.19,3,.2),wood)
        for z in (-3,-1.1,1.1,3):
            box((3.77*s,4.59,z),(.2,3,.18),wood)
            box((3.52*s,1.56,z),(.19,3.14,.19),dark)
        for z in (-2,0,2):
            for y in (1.6,4.62):
                box(((3.56 if y<2 else 3.79)*s,y,z),(.17,1.65,1.12),dark)
                box(((3.66 if y<2 else 3.89)*s,y,z),(.08,1.38,.92),glow)
                box(((3.73 if y<2 else 3.96)*s,y,z),(.07,1.55,.08),wood)
        beam((s*3.76,3.48,-2.92),(s*3.76,5.94,-1.05),.17,wood,square=True)
        for x in (1,2,3): box((x*s,7.9-x*.5,3.31),(.14,3.8-x, .17),wood)
        window(s*2.44,4.62,3.31)
        window(s*2.33,1.65,3.05)
        box((s*3.15,1.45,4.61),(.25,3.12,.25),wood)
        beam((s*3.15,2.1,4.61),(s*2.35,2.94,4.61),.16,wood,square=True)
    window(0,4.6,3.32,1.45)
    window(0,7.25,3.33,.88,1.22)
    box((0,1.27,3.08),(1.87,2.7,.22),dark)
    for k in range(8):box((k*.19-.665,1.21,3.22),(.18,2.4,.08),tint(wood,R(.85,1.22)))
    for k in (.38,1.98):box((0,k,3.31),(1.51,.12,.1),iron)
    box((0,3.22,4.13),(7.95,.19,2.12),roof,X(.28))
    box((0,2.92,4.93),(8,.18,.25),wood)
    box((2.34,7.45,-1.73),(1.1,4.6,1.04),stone)
    box((2.34,9.75,-1.73),(1.33,.38,1.32),shadow)
    for s in (-1,1):
        for petal in range(6):
            dx=s*(1.87+petal*.21)
            orb((dx,.66,3.66),(.19,.24,.22),color('538137',2),6,4)
            orb((dx,.842,3.74),(.104,.092,.093),color(['ffd250','ff9570','ffbd38'][petal%3]),6,4)
        box((s*2.4,.358,3.63),(1.57,.46,.52),wood)
        for y in (.18,.556):box((s*2.4,y,3.63),(1.61,.071,.57),light)
    save('inn'+str(i))
def spire(y,r,h):
    for i in range(7):
        f=i/7;g=(i+1)/7
        cyl((0,y+(f+g)*.5*h,0),r*(1-f)**1.43+.08,h/7+.09,tint(blue,1.12-f*.32),16,r*(1-g)**1.43+.04)
    cyl((0,y+h,0),.19,1.4,gold,9,.03)
    orb((0,y+h-.48,0),(.32,.32,.32),gold)
for tall in (0,1):
    r=3.4;h=13+8*tall
    cyl((0,h*.5-1,0),r,h+2,stone,16)
    for y in (.5,h*.46,h-3.6,h-.6,h):
        cyl((0,y,0),r+.23,.48,ivory,16)
        cyl((0,y-.36,0),r+.11,.19,shadow,16)
    for j in range(12):
        a=j*tau/12
        x,z=sin(a)*r,cos(a)*r
        box((x,h-2,z),(.75,2.05,.14),iron,Y(a))
        box((x*1.022,h-2,z*1.022),(.34,1.76,.17),glow,Y(a))
        if j%2==0:box((x,h*.48-2,z),(.5,3,.2),iron,Y(a))
        if j%2:box((x,h*.5-.6,z),(.49,h+.6,.5),stone,Y(a))
    spire(h,4.4,8+6*tall)
    for k in range(8):
        a=k*tau/8
        x,z=sin(a)*3.18,cos(a)*3.18
        cyl((x,h-.49,z),.575,1.85,stone,7)
        cyl((x,h+1.43,z),.681,2.35,blue,7,.028)
    pole=h+8+6*tall
    cyl((0,pole+.74,0),.065,2.4,gold,6)
    poly([(0,pole+.51,0),(0,pole+1.87,0),(3.6,pole+.84,0)],color('ac3630'))
    save('tower'+str(tall))
box((0,3.4,0),(10,9,2.5),stone)
for y in (1,7.55):box((0,y,0),(10,.51,2.94),ivory)
for j in range(6):box((j*1.68-4.18,8.37,0),(1,1.2,2.55),stone)
save('wall')
cyl((0,4.7,0),3.2,10.6,stone,14,1.88)
spire(9.9,2.8,3.45)
for y in (1.4,5,9.5):cyl((0,y,0),3.44-y*.125,.27,dark,14)
save('mill')
for j in range(4):
    r=Z(j*pi/2)
    box(r@V((0,3.5,0)),(.19,7,.26),wood,r)
    box(r@V((.65,4.3,0)),(1.26,5.24,.085),ivory,r)
    for k in range(7):box(r@V((.71,2+.8*k,.06)),(1.47,.076,.11),light,r)
orb((0,0,.1),(.68,.68,.5),copper)
save('sail')
for x in (-1.49,1.49):
    box((x,.62,0),(.2,1.53,.19),wood)
    box((x,1.33,0),(.24,.11,.23),light)
for y in (.51,1.03):box((0,y,0),(3,.16,.13),light)
save('rail')
cyl((0,2.44,0),.115,5,iron,10,.07)
for y in (.32,3.3,4.7):cyl((0,y,0),.17,.15,gold,10)
cyl((0,4.91,0),.126,.51,gold,8,.001)
beam((-.82,4.5,0),(.82,4.5,0),.065,gold)
box((0,3.32,.1),(1.45,2.28,.06),color('274579',14))
for x in (-.64,.64):box((x,3.32,.182),(.047,2.28,.04),color('fbc352',14))
for a in (.785,-.785):box((0,3.5,.198),(.13,1,.03),color('ffce67',14),Z(a))
box((0,3.43,.202),(.12,1.6,.04),color('ffdf94',14))
save('banner')
cyl((0,1.46,0),.12,3,iron,9,.077)
cyl((0,.34,0),.33,.73,stone,8,.19)
for y in (1,2.77,3.62):cyl((0,y,0),.22,.15,gold,8)
cyl((0,3.19,0),.21,.71,glow,6,.34)
cyl((0,3.67,0),.45,.36,iron,6,.06)
for i in range(6):beam((.22*cos(i*tau/6),2.81,.22*sin(i*tau/6)),(.35*cos(i*tau/6),3.55,.35*sin(i*tau/6)),.029,iron)
save('lamp')

# Circular plinth for the traveller selection.
for y,r,h,c in ((-.068,1.46,.17,stone),(.018,1.384,.043,gold),(.047,1.32,.056,ivory)):
    cyl((0,y,0),r,h,c,72)
for k in range(24):
    a=k*tau/24
    poly([(cos(a)*1.28,.078,sin(a)*1.28),(.75*cos(a-.124),.078,.75*sin(a-.124)),(.75*cos(a+.124),.078,.75*sin(a+.124))],copper)
save('plinth')
# Head geometry is fitted separately to the armature in Portraits.py.
# Linen sleeves, fitted tunics, folded scarves and leather work gear.
linen=color('f4d49d',4); strap=color('553127',4); seam=color('ca8d4a',6)
lathe((0,0,0),[(-.33,.071,.079),(-.24,.104,.091),(-.12,.126,.12),(.005,.128,.125),(.08,.076,.06)],linen,14,True)
cyl((0,-.235,0),.106,.034,cloth,14)
save('sleeve')
lathe((0,0,0),[(-.317,.057,.056),(-.214,.074,.075),(-.09,.086,.09),(.01,.076,.075)],strap,14,True)
for y in (-.114,-.268):cyl((0,y,0),.09 if y>-.2 else .078,.023,seam)
orb((0,-.35,.014),(.071,.099,.077),strap)
for k in range(4):orb((-.045+.03*k,-.385,.064),(.018,.047,.036),wood,7,4)
save('mitten')
for j in range(3):
    lathe((0,0,0),[(-.28,.301,.219),(-.07,.21,.161),(.061,.203,.16),(.339,.269,.165),(.428,.268,.141),(.507,.106,.111)],cloth,18,True)
    lathe((0,0,0),[(-.279,.304,.221),(-.257,.293,.219)],linen,18)
    lathe((0,0,0),[(-.021,.226,.18),(.054,.218,.173)],strap,18)
    lathe((0,0,0),[(.394,.289,.168),(.445,.251,.192),(.49,.16,.146),(.525,.13,.12)],linen if j==0 else cloth,18,True)
    for i in range(4):orb((0,.114+.066*i,.167),(.011,.011,.009),gold)
    box((0,.013,.189),(.091,.065,.023),seam)
    box((0,.013,.203),(.053,.033,.014),strap)
    box((.198,-.035,.111),(.13,.152,.102),wood,Y(.34))
    box((.202,.014,.121),(.141,.059,.108),light,Y(.34))
    if j==0:
        for s in (-1,1):
            beam((s*.175,.419,.126),(s*.091,.308,.164),.023,strap)
        box((0,.182,.171),(.229,.266,.031),linen)
        box((0,-.138,.227),(.357,.323,.03),linen,X(-.21))
        box((0,-.165,.248),(.218,.126,.032),light,X(-.21))
    if j==1:
        for s in (-1,1):beam((s*.204,.421,.103),(s*.141,.045,.142),.036,strap)
        box((0,.158,-.257),(.441,.509,.238),wood)
        box((0,.286,-.309),(.458,.168,.204),light)
        for x in (-.141,.141):
            box((x,.15,-.381),(.044,.51,.031),strap)
            box((x,.224,-.424),(.053,.056,.025),seam)
        beam((-.302,.449,-.285),(.302,.449,-.285),.106,linen)
        for x in (-.17,.17):beam((x-.024,.449,-.285),(x+.024,.449,-.285),.111,strap)
    if j==2:
        for i in range(12):
            a=tau*i/12
            beam((.241*cos(a),.423,.188*sin(a)),(.279*cos(a),.398,.215*sin(a)),.024,gold,.003)
        for s in (-1,1):beam((s*.261,.398,.09),(0,.317,.178),.034,seam,.018)
    save('tunic'+str(j))
# Hats are fitted independently of ears, braids and traveling packs.
lathe((0,0,0),[(.119,.342,.344),(.14,.351,.347),(.165,.209,.211),(.266,.153,.146),(.312,.081,.084)],color('d69848',4),22)
cyl((0,.198,0),.202,.058,cloth,22,.184)
for s in (-1,1):beam((.152,.223,.088),(.24+s*.026,.382,.017),.023,linen,.002)
save('straw')
lathe((0,0,0),[(.104,.197,.192),(.17,.219,.217),(.274,.179,.168),(.334,.105,.082)],cloth,18,True)
cyl((0,.149,0),.211,.043,strap,20)
orb((.137,.156,.16),(.034,.034,.02),gold)
for j in range(4):beam((.142,.153,.154),(.24+.017*j,.358-.029*j,.112),.022,ivory,.002)
save('beret')
# Swallows with forked tails and separate flight feathers.
orb((0,0,0),(.073,.069,.22),iron,10,7)
orb((0,-.025,.014),(.071,.059,.16),ivory)
orb((0,.026,.181),(.065,.063,.067),iron)
beam((0,.016,.215),(0,.012,.298),.029,light,.001)
for s in (-1,1):
    poly([(0,0,-.14),(s*.145,0,-.488),(s*.052,0,-.118)],iron)
save('swallow')
for s in (-1,1):
    for i in range(8):
        base=(s*.03,0,.122-.028*i)
        tip=(s*(.651-.046*i),.042-.008*i,-.13-.032*i)
        beam(base,tip,.052,iron if i<5 else steel,.004,5)
    save('wing'+str(int(s>0)))
# Modular articulated costume. Local anchors are hips, shoulders and knees.
lathe((0,0,0),[(-.24,.275,.196),(-.06,.205,.144),(.1,.181,.14),(.32,.269,.161),(.443,.248,.13),(.49,.12,.1)],iron,16,True)
for i in range(3):
    y=.04+i*.073
    lathe((0,y,0),[(0,.2+i*.021,.149),(.056,.205+i*.021,.16)],steel)
lathe((0,0,0),[(.17,.22,.16),(.34,.297,.19),(.44,.262,.16),(.493,.16,.152)],cloth,16,True)
for s in (-1,1):
    for j in range(3):beam((0,.205+j*.052,.188),(s*.245,.358+j*.041,.109),.013,gold if j==2 else silver,.018)
    for j in range(3):
        box((s*(.225+j*.012),-.035-j*.061,0),(.077,.12,.262),steel,Z(s*.2))
        box((s*(.225+j*.012),-.087-j*.061,0),(.083,.015,.27),gold,Z(s*.2))
    box((s*.105,-.106,.181),(.17,.2,.032),wood,Z(.12*s))
    box((s*.105,-.056,.204),(.177,.045,.043),copper)
for y in (-.045,.035):
    cyl((0,y,0),.219,.036,gold,16)
box((0,.003,.202),(.103,.103,.043),gold,Z(.785))
orb((0,.003,.231),(.045,.045,.016),aqua)
lathe((0,0,0),[(.397,.271,.169),(.428,.276,.198),(.444,.255,.187),(.463,.243,.179),(.476,.246,.19),(.489,.23,.168),(.508,.201,.158),(.525,.209,.157),(.538,.182,.134),(.527,.089,.084)],cloth,32,True)
for y,r,z in ((.423,.28,.2),(.516,.208,.161)):
    lathe((0,y,0),[(-.006,r,z),(.006,r,z)],gold,32,True)
box((0,.431,.202),(.077,.077,.018),gold,Z(pi/4))
box((0,.432,.217),(.051,.051,.013),aqua,Z(pi/4))
save('coat')
portraits=root/'Tools'/'Portraits.py'
exec(compile(portraits.read_text(encoding='utf8'),str(portraits),'exec'),globals())
lathe((0,0,0),[(-.34,.077,.085),(-.15,.092,.1),(.019,.119,.113)],iron)
for i in range(3):
    y=-i*.065;r=.173-i*.011
    lathe((0,y,0),[(-.045,r,r),(.02,r*.95,r*.95),(.106,r*.48,r*.48)],steel if i else silver,12)
    cyl((0,y-.046,0),r+.006,.022,gold)
orb((0,0,-.159),(.046,.057,.019),gold)
orb((0,0,-.177),(.027,.031,.011),aqua)
save('arm')
lathe((0,0,0),[(-.304,.059,.061),(-.158,.086,.091),(-.046,.095,.095),(0,.07,.074)],steel)
for y in (-.28,-.238,-.08):cyl((0,y,0),.086 if y<-.1 else .101,.023,gold)
orb((0,-.35,.014),(.071,.099,.084),dark)
for i in range(4):orb((-.045+.03*i,-.385,.071),(.018,.047,.036),wood,7,4)
box((0,-.185,.078),(.068,.071,.032),gold,Z(pi/4))
save('glove')
lathe((0,0,0),[(-.46,.082,.091),(-.2,.118,.12),(0,.123,.131)],black,14,True)
for y in (-.27,-.32):cyl((0,y,0),.118,.035,wood)
save('leg')
lathe((0,0,0),[(-.43,.08,.096),(-.33,.074,.088),(-.147,.11,.106),(-.04,.099,.099)],steel,12)
for y in (-.346,-.117):cyl((0,y,0),.094 if y<-.2 else .12,.034,copper)
orb((0,0,.049),(.11,.125,.092),silver)
orb((0,0,.13),(.064,.089,.016),gold)
save('boot')
orb((0,0,.056),(.098,.086,.178),iron)
box((0,-.063,.057),(.178,.05,.297),dark)
save('sabatons')
# Cape with folds, binding, embroidered compass and falling stars.
def cape(u,v):
    return V((u*(.24+v*.162),-.995*v-.06*v*(1-abs(u)),-.155-.205*v-.048*cos(u*8.7)*(.52+v*.5)+.051*u*u))
for j in range(27):
    for i in range(24):
        u=i/12-1;v=j/27
        poly([cape(u,v),cape(u+1/12,v),cape(u+1/12,v+1/27),cape(u,v+1/27)],gold if i in (1,22) or j in (1,25) else cloth)
for s in (-1,1):
    for i in range(4):
        a=V((0,.35+i*.068,0));b=V((s*(.62-i*.114),.17+i*.074,0))
        for k in range(9):
            p=a.lerp(b,k/9);q=a.lerp(b,(k+1)/9)
            beam(cape(p.x,p.y),cape(q.x,q.y),.009,gold,.007)
beam(cape(0,.152),cape(0,.782),.017,gold,.004)
orb(cape(0,.329),(.04,.056,.031),aqua)
save('cape')
for i in range(3):
    if i==0:
        cyl((0,.099,0),.026,.79,wood)
        for y in (-.271,.24,.336):cyl((0,y,0),.043,.042,gold)
        for s in (-1,1):
            beam((0,.344,0),(s*.223,.423,0),.048,gold,.01)
            beam((0,.408,0),(s*.113,.621,0),.047,steel,.006)
        lathe((0,0,0),[(.36,.057,.033),(.56,.092,.035),(1.24,.043,.021),(1.46,.001,.001)],silver,4)
        for s in (-1,1):
            beam((0,.439,.035*s),(0,1.296,.021*s),.012,aqua,.004)
            for k in range(3):
                beam((s*.046,.387+k*.049,0),(s*(.254-.058*k),.534+k*.062,0),.036,gold,.003,5)
        orb((0,.371,0),(.078,.099,.057),aqua)
    if i==1:
        beam((0,-.85,0),(0,1,0),.023,wood,.041)
        for y in (-.79,.1,.76,.791,.98):cyl((0,y,0),.056,.03,gold)
        for s in (-1,1):
            beam((0,.82,0),(s*.156,1.124,0),.036,gold,.063)
            beam((s*.156,1.124,0),(s*.122,1.35,0),.059,gold,.003)
        lathe((0,0,0),[(.99,.004,.004),(1.221,.096,.072),(1.472,.001,.001)],aqua,6)
    if i==2:
        for s in (-1,1):
            def limb(u):return (0,s*u*.818,.103*sin(4.15*u)-.154*u+.071*max(0,8*u-7))
            for k in range(16):
                a=k/16;b=(k+1)/16
                beam(limb(a),limb(b),.043-.022*a,wood if k<3 else gold if k%5==0 or k>12 else light,.043-.022*b)
            for k in range(4):
                _,y,z=limb(.25+k*.073)
                beam((0,y,z),(0,y+s*.137,z+.114-.016*k),.042,ivory if k%2 else gold,.004,5)
            orb(limb(.34),(.047,.062,.049),aqua)
    save('relic'+str(i))
for s in (-1,1):
    p=V((0,.23,0));tip=V((2.53*s,.69,-.34))
    beam(p,tip,.05,gold,.025)
    for i in range(12):
        a=i/12;b=(i+1)/12
        q=p.lerp(tip,a);t=p.lerp(tip,b)
        tail=V((s*(.21+2.32*a),.034+.646*a,-1.35+.9*a-.32*sin(pi*a)))
        poly([q,t,tail+V((.204*s,0,.081)),tail],cloth if i%3 else ivory)
        beam(q,tail,.016,gold,.006)
    beam((s*.46,-.27,.19),tip,.019,copper)
save('kite')

# Stag, charger, ibex, fox, aurochs, moon hare
for j in range(6):
    fur=color(['ecdec9','a14a24','ab916a','e36a24','49353d','dcd2bc'][j])
    orb((0,0,0),(.387,.444,.95),fur,16,10)
    orb((0,.173,.735),(.294,.663,.329),fur,12,9,X(.52))
    orb((0,.71,1.021),(.224,.259,.34),fur,14,9,X(.4))
    orb((0,.586,1.267),(.174,.155,.24),fur)
    orb((0,.55,1.435),(.136,.093,.103),dark)
    for s in (-1,1):
        orb((s*.193,.766,1.12),(.047,.048,.053),black)
        orb((s*.214,.782,1.154),(.012,.016,.017),ivory)
        beam((s*.102,.802,.932),(s*.321,1.57 if j==5 else 1.129,.768),.096,fur,.006)
        beam((s*.16,.55,1.3),(s*.341,.16,.156),.016,wood)
        orb((s*.193,.56,1.29),(.031,.061,.04),gold)
        if j in (0,2,4):
            for i in range(5):
                def horn(a):
                    return (s*(.138+sin(.24*a)*.56),.84+.17*a*(.55 if j==4 else 1),1-.125*a+sin(a)*.063)
                beam(horn(i),horn(i+1),.096-.015*i,ivory,.081-.015*i)
                if j==0 and i>0:beam(horn(i),V(horn(i))+V((s*.032,.319,.13)),.046,ivory,.002)
        if j==1:
            for k in range(6):orb((0,.304+k*.069,.369+k*.074),(.14,.27,.2),dark)
    orb((0,.316,0),(.434,.194,.46),wood)
    for i in (-1,1):
        box((i*.369,.043,-.28),(.126,.37,.49),cloth)
        box((i*.369,-.117,-.28),(.142,.043,.49),gold)
    orb((0,-.069,-1.015),(.217 if j==3 else .097,.537,.158),fur if j!=1 else dark,10,6,X(.657))
    save('mount'+str(j))
beam((0,.076,0),(0,-.533,-.063),.167,color('ffffff'),.08)
orb((0,0,0),(.169,.274,.227),color('ffffff'))
save('haunch')
beam((0,.045,0),(0,-.54,.044),.081,color('ffffff'),.055)
cyl((0,-.541,.062),.095,.143,dark,8,.067)
cyl((0,-.416,.044),.079,.047,copper)
save('hoof')
for j in range(2):
    hide=color('72404b' if not j else '333251')
    orb((0,.64,0),(.474,.562,.783),hide,12,8)
    orb((0,.625,.532),(.429,.407,.416),hide)
    orb((0,.51,.873),(.214,.154,.156),dark)
    for s in (-1,1):
        orb((s*.249,.735,.844),(.057,.041,.034),glow)
        beam((s*.142,.376,.854),(s*.323,.671,1.035),.097,ivory,.001)
        beam((s*.265,.79,.606),(s*.465,1.186,.404),.124,hide,.001)
        for i in range(6):
            beam((s*.19,1,.425-i*.16),(s*.274,1.33+sin(i*.67)*.16,.277-i*.16),.131,iron if not j else aqua,.004,5)
    save('boar'+str(j))
beam((0,.05,0),(0,-.39,0),.144,dark,.074)
orb((0,-.416,.029),(.089,.091,.116),iron,8,5)
save('trotter')
for s in (-1,1):
    orb((s*.45,1.02,0),(.376,1.025,.426),iron,8,5,None,False,.17)
    orb((s*.496,.292,.19),(.462,.352,.585),steel,8,6,None,False,.168)
    for k in range(3):
        cyl((s*.48,.55+k*.225,.06),.404,.075,copper,9)
    save('sentinelLeg'+str(int(s>0)))
    orb((s*1.14,2.965,0),(.812,.733,.845),steel,9,6,None,False,.165)
    beam((s*.928,3.226,0),(s*1.64,4.347,-.29),.37,gold,.004)
    beam((s*.631,3.41,0),(s*.991,4.788,-.38),.363,iron,.001)
    orb((s*1.564,2.14,0),(.516,.871,.516),iron,8,5,None,False,.176)
    orb((s*1.788,1.35,.424),(.63,.755,.63),steel,8,5,None,False,.138)
    for i in range(3):cyl((s*1.73,1.72+i*.116,.24),.615,.062,glow,9)
    for i in range(4):
        orb((s*(1.44+.226*i),1.04,.773),(.163,.31,.237),iron,8,5,None,False,.15)
    for i in range(3):
        beam((s*(1.17+.16*i),3.11,.68),(s*(1.21+.15*i),2.79,.69),.039,glow,.018)
    save('sentinelArm'+str(int(s>0)))
orb((0,2.26,0),(1.147,1.169,.762),iron,10,7,None,False,.115)
orb((0,3.45,.45),(.603,.716,.531),steel,9,5,None,False,.108)
box((0,3.517,.956),(.732,.102,.079),glow)
box((0,2.56,.71),(.71,.71,.156),gold,Z(.785))
box((0,2.56,.819),(.52,.52,.161),glow,Z(.785))
for s in (-1,1):
    for k in range(3):
        beam((s*.042,2.16-.14*k,.762),(s*.791,2.634-.138*k,.614),.06,copper,.027)
    beam((s*.36,3.62,.68),(s*.82,4.237,.362),.155,copper,.03)
    beam((s*.31,3.317,.873),(s*.48,3.049,.8),.13,iron,.061)
save('warden')
# Cloth market awning, shelves and fruit baskets. Separate meshes use the same
# material channels as player cloth so each merchant can have an individual dye.
for s in (-1,1):
    for z in (-.64,.64):
        box((s*1.62,1.14,z),(.103,2.93,.103),dark)
        cyl((s*1.62,2.626,z),.089,.26,gold,7,.002)
    beam((s*1.69,2.46,0),(s*1.69,2.12,.99),.087,light)
for j in range(12):
    x=(j-5.5)*.302
    canvas=ivory if j%2 else cloth
    box((x,2.47,-.46),(.31,.065,1.15),canvas,X(-.26))
    box((x,2.4,.585),(.31,.068,1.284),canvas,X(.36))
    box((x,2.107,1.168),(.306,.2,.067),canvas)
    poly([(x-.153,2.016,1.18),(x+.153,2.016,1.18),(x,1.836,1.2)],canvas)
    box((x,.46,.72),(.292,.924,.11),tint(wood,R(.81,1.16)))
for y in (.11,.79):box((0,y,.792),(3.68,.094,.11),light)
box((0,.938,.34),(3.8,.119,1.16),wood)
for j in range(4):
    x=(j-1.5)*.88
    cyl((x,1.096,.32),.275,.242,light,11,.373)
    for k in range(8):
        a=k*2.4
        orb((x+cos(a)*.19,1.23+.097*(k%2),.32+sin(a)*.172),(.113,.128,.111),
            color(['d64721','ffbe23','8ca63a','682550'][j]),7,4)
save('market')
lathe((0,0,0),[(0,.419,.419),(.63,.495,.495),(1.21,.412,.412)],wood,14)
for h,r in ((.13,.45),(.52,.503),(.67,.507),(1.12,.444)):
    cyl((0,h,0),r,.056,iron,14)
cyl((0,1.21,0),.394,.035,light,14)
save('cask')
for s in (-1,1):
    box((s*.84,.986,0),(.106,.81,2.1),wood)
    for k in range(6):
        a=k*pi/6;b=a+pi/6
        beam((s*.979,.656,0),(s*.979,.656+.6*cos(a),.6*sin(a)),.039,light)
        beam((s*.979,.656,0),(s*.979,.656-.6*cos(a),-.6*sin(a)),.039,light)
        for d in (-1,1):
            beam((s*.979,.656+d*.6*cos(a),d*.6*sin(a)),(s*.979,.656+d*.6*cos(b),d*.6*sin(b)),.081,wood)
    beam((s*.731,.68,1),(s*.731,.21,2.86),.056,dark)
    box((0,1,s*1.04),(1.64,.83,.08),wood)
box((0,.6,0),(1.73,.19,2.08),dark)
for k in range(5):
    orb((R(-.32,.32),1.27,R(-.66,.66)),(.54,.462,.56),color('cb994d'),10,6,None,False,.1)
save('wagon')
for i in range(6):
    x=R(-.32,.32); z=R(-.34,.34);h=R(.51,1.09)
    tip=(x+R(-.09,.09),h,z)
    beam((x,0,z),tip,.019,color('b88334',1),.009,3)
    beam(tip,(tip[0]+.058,h+.194,z+.03),.055,color('ffe6a0',1),.008,5)
save('wheat')
# Distinct equipment silhouettes and articulated costume modules.
brass=color('db9240',6)
midnight=color('1a203e',4)
parchment=color('fff0c5',4)
leather=color('673423',4)
# Convex kite shield with a fluted boss and inlaid sun.
rim=[(0,.57),(.36,.395),(.345,-.064),(.267,-.325),(0,-.62),(-.267,-.325),(-.345,-.064),(-.36,.395)]
def shieldpt(i,f,depth=0):
    x,y=rim[i%8]
    return (x*f,y*f,.133-.125*f*abs(x/.36)+depth)
for j in range(8):
    for u,v,mat in [(1,.92,gold),(.92,.876,iron),(.876,.835,silver),(.835,.012,cloth)]:
        poly([shieldpt(j,u),shieldpt(j+1,u),shieldpt(j+1,v),shieldpt(j,v)],mat)
    poly([shieldpt(j,1),shieldpt(j+1,1),shieldpt(j+1,1,-.078),shieldpt(j,1,-.078)],brass)
    poly([shieldpt(j,1,-.078),shieldpt(j+1,1,-.078),(0,0,.046)],iron)
    orb(shieldpt(j,.952,.01),(.022,.022,.018),ivory,7,4)
    a=j*tau/8
    beam((.069*sin(a),.069*cos(a),.16),(.263*sin(a),.384*cos(a),.14-.095*abs(sin(a))),.04,gold,.004,5)
orb((0,0,.144),(.127,.127,.063),gold,12,6)
orb((0,0,.18),(.094,.094,.051),aqua,7,5)
for y in (-.207,.154):
    beam((0,y,.077),(0,y,-.113),.025,leather)
beam((0,-.207,-.114),(0,.154,-.114),.04,strap)
save('aegis')
# A long divided riding coat lined with gold embroidery.
lathe((0,0,0),[(-.257,.266,.198),(-.033,.185,.15),(.249,.235,.158),(.394,.274,.171),(.482,.121,.116)],midnight,18,True)
for i in range(20):
    a=i*tau/20
    b=(i+1)*tau/20
    def hem(theta,f):
        return ((.22+.174*f)*cos(theta),.037-f*(.637+.139*abs(cos(theta))),(.168+.177*f)*sin(theta)-f*.048)
    if i in (2,3,4,5,6,7):continue
    for u,v,c in [(0,.058,gold),(.058,.855,cloth),(.855,.91,gold),(.91,1,midnight)]:
        poly([hem(a,u),hem(b,u),hem(b,v),hem(a,v)],c)
    if i%2==0:beam(hem(a,.11),hem(a,.855),.009,gold,.004)
for s in (-1,1):
    for k in range(2):
        beam((s*(.159+k*.075),.434,.12),(0,.113+k*.071,.163),.031,cloth if k==0 else gold,.018)
for i in range(3):
    lathe((0,0,0),[(.348+i*.044,.323-i*.071,.207-i*.033),(.45+i*.036,.197-i*.033,.174-i*.025)],cloth,20,True)
    cyl((0,.351+i*.044,0),.258-i*.052,.013,gold,18)
orb((0,.346,.226),(.071,.097,.035),gold)
orb((0,.347,.251),(.047,.067,.023),aqua)
for i in range(4):cyl((0,.022+i*.018,0),.204,.014,brass if i%2 else leather)
save('vestment')
lathe((0,0,0),[(-.328,.11,.114),(-.18,.103,.119),(.012,.131,.129),(.073,.106,.114)],cloth,16,True)
for i in range(3):
    lathe((0,0,0),[(-.104+i*.046,.161-i*.012,.162-i*.012),(-.083+i*.046,.159-i*.011,.159-i*.011),(.02+i*.043,.118-i*.017,.114-i*.015)],gold if i==0 else midnight,16,True)
for s in (-1,1):
    for j in range(3):beam((s*.08,.016,.062-j*.059),(s*(.246-j*.027),.135+j*.043,-.044-j*.044),.044,ivory if j%2 else gold,.003,5)
save('mantle')
lathe((0,0,0),[(-.346,.143,.154),(-.048,.089,.091),(.04,.103,.107)],cloth,14,True)
for y in (-.324,-.286,-.095):cyl((0,y,0),.149 if y<-.2 else .112,.022,gold,14)
orb((0,-.369,.018),(.072,.096,.086),midnight)
save('cuff')
# A leather jerkin, two straps, an asymmetric shoulder cape and a traveling quiver.
lathe((0,0,0),[(-.228,.254,.173),(-.091,.221,.164),(.147,.195,.152),(.343,.253,.174),(.438,.242,.136),(.499,.128,.102)],leather,14,True)
for j in range(5):
    t=j*.063
    lathe((0,t,0),[(.074,.222+j*.012,.178),(.125,.205+j*.012,.167)],light if j%2 else leather,14)
for s in (-1,1):
    beam((s*.218,.414,.135),(-s*.194,-.052,.159),.034,strap)
    beam((s*.175,.36,.16),(-s*.187,-.047,.182),.008,brass)
for i in range(3):
    lathe((0,0,0),[(.344+i*.05,.282-.028*i,.212-.021*i),(.436+i*.047,.246-.043*i,.174-.019*i)],cloth,16,True)
for i in range(3):box((-.179+i*.179,-.09,.164),(.142,.164,.074),strap,Y((1-i)*-.5))
for i in range(3):orb((-.179+i*.179,-.084,.206),(.028,.028,.013),gold)
save('jerkin')
lathe((0,0,0),[(-.341,.071,.08),(-.21,.112,.1),(.01,.126,.133),(.061,.092,.095)],cloth,14,True)
for j in range(3):
    y=-.125+j*.066
    lathe((0,0,0),[(y,.143,.154),(y+.064,.139,.133),(y+.114,.097,.097)],light if j==1 else leather,12)
    cyl((0,y,0),.146,.014,brass)
save('rangerArm')
lathe((0,0,0),[(-.332,.062,.063),(-.108,.098,.101),(.03,.101,.101)],leather,12)
for y in (-.287,-.216,-.057):cyl((0,y,0),.083 if y<-.2 else .115,.028,brass)
orb((0,-.361,.028),(.072,.09,.074),strap)
save('bracer')
lathe((0,0,0),[(-.454,.084,.084),(.322,.119,.119),(.355,.12,.12)],leather,16)
for y in (-.415,-.337,.267,.348):cyl((0,y,0),.104 if y<0 else .135,.031,gold)
for j in range(9):
    a=j*2.4
    x=.083*sin(a); z=.076*cos(a); y=.58+.089*sin(j*7.42)
    beam((x*.75,.269,z*.76),(x*1.4,y,z*1.4),.009,ivory)
    for s in (-1,1):
        beam((x*1.19,y-.119,z*1.19),(x*1.4+s*.032,y,z*1.4),.012,cloth if j%2 else ivory,.02,4)
save('quiver')
# Actual arrow attached to the nock during the draw, then flown along the shot.
beam((0,0,-.91),(0,0,-.11),.015,light)
beam((0,0,-.157),(0,0,0),.043,silver,.001,4)
for s in (-1,1):
    poly([(0,0,-.66),(.049*s,0,-.818),(.043*s,0,-.888),(0,0,-.84)],aqua)
save('arrow')
# Lighter greaves and knee seams for the cloth and leather sets.
for style in range(2):
    col=midnight if style==0 else leather
    lathe((0,0,0),[(-.438,.076,.087),(-.335,.068,.084),(-.192,.102,.1),(-.057,.093,.09),(.025,.079,.08)],col,16,True)
    for y,r in ((-.34,.086),(-.145,.107),(-.09,.108)):
        cyl((0,y,0),r,.024,gold if style==0 else brass,16)
    orb((0,-.013,.078),(.084,.088,.037),cloth,12,7)
    if style==0:
        box((0,-.011,.113),(.076,.076,.014),gold,Z(pi/4))
        box((0,-.011,.124),(.043,.043,.01),aqua,Z(pi/4))
    else:
        for i in range(3):beam((-.061,-.048-i*.033,.072),(.061,.01-i*.033,.093),.009,brass)
    save('greave'+str(style))
# A floating, engraved spell focus.
for s in (-1,1):
    box((s*.108,0,0),(.206,.043,.27),parchment,Z(s*.24))
    box((s*.112,-.024,0),(.225,.026,.296),brass,Z(s*.24))
    for i in range(6):
        box((s*.104,.029,.097-i*.035),(.154,.005,.007),leather,Z(s*.24))
save('codex')

# Paper sky lantern, ribs, oil cup and gold tassels.
lathe((0,0,0),[(-.38,.198,.198),(-.28,.31,.31),(.036,.356,.356),(.268,.3,.3),(.38,.216,.216)],color('ffbe65',7),12,True)
for k in range(6):
    a=k*tau/6
    x=cos(a);z=sin(a)
    profile=[(.2,-.383),(.313,-.28),(.36,.036),(.306,.268),(.22,.38)]
    for (r,y),(r2,y2) in zip(profile,profile[1:]):
        beam((r*x,y,r*z),(r2*x,y2,r2*z),.011,copper,.009,4)
    beam((.198*x,-.38,.198*z),(0,-.502,0),.009,wood)
for y in (-.38,.38):cyl((0,y,0),.227,.063,wood,12)
cyl((0,-.486,0),.067,.066,glow)
save('wishlight')
# Build both playable interiors with the same geometry and material utilities.
interiors=root/'Tools'/'Interiors.py'
exec(compile(interiors.read_text(encoding='utf8'),str(interiors),'exec'),globals())
landscape=root/'Tools'/'Landscape.py'
exec(compile(landscape.read_text(encoding='utf8'),str(landscape),'exec'),globals())
streets=root/'Tools'/'Streets.py'
exec(compile(streets.read_text(encoding='utf8'),str(streets),'exec'),globals().copy())
garden=root/'Tools'/'MoonGarden.py'
exec(compile(garden.read_text(encoding='utf8'),str(garden),'exec'),globals().copy())
solstice=root/'Tools'/'Solstice.py'
exec(compile(solstice.read_text(encoding='utf8'),str(solstice),'exec'),globals().copy())
harbor=root/'Tools'/'Harbor.py'
exec(compile(harbor.read_text(encoding='utf8'),str(harbor),'exec'),globals().copy())
skiff=root/'Tools'/'Skiff.py'
exec(compile(skiff.read_text(encoding='utf8'),str(skiff),'exec'),globals().copy())
grotto=root/'Tools'/'Grotto.py'
exec(compile(grotto.read_text(encoding='utf8'),str(grotto),'exec'),globals().copy())
orrery=root/'Tools'/'Orrery.py'
exec(compile(orrery.read_text(encoding='utf8'),str(orrery),'exec'),globals().copy())
dawn=root/'Tools'/'Dawn.py'
exec(compile(dawn.read_text(encoding='utf8'),str(dawn),'exec'),globals().copy())
palace=root/'Tools'/'Palace.py'
exec(compile(palace.read_text(encoding='utf8'),str(palace),'exec'),globals().copy())
canopy=root/'Tools'/'Canopy.py'
exec(compile(canopy.read_text(encoding='utf8'),str(canopy),'exec'),globals().copy())
atlas=root/'Tools'/'Atlas.py'
exec(compile(atlas.read_text(encoding='utf8'),str(atlas),'exec'),globals().copy())
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.shading.color_type='VERTEX'
            area.spaces.active.region_3d.view_location=(39,58,4)
            area.spaces.active.region_3d.view_distance=105
out.close()
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Content'/'Atelier.blend'),compress=True)
print('Saved',len(bpy.data.objects),'models')


