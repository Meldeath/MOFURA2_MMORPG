"""Build the east crossing and waterfall seal from the supplied scene export."""
from pathlib import Path
import argparse
import io
import struct
import numpy as np
from PIL import Image
import Vista

MOON = 'Assets/Levels/HuangLong/ZhuiYueJie/'
# The first four use Vista.bc1 and the standard architecture shader.
CITY_PARTS = {
    'rdArch': ('Bri_02AL', (13.4, 21, 7.7)),
    'rdWatch': ('Bui_01AM', (3.93, 11.47, 5.26)),
    'rdHouse': ('Bui_14AL', (11.48, 6.52, 7.34)),
    'rdStone': ('Box_70AM', (3.74, 5.42, 3.74)),
}
# Companions to Grove.bc3. Starfall's renderer batches by the grv prefix.
DETAILS = {
    'grvSeal': 'Bui_02AS',
    'grvVotive': 'Bui_02BS',
    'grvEntry': 'Bui_01AM',
    'grvPole': 'Bui_04AM',
    'grvShade': 'Clo_02AM',
    'grvPearl': 'Lig_02AS',
    'grvSilk': 'Lig_05AS',
    'grvBeacon': 'Lig_09AS',
}
LAYERS = [
    ('T_Moo_Bui_02A_D', 'MI_Moo_Bui_02A_01'),
    ('T_Moo_Bui_02A_DA', 'MI_Moo_Bui_02A_02'),
    ('T_Moo_Lig_01A_D', 'MI_Moo_Lig_01A_01'),
    ('T_Moo_Bui_04A_D', 'MI_Moo_Bui_04A_01'),
    ('T_Moo_Clo_01A_D', 'MI_Moo_Clo_01A_01'),
    ('T_Moo_Bui_01A_D', 'MI_Moo_Bui_01A_01'),
    ('T4_Moo_Woo_01A_D', 'MI_Moo_T4_Woo_01A'),
    (Vista.TEXTURES[43], 'MI_Moo_T2_Met_01A'),
]
SLOTS = {mat: 200 + k for k, (_, mat) in enumerate(LAYERS)}
VERTEX = np.dtype([('xyz', '3f'), ('uv', '2f'), ('ao', 'f'), ('n', '3u1'), ('mat', 'u1')])

def detail(root, stream, key, name):
    p, n, ix, uv, mats, _ = Vista.read(root / MOON / 'Mesh' / f'SM_Moo_{name}.uemodel')
    layer = np.zeros(len(ix), dtype='u1')
    for mat, _, start, count in mats:
        layer[start:start+count] = SLOTS[mat]
    if not layer.all() or not np.isfinite(uv).all() or not np.isfinite(p).all():
        raise ValueError(key)
    # Keep each source pivot. Lamps hang from the top and the seal stands on its base.
    if key == 'grvShade':
        p[:,1] -= p[:,1].min()
    ids = ix.flatten()
    out = np.zeros(len(ids), dtype=VERTEX)
    out['xyz'] = p[ids]
    out['uv'] = uv[ids]
    out['ao'] = .84 + .16*np.clip((p[ids,1]-p[:,1].min()) / max(.1, np.ptp(p[:,1]))*2, 0, 1)
    n = n / np.maximum(1e-7, np.linalg.norm(n, axis=1, keepdims=True))
    out['n'] = np.rint(np.clip(n[ids]*.5+.5,0,1)*255)
    out['mat'] = layer.repeat(3)
    assert out.itemsize == 28
    stream.write(struct.pack('<32sI', key.encode(), len(out)))
    stream.write(out.tobytes())
    print(key, len(ix), 'triangles')
    return len(ix)

def textures(root, stream):
    stream.write(struct.pack('<4sIII', b'RBC3', len(LAYERS), 1024, 9))
    for name, material in LAYERS:
        path = root / (name+'.png') if '/' in name else root / MOON / 'Tex' / (name+'.png')
        with Image.open(path) as img:
            # Alpha carries a material mask. Filtering as RGBA premultiplies it
            # into the color and turns non-emitting wood or fabric black.
            rgb = img.convert('RGB').resize((1024,1024), Image.Resampling.LANCZOS)
            mask = img.getchannel('A').resize((1024,1024), Image.Resampling.LANCZOS)
        if SLOTS[material] not in (200, 202, 203):
            mask = Image.new('L',(1024,1024),0)
        for level in range(9):
            side = 1024 >> level
            if level:
                rgb = rgb.resize((side,side), Image.Resampling.BOX)
                mask = mask.resize((side,side), Image.Resampling.BOX)
            im = rgb.copy()
            im.putalpha(mask)
            buf = io.BytesIO()
            im.save(buf, format='DDS', pixel_format='DXT5')
            raw = buf.getvalue()
            if raw[84:88] != b'DXT5' or len(raw) != 128+side*side:
                raise ValueError('Pillow with DXT5 support is required')
            stream.write(raw[128:])

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('content', type=Path)
    root = parser.parse_args().content / 'Aki/Scene'
    target = Path(__file__).resolve().parents[1] / 'Content'
    # Composite concrete is flattened to the same base material as the old city.
    Vista.MATERIAL.update({'MIX_Cit_T4_Con_01C':31, 'MI_Cit_T4_Con_02A':31})
    with (target/'Reed.mesh.tmp').open('wb') as stream:
        count = sum(Vista.export_mesh(root, stream, k, *v) for k,v in CITY_PARTS.items())
        count += sum(detail(root, stream, k, v) for k,v in DETAILS.items())
    with (target/'Reed.bc3.tmp').open('wb') as stream:
        textures(root, stream)
    for suffix in ('mesh','bc3'):
        (target/f'Reed.{suffix}.tmp').replace(target/f'Reed.{suffix}')
    print(len(CITY_PARTS)+len(DETAILS), 'objects,', count, 'triangles,', len(LAYERS), 'layers')
