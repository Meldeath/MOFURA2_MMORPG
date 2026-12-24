"""Original garden soundscape and three cut-glass sounds, generated at 32 kHz."""
import wave
from pathlib import Path
import numpy as np

root = Path(__file__).resolve().parents[1] / 'Content' / 'Sound'
root.mkdir(exist_ok=True)
sr = 32000
rng = np.random.default_rng(4526)
tau = 2 * np.pi

def canvas(length):
    return np.zeros((int(length*sr), 2))

def note(track, start, hz, gain, decay, pan, attack=.006, glass=True):
    t = np.arange(round(6*decay*sr))/sr
    x = np.zeros_like(t)
    partials = [(1, 1), (2.009,.21), (2.724,.14), (4.076,.08)] if glass else [(1,1),(1.003,.51),(2,.11),(3,.04)]
    for ratio, level in partials:
        x += level*np.sin(tau*hz*ratio*t)*np.exp(-t*ratio**.65/decay)
    x *= gain*(1-np.exp(-t/attack))
    # Wrap the tails around the boundary of the ambient loop.
    for offset, scale, stereo in [(0,1,pan),(.153,.18,1-pan),(.366,.11,.6),(.529,.073,.2)]:
        i = int((start+offset)*sr)
        data = (x*scale)[:,None]*np.sqrt([1-stereo,stereo])
        if len(track)==28*sr:
            i %= len(track)
            n = min(len(data),len(track)-i)
            track[:len(data)-n] += data[n:]
        else:
            n = max(0,min(len(data),len(track)-i))
        track[i:i+n] += data[:n]

def save(name, track, volume):
    if name != 'grove':
        track[-sr//4:] *= np.linspace(1,0,sr//4)[:,None]
    data = np.rint(track * (32700 * volume / abs(track).max())).astype('<i2')
    with wave.open(str(root / (name+'.wav')), 'wb') as f:
        f.setparams((2,2,sr,len(data),'NONE','PCM'))
        f.writeframes(data.tobytes())

bed = canvas(28)
for i, chord in enumerate([(0,7,14,16),(-5,7,11,14),(-3,4,12,16),(-5,2,9,14)]):
    for j, semis in enumerate(chord):
        note(bed, i*7+j*.21, 146.832*2**(semis/12),.44/(1+j*.36),3.73,.25+.17*j,1.46,False)
    for j, semis in enumerate([[19,26,28],[23,19,14],[24,28,31],[26,21,19]][i]):
        note(bed,i*7+.43+[0,1.57,4.15][j],146.832*2**(semis/12),.064,1.84,rng.uniform(.1,.9),.094)
for _ in range(55):
    note(bed,rng.uniform(0,28),rng.choice([880,1174.66,1318.51,1760]),.011,.53,rng.uniform(.1,.9),.049)
save('grove',bed,.61)

for connected in (False,True):
    x = canvas(3.4 if connected else 1.44)
    for j, start in enumerate([0,.051,.098,.164,.247,.357]):
        note(x,start,440-27*j,.29,.018,.31+.07*j,.0007)
        i=int(sr*start)
        x[i:i+980] += (rng.normal(size=980)*.07*np.exp(-np.arange(980)/155))[:,None]
    note(x,.355,587.33,.17,.28,.5)
    if connected:
        note(x,.42,880,.25,.52,.32)
        note(x,.59,1174.66,.15,.68,.68)
    save('align' if connected else 'facet',x,.81 if connected else .68)

bloom = canvas(6.25)
for i,s in enumerate([-12,0,7,12,16,21,26,28,31,36]):
    note(bloom,.36+.116*i,293.665*2**(s/12),.81/(1+i*.26),1.37,.5+.34*np.sin(i*1.8),.18 if i<4 else .016,i>=4)
save('resonance',bloom,.89)

