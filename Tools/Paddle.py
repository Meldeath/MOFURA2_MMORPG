"""Short stereo splash from a paddle leaving the river. No external samples."""
import wave
from pathlib import Path
import numpy as np

rate=32000
n=int(.61*rate)
t=np.arange(n)/rate
rng=np.random.default_rng(41390)
def spray(width):
    a=rng.standard_normal(n)
    return np.convolve(a,np.ones(width)/np.sqrt(width),mode="same")
shared=spray(86)
stereo=[]
for k in range(2):
    wet=(shared*.53+spray(18)*.25+spray(6)*.18)*(1-np.exp(-110*t))*np.exp(-12*t)
    # A low turbulent slap followed by small sheets breaking into drops.
    for _ in range(53):
        age=t-rng.exponential(.071)
        fade=rng.uniform(.004,.061)
        env=np.maximum(age,0)/fade
        wet+=(spray(int(rng.integers(3,23)))-.4*spray(46))*env*np.exp(-env*2)*rng.uniform(.13,.56)
    wet*=np.clip((.61-t)*10,0,1)
    stereo.append(wet)
audio=np.stack(stereo,axis=1)
audio=np.round(audio*24900/np.abs(audio).max()).astype('<i2')
with wave.open(str(Path(__file__).resolve().parents[1]/'Content/Sound/paddle.wav'),'wb') as out:
    out.setparams((2,2,rate,0,'NONE','not compressed'))
    out.writeframes(audio.tobytes())
