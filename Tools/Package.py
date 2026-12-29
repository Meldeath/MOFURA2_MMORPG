"""Package only runtime files, the guide and dependency notices."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
with ZipFile(root/'Starfall-Win64.zip', 'w', compression=ZIP_DEFLATED, compresslevel=6) as archive:
    for item in ['Starfall.exe', 'Profile.cmd', 'Benchmark.cmd', 'Tools/Benchmark.ps1', 'PROFILING.md', 'StormRaid.cmd', 'Moonbay.cmd', 'Convoy.cmd', 'Angling.cmd', 'Harbor.cmd', 'Sanctum.cmd', 'Belfry.cmd', 'Highlands.cmd', 'Redmoon.cmd', 'Ember.cmd', 'Vanguard.cmd', 'Flotilla.cmd', 'Yangyang.cmd', 'Moonlight.cmd', 'Capital.cmd', 'EastWatch.cmd', 'Content/Cast.rig', 'Content/Cast.bc3', 'Content/Gales.mesh', 'Content/Vista.mesh', 'Content/Vista.bc1', 'Content/Vista.ridge', 'Content/Grove.mesh', 'Content/Quay.mesh', 'Content/Reed.mesh', 'Content/Reed.bc3', 'Content/Grove.bc3', 'Content/Flotilla.mesh', 'Content/Vanguard.mesh', 'Content/Ember.mesh', 'SkyGarden.cmd', 'StarAtlas.cmd', 'StarStudio.cmd', 'StarReel.cmd', 'Content/Lumen.mesh', 'Content/Moonbay.mesh', 'Content/Convoy.mesh', 'Content/Angling.mesh', 'Content/Harbor.mesh', 'Content/Sanctum.mesh', 'Content/Belfry.mesh', 'Content/Highlands.mesh', 'Content/Highlands.land', 'Content/Redmoon.mesh', 'Content/Redmoon.land', 'Content/Valley.hlsl', 'README.md']:
        archive.write(root/item, 'Starfall/'+item)
    for name in ('Player.rig', 'Player.hlsl', 'Bangs.png', 'Hair.png', 'Face.png', 'Body.png',
                 'Down.png', 'Up.png', 'Eye.png', 'Star.png', 'Sword.png', 'DownN.png', 'UpN.png',
                 'BangsHM.png', 'HairHM.png'):
        archive.write(root/'Content'/'Yangyang'/name, 'Starfall/Content/Yangyang/'+name)
    for item in sorted((root/'Content'/'Sound').glob('*.wav')):
        archive.write(item,'Starfall/Content/Sound/'+item.name)
    for package,name in [('imgui','LICENSE.txt'),('nlohmann_json','LICENSE.MIT'),
                         ('joltphysics','LICENSE'),('recastnavigation','License.txt')]:
        archive.write(root/'Engine'/'build'/'_deps'/(package+'-src')/name,
                      'Starfall/Notices/'+package+'.txt')
