"""The eastern continent is a volcanic crescent. Input and output coordinates are local metres."""
import numpy as np

def relief(x,z,ease,noise,hill):
    # Landfall, capital, southern desert, lagoon, salt terraces, basalt, caldera, pinnacles, gardens.
    towns=[(-2640,-304),(-1032,272),(-1316,-2268),(616,-2700),(2452,-1456),
           (2772,572),(980,2352),(-1160,2736),(-2456,1448)]
    sea=noise(1210)
    plateau=noise(546)
    ribs=noise(172)
    grain=noise(71)
    pebbles=noise(25)
    xx=x+154*plateau+29*grain
    zz=z+140*sea+47*ribs
    edge=np.hypot((xx-105)*1.05,zz*.982)
    h=116+38*sea+49*plateau+15*ribs+4.7*grain+1.05*pebbles
    # Stepped sandstone mesas to the west, wind-cut crescent dunes to the south.
    mesas=hill(-2040,1232,1673,1957)
    h+=mesas*(222*ease((plateau+.16+.23*ribs)/.20)+141*ease((ribs+.12*grain-.33)/.23)+66)
    dunes=hill(-1150,-2450,1320,853)
    h+=dunes*(46+28*np.sin(.026*zz+.012*xx+1.23*plateau)+9*np.sin(.056*z+.019*x+3.6*ribs))
    # Shield volcano, concentric rim and the eroded eastern ridge.
    d=np.hypot(xx-772,zz-2288)
    h+=957*np.exp(-(d/1118)**2)+243*np.exp(-((d-553)/222)**2)-562*np.exp(-(d/323)**2)
    h+=hill(2220,1090,1030,1686)*(254+250*ease((ribs+.53*plateau+.21)/.33)+35*grain)
    h+=hill(-912,2312,1394,1294)*(156+202*ease((ribs+.17)/.29))
    bay=np.hypot((xx-1106)*.99,(zz+150)*1.19)
    h-=340*ease((1962-bay)/1240)
    h-=201*hill(1928,-958,530,655)
    h-=232*hill(2384,-2355,586,1277)
    h+=220*hill(1076,-260,390,357)
    h+=70*hill(2468,-1456,493,571)
    # Carve a meandering strait to the south and a canyon below the harbour.
    channel=np.abs(xx-(1600+317*np.sin(z*.0027)))
    h-=ease((249-channel)/203)*ease((-700-z)/670)*(107+np.maximum(h,0)*.8)
    h-=hill(-2220,675,1435,803)*269*ease((271-np.abs(zz-717-183*np.sin(x*.004)))/164)
    h+=152*hill(-2472,-348,381,467)
    h=h*(1-ease((edge-2870)/827))-ease((edge-3000)/757)*106
    # Keep an open sea even on the windward edge. Tile seams are under water.
    h-=ease((-x-2800)/607)*195
    h=np.maximum(-110,h)
    for a,b in towns:
        h+=max(0.,57.-float(h[round((b+4096)/4),round((a+4096)/4)]))*hill(a,b,385,332)
    h=np.maximum(-110,h)
    # A broad shelf and a descending street from the western landing to the first chest.
    terrace=ease((211-np.hypot((x+2568)*.86,(z+295)*1.28))/103)
    h+=(419-.093*np.maximum(0,x+2600)+2.25*grain-h)*terrace
    links=[(0,1),(0,2),(0,8),(1,8),(1,7),(1,2),(2,3),(3,4),(4,5),(5,6),(6,7),(7,8)]
    initial={1:(-2340,-808),3:(-2556,-256),6:(-2452,-352),8:(-2260,-116)}
    return towns,xx,zz,h,links,initial
