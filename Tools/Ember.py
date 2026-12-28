"""Orrery of the inner sea. Components pivot independently in the field encounter."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MarineKit import *
begin('Ember')
navy,blue,slate='20203904','24476004','41365604'
metal,copper='fed07b06','b7623d06'
sun,fire,turq='ffcb6537','ff472937','39f6e637'
def p(a,r,h):
    return (r*sin(a),h,r*cos(a))
def strip(r,s,h,c,n=96,a=0,b=tau):
    for j in range(n):
        f=a+(b-a)*j/n;g=a+(b-a)*(j+1)/n
        face([p(f,r,h),p(f,s,h),p(g,s,h),p(g,r,h)],c)
# Inlaid navy and brass star compass. The thin floor matches the island grid.
drum((0,-.6,0),1.24,26.7,navy,96)
for j in range(48):
    a=j*tau/48;b=(j+1)*tau/48
    for lo,hi in [(2,6),(6.1,10),(10.1,16),(16.1,22),(22.1,26.3)]:
        strip(lo,hi,.029,blue if (int(lo)+j)%3 else slate,2,a+.001,b-.001)
for r in [2,6,10,16,22,25,26.3]:
    strip(r-.072,r+.074,.039,metal)
for k in range(24):
    a=k*tau/24
    outer=20.3 if k%3==0 else 11.2
    for s in [-1,1]:
        face([p(a,2,.051),p(a+s*.119,6,.051),p(a,outer,.051)],copper if s==1 else metal)
        face([p(a,6,.057),p(a+.05*s,6.8,.057),p(a,outer*.86,.057)],navy)
    for r in [22.8,23.75,24.6]:
        face([p(a,r-.35,.052),p(a+.013,r,.052),p(a,r+.35,.052),p(a-.013,r,.052)],sun if k%3==0 else copper)
    for j in range(6):
        aa=a+j*tau/144
        strip(25.26,25.94 if j%3==0 else 25.62,.05,metal,1,aa-.003,aa+.003)
cut("emberFloor",0,0)
# Counter-rotating ecliptic with eight pointed fins.
for r,w,c in [(4.46,.16,metal),(4.29,.049,sun),(4.75,.077,copper)]:
    for i in range(64):
        beam(p(i*tau/64,r,0),p((i+1)*tau/64,r,0),w,c,6)
for i in range(16):
    a=i*tau/16
    tip=6.57 if i%2==0 else 5.42
    for s in [-1,1]:
        for h in [-.26,.26]:
            face([p(a-.086*s,4.68,0),p(a,tip,0),p(a,5,h)],copper if s>0 else metal)
            face([p(a-.086*s,4.68,0),p(a,5,h),p(a,4.19,0)],navy)
    drum(p(a,4.64,0),.68,.164,fire,6)
cut("emberOrbit",38,0)
# The broken shell exposes an inner star, framed by two pearl caps.
solid((0,0,0),[(-2.45,0,0),(-1,1.54,1.54),(0,1.93,1.93),(1,1.54,1.54),(2.45,0,0)],fire,10)
for j in range(10):
    a=tau*j/10
    for s in [-1,1]:
        beam(p(a,2.11,0),p(a,1.01,s*2.19),.081,sun,6)
        beam(p(a,1.01,s*2.19),p(a,.07,s*2.85),.076,metal,5)
        u=p(a,2.94,s*.26)
        for t in [-1,1]:
            v=p(a+t*.23,2.6,s*1.28)
            face([u,v,p(a,1.51,s*2.21)],blue if t==1 else navy)
            beam(u,v,.065,metal,5)
for s in [-1,1]:
    solid((0,0,0),[(s*1.9,1.58,1.58),(s*2.44,1.02,1.02),(s*2.79,1.32,1.32),(s*4.33,.03,.03)],metal,10)
    drum((0,s*2.61,0),.13,1.36,sun,10)
cut("emberStar",50,0)
# Eight perimeter towers and the smaller sky-blue movable seal.
solid((0,0,0),[(-10,2.6,2.6),(1,2.6,2.6),(2,1.9,1.9),(3,1.5,1.5),(12,.93,.93),(14,2,2),(15,2,2)],navy,8)
for y,r in [(.56,2.65),(1.78,2.21),(3,1.62),(11.47,1.22),(13.65,2),(14.89,2.2)]:
    drum((0,y,0),.28,r,metal,8)
for j in range(8):
    a=tau*j/8
    beam(p(a,1.59,3),p(a,1.04,11.55),.105,sun if j%2 else copper,5)
    beam(p(a,1.97,14.85),p(a,2.46,18.51),.172,metal,6)
solid((0,17.7,0),[(-2.56,.01,.01),(0,1.58,1.58),(2.56,.01,.01)],fire,8)
cut("emberPillar",59,0)
solid((0,0,0),[(-1,0,0),(.23,.62,.62),(1,0,0)],turq,6)
for j in range(4):
    a=j*pi/2
    beam(p(a,0,-1.21),p(a,.97,.13),.064,metal,5)
    beam(p(a,.97,.13),p(a,0,1.21),.064,metal,5)
cut("emberSeal",65,0)
finish('Ember')
