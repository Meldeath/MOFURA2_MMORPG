"""Crescent monuments, ceramic domes and the coral coast. Blender Y-up mesh export."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MarineKit import *
begin("Redmoon")
clay,stone,brick,ebony='cc654604','ffe2ad04','8b354504','29335104'
copper,sky,gilt,lamp='e58e4d06','158c9b06','ffcb7306','ff783837'
def stack(p,levels,c,n=10):
    solid(p,[(h,r,r) for h,r in levels],c,n)
def arc(rad,y,width,c,start=0,end=tau,n=24):
    def v(a):
        return (rad*cos(a),y+rad*sin(a),0)
    for j in range(n):
        beam(v(start+j*(end-start)/n),v(start+(j+1)*(end-start)/n),width,c,5)
def radial(r,a,h): return (r*cos(a),h,r*sin(a))
# Layered courtyard halls and a ribbed copper dome.
for i in range(2):
    stack((0,0,0),[(-5,5.48),(1,5.48),(1.35,4.77),(7,4.77),(8,5.15),(8.6,5.15)],stone if i else clay,8)
    for y,r in [(1,5.51),(6.3,4.94),(7.75,5.24),(8.47,5.27)]:drum((0,y,0),.29,r,copper,8)
    for k in range(8):
        a=(k+.5)*tau/8
        beam(radial(4.46,a,1.4),radial(4.46,a,5.9),.88,ebony,6)
        beam(radial(4.86,a,2.3),radial(4.86,a,5.1),.47,lamp,6)
        beam(radial(4.76,k*tau/8,.4),radial(4.76,k*tau/8,7.3),.4,stone,6)
    if not i:
        stack((0,0,0),[(8.6,4.6),(9,3.9),(12,3.9),(12.2,4.4)],brick,8)
        drum((0,12.43,0),.29,4.4,gilt,8)
    y=8.6 if i else 12.55
    rows=[(0,4.3),(.61,4.6),(1.7,4.42),(3.32,3.34),(5.71,.79),(6.38,.2)]
    stack((0,y,0),rows,sky if i else copper,16)
    for k in range(8):
        a=k*tau/8
        for (h,r),(v,s) in zip(rows,rows[1:]):
            beam(radial(r,a,y+h),radial(s,a,y+v),.093,gilt,4)
    stack((0,y,0),[(5.51,.1),(6.75,.48),(9.3,0)],gilt,6)
    cut("moonHall" if i else "moonPalace",i*15,0)
# Moon watchtower with a suspended ember.
stack((0,0,0),[(-4,4.1),(.78,4.1),(1.42,3.2),(3,3.15),(5,2.5),(16,1.81),(18,3.64),(19,3.52)],ebony,8)
for h,r in [(1,4.2),(2.7,3.41),(5,2.7),(14.4,2.3),(17,3.14),(18.97,3.73)]:
    drum((0,h,0),.36,r,gilt,8)
for k in range(8):
    a=k*tau/8
    beam(radial(3.3,a,2.8),radial(2.14,a,15.16),.28,copper,5)
    beam(radial(2.14,a,15),radial(3.64,a,18.82),.25,stone,5)
    if k%2==0:beam(radial(3.32,a,18.3),radial(4.1,a,22.14),.18,gilt,5)
arc(4.08,23.7,.76,gilt,2.12,7.22,25)
arc(3.42,23.7,.12,lamp,2.16,7.2,25)
stack((0,23.9,0),[(-2.45,0),(0,1.75),(2.45,0)],lamp,8)
cut('moonWatch',32,0)
# Basalt needles with a lava seam; stacked weathering steps on the mesas.
for i in [0,1]:
    for k in range(5):
        s=1 if k==0 else .38
        p=radial(0 if k==0 else .93,k*1.55,0)
        h=2.55 if k==0 else .84+.21*k
        if i:
            stack(p,[(-3,s),(.43*h,s),(.87*h,.77*s),(h,.28*s)],'36314a04',6)
            drum((p[0],h*.71,p[2]),.033,.91*s,lamp,6)
        else:
            stack(p,[(-3,s),(.42*h,s),(.49*h,.85*s),(.81*h,.79*s),(h,.6*s)],'b5523e04',7)
            for v,u,c in [(.52,.85,'ee845204'),(.74,.88,'8e394304'),(.91,.8,'f7a46104')]:
                drum((p[0],v*h,p[2]),h*.067,u*s,c,7)
    cut('moonBasalt' if i else 'moonMesa',44+6*i,0)
# Bent palm fronds
beam((0,-.5,0),(.33,3,0),.25,brown,6)
tip=V((-.38,6,0))
beam((.33,3,0),tip,.19,wood,6)
for k in range(9):
    a=k*2.39996
    side=V(radial(1,a+pi/2,0))
    forward=V(radial(1,a,0))
    last=tip
    for j in range(1,6):
        u=j/5
        p=tip+forward*(u*3.8)+V((0,(5+k*.22)*u-6.93*u*u,0))
        w=sin(pi*(u-.08))*.72
        for s in [-1,1]:
            face([last,p,p+side*(s*w*.73)-forward*.13-V((0,.27,0)),last+side*(s*w)+forward*.07-V((0,.25,0))],'edfaff02' if (j+k)%3 else 'a7dfa102')
        last=p
cut('moonPalm',56,0)
# Plateau cactus, coral branches and floating navigation beacons
for k in range(3):
    h=5.4-1.15*k
    x=(0,1.05,-1.22)[k]
    if x:beam((0,1.5,0),(x,1.92,0),.23,teal,6)
    stack((x,0,0),[(-.3 if not x else 1.82,.32),(h,.37),(h+.42,.02)],'57bd9104',6)
    drum((x,h+.53,0),.27,.25,'ff539604',5)
cut('moonCactus',64,0)
for k in range(6):
    a=2.39996*k
    elbow=radial(2.34,a,3+k*.28)
    beam((0,-.5,0),elbow,.39,brick,5)
    for j in range(3):
        vv=V(elbow)+V(radial(1.73,a+j*1.67,1.95+j*.35))
        beam(elbow,vv,.20,clay,5)
        stack(vv,[(-.86,.35),(-.31,1.27),(.31,1.38),(.75,.18)],'ffeee902',6)
cut('moonCoral',75,0)
arc(1,0,.039,gilt,0,tau,48)
arc(.958,0,.012,lamp,0,tau,48)
for k in range(12):
    a=tau*k/12
    beam((cos(a),sin(a),0),(1.22*cos(a),1.22*sin(a),0),.04,copper,4)
cut('moonGate',85,0)
# The raised palace of the eclipse. A tiered central drum, turquoise galleries,
# four golden spires and a crown opening towards the sunset.
for h,r,col in [(-8,40,brick),(3,40,clay),(10,37,gilt),(12,34,stone),(22,32,sky),(25,29,gilt),(36,26,brick),(46,26,gilt),(48,27,sky),(50,28,gilt)]:
    drum((0,h,0),24 if h==-8 else 12 if h in (3,12) else 21 if h==36 else 3.1,r,col,16)
for i in range(24):
    a=tau*i/24
    beam(radial(31,a,12),radial(31,a,24),1.17,ebony,7)
    beam(radial(31,a,22),radial(31,a+tau/24,22),1.09,copper,6)
    beam(radial(25,a,25),radial(25,a,46),1.72,stone,6)
    beam(radial(25.1,a+pi/24,29),radial(25.1,a+pi/24,40),.97,lamp,5)
    beam(radial(36,a,4),radial(35,a,14),1.23,stone,6)
stack((0,0,0),[(49,25),(56,25),(64,22),(73,14),(80,5),(85,2)],sky,32)
for k in range(16):
    a=tau*k/16
    for y,r,t,s in [(49,25,56,25),(56,25,64,22),(64,22,73,14),(73,14,80,5),(80,5,85,2)]:
        beam(radial(r,a,y),radial(s,a,t),.62,gilt,5)
for k in range(4):
    a=tau*(k+.5)/4
    pp=radial(35,a,0)
    stack(pp,[(-24,7),(16,7),(18,5),(49,4),(52,6),(55,5),(62,5),(64,6),(70,5),(83,.2)],stone,8)
    for h,r in [(18,6),(47,5),(51,6.8),(57,5.5),(64,6.7)]:drum((pp[0],h,pp[2]),1.72,r,gilt,8)
    stack(pp,[(66,6.3),(71,6.4),(82,.4),(86,.07)],copper,8)
    for j in range(8):
        v=V(pp)+V(radial(5.1,j*tau/8,0))
        beam(v+V((0,54,0)),v+V((0,62,0)),1,lamp,5)
stack((0,0,0),[(80,3),(86,6),(88,2),(92,2)],gilt,12)
arc(16,105,2.7,gilt,2.15,7.17,36)
arc(13.5,105,.59,lamp,2.15,7.17,36)
stack((0,105,0),[(-9,0),(0,6),(9,0)],shine,8)
cut('moonCrown',180,0)
finish("Redmoon")
