"""Bake the user-supplied Role and NPC UEFormat exports. Run with Client/Content as argument."""

import argparse
import io
import json
import struct
from pathlib import Path

import numpy as np
import Vista
import zstandard
from PIL import Image

# Indices are paired with Source/Town.h. Recruits retain the same rig after joining.
ROLES = ["MaleXL/Jiyan", "FemaleXL/BaiLian", "FemaleM/Sanhua"]
CITIZENS = {
    "FemaleM": ["002", "005", "009", "041", "090", "088", "089", "121", "131", "155", "156"],
    "MaleM": ["002", "003", "006", "093", "094", "135", "173", "215", "216"],
    "MaleXL": ["001", "003"],
}
VERTEX = np.dtype(
    [
        ("pos", "3f"),
        ("normal", "3f"),
        ("uv", "2f"),
        ("bones", "4u1"),
        ("weights", "4u1"),
        ("layer", "<u4"),
        ("morph", "i1", (4, 4)),
    ]
)


def unpack(p):
    f = Vista.Reader(p.read_bytes())
    assert f.read(8) == b"UEFORMAT"
    kind = f.string()
    version = f.read(1)
    f.string()  # asset name
    f.string()  # package path
    if kind not in ("UEMODEL", "UEANIM") or version != b"\x0a":
        raise ValueError(p)
    if f.read(1) != b"\0":
        method = f.string()
        assert method == "ZSTD"
        sz = f.uint()
        f = Vista.Reader(zstandard.ZstdDecompressor().decompress(f.read(f.uint()), max_output_size=sz))
    return f


def skel(p):
    top = unpack(p).chunks()
    bones = top["SKELETON"].chunks()["BONES"]
    rows = [(bones.string(), *struct.unpack("<i10f", bones.read(44))) for _ in range(bones.uint())]
    return [s[0] for s in rows], np.array([s[1] for s in rows]), np.array([s[2:] for s in rows])


def matrices(data):
    x, y, z, w = data[..., 3:7].T
    m = np.repeat(np.eye(4)[None], len(data), axis=0)
    m[:, :3, :3] = (
        np.array(
            [
                [1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)],
                [2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)],
                [2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)],
            ]
        ).transpose(2, 0, 1)
        * data[:, None, 7:]
    )
    m[:, :3, 3] = data[:, :3]
    return m


def hierarchy(data, par):
    m = matrices(data)
    for i, j in enumerate(par):
        if j >= 0:
            m[i] = m[j] @ m[i]
    return m


def tracks(p):
    chunks = unpack(p).chunks()
    meta = chunks["METADATA"]
    frames, rate = meta.uint(), struct.unpack("<f", meta.read(4))[0]
    tr = chunks["TRACKS"]

    def keys(width):
        ar = tr.array(width + 1)
        return ar[:, 0].copy().view("i4"), ar[:, 1:]

    res = {tr.string(): [keys(3), keys(4), keys(3)] for _ in range(tr.uint())}
    return frames, rate, res


def skin(p, names):
    top = unpack(p).chunks()
    lod = top["LODS"]
    assert lod.uint() > 0 and lod.string() == "LOD0"
    attrs = lod.chunks()
    f = attrs["WEIGHTS"]
    w = np.frombuffer(f.getvalue()[4:], dtype=[("joint", "<u2"), ("index", "<u4"), ("mass", "<f4")])
    assert len(w) == f.uint() and w["joint"].max() < len(names)
    pos, no, idx, uv, mats, _ = Vista.read(p)
    # UEFormat uses centimetres, Z up, forward along +Y and the left hand on +X.
    pos[:, 0] *= -1
    no[:, 0] *= -1
    # Match the front-face convention of the existing inverted-hull outline pass.
    idx = idx[:, [0, 2, 1]]
    v = np.zeros(len(pos), dtype=VERTEX)
    v["pos"], v["normal"], v["uv"] = pos, no, uv
    assert len(idx) > 0 and idx.max() < len(v)
    w = w[np.lexsort((-w["mass"], w["index"]))]
    col = np.arange(len(w)) - np.repeat(
        np.flatnonzero(np.r_[True, np.diff(w["index"]) != 0]), np.bincount(w["index"])
    )
    keep = col < 4
    v["bones"][w["index"][keep], col[keep]] = w["joint"][keep]
    mass = np.zeros((len(v), 4))
    mass[w["index"][keep], col[keep]] = w["mass"][keep]
    assert mass.sum(1).min() > 0.22
    mass = np.rint(mass / mass.sum(1, keepdims=True) * 255).astype(int)
    mass[:, 0] += 255 - mass.sum(1)
    v["weights"] = mass
    assert (v["weights"].sum(1) == 255).all()
    stream = attrs.get("MORPHTARGETS", Vista.Reader(bytes(4)))
    channels = ["E_Close", "A", "I", "O"]
    for _ in range(stream.uint()):
        key = stream.string()
        n = stream.uint()
        a = np.frombuffer(stream.read(n * 28), dtype=[("delta", "<3f"), ("normal", "<3f"), ("i", "<u4")])
        if key in channels:
            # Quantize sparse facial displacements to +/-4cm, in mesh axes.
            xyz = a["delta"][:, [0, 2, 1]] * [-1, 1, 1]
            v["morph"][a["i"], channels.index(key), :3] = np.clip(np.rint(xyz * 127 / 4), -127, 127)
    assert v.itemsize == 60 and (np.abs(v["morph"]).max((0, 2)) > 0).all(), p
    return v, idx, mats


def motion(data):
    out = data[..., [3, 5, 4, 6, 0, 2, 1, 7, 9, 8]].copy()
    out[..., 0] *= -1
    out[..., 4:7] *= 0.01
    out[..., 4] *= -1
    return out.astype("<f4")


def sample(path, names, bind, limit=0):
    frames, rate, tr = tracks(path)
    duration = (frames - 1) / rate
    if limit:
        duration = min(duration, limit)
    xs = np.linspace(0, duration * rate, round(duration * 20) + 1)
    out = np.broadcast_to(bind, (len(xs), *bind.shape)).copy()
    for j, name in enumerate(names):
        if j == 0 or name not in tr:
            continue
        for (ix, x), i in zip(tr[name], (0, 3, 7)):
            if not len(ix):
                continue
            if i == 3:
                sign = np.r_[1, np.cumprod(np.where((x[:-1] * x[1:]).sum(1) < 0, -1, 1))]
                x = x * sign[:, None]
            if len(ix) == 1:
                y = x
            else:
                y = np.stack([np.interp(xs, ix, col) for col in x.T], 1)
            if i == 3:
                y = y / np.maximum(np.linalg.norm(y, axis=-1, keepdims=True), 1e-8)
            out[:, j, i : i + y.shape[-1]] = y
    # Root motion is integrated by the game's combat and pathfinding code.
    return duration, motion(out)


def texpath(base, asset, mat):
    if "XingStar" in mat:
        return base / "Role/CommonTexture/Star" / ("T_" + mat[3:].split("_")[0] + "_D.png"), 7
    label = mat[3:]
    if label.endswith("Md1001Eye"):
        label = label[:-3] + "1Eye"
    tex = next(asset.parents[1].rglob("T_" + label + "_D.png"))
    kind = (
        0
        if label.endswith("Bangs")
        else 1
        if label.endswith("Hair")
        else 2
        if label.endswith("Face")
        else 3
        if label.endswith("Body")
        else 6
        if label.endswith("Eye")
        else 4
    )
    return tex, kind


def bake_tex(tex, kind, out):
    with Image.open(tex) as source:
        rgb = source.convert("RGB").resize((1024, 1024), Image.Resampling.LANCZOS)
        mask = (
            source.getchannel("A").resize(rgb.size, Image.Resampling.LANCZOS)
            if kind == 7 and "A" in source.getbands()
            else Image.new("L", rgb.size, 0)
        )
    for i in range(9):
        side = 1024 >> i
        if i:
            rgb = rgb.resize((side, side), Image.Resampling.BOX)
            mask = mask.resize(rgb.size, Image.Resampling.BOX)
        a = rgb.copy()
        a.putalpha(mask)
        buf = io.BytesIO()
        a.save(buf, format="DDS", pixel_format="DXT5")
        b = buf.getvalue()
        assert b[84:88] == b"DXT5" and len(b) == 128 + side * side
        out.write(b[128:])


def assets(base):
    for key in ROLES:
        parent = base / "Role" / key
        p = next(parent.rglob("*Md10011.uemodel"))
        yield p, parent.parent / "BaseAnim", parent / "CommonAnim/Attack01.ueanim"
    for k, ids in CITIZENS.items():
        for num in ids:
            key = f"NH_{k}_{num}"
            parent = base / "NPC" / k
            yield parent / "Function" / key / "Model" / (key + ".uemodel"), parent / "BaseAnim", None


def bake(base, out):
    manifest = []
    models = list(assets(base))
    layers = {}
    with (out / "Cast.rig.tmp").open("wb") as f:

        def put(a):
            assert np.isfinite(a).all()
            f.write(a.astype("<f4").tobytes())

        f.write(struct.pack("<4sI", b"CST2", len(models)))
        for num, (p, anim, attack) in enumerate(models):
            names, par, b = skel(p)
            assert 0 < len(names) <= 240 and (par < np.arange(len(par))).all() and par.min() == -1
            v, idx, mats = skin(p, names)
            new = []
            ind = []
            count = 0
            for mat, _, start, size in mats:
                tex, kind = texpath(base, p, mat)
                assert tex.is_file(), tex
                layer = layers.setdefault((tex, kind), len(layers))
                used, inverse = np.unique(idx[start : start + size].flatten(), return_inverse=True)
                part = v[used]
                part["layer"] = ((layer + 1) << 8) | kind
                new.append(part)
                ind.append(inverse + count)
                count += len(part)
            vertices = np.concatenate(new)
            indices = np.concatenate(ind).astype("<u4")
            assert (
                len(indices) == idx.size
                and indices.max() < len(vertices)
                and all(np.isfinite(vertices[k]).all() for k in ("pos", "normal", "uv"))
            )
            keys = [
                "Pelvis",
                "Head",
                "LThigh",
                "LCalf",
                "LFoot",
                "RThigh",
                "RCalf",
                "RFoot",
                "LUpperArm",
                "LForearm",
                "LHand",
                "RUpperArm",
                "RForearm",
                "RHand",
            ]
            sockets = [names.index("Bip001" + key) for key in keys]
            body = hierarchy(b, par)
            foot = body[names.index("Bip001LToe0"), 2, 3] * 0.01
            height = body[sockets[1], 2, 3] * 0.01
            assert 1.2 < height < 1.8
            # The change of basis is its own inverse.
            basis = np.eye(4)[[0, 2, 1, 3]]
            basis[0, 0] = -1
            body[:, :3, 3] *= 0.01
            inv = np.linalg.inv(basis @ body @ basis).transpose(0, 2, 1)
            talk = anim / "Stand_Talk_Confident01_Loop.ueanim"
            clips = [
                (anim / "Stand1.ueanim", 0),
                (anim / ("Run_F.ueanim" if attack else "Walk_F.ueanim"), 0),
            ]
            if attack:
                clips.append((attack, [1.26, 1.44, 1.22][num]))
            elif talk.is_file():
                clips.append((talk, 4.25))
            f.write(
                struct.pack(
                    "<4If14I", len(names), len(vertices), len(indices), len(clips), height, *sockets
                )
            )
            f.write(par.astype("<i4").tobytes())
            put(inv)
            f.write(vertices.tobytes())
            f.write(indices.tobytes())
            for path, d in clips:
                seconds, a = sample(path, names, b, d)
                f.write(struct.pack("<If", len(a), seconds))
                put(a)
            manifest.append(
                {
                    "id": num,
                    "name": p.stem,
                    "triangles": len(indices) // 3,
                    "bones": len(names),
                    "head": round(height, 3),
                    "textures": [m[0] for m in mats],
                    "clips": [c.stem for c, _ in clips],
                }
            )
            print(
                num,
                p.stem,
                len(names),
                len(vertices),
                len(indices) // 3,
                round(height, 3),
                round(foot, 3),
                flush=True,
            )
    with (out / "Cast.bc3.tmp").open("wb") as f:
        f.write(struct.pack("<4sIII", b"CBC3", len(layers), 1024, 9))
        for tex, kind in layers:
            bake_tex(tex, kind, f)
    print(len(layers), "texture layers")
    for ext in ["rig", "bc3"]:
        (out / f"Cast.{ext}.tmp").replace(out / f"Cast.{ext}")
    (out / "Cast.json").write_text(json.dumps(manifest, indent=2), "utf8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("content", type=Path)
    bake(parser.parse_args().content / "Aki/Character", Path(__file__).resolve().parents[1] / "Content")
