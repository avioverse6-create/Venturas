#!/usr/bin/env python3
"""Convert an original static GTA SA RenderWare DFF/TXD pair to Venturas meshes."""
from __future__ import annotations
import math, struct, sys, zlib
from pathlib import Path
from rwfury import Dff, Txd

def write_png(path: Path, width: int, height: int, rgba: bytes) -> None:
    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
    stride=width*4
    raw=b"".join(b"\0"+rgba[y*stride:(y+1)*stride] for y in range(height))
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">2I5B",width,height,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))

def main(source: Path, out: Path) -> None:
    dffs=[p for p in source.rglob("*") if p.is_file() and p.suffix.lower()==".dff"]
    txds=[p for p in source.rglob("*") if p.is_file() and p.suffix.lower()==".txd"]
    if len(dffs)!=1 or len(txds)!=1: raise SystemExit(f"Expected exactly one DFF/TXD pair; got {len(dffs)}/{len(txds)}")
    model=Dff.from_file(str(dffs[0])); dictionary=Txd.from_file(str(txds[0]))
    texmap={t.name.lower():t for t in dictionary.textures}
    meshes=model.to_generic_meshes()
    if not meshes: raise SystemExit("Static DFF contains no renderable meshes")
    transformed=[]; allpoints=[]
    for mesh in meshes:
        m=mesh.transform or [1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]
        points=[]
        for i in range(0,len(mesh.positions),3):
            x,y,z=mesh.positions[i:i+3]
            q=(x*m[0]+y*m[4]+z*m[8]+m[12],x*m[1]+y*m[5]+z*m[9]+m[13],x*m[2]+y*m[6]+z*m[10]+m[14])
            points.append(q);allpoints.append(q)
        transformed.append((mesh,points))
    if not allpoints: raise SystemExit("DFF has no vertices")
    low=min(p[1] for p in allpoints)
    cx=sum(p[0] for p in allpoints)/len(allpoints);cz=sum(p[2] for p in allpoints)/len(allpoints)
    out.mkdir(parents=True,exist_ok=True)
    (out/"model_transform.bin").write_bytes(struct.pack("<4f",1.0,cx,low,cz))
    for stale in out.glob("part_*.*"): stale.unlink()
    count=0
    for mesh,points in transformed:
        if not mesh.indices: continue
        uv=mesh.texcoords[0] if mesh.texcoords else []
        verts=bytearray()
        for idx in mesh.indices:
            x,y,z=points[idx];u=uv[idx*2] if len(uv)>=idx*2+2 else 0.0;v=uv[idx*2+1] if len(uv)>=idx*2+2 else 0.0
            verts+=struct.pack("<6f",x,y,z,1.0,u,1.0-v)
        if not verts: continue
        (out/f"part_{count}.bin").write_bytes(struct.pack("<I",len(mesh.indices))+verts)
        tex=texmap.get((mesh.texture_name or "").lower())
        if tex:
            mipmaps,_=tex.to_rgba();rgba=mipmaps[0] if isinstance(mipmaps,(list,tuple)) else mipmaps
            write_png(out/f"part_{count}.png",tex.width,tex.height,bytes(rgba))
        count+=1
    if count==0: raise SystemExit("No triangle geometry exported")
    (out/"source.txt").write_text(f"Model: {dffs[0].name}\nTXD: {txds[0].name}\nStatic mesh parts: {count}\nOriginal RenderWare DFF/TXD; no generated geometry.\n")
    print(f"Imported original {dffs[0].name}: {count} static parts")

if __name__=="__main__":
    if len(sys.argv)!=3: raise SystemExit("usage: convert_static_dff.py source_dir output_dir")
    main(Path(sys.argv[1]),Path(sys.argv[2]))
