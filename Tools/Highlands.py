"""Landmarks and vegetation for the Wind Range, game Y up."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MarineKit import *
begin("Highlands")
chalk,slate,sun,bronze,aqua,roof='f2e7d001','43517204','ffc86706','b26e3906','6fffee37','22708304'
chalk='f2e7d004'
def pipe(p,levels,c,n=8):solid(p,[(a,b,b) for a,b in levels],c,n)
def ring(r,y,w,c,count=36,start=0,end=tau):
    def pt(a):return (r*cos(a),y+r*sin(a),0)
    for i in range(count):
        beam(pt(start+(end-start)*i/count),pt(start+(end-start)*(i+1)/count),w,c,5)
def polar(r,a,h):return (r*cos(a),h,r*sin(a))
# Peripheral leaf masses keep silhouettes varied from high viewing angles.
pipe((0,0,0),[(-.5,.39),(2.2,.23),(5.6,.06)],brown,6)
for k in range(6):
    q=polar(1.67 if k<5 else .2,k*2.4,3.8+.49*k)
    if k<5:beam((0,1.72+k*.36,0),q,.104,brown,4)
    r=rng.uniform(1.86,2.41)
    pipe(q,[(-1.16,.43*r),(-.62,.99*r),(.48,.92*r),(1.54,.23*r)],['b7d1a402','cfdfa702','dcf4c402','e5f8b702','f4ffda02','ffffdf02'][k],6)
cut('windTree',0,0)
pipe((0,0,0),[(-.4,.24),(8,.09)],brown,5)
for k in range(4):
    r=2.28-.35*k
    pipe((0,0,0),[(1.46+k*1.63,r*.35),(1.7+k*1.63,r),(5.98+k*1.47,.047)],['729f9902','9abee102','bededd02','e5fdf902'][k],7)
cut('windFir',10,0)
pipe((0,0,0),[(-.6,.89),(.26,1.13),(.85,.62),(1,.24)],'b9bac000',6)
cut('windStone',18,0)
pipe((0,0,0),[(-2,.95),(.5,1),(1.52,.84),(2,.6)],'afadbb00',7)
for k in range(4):
    pipe(polar(.88,k*1.76,0),[(-1,.49),(1.13+k*.16,.34),(1.27+k*.16,.22)],'999eb100',5)
cut('windCliff',23,0)
# Tapered shrine crowned by an open brass armillary.
pipe((0,0,0),[(-3,4),(1,4),(2,3.12),(4,2.5),(12,1.25),(16,2.7),(17,2.72)],chalk,10)
for y,r in [(1,4.12),(3,2.85),(4,2.58),(12.42,1.71),(16.9,2.91)]:
    drum((0,y,0),.42,r,sun,10)
for k in range(5):
    a=k*tau/5
    beam(polar(2.69,a,3),polar(1.41,a,12),.27,slate,5)
    beam(polar(1.53,a,12),polar(3.22,a,18.9),.16,sun,5)
ring(3.47,20.65,.35,bronze)
ring(3.18,20.65,.088,aqua)
pipe((0,20.65,0),[(-2.74,0),(0,1.24),(2.74,0)],aqua,6)
cut('windTower',38,0)
# A district of spired halls with broad eaves and gold finials.
pipe((0,0,0),[(-5,5),(1,5),(2,4.12),(11,4.12),(14,2.53),(21,2.53)],chalk,8)
for y,r in [(1,5.15),(11,5.71),(16,3.96),(21,3.88)]:
    pipe((0,y,0),[(0,r),(.53,r*.95),(3,r*.38)],roof,8)
    drum((0,y,0),.19,r*1.04,sun,8)
for i in range(8):
    a=i*tau/8
    beam(polar(4.12,a,2),polar(4.12,a,11),.25,slate,5)
    beam(polar(3.82,a+.3927,5),polar(3.82,a+.3927,9.4),.45,roof,4)
pipe((0,0,0),[(22,1.82),(28,.34),(32,.02)],sun,8)
cut('windSpire',55,0)
# A freestanding pass and partial vaults. Width 17 m.
for sign in [-1,1]:
    p=sign*9
    for y,r,h,c in [(-3,2,9,slate),(2,2,1,sun),(7,1.53,10,chalk),(12,2,1,sun)]:
        box((p,y,0),(r*2,h,3.6),c)
    beam((p,4,-1.84),(p,11,-1.84),.27,roof)
for r,w,c in [(9,1.92,chalk),(7.2,.38,bronze),(10.73,.32,sun)]:ring(r,12,w,c,16,0,pi)
pipe((0,21,0),[(-3,0),(0,1.58),(5,0)],sun,5)
cut('windArc',85,0)
for i in range(4):
    x=i*4
    box((x,-1,0),(3.95,6,3.43),slate)
    box((x,2,0),(4,.31,3.5),bronze)
    if i!=2:
        pipe((x,2,0),[(0,1.45),(.7,1),(7-i,.88),(7.5-i,1.18)],chalk)
        drum((x,9.37-i,0),.3,1.28,bronze)
beam((0,10,0),(5,8.74,0),.85,chalk,6)
cut('windRuin',108,0)
# Broken celestial wheel, orbiting golden vanes.
for i in range(6):
    a=i*tau/6
    ring(10,0,.66,chalk,9,a+.04,a+.99)
    ring(10.58,0,.17,sun,9,a+.076,a+.95)
    ring(9.38,0,.105,aqua,9,a+.05,a+.98)
    for k in range(3):
        q=a+.52+k*.12
        beam((10*cos(q),10*sin(q),0),((14-k)*cos(q),(14-k)*sin(q),0),.39-.073*k,sun,5)
ring(7.81,0,.12,bronze,48)
cut('windWheel',142,0)
box((0,.64,0),(1.72,1.18,1.22),brown)
for y in [.19,.87,1.28]: box((0,y,0),(1.8,.12,1.28),sun)
for x in [-.73,.73]:box((x,.73,0),(.14,1.21,1.33),bronze)
box((0,.82,-.72),(.37,.34,.13),aqua)
cut('windCache',167,0)
finish("Highlands")
