"""Convert the supplied Mofura character, weapon and clips to Starfall's indexed skin format.
Run with the WutheringWaves content folder as argv[1]. The source assets are read-only.
"""
from pathlib import Path
import json, struct, shutil, sys
import numpy as np

root = Path(sys.argv[1])
out = Path(__file__).resolve().parents[1]/'Content'/'Yangyang'
out.mkdir(exist_ok=True)
def load(path):
    return json.loads((root/path).read_text('utf-8-sig'))
def quat(degrees):
    angles=np.deg2rad(degrees)*.5
    x,y,z=np.moveaxis(np.sin(angles),-1,0)
    a,b,c=np.moveaxis(np.cos(angles),-1,0)
    return np.stack([x*b*c-a*y*z,a*y*c+x*b*z,a*b*z-x*y*c,a*b*c+x*y*z],-1)
def transforms(seq):
    return np.hstack([quat([s['rotation'] for s in seq]),[s['translation'] for s in seq],[s['scale'] for s in seq]])
def matrices(data):
    x,y,z,w=data[:,:4].T
    cols=np.array([[1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y)],
                   [2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x)],
                   [2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y)]]).transpose(2,0,1)
    m=np.repeat(np.eye(4)[None],len(data),axis=0)
    m[:,:3,:3]=cols*data[:,None,7:]
    m[:,:3,3]=data[:,4:7]
    return m

vertex_type=np.dtype([('pos','<3f4'),('normal','<3f4'),('uv','<2f4'),('joints','4u1'),('weights','4u1'),('slot','<u4')])
vertices=[];indices=[];parents=[];inverses=[];bind=[];names=[]
def read_model(name):
    b=(root/'Meshes'/f'{name}.glb').read_bytes()
    assert b[:4]==b'glTF'
    p=20+struct.unpack_from('<I',b,12)[0]
    g=json.loads(b[20:p])
    def array(i):
        t=g['accessors'][i];v=g['bufferViews'][t['bufferView']]
        off=p+8+v.get('byteOffset',0)+t.get('byteOffset',0)
        dtype={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[t['componentType']]
        width={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[t['type']]
        assert 'byteStride' not in v
        return np.frombuffer(b,dtype,offset=off,count=t['count']*width).reshape(t['count'],width)
    skin=g['skins'][0]
    skeleton=load(f'Meshes/{name}.mskeleton')['bones']
    local_names=[s['name'] for s in skeleton]
    base=len(parents)
    # Mofura orders siblings breadth first; the GLB joint palette follows the node tree.
    remap=np.array([local_names.index(g['nodes'][i]['name']) for i in skin['joints']])
    assert len(set(remap))==len(skeleton)
    inv=array(skin['inverseBindMatrices'])[np.argsort(remap)].reshape(-1,4,4)
    ref=transforms([s['referencePose'] for s in skeleton])
    m=matrices(ref)
    for i,s in enumerate(skeleton):
        par=s['parent']
        assert par<i
        if par>=0:m[i]=m[par]@m[i]
        parents.append(base+par if par>=0 else (names.index('WeaponProp02') if base else -1))
    error=np.abs(m@inv.transpose(0,2,1)-np.eye(4)).max(axis=(1,2))
    print(name,'bind max error',error.max(),'worst',local_names[error.argmax()])
    assert error.max()<1e-4, 'Skeleton does not match the supplied mesh'
    names.extend(local_names);inverses.extend(inv);bind.extend(ref)
    for sub in g['meshes'][0]['primitives']:
        a={k:array(v) for k,v in sub['attributes'].items()}
        v=np.zeros(len(a['POSITION']),vertex_type)
        v['pos']=a['POSITION'];v['normal']=a['NORMAL'];v['uv']=a['TEXCOORD_0']
        v['joints']=remap[a['JOINTS_0']]+base
        v['weights']=a['WEIGHTS_0']
        v['slot']=sub['material']+(8 if base else 0)
        assert np.min(v['weights'].sum(axis=1))>=252
        idx=array(sub['indices']).flatten().astype(np.uint32)
        assert len(idx)%3==0 and idx.max()<len(v)
        indices.extend(idx+sum(map(len,vertices)));vertices.append(v)
    return len(indices)
body=read_model('character')
read_model('weapon')
assert len(names)==180 and vertex_type.itemsize==44
v=np.concatenate(vertices)
clips=['idle','walk','run','sprint','jump','fall','dodgeForward','hitReact','attack1','attack2','attack3','attack4','skill','heavy','swordOpen']
with (out/'Player.rig').open('wb') as stream:
    stream.write(struct.pack('<4s5I',b'YNG1',len(names),len(v),len(indices),body,len(clips)))
    def put(data,dtype='<f4'):
        data=np.asarray(data,dtype)
        assert np.isfinite(data).all()
        stream.write(data.tobytes())
    put(parents,'<i4');put(inverses);put(bind)
    stream.write(v.tobytes());put(indices,'<u4')
    for key in clips:
        a=load(f'Animations/{key}.manim')
        tracks=sorted(a['tracks'],key=lambda x:x['bone'])
        assert [x['bone']for x in tracks]==list(range(len(tracks)))
        frames=len(tracks[0]['keys'])
        assert all(len(t['keys'])==frames for t in tracks)
        seq=transforms([k['transform']for t in tracks for k in t['keys']])
        seq=seq.reshape(len(tracks),frames,10).transpose(1,0,2)
        stream.write(struct.pack('<IIf',frames,len(tracks),a['duration']))
        put([k['time'] for k in tracks[0]['keys']])
        put(seq)
print(len(v),'vertices',len(indices)//3,'triangles',len(clips),'clips')
# Copy the original PNGs unchanged. Mips are built by the game's texture uploader.
for name in ['Bangs','Hair','Face','Body','Down','Up','Eye','Star','Sword']:
    pattern='T_3XingStar_D.png' if name=='Star' else 'T_Sword_BaseColor.png' if name=='Sword' else 'T_R2T1YangyangMd10011'+name+'_D.png'
    shutil.copyfile(root/'Textures'/pattern,out/(name+'.png'))
for part in ['Down_N','Up_N','Bangs_HM','Hair_HM']:
    shutil.copyfile(root/'Textures'/('T_R2T1YangyangMd10011'+part+'.png'),out/(part.replace('_','')+'.png'))
