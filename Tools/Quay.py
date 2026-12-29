"""Adapt the supported city modules to the raised riverside landing in Source/Quay.h."""
from pathlib import Path
import argparse
import io
import numpy as np
from Vista import export_mesh

# Table top is 5 cm below its border before vertical scaling. The stair overlaps the rim by 10 cm.
PARTS = {
    'qDeck': ('Gro_25AM', (7.5, 6.36, 7.5)),
    'qStep': ('Sta_03AS', (3.24, .96, 2.21)),
    'qPost': ('Rai_04AS', (.225, 1.16, .225)),
    'qScreen': ('Rai_04BS', (.14, .89, 1.94)),
}

def hall(root, stream):
    """Open the corner sightlines while preserving the width of the eight timber posts."""
    buf = io.BytesIO()
    count = export_mesh(root, buf, 'qHall', 'Bui_15AM', (6.232, 7.12, 6.232))
    data = buf.getbuffer()
    vertex = np.dtype([('xyz','3f'),('uv','2f'),('ao','f'),('normal','3u1'),('mat','u1')])
    v = np.frombuffer(data, dtype=vertex, offset=36)
    assert len(v) == 3 * count and v.itemsize == 28
    p = v['xyz']
    n = v['normal'].astype('f') * (2 / 255) - 1
    # The plinth and outer eaves stay fixed. Shift the bays on each side by 36 cm.
    src = np.array([0, 1.29, 1.67, 2.13, 3.12])
    dst = np.array([0, .93, 1.31, 2.13, 3.12])
    for axis in (0, 2):
        q = np.abs(p[:,axis])
        slope = (np.diff(dst) / np.diff(src))[np.searchsorted(src[1:-1], q)]
        p[:,axis] = np.sign(p[:,axis]) * np.interp(q, src, dst)
        n[:,axis] /= slope
    n /= np.maximum(1e-6,np.linalg.norm(n, axis=1, keepdims=True))
    v['normal'] = np.rint(np.clip(n * .5 + .5, 0, 1) * 255)
    stream.write(data)
    return count

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('content', type=Path)
    root = parser.parse_args().content / 'Aki/Scene'
    target = Path(__file__).resolve().parents[1] / 'Content/Quay.mesh'
    work = target.with_suffix('.mesh.tmp')
    with work.open('wb') as stream:
        total = hall(root, stream) + sum(export_mesh(root, stream, key, *part) for key, part in PARTS.items())
    work.replace(target)
    print(len(PARTS)+1, 'landing modules,', total, 'triangles')
