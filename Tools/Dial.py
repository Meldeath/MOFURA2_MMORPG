"""Stereo brass detent and the air displaced by unfolding glass leaves."""
from pathlib import Path
import wave
import numpy as np

rng = np.random.default_rng(8129)
rate = 32000
root = Path(__file__).resolve().parents[1] / "Content" / "Sound"

def store(name, data):
    pcm=np.rint(data*25800/np.max(np.abs(data))).astype('<i2')
    with wave.open(str(root / (name+".wav")),"wb") as f:
        f.setparams((2,2,rate,0,"NONE","not compressed"))
        f.writeframes(pcm.tobytes())

def air(n, size):
    return np.convolve(rng.standard_normal(n),np.ones(size)/np.sqrt(size),'same')

def tooth():
    n=int(.53*rate)
    t=np.arange(n)/rate
    snap=np.zeros(n)
    for a,g in ((.004,.6),(.038,.27),(.094,1.0),(.112,.41)):
        age=np.maximum(0,t-a)
        scrape=(1-np.exp(-age*2800))*np.exp(-age*104)
        snap+=scrape*g*(air(n,2)*.49+air(n,22)+air(n,144)*.71)
    snap+=air(n,8)*np.maximum(0,np.sin(np.pi*np.minimum(t/.102,1)))*.093
    return snap

def room(x):
    y=np.stack([x,x],axis=1)
    for j in range(2):
        for k in range(42):
            d=rng.uniform(.017,.46)
            delay=int(rate*d)
            y[delay:,j]+=x[:-delay]*rng.choice([-1,1])*.146*np.exp(-d*8.6)
    return y
store("ratchet",room(tooth()))
n=int(5.57*rate)
t=np.arange(n)/rate
ripple=air(n,117)*.64+air(n,39)*.37
out=np.zeros((n,2))
for j in range(2):
    wind=ripple+air(n,11)*.18+air(n,58)*.39
    for k in range(3):
        f=np.clip((t-k*.85)/2.96,0,1)
        out[:,j]+=wind*np.sin(f*np.pi)**3*(.47+.15*np.sin(13*t+j))
    for k in range(30):
        f=rng.uniform(.09,3.26)
        i=int(f*rate)
        clink=tooth()*.56
        out[i:i+len(clink),j]+=clink
out+=room(ripple*.38*np.sin(np.pi*t/t[-1])**2)
store("unfold",out)
