"""Add chapter navigation to the in-engine Star Atlas film and cut a short preview from it."""
from pathlib import Path
import argparse
import re
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--source', type=Path, default=root/'Saved'/'Validation')
parser.add_argument('--compass', action='store_true', help='Chapter the 42-second bookmark and compass tour.')
args = parser.parse_args()
folder = args.source
ff = shutil.which('ffmpeg') or next((root/'Saved'/'VideoTools').rglob('ffmpeg*.exe'))
name = 'Compass' if args.compass else 'Atlas'
film = folder/f'Star{name}.mp4'
log = film.with_suffix('.log').read_text(encoding='utf8')
transitions = re.findall(r'^Frame (\d+) · (.+?) · (\d+) stamps$', log, re.M)
done = re.search(r'PASS · (\d+) frames written', log)
expected = [0]*7 if args.compass else list(range(7))
if not done or [int(s) for _, _, s in transitions] != expected:
    flag = '--atlas-compass' if args.compass else '--atlas-film'
    raise SystemExit(f'Render the complete {flag} first.')
frames = int(done[1])
chapter_file = folder/f'{name}Chapters.txt'
start = [0] + [int(f) for f,_,_ in transitions] + [frames]
if any(a >= b for a,b in zip(start,start[1:])):
    raise SystemExit('Invalid scene timestamps.')
title = '별빛 항로 · 이어하기와 나침반' if args.compass else '별빛 항로'
labels = ['장소별 책갈피' if args.compass else '별빛 항로']
labels += [label for _,label,_ in transitions[:-1]]
labels += ['지도로 복귀' if args.compass else '여섯 별의 귀환']
with chapter_file.open('w', encoding='utf8', newline='\n') as out:
    out.write(f';FFMETADATA1\ntitle=STARFALL · {title}\n')
    for a,b,label in zip(start,start[1:],labels):
        out.write(f'[CHAPTER]\nTIMEBASE=1/30\nSTART={a}\nEND={b}\ntitle={label}\n')

def encode(path, options):
    target = root/path
    tmp = target.with_suffix('.part.mp4')
    subprocess.run([ff,'-hide_banner','-nostdin','-v','error','-y',*options,
                    '-movflags','+faststart',tmp],check=True)
    tmp.replace(target)

encode(f'Starfall-{name}.mp4',['-i',film,'-i',chapter_file,'-map','0:v','-map','0:a',
                            '-map_metadata','1','-map_chapters','1','-c','copy'])
if args.compass:
    print(frames, 'compass frames,',len(labels),'chapters')
    raise SystemExit(0)
# Pairs of chapter index and local frame offsets. 12 frame dissolves.
# The audio follows each source interval, including the original in-game cues.
cuts = [(0,0,126),(1,512,156),(2,390,156),(3,453,186),(4,254,156),
        (4,902,186),(5,601,216),(6,156,156),(6,624,216),(7,120,174)]
args = []
filters = []
length = 0
for i,(chapter,offset,n) in enumerate(cuts):
    first = start[chapter]+offset
    if first+n>start[chapter+1]:
        raise SystemExit('Chapter timings changed. Review preview offsets.')
    args += ['-ss', str(first/30), '-t', str(n/30+.12), '-threads','2','-i',film]
    filters += [f'[{i}:v]fps=30,trim=end_frame={n},settb=1/30,setpts=N,format=yuv444p[v{i}]',
                f'[{i}:a]atrim=end_sample={n*1600},asetpts=PTS-STARTPTS[a{i}]']
    if i:
        length -= 12
        filters += [f'[{video}][v{i}]xfade=transition=fade:duration=0.4:offset={length/30:.6f}[x{i}]',
                    f'[{audio}][a{i}]acrossfade=d=0.4[au{i}]']
    video,audio = (f'x{i}',f'au{i}') if i else ('v0','a0')
    length += n
filters += [f'[{video}]fade=t=out:st={(length-18)/30}:d=0.6,format=yuv420p[outv]',
            f'[{audio}]afade=t=out:st={(length-30)/30}:d=1[outa]']
encode('Starfall-Atlas-Preview.mp4',args+['-filter_complex_threads','6','-filter_complex',';'.join(filters),
       '-map','[outv]','-map','[outa]','-c:v','libx264','-crf','16','-preset','fast',
       '-colorspace','bt709','-c:a','aac','-b:a','224k','-metadata','title=STARFALL · 별빛 항로 미리보기'])
print(frames, 'source frames,',len(labels),'chapters,',length,'preview frames')
