#!/usr/bin/env python3
"""Convert the VCS2OMP static world into shared meshes, textures and instanced transforms.

Input is a checkout of spicybung/VCS2OMP (branch omp), plus the two CSV manifests
produced by import_vcs2omp.py. Source coordinates are GTA Z-up; output uses the
Venturas renderer's Y-up basis (x, z, -y).
"""
from __future__ import annotations
import csv, hashlib, json, math, struct, sys, zlib
from collections import defaultdict
from pathlib import Path
from rwfury import Dff, Txd

IDENTITY = (1.0,0.0,0.0, 0.0,1.0,0.0, 0.0,0.0,1.0)

def png(path: Path, w: int, h: int, rgba: bytes) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data)&0xffffffff)
    raw=b"".join(b"\0"+rgba[y*w*4:(y+1)*w*4] for y in range(h))
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">2I5B",w,h,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw,6))+chunk(b"IEND",b""))

def runtime_basis(x: float,y: float,z: float):
    return (x,z,-y)

def rotation_matrix(rx: float,ry: float,rz: float):
    x,y,z=(math.radians(v) for v in (rx,ry,rz))
    sx,cx=math.sin(x),math.cos(x); sy,cy=math.sin(y),math.cos(y); sz,cz=math.sin(z),math.cos(z)
    # Pawn Euler rotations are composed X then Y then Z (Rz * Ry * Rx).
    return (
        cz*cy, cz*sy*sx-sz*cx, cz*sy*cx+sz*sx,
        sz*cy, sz*sy*sx+cz*cx, sz*sy*cx-cz*sx,
        -sy, cy*sx, cy*cx
    )

def convert_rotation_to_runtime(r):
    # C * R * transpose(C), C maps source (x,y,z) -> runtime (x,z,-y).
    c=((1,0,0),(0,0,1),(0,-1,0))
    return tuple(tuple(sum(c[i][k]*r[k][l]*c[j][l] for k in range(3) for l in range(3)) for j in range(3)) for i in range(3))

def load_csv(path: Path):
    with path.open(newline="",encoding="utf-8") as f: return list(csv.DictReader(f))

def main(source: Path, placements_csv: Path, models_csv: Path, output: Path):
    placements=load_csv(placements_csv); registrations={int(r["model_id"]):r for r in load_csv(models_csv)}
    grouped=defaultdict(list)
    for row in placements:
        mid=int(row["model_id"])
        if mid in registrations: grouped[mid].append(row)
    missing=sorted({int(r["model_id"]) for r in placements}-set(registrations))
    if missing: raise SystemExit(f"Unregistered placed model IDs: {missing}")
    root=output/"world"; model_root=root/"models"; texture_root=root/"textures"; instance_root=root/"instances"
    for p in (model_root,texture_root,instance_root): p.mkdir(parents=True,exist_ok=True)
    texture_ids={}; converted=0; total_parts=0; texture_count=0; total_vertices=0
    for mid, rows in sorted(grouped.items()):
        reg=registrations[mid]
        dff_path=source/reg["dff"]; txd_path=source/reg["txd"]
        if not dff_path.is_file() or not txd_path.is_file():
            raise SystemExit(f"Missing model assets for {mid}: {dff_path} / {txd_path}")
        model=Dff.from_file(str(dff_path)); txd=Txd.from_file(str(txd_path))
        texmap={t.name.lower():t for t in txd.textures}
        meshes=model.to_generic_meshes()
        if not meshes: raise SystemExit(f"No renderable mesh for model {mid} ({dff_path.name})")
        out=model_root/str(mid); out.mkdir(parents=True,exist_ok=True)
        for stale in out.glob("part_*.bin"): stale.unlink()
        manifest=[]; part=0
        for mesh in meshes:
            if not mesh.indices: continue
            matrix=mesh.transform or [1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]
            positions=[]
            for i in range(0,len(mesh.positions),3):
                x,y,z=mesh.positions[i:i+3]
                qx=x*matrix[0]+y*matrix[4]+z*matrix[8]+matrix[12]
                qy=x*matrix[1]+y*matrix[5]+z*matrix[9]+matrix[13]
                qz=x*matrix[2]+y*matrix[6]+z*matrix[10]+matrix[14]
                positions.append(runtime_basis(qx,qy,qz))
            uv=mesh.texcoords[0] if mesh.texcoords else []
            verts=bytearray()
            for idx in mesh.indices:
                x,y,z=positions[idx]
                u=uv[idx*2] if len(uv)>=idx*2+2 else 0.0
                v=uv[idx*2+1] if len(uv)>=idx*2+2 else 0.0
                verts+=struct.pack("<6f",x,y,z,1.0,u,v)
            if not verts: continue
            (out/f"part_{part}.bin").write_bytes(struct.pack("<I",len(mesh.indices))+verts)
            texture_id=0xffffffff
            name=(mesh.texture_name or "").lower()
            tex=texmap.get(name)
            if tex is not None:
                key=hashlib.sha1((reg["txd"].lower()+"|"+name).encode()).hexdigest()[:16]
                if key not in texture_ids:
                    mips,_alpha=tex.to_rgba()
                    rgba=bytes(mips[0] if isinstance(mips,(list,tuple)) else mips)
                    if len(rgba)!=tex.width*tex.height*4: raise SystemExit(f"Invalid RGBA texture {reg['txd']}:{name}")
                    png(texture_root/f"{key}.png",tex.width,tex.height,rgba)
                    texture_ids[key]=len(texture_ids); texture_count+=1
                texture_id=texture_ids[key]
            manifest.append((len(mesh.indices),texture_id)); total_vertices+=len(mesh.indices); part+=1
        if not manifest: raise SystemExit(f"No triangle parts for model {mid}")
        with (out/"manifest.bin").open("wb") as f:
            f.write(struct.pack("<I",len(manifest)))
            for count,tid in manifest: f.write(struct.pack("<II",count,tid))
        (out/"source.txt").write_text(f"DFF: {reg['dff']}\nTXD: {reg['txd']}\nParts: {part}\nInstances: {len(rows)}\n",encoding="utf-8")
        total_parts+=part; converted+=1
    # Group placements by model. Every instance stores three affine rows (3x4 floats).
    for mid, rows in sorted(grouped.items()):
        out=instance_root/f"{mid}.bin"
        with out.open("wb") as f:
            f.write(struct.pack("<I",len(rows)))
            for row in rows:
                x,y,z=runtime_basis(float(row["x"]),float(row["y"]),float(row["z"]))
                rot=convert_rotation_to_runtime(rotation_matrix(float(row["rot_x"]),float(row["rot_y"]),float(row["rot_z"])))
                for axis in range(3):
                    f.write(struct.pack("<4f",*rot[axis],(x,y,z)[axis]))
    # Texture key table lets the Android loader resolve stable numeric texture IDs.
    with (root/"textures.csv").open("w",newline="",encoding="utf-8") as f:
        w=csv.writer(f); w.writerow(("texture_id","key"))
        for key,tid in sorted(texture_ids.items(),key=lambda item:item[1]): w.writerow((tid,key))
    summary={"placements":len(placements),"converted_models":converted,"mesh_parts":total_parts,
             "texture_images":texture_count,"triangle_vertices":total_vertices,"missing_model_ids":missing}
    (root/"summary.json").write_text(json.dumps(summary,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(summary,sort_keys=True))

if __name__=="__main__":
    if len(sys.argv)!=5: raise SystemExit("usage: convert_vcs2omp_world.py SOURCE_ROOT PLACEMENTS.csv MODELS.csv OUTPUT_DIR")
    main(Path(sys.argv[1]),Path(sys.argv[2]),Path(sys.argv[3]),Path(sys.argv[4]))
