"""Six 7-second phrases, in 6/8. All envelopes and timbres are synthesized."""
from pathlib import Path
import numpy as np
import wave

sr = 32000
rng = np.random.default_rng(70123)
root = Path(__file__).resolve().parents[1] / "Content" / "Sound"
root.mkdir(exist_ok=True)
tau = 2*np.pi

def blank(duration):
    return np.zeros((round(sr*duration),2))

def write(name, x, gain):
    if name != "midwinter":
        tail = min(len(x)//4,sr//3)
        x[-tail:] *= np.linspace(1,0,tail)[:,None]
    pcm = np.rint(32670*gain*x/np.max(abs(x))).astype("<i2")
    with wave.open(str(root/(name+".wav")), "wb") as f:
        f.setparams((2,2,sr,len(x),"NONE","PCM"))
        f.writeframes(pcm.tobytes())

def lay(song,x,at,pan=.5,volume=1):
    offset = round(at*sr)%len(song)
    samples = x[:,None]*np.sqrt([1-pan,pan])*volume
    n = min(len(samples),len(song)-offset)
    song[offset:offset+n] += samples[:n]
    if len(song)==42*sr:
        song[:len(x)-n] += samples[n:]

def timbre(song,note,at,duration,amp,pan,voice):
    t = np.arange(round(sr*duration))/sr
    phase = tau*440*2**((note-69)/12)*t
    if voice=="celesta":
        x = np.sin(phase)+.36*np.sin(2.003*phase)*np.exp(-t*5)+.17*np.sin(3.975*phase)*np.exp(-t*7)
        x *= (1-np.exp(-t*171))*np.exp(-t*5/duration)
    elif voice=="strings":
        x = np.sin(phase+.06*np.sin(t*29))+.38*np.sin(phase*1.004)+.17*np.sin(phase*2.003)
        x *= np.sin(np.pi*t/duration)**1.67
    else:
        x = np.sin(phase+.042*np.sin(phase*4.12))+.46*np.sin(2.01*phase)+.31*np.sin(phase*2.72)
        x *= np.exp(-t*5/duration)*(1-np.exp(-t*422))
    x *= np.minimum(1,(duration-t)*70)
    for delay,p,v in [(0,pan,1),(.17,1-pan,.131),(.413,.5,.09)]:
        lay(song,x,at+delay,p,amp*v)

music = blank(42)
eighth = 7/24
# A repeating, then answering phrase over moving bass notes.
melodies = [(76,79,81,83,79,76,74,72),(74,76,79,81,83,81,79,74),
            (72,76,79,84,83,79,76,74),(71,74,76,79,76,74,71,67),
            (69,72,76,81,79,76,79,83),(81,79,74,72,71,67,69,72)]
chords = [(48,55,60,64),(43,50,59,62),(45,52,60,64),
          (40,47,55,59),(41,48,57,60),(43,50,55,59)]
for k,chord in enumerate(chords):
    for j,note in enumerate(chord):
        timbre(music,note-12 if j==0 else note,k*7+j*.05,8.33,.108 if j==0 else .069,.29+j*.157,"strings")
    for j in range(24):
        n = chord[[0,1,2,3,2,1][j%6]]
        timbre(music,n,7*k+j*eighth,1.29,.136 if j%6==0 else .063,.61,"celesta")
    for j,(beat,note) in enumerate(zip([0,3,5,6,10,12,15,18],melodies[k])):
        timbre(music,note,7*k+beat*eighth,2.16,.137 if j%2==0 else .115,.37,"celesta")
        if j in (0,3,7):
            timbre(music,note+12,7*k+beat*eighth+.034,2.97,.037,.731,"bells")
write("midwinter",music,.71)

chime=blank(4.17)
for i,n in enumerate([84,88,91,96,100]):
    timbre(chime,n,.117*i+.016*i*i,2.87,.31-.028*i,.18+.152*i,"bells")
write("windchime",chime,.69)
bells=blank(2.34)
for i,t0 in enumerate([0,.082,.26,.378,.614,.989,1.1,1.325,1.441]):
    for j in (91,98,103):
        timbre(bells,j+rng.uniform(-.58,.58),t0+rng.uniform(.002,.018),.346,.225,.24+i*.057,"bells")
write("sleigh",bells,.61)

step=blank(.61)
for ch in range(2):
    t=np.arange(len(step))/sr
    for i in range(44):
        delta=t-rng.exponential(.055)
        noise=rng.normal(size=len(t))
        n=int(rng.integers(4,31))
        x=np.convolve(noise,np.ones(n)/n,mode='same')
        step[:,ch] += x*np.exp(-np.abs(delta)*rng.uniform(21,367))
    step[:,ch] += .381*np.sin(2*np.pi*(134-122*t)*t)*np.exp(-t*25)
    step[:,ch] *= 1-np.exp(-t*330)
write("snowstep",step,.785)
