"""The eclipse court. Floor, pointed arcade, rotating solar crown and breakable prisms."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MarineKit import *

begin("Sanctum")
basalt='25203900'
slate='433e5a00'
violet='5a456600'
rim='ad765006'
cream='e5ae6906'
obsidian='16162d00'
magenta='f132ac37'
fire='ff672637'
haze='9e80ff37'

def polar(a,r,y=0):
    return (r*sin(a),y,r*cos(a))

def band(r,w,y,c,n=96):
    for j in range(n):
        a,b=j*tau/n,(j+1)*tau/n
        face([polar(a,r,y),polar(b,r,y),polar(b,r+w,y),polar(a,r+w,y)],c)
def star(r,length,width,y,n,c):
    for j in range(n):
        a=j*tau/n
        face([polar(a,r+length,y),polar(a+width,r,y),polar(a,r-.35*length,y),polar(a-width,r,y)],c)

# Flat inlay aligned with the encounter radius.
drum((0,-.2,0),.36,17.2,obsidian,128)
drum((0,-.039,0),.142,12.98,basalt,128)
band(13.45,.07,.001,rim)
band(14.81,.1,.001,rim)
for j in range(64):
    a=j*tau/64
    beam(polar(a,13.04,.003),polar(a,14.84,.003),.024,rim,5)
    drum(polar(a+.049,14.2,.008),.026,.14,cream,4)
for k in range(32):
    a,b=k*tau/32+.003,(k+1)*tau/32-.003
    for j,(r,s) in enumerate([(1.82,4.74),(4.88,8.98),(9.1,11.66),(11.82,12.62)]):
        face([polar(a,r,.039),polar(b,r,.039),polar(b,s,.039),polar(a,s,.039)],slate if (k+j)%2 else '39314f00')
for r,width in [(1.63,.12),(4.77,.06),(9,.045),(11.71,.08),(12.53,.12)]:
    band(r,width,.05,rim)
band(12.64,.06,.051,haze)
star(4.84,3.89,.044,.055,8,rim)
star(4.84,3.4,.026,.06,8,basalt)
star(11.7,.65,.031,.057,32,cream)
for k in range(64):
    a=k*tau/64
    beam(polar(a,9.04,.052),polar(a,9.72 if k%4==0 else 9.3,.052),.015,cream,5)
cut('sanFloor',0,0)

# One bay of a 16-sided ambulatory. Two heights of finials, stepped jambs.
box((0,2.24,.75),(6.46,5.95,.9),basalt)
box((0,4.76,.66),(6.56,.29,1.16),rim)
for x in (-2.97,2.97):
    for y,s,h,c in [(0,.66,2.6,obsidian),(1.38,.79,.22,rim),(1.7,.68,.4,slate),(4.45,.49,5.1,slate),
                    (6.43,.61,.22,cream),(6.83,.7,.48,basalt),(7.31,.78,.36,rim),(7.81,.49,.71,slate)]:
        drum((x,y,0),h,s,c,8)
    beam((x,1.9,-.49),(x,6.4,-.49),.055,haze)
    solid((x,8,0),[(0,.49,.49),(.54,.34,.34),(2.5,.014,.014)],cream,6)
for side in (-1,1):
    for k in range(8):
        def arch(u):
            return (side*2.89*cos(u*pi*.5),6.45+2.94*sin(u*pi*.5)+.72*u**4,0)
        p,q=arch(k/8),arch((k+1)/8)
        beam(p,q,.37,slate)
        beam(V(p)+V((0,0,-.34)),V(q)+V((0,0,-.34)),.06,cream)
    beam((side*2.2,.12,-.37),(side*2.2,4.55,-.37),.079,rim)
    box((side*1.3,2.65,.19),(.81,3.5,.27),violet)
    box((side*1.3,2.65,-.05),(.104,2.7,.16),haze)
solid((0,6,0),[(-1,0,0),(0,.45,.42),(.55,.27,.26),(1.77,0,0)],haze,6)
beam((0,7.74,0),(0,10,0),.04,cream)
cut('sanArc',20,0)

# Crown, drawn in the vertical plane by the client.
for r,w,c in [(2.39,.17,fire),(2.6,.045,shine),(2.91,.18,rim),(3.5,.075,cream)]:
    for j in range(72):beam(polar(j*tau/72,r),polar((j+1)*tau/72,r),w,c,6)
for j in range(24):
    a=j*tau/24
    beam(polar(a,2.83),polar(a,4.27 if j%3 else 5.24),.067,cream)
    for side in [-1,1]:beam(polar(a+.074*side,3.16),polar(a,3.85),.045,shine)
drum((0,0,0),.3,2.36,obsidian,72)
cut("sanSun",25,8)
for y,w,h,c in [(.21,1.05,.36,slate),(.42,1.1,.1,cream),(.55,.93,.14,basalt),(.65,.69,.09,magenta)]:
    drum((0,y,0),h,w,c,8)
for j in range(5):
    a=tau*j/5
    beam(polar(a,.81,.47),polar(a,1.05,1.46),.093,cream)
cut("sanBase",31,0)
solid((0,0,0),[(-1.2,.02,.02),(-.08,.65,.65),(.61,.51,.51),(1.62,.01,.01)],magenta,5)
for j in range(5):
    a=tau*j/5
    beam((0,-1.2,0),polar(a,.65,-.08),.054,rim)
    beam(polar(a,.65,-.08),polar(a,.51,.61),.069,cream)
    beam(polar(a,.51,.61),(0,1.62,0),.039,cream)
cut('sanPrism',34,0)
finish("Sanctum")
