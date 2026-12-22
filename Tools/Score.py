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

# Bowstring release, crystalline frost, a rising warning and the comet's approach.
t=clock(.87)
snap=(note(t,269+74*np.exp(-t*35))+.42*note(t,553)) * np.exp(-18*t)
save('string',snap+.46*wind(t,1460,4500)*np.exp(-28*t)+.32*wind(t,120,1150)*np.exp(-170*(t-.108)**2))
t=clock(1.35)
ice=wind(t,1200,4700)*.29*np.exp(-8*t)
for i in range(15):
    local=t-rng.uniform(.015,.24)
    ice+=.235*note(local,rng.uniform(1660,5300))*np.exp(-9*abs(local))*np.clip(local*270,0,1)
save('frost',ice)
t=clock(1.26)
warning=(.81*note(t,61+26*t)+.37*note(t,94+35*t)+wind(t,140,740)*.38)
save('rumble',warning*(.45+t*.46)*np.clip(t*9,0,1))
tail=(note(t,873-316*t)+.59*note(t,1309-474*t)+1.1*wind(t,230,2290))*(.15+t**2)
save('comet',[tail*.86+wind(t,575,4200)*.26*t for _ in range(2)])

# Festival cues. A rising whistle, the initial crack, then a delayed stereo tail.
t=clock(1.04)
save('rocket',(wind(t,930,2670)*.29+note(t,513+410*t+.94*note(t,8))*.4+note(t,1026+820*t)*.09)*np.sin(t*np.pi/1.04)**1.65)
t=clock(2.8)
crack=wind(t,85,210)*np.exp(-6.5*t)+wind(t,650,3900)*np.exp(-32*t)*1.6
crack+=note(t,46+58*np.exp(-16*t))*np.exp(-3.8*t)*1.2
shell=[]
for channel in range(2):
    tail=wind(t,160,740)*np.exp(-2.4*t)*.47
    hiss=wind(t,2290,6200)
    for at in rng.uniform(.076,1.23,53):
        tail+=hiss*.17*np.exp(-105*np.abs(t-at))
    shell.append(crack+tail+.22*np.roll(crack,int(sr*(.18+.045*channel))))
save('bloom',shell,.86)
# Daytime swallow calls with a curved frequency sweep.
t=clock(1.37)
song=0*t
for at,dur,base,rise in [(0,.135,2570,610),(.161,.105,2820,-340),(.334,.184,2300,1120),(.624,.262,3220,-580)]:
    v=np.clip((t-at)/dur,0,1)
    song+=np.sin(np.pi*v)**1.7*np.sin(2*np.pi*dur*(v*base+rise*v*v/2)+.84*np.sin(v*17))
save('swallows',[song,.78*np.roll(song,7)])

# Three layers of ringing metal and a short stereo reflection for a timed counter.
t=clock(1.3)
ring=sum(note(t,hz)*np.exp(-damp*t)*amp for hz,damp,amp in
         [(723,4,.66),(1085,4.8,.48),(1931,7,.22),(2917,12,.14)])
air=wind(t,560,4800)*np.exp(-54*(t-.127)**2)
save('perfect',[ring+.44*air,ring*.51+.36*np.roll(ring,1013)+.52*air])
thud=wind(t,148,881)*np.exp(-15*t)+1.1*note(t,59+98*np.exp(-24*t))*np.exp(-7*t)
save('finisher',thud+ring*.52+wind(t,2600,4900)*np.exp(-36*t)*.87)
save('riposte',[.87*thud+ring*.35+.43*np.roll(ring,k)+.37*wind(t,950,2900)*np.exp(-7*t) for k in (3384,5147)])

# Silver lyre with a short unison string and sympathetic octave.
t=clock(2.8)
x=sum((note(t,293.665*n+.047*n*n)+.54*note(t,294.21*n))*np.exp(-(1.75+n*.618)*t)/n**1.29 for n in range(1,9))
x+=.04*wind(t,633,3600)*np.exp(-96*t)
save('harp',[x+.16*np.roll(x,3792),x+.18*np.roll(x,5336)])
chime('song',[293.665,440,587.33,367.08,440,880,1174.66])
t=clock(.93)
x=wind(t,196,890)*np.exp(-38*t)+note(t,94)*np.exp(-23*t)
a=np.maximum(0,t-.52)
x+=(a>0)*(note(a,118)+.56*wind(t,155,600))*np.exp(-20*a)
x+=.21*note(t,368+18*np.sin(t*7))*np.sin(np.pi*np.minimum(1,t/.54))**2
save('door',x)
t=clock(2.24)
phi=2*np.pi*np.cumsum(365+116*np.sin(t*2.35)+7*np.sin(t*19)+88*t)/sr
x=(np.sin(phi)+.21*np.sin(2*phi)+.067*np.sin(3.03*phi))*np.sin(np.pi*t/2.24)**2*np.exp(-.71*t)
save('whale',[x+.26*np.roll(x,6901),x+.18*np.roll(x,5225)])
t=clock(8)
s=.16*wind(t,104,383)+.04*wind(t,1900,5400)
for k in range(92):
    j=rng.integers(0,len(t)-3201)
    a=t[:3200]
    s[j:j+3200]+=rng.uniform(.16,1.16)*rng.normal(size=3200)*np.exp(-rng.uniform(46,310)*a)
save('fire',[s,.69*s+.44*np.roll(s,4531)],.62)
