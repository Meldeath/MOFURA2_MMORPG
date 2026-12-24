"""Generate seamless stereo ambience for the valley and a bronze gate bell."""
from pathlib import Path
import wave
import numpy as np

root = Path(__file__).resolve().parents[1] / 'Content' / 'Sound'
root.mkdir(exist_ok=True)
rate = 32000
rng = np.random.default_rng(9157)
def each(name, tracks, level):
    data = np.column_stack(tracks)
    data = np.rint(data * (32700 * level / np.max(np.abs(data)))).astype('<i2')
    with wave.open(str(root / (name + '.wav')), 'wb') as stream:
        stream.setparams((2, 2, rate, len(data), 'NONE', 'PCM'))
        stream.writeframes(data.tobytes())
def texture(t, centre, spread):
    f = np.fft.rfftfreq(len(t), 1/rate)
    band = np.exp(-((f-centre)/spread)**2)*np.minimum(1, f/centre)
    y = np.fft.irfft(np.fft.rfft(rng.standard_normal(len(t))) * band)
    return y/y.std()

# Circular noise beds and integer cycles keep loop boundaries continuous.
t = np.arange(rate*12)/rate
turn = t*np.pi/6
breeze, falls = [], []
roar = texture(t, 116, 195)
for side in (-1, 1):
    wind = (.55+.23*np.cos(turn*2+.31*side)+.13*np.cos(turn*5))**2
    grass = texture(t, 2650, 2350)*(.43+.1*np.sin(turn*19))*(.42+.3*np.sin(3*turn+side))
    breeze.append((.63*texture(t, 245, 383)+.17*texture(t, 702, 136)+grass)*wind)
    foam = texture(t, 1100, 1690)*(.66+.068*np.cos(9*turn+side))
    rush = .58*roar + .79*texture(t, 441, 515) + foam + .23*texture(t, 5410, 2750)
    for _ in range(260):
        idx = (rng.integers(len(t))+np.arange(2924))%len(t)
        a = t[:len(idx)]
        pitch = rng.uniform(422, 1795)
        rush[idx] += np.sin(2*np.pi*a*pitch*(1+1.63*a))*np.exp(-48*a)*rng.uniform(.2,.88)
    falls.append(rush)
each("breeze", breeze,.60)
each("cascade", falls,.72)
t = np.arange(rate*6)/rate
bell = np.zeros(len(t))
for hz,amp,decay in [(146.83,.44,.65),(293.67,.82,.79),(351,.31,.95),(443.1,.4,1.03),
                     (587.3,.36,.92),(916,.21,1.5),(1275,.118,2.1),(1876,.085,2.95)]:
    bell += amp*np.exp(-decay*t)*(np.sin(t*2*np.pi*hz)+.67*np.sin(t*2*np.pi*(hz+.72)))
bell += .18*texture(t,1084,4000)*np.exp(-54*t)
bell *= np.minimum(t*242,1)*np.clip(6-t,0,1)
def echo(taps):
    x = bell.copy()
    for seconds,gain in taps:
        n = int(rate*seconds)
        x[n:] += bell[:-n]*gain
    return x
each('belfry',[echo([(.091,.38),(.266,.25),(.39,.16)]),echo([(.123,.41),(.213,.21),(.477,.145)])],.79)

# Broad leaf patter plus individual drops on wood and water. Scatter the
# transients with circular indexing so a looping voice needs no crossfade.
t = np.arange(rate*16)/rate
rain = []
wash = texture(t, 476, 1083)
for side in (-1, 1):
    cloud = .91+.079*np.cos(t*np.pi/4)+.046*np.cos(t*7*np.pi/8+side)
    y = (.42*wash+.67*texture(t,1390,1540)+.38*texture(t,4850,3160))*cloud
    for _ in range(2400):
        a = t[:2048]
        start = rng.integers(len(t))
        hz = rng.uniform(490,3280)
        tap = np.sin(2*np.pi*hz*a*(1+3.5*a))+.49*rng.standard_normal(len(a))
        hit = tap*np.exp(-a*rng.uniform(98,315))*np.minimum(1,a*2600)
        y[(start+np.arange(len(a)))%len(t)] += hit*rng.uniform(.5,2.9)
    rain.append(y)
each("rain",rain,.71)

# A distant roll. The low end is shared, the hillside echoes arrive
# independently on each side.
t = np.arange(rate*7)/rate
rumble = texture(t,54,41)+.58*texture(t,122,83)
tails = []
for side in (-1,1):
    y = np.zeros_like(t)
    for start,amp,decay in [(.04,1,1.45),(.36,.38,.89),(.92,.64,1.91),(1.75,.46,1.3),(3.13,.22,1.46)]:
        a = np.maximum(0,t-start-side*start*.033)
        echo = .75*rumble+.36*texture(t,82,97)+.48*texture(t,312,388)*np.exp(-4.4*a)
        y += amp*echo*np.exp(-decay*a)*np.minimum(a*19,1)
    tails.append(y*np.minimum(7-t,1))
each("thunder",tails,.87)
