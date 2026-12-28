"""Package the native studio renders and add chapter markers without re-encoding."""
from pathlib import Path
from zipfile import ZipFile
import argparse
import json
import re
import shutil
import struct
import subprocess

root = Path(__file__).resolve().parents[1]


def album(folder):
    if 'PASS · Twelve studio prints' not in (folder/'Studio.log').read_text(encoding='utf8'):
        raise SystemExit('Run Starfall.exe --studio-prints first.')
    target = root/'Starfall-Photos.zip'
    draft = target.with_suffix('.part.zip')
    with ZipFile(draft, 'w') as archive:
        for orientation, size in [('Landscape', (3840,2160)), ('Vertical', (2160,3840))]:
            for k in range(1,7):
                png = folder/'Prints'/f'{k:02}-{orientation}.png'
                with png.open('rb') as f:
                    header = f.read(24)
                if not header.startswith(b'\x89PNG\r\n\x1a\n') or struct.unpack('>II', header[16:]) != size:
                    raise ValueError(f'Unexpected print {png}')
                archive.write(png, orientation+'/'+png.name)
    with ZipFile(draft) as archive:
        if archive.testzip() is not None or len(archive.namelist()) != 12:
            raise ValueError('Print archive verification failed')
    draft.replace(target)
    print('12 checked PNGs,',target.name)


def chapter_film(folder, reel=False, job_number=None):
    ff = shutil.which('ffmpeg') or next((root/'Saved'/'VideoTools').rglob('ffmpeg*.exe'))
    if reel:
        if job_number is None:
            report = (folder/'test.log').read_text(encoding='utf8')
            job = re.search(r'^Reel job ([0-9]+)$', report, re.M)
            if not job:
                raise SystemExit('Run Starfall.exe --test-reel-export first.')
            job_number = job[1]
        if not re.fullmatch(r'[0-9]{1,32}', job_number):
            raise SystemExit('Expected a numeric film job.')
        raw = folder / 'Films' / (job_number+'.mp4')
        recipe = json.loads(raw.with_suffix('.reel.json').read_text(encoding='utf8'))
        profile = recipe.get('output', 'classic')
        versions = {'classic': '-900p', 'hd': '', 'uhd': '-4K', 'scope': '-Wide',
                    'tall': '-Vertical', 'square': '-Square'}
        title, stem, count = '별빛 편집실', 'Reel'+versions[profile], 8
    else:
        raw = folder/'StarStudio.mp4'
        title, stem, count = '별빛 사진관', 'Studio', 6
    log = raw.with_suffix('.log').read_text(encoding='utf8')
    done = re.search(r'PASS · (\d+) frames written', log)
    locations = re.findall(r'^Frame (\d+) · (.+)$', log, re.M)
    if not done or len(locations) != count or locations[0][0] != '0' or not raw.is_file():
        raise SystemExit(f'Incomplete capture. Check {raw.with_suffix(".log")}')
    if reel:
        if (int(done[1]) != 1080 or [int(f) for f, name in locations] != [0,120,240,390,480,630,780,900]
                or [row['place'] for row in recipe['takes']] != [1,2,3,4,4,5,6,6]):
            raise ValueError('Unexpected reel length')
        labels = ['달물 강', '별울림 동굴', '별꽃 천구의', '새벽의 열도 · 등대',
                  '새벽의 열도 · 왕궁', '여명의 궁전', '하늘정원 · 비행', '하늘정원 · 꽃비']
        locations = [(item[0], label) for item, label in zip(locations, labels)]
    chapters = folder/(stem+'Chapters.txt')
    with chapters.open('w', encoding='utf8', newline='\n') as out:
        out.write(f';FFMETADATA1\ntitle=STARFALL · {title}\n')
        for (start, label), (end, _) in zip(locations, locations[1:] + [(done[1], '')]):
            if int(start) >= int(end):
                raise ValueError('Invalid shot timing')
            out.write(f'[CHAPTER]\nTIMEBASE=1/30\nSTART={start}\nEND={end}\ntitle={label}\n')
    target = root/f'Starfall-{stem}.mp4'
    draft = target.with_suffix('.part.mp4')
    subprocess.run([ff,'-nostdin','-loglevel','error','-y','-i',raw,'-i',chapters,
                    '-map','0:v','-map','0:a','-map_metadata','1','-map_chapters','1',
                    '-c','copy','-movflags','+faststart',draft],check=True)
    draft.replace(target)
    print(count, 'chapters,',done[1],'frames,',target.name)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path,default=root/'Saved'/'Validation')
    parser.add_argument('--reel', action='store_true', help='Chapter the last eight-shot test export')
    parser.add_argument('--job', help='Use a specific numbered sample export with --reel')
    args = parser.parse_args()
    if args.job and not args.reel:
        parser.error('--job requires --reel')
    if not args.reel:
        album(args.source)
    chapter_film(args.source, args.reel, args.job)
