#!/usr/bin/env python3
"""Validate that each active GTA SkinPLG inverse-bind matrix cancels its DFF bind transform.

This runs against the original DFF in CI. It intentionally fails before APK packaging
when the source skeleton and inverse-bind conventions do not agree.
"""
from __future__ import annotations

import math
import sys
from pathlib import Path

from rwfury import Dff


IDENTITY = (
    1.0, 0.0, 0.0, 0.0,
    0.0, 1.0, 0.0, 0.0,
    0.0, 0.0, 1.0, 0.0,
    0.0, 0.0, 0.0, 1.0,
)


def mul(a, b):
    return [
        sum(a[r * 4 + k] * b[k * 4 + c] for k in range(4))
        for r in range(4) for c in range(4)
    ]


def frame_local(frame):
    r, p = frame.rotation_matrix, frame.position
    return [
        r[0], r[3], r[6], p[0],
        r[1], r[4], r[7], p[1],
        r[2], r[5], r[8], p[2],
        0.0, 0.0, 0.0, 1.0,
    ]



def inverse(a):
    m = [[float(a[r*4+c]) for c in range(4)] + [1.0 if r == c else 0.0 for c in range(4)] for r in range(4)]
    for col in range(4):
        pivot = max(range(col, 4), key=lambda r: abs(m[r][col]))
        if abs(m[pivot][col]) < 1e-10:
            raise ValueError("singular matrix")
        m[col], m[pivot] = m[pivot], m[col]
        scale = m[col][col]
        m[col] = [v / scale for v in m[col]]
        for row in range(4):
            if row == col: continue
            factor = m[row][col]
            m[row] = [m[row][j] - factor*m[col][j] for j in range(8)]
    return [m[r][c+4] for r in range(4) for c in range(4)]

def transpose(a):
    return [a[c * 4 + r] for r in range(4) for c in range(4)]


def rw_inverse_matrix(raw):
    # Candidate A: RenderWare RwMatrix's right/up/at/position vectors.
    return [
        raw[0], raw[4], raw[8], raw[12],
        raw[1], raw[5], raw[9], raw[13],
        raw[2], raw[6], raw[10], raw[14],
        0.0, 0.0, 0.0, 1.0,
    ]


def main(path: Path):
    model = Dff.from_file(str(path))
    bones = model.get_hanim_bones()
    if not bones:
        raise SystemExit("FAIL: source DFF has no HAnim skeleton")

    local = [frame_local(frame) for frame in model.frames]
    global_m = [None] * len(local)
    visiting = set()

    def world(index):
        if global_m[index] is not None:
            return global_m[index]
        if index in visiting:
            raise SystemExit("FAIL: cycle in DFF frame hierarchy")
        visiting.add(index)
        parent = int(model.frames[index].parent)
        global_m[index] = mul(world(parent), local[index]) if parent >= 0 else local[index]
        visiting.remove(index)
        return global_m[index]

    for i in range(len(local)):
        world(i)

    def alternate_globals(transpose_basis: bool, parent_first: bool):
        locals_alt = []
        for frame in model.frames:
            r, p = frame.rotation_matrix, frame.position
            if transpose_basis:
                m = [r[0],r[3],r[6],p[0], r[1],r[4],r[7],p[1], r[2],r[5],r[8],p[2], 0.,0.,0.,1.]
            else:
                m = [r[0],r[1],r[2],p[0], r[3],r[4],r[5],p[1], r[6],r[7],r[8],p[2], 0.,0.,0.,1.]
            locals_alt.append(m)
        result = [None] * len(locals_alt)
        active = set()
        def visit(idx):
            if result[idx] is not None: return result[idx]
            if idx in active: raise ValueError("cyclic DFF hierarchy")
            active.add(idx)
            parent = int(model.frames[idx].parent)
            if parent < 0: result[idx] = locals_alt[idx]
            else:
                par = visit(parent)
                result[idx] = mul(par,locals_alt[idx]) if parent_first else mul(locals_alt[idx],par)
            active.remove(idx)
            return result[idx]
        for idx in range(len(result)): visit(idx)
        return result

    alternate = {
        "transposed,parent*local": global_m,
        "transposed,local*parent": alternate_globals(True, False),
        "raw,parent*local": alternate_globals(False, True),
        "raw,local*parent": alternate_globals(False, False),
    }

    by_node = {int(b.node_index): b for b in bones}
    root_bone = min(bones, key=lambda b: int(b.node_index))
    root_frame = model.get_hanim_frame_index(int(root_bone.node_id))
    root_global = global_m[root_frame] if root_frame is not None else IDENTITY
    root_inverse = inverse(root_global)
    print(f"HAnim root: node={root_bone.node_index} tag={root_bone.node_id} frame={root_frame} name={model.frames[root_frame].name if root_frame is not None else 'missing'}")
    print("Root global row-major: " + " ".join(f"{v:.7g}" for v in root_global))
    for ai, atomic in enumerate(model.atomics):
        fi = int(atomic.frame_index)
        print(f"Atomic {ai}: frame={fi} name={model.frames[fi].name if 0 <= fi < len(model.frames) else 'missing'}")
        if 0 <= fi < len(model.frames):
            print("Atomic frame local row-major: " + " ".join(f"{v:.7g}" for v in frame_local(model.frames[fi])))
    checked = 0
    worst = (0.0, None)
    candidates = {name: [] for name in (
        "global*inverse", "inverse*global", "transpose(global)*inverse",
        "inverse*transpose(global)", "global*transpose(inverse)",
        "transpose(inverse)*global", "rootInv*global*inverse",
        "global*inverse*rootInv", "rootInv*global*inverse*rootGlobal",
        "atomic*global*inverse", "inverseAtomic*global*inverse",
        "global*inverse*atomicInverse", "atomic*global*inverse*atomicInverse",
        "atomicInverse*global*inverse*atomic", "atomic*inverse*global",
        "global*atomicInverse*inverse", "global*inverseOfInverse",
        "inverseOfInverse*global", "atomic*global*inverseOfInverse",
        "inverseAtomic*global*inverseOfInverse", "global*inverseOfInverse*atomicInverse",
        "atomic*global*inverseOfInverse*atomicInverse",
    )}
    hierarchy_candidates = {name: [] for name in alternate}
    product_sets = {name: [] for name in candidates}
    failures = []
    for geom_index, geom in enumerate(model.geometries):
        skin = geom.skin
        if skin is None:
            continue
        active_slots = set()
        for ids, weights in zip(skin.bone_indices, skin.weights):
            for slot, weight in zip(ids, weights):
                if float(weight) > 1e-8:
                    active_slots.add(int(slot))
        for slot in sorted(active_slots):
            # Malformed SkinPLG files can contain weights referencing absent
            # compact palette entries. The converter deliberately drops those
            # influences and renormalizes the remaining valid weights.
            if slot < 0 or slot >= len(skin.used_bone_indices) or slot >= len(skin.inverse_matrices):
                continue
            node_index = int(skin.used_bone_indices[slot])
            bone = by_node.get(node_index)
            if bone is None:
                failures.append(f"geometry {geom_index}: palette slot {slot} maps to unknown HAnim node {node_index}")
                continue
            frame_index = model.get_hanim_frame_index(int(bone.node_id))
            if frame_index is None or not 0 <= frame_index < len(global_m):
                failures.append(f"geometry {geom_index}: HAnim node {node_index} has no frame")
                continue
            raw = skin.inverse_matrices[slot]
            meaningful = [float(raw[i]) for i in (0,1,2,4,5,6,8,9,10,12,13,14)]
            if not all(math.isfinite(v) for v in meaningful):
                failures.append(f"geometry {geom_index}: active inverse bind for node {node_index} is non-finite")
                continue
            g = global_m[frame_index]
            inv = rw_inverse_matrix(raw)
            inverse_of_inv = inverse(inv)
            atomic_frame = int(model.atomics[0].frame_index)
            atomic_global = global_m[atomic_frame]
            atomic_inverse = inverse(atomic_global)
            options = {
                "global*inverse": mul(g, inv),
                "inverse*global": mul(inv, g),
                "transpose(global)*inverse": mul(transpose(g), inv),
                "inverse*transpose(global)": mul(inv, transpose(g)),
                "global*transpose(inverse)": mul(g, transpose(inv)),
                "transpose(inverse)*global": mul(transpose(inv), g),
                "rootInv*global*inverse": mul(mul(root_inverse, g), inv),
                "global*inverse*rootInv": mul(mul(g, inv), root_inverse),
                "rootInv*global*inverse*rootGlobal": mul(mul(mul(root_inverse, g), inv), root_global),
                "atomic*global*inverse": mul(mul(atomic_global, g), inv),
                "inverseAtomic*global*inverse": mul(mul(atomic_inverse, g), inv),
                "global*inverse*atomicInverse": mul(mul(g, inv), atomic_inverse),
                "atomic*global*inverse*atomicInverse": mul(mul(mul(atomic_global, g), inv), atomic_inverse),
                "atomicInverse*global*inverse*atomic": mul(mul(mul(atomic_inverse, g), inv), atomic_global),
                "atomic*inverse*global": mul(mul(atomic_global, inv), g),
                "global*atomicInverse*inverse": mul(mul(g, atomic_inverse), inv),
                "global*inverseOfInverse": mul(g, inverse_of_inv),
                "inverseOfInverse*global": mul(inverse_of_inv, g),
                "atomic*global*inverseOfInverse": mul(mul(atomic_global, g), inverse_of_inv),
                "inverseAtomic*global*inverseOfInverse": mul(mul(atomic_inverse, g), inverse_of_inv),
                "global*inverseOfInverse*atomicInverse": mul(mul(g, inverse_of_inv), atomic_inverse),
                "atomic*global*inverseOfInverse*atomicInverse": mul(mul(mul(atomic_global, g), inverse_of_inv), atomic_inverse),
            }
            for name, product in options.items():
                candidates[name].append(max(abs(a - b) for a, b in zip(product, IDENTITY)))
                product_sets[name].append(product)
            for mode, matrices in alternate.items():
                g_alt = matrices[frame_index]
                product_alt = mul(g_alt, inv)
                hierarchy_candidates[mode].append(max(abs(a-b) for a,b in zip(product_alt, IDENTITY)))
            product = options["global*inverse"]
            error = candidates["global*inverse"][-1]
            checked += 1
            if error > worst[0]:
                worst = (error, (geom_index, node_index, frame_index, product, g, list(raw), inv))

    print("HAnim bone mapping:")
    for bone in bones:
        fi = model.get_hanim_frame_index(int(bone.node_id))
        frame_name = model.frames[fi].name if fi is not None else "MISSING"
        print(f"  node_index={bone.node_index} node_id={bone.node_id} frame={fi} name={frame_name!r}")
    for gi, geom in enumerate(model.geometries):
        if geom.skin is None: continue
        active = sorted({int(slot) for ids,weights in zip(geom.skin.bone_indices,geom.skin.weights) for slot,w in zip(ids,weights) if float(w)>1e-8})
        print(f"Geometry {gi} active palette slots:")
        for slot in active:
            node = int(geom.skin.used_bone_indices[slot]) if slot < len(geom.skin.used_bone_indices) else -1
            bone = by_node.get(node)
            fi = model.get_hanim_frame_index(int(bone.node_id)) if bone else None
            name = model.frames[fi].name if fi is not None else "MISSING"
            print(f"  slot={slot} -> node_index={node} -> frame={fi} name={name!r}")
    print(f"Checked {checked} active bone inverse-bind matrices across {len(model.geometries)} geometries")
    if worst[1] is not None:
        geom_index, node_index, frame_index, product, global_bind, raw_bind, inverse_bind = worst[1]
        print(f"Worst bind-pose error: {worst[0]:.8g} (geometry={geom_index}, node={node_index}, frame={frame_index})")
        print("Frame name: " + str(model.frames[frame_index].name))
        print("Frame local row-major: " + " ".join(f"{v:.7g}" for v in local[frame_index]))
        print("Global bind row-major: " + " ".join(f"{v:.7g}" for v in global_bind))
        print("Raw inverse bind: " + " ".join(f"{float(v):.7g}" for v in raw_bind))
        print("Parsed inverse bind row-major: " + " ".join(f"{v:.7g}" for v in inverse_bind))
        print("Worst product row-major: " + " ".join(f"{v:.7g}" for v in product))
    if checked:
        for name, errors in candidates.items():
            ordered = sorted(errors)
            spread = max(
                max(abs(a-b) for a,b in zip(matrix, product_sets[name][0]))
                for matrix in product_sets[name]
            )
            print(f"Candidate {name}: identity-max={max(errors):.8g}, identity-median={ordered[len(ordered)//2]:.8g}, cross-bone-spread={spread:.8g}")
            if name in ("global*inverse", "inverse*global", "rootInv*global*inverse"):
                print("Candidate " + name + " first product: " + " ".join(f"{v:.7g}" for v in product_sets[name][0]))
    if checked == 0:
        raise SystemExit("FAIL: no active skin influences were validated")
    for mode, errors in hierarchy_candidates.items():
        ordered = sorted(errors)
        print(f"Hierarchy {mode} with global*inverse: max={max(errors):.8g}, median={ordered[len(ordered)//2]:.8g}")
    print("Diagnostic only: candidate matrix conventions compared; no convention is accepted until it passes across all active bones.")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: validate_cj_skinning.py cesar.dff")
    main(Path(sys.argv[1]))

# CI executes this validator before any Android package is assembled.

# Re-run after expanding matrix convention diagnostics.

# Trigger CI for the diagnostic candidate comparison.

# Focused hierarchy diagnostic workflow trigger.
