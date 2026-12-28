"""Starfall • Redmoon. Model in metres with local +Z pointing at the bow."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from MarineKit import *

begin('Flotilla')
indigo, slate, ivory = '182b5004','32547104','f3e2b804'
ruby, flame, cyan = 'ab263c04','ff563537','2aeaff37'
def hull(coat, accent):
    # Flare the upper strakes, raise sheer at both ends and taper to a knife edge.
    stations = [(-6,.79,.6),(-4,.98,.29),(-1,1,0),(2,.92,.09),(4,.63,.42),(6,.24,1),(7,.012,1.68)]
    rows = []
    for z,w,rise in stations:
        rows.append([(x*w,y+rise*(.4 if y<0 else 1),z) for x,y in
                     [(.47,-1.65),(1.83,.03),(1.97,.31),(2.21,1.25),(2.24,1.44),(2.16,1.64)]])
    for d in [-1,1]:
        for i in range(1,len(rows)):
            a,b = [[V((x*d,y,z)) for x,y,z in row] for row in rows[i-1:i+1]]
            for k,c in enumerate([indigo,accent,coat,gold,accent]):
                face([a[k],b[k],b[k+1],a[k+1]][::d],c)
            beam(a[-1],b[-1],.084,gold)
            if i<5:
                beam(a[-1]+V((0,.59,0)),b[-1]+V((0,.59,0)),.046,brass)
                for p in [a[-1],b[-1]]:beam(p,p+V((0,.59,0)),.054,gold)
            for j in range(5):
                v=a[-1].lerp(b[-1],j/5)
                u=a[-1].lerp(b[-1],(j+1)/5)
                face([v,u,(0,u.y,u.z),(0,v.y,v.z)][::d],wood if j%2 else brown)
    for k in [0,-1]:
        row=rows[k]
        face(row+[(-x,y,z) for x,y,z in row[::-1]],coat)
    for i in [-1,1]:
        beam((i*1.28,2,-6.04),(i*.08,.22,-6.04),.1,gold)
    beam((0,2,5),(0,3.98,8.1),.12,gold)

def beacon(p,tone,scale=1):
    x,y,z=p
    for h,r,c in [(-.38,.31,gold),(0,.28,tone),(.38,.33,brass),(.5,.2,indigo)]:
        drum((x,y+h*scale,z),(.61 if h==0 else .15)*scale,r*scale,c,8)

def gun(x,y,z,tone):
    drum((x,y,z),.76,.52,indigo)
    drum((x,y+.3,z),.17,.57,gold)
    for a,b,r,c in [(-.4,1.73,.31,slate),(-.51,.22,.4,brass),(1.37,1.8,.39,gold),(1.81,1.83,.28,tone)]:
        beam((x,y+.68+a*.17,z+a),(x,y+.68+b*.17,z+b),r,c)

# Twin outriggers, crescent bow, launchers and twin waterjets.
hull(ivory,cyan)
for d in [-1,1]:
    for j in [-3,0,3]:
        beam((d*1,1.5,j),(d*3.16,1,j-.7),.24,brass)
    solid((d*3,.6,0),[(-.97,.2,3.5),(.22,.67,5.54),(.54,.56,5),(.71,.37,4.4)],indigo,16)
    beam((d*3,.88,-5.42),(d*3,1.41,4),.145,cyan)
    for z0,z1,r,c in [(-3,-5.71,.66,slate),(-5.37,-5.95,.73,gold),(-5.95,-5.99,.54,cyan)]:
        beam((d*2.78,1,z0),(d*2.78,1,z1),r,c,12)
    gun(d*1.02,2,2.31,cyan)
    # swept side fins
    for j in range(3):
        x=d*(2.61+.32*j)
        face([(x,1.3,1-j),(x+d*2.5,2.6,-3.4-j),(x,1.25,-2-j)],ivory if j%2==0 else teal)
        beam((x,1.3,1-j),(x+d*2.5,2.6,-3.4-j),.067,gold)
    beam((d*1.82,2.21,-4),(d*1.3,4.69,-4.47),.1,gold)
    beacon((d*1.36,4.21,-4.44),shine)
solid((0,1.6,-.73),[(0,1.27,2.23),(.91,1.2,1.96),(1.71,.91,1.21)],slate,8)
solid((0,2.57,-.73),[(0,1.24,2),(.72,1,1.44),(.84,.91,1.39)],teal,8)
solid((0,3.31,-.73),[(0,1.22,1.63),(.21,1.33,1.7),(.4,.6,.91)],ivory,8)
solid((0,2.15,-4.36),[(0,.61,.61),(.8,.86,.86),(2.52,.014,.014)],cyan,6)
for j in range(2):drum((0,2.25+.59*j,-4.36),.12,1,gold)
cut('tideCutter',0,0)

def sail(z,base,h,w,cloth,trim,light):
    tip=(0,base+h+.85,z)
    beam((0,1,z),tip,.12,brown)
    beacon(tip,light,.85)
    def pt(i,j):
        t=j/10
        return ((i/10-.5)*w*(1-.34*t),base+t*h,z+.82*sin(pi*t)+.105*(i-5))
    for j in range(10):
        if j%2==0:beam(pt(0,j),pt(10,j),.046,gold)
        for i in range(10):
            r=abs(i-4.5)+abs(j-4.5)
            c=trim if j in (0,9) or i in (0,9) or r==3 else light if r==1 else cloth
            face([pt(i,j),pt(i+1,j),pt(i+1,j+1),pt(i,j+1)],c)
    for i in [0,10]:
        beam(pt(i,10),tip,.047,gold)
        beam(pt(i,10),(1.72 if i else -1.72,1.8,z-1),.033,brown)
    for j in range(5):
        p=V(tip)+V((0,.03,-j*.69))
        face([p,p+V((0,-.71,0)),p+V((.2,-.9,-.72)),p+V((.12,-.13,-.72))],trim)
for n,coat,cloth,border,light in [(0,teal,'26a69d04',ivory,shine),(1,indigo,ruby,indigo,flame),(2,trim,'8a1b4004','f0ae5804',flame)]:
    hull(coat,border)
    box((0,2.34,-4.15),(3.12,1.72,2.75),coat)
    for j in range(5):box(((j-2)*.55,2.61,-5.56),(.37,.61,.09),light)
    for j in range(3):box((0,3.18+j*.18,-4.15),(4.43-j*.97,.22,3.5-j*.54),gold if j==0 else indigo)
    for d in [-1,1]:
        beacon((d*1.76,3.12,-5.59),light)
        for z in [-1,1,3]:
            if n:gun(d*1.1,2.06,z,light)
            else:
                box((d*.95,2.21,z),(1.55,1.21,1.55),sand)
                for shift in [-.54,.54]:box((d*.95+shift,2.21,z),(.14,1.3,1.69),brass)
        if n==2:
            beam((d*1.55,1,4),(d*3.6,5.5,6),.33,gold)
            beam((d*1.93,2,-5),(d*3.3,7,-7),.25,gold)
            beacon((d*3.3,7,-7),light,1.55)
    sail(-1.81,4,7.66 if n!=1 else 5,7.92,cloth,border,light)
    if n!=1:sail(3.31,3.45,5,5.47,cloth,border,light)
    cut(['tideTender','tideRaider','tideFlagship'][n],25*(n+1),0)
solid((0,0,0),[(-1,.51,.51),(.57,1.37,1.37),(.82,.77,.77)],teal,8)
drum((0,.71,0),.14,1.31,gold)
beam((0,.75,0),(0,4.44,0),.14,brass)
beacon((0,3.78,0),cyan,2)
cut('tideBuoy',107,0)
finish('Flotilla')
