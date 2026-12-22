"""Package only runtime files, the guide and dependency notices."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
with ZipFile(root/'Starfall-Win64.zip', 'w', compression=ZIP_DEFLATED, compresslevel=6) as archive:
    for item in ['Starfall.exe', 'Content/Lumen.mesh', 'Content/Valley.hlsl', 'README.md']:
        archive.write(root/item, 'Starfall/'+item)
    for item in sorted((root/'Content'/'Sound').glob('*.wav')):
        archive.write(item,'Starfall/Content/Sound/'+item.name)
    for package,name in [('imgui','LICENSE.txt'),('nlohmann_json','LICENSE.MIT'),
                         ('joltphysics','LICENSE'),('recastnavigation','License.txt')]:
        archive.write(root/'Engine'/'build'/'_deps'/(package+'-src')/name,
                      'Starfall/Notices/'+package+'.txt')
