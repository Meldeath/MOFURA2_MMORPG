"""Build the playable valley's scenery from the supplied UEFormat scene export."""
from pathlib import Path
import argparse, io, json, struct, zstandard
import numpy as np
from PIL import Image

class Reader(io.BytesIO):
    def uint(self):
        return struct.unpack('<I', self.read(4))[0]

    def string(self):
        return self.read(self.uint()).decode('utf8').rstrip('\0')

    def chunks(self):
        return {self.string(): Reader(self.read(self.uint())) for _ in range(self.uint())}

    def array(self, dims, fmt='<f4'):
        n = self.uint()
        return np.frombuffer(self.read(n * dims * 4), fmt).reshape(n, dims)

def read(path):
    f = Reader(path.read_bytes())
    if f.read(8) != b'UEFORMAT' or f.string() != 'UEMODEL' or f.read(1) != b'\x0a':
        raise ValueError(path)
    name = f.string()
    f.string()
    if f.read(1) != b'\0':
        if f.string() != 'ZSTD':
            raise ValueError(path)
        size, compressed = f.uint(), f.uint()
        f = Reader(zstandard.ZstdDecompressor().decompress(f.read(compressed), max_output_size=size))
    lod = f.chunks()['LODS']
    if not lod.uint() or not lod.string().startswith("LOD"):
        raise ValueError(name)
    chunks = lod.chunks()
    pos = chunks['VERTICES'].array(3)[:,[0,2,1]] * .01
    normals = chunks['NORMALS'].array(4)[:,[1,3,2]]
    indices = chunks['INDICES'].array(1,'<u4').reshape(-1,3)
    tex = chunks['TEXCOORDS']
    tex.uint()
    tex.string()
    uv = tex.array(2)
    m = chunks['MATERIALS']
    materials = [(m.string(),m.string(),m.uint()//3,m.uint()) for i in range(m.uint())]
    color = chunks.get("VERTEXCOLORS")
    alpha = None
    if color and color.uint():
        color.string()
        alpha = np.frombuffer(color.read(color.uint() * 4), 'u1').reshape(-1, 4)[:, 3]
    return pos, normals, indices, uv, materials, alpha

# Layers are part of the Vertex/Valley.hlsl contract. Keep the city array in source order.
CITY = 'Assets/Levels/HuangLong/TianCheng/'
COMMON = 'Assets/Common/Obj/'
LAND = 'Landscape/Tex/'
TEXTURES = [CITY + f'Array/Tex/T_Cit_Bui_01A_D_Array_LAYER{i}' for i in range(30)] + [
    CITY + 'Tex/T_Cit_Lig_01A_D', COMMON + 'Tex/T4_Com_Con_02E_DB',
    COMMON + 'Tex/T4_Com_Roc_03G_D', LAND + 'LaHaiLuo/T4_Land_Com3_Gra_01_D',
    LAND + 'MengZhou/T4_Land_Gel_Gra_12_D', LAND + 'Disitaidi/T4_Land_Tab_Roc_04_D',
    COMMON + 'Tex/T4_Com_Bri_01C_D', CITY + 'Tex/T4_Cit_Bri_05A_D',
    COMMON + 'Tex/T4_Com_Bri_07A_D', COMMON + 'Tex/T4_Com_Bri_04A_D',
    CITY + 'Tex/T_Cit_Sto_03A_D', CITY + 'Tex/T_Cit_Doo_03A_D',
    CITY + 'Tex/T_Cit_Sto_01A_D', COMMON + 'Tex/T4_Com_Met_41A_DB',
    CITY + 'Tex/T_Cit_Sto_07A_D', CITY + 'Tex/T_Cit_Sto_02A_D',
    CITY + 'Tex/T_Cit_Bui_18A_D4', COMMON + 'Tex/T4_Com_Clo_02A_D']
# City layer 18 is unused by these meshes. Reserve it for bridge railings.
TEXTURES[18] = CITY + 'Tex/T_Cit_Sta_01A_D'
MATERIAL = {
    'MI_Cit_Sta_01A_01': 18,
    'MI_Cit_Lig_01A_01': 30, 'MI_Cit_Sto_03A_01': 40, 'MI_Cit_Doo_03A_01': 41,
    'MI_Cit_Sto_01A_02': 42, 'MIX_Cit_T4_Met_05A': 43, 'MI_Cit_Sto_07A_01': 44,
    'MI_Cit_Sto_02A_01': 45, 'MI_Cit_Bui_18A_01': 46, 'MI_Com_T4_Clo_02A': 47,
    'MIX_Cit_T4_Bri_03A': 39, 'MI_Cit_Gla_01A': 3, 'MI_Cit_T2_Gla_01A': 3,
    'MI_Cit_T4_Gla_01A': 3, 'MIX_Cit_T4_Con_02A': 31, 'MIX_Cit_T4_Con_02B': 31,
    'MI_Cit_T4_Con_02B': 31, 'MIX_Cit_T4_Con_07A': 31}
# Width, height, depth in local metres. Central axis +Z faces the street.
CITY_PIECES = {
    'vBridge': ('Bri_03AM', (6.49, 1, 30)),
    'vShop': ('Bui_29AM', (7.75, 8.85, 7.04)),
    'vHouse': ('Bui_29BM', (7.8, 8.3, 7.05)),
    'vInn': ('Bui_05AM', (9.13, 8.23, 7.8)),
    'vHall': ('Bui_15AM', (8.2, 7.12, 8.2)),
    'vWatch': ('Tow_01AM', (7.75, 19.4, 7.75)),
    'vBeacon': ('Bui_25AL', (8.45, 21, 8.17)),
    'vWall': ('Bui_08AM', (10.04, 12.7, 3.16)),
    'vRound': ('Bui_11BM', (.84, .87, .39)),
    'vLantern': ('Lig_01AS', (.55, 3.58, .55)),
    'vKiosk': ('Sto_22AM', (3.77, 3.87, 2.84)),
    'vStand': ('Sto_01AM', (3.92, 3.21, 2.5)),
    'vDoor': ('Doo_09AM', (6.55, 5.62, .87)),
    'vScreen': ('Sto_21AM', (6.27, 3.6, .22))}
ROCKS = {'vKarst':'15AL', 'vCrag':'16AM', 'vShelf':'08AM', 'vTalus':'42AS',
         'vPinnacle':'05AS', 'vBluff':'10AM', 'vStone':'34AS'}

def align_bridge(p, normals, faces):
    """Match the deck profile to the 30 m crossing while keeping rails above the walkable plane."""
    t = p[faces]
    mid = (p[:,0].min()+p[:,0].max())*.5
    upper = (t[:,:,0].min(1)<mid) & (t[:,:,0].max(1)>mid) & (normals[faces,1].mean(1)>.8)
    deck = p[np.unique(faces[upper])]
    z_samples, ix = np.unique(deck[:,2], return_index=True)
    y_samples = deck[ix,1]
    center = (z_samples[0] + z_samples[-1])*.5
    span = (z_samples[-1]-z_samples[0])*.5
    z = (p[:,2]-center) * (15/span)
    sy = .86
    sx = 6.49 / np.ptp(p[:,0])
    original = np.interp(p[:,2], z_samples, y_samples)
    lift = 1.39 * np.maximum(0, 1-(z/15)**2)
    diff = (lift - sy*original)
    row = np.stack([(p[:,0]-mid)*sx, p[:,1]*sy+diff, z],axis=1)
    assert np.max(np.abs(row[np.unique(faces[upper]),1]-lift[np.unique(faces[upper])])) < .024
    slope = np.gradient(1.39*(1-((z_samples-center)/span)**2) - sy*y_samples, z_samples)
    slope = np.interp(p[:,2], z_samples, slope)
    n = normals.copy()
    n[:,0] /= sx
    n[:,1] /= sy
    n[:,2] = (n[:,2] - n[:,1]*slope) * (span/15)
    return row, n

def export_mesh(root, stream, key, source, size):
    rock = key in ROCKS
    filename = 'SM_' + ('Com_Roc_' if rock else 'Cit_') + source + '.uemodel'
    base = root / (COMMON if rock else CITY)
    path = base / 'Array/Mesh' / filename
    if not path.exists():
        path = base / 'Mesh' / filename
    p, normal, faces, uv, mats, alpha = read(path)
    center = (p.min(0) + p.max(0)) * .5
    scale = np.array(size, dtype='f') / np.ptp(p, 0)
    if key == 'vRound':
        center[:] = 0
        scale = np.array(size, dtype='f')
    elif not rock:
        center[1] = p[:,1].min()
        if key in ('vInn', 'vWall'):
            center[1] = 0
        if key in ('vShop', 'vHouse', 'vDoor', 'vStand'):
            scale[[0,2]] *= -1
    if key == 'vBridge':
        p, normal = align_bridge(p, normal, faces)
    else:
        p = (p - center) * scale
        normal = normal / scale
    normal /= np.maximum(1e-8, np.linalg.norm(normal, axis=1, keepdims=True))
    if not np.isfinite(p).all() or not np.isfinite(uv).all() or not np.isfinite(normal).all():
        raise ValueError(key)
    layers = np.full(len(faces), -1, dtype=np.int32)
    for name, _, first, count in mats:
        span = slice(first, first+count)
        if name == 'MI_Cit_Bui_01A_01_Array':
            # UE scene layers are painted as multiples of 1/100 in the packed alpha channel.
            ids = np.rint(alpha[faces[span]].astype('f') * (100 / 255)).astype('i')
            if ids.max() >= 30 or np.any(ids == 18) or np.any(np.ptp(ids, axis=1)):
                raise ValueError((key, np.unique(ids)))
            layers[span] = ids[:,0]
        else:
            layers[span] = 32 if rock else MATERIAL[name]
    assert layers.min() >= 0 and layers.max() < len(TEXTURES)
    ix = faces.flatten()
    vertices = np.zeros(len(ix), dtype=[('p','3f'), ('uv','2f'), ('ao','f'), ('rgb','3u1'), ('mat','u1')])
    vertices['p'] = p[ix]
    vertices['uv'] = uv[ix]
    height = (p[ix,1] - p[:,1].min()) / np.ptp(p[:,1])
    vertices['ao'] = .83 + .17 * np.minimum(1, height * 3.4)
    vertices['rgb'] = np.rint(np.clip(.5 + .5 * normal[ix], 0, 1) * 255)
    vertices['mat'] = 128 + layers.repeat(3)
    assert vertices.itemsize == 28
    stream.write(struct.pack('<32sI', key.encode(), len(vertices)))
    stream.write(vertices.tobytes())
    print(key, filename, len(faces), 'triangles')
    return len(faces)

def export_relief(root, stream):
    """Rasterize the upper envelope of five cliff meshes in XZ, in normalized height units."""
    keys = ('vKarst', 'vCrag', 'vShelf', 'vBluff', 'vPinnacle')
    stream.write(struct.pack('<4sII', b'VR01', len(keys), 65))
    for key in keys:
        p, _, faces, *_ = read(root / COMMON / ('Mesh/SM_Com_Roc_' + ROCKS[key] + '.uemodel'))
        q = (p - p.min(0)) / np.ptp(p, 0)
        q[:, [0, 2]] *= 64
        heights = np.zeros((65, 65), dtype='f')
        for a, b, c in q[faces]:
            ax, ay, az = a
            bx, by, bz = b - a
            cx, cy, cz = c - a
            det = bx*cz - bz*cx
            if abs(det) < 1e-7:
                continue
            x0, x1 = int(np.ceil(min(ax,b[0],c[0]))), int(max(ax,b[0],c[0])) + 1
            z0, z1 = int(np.ceil(min(az,b[2],c[2]))), int(max(az,b[2],c[2])) + 1
            if x1 <= x0 or z1 <= z0:
                continue
            x, z = np.arange(x0, x1)-ax, np.arange(z0, z1)[:,None]-az
            u, v = (x*cz-z*cx)/det, (z*bx-x*bz)/det
            valid = (u >= 0) & (v >= 0) & (u+v <= 1)
            patch = heights[z0:z1, x0:x1]
            np.maximum(patch, ay+by*u+cy*v, out=patch, where=valid)
        # Soften steep vertical borders and taper the outer edge into the host terrain.
        for _ in range(9):
            s = np.pad(heights, 1)
            heights = (4*heights+s[1:-1,2:]+s[1:-1,:-2]+s[2:,1:-1]+s[:-2,1:-1])/8
        ramp = np.clip(np.minimum(np.arange(65), np.arange(64, -1, -1))/9, 0, 1)
        ramp = ramp*ramp*(3-2*ramp)
        heights *= ramp[:,None]*ramp
        assert heights.max() > .5
        stream.write(np.rint(255*heights).astype('u1').tobytes())

def export_textures(root, stream):
    # Store BC1 blocks level by level. Keep material RGB even when source alpha masks are zero.
    stream.write(struct.pack('<4sIII', b'VBC1', len(TEXTURES), 1024, 9))
    for name in TEXTURES:
        with Image.open(root / (name + '.png')) as src:
            tex = src.convert('RGB').resize((1024,1024), Image.Resampling.LANCZOS)
        for level in range(9):
            n = 1024 >> level
            if level:
                tex = tex.resize((n,n), Image.Resampling.BOX)
            buf = io.BytesIO()
            tex.save(buf, format='DDS', pixel_format='DXT1')
            raw = buf.getvalue()
            if raw[84:88] != b'DXT1' or len(raw) != 128+n*n//2:
                raise ValueError('Pillow with DXT1 encoding required')
            stream.write(raw[128:])

if __name__ == '__main__':
    args = argparse.ArgumentParser()
    args.add_argument('content', type=Path, help='Supplied Client/Content directory')
    args.add_argument('--mesh-only', action='store_true')
    opt = args.parse_args()
    root = opt.content / 'Aki/Scene'
    dst = Path(__file__).resolve().parents[1] / 'Content'
    with (dst/'Vista.mesh.tmp').open('wb') as out:
        total = sum(export_mesh(root, out, key, *spec) for key, spec in CITY_PIECES.items())
        total += sum(export_mesh(root, out, key, src, (2,2,2)) for key, src in ROCKS.items())
    with (dst/'Vista.ridge.tmp').open('wb') as out:
        export_relief(root, out)
    (dst/'Vista.ridge.tmp').replace(dst/'Vista.ridge')
    if not opt.mesh_only:
        with (dst/'Vista.bc1.tmp').open('wb') as out:
            export_textures(root, out)
        (dst/'Vista.bc1.tmp').replace(dst/'Vista.bc1')
    (dst/'Vista.mesh.tmp').replace(dst/'Vista.mesh')
    print(total, 'triangles and', len(TEXTURES), 'material layers')
