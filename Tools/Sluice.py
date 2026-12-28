"""Water lift, grinding stone and chamber reflections. Stereo PCM, no samples."""
from pathlib import Path
import numpy as np
import wave
rng=np.random.default_rng(871417)
rate=32000
n=int(rate*3.56)
t=np.arange(n)/rate
def noise(w):
    return np.convolve(rng.standard_normal(n), np.ones(w)/w**.5, mode='same')
def impact(at,tau):
    u=np.maximum(0,t-at)
    return (1-np.exp(-u*781))*np.exp(-u/tau)
def slide(start,d):
    return np.clip((t-start)/d,0,1)
# Twin winches engage, the blocks scrape until the stop at 1.65 seconds.
common=noise(194)*.48+noise(76)*.31
signals=[]
for side in (0,1):
    body=common+.32*noise(211)
    surge=(.43*noise(38)+.19*noise(16)+.31*body)*slide(0,.047)*(1-slide(.18,.44))
    drag=slide(.41,.29)*(1-slide(1.44,.21))
    grind=drag*(body*.59+.117*noise(34)+.067*noise(9))*(.8+.19*noise(703))
    knocks=0
    for when,gain in ((.44,.79),(.56,.44),(1.645,1.12),(1.732,.51)):
        knocks+=gain*impact(when+.007*side,.174)*(body+.31*noise(39)+.081*noise(9))
    for j in range(23):
        knocks+=impact(rng.uniform(.47,1.67),.032)*noise(21)*rng.uniform(.08,.28)
    dry=surge+grind+knocks
    wet=dry.copy()
    for i in range(52):
        dt=rng.uniform(.04,1.19)
        delay=round(dt*rate)
        wet[delay:]+=dry[:-delay]*rng.choice((-1,1))*.24*np.exp(-dt*2.5)
    signals.append(wet)
pcm=np.stack(signals,axis=1)
pcm=np.round(pcm*27000/np.abs(pcm).max()).astype('<i2')
with wave.open(str(Path(__file__).resolve().parents[1]/'Content/Sound/sluice.wav'),'wb') as out:
    out.setparams((2,2,rate,0,'NONE','not compressed'))
    out.writeframes(pcm.tobytes())
