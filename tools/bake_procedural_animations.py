#!/usr/bin/env python3
"""Bake original procedural Venturas locomotion clips from the imported CJ rig.

No GTA IFP animation data is read. The clips are generated from the rig's bind
hierarchy with deterministic joint curves for idle, walk and run.
"""
from __future__ import annotations
import json, math, struct, sys
from pathlib import Path

FPS = 60
BONES = 64
IDENTITY = [1.,0.,0.,0., 0.,1.,0.,0., 0.,0.,1.,0., 0.,0.,0.,1.]

def mul(a, b):
    return [sum(a[r*4+k]*b[k*4+c] for k in range(4)) for r in range(4) for c in range(4)]

def rotation_x(a):
    c,s=math.cos(a),math.sin(a)
    return [1.,0.,0.,0., 0.,c,-s,0., 0.,s,c,0., 0.,0.,0.,1.]

def rotation_z(a):
    c,s=math.cos(a),math.sin(a)
    return [c,-s,0.,0., s,c,0.,0., 0.,0.,1.,0., 0.,0.,0.,1.]

def classify(name):
    n=name.lower().replace("_"," ").replace("-"," ")
    side=-1.0 if (" l " in f" {n} " or "left" in n) else 1.0
    if "thigh" in n or "upleg" in n: return "thigh",side
    if "calf" in n or "lowerleg" in n or "shin" in n: return "calf",side
    if "foot" in n or "toe" in n: return "foot",side
    if "upperarm" in n or "clavicle" in n or "shoulder" in n: return "upperarm",side
    if "forearm" in n or "lowerarm" in n: return "forearm",side
    if "hand" in n: return "hand",side
    if "spine" in n or "pelvis" in n: return "torso",side
    if "neck" in n or "head" in n: return "head",side
    return "",side

def joint_angle(kind, side, phase, speed, idle):
    swing=math.sin(phase)
    if idle:
        if kind=="torso": return 0.018*math.sin(phase)
        if kind=="head": return 0.012*math.sin(phase*0.5)
        return 0.0
    if kind=="thigh": return side*0.62*swing*speed
    if kind=="calf": return 0.10 + 0.72*max(0.0, math.sin(phase+0.65))*speed
    if kind=="foot": return -0.22*math.sin(phase+0.45)*speed
    if kind=="upperarm": return -side*0.48*swing*speed
    if kind=="forearm": return 0.12 + 0.18*max(0.0, math.sin(phase+1.0))*speed
    if kind=="hand": return 0.025*math.sin(phase+0.7)
    if kind=="torso": return 0.025*math.sin(phase*2.0)
    if kind=="head": return 0.012*math.sin(phase)
    return 0.0

def main(rig_path, output_path):
    rig=json.loads(Path(rig_path).read_text(encoding="utf-8"))
    bones=rig["bones"]; frames=rig["frames"]
    if not bones or len(bones)>BONES: raise SystemExit("Expected a valid CJ rig with 1..64 bones")
    bone_frame={}
    for b in bones:
        fi=int(b["frame_index"])
        if not 0<=fi<len(frames): raise SystemExit(f"Invalid frame index for bone {b}")
        bone_frame[int(b["node_index"])]=fi
    bind_local=[]
    for f in frames:
        r=f["rotation_matrix"]; p=f["position"]
        bind_local.append([r[0],r[3],r[6],p[0], r[1],r[4],r[7],p[1],
                           r[2],r[5],r[8],p[2], 0.,0.,0.,1.])
    clips=[("IDLE_VENTURAS",1.6,0.0,True),("WALK_VENTURAS",1.0,1.0,False),("RUN_VENTURAS",0.72,1.22,False)]
    out=Path(output_path);out.parent.mkdir(parents=True,exist_ok=True)
    with out.open("wb") as stream:
        stream.write(struct.pack("<4sII",b"VAN1",FPS,len(clips)))
        for name,duration,speed,idle in clips:
            count=max(2,int(math.ceil(duration*FPS))+1)
            stream.write(struct.pack("<32sfI",name.encode("ascii")+b"\0"*(32-len(name)),duration,count))
            for fi in range(count):
                t=min(duration,fi/FPS)
                phase=2.0*math.pi*t/duration
                local=[]
                for idx,base in enumerate(bind_local):
                    kind,side=classify(frames[idx].get("name",""))
                    angle=joint_angle(kind,side,phase,speed,idle)
                    if kind in ("torso","head"):
                        animated=mul(base,rotation_z(angle))
                    else:
                        animated=mul(base,rotation_x(angle))
                    local.append(animated)
                global_m=[None]*len(frames); visiting=set()
                def world(idx):
                    if global_m[idx] is not None: return global_m[idx]
                    if idx in visiting: raise SystemExit("Cycle in CJ frame hierarchy")
                    visiting.add(idx); parent=int(frames[idx]["parent"])
                    global_m[idx]=mul(world(parent),local[idx]) if parent>=0 else local[idx]
                    visiting.remove(idx); return global_m[idx]
                for idx in range(len(frames)): world(idx)
                palette=[list(IDENTITY) for _ in range(BONES)]
                for node,frame_idx in bone_frame.items():
                    palette[node]=global_m[frame_idx]
                # Row-major matrices are transposed by the GLES loader.
                for matrix in palette: stream.write(struct.pack("<16f",*matrix))
    print("Generated Venturas-owned clips: idle, walk, run")

if __name__=="__main__":
    if len(sys.argv)!=3: raise SystemExit("usage: bake_procedural_animations.py skeleton.json output.bin")
    main(*sys.argv[1:])
