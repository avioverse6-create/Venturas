#!/usr/bin/env python3
"""Convert a downloaded GTA RenderWare CJ DFF/TXD pair into Venturas runtime meshes.

Uses rwfury (MIT) for RenderWare decoding. The generated files are build outputs,
not checked-in game assets.
"""
from __future__ import annotations
import math, os, struct, sys, zlib
from pathlib import Path
from rwfury import Dff, Txd

def png(path: Path, width: int, height: int, rgba: bytes) -> None:
    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)
    stride = width * 4
    raw = b"".join(b"\0" + rgba[y*stride:(y+1)*stride] for y in range(height))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", width, height, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))

def main(root: Path, out: Path) -> None:
    # pathlib glob patterns are case-sensitive on the Linux build runner.
    dffs = sorted((p for p in root.rglob("*") if p.is_file() and p.suffix.lower() == ".dff"), key=lambda p: (("cj" not in p.stem.lower()), len(p.name)))
    txds = sorted(p for p in root.rglob("*") if p.is_file() and p.suffix.lower() == ".txd")
    if not dffs or not txds:
        raise SystemExit(f"Expected a DFF and TXD in {root}; found {len(dffs)} DFF and {len(txds)} TXD files")
    dff_path = dffs[0]
    txd_path = next((p for p in txds if p.stem.lower() == dff_path.stem.lower()), txds[0])
    model = Dff.from_file(str(dff_path))
    textures = Txd.from_file(str(txd_path))
    texmap = {t.name.lower(): t for t in textures.textures}
    meshes = model.to_generic_meshes()
    if not meshes:
        raise SystemExit(f"No renderable geometry in {dff_path}")
    # Bake each atomic's frame transform and normalize the model to 1.8 m high.
    transformed = []
    ys = []
    for mesh in meshes:
        p = mesh.positions
        m = mesh.transform or [1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1]
        xyz = []
        for i in range(0, len(p), 3):
            x,y,z = p[i:i+3]
            qx = x*m[0] + y*m[4] + z*m[8] + m[12]
            qy = x*m[1] + y*m[5] + z*m[9] + m[13]
            qz = x*m[2] + y*m[6] + z*m[10] + m[14]
            xyz.append((qx,qy,qz)); ys.append(qy)
        transformed.append((mesh, xyz))
    low, high = min(ys), max(ys)
    if high-low < 1e-4:
        raise SystemExit("CJ model has invalid vertical bounds")
    scale = 1.8/(high-low)
    cx = sum(p[0] for _,pts in transformed for p in pts)/sum(len(pts) for _,pts in transformed)
    cz = sum(p[2] for _,pts in transformed for p in pts)/sum(len(pts) for _,pts in transformed)
    out.mkdir(parents=True, exist_ok=True)
    # Remove stale output so the runtime cannot mix model versions.
    for stale in out.glob("part_*.*"):
        stale.unlink()
    part_id = 0
    for mesh, points in transformed:
        if not mesh.indices:
            continue
        uv = mesh.texcoords[0] if mesh.texcoords else []
        verts = bytearray()
        for idx in mesh.indices:
            x,y,z = points[idx]
            u = uv[idx*2] if len(uv) >= idx*2+2 else 0.0
            v = uv[idx*2+1] if len(uv) >= idx*2+2 else 0.0
            # Venturas uses Y-up world coordinates and Z-forward player heading.
            verts += struct.pack("<6f", (x-cx)*scale, (y-low)*scale, (z-cz)*scale, 1.0, u, 1.0-v)
        if not verts:
            continue
        if part_id >= 32:
            raise SystemExit(f"CJ DFF has more than 32 renderable parts; refusing a truncated model ({dff_path})")
        name = (mesh.texture_name or "").lower()
        tex = texmap.get(name)
        if tex is not None:
            mipmaps, _alpha = tex.to_rgba()
            rgba = mipmaps[0] if isinstance(mipmaps, (list, tuple)) else mipmaps
            rgba = bytes(rgba)
            if len(rgba) != tex.width * tex.height * 4:
                raise SystemExit(f"Unexpected RGBA texture payload for {name}: {len(rgba)} bytes")
            png(out / f"part_{part_id}.png", tex.width, tex.height, rgba)
        header = struct.pack("<I", len(mesh.indices))
        (out / f"part_{part_id}.bin").write_bytes(header + verts)
        part_id += 1
    if part_id == 0:
        raise SystemExit("DFF contained no triangle meshes")
    (out / "source.txt").write_text(
        f"Source archive: Default Cutscene and Ped CJ Model\nSource page: https://www.gtainside.com/sanandreas/skins/188366-default-cutscene-and-ped-cj-model/\nDFF: {dff_path.name}\nTXD: {txd_path.name}\n"
        f"RenderWare meshes: {part_id}\nOriginal model skeleton: {len(model.get_hanim_bones())} HAnim bones\n",
        encoding="utf-8")
    print(f"Converted {dff_path.name}: {part_id} textured mesh parts, {len(model.get_hanim_bones())} skeleton bones")

if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: convert_cj.py extracted_model_dir output_dir")
    main(Path(sys.argv[1]), Path(sys.argv[2]))
