"""Model the salvage bay in Blender. Coordinates are (east, up, north) until export."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MarineKit import *

begin('Moonbay')
# Copper-strapped sea chest on a small raft. The lid is planked along its curved top.
for k in range(6):
    x=(k-2.5)*.305
    box((x,.055,0),(.29,.2,1.48),brown if k%2 else wood)
for z in (-.52,.52):
    beam((-.99,.04,z),(.99,.04,z),.135,wood)
for k in range(4):
    box((0,.24+k*.142,0),(1.47,.135,.99),teal if k%2 else '16475500')
for h in (.2,.74,.83):
    box((0,h,0),(1.54,.07,1.06),gold if h>.7 else brass)
for side in (-1,1):
    for z in (-.49,.49):
        box((.714*side,.5,z),(.094,.53,.095),gold)
    box((side*.792,.51,0),(.08,.185,.4),iron)
for j in range(14):
    a,b=j*pi/14,(j+1)*pi/14
    def lid(x,t,r):
        return (x,.83+r*.79*sin(t),r*cos(t))
    for x,x2,r,c in [(-.74,.74,.495,teal if j%2 else '28777700')]+[(x-.049,x+.049,.529,gold) for x in (-.697,-.39,0,.39,.697)]:
        face([lid(x,a,r),lid(x,b,r),lid(x2,b,r),lid(x2,a,r)],c)
    for side in (1,-1):
        face([(.741*side,.83,0),lid(.741*side,a,.5),lid(.741*side,b,.5)],brass)
for x in (-.39,0,.39):
    box((x,.48,0),(.085,.53,1.04),brass)
    for y in (.31,.56):
        beam((x,y,-.51),(x,y,-.55),.031,shine)
for z in [-1,1]:
    for r,d,c in [(.404,.55,gold),(.315,.59,iron),(.187,.63,jade)]:
        box((0,.706,z*d),(r,r,.074),c,Matrix.Rotation(pi/4,3,'Z'))
cut('bayCoffer',0,-6)

# The entry to the submerged vault is marked by floating lanterns.
for y,h,r,c in [(.06,.23,.53,dark),(.185,.07,.54,gold),(.31,.21,.39,teal),(.44,.067,.42,gold),
                (.54,.14,.27,iron),(.87,.59,.235,shine),(1.18,.077,.33,gold),(1.5,.21,.048,brass)]:
    drum((0,y,0),h,r,c,8)
for i in range(4):
    x,z=.24*cos(i*pi*.5),.24*sin(i*pi*.5)
    beam((x,.57,z),(x,1.17,z),.026,brass)
solid((0,1.22,0),[(0,.415,.415),(.06,.39,.39),(.26,.077,.077)],teal,8)
solid((0,1.6,0),[(-.12,.01,.01),(0,.09,.09),(.153,.01,.01)],jade,6)
cut('bayLamp',3,-6)

# Wreck with a split prow, strakes, square ports, brass rub rails and two wind-blown sails.
def hull(t,h,s):
    w=(.17+2.23*(1-abs(t)**2.45))*(.78+.22*h)
    return (s*w,h*2.8+.96*t*t-.21*t,t*7.4)
for side in [-1,1]:
    for j in range(22):
        a,b=j/11-1,(j+1)/11-1
        p,q=hull(a,1,side),hull(b,1,side)
        face([p,q,(0,q[1],q[2]),(0,p[1],p[2])],sand if j%3 else wood)
        beam(p,q,.094,gold)
        for k in range(9):
            y=k/9
            if j in [15,16,17] and side==1 and k>=5:continue
            if j in [4,6,8,10,12,14] and k==6:
                c=dark
            else:
                c=[dark,brown,wood,brown,brass,teal,brown,teal,wood][k]
            face([hull(a,y,side),hull(a,y+.109,side),hull(b,y+.109,side),hull(b,y,side)],c)
        if j%2==0:
            beam(hull(a,.32,side),p,.088,brown)
            beam(p,V(p)+V((0,.56,0)),.053,brass)
        if j%2==1 and j!=15:
            beam(V(hull(a-1/11,1,side))+V((0,.56,0)),V(q)+V((0,.56,0)),.045,wood)
for z,y,w in [(-1,11.9,4.6),(3.92,8.55,2.87)]:
    beam((0,1,z),(0,y,z),.145,brown)
    for k in range(7):
        drum((0,y-k*1.14,z),.097,.178,gold)
    for s in (-1,1):
        beam((0,y-.22,z),hull(-.63,.95,s),.033,dark)
        beam((0,y-.22,z),hull(.61,.95,s),.033,dark)
        beam((0,y-1,z),(s*w,y-.69,z),.1,wood)
        beam((s*w,y-.69,z),hull(.11,1,s),.027,brown)
    for j in range(24):
        l,r=j/12-1,(j+1)/12-1
        tear=rng.uniform(.04,.32) if j%3==2 else 0
        def cloth(u,v):
            return (w*u*(.97-.15*v),y-1.08+u*u*.31-v*w*(1.14-.18*u*u),
                    z+.18+.83*sin(v*2.65)*(1-.46*u*u)+.18*v*sin(7*u))
        for k in range(9):
            t=k/9
            end=(k+1)/9
            if k==8:end-=tear
            if (k>6 and j==4) or (k==8 and j in (8,15,20)):continue
            c=red if j<2 or j>21 or k in (0,8) else silk
            if abs(j-11.5)*.55+abs(k-4)<3.6:c=teal
            if abs(j-11.5)*.55+abs(k-4)<2:c=gold
            if abs(j-11.5)<1.2 and k==4:c=jade
            face([cloth(l,t),cloth(r,t),cloth(r,end),cloth(l,end)],c)
    for i in range(8):
        def flag(a,v):
            return (a*2.76,y-.15-.32*a-v*(1-a)*.85,z+.2*sin(a*7))
        face([flag(i/8,0),flag(i/8,1),flag((i+1)/8,1),flag((i+1)/8,0)],red)
beam((0,2.78,5),(0,4.9,10.2),.144,brass)
beam((0,4.9,10.2),(0,8.48,3.92),.028,dark)
for k in range(4):
    box((0,3.24+k*.27,-4.68),(3.04,.28,2.12),wood if k%2 else brown)
for x in (-1.08,-.54,0,.54,1.08):
    box((x,3.88,-5.77),(.396,.39,.09),shine)
box((0,4.34,-4.67),(3.32,.19,2.31),teal)
cut('bayWreck',0,0)

# Prismatic rocks and forked red coral.
for k in range(13):
    x,z=rng.uniform(-2,2),rng.uniform(-1.6,1.6)
    h=rng.uniform(.6,3.84)
    r=rng.uniform(.62,1.53)
    solid((x,-.47,z),[(0,r,r),(.58*h,r*.8,r*.72),(h,r*.41,r*.51)],rng.choice(['22395239','2d416139','4c466739']),6,Matrix.Rotation(x*.23,3,'Z'))
for j in range(9):
    base=V((rng.uniform(-2,2),.04,-1.57+rng.uniform(-.72,.42)))
    for k in range(3):
        d=V((rng.uniform(-.39,.39),rng.uniform(.41,.78),rng.uniform(-.18,.18)))
        b=base+d
        branch=b+V((.46 if k%2 else -.45,.22,0))
        tip=branch+V((0,.41,.03))
        for a,q,r,c in [(base,b,.091,red),(b,branch,.062,'fe675300'),(branch,tip,.05,'ff986200')]:
            beam(a,q,r,c,6)
        drum(tip,.12,.052,shine,6)
        base=b
cut('bayCoral',6,-6)
finish('Moonbay')
