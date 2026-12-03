#!/usr/bin/env python3
"""Convert VCS2OMP models into shared meshes, textures and instanced transforms."""
from __future__ import annotations
import csv, hashlib, json, math, re, struct, sys, zlib
from collections import defaultdict
from pathlib import Path
from rwfury import Dff, Txd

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
    return (cz*cy,cz*sy*sx-sz*cx,cz*sy*cx+sz*sx,
            sz*cy,sz*sy*sx+cz*cx,sz*sy*cx-cz*sx,
            -sy,cy*sx,cy*cx)

def convert_rotation_to_runtime(r):
    c=((1,0,0),(0,0,1),(0,-1,0))
    return tuple(tuple(sum(c[i][k]*r[k*3+l]*c[j][l] for k in range(3) for l in range(3)) for j in range(3)) for i in range(3))

def load_csv(path: Path):
    with path.open(newline="",encoding="utf-8") as f: return list(csv.DictReader(f))

def main(source: Path, placements_csv: Path, models_csv: Path, fallbacks_csv: Path, output: Path):
    placements=load_csv(placements_csv)
    registrations={int(r["model_id"]):r for r in load_csv(models_csv)}
    fallbacks={int(r["model_id"]):r["dff_stem"] for r in load_csv(fallbacks_csv)}
    dff_by_stem={p.stem.lower():p for p in (source/"models/vcs/DFF").glob("*.dff")}
    for mid,stem in fallbacks.items():
        if mid not in registrations:
            normalized=re.sub(r"_L\d+$","",stem,flags=re.IGNORECASE)
            path=dff_by_stem.get(stem.lower()) or dff_by_stem.get(normalized.lower())
            if path is None: raise SystemExit(f"No VCS2OMP DFF found for native model {mid} ({stem})")
            registrations[mid]={"model_id":mid,"dff":path.relative_to(source).as_posix(),"txd":""}
    grouped=defaultdict(list)
    for row in placements:
        mid=int(row["model_id"])
        if mid not in registrations: raise SystemExit(f"Unresolved model ID {mid}; missing AddSimpleModel mapping and fallback DFF")
        grouped[mid].append(row)

    root=output/"world"; model_root=root/"models"; texture_root=root/"textures"; instance_root=root/"instances"
    for folder in (model_root,texture_root,instance_root): folder.mkdir(parents=True,exist_ok=True)
    texture_ids=set(); converted=0; total_parts=0; total_vertices=0; untextured_models=[]; model_bounds={}
    txd_root=source/"models/vcs/TXD"
    txd_cache={}
    for mid,rows in sorted(grouped.items()):
        reg=registrations[mid]
        dff_rel=reg["dff"]
        dff_path=source/dff_rel if (source/dff_rel).is_file() else source/"models"/dff_rel
        txd_rel=reg["txd"]
        txd_path=(source/txd_rel if (source/txd_rel).is_file() else source/"models"/txd_rel) if txd_rel else None
        if not dff_path.is_file():
            raise SystemExit(f"Missing DFF for model {mid}: {dff_path}")
        if txd_path is not None and not txd_path.is_file():
            txd_path=None
        model=Dff.from_file(str(dff_path)); meshes=model.to_generic_meshes()
        if not meshes: raise SystemExit(f"No renderable mesh for model {mid} ({dff_path.name})")
        texture_names={str(mesh.texture_name).lower() for mesh in meshes if mesh.texture_name}
        txd=None
        if txd_path is not None:
            txd=Txd.from_file(str(txd_path))
        elif texture_names:
            best_score=0
            for candidate in txd_root.glob("*.txd"):
                if candidate not in txd_cache:
                    try: txd_cache[candidate]=Txd.from_file(str(candidate))
                    except Exception: txd_cache[candidate]=None
                candidate_txd=txd_cache[candidate]
                if candidate_txd is None: continue
                score=len(texture_names & {t.name.lower() for t in candidate_txd.textures})
                if score>best_score: txd_path,txd,best_score=candidate,candidate_txd,score
        texmap={t.name.lower():t for t in txd.textures} if txd is not None else {}
        txd_label=txd_path.relative_to(source).as_posix() if txd_path is not None else "untextured"
        if not texmap: untextured_models.append(mid)

        out=model_root/str(mid); out.mkdir(parents=True,exist_ok=True)
        for stale in out.glob("part_*.bin"): stale.unlink()
        manifest=[]; part=0; model_points=[]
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
            model_points.extend(positions)
            uv=mesh.texcoords[0] if mesh.texcoords else []
            verts=bytearray()
            for idx in mesh.indices:
                x,y,z=positions[idx]
                u=uv[idx*2] if len(uv)>=idx*2+2 else 0.0
                v=uv[idx*2+1] if len(uv)>=idx*2+2 else 0.0
                verts+=struct.pack("<6f",x,y,z,1.0,u,v)
            if not verts: continue
            (out/f"part_{part}.bin").write_bytes(struct.pack("<I",len(mesh.indices))+verts)
            texture_key=""; name=(mesh.texture_name or "").lower(); tex=texmap.get(name)
            is_water = any(tag in dff_path.stem.lower() for tag in ("oceandn", "water", "river", "sea", "canal", "lake", "pool"))
            if is_water:
                texture_key = "venturas_water"
                if texture_key not in texture_ids:
                    rgba = bytearray()
                    for py in range(64):
                        for px in range(64):
                            wave = math.sin(px * 0.34 + math.sin(py * 0.17) * 1.8) + 0.45 * math.sin(py * 0.51 - px * 0.09)
                            light = int(8 + max(0.0, wave) * 9)
                            rgba.extend((10 + light, 72 + light * 2, 132 + light * 2, 255))
                    png(texture_root / "venturas_water.png", 64, 64, bytes(rgba))
                    texture_ids.add(texture_key)
            elif tex is not None:
                texture_key=hashlib.sha1((txd_label.lower()+"|"+name).encode()).hexdigest()[:16]
                if texture_key not in texture_ids:
                    mips,_alpha=tex.to_rgba()
                    rgba=bytes(mips[0] if isinstance(mips,(list,tuple)) else mips)
                    if len(rgba)!=tex.width*tex.height*4: raise SystemExit(f"Invalid RGBA texture {txd_label}:{name}")
                    png(texture_root/f"{texture_key}.png",tex.width,tex.height,rgba)
                    texture_ids.add(texture_key)
            manifest.append((len(mesh.indices),texture_key)); total_vertices+=len(mesh.indices); part+=1
        if not manifest: raise SystemExit(f"No triangle parts for model {mid}")
        with (out/"manifest.bin").open("wb") as f:
            f.write(struct.pack("<I",len(manifest)))
            for count,key in manifest:
                f.write(struct.pack("<I",count)); f.write(key.encode("ascii")[:16].ljust(16,bytes([0])))
        (out/"source.txt").write_text(f"DFF: {reg['dff']}\nTXD: {txd_label}\nParts: {part}\nInstances: {len(rows)}\n",encoding="utf-8")
        if model_points:
            model_bounds[mid]=tuple(min(p[i] for p in model_points) for i in range(3))+tuple(max(p[i] for p in model_points) for i in range(3))
        total_parts+=part; converted+=1

    # Remove foliage and street furniture placed inside the usable road lanes.
    road_tags=("road","bridge","street","sidewalk","pavement","kerb","asphalt","dockroads")
    prop_tags=("bush","tree","palm","streetlamp","lamppost","lampost","lamp","bollard","shrub")
    road_regions=[]
    for mid,rows in grouped.items():
        stem=Path(registrations[mid]["dff"]).stem.lower()
        if mid not in model_bounds or not any(tag in stem for tag in road_tags): continue
        bounds=model_bounds[mid]; lo,hi=bounds[:3],bounds[3:]
        for row in rows:
            pos=runtime_basis(float(row["x"]),float(row["y"]),float(row["z"]))
            rot=convert_rotation_to_runtime(rotation_matrix(float(row["rot_x"]),float(row["rot_y"]),float(row["rot_z"])))
            road_regions.append((lo,hi,pos,rot))
    def placed_inside_road(row):
        px,py,pz=runtime_basis(float(row["x"]),float(row["y"]),float(row["z"]))
        for lo,hi,pos,rot in road_regions:
            delta=(px-pos[0],py-pos[1],pz-pos[2])
            local=[sum(rot[i][j]*delta[i] for i in range(3)) for j in range(3)]
            margin_x=min(1.0,(hi[0]-lo[0])*0.15); margin_z=min(1.0,(hi[2]-lo[2])*0.15)
            if lo[0]+margin_x<=local[0]<=hi[0]-margin_x and lo[2]+margin_z<=local[2]<=hi[2]-margin_z and -3.0<=local[1]<=4.0:
                return True
        return False
    for mid,rows in list(grouped.items()):
        stem=Path(registrations[mid]["dff"]).stem.lower()
        if any(tag in stem for tag in prop_tags):
            grouped[mid]=[row for row in rows if not placed_inside_road(row)]

    # Each placement is a 3x4 affine matrix in the runtime coordinate basis.
    for mid,rows in sorted(grouped.items()):
        with (instance_root/f"{mid}.bin").open("wb") as f:
            f.write(struct.pack("<I",len(rows)))
            for row in rows:
                x,y,z=runtime_basis(float(row["x"]),float(row["y"]),float(row["z"]))
                rot=convert_rotation_to_runtime(rotation_matrix(float(row["rot_x"]),float(row["rot_y"]),float(row["rot_z"])))
                for axis in range(3): f.write(struct.pack("<4f",*rot[axis],(x,y,z)[axis]))
    collision_records=[]; ground_records=[]
    road_tags=("road","bridge","street","sidewalk","pavement","kerb","asphalt","dockroads")
    for mid,rows in sorted(grouped.items()):
        bounds=model_bounds[mid]
        min_corner,max_corner=bounds[:3],bounds[3:]
        if any(max_corner[i]-min_corner[i]<0.05 for i in range(3)) or max(max_corner[i]-min_corner[i] for i in range(3))>120.0:
            continue
        corners=[(x,y,z) for x in (min_corner[0],max_corner[0])
                         for y in (min_corner[1],max_corner[1])
                         for z in (min_corner[2],max_corner[2])]
        for row in rows:
            tx,ty,tz=runtime_basis(float(row["x"]),float(row["y"]),float(row["z"]))
            rot=convert_rotation_to_runtime(rotation_matrix(float(row["rot_x"]),float(row["rot_y"]),float(row["rot_z"])))
            world_points=[tuple(sum(rot[i][j]*corner[j] for j in range(3))+(tx,ty,tz)[i] for i in range(3)) for corner in corners]
            lo=[min(p[i] for p in world_points) for i in range(3)]
            hi=[max(p[i] for p in world_points) for i in range(3)]
            record=(lo[0]-0.12,lo[1],lo[2]-0.12,hi[0]+0.12,hi[1],hi[2]+0.12)
            collision_records.append(record)
            if any(tag in Path(registrations[mid]["dff"]).stem.lower() for tag in road_tags):
                ground_records.append(record)
    with (root/"collisions.bin").open("wb") as f:
        f.write(struct.pack("<I",len(collision_records)))
        for record in collision_records: f.write(struct.pack("<6f",*record))
    with (root/"ground.bin").open("wb") as f:
        f.write(struct.pack("<I",len(ground_records)))
        for record in ground_records: f.write(struct.pack("<6f",*record))
    summary={"placements":len(placements),"converted_models":converted,"mesh_parts":total_parts,
             "texture_images":len(texture_ids),"triangle_vertices":total_vertices,
             "untextured_models":untextured_models,"collision_boxes":len(collision_records),"ground_surfaces":len(ground_records)}
    (root/"summary.json").write_text(json.dumps(summary,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(summary,sort_keys=True))

if __name__=="__main__":
    if len(sys.argv)!=6: raise SystemExit("usage: convert_vcs2omp_world.py SOURCE_ROOT PLACEMENTS.csv MODELS.csv FALLBACKS.csv OUTPUT_DIR")
    main(Path(sys.argv[1]),Path(sys.argv[2]),Path(sys.argv[3]),Path(sys.argv[4]),Path(sys.argv[5]))
