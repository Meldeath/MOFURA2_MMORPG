"""A 36-second original score and synchronized airship sounds, no samples."""
import wave
from pathlib import Path
import numpy as np

sr = 32000
tau = np.pi*2
rng = np.random.default_rng(3608)
t = np.arange(36*sr)/sr
mix = np.zeros((len(t),2))

def place(signal, start, amplitude, pan=.5):
    offset = round(sr*start)
    n=min(len(signal),len(t)-offset)
    if n>0:
        mix[offset:offset+n] += signal[:n,None]*amplitude*np.sqrt([1-pan,pan])

def voice(note,start,length,volume,pan,kind):
    x = t[:round(length*sr)]
    phase = tau*x*440*2**((note-69)/12)
    if kind=="strings":
        p=phase+.12*np.sin(30*x)
        sig=np.sin(p)+.37*np.sin(p*1.997)+.32*np.sin(p*1.005)+.23*np.sin(2.992*p)
        sig*=np.sin(np.pi*x/length)**1.1
    elif kind=="bell":
        sig=sum(g*np.sin(phase*h)*np.exp(-d*x) for h,g,d in
                [(1,1,1.72),(2.009,.52,2.2),(3.011,.22,4.3),(5.036,.14,6.13)])
        sig*=1-np.exp(-x*340)
    elif kind=="reed":
        p=phase+.09*np.sin(30*x)*np.minimum(1,x*5)
        sig=(np.sin(p)+.31*np.sin(2*p)+.13*np.sin(3*p))*np.sin(np.pi*x/length)**.54
    else:
        sig=(np.sin(phase)+.4*np.sin(phase*2.002)+.19*np.sin(phase*3.01))*(1-np.exp(-210*x))*np.exp(-4.6*x/length)
    sig*=np.minimum(1, (length-x)*37)
    place(sig,start,volume,pan)
    place(sig,start+.179,volume*.13,1-pan)
    place(sig,start+.358,volume*.053,pan)

# 24 bars in 3/4. Four bars align with one camera movement.
chords = [(38,45,54,57),(35,42,50,54),(31,38,47,54),(33,40,49,52),
          (38,45,54,57),(42,49,57,61),(31,38,47,54),(33,40,49,52),
          (35,42,50,54),(38,45,50,57),(31,38,47,54),(33,40,49,52),
          (31,38,47,54),(38,45,50,54),(40,47,55,59),(33,40,49,52),
          (35,42,50,54),(31,38,47,54),(38,45,54,57),(33,40,49,52),
          (31,38,47,54),(33,40,49,52),(38,45,54,57),(38,45,50,54)]
tune = [(69,74),(73,71),(67,71),(69,64),(66,69),(73,76),(78,79),(76,73),
        (74,71),(69,66),(67,71),(69,73),(74,79),(78,74),(76,71),(73,69),
        (71,74),(79,78),(74,69),(73,76),(74,71),(69,73),(74,69),(62,None)]
for bar,(bass,fifth,third,top) in enumerate(chords):
    at=1.5*bar
    for i,n in enumerate([bass,fifth,third,top]):
        voice(n,max(0,at-.275)+i*.031,2.17,.132 if i==0 else .076,.23+i*.165,"strings")
    for j,n in enumerate([bass+12,third,top,third+12,top,third]):
        voice(n,at+.25*j,1.11,.089 if j%3==0 else .06,.72,"harp")
    for i,n in enumerate(tune[bar]):
        if n:
            voice(n,at+i*.941,1.05 if i==0 else .61,.096,.41,"reed")
            if i==0:
                voice(n+12,at,2.01,.055,.22 if bar%2 else .69,"bell")

# Bell strokes, departure steam, propeller pulse, and a wide filtered slipstream.
for instant,pitch in [(.37,78),(1.11,74),(32.44,74),(33.22,78),(34,81)]:
    voice(pitch,instant,2.9,.143,.65,"bell")
for instant in [1.84,31.54]:
    x=t[:int(2.17*sr)]
    hiss=rng.normal(size=len(x))
    hiss=np.convolve(hiss,np.ones(10)/10,'same')
    place(hiss*np.sin(np.pi*x/2.17)**2,instant,.089,.72)
prop=87*t*tau/36-48*np.sin(t*tau/36)
hull=(np.sin(18*prop)+.48*np.sin(36*prop+.52)+.17*np.sin(54*prop))*(1+.31*np.sin(3*prop))
place(hull,0,.039,.5)
for channel in range(2):
    noise=rng.normal(size=len(t))
    air=np.convolve(noise,np.hanning(89)/8,'same')
    air*=.039+.017*np.sin(t*1.32+channel)+.012*np.sin(3*prop)
    place(air,0,1,.16+channel*.68)

mix*=np.minimum(1,t/.51)[:,None]*np.minimum(1,(36-t)/1.23)[:,None]
mix=np.tanh(mix*1.42)
pcm=np.rint(mix*.801*32767/np.max(abs(mix))).astype('<i2')
out=Path(__file__).resolve().parents[1]/'Content'/'Sound'/'starwind.wav'
with wave.open(str(out),'wb') as f:
    f.setparams((2,2,sr,len(t),'NONE','PCM'))
    f.writeframes(pcm.tobytes())
print(out.name, len(t), 'frames', np.round(np.std(pcm,axis=0)))

