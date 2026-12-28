"""Create the sonar impulse and winch latch, stereo PCM at 32 kHz."""
from pathlib import Path
import wave
import numpy as np
root=Path(__file__).resolve().parents[1]/'Content'/'Sound'
rate=32000
rng=np.random.default_rng(58012)
def write(name, signal):
    stereo=np.stack([signal,signal],axis=1)
    for channel in range(2):
        for j in range(32):
            delay=int(rate*rng.uniform(.034,.49))
            stereo[delay:,channel]+=rng.choice([-1,1])*.123*np.exp(-delay/rate*4)*signal[:-delay]
    pcm=(stereo*24800/np.max(np.abs(stereo))).round().astype('<i2')
    with wave.open(str(root/(name+'.wav')),'wb') as f:
        f.setparams((2,2,rate,0,'NONE','not compressed'))
        f.writeframes(pcm.tobytes())
def noise(n,k):
    return np.convolve(rng.normal(size=n),np.ones(k)/np.sqrt(k),'same')
t=np.arange(int(1.74*rate))/rate
echo=np.zeros_like(t)
for delay in [0,.237,.513,.796]:
    a=np.maximum(t-delay,0)
    carrier=np.sin(2*np.pi*(765*a+6.5*(1-np.exp(-a*24))))
    echo+=carrier*np.exp(-a*7.8-delay*3.4)*(1-np.exp(-a*490))
echo+=noise(len(t),110)*np.exp(-t*14)*.18
write('bayPing',echo)
t=np.arange(int(.98*rate))/rate
latch=np.zeros_like(t)
for i in range(10):
    a=np.maximum(0,t-i*.023-i*i*.00064)
    latch+=(.45*noise(len(t),3)+noise(len(t),24))*np.exp(-113*a)*(1-np.exp(-1350*a))*(.47 if i<9 else 1)
    if i==9:
        for f in [182,347,975,1530]:
            latch+=.55*np.sin(2*np.pi*f*a)*np.exp(-a*16)
write('bayHook',latch)
