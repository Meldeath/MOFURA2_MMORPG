"""Sculpted faces, curved expression surfaces and hair pieces. Called by Forge.py."""
# Each ring is (height, half-width, depth, forward offset).
anatomy=[
    (-.149,.008,.009,.072),(-.143,.037,.032,.071),(-.13,.066,.079,.037),
    (-.106,.093,.106,.018),(-.081,.114,.121,.012),(-.052,.133,.135,.007),
    (-.021,.144,.142,.004),(.012,.149,.146,.003),(.044,.151,.15,.002),
    (.081,.151,.15,0),(.129,.14,.139,-.004),(.159,.123,.12,-.009),
    (.192,.081,.081,-.013),(.21,.017,.018,-.017)]
def dims(y):
    for i in range(len(anatomy)-1):
        if anatomy[i+1][0]>=y:
            a,b=anatomy[i:i+2]
            u=max(0,(y-a[0])/(b[0]-a[0]))
            lo,hi=anatomy[max(0,i-1)],anatomy[min(i+2,len(anatomy)-1)]
            def cubic(k):
                dx=b[0]-a[0]
                left=(b[k]-lo[k])*dx/(b[0]-lo[0])
                right=(hi[k]-a[k])*dx/(hi[0]-a[0])
                return a[k]+(b[k]-a[k])*u*u*(3-2*u)+u*(1-u)*((1-u)*left-u*right)
            return tuple(cubic(k) for k in range(1,4))
    return anatomy[-1][1:]
def surface(x,y):
    r,d,offset=dims(y)
    q=max(.0001,1-(x/r)**2)
    w=abs(x)
    cheeks=.005*math.exp(-((w-.079)/.044)**2-((y+.027)/.036)**2)
    socket=.0035*math.exp(-((w-.057)/.03)**2-((y-.009)/.019)**2)
    tip=.0175*math.exp(-(x/.016)**2-((y+.033)/.015)**2)
    bridge=.010*math.exp(-(x/.013)**2-((y+.009)/.04)**2)
    return offset+d*q**.366+cheeks-socket+tip+bridge
def path3(ctrl,u):
    scaled=u*(len(ctrl)-1)
    k=min(len(ctrl)-2,int(scaled)); f=scaled-k
    a,b,c,d=[V(ctrl[max(0,min(len(ctrl)-1,k+i))]) for i in (-1,0,1,2)]
    return b+.5*f*(c-a+f*(2*a-5*b+4*c-d+f*(3*b-3*c+d-a)))
def lock(ctrl,r,c,thick=.52,n=9,sides=9,axis=(0,0,1),tip=.025):
    old=[]
    for i in range(n+1):
        u=i/n
        p=path3(ctrl,u)
        t=(path3(ctrl,min(1,u+.004))-path3(ctrl,max(0,u-.004))).normalized()
        a=t.cross(V(axis)).normalized()
        if a.length<.01:a=t.cross(V((1,0,0))).normalized()
        b=a.cross(t).normalized()
        width=r*(.72+.45*sin(u*pi))*(1-(1-tip)*u**2.4)
        row=[]
        for j in range(sides):
            angle=j*tau/sides
            row.append(add(p+width*(cos(angle)*a+thick*sin(angle)*b)))
        if i:
            for j in range(sides):
                face((old[j-1],old[j],row[j],row[j-1]),tint(c,.835+.146*sin((j-.45)*tau/sides)+.016*(j%3)) if c[3]==19 else c,True)
        else:face(reversed(row),c)
        old=row
    face(row,c)
def jewel(p,r,c):
    lathe(p,[(-1.34*r,.02*r,.02*r),(-.28*r,.68*r,.68*r),(.32*r,.56*r,.56*r),(.94*r,.05*r,.05*r)],c,7)
def strand(ctrl,r,c,thick=.54,n=10,axis=(0,0,1)):
    lock(ctrl,r,c,thick,n,10,axis)
hairwhite=color("ffffff",19)
gemlight=color("59deff",23)
for raceIndex,hue in enumerate(('e7a179','c1accf','ae7651','71acbc','f7bd95')):
    skin=color(hue,22 if raceIndex in (0,4) else 16)
    # Denser rings over the bridge of the nose and the cheeks.
    ys=sorted(set([k[0] for k in anatomy]+[k*.005 for k in range(-25,16)]))
    for i,y in enumerate(ys):
        r,d,offset=dims(y)
        top=[]
        for j in range(64):
            a=tau*j/64
            x=r*sin(a)
            z=surface(x,y) if cos(a)>0 else offset+d*cos(a)
            top.append(add((x,y,z)))
        if i:
            for j in range(64):
                face((last[j],last[j-1],top[j-1],top[j]),skin,True)
        else:face(top,skin)
        last=top
    face(reversed(top),skin)
    lathe((0,0,-.006),[(-.29,.084,.074),(-.157,.07,.071),(-.053,.084,.073)],skin,24,True)
    for s in (-1,1):
        if raceIndex==1 or raceIndex==3:
            ear=[(.124,-.057,-.012),(.177,-.014,-.015),(.257,.083,-.095),(.264,.119,-.104),(.176,.047,-.017),(.123,.037,.003)]
            for j in range(len(ear)):
                u,v=ear[j-1],ear[j]
                poly([(s*u[0],u[1],u[2]),(s*v[0],v[1],v[2]),(s*.164,.011,-.049)],skin)
            for j in range(6):
                u,v=ear[j-1],ear[j]
                beam((s*u[0],u[1],u[2]),(s*v[0],v[1],v[2]),.011,skin,.008,10)
            poly([(s*.164,-.021,-.006),(s*.242,.084,-.077),(s*.166,.027,-.003)],tint(skin,.72))
        else:
            orb((s*.147,-.008,.013),(.03,.046,.02),skin,14,8,Z(-.3*s))
            orb((s*.154,-.009,.024),(.015,.026,.011),tint(skin,.73))
        orb((s*.157,-.046,.028),(.012,)*3,gold)
        if raceIndex!=2:
            beam((s*.157,-.046,.028),(s*.16,-.086,.034),.003,gold)
            jewel((s*.16,-.09,.035),.013,gemlight)
        if raceIndex==3:
            ctrl=[(s*.113,.148,-.036),(s*.224,.177,-.047),(s*.291,.236,-.027),(s*.303,.32,.011),(s*.269,.377,.056)]
            lock(ctrl,.074,ivory,.94,18,14)
            for u in (.28,.36,.53,.59):
                beam(path3(ctrl,u),path3(ctrl,u+.036),.074*(.72+.45*sin(pi*u))*(1-.975*u**2.4)+.004,copper,N=16)
        if raceIndex==4:
            ear=[(.048,.179,.02),(.202,.385,-.05),(.18,.112,-.005)]
            for j in range(3):
                a,b=ear[j-1],ear[j]
                poly([(s*a[0],a[1],a[2]),(s*b[0],b[1],b[2]),(s*.141,.203,-.134)],tint(hairwhite,.86))
            poly([(s*x,y,z) for x,y,z in ear],hairwhite)
            poly([(s*.085,.19,.037),(s*.193,.343,-.027),(s*.158,.155,.022)],color("e88978"))
            for k in range(3):
                beam((s*(.112+.018*k),.166,.037),(s*(.157+.008*k),.234+.02*k,.028),.019,ivory,.001)
    if raceIndex==2:
        for i in range(-5,6):
            x=i*.021
            y=-.082+.047*abs(i/5)**2
            strand([(x,y,.112-.037*abs(i/5)),(x*1.05,y-.047,.136-.047*abs(i/5)),(x*.49,-.245+.053*abs(i/5),.14)],.028,tint(hairwhite,.97-.043*(i%3)),.69)
        for s in (-1,1):
            strand([(s*.006,-.049,.151),(s*.046,-.058,.154),(s*.074,-.071,.142),(s*.11,-.06,.12)],.012,hairwhite,.92)
    save('visage'+str(raceIndex))
# Normalised panel coordinates are vertex attributes. Only the open part is visible.
def patch(cx,cy,rx,ry,s,kind,nx,ny):
    for j in range(ny+1):
        v=j*2/ny-1;row=[]
        for i in range(nx+1):
            u=i*2/nx-1
            x=(cx+rx*u)*s;y=cy+ry*v
            z=surface(x,y)+.0021+.0047*max(0,1-.93*u*u-.92*v*v)
            row.append(add((x,y,z)))
        if j:
            for i in range(nx):
                a,b,c,d=prev[i],prev[i+1],row[i+1],row[i]
                face((a,d,c,b) if s>0 else (a,b,c,d),(255,255,255,kind),True)
        prev=row
for s in (-1,1):patch(.059,.01,.052,.036,s,17,16,10)
save("gaze")
patch(0,-.078,.059,.032,1,18,22,12)
save("speech")
for s in (-1,1):
    ctrl=[(.021,.052),(.042,.058),(.073,.061),(.108,.048)]
    lock([(s*(x-.06),y-.056,surface(x,y)-.142+.004) for x,y in ctrl],.0056,color("ffffff",20),.72,12,9)
    save("arch"+str(int(s>0)))

# The four styles use the same scalp anchors. Lateral parts stay under hats.
orb((0,.104,-.029),(.171,.147,.173),hairwhite,28,15)
orb((0,.036,-.074),(.161,.159,.126),tint(hairwhite,.76),24,14)
for j in range(15):
    a=(j-7)*.227
    start=(.033*sin(a),.212,-.034)
    mid=(.126*sin(a),.144,-.121*cos(a)-.049)
    end=(.15*sin(a),-.126+.019*cos(j*4.3),-.115*cos(a)-.053)
    strand([start,mid,end],.045,tint(hairwhite,.87+.09*sin(4*j)),.68,9,(0,0,-1))
save("scalp")
for cut in range(4):
    # Graduated locks, a curved hairline and fine rim strands at the temples.
    flip=-1 if cut==2 else 1
    for s in (-1,1):
        for i in range(7):
            u=i/6
            x0=.022*flip
            x=s*(.022+u*.124)
            tip=.082+.028*sin(pi*(u+.15))-.055*u**3
            if cut==1:tip+=.035*sin(i*1.99)+.015
            if cut==2:tip=.084+.008*cos(i*3)-.063*u**5
            if cut==3:tip+=.013+.019*sin(s*.4+i*.6)
            if cut==0 and s==1 and i==0:tip=.068
            ctrl=[(x0+s*.018*u,.234,.031-u*.06),(.038*s+.013*flip+u*s*.065,.192,.125-u*.032),(x,.142,.148-u*u*.065),(x+.017*s,tip,.17-u*u*.09)]
            if cut==2:
                ctrl[1]=(.028*s+.074*s*u,.212,.116-u*.043)
                ctrl[3]=(x+.005*s,tip-.012*sin(i*2.37),.16-u*u*.073)
            strand(ctrl,.036-.009*u,tint(hairwhite,.93+.069*cos(i*1.91+s)),.49)
        count=5 if cut==2 else 3
        for i in range(count):
            x=.127+.014*i
            h=[-.114,-.03,-.191,-.13][cut]
            ctrl=[(s*.099,.183,.033),(s*(x+.005),.091,.113-.018*i),(s*x,.003,.102-.021*i),(s*(x+.011*sin(i*3.7)),h+.043*i,.114-.02*i)]
            if cut==1:ctrl[-1]=(s*(x+.066),-.053+.043*i,.078-.04*i)
            if cut==2:ctrl[-1]=(s*(x-.028),h+.012*cos(i*2.43),.142-.034*i)
            strand(ctrl,.022+i*.003,tint(hairwhite,1-i*.064),.76)
        if cut in (0,3):
            beam((s*.125,-.036,.111),(s*.133,-.056,.108),.019,gold,.017)
    if cut==1:
        for i in range(13):
            a=(i-6)*.235
            strand([(.056*sin(a),.164,-.05),(.134*sin(a),.13,-.119*cos(a)-.067),(.171*sin(a),.05,-.153*cos(a)-.06),(.226*sin(a),-.055+.049*sin(i*3.5),-.207*cos(a)-.049)],.047,tint(hairwhite,.92+.063*sin(i*1.13)),.67)
        for i in range(5):
            strand([(-.108,.157,-.022+i*.028),(-.068,.211,-.006+i*.022),(.041,.245+.014*i,.025+i*.02),(.129+.008*i,.174+i*.021,.043+i*.009)],.038,tint(hairwhite,1-.045*i),.66,9,(0,1,0))
    if cut==2:
        for i in range(17):
            a=(i-8)*.193
            strand([(.086*sin(a),.17,-.06),(.162*sin(a),.072,-.155*cos(a)-.048),(.168*sin(a),-.093,-.165*cos(a)-.049),(.152*sin(a),-.19+.025*cos(i*2.24),-.135*cos(a)-.027)],.046,tint(hairwhite,.93+.063*cos(3*i)),.57,10,(sin(a),0,-cos(a)))
    if cut==3:
        orb((0,.23,-.163),(.119,.116,.122),tint(hairwhite,.9),22,12)
        for i in range(9):
            a=tau*i/9
            strand([(.061*sin(a),.135,-.15+.059*cos(a)),(.104*sin(a),.228,-.162+.105*cos(a)),(.066*sin(a+.65),.323,-.154+.074*cos(a+.65)),(0,.352,-.166)],.047,tint(hairwhite,.94+.06*cos(i*4)),.52,10,(sin(a),0,cos(a)))
        cyl((0,.168,-.159),.119,.026,gold,24)
        beam((-.171,.179,-.19),(.206,.293,-.185),.008,gold)
        jewel((.208,.297,-.185),.03,gemlight)
    save("cut"+str(cut))
# A braid swings independently about the nape.
for k in range(8):
    for s in (-1,1):
        y=-.064*k
        x=(1-k*.064)*.041
        strand([(s*x,y,-.024),(s*x*.93,y-.043,-.051),(-s*x,y-.094,-.009)],.041-k*.002,tint(hairwhite,.98-.037*(k%2)),1,7)
for y,r in ((.005,.089),(-.49,.052)):
    cyl((0,y,-.024),r,.039,gold,18)
    cyl((0,y,-.024),r+.002,.016,copper,18)
    jewel((0,y,-.033-r),.017,gemlight)
for s in (-1,1):
    strand([(s*.01,-.491,-.017),(s*.027,-.546,-.026),(s*.02,-.63,-.005)],.032,hairwhite,.82)
save("tress")
for s in (-1,1):
    for y in (.0,.015):
        lock([(0,.097+y,.187),(s*.078,.114+y,.166),(s*.143,.137+y,.132),(s*.178,.138+y,.046)],.007,gold,.79,11,8,tip=.83)
    for k in range(3):
        x=s*(.123+.014*k)
        lock([(x,.132,.147-.019*k),(x+.053*s,.166,.116-.021*k),(x+.084*s,.222+.028*k,.079-.021*k)],.017,tint(gold,1-.055*k),.58)
        jewel((x,.139,.151-.019*k),.009,aqua)
box((0,.109,.187),(.054,.054,.012),gold,Z(pi/4))
box((0,.109,.197),(.038,.038,.009),aqua,Z(pi/4))
jewel((0,.068,.187),.012,gold)
save("diadem")

# Extended right gauntlet for the greeting pose. The elbow is the local origin.
gauntlet=color('faf6f0',0)
lathe((0,0,0),[(0,.075,.073),(.092,.084,.079),(.239,.066,.067),(.315,.058,.051)],gauntlet,18,True)
for y,r in ((.074,.087),(.232,.073),(.278,.067)):
    cyl((0,y,0),r,.017,gold,18)
orb((0,.363,0),(.072,.084,.039),gauntlet,18,12)
# Rounded finger stalls follow a bent centreline, with a narrow seam at each joint.
def digit(ctrl,r):
    profile=[(0,.84),(.105,1.02),(.27,.97),(.408,.934),(.425,.89),(.448,.939),
             (.56,.873),(.68,.845),(.701,.804),(.72,.841),(.86,.8),
             (.914,.743),(.961,.58),(.99,.33),(1,.05)]
    sides=14
    for k,(t,radius) in enumerate(profile):
        p=path3(ctrl,t)
        axis=(path3(ctrl,min(1,t+.003))-path3(ctrl,max(0,t-.003))).normalized()
        right=axis.cross(V((0,0,1))).normalized()
        up=right.cross(axis)
        row=[add(p+r*radius*(right*cos(j*tau/sides)+up*.946*sin(j*tau/sides))) for j in range(sides)]
        if k:
            material=tint(gauntlet,.79) if k in (4,8) else gauntlet
            for j in range(sides):
                face((last[j-1],last[j],row[j],row[j-1]),material,True)
        else:face(reversed(row),gauntlet)
        last=row
    face(last,gauntlet)
for k in range(4):
    x=(k-1.5)*.031
    h=[.116,.128,.119,.096][k]
    r=[.0179,.0184,.0178,.0163][k]
    ctrl=[(x,.396,0),(x*1.27,.396+h*.34,-.002),(x*1.52,.396+h*.677,.003),
          (x*1.65,.396+h,.018 if k<3 else .027)]
    digit(ctrl,r)
    for t in (.12,.433,.714):
        centre=path3(ctrl,t)
        orb(centre-V((0,0,r*.47)),(r*.72,r*.77,r*.49),gauntlet,8,5)
    if k==2:beam(path3(ctrl,.21),path3(ctrl,.284),.0186,gold,.0183,16)
orb((-.043,.355,.012),(.027,.036,.022),gauntlet,rot=Z(.45))
digit([(-.033,.337,.006),(-.07,.361,.021),(-.098,.387,.032),(-.118,.42,.042)],.0224)
save('salute')
