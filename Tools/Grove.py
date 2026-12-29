"""Build vegetation and street props from a supplied UEFormat export. See DEVELOPMENT.md."""
from pathlib import Path
import argparse
import io
import struct
import numpy as np
from PIL import Image
from Vista import CITY, COMMON, read

WOODS = 'Assets/Common/Foliage/'
REGION = 'Assets/Levels/HuangLong/Obj/'
# Slots 0-7 and 23 use alpha cutouts. The others carry an opaque surface or emission mask.
LAYERS = [
    (WOODS, 'T4_Com_Lea_02C_D', 'MI_Com_T4_Lea_01C'),
    (WOODS, 'T_Com_Tre_14B_D', 'MI_Com_Lea_14A_01'),
    (WOODS, 'T_Com_Shr_06A_D', 'MI_Com_Shr_06A_01'),
    (WOODS, 'T_Com_Tre_58A_D', 'MI_Com_Tre_58A_01'),
    (WOODS, 'T4_Com_Lea_01A_D', 'MI_Com_Shr_02A_01'),
    (WOODS, 'T_Com_Veg_20C_D', 'MI_Com_Veg_20F_01 MI_Com_Veg_20H_01'),
    (WOODS, 'T_Com_Veg_46A_D', 'MI_Com_Veg_46A_01 MI_Com_Veg_46B_01 MI_Com_Veg_46A_02'),
    (WOODS, 'T_Com_Veg_07A_D', 'MI_Com_Veg_07A_01'),
    (WOODS, 'T4_Com_Tre_05B_D', 'MI_Com_T4_Tre_01B'),
    (WOODS, 'T4_Com_Tre_01C_D', 'MI_Com_T4_Tre_01G_01'),
    (WOODS, 'T2_Com_Tre_01A_D', 'MI_Com_T2_Tre_01A'),
    (CITY, 'T_Cit_Box_05A_D', 'MI_Com_Veg_12A_01'),
    (CITY, 'T_Cit_Box_18A_D', 'MI_Cit_Box_18A_01'),
    (CITY, 'T_Cit_Sta_01A_D', 'MI_Cit_Sta_01A_01'),
    (CITY, 'T_Cit_Lig_02A_D', 'MI_Cit_Lig_02A_02'),
    (CITY, 'T_Cit_Bui_01A_D4', 'MI_Cit_Bui_01A_02'),
    (CITY, 'T2_Cit_Woo_01A_D', 'MI_Cit_T2_Woo_01A'),
    (CITY, 'T_Cit_Box_59A_D4', 'MI_Cit_Box_59A_01'),
    (REGION, 'T_Cit_Foo_01A_D', 'MI_Cit_Foo_01A_01'),
    (CITY, 'T_Cit_Box_86A_D', 'MI_Cit_Box_86A_01'),
    (CITY, 'T_Cit_Gro_01B_D', 'MI_Cit_Box_04A_01'),
    (COMMON, 'T_Com_Box_01A_D4', 'MI_Com_Box_01A_01'),
    (REGION, 'T_Cit_Box_14A_D4', 'MI_Cit_Box_14A_02'),
    (WOODS, 'T_Com_Gra_01A_D', 'MI_Com_Gra_02A_01'),
]
MATERIALS = {name:i for i, (_, _, names) in enumerate(LAYERS) for name in names.split()}
# Tree pivots coincide with their previous colliders. The lanterns hang from their upper sockets.
MODELS = {
    'grvElm':'Com_Tre_17AM', 'grvCrown':'Com_Tre_27AL', 'grvMaple':'Com_Tre_31AL',
    'grvFir':'Com_Tre_17AL', 'grvCedar':'Com_Tre_15AL', 'grvPine':'Com_Tre_21AL',
    'grvBamboo':'Com_Tre_58CL', 'grvCane':'Com_Tre_58DL', 'grvHedge':'Com_Shr_02AS',
    'grvIris':'Com_Veg_27AS', 'grvLily':'Com_Veg_37AS', 'grvSpray':'Com_Veg_20AS',
    'grvStars':'Com_Veg_30AS', 'grvPot':'Com_Veg_12AS', 'grvUrn':'Com_Veg_13AS',
    'grvWest':'Cit_Box_18AS', 'grvEast':'Cit_Box_18BS', 'grvRail':'Cit_Rai_03AS',
    'grvLamp':'Cit_Lig_02AS', 'grvDrops':'Cit_Lig_03BS', 'grvBell':'Cit_Bri_02BS',
    'grvTrough':'Cit_Par_06AS', 'grvShelf':'Cit_Box_63AS', 'grvChest':'Cit_Box_64AS',
    'grvCounter':'Cit_Box_65AS', 'grvBasket':'Cit_Box_09AS', 'grvDrum':'Cit_Box_86AS',
    'grvCart':'Cit_Box_04AS', 'grvCord':'Cit_Box_27AM'
}
VERTEX = np.dtype([('p','3f'),('uv','2f'),('ao','f'),('normal','3u1'),('mat','u1')])

def build_model(root, out, key, source):
    base = CITY if source.startswith('Cit_') else WOODS
    path = root / base / 'Mesh' / ('SM_'+source+'.uemodel')
    pos, normal, ix, uv, materials, _ = read(path)
    if key == 'grvRail':
        pos[:,0] -= (pos[:,0].min()+pos[:,0].max())*.5
        pos[:,0] *= 3 / np.ptp(pos[:,0])
    n = len(ix)
    layer = np.full(n,-1,dtype='i')
    for material, _, start, count in materials:
        layer[start:start+count] = MATERIALS[material]
    if layer.min() < 0 or n > 100000 or ix.max() >= len(pos):
        raise ValueError(source)
    # Rounded crowns avoid the glitter caused by lighting each leaf card as a separate plane.
    outer = pos.copy()
    center = pos[:,1].max()*.53
    outer[:,1] -= center
    outer /= np.maximum(.0001,np.linalg.norm(outer,axis=1,keepdims=True))
    normal = normal.copy()
    canopy = np.unique(ix[layer < 5])
    normal[canopy] = .37*normal[canopy] + .71*outer[canopy] + [0,.54,0]
    normal /= np.maximum(.00001,np.linalg.norm(normal,axis=1,keepdims=True))
    h = (pos[:,1]-pos[:,1].min()) / max(.01,np.ptp(pos[:,1]))
    strength = np.clip(.76+.34*h,0,1)
    if source.startswith('Com_Tre'):
        strength = .66+.41*h
    v = np.zeros(3*n,dtype=VERTEX)
    i = ix.reshape(-1)
    v['p'] = pos[i]
    v['uv'] = uv[i]
    v['ao'] = strength[i]
    v['normal'] = np.rint(255*np.clip(normal[i]*.5+.5,0,1))
    v['mat'] = 176+layer.repeat(3)
    assert v.itemsize == 28 and np.isfinite(pos).all() and np.isfinite(uv).all()
    out.write(struct.pack('<32sI',key.encode(),3*n))
    out.write(v.tobytes())
    return n

def texture_array(root, out):
    out.write(struct.pack('<4sIII', b'GBC3', len(LAYERS), 1024, 9))
    for k,(folder, name, _) in enumerate(LAYERS):
        with Image.open(root / folder / 'Tex' / (name+'.png')) as img:
            base = img.convert('RGBA')
            mask = k < 8 or k == 23
            if not mask and k != 14:
                base.putalpha(255)
            base = base.resize((1024,1024),Image.Resampling.LANCZOS)
        if mask:
            coverage = (np.asarray(base.getchannel('A')) > 100).mean()
            assert .01 < coverage < .99
        for level in range(9):
            side = 1024 >> level
            if level:
                base = base.resize((side, side),Image.Resampling.BOX)
            surface = base
            # Bring the same fraction of the canopy above the alpha threshold in each mip.
            if level and mask:
                alpha = np.asarray(base.getchannel('A'))
                ref = max(24, float(np.quantile(alpha,1-coverage)))
                surface = base.copy()
                surface.putalpha(Image.fromarray(np.minimum(255,alpha*(103/ref)).astype('u1')))
            buf = io.BytesIO()
            surface.save(buf, format='DDS', pixel_format='DXT5')
            packed = buf.getvalue()
            if packed[84:88]!=b'DXT5' or len(packed)!=128+side*side:
                raise ValueError('Pillow with BC3 compression required')
            out.write(packed[128:])

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('content',type=Path)
    opt = parser.parse_args()
    root = opt.content/'Aki/Scene'
    target = Path(__file__).resolve().parents[1]/'Content'
    with (target/'Grove.mesh.tmp').open('wb') as stream:
        total = sum(build_model(root,stream,key,model) for key,model in MODELS.items())
    with (target/'Grove.bc3.tmp').open('wb') as stream:
        texture_array(root,stream)
    for suffix in ('mesh','bc3'):
        (target/f'Grove.{suffix}.tmp').replace(target/f'Grove.{suffix}')
    print(len(MODELS),'models,',total,'triangles,',len(LAYERS),'BC3 layers')
