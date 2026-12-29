"""Architecture of the Wind Range. Run with Blender in background mode."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from MarineKit import *

begin("Gales")
# The final byte selects the Starfall surface. 68-6b are the four Wind Range materials.
slate,ash,limestone,pearl="37445b04","6b768704","a4b1bd04","eee1c504"
blue,deep,black="23456704","182e4604","101f3304"
brass,gold,trim="9b634706","d8a96206","f2d18b04"
red,rose,timber="753d4104","a1524604","46263504"
jade,celadon,patina="26788104","68a6a404","29505a04"
amber,light,bluefire="f8964007","ffce7d07","6fd9e907"
paper="e3ac696a"
shadePaper="ad79506a"
roofs=[("18506904","24678004","39778a04"),("23456b04","29567c04","43739904"),("22595704","2e766c04","4d8a7c04")]
roofs=[tuple(col[:6]+"6b" for col in row) for row in roofs]
def pipe(x,z,levels,col,n=8,phi=0):
    solid((x,0,z),[(h,r,r) for h,r in levels],col,n,phi=phi)
def rod(a,b,w,c):
    beam(a,b,w,c,4)
def axis(i):
    a=pi*i/2
    return V((cos(a),0,-sin(a))),V((sin(a),0,cos(a)))
def wall(i,u,h,z,w,height,d,col):
    t,n=axis(i)
    box(t*u+n*z+V((0,h,0)),(w,height,d),col,Matrix.Rotation(i*pi/2,3,'Y'))
def hoop(center,r,thick,c,count=16,phi=0,stop=tau):
    p=V(center)
    def pt(i):return p+V((r*cos(phi+i*stop/count),r*sin(phi+i*stop/count),0))
    for i in range(count):rod(pt(i),pt(i+1),thick,c)
def seal(x,y,z,r):
    hoop((x,y,z),r,.062*r,gold,20)
    hoop((x,y,z-.015),r*.73,.036*r,celadon,14)
    for side in (1,-1):
        for h in (1,-1):
            rod((x+side*.36*r,y,z),(x,y+r*.88*h,z),.075*r,trim)
    pipe(x,z,[(y-r*.51,.012),(y,.21*r),(y+r*.51,.012)],bluefire,5)
def lantern(x,y,z,s,drop=.34):
    pipe(x,z,[(y-.48*s,s*.18),(y-.3*s,.31*s),(y+.28*s,.31*s),(y+.47*s,.18*s)],amber,8)
    for sign in (-1,1):
        drum((x,y+sign*.42*s,z),.092*s,.26*s,gold,8)
    pipe(x,z,[(y+.42*s,.27*s),(y+.57*s,.063*s)],deep,8)
    rod((x,y+.53*s,z),(x,y+.53*s+drop,z),.022*s,black)
    pipe(x,z,[(y-.83*s,.049*s),(y-.47*s,.019*s)],rose,4)
def roof(x,y,z,w,d,rise,style=0,ridge=.38,fine=False,low=False):
    # Interpolated hip roof courses meet on identical corner curves.
    ramp=roofs[style%3]
    N=4 if low else (16 if fine else 10)
    rows=[0,.36,1] if low else [0,.18,.42,.71,1]
    for i in range(4):
        t,n=axis(i)
        length,depth=(w,d) if i%2==0 else (d,w)
        dx,dz=(w*ridge,.025) if i%2==0 else (.025,w*ridge)
        def pt(u,v,lift=0):
            up=rise*(v*(.41+.59*v)+.302*(abs(u)**3.2)*(1-v)**2)
            return V((x,y+up+lift,z))+t*(u*(length*(1-v)+v*dx))+n*(depth*(1-v)+v*dz)
        for j in range(N):
            l=j*2/N-1
            h=(j+1)*2/N-1
            if not fine:
                for k,(a,b) in enumerate(zip(rows,rows[1:])):
                    face([pt(l,a),pt(l,b),pt(h,b),pt(h,a)],ramp[1 if low else (k+(j%3==0))%3])
                # Layered fascia, under-roof and gold corner caps.
                for a,b,col in [(-.245,-.091,deep),(-.091,-.042,gold),(-.042,.012,ramp[2])]:
                    face([pt(l,0,a),pt(l,0,b),pt(h,0,b),pt(h,0,a)],col)
                face([pt(h,0,-.24),pt(l,0,-.24),V((x,y-.14,z))],timber)
            else:
                # Thin glazed ribs, tapering as they approach the high ridge.
                for a,b in zip(rows,rows[1:]):
                    face([pt(l,a,.023),pt(l,b,.023),pt(l+.013,b,.023),pt(l+.013,a,.023)],celadon if j%2==0 else patina)
                rod(pt(l,0,-.2),pt(l,.147,-.29),.041,red)
        if not fine:
            for a,b in zip(rows,rows[1:]):
                rod(pt(1,a,.04),pt(1,b,.04),.082 if low else .111,brass)
            tip=pt(1,0,.043)
            end=tip+(n+t)*.21+V((0,.32,0))
            rod(tip,end,.087,gold)
            if not low:
                rod(end,end+(n+t)*.14+V((0,.324,0)),.047,trim)
                rod(tip,tip-(t+n)*.18+V((0,.32,0)),.045,gold)
    if not fine and ridge>.055:
        box((x,y+rise+.055,z),(2*w*ridge+.21,.17,.24),black)
        for sign in (-1,1):
            a=V((x+w*ridge*sign,y+rise+.11,z))
            rod(a,a+V((sign*.29,.29,0)),.094,gold)
def window(i,x,y,z,w,h,fine=False):
    if fine:
        for j in (-.25,0,.25):
            wall(i,x+w*j,y,z+.08,.051,h,.05,deep)
        for j in (-.32,.28):
            wall(i,x,y+j*h,z+.08,w,.053,.05,red)
        for side in (-1,1):
            wall(i,x+side*w*.375,y+.39*h,z+.079,.037,.22*h,.055,brass)
    else:
        wall(i,x,y,z,w+.18,h+.19,.082,timber)
        wall(i,x,y,z+.051,w,h,.048,paper if i!=1 else shadePaper)
        wall(i,x,y-h*.53,z+.088,w+.31,.118,.22,deep)
def lattice(i,width,y,z,post,detail=False):
    if not detail:
        wall(i,0,y,z,width*2,.106,.137,rose)
        wall(i,0,y-.52,z,width*2,.092,.093,timber)
    for j in range(2*post+1):
        if (j%2==0)==detail: continue
        wall(i,(j/post-1)*width,y-.21,z,.08,.71,.093,red)
def house(style,fine=False):
    w=3.01 if style!=2 else 2.77
    d=2.68
    wallTint=[pearl,"c4d4d404","e9c4a304"][style]
    if not fine:
        box((0,-1.59,0),(w*2+.17,3.92,d*2+.16),slate)
        box((0,.42,0),(w*2+.26,.24,d*2+.23),limestone)
        box((0,1.94,0),(w*2,2.82,d*2),wallTint)
        box((0,4.78,0),(w*1.89,2.76,d*1.91),wallTint)
        box((0,3.27,0),(w*2+.21,.46,d*2+.24),red)
        box((0,5.94,0),(w*2+.29,.66,d*2+.28),timber)
        for x in (-1,1):
            for z in (-1,1):
                box((x*(w-.095),3.29,z*(d-.058)),(.31,5.98,.29),red)
                drum((x*(w-.095),.58,z*(d-.058)),.51,.303,ash,6)
        # A recessed double door at the front.
        for side in (-1,1):
            wall(0,side*.54,1.64,d+.047,1.054,2.27,.132,red)
            wall(0,side*1.108,1.67,d+.124,.14,2.56,.25,timber)
            drum((side*.17,1.69,d+.146),.153,.081,trim,6)
        for j in range(3):
            box((0,.105+j*.16,d+.54-.164*j),(2.67,.207,.416),ash if j!=2 else limestone)
    for i in range(4):
        a,b=(w,d) if i%2==0 else (d,w)
        for x in (-.65,.65):
            window(i,x*a,1.94,b+.01,1.07,1.22,fine)
        for x in (-.6,0,.6):
            window(i,x*a,4.86,b*.953,1.213,1.43,fine)
        if not fine:
            for x in (-.325,.325):
                wall(i,a*x,4.86,.96*b,.158,1.97,.155,red)
            wall(i,0,4.007,b*1.028,a*2+.225,.25,.5,deep)
        elif i!=0:
            window(i,0,1.93,b+.01,1.31,1.56)
            window(i,0,1.93,b+.01,1.31,1.56,True)
        if i%2==0:
            lattice(i,a+.27,4.68,b+.44,9,fine)
            if not fine:wall(i,0,4.001,b+.24,a*2+.57,.214,.56,timber)
        if fine:
            for x in (-.8,-.4,0,.4,.8):
                wall(i,x*a,5.66,b+.24,.2,.3,.71,red)
                wall(i,x*a,5.85,b+.33,.49,.163,.89,brass)
            wall(i,0,.836,b+.017,a*2,.173,.12,red)
    roof(0,5.98,0,w+.96,d+.97,2.04+.25*style,style,.47,fine)
    if not fine:
        roof(0,3.245,0,w+.74,d+.75,.63,style,.24,False,True)
        for sign in (-1,1):
            lantern(sign*1.35,2.58,d+.62,.76,.249)
            lantern(sign*2.96,5.19,d+.63,.69,.53)
        wall(0,0,3.066,d+.65,2.03,.52,.18,brass)
        wall(0,0,3.066,d+.756,1.87,.414,.05,blue)
        for j in (-1,0,1):
            box((j*.416,3.06,d+.791),(.167,.167,.04),trim,Matrix.Rotation(.785,3,'Z'))
    if fine:
        for side in (-1,1):
            for x in (.3,.72):
                for y in (1.13,2.17):
                    wall(0,side*x,y,d+.126,.302,.653,.036,timber)
            wall(0,side*.546,1.65,d+.132,.97,.095,.048,gold)
for style in range(3):
    house(style)
    cut('gHouse'+str(style),style*13,0)
    house(style,True)
    cut('gTrim'+str(style),style*13,0)
# Tiered lantern pagodas. The far models share the same roof silhouette.
def pagoda(style,far):
    count=[3,4,5][style]
    base=[4.34,4.66,4.1][style]
    step=[5.04,5.31,4.32][style]
    shade=[0,1,2][style]
    if not far:
        drum((0,.37,0),1.1,base*1.154,ash,8)
        drum((0,1,0),.22,base*1.11,gold,8)
    pipe(0,0,[(-5,base*1.11),(.83,base*1.11),(1.05,base)],slate,8)
    y=1.
    for k in range(count):
        j=k/(count-1)
        b=base*(1-.44*j)
        stop=y+(step if k>0 else 6.85)
        box((0,(y+stop)/2,0),(b*1.57,stop-y,b*1.57),pearl if not k else deep)
        for i in range(4):
            a=b*.79
            for x in (-.51,.51):
                wall(i,a*x,(y+stop)*.5+.13,a,a*.575,(stop-y)*.49,.08,(paper if (k+i+style)%3 else shadePaper) if k else jade)
            if not far:
                for x in (-.79,0,.79):
                    wall(i,a*x,(y+stop)/2,a+.03,.294,stop-y,.27,red)
                for x in (-.515,.515):
                    wall(i,x*a,(y+stop)*.5+.13,a+.062,.087,(stop-y)*.56,.14,timber)
                if k>0:
                    lattice(i,a*1.158,y+1.04,a+.448,4)
                    wall(i,0,y+.273,a+.235,a*2.33,.357,.84,red)
                wall(i,0,stop-.47,a+.17,a*2+.94,.22,.55,gold)
        size=b*(1.26 if k else 1.13)
        roof(0,stop,0,size,size,3.17 if k==count-1 else 1.91,shade,.022,False,far)
        if not far:
            for i in range(4):
                for x in (-.51,.51):
                    for offset in (-.126,.126):
                        wall(i,x*a,(y+stop)*.5+.13+offset*(stop-y),a+.077,a*.603,.069,.082,red)
            for side in (-1,1):
                for x in (-1,1):
                    lantern(x*(size-.59),stop-.47,side*(size-.59),.863,.44)
        y=stop+.53
    pipe(0,0,[(y+2,.653),(y+2.87,.51),(y+3.52,.76),(y+4,.29),(y+7.17,.023)],gold,8)
    if not far:
        for j in range(5):drum((0,y+3.95+j*.41,0),.1,.58-.079*j,brass,10)
        pipe(0,0,[(y+6.65,.045),(y+7.21,.347),(y+8.42,.02)],bluefire,6)
for i in range(3):
    for far in (False,True):
        pagoda(i,far)
        cut(('gFar' if far else 'gSpire')+str(i),i*17,21 if not far else 42)

# Street furniture, paired with the original path markers.
pipe(0,0,[(-.83,.47),(.17,.47),(.35,.39),(.46,.261),(2.54,.113),(2.73,.352)],slate,8)
for y,r in ((.37,.34),(.59,.25),(2.47,.218),(2.68,.4),(3.58,.39)):
    drum((0,y,0),.082,r,gold,8)
box((0,3.123,0),(.529,.847,.529),light)
for x in (-.27,.27):
    for z in (-.27,.27):
        box((x,3.12,z),(.041,.93,.041),timber)
roof(0,3.625,0,.544,.544,.34,1,.03,False,True)
pipe(0,0,[(3.92,.088),(4.08,.13),(4.267,.014)],gold,5)
cut('gLamp',46,0)
pipe(0,0,[(-1,.354),(.19,.36),(.65,.174),(1,.114),(6.43,.078)],deep,8)
for y in (.45,.86,3.86,5.9,6.36):drum((0,y,0),.091,.147,gold,6)
pipe(0,0,[(6.38,.151),(6.71,.215),(7.27,.024)],gold,6)
rod((-1.21,6.012,0),(1.21,6.012,0),.072,brass)
# Two layered pennants, not a flat rectangle. Their bottom points stream with the breeze.
for sign in (-1,1):
    x=sign*.819
    face([(x-.105,5.97,0),(x+.105,5.97,0),(x+.094,2.87,0),(x,2.62,0),(x-.1,2.94,0)],"42878f0e")
    pipe(x,0,[(2.28,.048),(2.563,.087),(2.77,.025)],gold,4)
    lantern(sign*1.064,5.49,0,.39,.284)
for z,w,c in ((0,.669,brass),(.012,.61,"16436004"),(-.012,.61,"16436004")):
    face([(-w,5.963,z),(w,5.963,z),(w,3.95,z),(0,3.41,z),(-w,3.95,z)],c)
for side in (-1,1):
    seal(0,4.885,.069*side,.47)
    rod((0,3.66,.044*side),(0,4.152,.044*side),.025,gold)
cut('gBanner',52,0)

# South gate with an open central span. Pillars at +/- 9 metres.
for sign in (-1,1):
    x=sign*9
    pipe(x,0,[(-4,2.13),(.31,2.13),(1.08,1.84),(1.34,1.87)],ash,8)
    pipe(x,0,[(1.32,1.66),(3.82,1.37),(9.42,1.16),(10,1.51)],red,8)
    for y,r in ((1.24,1.91),(1.68,1.72),(3.06,1.59),(8.12,1.33),(9.62,1.6)):
        drum((x,y,0),.146,r,gold,8)
    for k in range(8):
        a=k*pi/4
        rod((x+1.57*cos(a),1.51,1.57*sin(a)),(x+1.18*cos(a),9.36,1.18*sin(a)),.082,timber)
    for z in (-1.6,1.6):
        box((x,6.04,z),(.82,4.9,.25),blue)
        for j in range(4):
            box((x,4.57+1.06*j,z*1.1),(.434,.434,.112),gold,Matrix.Rotation(pi/4,3,'Z'))
    for t in (-1,1):
        rod((x,6.98,t*.86),(sign*5.64,10.52,t*.86),.387,red)
        rod((x,6.36,t*.86),(sign*5.24,10.04,t*.86),.146,gold)
        lantern(sign*6.02,8.09,t*1.27,1.51,1.06)
        lantern(sign*11.6,8.64,t*1.27,1.11,.98)
    box((x,10.58,0),(8,1.52,5.4),patina)
    for front in (-1,1):
        for j in range(-3,4):
            c=x+j
            box((c,10.46,front*2.764),(.19,1.1,.205),red)
            box((c,10.63,front*2.823),(.36,.286,.19),brass)
            box((c,10.922,front*2.845),(.604,.139,.291),red)
        for h in (9.928,11.126):box((x,h,front*2.75),(8.32,.122,.202),gold)
    roof(x,11.11,0,5.27,3.74,2.34,0,.37)
    roof(x,13.87,0,3.46,2.52,1.643,1,.45)
    box((x,12.36,0),(5.071,3.2,3.48),red)
    for t in (-1,1):
        for j in range(5):box((x+(j-2)*.903,13.15,t*1.76),(.71,1.01,.116),paper)
    rod((x,15.41,0),(x,17.8,0),.117,gold)
    pipe(x,0,[(16.36,.022),(16.91,.34),(17.88,.014)],bluefire,6)
for y,width,h,d,c in ((9.63,23,.32,1.8,gold),(10.11,24,.92,2.32,red),(10.66,25,.24,2.61,brass),
                      (11.36,14.4,1.73,3.23,deep),(12.41,15.6,.51,3.84,timber),(13.41,14.1,2.6,2.6,pearl)):
    box((0,y,0),(width,h,d),c)
for sign in (-1,1):
    for j in range(-6,7):
        box((j*1.02,13.38,sign*1.32),(.797,1.874,.18),paper)
        box((j*1.02,13.38,sign*1.45),(.103,1.934,.144),red)
        box((j*1.25,11.93,sign*1.83),(.25,.609,.903),rose)
    for k in range(-5,6):
        box((k*1.183,14.187,sign*1.55),(.262,.743,.467),rose)
        box((k*1.183,14.32,sign*1.93),(.593,.11,1.163),timber)
    for h in (12.91,13.87):
        box((0,h,sign*1.451),(13.43,.094,.14),brass)
    box((0,10.04,sign*1.47),(6.3,2.57,.45),brass)
    box((0,10.04,sign*1.72),(6,2.32,.176),blue)
    for side in (-1,1):
        box((side*1.936,10.04,sign*1.82),(1.42,.08,.14),gold)
    seal(0,10.04,sign*1.94,1.064)
roof(0,14.59,0,9.67,4.04,3.86,0,.56)
roof(0,14.59,0,9.67,4.04,3.86,0,.56,True)
roof(0,12.03,0,8.87,3.17,1.24,0,.56)
cut('gGate',70,0)
# Central waystone. A little brass armillary is animated separately by the game.
pipe(0,0,[(-3,4),(.44,4),(.59,3.68),(1.28,3.63),(1.38,2.86),(2.4,2.8)],ash,12)
for k in range(8):
    a=tau*(k+.5)/8
    x,z=cos(a),sin(a)
    rod((x*2.44,1.57,z*2.44),(x*1.25,10.43,z*1.25),.303,deep)
    rod((x*2.66,1.57,z*2.66),(x*1.39,10.49,z*1.39),.088,gold)
    rod((x*1.26,10.3,z*1.26),(3.08*x,14.67,3.08*z),.18,gold)
    pipe(3.06*x,3.06*z,[(13.32,.28),(14.87,.184),(16.41,.015)],jade,5)
pipe(0,0,[(1.85,2.38),(4.2,1.88),(7,1.49),(10.47,1.022),(13.6,2.28)],pearl,8)
for y,r in ((.45,4),(1.41,2.92),(2.47,2.87),(4.33,2.18),(9.77,1.58),(10.41,1.68),(13.23,2.62),(13.89,3.14)):
    drum((0,y,0),.193,r,brass if y<9 else gold,12)
drum((0,13.61,0),.31,2.96,bluefire,12)
for sign in (-1,1):
    seal(0,5.81,sign*2.031,1.12)
    lantern(sign*2.83,11.85,0,.84,1.037)
pipe(0,0,[(14.69,.019),(17.53,1.264),(20.58,.017)],bluefire,6)
cut("gWaystone",89,0)
hoop((0,0,0),3.297,.131,gold,48)
hoop((0,0,0),3.124,.058,bluefire,48)
for j in range(8):
    a=j*tau/8
    x,y=cos(a),sin(a)
    rod((2.97*x,2.97*y,0),(3.726*x,3.726*y,0),.113,gold)
    rod((3.47*x,3.47*y,0),(3.923*x,3.923*y,0),.052,light)
cut("gOrbit",98,0)
# Wind-tossed flowering crowns, built from branching wood, irregular clusters
# and short overlapping sprays. The leaf geometry uses a separate wind response.
def branch(a,b,r0,r1):
    h=(b-a).length
    solid(a,[(0,r0,r0),(h,r1,r1)],timber,6,V((0,1,0)).rotation_difference(b-a).to_matrix())
def spray(o,direction,size,palette):
    n=direction.normalized()
    across=n.cross(V((0,1,0))).normalized()
    up=n.cross(across)
    tip=o+n*size
    for j in range(4):
        a=.42+j*1.57
        wing=across*cos(a)+up*sin(a)
        petal=tip+wing*size*rng.uniform(.67,1.43)
        wide=wing.cross(n)*size*rng.uniform(.20,.57)
        mid=(o+petal)*.5+n*size*.37
        face([o,mid+wide,petal,mid-wide],rng.choice(palette))
def cloud(center,r,height):
    tones=['ab4f6968','c9657868','d3859368','eca6aa68','f4bdba68']
    palette=['f28e9969','f2abb169','fff2db69','fbd4ca69','cc667669'] if height>0 else ['ad455d69','e17d8869','feafa269','db829869']
    index=3 if height>0 else 1
    solid(center,[(-.404*r,.23*r,.285*r),(-.14*r,.91*r,.86*r),(.17*r,.89*r,.82*r),
                  (.446*r,.28*r,.32*r)],tones[index],6,phi=rng.uniform(0,1))
    for k in range(17):
        a=k*2.394
        y=rng.uniform(-.323,.386)
        n=V((cos(a),y*2.1,sin(a))).normalized()
        o=center+V((cos(a)*.64,y,sin(a)*.66))*r
        s=r*rng.uniform(.221,.483)
        solid(o,[(-.53*s,.21*s,.22*s),(.08*s,s,.94*s),(.57*s,.36*s,.39*s)],
              tones[min(4,max(0,index+int(y*5)+rng.choice([-1,0,1])))],5,phi=a)
        for j in range(2):
            p=o+n*(s*.54)+V((0,.157*s,0))
            spray(p,n,s*rng.uniform(.31,.94),palette)
        if k%6==0:
            p=o
            for j in range(rng.randint(3,7)):
                p+=V((.048,-.157,.016))
                spray(p,V((.11,-1,.13)),rng.uniform(.082,.231),palette)
root=V((0,-.72,0))
mid=V((.19,1.76,.024))
peak=V((-.38,4.24,.053))
branch(root,mid,.52,.32)
branch(mid,peak,.33,.138)
for j in range(10):
    a=2.399*j
    d=V((cos(a),0,sin(a)))
    stem=mid.lerp(peak,j/10)
    elbow=stem+d*rng.uniform(.83,1.47)+V((0,1.11,0))
    tip=elbow+d*(2.56-.209*j)+V((0,.25+.129*j,0))
    branch(stem,elbow,.181,.116)
    branch(elbow,tip,.134,.041)
    for k in range(3):
        p=tip+d*(.61-k*.664)+V((sin(a)*(k-1),.475*k,cos(a)*(1-k)))
        branch(elbow,p,.059,.024)
        cloud(p,rng.uniform(.85,1.563),k-1)
cut("gBloom",116,0)
# Matte inlaid stone courtyard, flush with the same flat navigation surface.
for k in range(48):
    a=k*tau/48
    b=a+tau/48
    def rad(u,r,y=.039):return (cos(u)*r,y,sin(u)*r)
    for inner,outer,c in ((4,5.14,deep),(5.14,5.26,gold),(5.26,9.2,ash),(9.2,9.44,patina),
                          (9.44,9.59,gold),(9.59,11.89,slate),(11.89,12.04,gold),(12.04,12.7,deep)):
        face([rad(a,inner),rad(a,outer),rad(b,outer),rad(b,inner)],c)
    if k%3==0:
        face([rad(a-.097,10.22,.056),rad(a,9.58,.056),rad(a+.097,10.22,.056),rad(a,11.84,.056)],celadon)
        face([rad(a-.073,10.24,.066),rad(a,9.88,.066),rad(a+.073,10.24,.066),rad(a,11.59,.066)],deep)
    if k%6==0:
        face([rad(a-.16,5.28,.054),rad(a,5.29,.054),rad(a+.16,5.28,.054),rad(a,8.92,.054)],patina)
        face([rad(a-.048,5.27,.068),rad(a+.048,5.27,.068),rad(a,8.58,.068)],brass)
cut('gCourt',136,0)
finish("Gales")
