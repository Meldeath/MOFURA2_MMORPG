"""Mix the recorded cue sheet with our original score and encode the in-engine reel."""
from pathlib import Path
import argparse
import wave
import subprocess
import shutil
import numpy as np

root=Path(__file__).resolve().parents[1]
out=root/'Saved'/'Validation'
ffmpeg=shutil.which("ffmpeg") or next((root/'Saved'/'VideoTools').rglob("ffmpeg*.exe"))
sr=32000
def read(name):
    with wave.open(str(root/'Content'/'Sound'/(name+'.wav')),'rb') as f:
        assert f.getframerate()==sr and f.getnchannels()==2
        return np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,2)/32768
parser=argparse.ArgumentParser(description=__doc__)
group=parser.add_mutually_exclusive_group()
group.add_argument('--combat',action='store_true',help='Encode the three boss trials recorded with Starfall.exe --combat')
group.add_argument('--song',action='store_true',help='Encode the continuous quest recorded with Starfall.exe --song')
group.add_argument('--portraits',action='store_true',help='Encode the style and dialogue reel recorded with Starfall.exe --portraits')
args=parser.parse_args()
prefix='Combat' if args.combat else 'Song' if args.song else 'Portrait' if args.portraits else ''
frames=1080 if args.portraits else 1350 if prefix else 1140
raw=out/(prefix+'Reel.ppm')
soundtrack=out/(prefix+'Mix.wav')
movie=root/(f'Starfall-{prefix}.mp4' if prefix else 'Starfall.mp4')
assert raw.stat().st_size==frames*4320016, "Incomplete frame capture"
n=frames*sr//30
mix=read('haven')[:n]*.69
if args.song:
    # Lower the score for indoor passages so the notes stay clear.
    t=np.arange(n)/sr
    music=np.interp(t,[0,3.3,3.8,10.9,11.6,23.4,24,39.6,40.4],[1,1,.46,.46,1,1,.37,.37,1])
    mix*=music[:,None]
    fire=read('fire')
    first=105*sr//30
    count=(336-105)*sr//30
    mix[first:first+count]+=fire[:count]*np.minimum(1,np.minimum(np.arange(count),np.arange(count)[::-1])/(sr*.29))[:,None]*.38
elif not prefix:
    water=read('river')
    mix[7*sr:14*sr]+=water[:7*sr]*np.minimum(1,np.minimum(np.arange(7*sr),np.arange(7*sr)[::-1])/sr)[:,None]*.42
for line in (out/(prefix+'Score.txt')).read_text().splitlines():
    start,name,volume,pitch=line.split()
    i=int(float(start)*sr)
    sound=read(name)
    samples=np.arange(0,len(sound),float(pitch))
    samples=samples[:n-i]
    mix[i:i+len(samples)] += sound[samples.astype(int)]*float(volume)
mix[:sr//2]*=np.linspace(0,1,sr//2)[:,None]
mix[-sr:]*=np.linspace(1,0,sr)[:,None]
with wave.open(str(soundtrack),'wb') as f:
    f.setparams((2,2,sr,n,'NONE','PCM'))
    f.writeframes((np.tanh(mix*1.68)*31700).astype('<i2').tobytes())
subprocess.run([str(ffmpeg),'-loglevel','error','-y','-f','image2pipe','-framerate','30','-vcodec','ppm',
                '-i',str(raw),'-i',str(soundtrack),'-vf',f'fade=in:0:9,fade=out:{frames-25}:25',
                '-c:v','libx264','-pix_fmt','yuv420p','-crf','19','-preset','fast','-c:a','aac','-b:a','192k',
                '-movflags','+faststart',str(movie)],check=True)

