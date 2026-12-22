"""Mix the recorded cue sheet with our original score and encode the in-engine reel."""
from pathlib import Path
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
n=23*sr
mix=read('haven')[:n]*.69
water=read('river')
mix[5*sr:12*sr]+=water[:7*sr]*np.minimum(1,np.minimum(np.arange(7*sr),np.arange(7*sr)[::-1])/sr)[:,None]*.42
for line in (out/'Score.txt').read_text().splitlines():
    start,name,volume,pitch=line.split()
    i=int(float(start)*sr)
    sound=read(name)
    samples=np.arange(0,len(sound),float(pitch))
    samples=samples[:n-i]
    mix[i:i+len(samples)] += sound[samples.astype(int)]*float(volume)
mix[:sr//2]*=np.linspace(0,1,sr//2)[:,None]
mix[-sr:]*=np.linspace(1,0,sr)[:,None]
with wave.open(str(out/'Mix.wav'),'wb') as f:
    f.setparams((2,2,sr,n,'NONE','PCM'))
    f.writeframes((np.tanh(mix*1.68)*31700).astype('<i2').tobytes())
assert (out/'Reel.ppm').stat().st_size==690*4320016
subprocess.run([str(ffmpeg),'-loglevel','error','-y','-f','image2pipe','-framerate','30','-vcodec','ppm','-i',str(out/'Reel.ppm'),'-i',str(out/'Mix.wav'),'-vf','fade=in:0:9,fade=out:665:25','-c:v','libx264','-pix_fmt','yuv420p','-crf','17','-preset','fast','-c:a','aac','-b:a','192k','-movflags','+faststart',str(root/'Starfall.mp4')],check=True)

