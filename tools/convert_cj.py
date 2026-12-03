#!/usr/bin/env python3
"""Convert a downloaded GTA RenderWare CJ DFF/TXD pair into Venturas runtime meshes.

Uses rwfury (MIT) for RenderWare decoding. The generated files are build outputs,
not checked-in game assets.
"""
from __future__ import annotations
import json, math, os, struct, sys, zlib
from pathlib import Path
from rwfury import Dff, Txd
from rwfury.dff_parts.mesh_export import expand_bin_mesh_indices

def png(path: Path, width: int, height: int, rgba: bytes) -> None:
    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)
    stride = width * 4
    raw = b"".join(b"\0" + rgba[y*stride:(y+1)*stride] for y in range(height))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", width, height, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))

def main(root: Path, out: Path) -> None:
    # pathlib glob patterns are case-sensitive on the Linux build runner.
    dffs = [p for p in root.rglob("*") if p.is_file() and p.suffix.lower() == ".dff"]
    txds = [p for p in root.rglob("*") if p.is_file() and p.suffix.lower() == ".txd"]
    if not dffs or not txds:
        raise SystemExit(f"Expected a DFF and TXD in {root}; found {len(dffs)} DFF and {len(txds)} TXD files")
    # This archive has player.dff (normal pedestrian) and csplay.dff (cutscene).
    # Always select the normal pedestrian model for the controllable character.
    dff_path = next((p for p in dffs if p.stem.lower() == "player"), None)
    if dff_path is None:
        dff_path = next((p for p in dffs if "cj" in p.stem.lower()), None)
    if dff_path is None:
        raise SystemExit("Archive has no player.dff or explicitly named CJ DFF; refusing to import a cutscene model by accident")
    txd_path = next((p for p in txds if p.stem.lower() == dff_path.stem.lower()), None)
    if txd_path is None:
        raise SystemExit(f"No matching TXD found for {dff_path.name}")
    model = Dff.from_file(str(dff_path))
    textures = Txd.from_file(str(txd_path))
    texmap = {t.name.lower(): t for t in textures.textures}
    meshes = model.to_generic_meshes()
    # GenericMesh bone_indices are compact palette slots. Expand them through
    # each source geometry's used_bone_indices table to HAnim node_index values,
    # which are the stable indices shared by DFF skeletons and IFP tracks.
    mesh_geometry_indices = []
    for atomic in model.atomics:
        geom = model.geometries[atomic.geometry_index]
        if geom.bin_mesh and geom.bin_mesh.splits:
            for split in geom.bin_mesh.splits:
                if split.material_index >= len(geom.materials):
                    continue
                expanded = expand_bin_mesh_indices(split.indices, geom.bin_mesh.flags)
                if expanded:
                    mesh_geometry_indices.append(atomic.geometry_index)
        else:
            for mat_idx in range(len(geom.materials)):
                if any(tri[3] == mat_idx for tri in geom.triangles):
                    mesh_geometry_indices.append(atomic.geometry_index)
    if len(mesh_geometry_indices) != len(meshes):
        raise SystemExit(
            "Cannot associate exported material meshes with their source skin palettes"
        )
    if not meshes:
        raise SystemExit(f"No renderable geometry in {dff_path}")
    skeleton = model.get_hanim_bones()
    skinned_geometries = [g for g in model.geometries if g.skin is not None]
    if not skeleton or not skinned_geometries:
        raise SystemExit(
            f"{dff_path.name} is not a rigged pedestrian model "
            f"(HAnim bones={len(skeleton)}, skinned geometries={len(skinned_geometries)})"
        )
    if not any(mesh.has_skinning for mesh in meshes):
        raise SystemExit("DFF has a skeleton but exported meshes contain no vertex skin weights")
    # Bake each atomic's frame transform and normalize the model to 1.8 m high.
    transformed = []
    ys = []
    for mesh in meshes:
        p = mesh.positions
        m = mesh.transform or [1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1]
        xyz = []
        for i in range(0, len(p), 3):
            x,y,z = p[i:i+3]
            # rwfury exposes the DFF frame rotation as a row-major 3x3.
            # Apply that basis directly to the column-vector vertex.
            # DFF frame matrices are stored as row-major basis rows for
            # RenderWare's row-vector convention. Convert with the transposed
            # basis when applying them to our column-vector vertices.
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
    skin_part_count = 0
    for mesh_index, (mesh, points) in enumerate(transformed):
        source_geom = model.geometries[mesh_geometry_indices[mesh_index]]
        if not mesh.indices:
            continue
        if not mesh.has_skinning:
            raise SystemExit(f"Pedestrian mesh {mesh.name!r} has no skin weights; refusing a partly rigid CJ")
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
        # Preserve the original four-influence skin data alongside the bind-pose
        # vertex stream. This preserves the original influences for the Android skinning path.
        if mesh.has_skinning:
            # Store this geometry's own inverse-bind palette beside the part.
            # A DFF may reuse a skeleton across geometries while each geometry
            # carries its own SkinPLG inverse matrices.
            skin_plugin = source_geom.skin
            if len(skin_plugin.inverse_matrices) != skin_plugin.num_bones:
                raise SystemExit(f"Incomplete inverse-bind matrices in mesh {mesh.name!r}")
            bind_palette = [None] * 64
            for node_index in range(64):
                bind_palette[node_index] = (
                    [1.0, 0.0, 0.0, 0.0,
                     0.0, 1.0, 0.0, 0.0,
                     0.0, 0.0, 1.0, 0.0,
                     0.0, 0.0, 0.0, 1.0]
                )
            # Only bones with non-zero vertex influence need a real inverse-bind
            # matrix. Some community-exported DFFs contain NaN placeholders for
            # unused palette entries; keep those slots identity, but never mask
            # an invalid matrix that can deform an actual vertex.
            # This community CJ rig has a small number of vertex influences
            # outside its declared used-bone remap table. Redirect only those
            # malformed influences to the pelvis/root palette entry.
            pelvis = next((b for b in skeleton if int(b.node_id) == 1), skeleton[0])
            pelvis_node = int(pelvis.node_index)
            fallback_slot = next(
                (i for i, node in enumerate(skin_plugin.used_bone_indices)
                 if int(node) == pelvis_node), 0
            )
            active_bones = set()
            for vertex_slot, weight in zip(mesh.bone_indices, mesh.bone_weights):
                if weight > 1e-8:
                    slot = int(vertex_slot)
                    if slot < 0 or slot >= len(skin_plugin.used_bone_indices):
                        slot = fallback_slot
                    active_bones.add(int(skin_plugin.used_bone_indices[slot]))
            for node_index in skin_plugin.used_bone_indices:
                if node_index < 0 or node_index >= 64 or node_index >= len(skin_plugin.inverse_matrices):
                    raise SystemExit(f"Invalid inverse-bind palette in mesh {mesh.name!r}")
                raw_matrix = [float(v) for v in skin_plugin.inverse_matrices[node_index]]
                if len(raw_matrix) != 16:
                    raise SystemExit(f"Invalid inverse-bind matrix size for bone {node_index}")
                # RenderWare RwMatrix is four padded 3D vectors (right, up,
                # at, position), not a conventional flat 4x4. The fourth float
                # in each vector is flags/padding and may contain NaN/garbage.
                # Rebuild a clean row-major affine matrix from the 12 real values.
                meaningful = [raw_matrix[i] for i in (0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14)]
                if not all(math.isfinite(v) for v in meaningful):
                    if int(node_index) in active_bones:
                        raise SystemExit(
                            f"Invalid inverse-bind basis for active bone {node_index} "
                            f"in mesh {mesh.name!r}: {raw_matrix!r}"
                        )
                    continue
                matrix = [
                    raw_matrix[0], raw_matrix[4], raw_matrix[8], raw_matrix[12],
                    raw_matrix[1], raw_matrix[5], raw_matrix[9], raw_matrix[13],
                    raw_matrix[2], raw_matrix[6], raw_matrix[10], raw_matrix[14],
                    0.0, 0.0, 0.0, 1.0,
                ]
                bind_palette[int(node_index)] = matrix
            bind_blob = bytearray()
            for matrix in bind_palette:
                bind_blob += struct.pack("<16f", *matrix)
            (out / f"part_{part_id}.bind.bin").write_bytes(bind_blob)
            if len(mesh.bone_indices) != mesh.vertex_count * 4 or len(mesh.bone_weights) != mesh.vertex_count * 4:
                raise SystemExit(f"Incomplete skin weights in mesh {mesh.name!r}")
            skin = bytearray()
            for idx in mesh.indices:
                palette_slots = mesh.bone_indices[idx*4:idx*4+4]
                weights = mesh.bone_weights[idx*4:idx*4+4]
                if len(palette_slots) != 4 or len(weights) != 4:
                    raise SystemExit(f"Incomplete bone indices in mesh {mesh.name!r}")
                palette = source_geom.skin.used_bone_indices
                # Repair malformed out-of-range slots in this third-party rig
                # by assigning their influence to the pelvis/root bone.
                palette_slots = [
                    int(slot) if 0 <= int(slot) < len(palette) else fallback_slot
                    for slot in palette_slots
                ]
                bones = [int(palette[slot]) for slot in palette_slots]
                valid_node_indices = {int(bone.node_index) for bone in skeleton}
                if any(b not in valid_node_indices or b > 63 for b in bones):
                    raise SystemExit(f"Skin palette references an unknown/out-of-range HAnim node index in mesh {mesh.name!r}")
                if any(not math.isfinite(w) or w < 0.0 for w in weights):
                    raise SystemExit(f"Invalid skin weights in mesh {mesh.name!r}")
                total = sum(weights)
                if total <= 1e-8:
                    raise SystemExit(f"Zero skin weights in mesh {mesh.name!r}")
                skin += struct.pack("<4B4f", *bones, *(w/total for w in weights))
            (out / f"part_{part_id}.skin.bin").write_bytes(struct.pack("<I", len(mesh.indices)) + skin)
            skin_part_count += 1
        part_id += 1
    if part_id == 0:
        raise SystemExit("DFF contained no triangle meshes")
    # Keep the actual HAnim IDs, frame hierarchy and inverse bind matrices.
    # These are required to turn the preserved vertex influences into animation.
    skeleton_data = {
        "bone_count": len(skeleton),
        "bones": [
            {
                "node_id": int(bone.node_id),
                "node_index": int(bone.node_index),
                "flags": int(bone.flags),
                "frame_index": model.get_hanim_frame_index(bone.node_id),
            }
            for bone in skeleton
        ],
        "frames": [
            {
                "name": frame.name,
                "parent": int(frame.parent),
                "position": list(frame.position),
                "rotation_matrix": list(frame.rotation_matrix),
                "hanim_node_id": int(frame.hanim.node_id) if frame.hanim else None,
            }
            for frame in model.frames
        ],
        "inverse_bind_matrices": [
            [list(row) for row in geom.skin.inverse_matrices]
            for geom in model.geometries if geom.skin is not None
        ],
    }
    (out / "skeleton.json").write_text(json.dumps(skeleton_data, separators=(",", ":")), encoding="utf-8")
    (out / "source.txt").write_text(
        f"Source archive: Default Cutscene and Ped CJ Model\nSource page: https://www.gtainside.com/sanandreas/skins/188366-default-cutscene-and-ped-cj-model/\nDFF: {dff_path.name}\nTXD: {txd_path.name}\n"
        f"RenderWare meshes: {part_id}\nOriginal model skeleton: {len(skeleton)} HAnim bones\n"
        f"Skinned geometries: {len(skinned_geometries)}\n"
        f"Exported skin-weight parts: {skin_part_count}\n"
        f"Skin indices remapped from compact geometry palettes to HAnim node indices\n"
        f"Exported skeleton: skeleton.json ({len(skeleton)} bones)\n"
        f"Runtime: four-weight GPU skinning with per-mesh inverse bind matrices and sampled GTA IFP clips\n",
        encoding="utf-8")
    print(f"Converted normal pedestrian {dff_path.name}: {part_id} mesh parts, "
          f"{len(skeleton)} HAnim bones, {len(skinned_geometries)} skinned geometries "
          f"(skinned mesh with per-mesh inverse bind palettes)")

if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: convert_cj.py extracted_model_dir output_dir")
    main(Path(sys.argv[1]), Path(sys.argv[2]))
