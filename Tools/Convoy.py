"""Dusk channel fleet. Forward is +Z in runtime coordinates."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MarineKit import *

begin('Convoy')
midnight='16204436'
indigo='36518100'
ivory='ffe5bf00'
foam='67e3e537'
verm='e83c2800'
hot='ff673537'
iron='2a243436'
amethyst='83539500'
leaf='41857400'

def keel(length, width, height, friendly=False):
    def point(a,h,s):
        w=(.08+.92*(1-abs(a)**2.6))*(.74+.26*h)*width
        return (s*w,(h-.31+.22*a*a)*height,length*a)
    for i in range(20):
        l=i/10-1
        r=l+.1
        for s in (-1,1):
            u,v=point(l,1,s),point(r,1,s)
            face([u,v,(0,v[1],v[2]),(0,u[1],u[2])],wood if i%2 else sand)
            for j,col in enumerate([dark,brown,wood,brass,indigo if friendly else trim,teal if friendly else iron,brass]):
                y=j/7
                face([point(l,y,s),point(l,y+1/7,s),point(r,y+1/7,s),point(r,y,s)],col)
            beam(u,v,.048*height,gold if friendly else brass)
            if i%2==0:
                beam(point(l,.24,s),u,.041*height,brass)
                if friendly:
                    beam(u,V(u)+V((0,.19*height,0)),.03*height,gold)
                    beam(V(u)+V((0,.19*height,0)),V(point(l+.2,1,s))+V((0,.19*height,0)),.015*height,gold)
            if 2<=i<=17 and i%3==1:
                beam(point(l,.73,s),V(point(l,.73,s))+V((.053*s,0,0)),.08*height,shine if friendly else hot)

def lantern(x,y,z,scale=1,c=shine):
    for f,r,h,tint in [(-.22,.164,.08,brass),(0,.156,.39,c),(.23,.194,.082,brass),(.315,.052,.14,gold)]:
        drum((x,y+f*scale,z),h*scale,r*scale,tint,8)

def mast(z,h,r,cloth,detail):
    beam((0,.22,z),(0,h+.12,z),.091*r,brown)
    for j in range(6):
        drum((0,h-j*.7*r,z),.075*r,.115*r,brass)
    def panel(u,v):
        return (u*r*(1-.19*v),h-.39*r-r*1.72*v-.14*r*(1-u*u),z+r*(.48*sin(pi*v)+.11*u+.07*cos(4*u)))
    for j in range(16):
        for k in range(12):
            u,v=j/8-1,k/12
            color=cloth
            if j in (0,15) or k in (0,11):color=detail
            if abs(j-7.5)+abs(k-5.5)*1.33<5.6:color=detail
            if abs(j-7.5)+abs(k-5.5)*1.33<2.8:color=gold
            if abs(j-7.5)+abs(k-5.5)<1.6:color=shine
            face([panel(u,v),panel(u,v+1/12),panel(u+.125,v+1/12),panel(u+.125,v)],color)
    for v in [0,1]:
        for j in range(8):
            beam(panel(j/4-1,v),panel(j/4-.75,v),.033*r,brass)
    for side in [-1,1]:
        beam((0,h,z),panel(side,0),.018*r,gold)
        beam(panel(side,0),panel(side,1),.013*r,brass)
        beam(panel(side,1),(side*.56*r,.57,z-.86*r),.015*r,dark)
    for j in range(7):
        def tail(a,v):
            return (a*1.43*r,h-.11*r-v*r*(.27-.22*a)+sin(5*a)*.13*r,z+.153*r*sin(a*6.1))
        face([tail(j/7,0),tail(j/7,1),tail((j+1)/7,1),tail((j+1)/7,0)],detail)

def turret(x,y,z,s):
    drum((x,y,z),.32*s,.5*s,iron)
    for f,r,h,c in [(.21,.63,.48,iron),(.57,.64,.14,brass),(.83,.68,.44,midnight),(1.18,.55,.25,hot)]:
        beam((x,y+.2*s,z+f*s),(x,y+.2*s,z+(f+h)*s),r*.41*s,c)
    beam((x,y+.2*s,z+1.4*s),(x,y+.2*s,z+1.45*s),.182*s,iron)

# Lantern barge with a lacquered canopy, cargo and two outriggers.
keel(2.83,1.02,1.11,True)
for s in (-1,1):
    for z in [-1.38,1.25]:
        beam((.48*s,.72,z),(s*1.39,.25,z),.09,brass)
        lantern(s*.9,1.26,z,.81)
    beam((1.34*s,.23,-1.85),(1.34*s,.23,1.89),.183,indigo)
    for z in [-1.81,-.93,.91,1.81]:
        beam((1.34*s,.23,z-.11),(1.34*s,.23,z+.11),.21,gold)
    for z in [-1.26,.2]:
        beam((s*.7,.73,z),(s*.7,2.12,z),.054,brass)
    for j in range(8):
        def roof(u,v):
            return (s*u*1.18,2.57-.62*u+.27*u**3+.17*v*v,-.61+1.35*v)
        u=j/8
        for i in range(8):
            t=i/4-1
            face([roof(u,t),roof(u+.125,t),roof(u+.125,t+.25),roof(u,t+.25)],gold if j==7 or i in (0,7) else teal if i%2 else indigo)
    for z in [-1.76,-.5,.55]:lantern(s*.91,1.86,z,.78)
    for z in [.98,1.65]:
        box((s*.36,1.09,z),(.63,.53,.61),wood)
        for side in [-.19,.19]:box((s*.36+side,1.09,z),(.068,.56,.64),gold)
    for j in range(5):
        beam((s*(.27+j*.09),1.61-.11*j,2.91-.17*j),(s*.14,.96,2.14),.08,gold)
for i in range(4):
    box((0,.87+i*.29,-.55),(1.3,.26,1.36),ivory if i==2 else brown)
    box((0,.87+i*.29,-1.25),(1.15,.12,.07),shine)
beam((0,2.61,-1.96),(0,2.61,.8),.064,gold)
beam((0,.85,2.27),(0,1.78,2.98),.11,brass)
lantern(0,1.88,2.98,.9,foam)
for y,w,c in [(2.8,.29,brass),(3.13,.26,shine),(3.42,.16,gold)]:
    solid((0,y,-.55),[(-.24,.024,.024),(0,w,w),(.26,.024,.024)],c,6)
cut('duskBarge',0,0)

# Low, red ramming hull with serrated swept wings.
keel(1.63,.73,.86)
for s in (-1,1):
    for k in range(5):
        x=s*(.49+.125*k)
        beam((x,.64,.95-.32*k),(s*(1.17+.08*k),.98-.082*k,.19-.41*k),.143,verm if k%2==0 else iron,6)
    beam((s*.28,.45,1.03),(s*.17,.57,2.31),.076,hot)
box((0,.81,-.25),(.91,.35,1.06),midnight)
lantern(0,1.13,-.13,.83,hot)
cut('duskRam',5,0)
keel(2.05,.95,.9)
mast(-.62,3.15,1.07,verm,midnight)
turret(0,.84,.64,.91)
for s in [-1,1]:
    lantern(s*.79,1.03,-.87,.97,hot)
cut('duskGun',10,0)

# The iron flagship.
keel(4.21,1.82,1.8)
mast(-1.72,7.2,2.77,midnight,verm)
mast(.9,5.11,1.76,trim,gold)
for side in [-1,1]:
    for j in range(5):
        q=(side*1.65,1.48,-2.05+j*.83)
        beam(q,V(q)+V((side*.87,.46,-.81)),.154,brass)
        lantern(side*1.89,1.87,-2.05+j*.83,.8,hot)
    for z in (-2.38,-.77,.81,2.05):turret(side*1.11,1.66,z,.94)
    beam((side*.27,1.48,2.8),(side*.73,2.77,4.88),.159,gold)
    beam((side*.73,2.77,4.88),(side*.27,3.12,4.73),.14,hot)
turret(0,1.81,2.31,1.58)
for j in range(4):
    box((0,1.74+j*.36,-2.65),(2.58,.35,1.39),midnight if j%2==0 else brass)
cut('duskCrown',18,0)

# A barrel mine with a ring of fuses.
solid((0,.28,0),[(-.63,.29,.29),(-.22,.64,.64),(.22,.64,.64),(.55,.32,.32)],iron,10)
for y in [.12,.46]:drum((0,y,0),.083,.675,hot,10)
for k in range(10):
    a=k*tau/10
    beam((.52*cos(a),.37,.52*sin(a)),(.87*cos(a),.8,.87*sin(a)),.071,brass,5)
lantern(0,.955,0,1.21,hot)
cut('duskMine',4,6)

# Faceted basalt, red maple and a small copper-roofed channel light.
for j in range(15):
    x,z=rng.uniform(-2.2,2.2),rng.uniform(-2.4,2.4)
    h=rng.uniform(1.6,3.92)
    w=rng.uniform(.71,1.46)
    solid((x,0,z),[(-1,w,w),(.78*h,w*.96,w*.95),(h,w*.76,w*.83)],rng.choice(['31405a39','775a5739','53435439']),7)
    drum((x,h,z),.12,w*.81,leaf,7)
beam((0,2.4,0),(.4,5.55,.2),.24,brown)
for j in range(14):
    a=j*2.39996
    x,z=cos(a)*rng.uniform(.3,2.4),sin(a)*rng.uniform(.3,2.4)
    y=7.2-.81*(x*x+z*z)**.5+rng.random()*.47
    beam((.34,4.31,.18),(x,y,z),.088,wood)
    r=rng.uniform(.94,1.68)
    solid((x,y,z),[(-.78,.42,.46),(-.41,r,r),(.37,r*.87,r*.75),(.88,.18,.25)],rng.choice(['dc422600','f4752200','ffae2900','9e233900']),7)
cut('duskMaple',10,7)
for y,h,r,c in [(0,1.3,1.83,midnight),(.72,.25,1.61,brass),(1.22,.94,1.36,verm),(2.03,.72,1.11,ivory),(2.6,.33,1.48,brass),(3.37,1.31,.87,shine)]:
    drum((0,y,0),h,r,c,8)
for k in range(8):
    a=k*tau/8
    beam((cos(a),2.66,sin(a)),(cos(a),4.12,sin(a)),.091,verm)
solid((0,4.02,0),[(0,1.71,1.71),(.17,1.71,1.71),(.41,.96,.96),(1,.18,.18)],teal,8)
lantern(0,5.39,0,.91)
cut('duskLight',15,8)
finish('Convoy')
