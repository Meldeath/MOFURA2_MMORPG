"""Original stereo ambience and effects. Python 3 + NumPy."""
from pathlib import Path
import wave
import numpy as np

out=Path(__file__).resolve().parents[1]/'Content'/'Sound'
out.mkdir(exist_ok=True)
rng=np.random.default_rng(52)
sr=32000
def clock(seconds):
    return np.arange(int(sr*seconds))/sr
def note(t,f):
    return np.sin(2*np.pi*f*t)
def wind(t,lo,hi):
    f=np.fft.rfftfreq(len(t),1/sr)
    spectrum=np.fft.rfft(rng.normal(size=len(t)))
    spectrum*=np.exp(-((f-lo)/(hi-lo))**2)*np.minimum(1,f/max(1,lo))
    x=np.fft.irfft(spectrum,len(t))
    return x/np.std(x)
def save(name,x,vol=.74):
    x=np.array(x)
    if x.ndim==1:x=np.stack((x,x))
    x[:,-640:]*=np.linspace(1,0,640)
    x[:,:74]*=np.linspace(0,1,74)
    data=(x.T*(32760*vol/np.abs(x).max())).astype('<i2')
    with wave.open(str(out/(name+'.wav')),'wb') as w:
        w.setparams((2,2,sr,len(data),'NONE','PCM'))
        w.writeframes(data.tobytes())
def chime(name,chord):
    t=clock(2.1)
    x=t*0
    for i,f in enumerate(chord):
        a=t-.118*i
        x+=(note(a,f)+.38*note(a,2.002*f)+.145*note(a,4.013*f))*np.exp(-3*a)*np.minimum(np.maximum(a,0)*180,1)
    save(name,x)
chime('accept',[392,587.33,784,987.77])
chime('mend',[329.63,392,493.88,659.25,987.77])
chime('menu',[523.25,784])
t=clock(.56)
save('step',wind(t,135,620)*np.exp(-26*t)+.38*wind(t,2000,7200)*np.exp(-22*t))
save('hoof',note(t,128-79*t)*np.exp(-36*t)+.51*wind(t,800,2100)*np.exp(-44*t)+.64*wind(t,129,340)*np.exp(-25*abs(t-.115)))
save('slash',wind(t,1450,5500)*np.exp(-180*(t-.132)**2)+1.6*wind(t,125,510)*np.exp(-144*(t-.16)**2)+.6*note(t,1600-770*t)*np.exp(-12*t))
t=clock(1.5)
save('impact',note(t,47+140*np.exp(-36*t))*np.exp(-7*t)+wind(t,87,527)*np.exp(-13*t)+.24*wind(t,1720,3830)*np.exp(-28*t))
save('nova',wind(t,127,836)*np.exp(-6*t)+.36*wind(t,2300,6100)*np.exp(-3*t)+1.26*note(t,50+142*np.exp(-20*t))*np.exp(-3.1*t))
save('bolt',note(t,987*np.exp(-4*t))*np.exp(-5*t)+.42*note(t,1320+440*t)*np.exp(-5*t)+.52*wind(t,460,3610)*np.exp(-4*t))
save('glide',wind(t,140,830)*np.exp(-22*(t-.31)**2)+.27*wind(t,770,3500)*np.exp(-2*t))
t=clock(12)
save('river',[wind(t,320,3600)+.64*wind(t,100,390) for _ in range(2)])
t=clock(48)
music=np.stack([wind(t,128,495)*.037 for _ in range(2)])
def add(x,pos,pan):
    i=(int(sr*pos)+np.arange(len(x)))%len(t)
    music[0,i]+=x*(1-pan)
    music[1,i]+=x*(1+pan)
def hz(m):return 440*2**((m-69)/12)
for j,chord in enumerate([(50,57,62,66),(45,52,61,64),(47,54,62,66),(43,50,59,62),(40,47,55,62),(43,50,59,66),(45,52,59,64),(45,52,61,69)]):
    for k,m in enumerate(chord):
        a=clock(8)
        f=hz(m)
        pad=(note(a,f)+.53*note(a,f*1.004)+.25*note(a,2*f))*.16*np.sin(np.pi*a/8)**1.7
        add(pad,j*6-1+k*.04,rng.uniform(-.47,.47))
    for k in range(8):
        if rng.random()<.26:continue
        a=clock(3.6)
        f=hz(chord[[0,1,2,3,1,2,3,1][k]]+12)
        x=(note(a,f)+.34*note(a,2*f)+.15*note(a,3*f))*.35*np.minimum(a*60,1)*np.exp(-2.1*a)
        add(x,j*6+.75*k,rng.uniform(-.58,.58))
        add(x*.21,j*6+.75*k+.382,.39)
    for k in range(4):
        a=clock(.47)
        add(note(a,rng.uniform(1630,2650)+580*a+119*note(a,3))*.036*np.sin(a*np.pi/.47)**3,j*6+.25*k,.52)
save('haven',music,.66)
