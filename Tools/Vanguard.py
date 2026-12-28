"""Mechanical batteries, tidal engine and crucible for the Inner Sea."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MarineKit import *
begin('Vanguard')
brass,coral,copper='ffc16a06','bc354504','b6593006'
blue,light,plum='17345504','3b678104','43264504'
ice,ember,sun='33f7f937','ff493137','ffb84137'
def radial(r,a,y):return (r*sin(a),y,r*cos(a))
def cylinder(p,levels,col,n=12):
    solid(p,[(y,r,r) for y,r in levels],col,n)
def annulus(r,s,y,c,start=0,end=tau,n=96):
    for j in range(n):
        a=start+(end-start)*j/n;b=start+(end-start)*(j+1)/n
        face([radial(r,a,y),radial(s,a,y),radial(s,b,y),radial(r,b,y)],c)
# Deck with alternating stone pavers and a coloured outer gauge.
for j,(tint,hue) in enumerate([(plum,ember),(blue,ice),('33284504',sun)]):
    drum((0,-.52,0),1.06,26.8,blue,96)
    for k in range(32):
        a=tau*k/32;b=tau*(k+1)/32
        for r,s in [(0,5),(5,14),(14,24.6)]:
            annulus(r+.035,s-.035,.035,tint if k%2 else '353b5704',a+.002,b-.002,3)
        annulus(25,25.9,.044,hue,a+.008,b-.008,3)
        for side in [-1,1]:
            face([radial(18.7,a,.063),radial(23.6,a+side*.048,.063),radial(22,a,.063)],brass if side>0 else copper)
    for r in [5,14,24.7,26.5]:annulus(r-.075,r+.075,.065,brass)
    cut('fortDeck'+str(j),j*60,0)
# Buttressed outer lanterns
cylinder((0,0,0),[(-14,2.8),(1,2.8),(2,2.1),(10,1.27),(11,2.75),(12,2.4)],blue,8)
for h,r in [(1,2.86),(2,2.24),(10,1.72),(11,2.83),(12,2.41)]:drum((0,h,0),.27,r,brass,8)
for k in range(8):
    a=tau*k/8
    beam(radial(2.19,a,2),radial(1.39,a,10),.18,copper,5)
    beam(radial(2.1,a,12),radial(1.47,a,15.6),.155,brass,5)
cylinder((0,0,0),[(12,1.4),(14.4,1.2),(16,0)],sun,8)
cylinder((0,0,0),[(15.2,2.11),(16,2.25),(18,.09)],coral,8)
cut('fortPier',160,0)
# Twin mortars with flared muzzles, spring coils and recoil plates
cylinder((0,0,0),[(-1,3.1),(.43,3.1),(.78,2.66),(1.9,2.5),(2.3,1.96)],blue,12)
for h,r in [(.34,3.2),(.9,2.78),(1.76,2.6),(2.24,2.08)]:drum((0,h,0),.21,r,brass)
for s in [-1,1]:
    box((s*1.71,2.59,0),(.5,2.5,2.96),coral)
    d=V((0,.50,1)).normalized()
    base=V((s*.84,3.26,-1.02))
    def at(k):return base+d*k
    beam(at(-.37),at(4.79),.67,blue,12)
    for k in range(5):beam(at(k*.44),at(k*.44+.16),.78,copper,12)
    beam(at(3.4),at(4.7),.81,brass,12)
    beam(at(4.63),at(4.84),.88,coral,12)
    beam(at(4.85),at(4.87),.68,plum,12)
    beam(at(4.87),at(4.89),.47,ember,12)
    beam((s*1.96,3.2,0),(s*2.38,3.2,0),.87,brass,10)
    beam((s*2.37,3.2,0),(s*2.52,3.2,0),.61,ember,10)
cut('fortGun',173,0)
# Paddle wheel in XY, turning around the local Z axis.
def wheel(r,a,z=0):return (r*sin(a),r*cos(a),z)
for k in range(16):
    a=tau*k/16;b=tau*(k+1)/16
    for z in [-1,1]:
        beam(wheel(6,a,z),wheel(6,b,z),.38,brass,8)
        beam(wheel(5.54,a,z),wheel(5.54,b,z),.13,ice,6)
        beam(wheel(1,a,z),wheel(6.8,a,z),.245,blue,8)
    for z in [-1.4,1.4]:
        beam(wheel(6.75,a,z),wheel(6.75,b,z),.33,copper,6)
    for s in [-1,1]:
        face([wheel(5.86,a,-1.35),wheel(6.82,a,-1.35),wheel(6.82,a,1.35),wheel(5.86,a,1.35)],light)
    beam(wheel(6.57,a,-1.61),wheel(6.57,a,1.61),.19,ice,6)
beam((0,0,-1.66),(0,0,1.66),2.1,blue,16)
beam((0,0,-1.82),(0,0,-1.62),1.75,brass,16)
beam((0,0,-2.06),(0,0,-1.86),1.52,ice,16)
cut('fortWheel',186,0)
# Paired aqueduct towers
for s in [-1,1]:
    for x,y in [(10,16),(16,10)]:
        box((x*s,y*.5,0),(3.82,y,4.37),blue)
        for h in [1,y-1,y]:box((x*s,h,0),(4.36,.5,4.96),brass)
        box((x*s,y*.5,-2.22),(.61,y-.71,.21),ice)
        cylinder((x*s,y,0),[(.26,3),(.67,2.92),(4.34,0)],light,8)
    beam((10*s,10,1),(16*s,8,1),.66,brass,8)
box((0,17,0),(20,1.12,4.53),blue)
box((0,17.73,0),(21,.36,4.78),brass)
cut('fortDam',221,0)
# Crucible and animated sentinel mines
cylinder((0,0,0),[(-1,2.4),(.7,2.4),(1.7,1.75),(3.5,2.9),(4,3)],coral,10)
for h,r in [(.7,2.54),(1.56,1.93),(3.47,3),(4.04,3.15)]:drum((0,h,0),.24,r,brass,10)
drum((0,4.22,0),.2,2.84,ember,10)
for k in range(10):
    a=tau*k/10
    beam(radial(1.86,a,1.4),radial(3.1,a,4.88),.23,blue,6)
cut('fortForge',250,0)
cylinder((0,0,0),[(-1.39,.02),(-.67,1),(.67,1),(1.39,.02)],plum,8)
drum((0,0,0),.73,1.05,ember,8)
for k in range(8):
    a=tau*k/8
    beam(radial(.88,a,0),radial(1.75,a,.57),.15,brass,5)
    beam(radial(1.75,a,.57),radial(1.89,a,.17),.094,sun,5)
cut('fortMine',259,0)
# The seawall follows the rock shelf. Wide gates at cardinal points stay clear of the landing.
for n,(tint,hue) in enumerate([(plum,ember),(blue,ice),('34253804',sun)]):
    for i in range(8):
        a=(i+.5)*tau/8
        for k in [-1,1]:
            start=a+k*.08;end=a+k*.278
            for radius,height,thick,c in [(34.8,-5.7,4.92,tint),(35.1,-.8,.46,brass),(35,-3.2,.28,copper),(35,-4,.18,hue)]:
                beam(radial(radius,start,height),radial(radius,end,height),thick,c,8)
            for j in range(3):
                f=start+(end-start)*j/2
                cylinder(radial(38.3,f,0),[(-20,1.36),(-3,1.36),(-2.1,1.02),(-.24,1.02)],tint,8)
                drum(radial(38.3,f,-1.91),.43,1.36,brass,8)
                drum(radial(38.3,f,-.68),.28,1.11,hue,8)
        for k in range(5):
            f=a+(k-2)*.09
            cylinder(radial(36.4,f,0),[(-8,.89),(.38,.89),(.68,.74),(1.38,.74),(1.49,.86)],tint,6)
            drum(radial(36.4,f,1.53),.13,.92,brass,6)
    cut('fortWall'+str(n),90*n,100)
# A twin flue exhausts the forge, above a bank of stepped copper cooling fins.
for x in (-3.2,3.2):
    cylinder((x,0,0),[(-18,3),(1,3),(3,2.22),(20,1.6),(22,2.15),(23,2.15)],plum,10)
    for k in range(6):
        drum((x,k*2.72+4,0),.46,2.32-k*.084,copper,10)
        drum((x,k*2.72+4.3,0),.21,2.28-k*.084,ember,10)
    drum((x,23.18,0),.33,2.4,brass,10)
    drum((x,23.4,0),.23,1.94,ember,10)
cut('fortFlue',256,94)
finish('Vanguard')
