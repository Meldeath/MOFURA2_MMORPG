"""Star beacon archipelago. Coordinates in metres, Y points up in game."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MarineKit import *

begin('Harbor')
stone='e3caaa34'
cream='fff2ce34'
roof='19617a35'
copper='ab592a36'
ink='20344c00'
jade='1c828800'
aqua='65ecff37'
flame='ff804937'

def ring(p,rad,thick,c,n=24,vertical=False):
    p=V(p)
    def arc(i):
        u=tau*i/n
        return p+V((rad*cos(u),rad*sin(u),0) if vertical else (rad*cos(u),0,rad*sin(u)))
    for j in range(n):
        beam(arc(j),arc(j+1),thick,c,6)

def radial(r,a,y):
    return V((r*sin(a),y,r*cos(a)))

def rail(y,r,n):
    for j in range(n):
        a=j*tau/n
        beam(radial(r,a,y),radial(r,a,y+.53),.038,brass)
        if j%3==0:drum(radial(r,a,y+.58),.14,.09,shine,8)
    for k in [.18,.49]:ring((0,y+k,0),r,.032,gold,n)

def gem(p,scale,c):
    r=scale
    solid(p,[(-.75*r,.04*r,.04*r),(-.075*r,.48*r,.48*r),(.14*r,.45*r,.45*r),(.77*r,.018*r,.018*r)],c,7)

# Forty-eight stone blocks, a turquoise drum and a sequence of illuminated portholes.
solid((0,0,0),[(-2,5.4,5.4),(.15,5.4,5.4),(.71,4.72,4.72),(1.34,4.36,4.36)],stone,24)
for row in range(2):
    for i in range(24):
        a=tau*(i+.5*(row%2))/24
        box(radial(5.11-.22*row,a,.21+.43*row),(1.26-.04*row,.39,.53),cream if (i+row)%4 else sand,Matrix.Rotation(a,3,'Y'))
for y,r,c in [(1,4.91,brass),(1.19,4.87,roof),(1.42,4.78,gold),(1.61,4.58,stone)]:
    drum((0,y,0),.19,r,c,24)
rail(1.72,4.43,36)
for i in range(12):
    a=i*tau/12
    drum(radial(3.49,a,1.81),.67,.29,brass,8)
    gem(radial(3.49,a,2.27),.51,shine)
cut('portBase',0,0)

for level,tile in enumerate(['18748535','23559135','ac3e3335','51368635']):
    solid((0,0,0),[(0,2.87,2.87),(.52,2.52,2.52),(3.29,2.21,2.21)],cream,16)
    for k in range(16):
        a=k*tau/16
        p=radial(2.38,a,1.46)
        rot=Matrix.Rotation(a,3,'Y')
        if k%2==0:
            box(p,(.78,1.66,.24),ink,rot)
            box(p+radial(.14,a,0),(.53,1.36,.088),shine,rot)
            for h in [-.54,-.06,.54]:box(p+radial(.19,a,h),(.62,.065,.065),brass,rot)
            box(p+radial(.19,a,0),(.043,1.46,.065),brass,rot)
        else:
            beam(radial(2.73,a,.21),radial(2.26,a,2.64),.145,copper)
            gem(radial(2.59,a,1.44),.35,aqua)
        beam(radial(3.44,a,2.7),radial(1.85,a,3.78),.062,brass)
    solid((0,0,0),[(2.47,2.66,2.66),(2.62,3.42,3.42),(2.74,3.41,3.41),(2.97,2.81,2.81),(3.78,1.97,1.97)],tile,16)
    for y,r in [(.15,2.88),(.42,2.69),(2.39,2.67),(2.68,3.42),(3.59,2.2)]:
        ring((0,y,0),r,.074,gold,16)
    cut('portFloor'+str(level),13+level*8,0)

# Observatory dome and brass armillary lantern.
for y,r,c in [(0,2.81,roof),(.2,3.13,brass),(.39,3,cream),(.56,2.89,teal)]:
    drum((0,y,0),.21,r,c,20)
rail(.61,2.76,24)
for i in range(8):
    a=i*pi/4
    beam(radial(1.89,a,.52),radial(1.74,a,3.93),.141,gold)
    drum(radial(1.89,a,.83),.48,.26,brass,8)
solid((0,0,0),[(3.76,2.48,2.48),(3.99,2.26,2.26),(5.21,1.46,1.46),(5.61,.63,.63),(7.09,.076,.076)],roof,16)
for k in range(12):
    a=k*pi/6
    beam(radial(2.49,a,3.79),radial(1.51,a,5.21),.055,brass)
for y,r in [(3.76,2.49),(3.99,2.27),(5.61,.64)]:ring((0,y,0),r,.089,gold,16)
gem((0,7.05,0),.56,shine)
cut('portCrown',46,0)

gem((0,0,0),1.64,aqua)
ring((0,0,0),1.17,.059,gold,32,True)
ring((0,0,0),1.43,.047,shine)
for j in range(8):
    a=j*pi/4
    gem(radial(1.42,a,0),.25,shine)
cut('portLens',50,6)

# Slalom posts pivot with the route. The collision zone spans their inner edges.
for y,r,c in [(-.28,.56,ink),(.03,.61,brass),(.18,.57,teal),(.37,.43,cream),(.56,.4,brass),(.84,.31,ink),(1.11,.28,gold)]:
    drum((0,y,0),.31,r,c)
solid((0,0,0),[(1,.235,.235),(2.9,.11,.11),(3.37,.065,.065)],teal,8)
for y in [1.37,1.51,2.71,2.82,3.22]:drum((0,y,0),.08,.224 if y<2 else .147,gold)
gem((0,3.6,0),.54,shine)
for k in range(11):
    def pennant(j,y):
        u=j/11
        return (.11+u*1.41,3.08-y*(1-u)*.88-.16*u,.15*sin(5*u))
    face([pennant(k,0),pennant(k,1),pennant(k+1,1),pennant(k+1,0)],shine if k==3 else red)
cut('portFlag',7,8)

# Gabled quay stalls with scalloped awnings, cargo and two lamps.
for k in range(17):
    box(((k-8)*.38,.24,0),(.369,.41,4.17),wood if k%2 else brown)
for side in [-1,1]:
    for s in [-1,1]:
        x=side*2.52
        z=s*1.39
        drum((x,1.11,z),3.18,.13,brown,8)
        drum((x,2.21,z),.11,.18,brass)
        drum((x,.37,z),.18,.21,brass)
    for k in range(14):
        x=(k-6.5)*.467
        def panel(dx,f):
            return (x+dx,3.93-1.04*f-.44*sin(2.96*f)+.06*abs(x),f*2.19*side)
        for n in range(8):
            lo,hi=n/8,(n+1)/8
            face([panel(-.234,lo),panel(.234,lo),panel(.234,hi),panel(-.234,hi)],jade if k%2 else silk)
        box((x,2.73+abs(x)*.06,2.19*side),(.468,.31,.065),teal if k%2 else sand)
    beam((-3.38,2.89,side*2.2),(3.38,2.89,side*2.2),.069,brass)
    for s in [-1,1]:
        p=(2.16*s,2.21,side*1.93)
        drum(p,.55,.237,shine,8)
        for h in [-.29,.29]:drum((p[0],p[1]+h,p[2]),.08,.26,gold)
    for j in range(3):
        p=(side*(1.21+.39*(j%2)),.91,1.1-j*.94)
        box(p,(.94,.92,.87),brown)
        for v in [-.32,.32]:box((p[0]+v,p[1],p[2]),(.095,.97,.89),brass)
beam((-3.48,4.06,0),(3.48,4.06,0),.077,gold)
cut('portMarket',13,10)
finish('Harbor')
