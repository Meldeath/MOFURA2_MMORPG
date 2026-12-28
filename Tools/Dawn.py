"""Ivory observatories and suspended gardens of the morning sea. Dimensions in metres."""
random.seed(318906)
stone=color('ffe5bf',52); shade=color('ab87a0',52); white=color('fff5d5',52)
cap=color('1d667c',53); lapis=color('203966',53); gold=color('efae45',54)
amber=color('ffb457',55); dark=color('21203e',52); glow=color('ffffff',56)
basalt=color('5b5075',57); grass=color('639385',58); cedar=color('1b6262',58)
bark=color('693c48',52); bloom=color('ff8764',58)
def at(a,r,y=0):
    return V((sin(a)*r,y,cos(a)*r))
def profile(p,levels,c,n=24):
    lathe(p,[(y,r,r) for y,r in levels],c,n)
def trim(y,r,h,c=gold,n=24):
    cyl((0,y,0),r,h,c,n)
def window(a,r,y,w,h,c):
    # Deep lancet, with the glazed centre set inside the stone surround.
    for extra,c1 in ((.0,white),(.016,dark),(.03,c)):
        u=w*(1-extra*13)
        def pt(x,dy):
            return at(a,r+extra,y+dy)+at(a+pi/2,x)
        b=extra*5
        poly([pt(-u,b),pt(u,b),pt(u,h*.74),pt(.66*u,h*.88-b),
              pt(0,h-b),pt(-.66*u,h*.88-b),pt(-u,h*.74)],c1)
    beam(at(a,r+.039,y),at(a,r+.039,y+h-.09),w*.063,gold,N=4)
def dome(y,r,h,c,n=20):
    steps=[(0,1.06),(.14,1.07),(.33,1),(.54,.83),(.74,.49),(.9,.18),(1,.09)]
    profile((0,y,0),[(k*h,u*r) for k,u in steps],c,n)
    for j in range(0,n,2):
        a=j*tau/n
        for (k,u),(l,v) in zip(steps,steps[1:]):
            beam(at(a,u*r,y+k*h),at(a,v*r,y+l*h),.018*r,gold,N=4)
    trim(y+.082*h,1.098*r,.125*r)
    trim(y+h,.149*r,.136*r)
    orb((0,y+h+.147*r,0),(.147*r,.205*r,.147*r),amber,8,5)
    cyl((0,y+h+.51*r,0),.082*r,.75*r,gold,8,.003)
# The three light towers have an open cage for the rotating symbol.
profile((0,0,0),[(-1,3.49),(.17,3.49),(.84,2.86),(1.07,2.87),(1.6,1.79),(5.9,1.31),(6.48,2.09)],stone)
for y,r,h,c in ((.28,3.41,.17,shade),(.94,2.96,.15,gold),(1.58,1.98,.26,cap),
                (1.82,1.89,.093,gold),(5.7,1.56,.16,gold),(6.39,2.11,.42,lapis),
                (6.66,2.18,.13,gold),(6.8,1.74,.16,white),(10.54,1.74,.34,stone)):
    trim(y,r,h,c)
for j in range(12):
    a=tau*j/12
    window(a,1.677,2.11,.321,2.95,cap if j%2 else amber)
    beam(at(a+.262,1.81,1.78),at(a+.262,1.45,5.94),.139,white,.092,6)
    beam(at(a,1.97,6.67),at(a,1.97,7.24),.048,gold,N=5)
    beam(at(a,1.97,7.24),at(a+tau/12,1.97,7.24),.045,gold,N=5)
    if j%2:
        beam(at(a,1.48,6.8),at(a,1.48,10.6),.104,stone,N=7)
        for sign in [-1,1]:
            beam(at(a,1.48,9.34),at(a+sign*.5,1.33,10.43),.077,gold,N=5)
dome(10.61,1.77,2.87,cap)
save('dawnBeacon')
# One drum with pointed clerestory and ribbed teal cupola.
profile((0,0,0),[(-.3,3.2),(1,3.19),(1.52,2.86),(6.52,2.86),(7.62,3.42),(7.92,3.42),
                 (8.31,2.69),(11.54,2.69)],stone,32)
for y,r,h,c in ((.57,3.31,.26,shade),(1.55,3.01,.19,gold),(6.55,3,.21,shade),(7.55,3.53,.26,gold),
                (8,3.48,.33,lapis),(8.24,3.55,.11,gold),(11.45,2.93,.38,gold)):
    trim(y,r,h,c,32)
for j in range(16):
    a=j*tau/16
    window(a,2.87,1.85,.389,3.98,amber if j%3 else cap)
    window(a,2.699,8.46,.373,2.73,amber)
    beam(at(a+pi/16,2.87,1.68),at(a+pi/16,2.87,6.82),.128,white,N=6)
    beam(at(a,3.37,8.16),at(a,3.37,9.37),.123,stone,.016,5)
dome(11.53,3.04,4.38,cap,24)
save('dawnDome')
# Slender pinnacles break up the terraces in silhouette.
profile((0,0,0),[(-1,1.35),(.63,1.29),(7.16,.936),(8.21,1.34),(9.2,1.34),(9.63,1.07)],white,12)
for j in range(8):
    a=j*tau/8
    window(a,1.16,3,.267,3.86,amber)
    beam(at(a,1.25,9.21),at(a,1.25,11.85),.09,stone,N=5)
trim(8.86,1.41,.21,gold,12)
trim(11.84,1.51,.29,gold,12)
orb((0,10.78,0),(.78,1.36,.78),amber)
profile((0,0,0),[(11.89,1.55),(12.47,1.18),(13.29,.87),(16.54,.16)],lapis,12)
for i in range(6):
    a=i*pi/3
    beam(at(a,1.49,12),at(a,.855,13.31),.036,gold,N=4)
    beam(at(a,.855,13.31),at(a,.16,16.57),.029,gold,N=4)
trim(16.53,.21,.47)
beam((0,16.76,0),(0,18.06,0),.086,gold,.001,5)
save('dawnSpire')
# A span of the round-headed aqueduct. The haunches fill down to the vault.
for s in (-1,1):
    box((s*3.76,1.81,0),(.51,6.02,1.61),stone)
    box((s*3.76,4.52,0),(.68,.31,1.98),gold)
    box((s*3.76,.2,0),(.72,1.54,2),shade)
for i in range(18):
    a=i*pi/18;b=(i+1)*pi/18
    def arch(u,r,d):
        return V((cos(u)*r,4.51+sin(u)*r,d))
    def soffit(u,d):
        return V((cos(u)*3.49,8.47,d))
    for d in (-.78,.78):
        poly([arch(a,3.49,d),arch(b,3.49,d),soffit(b,d),soffit(a,d)],stone)
        beam(arch(a,3.5,d),arch(b,3.5,d),.108,gold,N=5)
    poly([arch(a,3.5,-.78),arch(b,3.5,-.78),arch(b,3.5,.78),arch(a,3.5,.78)],shade)
box((0,8.57,0),(8.02,.29,1.94),white)
box((0,8.88,0),(8,.31,1.89),cap)
box((0,9.09,0),(8,.143,2.1),gold)
for i in range(8):
    box((i-3.5,9.39,0),(.34,.59,1.84),stone)
save('dawnArcade')
# Islands use a ten metre apron. The centre sits flush with the top lawn.
profile((0,0,0),[(-11,.7),(-8,4.7),(-4,7.7),(-1,9.66),(0,9.89)],basalt,20)
for j in range(33):
    a=j*tau/33
    d=R(2.1,8)
    p=at(a,R(7.55,8.87),-.39)
    w=R(.91,2.46)
    profile(p,[(-d,.12),(-d*.29,w),(-.41,w*1.12),(.31,w*.86)],
            tint(basalt,R(.83,1.28)),6)
    orb(p+V((0,.384,0)),(w,.37,w),tint(grass,R(.84,1.19)),7,4,sm=False,chaos=.1)
    if j%3:
        for k in range(6):
            b=a+R(-.086,.086)
            x=at(b,9.61+R(-.35,.35),.16)
            beam(x,x+V((.084,-R(1.4,5.73),-.31)),.19,cedar,.03,4)
trim(0,9.6,.34,grass)
save('dawnIsle')
# Cypress and coral blossom groups
for j in range(11):
    a=j*2.4
    p=at(a,R(.13,2.36),-.16)
    h=R(2.08,5.77)
    w=R(.36,.91)
    beam(p,p+V((0,h*.73,0)),.118,bark,.062,5)
    profile(p,[(.42,.55*w),(h*.33,w),(h*.73,.69*w),(h,.033)],tint(cedar,R(.87,1.53)),7)
save('dawnCypress')
for j in range(13):
    a=j*2.4
    p=at(a,2.15-j*.136,2.02+j*.221)
    beam((0,.31,0),p,.155,bark,.083,6)
    for k in range(6):
        q=p+at(a+2*k,R(.17,1.11),R(-.34,.54))
        orb(q,(R(.73,1.52),R(.5,1.016),R(.72,1.28)),tint(bloom,R(.69,1.26)),8,5,chaos=.15)
beam((0,-.35,0),(0,2.15,0),.48,bark,.23,7)
save('dawnTree')
# Cascades are parabolic sheets. UV is stored in the red and green channels.
for k in range(16):
    for j in range(14):
        ids=[]
        for a,b in [(k,j),(k,j+1),(k+1,j+1),(k+1,j)]:
            u,v=a/16,b/14
            ids.append(add(((u-.5)*(1+.13*v),-v*v,-.122*v+.025*sin(u*14+v*3)*v)))
        face(ids,(int(255*(k+.5)/16),int(255*(j+.5)/14),255,59))
save('dawnFalls')
# Irregular silhouettes behind the navigable water.
for j in range(17):
    p=at(2.4*j,R(.02,.84),-.11)
    w=R(.12,.48)
    h=R(.26,.53)+.51*(1-p.length)
    profile(p,[(-.2,w),(.14,w*1.03),(.71*h,w*.67),(h,.024)],tint(basalt,R(.85,1.21)),6)
save('dawnReef')

# Swallowtail standards with a woven sun. Local Y controls wind displacement.
red=color('a01933',60); scarlet=color('e23a36',60); silk=color('ffcd61',60)
beam((-1.32,0,0),(1.32,0,0),.073,gold,N=6)
for sign in (-1,1):
    orb((1.32*sign,0,0),(.131,.131,.131),gold,7,4)
def drape(u,v):
    return V((u,-v*4.68+.91*v**6*abs(u),-.15*cos(u*7.81)-.23*v))
for i in range(28):
    for j in range(48):
        u=(i+.5)/14-1; v=(j+.5)/48
        x=u; y=(v-.385)*4.47
        r=math.hypot(x,y); angle=math.atan2(y,x)
        high=max(math.cos(8*angle),0)**1.6
        design=r<.238 or .29<r<.373+.31*high or .66<r<.691
        design|=i in (1,26) or j in (2,43,45) or (abs(x)<.18 and abs(y-.94)+abs(x)<.2)
        dye=silk if design else red if abs(u)>.82 else scarlet
        poly([drape(k/14-1,l/48) for k,l in ((i,j),(i+1,j),(i+1,j+1),(i,j+1))],dye)
save('dawnStandard')
# Pierced circular ornament in front of the large cupola.
for j in range(32):
    a=j*tau/32
    def crest(angle,r,d=0): return V((r*sin(angle),r*cos(angle),d))
    for r,w in [(2.4,.123),(2.21,.045),(1.31,.085),(.687,.096)]:
        beam(crest(a,r),crest(a+tau/32,r),w,gold,N=6)
    beam(crest(a,2.21),crest(a,2.4),.049,gold,N=4)
    if j%2:continue
    tip=crest(a,2.08 if j%4==0 else 1.53)
    b=crest(a,.674,-.21)
    for s in (-1,1):
        c=crest(a+s*.19,.973)
        poly([tip,c,b],gold if s>0 else amber)
        beam(c,tip,.029,gold,N=4)
orb((0,0,0),(.62,.62,.37),amber,18,9)
save('dawnCrest')
