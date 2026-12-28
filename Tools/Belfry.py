"""A suspended brass escapement over an ice observatory. Y is up in game units."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MarineKit import *

begin("Belfry")
navy="152f4a00"
deep="12253f00"
frost="8ce5fa37"
arc="43beff37"
copper="b6673106"
amber="ffc16606"
flare="ff852b37"
pearl="efedcf06"
snow="cfedff00"
aqua="15839800"
ice="42789200"
slate="28507200"
def pt(a,r,y=0):
    return V((sin(a)*r,y,cos(a)*r))
def strip(inner,outer,y,col,n=128):
    for i in range(n):
        a,b=tau*i/n,tau*(i+1)/n
        face([pt(a,inner,y),pt(a,outer,y),pt(b,outer,y),pt(b,inner,y)],col)
def star(r,w,l,y,n,col,phase=0):
    for j in range(n):
        a=j*tau/n+phase
        face([pt(a,r+l,y),pt(a+w,r,y),pt(a,r-l*.55,y),pt(a-w,r,y)],col)

# Compass tiles and a deep cantilevered edge.
drum((0,-.75,0),1.5,16.2,deep,96)
drum((0,-.12,0),.296,12.86,navy,128)
for i in range(48):
    a,b=i*tau/48+.002,(i+1)*tau/48-.002
    for k,(r,s) in enumerate([(1.86,4.36),(4.53,8.33),(8.49,11.86),(12.05,12.58),(13.02,15.78)]):
        face([pt(a,r,.033),pt(a,s,.033),pt(b,s,.033),pt(b,r,.033)],[slate,'27557300','23496600','2d5c7900'][((k+i)//2)%4] if k<4 else ice)
    beam(pt(a,11.68,.054),pt(a,11.29 if i%4 else 10.77,.054),.036,amber,5)
for r,w,c in [(1.85,.04,pearl),(4.38,.11,copper),(4.5,.024,frost),(8.36,.07,amber),(11.89,.14,amber),(12.6,.096,frost),(15.5,.17,snow)]:
    strip(r,r+w,.05,c)
star(8.4,.073,2.41,.055,12,amber)
star(8.4,.055,2.14,.062,12,navy)
star(8.4,.023,1.65,.067,12,frost)
for k in range(6):
    a=k*tau/6
    beam(pt(a,1.15,.049),pt(a,6.6,.049),.051,ice)
    for s in [-1,1]:
        for n in range(2):
            p=pt(a,2.72+n*1.39,.049)
            beam(p,p+pt(a+s*.74,1.81),.06,ice)
cut("bellFloor",0,0)
# A bay with roof finials, suspension ropes and the small bells.
box((0,.44,.52),(6.62,1.32,.98),navy)
box((0,1.07,.49),(6.63,.23,1.14),snow)
for x in [-2.97,2.97]:
    for y,h,r,c in [(.28,2.1,.78,navy),(1.45,.31,.86,amber),(1.65,.13,.84,snow),
                    (4.55,5.8,.49,slate),(6.89,.32,.66,copper),(7.45,.91,.78,deep),(7.94,.19,.91,amber)]:
        drum((x,y,0),h,r,c,8)
    solid((x,8.02,0),[(0,.94,.94),(.27,.97,.97),(2,.25,.25),(2.99,.02,.02)],snow,8)
    beam((x,1.98,-.48),(x,6.78,-.48),.072,arc,5)
    beam((x,6.45,0),(0,8.75,0),.28,navy,6)
    beam((x,6.45,-.28),(0,8.75,-.28),.05,amber)
    beam((x,8.05,0),(0,8.75,0),.2,slate)
    beam((x,8.27,0),(0,8.97,0),.125,snow)
    for k in range(5):
        u=(k+.5)/5
        solid((x*u,8.7-u*.71,-.08),[(-.28-rng.uniform(.1,.74),.012,.012),(0,.122,.122)],frost,5)
beam((0,6.33,0),(0,9,0),.06,amber)
solid((0,5.9,0),[(-.7,.74,.74),(-.47,.53,.53),(.38,.43,.43),(.58,.17,.17)],copper,12)
drum((0,5.25,0),.12,.74,amber,12)
drum((0,5.01,0),.36,.18,shine,8)
for j in range(4):
    drum(((j-1.5)*1.36,1.42,.51),.41,.14,slate,8)
cut("bellBay",21,0)

# Outer strata of blue ice, capped with wind packed snow.
for k in range(11):
    x= rng.uniform(-3.8,3.8)
    z=rng.uniform(-2,2)
    h=rng.uniform(4,12)
    radius=rng.uniform(.75,2.15)
    tilt=Matrix.Rotation(rng.uniform(-.27,.27),3,'Z')
    solid((x,0,z),[(-5,radius*1.23,radius*1.22),(h*.63,radius,radius),(h,.045,.045)],rng.choice([aqua,slate,ice,'579db100']),5,tilt)
    solid((x,0,z),[(h*.66,radius*.985,radius*.985),(h+.29,.015,.015)],snow,5,tilt)
cut("bellIce",29,0)

# Live mechanism. The faces are separate from the rotating brass gimbals.
for y,h,r,c in [(.16,.32,2,deep),(.36,.14,1.95,amber),(.55,.29,1.71,slate),(.76,.09,1.66,arc),(.89,.16,1.43,navy)]:
    drum((0,y,0),h,r,c,16)
for i in range(8):
    a=i*tau/8
    beam(pt(a,1.36,.44),pt(a,1.64,1.43),.176,copper,6)
    beam(pt(a,1.64,1.43),pt(a,1.46,1.85),.096,amber,6)
    drum(pt(a,1.64,1.45),.25,.2,frost,6)
cut('bellStand',17,12)
for r,w,c in [(1.97,.118,amber),(2.19,.072,copper),(1.84,.029,arc)]:
    for j in range(56):beam(pt(j*tau/56,r),pt((j+1)*tau/56,r),w,c,6)
for j in range(24):
    a=j*tau/24
    beam(pt(a,1.97),pt(a,2.61 if j%3==0 else 2.31),.095,pearl,6)
    if not j%3:
        drum(pt(a,2.53),.41,.154,arc,6)
        beam(pt(a-.085,2.19),pt(a,2.66),.043,copper,5)
        beam(pt(a+.085,2.19),pt(a,2.66),.043,copper,5)
cut("bellGear",24,12)
solid((0,0,0),[(-1.82,.018,.018),(-.26,.96,.96),(.58,.89,.89),(1.83,.018,.018)],arc,8)
for i in range(8):
    a=i*tau/8
    p=pt(a,.98,-.26);q=pt(a,.91,.58)
    beam((0,-1.82,0),p,.063,copper)
    beam(p,q,.054,amber)
    beam(q,(0,1.83,0),.057,copper)
    drum(pt(a,.98,.14),.29,.146,shine,6)
for s in (-1,1):
    solid((0,s*1.68,0),[(-.33,.33,.33),(0,.55,.55),(.29,.32,.32)],amber,8)
cut("bellGem",31,13)
for j in range(9):
    a=tau*j/9
    p=pt(a,1.35)
    beam(p,pt(a,1.31,2.4),.095,frost,5)
    beam(pt(a,1.31,2.4),pt(a,.11,3.5),.108,ice,5)
    solid(p,[(0,.39,.39),(.54,.346,.346),(1+j%3*.29,.013,.013)],ice,5)
    for y in (.38,2.42):
        beam(pt(a,1.34,y),pt(a+tau/9,1.34,y),.078,amber)
solid((0,3.7,0),[(-.5,.02,.02),(0,.46,.46),(.61,.03,.03)],flare,6)
cut("bellCage",35,13)
finish("Belfry")
