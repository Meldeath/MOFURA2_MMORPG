"""Package only runtime files, the guide and dependency notices."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
with ZipFile(root/'Starfall-Win64.zip', 'w', compression=ZIP_DEFLATED, compresslevel=6) as archive:
    for item in ['Starfall.exe', 'StormRaid.cmd', 'Moonbay.cmd', 'Convoy.cmd', 'Angling.cmd', 'Harbor.cmd', 'Sanctum.cmd', 'Belfry.cmd', 'Highlands.cmd', 'Redmoon.cmd', 'Ember.cmd', 'Vanguard.cmd', 'Flotilla.cmd', 'Content/Flotilla.mesh', 'Content/Vanguard.mesh', 'Content/Ember.mesh', 'SkyGarden.cmd', 'StarAtlas.cmd', 'StarStudio.cmd', 'StarReel.cmd', 'Content/Lumen.mesh', 'Content/Moonbay.mesh', 'Content/Convoy.mesh', 'Content/Angling.mesh', 'Content/Harbor.mesh', 'Content/Sanctum.mesh', 'Content/Belfry.mesh', 'Content/Highlands.mesh', 'Content/Highlands.land', 'Content/Redmoon.mesh', 'Content/Redmoon.land', 'Content/Valley.hlsl', 'README.md']:
        archive.write(root/item, 'Starfall/'+item)
    for item in sorted((root/'Content'/'Sound').glob('*.wav')):
        archive.write(item,'Starfall/Content/Sound/'+item.name)
    for package,name in [('imgui','LICENSE.txt'),('nlohmann_json','LICENSE.MIT'),
                         ('joltphysics','LICENSE'),('recastnavigation','License.txt')]:
        archive.write(root/'Engine'/'build'/'_deps'/(package+'-src')/name,
                      'Starfall/Notices/'+package+'.txt')
