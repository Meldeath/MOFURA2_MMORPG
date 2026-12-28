"""Cloud garden. Geometry uses metres, Y up. Tip positions are shared with Canopy.h."""
random.seed(750361)
bark=color('704052',67)
groove=color('462443',67)
amber=color('ffc46e',68)
rose=color('ff88ba',69)
pale=color('fff2ce',52)
lapis=color('134364',53)
gold=color('f4b855',54)
leaf=color('408b70',70)
def ray(a,r,y=0):
    return V((sin(a)*r,y,cos(a)*r))
def cord(points,radii,col,n=9,flutes=False):
    # Parallel transport the section along the limb to avoid seams on sharp bends.
    last=None
    for i,(p,r) in enumerate(zip(points,radii)):
        tangent=(points[min(i+1,len(points)-1)]-points[max(0,i-1)]).normalized()
        if not i:
            u=tangent.orthogonal().normalized()
        u=(u-tangent*u.dot(tangent)).normalized()
        v=tangent.cross(u)
        ring=[]
        for j in range(n):
            a=j*tau/n
            radius=r*(1+.092*sin(5*a+i*.7)+.043*cos(9*a-i*.24))
            ring.append(add(p+radius*(u*cos(a)+v*sin(a))))
        if last:
            for j in range(n):
                face((last[j-1],last[j],ring[j],ring[j-1]),tint(col,.93+.135*cos(j*7.2+i*.69)),True)
            if flutes:
                for j in range(0,n,4):
                    beam(verts[last[j]],verts[ring[j]],max(.009,r*.026),amber if j%8 else groove,N=4)
        else: face(reversed(ring),col)
        last=ring
    face(last,col)
# Elder with a split twisting trunk, buttress roots and glowing sap.
for j in range(15):
    a=j*2.39996
    length=R(3.6,7.1)
    cord([ray(a-.5,.58,3.7),ray(a-.28,1.22,1.48),ray(a,2.2,.5),
          ray(a+.18,length*.71,.28),ray(a+.078,length,-.21)],
          [.68,.84,.57,.29,.035],tint(bark,R(.68,1.02)),10,True)
spine=[V((0,-.45,0)),V((-.38,1.8,.3)),V((.32,3.7,.72)),V((1,5,.41)),
       V((.65,6.8,-.09)),V((-.41,8.31,.31)),V((-.86,10.37,.86)),V((-.43,13.66,0)),V((0,15.74,0))]
cord(spine,[2.22,1.73,1.42,1.47,1.253,.91,.72,.52,.19],bark,28,True)
for j in range(37):
    a=j*2.39996
    p=j/36
    d=(12.36-10.43*p)*(.95+.09*cos(j*2.14))
    tip=ray(a,d,8.77+8.62*p+1.31*sin(4.13*j))
    base=spine[2+int(p*4.9)]
    side=ray(a+pi/2,1 if j%2 else -1)
    mid=base.lerp(tip,.42)+side*1.34-V((0,1.23,0))
    elbow=base.lerp(tip,.73)-side*.38-V((0,1.76,0))
    b=base.lerp(mid,.54)+V((0,.36,0))
    cord([base,b,mid,elbow,elbow.lerp(tip,.55)+side*.43,tip],
         [.68-.34*p,.49-.19*p,.36-.09*p,.217,.116,.036],tint(bark,R(.76,1.23)),10,j%3==0)
    for sign in (-1,1):
        end=tip+side*(sign*R(1.61,2.95))+ray(a,.92,R(-.77,.79))
        q=elbow.lerp(end,.47)-V((0,.65,0))
        cord([elbow,q,end],[.16,.093,.016],bark,6)
        beam(q,q.lerp(end,.84)+side*.75,.048,bark,.007,5)
save('skyElder')
# One cluster with sprays of flowers and pendulous racemes. Instanced at each branch tip.
for k in range(16):
    a=2.39996*k
    pos=ray(a,R(.36,2.52),R(-.46,.57))
    size=V((R(.99,1.67),R(.78,1.47),R(.99,1.63)))
    base=tint(random.choice([rose,color('ff548c',69),color('ffc3ca',69)]),R(.83,1.12))
    orb(pos,size,base,10,6,chaos=.194)
    for n in range(88):
        theta=R(0,tau);y=R(-.95,1)
        normal=ray(theta,math.sqrt(1-y*y),y)
        q=pos+V([s*w for s,w in zip(normal,size)])*R(1.04,1.26)
        u=normal.orthogonal().normalized()*R(.068,.163)
        v=u.cross(normal)
        col=tint(base,R(.86,1.47))
        for l in range(4):
            f=l*tau/4+theta
            b=u*cos(f)+v*sin(f)
            c=(u*sin(f)-v*cos(f))*.55
            poly([q,q+c+b*.71,q+b*1.48+normal*.08,q-c+b*.71],col)
    if k%2:
        length=R(.81,3.43)
        for n in range(9):
            f=n/9
            w=.26*(1-.67*f)
            q=pos+ray(n*2.4,.14*(1-f),-.71-f*length)
            orb(q,(w,w*1.51,w),tint(base,1+.36*f),5,3,chaos=.16)
save('skyFloret')
# Long, pointed leaf, folded along its midrib.
for s in (-1,1):
    poly([(0,0,-.7),(s*.36,.05,-.1),(s*.29,.11,.26),(0,.21,.63),(0,0,.08)],color('ff96bc',71))
save('skyPetal')
# Gilded wind gates with feathered vanes. Clear opening is wider than the steering corridor.
def gate(a,r,z=0):
    return V((sin(a)*r,cos(a)*r,z))
for j in range(96):
    a=j*tau/96;b=(j+1)*tau/96
    for r,w,c in [(6.66,.19,gold),(6.92,.174,lapis),(7.13,.064,amber),(6.35,.042,amber)]:
        beam(gate(a,r),gate(b,r),w,c,N=8)
    if j%3==0:
        beam(gate(a,6.55),gate(a,7.6),.16,gold,.012,5)
        orb(gate(a,7.21),(.15,.15,.15),amber,6,4)
    if j%12==0:
        for sign in (-1,1):
            poly([gate(a,7.01),gate(a+sign*.092,8.09),gate(a,9.13),gate(a,8.16,-.38)],pale)
            beam(gate(a,7.04,-.24),gate(a,9.14),.092,gold,.017,5)
for s in (-1,1):
    for k in range(8):
        q=gate(s*(1.37+.074*k),7.08)
        tip=q+V((s*(5.18-.45*k),4.17-.641*k,.38))
        mid=q.lerp(tip,.60)-V((0,.47,.46))
        poly([q,mid,tip,mid+V((0,.59,0))],pale)
        beam(q,mid,.066,gold,.052,5)
        beam(mid,tip,.051,gold,.006,4)
save('skyArch')
# Curved feather with alternating bevels, floating at the pickup point.
def quill(t):return V((.46*t*t-.17,t*2-.94,.15*t*t))
for k in range(21):
    u=k/21; v=(k+1)/21
    beam(quill(u),quill(v),.035,gold,.031,5)
    for s in (-1,1):
        if k<3 or k in ([8,15] if s==1 else [10,18]):continue
        chord=sin(pi*(u-.12)/.88)**.69
        reach=V((s*chord*(.3-.07*s),chord*(.4-.18*u),.053))
        poly([quill(u),quill(u)+reach,quill(v)+reach*.97,quill(v)],color('00bad0' if k%3 else 'f7db94',74))
save('skyFeather')
# Raised launch platform and the small offering medallion.
for r,y,h,c in [(4.4,-.72,1.08,lapis),(4.52,-.49,.26,gold),(4.32,-.19,.29,pale),
                 (3.98,-.078,.124,lapis),(3.22,-.04,.06,gold),(3.11,-.027,.045,lapis)]:
    cyl((0,y,0),r,h,c,64)
for j in range(24):
    a=j*tau/24
    for s in (-1,1):
        poly([ray(a,.3),ray(a+s*.117,1.85),ray(a,2.9),ray(a,.86,.008)],gold if j%2 else amber)
    beam(ray(a,3.29),ray(a,3.76),.036,gold,N=5)
save('skySeal')
# A weathered circular garden court, broken stepping stones and little flowers.
cyl((0,-.29,0),15.42,.56,color('418370',72),80)
for k in range(96):
    a=2.39996*k
    r=13.01*math.sqrt((k+.5)/96)
    q=ray(a,r,-.019)
    if abs(q.x)<2.33 or k%4==0:
        cyl(q,R(.55,1.02),R(.061,.096),tint(color('b9b9a1',52),R(.76,1.06)),7)
save('skyLawn')
for j in range(188):
    a=R(0,tau)
    p=ray(a,R(.18,2.23),-.061)
    h=R(.23,.68)
    for s in (-1,1):
        off=ray(a+pi/2,.059)
        poly([p-off,p+off,p+ray(a,s*h*.56,h)],tint(leaf,R(.78,1.32)))
    if j%3:continue
    top=p+ray(a,h*.42,h)
    c=random.choice([color('ffd060',69),color('fc9bb1',69),color('fff2c9',69),color('9bb6ff',69)])
    for k in range(5):
        u=a+k*tau/5
        poly([top,top+ray(u-.61,.117,.053),top+ray(u,.169,.09),top+ray(u+.61,.117,.053)],c)
    orb(top+V((0,.045,0)),(.041,.045,.041),amber,5,3)
save('skyHerbs')
# Etched paper lamps. Thin hexagonal caps echo the architecture of the palace.
lathe((0,0,0),[(-.43,.17,.17),(-.29,.29,.29),(.14,.32,.32),(.38,.18,.18)],color('ff995f',73),12)
for y in (-.41,.38):
    cyl((0,y,0),.24,.076,gold,12)
for j in range(6):
    a=j*tau/6
    beam(ray(a,.192,-.43),ray(a,.317,-.27),.017,gold,N=4)
    beam(ray(a,.317,-.27),ray(a,.341,.17),.017,gold,N=4)
    beam(ray(a,.341,.17),ray(a,.19,.4),.017,gold,N=4)
cyl((0,-.58,0),.064,.33,color('af243e',52),7,.028)
save('skyLamp')
