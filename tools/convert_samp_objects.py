#!/usr/bin/env python3
"""Convert original static GTA SA DFF/TXD map objects to Venturas GPU buffers."""
from __future__ import annotations
import json, math, struct, sys, zlib
from pathlib import Path
from rwfury import Dff, Txd

def write_png(path: Path, w: int, h: int, rgba: bytes) -> None:
    def chunk(tag, data):
        return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data)&0xffffffff)
    raw=b"".join(b"\0"+rgba[y*w*4:(y+1)*w*4] for y in range(h))
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">2I5B",w,h,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))

def convert(dff_path: Path, txd_path: Path, out: Path) -> int:
    model=Dff.from_file(str(dff_path)); txd=Txd.from_file(str(txd_path))
    texmap={t.name.lower():t for t in txd.textures}
    meshes=model.to_generic_meshes()
    if not meshes: raise SystemExit(f"No renderable mesh in {dff_path}")
    out.mkdir(parents=True,exist_ok=True)
    for p in out.glob("part_*.*"): p.unlink()
    written=0; allpoints=[]
    for mesh in meshes:
        if not mesh.indices: continue
        matrix=mesh.transform or [1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]
        points=[]
        for i in range(0,len(mesh.positions),3):
            x,y,z=mesh.positions[i:i+3]
            q=(x*matrix[0]+y*matrix[4]+z*matrix[8]+matrix[12],
               x*matrix[1]+y*matrix[5]+z*matrix[9]+matrix[13],
               x*matrix[2]+y*matrix[6]+z*matrix[10]+matrix[14])
            points.append(q); allpoints.append(q)
        uv=mesh.texcoords[0] if mesh.texcoords else []
        verts=bytearray()
        for idx in mesh.indices:
            x,y,z=points[idx]; u=uv[idx*2] if len(uv)>=idx*2+2 else 0.0; v=uv[idx*2+1] if len(uv)>=idx*2+2 else 0.0
            verts+=struct.pack("<6f",x,y,z,1.0,u,1.0-v)
        if not verts: continue
        (out/f"part_{written}.bin").write_bytes(struct.pack("<I",len(mesh.indices))+verts)
        tex=texmap.get((mesh.texture_name or "").lower())
        if tex:
            mips,_=tex.to_rgba(); rgba=bytes(mips[0] if isinstance(mips,(list,tuple)) else mips)
            if len(rgba)==tex.width*tex.height*4:
                write_png(out/f"part_{written}.png",tex.width,tex.height,rgba)
        written+=1
    if not written: raise SystemExit(f"No triangles in {dff_path}")
    xs=[p[0] for p in allpoints]; ys=[p[1] for p in allpoints]; zs=[p[2] for p in allpoints]
    bounds={"min":[min(xs),min(ys),min(zs)],"max":[max(xs),max(ys),max(zs)],"parts":written}
    (out/"object.json").write_text(json.dumps(bounds),encoding="utf-8")
    cx=(min(xs)+max(xs))*0.5; cz=(min(zs)+max(zs))*0.5
    (out/"transform.bin").write_bytes(struct.pack("<4f",1.0,cx,min(ys),cz))
    (out/"source.txt").write_text(f"Original GTA SA DFF: {dff_path.name}\nOriginal GTA SA TXD: {txd_path.name}\nStatic mesh parts: {written}\n",encoding="utf-8")
    print(f"Converted {dff_path.name}: {written} static parts; bounds={bounds}")
    return written

if __name__=="__main__":
    if len(sys.argv)!=4: raise SystemExit("usage: convert_samp_objects.py SOURCE_DIR OUTPUT_DIR OBJECT")
    root,out,obj=Path(sys.argv[1]),Path(sys.argv[2]),sys.argv[3]
    mapping={"house":("compmedhos3_lae.dff","comedhos1_la.txd"),"tower":("a51_spottower.dff","milbase.txd")}
    dff,txd=mapping[obj]
    convert(root/dff,root/txd,out)
