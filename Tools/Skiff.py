"""The firefly skiff. Metres, local +Z points at the bow."""
import math
shell=[color(s,4) for s in ['3b212b','633137','163458','125271','198182','135070']]
gold=color('ffbd55',6); bronze=color('a55a30',6); cream=color('ffe7a2',6)
gem=color('49ffed',7); amber=color('ffba4d',7); rose=color('ff6f7b',7)
teak=color('bb6332',4); oak=color('f1a855',4); ox=color('4e2830',4)
def arc(points,r,c,N=6):
    for a,b in zip(points,points[1:]): beam(a,b,r,c,N=N)
def ellipse(p,rx,ry,r,c):
    arc([V(p)+V((rx*cos(a*tau/24),ry*sin(a*tau/24),0)) for a in range(25)],r,c)
def beacon(x,y,z,k):
    p=V((x,y,z))
    cyl(p+V((0,-.125*k,0)),.105*k,.085*k,bronze,8,.145*k)
    lathe(p,[(-.11*k,.084*k,.084*k),(.016*k,.122*k,.122*k),(.155*k,.04*k,.04*k)],amber,8)
    for j in range(4):
        d=V((cos(j*pi/2),0,sin(j*pi/2)))*k
        arc([p+d*.1+V((0,-.104*k,0)),p+d*.137+V((0,.016*k,0)),p+d*.06+V((0,.147*k,0))],.009*k,gold)
    cyl(p+V((0,.17*k,0)),.131*k,.089*k,gold,8,.036*k)
    orb(p+V((0,.227*k,0)),(.031*k,.059*k,.031*k),gem,6,4)
def rib(t,s,d=0,y=0):
    return V((s*(.701*(1-abs(t)**2.45)**.73+.021-d),.421+.227*t**4+.139*t**5+y,t*1.837))
N=28
for s in (-1,1):
    lines=[[rib(2*j/N-1,s,d*(1-abs(2*j/N-1)**2),y) for j in range(N+1)]
           for d,y in ((.51,-.75),(.285,-.603),(.145,-.404),(.064,-.295),(.028,-.174),(.009,-.066),(0,0),(.087,0),(.213,-.452))]
    for k,(a,b) in enumerate(zip(lines,lines[1:])):
        for j in range(N):
            quad=[a[j],a[j+1],b[j+1],b[j]]
            poly(quad if s>0 else quad[::-1],tint((shell+[teak,ox])[k],1+.05*cos(j)))
    for k,r,c in ((2,.023,bronze),(3,.017,gold),(5,.015,cream),(6,.041,gold),(7,.019,bronze)):
        arc(lines[k],r,c)
    for j in range(3,N-2,2):
        t=2*j/N-1
        orb(rib(t,s,.031,-.173),(.033,.053,.047),gem,6,4)
        for direction in (-1,1):
            arc([rib(t+direction*u*.071,s,.028,-.173+.065*sin(u*pi/2)) for u in (0,.5,1)],.011,gold)
    for i in range(3):
        x=s*(.092+.18*i)
        box((x,.007,0),(.174,.052,2.56-i*.34),teak if i!=1 else oak)
for z,w in ((-.94,1.13),(.11,1.31),(.94,1.11)):
    for side in (-1,1):
        box((0,.251,z+.084*side),(w,.088,.162),oak)
        box((0,.291,z+.152*side),(w,.026,.022),bronze)
        box((side*w*.39,.12,z),(.084,.31,.244),ox)
    box((0,.306,z),(.625,.06,.304),color('cf4336',11))
    for s in (-1,1): box((s*.257,.338,z),(.021,.009,.304),gold)
for s in (-1,1):
    for j in range(6):
        t=.66+j*.055
        p=rib(t,s,.041)
        orb(p,(.047,.119+.04*j,.083),gold,8,4,X(.57))
    p=rib(-.71,s,.047)
    cyl(p,.041,.43,bronze,8)
    beacon(p.x,p.y+.305,p.z,.82)
arc([(0,-.14,1.74),(0,.52,1.852),(0,.866,2.026),(0,1.04,2.018),(0,1.12,1.897),(0,1.1,1.767)],.065,gold)
beacon(0,.84,1.768,.86)
for z,w,h in ((-1.454,.847,.34),(-1.594,.638,.372),(-1.737,.364,.401)):
    box((0,h,z),(w,.117,.144),teak,X(.2))
ellipse((0,.435,-1.742),.231,.226,.035,bronze)
ellipse((0,.435,-1.753),.229,.225,.015,cream)
for j in range(8):
    a=j*pi/4
    orb((.113*cos(a),.435+.113*sin(a),-1.761),(.117 if j%2==0 else .072,.041,.043),gold,6,3,Z(a))
orb((0,.435,-1.809),(.056,.069,.042),gem,8,4)
beam((-.989,.238,-.71),(.989,.238,-.71),.069,bronze,N=12)
save('firefly')
# Two independently spun paddle wheels. The axle lies on local X.
for s in (-1,1):
    for j in range(16):
        a=j*pi/8
        def radial(t,r,x):return V((x,r*cos(t),r*sin(t)))
        beam(radial(a,.345,.101*s),radial(a+pi/8,.345,.101*s),.031,gold,N=6)
        if j%2==0:
            beam(radial(a,0,.101*s),radial(a,.345,.101*s),.027,bronze)
            if s==1:
                box(radial(a,.361,0),(.273,.119,.043),teak,X(a))
                box(radial(a,.414,0),(.283,.026,.049),gold,X(a))
    orb((.116*s,0,0),(.065,.104,.104),gold)
    orb((.169*s,0,0),(.041,.059,.059),gem)
save('waterwheelSkiff')
# Water flowers with folded paper petals, a suspended star and two fine rings.
for layer in range(2):
    for j in range(8):
        a=j*pi/4+layer*pi/8
        def petal(x,y,z): return Y(a)@V((x,y,z))
        end=petal(0,.215+.23*layer,.669-.245*layer)
        mid=petal(0,.114+.118*layer,.403-.149*layer)
        for s in (-1,1):
            p=petal(.155*s,.179+.092*layer,.353-.117*layer)
            poly([(0,.051,0),p,mid],rose if not layer else amber)
            poly([mid,p,end],color('ffb392',7) if not layer else color('fff7b3',7))
            beam(p,end,.009,cream,N=4)
lathe((0,0,0),[(-.117,.151,.151),(.056,.284,.284),(.091,.251,.251)],gold,12)
ellipse((0,.764,0),.294,.294,.014,gold)
for j in range(4):
    a=j*pi/2
    orb((.292*cos(a),.764+.292*sin(a),0),(.091,.033,.044),amber,6,4,Z(a))
lathe((0,.764,0),[(-.25,.001,.001),(-.023,.131,.131),(.028,.131,.131),(.25,.001,.001)],gem,6)
save('starLotus')
