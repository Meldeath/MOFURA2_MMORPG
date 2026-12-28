"""Starfall. Sculpt the nine fish, marker float and three families of shoreline props."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
from MarineKit import *

begin('Angling')
gilt='f3bf6352'
milk='fff4cf51'
black='0e183551'
glint='c8ffff52'

# Each row specifies back, flank, markings, fins, body depth, tail spread and fin profile.
breeds=[
    ('c73832','fff6ce','ef5531','f88938',.48,.52,0),
    ('255189','50e1c4','244b8a','249da9',.37,.65,1),
    ('e14e34','ffc549','9d253a','ef6044',.57,.89,2),
    ('573662','f78b90','fbe2a3','cd4974',.49,.57,1),
    ('e45124','ffb740','814023','ee402d',.42,.72,0),
    ('602942','de4054','ffd676','ff9935',.56,.91,3),
    ('17638b','85e9fa','308bc0','4169da',.38,.59,0),
    ('352a84','a670ec','49fcf7','796aeb',.57,.81,3),
    ('192e6a','376cd9','9ffff4','55c4ff',.46,1.05,2)
]

def ell(c,size,color):
    x,y,z=size
    solid(c,[(y*sin(i*pi/8),x*cos(i*pi/8),z*cos(i*pi/8)) for i in range(-4,5)],color,14)

def make_fish(idx, spec):
    back,base,ink,fin,h,tail,style=spec
    back+='51'
    base+='51'
    ink+='51'
    fin+='51'
    rare=idx%3==2
    def tint(color, amount):
        return ''.join(f'{min(255,round(value*amount)):02x}' for value in bytes.fromhex(color[:6]))+color[6:]
    def skin(t,a,r=1):
        d=(max(0,sin(pi*t))**.59)*(1.13-.34*t)+.16*t**6
        return (-1.35+2.32*t,.06*sin(pi*t)+d*h*r*cos(a),(.24+.15*h)*d*r*sin(a))
    for i in range(30):
        for k in range(28):
            l=i/30
            r=(i+1)/30
            a=k*tau/28
            b=(k+1)*tau/28
            y=cos((a+b)/2)
            c=back if y>.54 else milk if y<-.56 else base
            if idx%3==0 and y>-.36 and sin(l*21+1.49*y)+.57*sin(8*y-l*13)>.44:c=ink
            if idx%3==1 and .27<l<.94 and y>-.49 and cos(l*29+1.39*y)>.45:c=ink
            if rare and abs(y-.14*sin(l*19))<.148:c=gilt
            if rare and y>.2 and .3<l<.83 and cos(l*46-1.7*y)>.72:c=ink
            if i==8 and -.52<y<.71:c=gilt if rare else back
            if idx==6 and .31<l<.83 and -.24<y<.17: c=ink if i%3 else base
            if idx==4 and y>.18 and k%3==0 and i%3==1:c=back
            if idx==5 and i>9 and cos(28*l+4*y)>.66 and -.54<y<.84:c=back
            if idx==7 and abs(y)>.4 and 11<i<20:c=back
            if c!=gilt:c=tint(c,.918+.049*sin(i*.49)+.026*cos(i*1.44+sin(a)*9))
            face([skin(l,a),skin(r,a),skin(r,b),skin(l,b)],c)
    # Both sides of the gills, flared pectoral fins and reflective lateral scales.
    for side in [-1,1]:
        eye=(-.96,h*.35,side*.254)
        ell(eye,(.149,.147,.067),gilt)
        ell(V(eye)+V((-.014,0,side*.044)),(.113,.115,.059),black)
        ell(V(eye)+V((-.042,.047,side*.099)),(.036,.036,.019),glint)
        for row in range(3):
            for j in range(7):
                t=.326+j*.079+row*.018
                a=side*(1.10+.335*row)
                if not rare and (j+row+idx)%3:continue
                face([skin(t-.022,a,1.02),skin(t,a+.124,1.025),skin(t+.026,a,1.02),skin(t,a-.124,1.025)],gilt if rare else milk)
        for k in range(8):
            def wing(t):
                flap=sin(pi*t)
                if idx==1:
                    return (-.24+1.28*t,-.16-.42*t-.24*flap,side*(.56+.71*flap))
                return (-.23+.62*t,-.08-.45*t-.13*flap,side*(.46+.24*flap))
            spot=(-.61,-.09,side*.244)
            face([spot,wing(k/8),wing((k+1)/8)],gilt if k==7 else fin if k%3 else base)
            if k%3==0:beam(spot,wing(k/8),.009,gilt)
        if idx in (1,3,6,7):
            for i in range(10):
                a=i/10
                b=(i+1)/10
                def frill(f):
                    return (.09+f*.84,-.14-.16*cos(3.11*f)-(.54 if idx==7 else .24)*sin(pi*f)**.82,side*.12)
                face([(-.12,-.11,side*.12),frill(a),frill(b)],ink if i%4==0 else fin)
                beam(frill(a),frill(b),.012,gilt)
        if style==2 or idx==0:
            prev=(-1.27,0,.07*side)
            for j in range(1,14):
                t=j/13
                nxt=(-1.27+.68*t*t-.41*t,-.38*t-.084*sin(5*t),side*(.07+.41*t))
                beam(prev,nxt,.015,gilt)
                prev=nxt
    beam((-1.328,-.055,-.072),(-1.328,-.055,.072),.049,ink)
    # Swept dorsal sail with separate fin rays, and a forked, articulated tail.
    for j in range(15):
        def crest(t):
            x,y,z=skin(.25+t*.63,0)
            sweep=(.29+.22*style)*sin(pi*t)**.74
            if style==3 and round(t*15)%2:sweep*=.57
            if idx==4:sweep*=.57+.45*sin(3*pi*t)
            if idx==6:sweep*=.44+.42*t
            if idx==1:sweep*=.47+1.11*t
            if idx==2:sweep*=.86+.12*cos(4*pi*t)
            if idx==8:sweep*=.81+.23*sin(3*pi*t)
            return (x+.62*sweep,y+sweep,0)
        t=j/15
        u=(j+1)/15
        v=skin(.25+t*.63,0)
        face([v,skin(.25+u*.63,0),crest(u),crest(t)],fin if j%4 else ink)
        if 0<j<14:beam(v,crest(t),.011,gilt if rare else base)
        beam(crest(t),crest(u),.019,gilt if rare else ink)
    for side in (-1,1):
        def fan(u,v):
            x=.87+u*(.58+(.21+.09*style)*v)
            y=(.052+.045*v)*(1-u)+tail*u*(v-.016+.21*sin(pi*v))
            if idx in (0,2,3,8):
                x+=u*u*(.26*sin(pi*v)-.14*v)
                y+=.076*u*sin(v*pi*2)
            if idx==7:x+=.21*u*u*sin(pi*v*3)
            return (x,side*y,u*.075*sin(5*v))
        for k in range(12):
            t=k/12
            r=(k+1)/12
            for a,b in [(0,.46),(.46,.91),(.91,1)]:
                face([fan(a,t),fan(a,r),fan(b,r),fan(b,t)],gilt if b==1 else base if k%4==0 else fin)
            if k%2==0:beam(fan(0,t),fan(1,t),.009,gilt if rare else ink)
        if rare:
            prev=(.31,side*h*.47,.05)
            for j in range(1,21):
                t=j/20
                end=(.31+1.71*t,side*(h*.47+.77*t+.21*sin(t*6)),.11*sin(9*t))
                beam(prev,end,.018,gilt)
                prev=end
            ell(prev,(.067,.05,.043),glint)
    cut('fin'+str(idx),(idx%3-1)*5,(idx//3)*3)

for i,spec in enumerate(breeds):make_fish(i,spec)
# Porcelain fishing float with a striped stem.
ell((0,.13,0),(.14,.254,.14),red)
drum((0,.162,0),.084,.148,shine)
for j in range(6):drum((0,.31+j*.074,0),.074,.028,red if j%2 else milk)
ell((0,.79,0),(.064,.064,.064),shine)
cut('angFloat',9,1)
# Low lotus leaves with cups of overlapping petals.
for i in range(8):
    x,z=sin(i*2.39)*(.4+i*.29),cos(i*2.39)*(.4+i*.29)
    r=.41+.29*(.5+.5*cos(i*4))
    for j in range(15):
        a=i+j*pi/8
        b=a+pi/8
        face([(x,.02,z),(x+cos(a)*r,.067,z+sin(a)*r),(x+cos(b)*r,.061,z+sin(b)*r)],'16716c00' if j%2 else '379c7700')
    if i%3==0:
        for j in range(13):
            a=j*2.399
            d=V((cos(a),0,sin(a)))
            w=V((-d.z,0,d.x))
            p=V((x,.043,z))
            q=p+d*.19+V((0,.1,0))
            e=p+d*(.4-.013*j)+V((0,.19+.014*j,0))
            for side in (-1,1):
                face([p,q+w*(.095*side),e,q+V((0,.054,0))],'fc85ac00' if j<7 else 'ffd3ce00')
        ell((x,.22,z),(.075,.088,.075),shine)
cut('angLotus',10,3)
# A cluster of tiered amethyst and luminous quartz.
for j in range(15):
    x,z=sin(j*2.39)*(j*.13),cos(j*2.39)*(j*.13)
    h=4-.178*j
    rot=V((0,1,0)).rotation_difference(V((x*.37,1,z*.37))).to_matrix()
    r=.49-.014*j
    solid((x,-.19,z),[(0,r,r),(.67*h,r,r),(.87*h,r*.77,r*.77),(h,.009,.009)],
          ['3854ad36','7458bd36','4ccee536'][j%3],6,rot)
    solid((x,-.19,z),[(h*.81,r*.88,r*.88),(h*.826,r*.87,r*.87)],'59fffe37',6,rot)
cut('angPrism',11,6)

# Timber fishing platform with stone feet, racks, enamel lamps and mooring coils.
for j in range(21):
    x=(j-10)*.329
    box((x,.23,0),(.316,.208,2.9+.077*sin(j*1.51)),wood if j%3 else brown)
    for z in [-1.13,1.13]:drum((x,.342,z),.02,.031,brass)
for s in [-1,1]:
    for f in [-1,1]:
        p=(s*3,.14,f*1.07)
        drum(p,2.25,.183,brown)
        for k in range(6):drum((p[0],.72+k*.068,p[2]),.061,.213,sand)
        drum((p[0],1.31,p[2]),.16,.24,brass)
        drum((p[0],1.61,p[2]),.469,.201,shine,8)
        solid((p[0],1.84,p[2]),[(0,.345,.345),(.17,.18,.18),(.27,.03,.03)],teal,8)
    for j in range(2):
        x=s*(2.2-j*.71)
        z=-.54+.83*j
        drum((x,.71,z),.76,.35,brown)
        for b in [.378,.63,1.041]:drum((x,b,z),.078,.36,brass)
        drum((x,1.1,z),.045,.31,wood)
cut('angPier',13,10)
finish('Angling')
