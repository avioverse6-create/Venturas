#!/usr/bin/env python3
"""Bake GTA SA IFP clips into sampled HAnim global matrices for the GLES runtime."""
from __future__ import annotations
import json, math, struct, sys
from pathlib import Path

FPS = 60
BONES = 64
IDENTITY = (1.,0.,0.,0., 0.,1.,0.,0., 0.,0.,1.,0., 0.,0.,0.,1.)

def mul(a, b):
    out=[0.0]*16
    for r in range(4):
        for c in range(4):
            out[r*4+c]=sum(a[r*4+k]*b[k*4+c] for k in range(4))
    return out

def quat_matrix(q):
    x,y,z,w=q
    n=math.sqrt(x*x+y*y+z*z+w*w)
    if n < 1e-10: raise ValueError("zero quaternion")
    x,y,z,w=(x/n,y/n,z/n,w/n)
    return [
      1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w), 0.,
      2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w), 0.,
      2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y), 0.,
      0.,0.,0.,1.]

def slerp(a,b,t):
    dot=sum(x*y for x,y in zip(a,b))
    if dot<0: b=tuple(-v for v in b); dot=-dot
    dot=max(-1.,min(1.,dot))
    if dot>.9995:
        q=[x+(y-x)*t for x,y in zip(a,b)]
        n=math.sqrt(sum(v*v for v in q))
        return tuple(v/n for v in q)
    angle=math.acos(dot); sn=math.sin(angle)
    return tuple((math.sin((1-t)*angle)*x+math.sin(t*angle)*y)/sn for x,y in zip(a,b))

def sample(keys, t):
    if t<=keys[0]["time"]: return keys[0]
    if t>=keys[-1]["time"]: return keys[-1]
    for a,b in zip(keys,keys[1:]):
        if a["time"]<=t<=b["time"]:
            f=(t-a["time"])/(b["time"]-a["time"])
            q=slerp(a["rotation_xyzw"],b["rotation_xyzw"],f)
            result={"rotation_xyzw":q}
            for field in ("translation","scale"):
                av=a.get(field); bv=b.get(field)
                if av is not None and bv is not None:
                    result[field]=[x+(y-x)*f for x,y in zip(av,bv)]
                elif av is not None or bv is not None:
                    result[field]=av if av is not None else bv
            return result
    return keys[-1]

def local_matrix(frame, override):
    r=frame["rotation_matrix"]
    p=frame["position"]
    # DFF frame bases follow RenderWare's row-vector convention. Transpose
    # the 3x3 basis to our column-vector matrices; translation stays in column 4.
    m=[r[0],r[3],r[6],p[0], r[1],r[4],r[7],p[1],
       r[2],r[5],r[8],p[2], 0.,0.,0.,1.]
    if override is not None:
        rot=quat_matrix(override["rotation_xyzw"])
        tr=override.get("translation",p)
        sc=override.get("scale",[1.,1.,1.])
        # Scale the local basis columns (X, Y, Z), not matrix rows.
        # This matches the column-vector convention used by the runtime palette.
        for row in range(3):
            rot[row*4+0] *= sc[0]
            rot[row*4+1] *= sc[1]
            rot[row*4+2] *= sc[2]
        rot[3],rot[7],rot[11]=tr
        m=rot
    return m

def main(skeleton_path, animation_path, output_path):
    rig=json.loads(Path(skeleton_path).read_text())
    anim=json.loads(Path(animation_path).read_text())
    bones=rig["bones"]; frames=rig["frames"]
    if not bones or len(bones)>BONES: raise SystemExit("CJ skeleton must contain 1..64 bones")
    bone_frame={}
    for b in bones:
        fi=b.get("frame_index")
        if fi is None or not 0<=int(fi)<len(frames): raise SystemExit(f"Missing DFF frame for bone {b}")
        bone_frame[int(b["node_index"])]=int(fi)
    if max(bone_frame)>=BONES: raise SystemExit("CJ HAnim index exceeds GLES palette")
    clips=[]
    for clip in anim["animations"]:
        tracks={}
        for track in clip["tracks"]:
            tag=int(track["bone_tag"])
            bone=next((b for b in bones if int(b["node_id"])==tag),None)
            # Ped IFP clips also contain facial tracks that are absent from
            # this CJ pedestrian rig (for example eyebrow controllers).
            # Ignore only those unmatched channels; required body/leg tracks
            # are checked separately by the asset workflow.
            if bone is None:
                continue
            tracks[int(bone["frame_index"])]=track["frames"]
        duration=float(clip["duration"])
        count=max(2,int(math.ceil(duration*FPS))+1)
        samples=[]
        for fi in range(count):
            t=min(duration,fi/FPS)
            overrides={idx:sample(keys,t) for idx,keys in tracks.items()}
            local=[local_matrix(frame,overrides.get(idx)) for idx,frame in enumerate(frames)]
            global_m=[None]*len(frames)
            visiting=set()
            def world(idx):
                if global_m[idx] is not None: return global_m[idx]
                if idx in visiting: raise SystemExit("Cycle in DFF frame hierarchy")
                visiting.add(idx)
                parent=int(frames[idx]["parent"])
                global_m[idx]=mul(world(parent),local[idx]) if parent>=0 else local[idx]
                visiting.remove(idx)
                return global_m[idx]
            for idx in range(len(frames)): world(idx)
            palette=[list(IDENTITY) for _ in range(BONES)]
            for node,frame_idx in bone_frame.items():
                m=global_m[frame_idx]
                # Binary matrices are column-major for GLSL mat4.
                palette[node]=[m[r*4+c] for c in range(4) for r in range(4)]
            samples.append(palette)
        clips.append((clip["name"],duration,samples))
    with Path(output_path).open("wb") as out:
        out.write(struct.pack("<4sII",b"VAN1",FPS,len(clips)))
        for name,duration,samples in clips:
            encoded=name.encode("ascii","replace")[:31]
            out.write(struct.pack("<32sfI",encoded+b"\0"*(32-len(encoded)),duration,len(samples)))
            for palette in samples:
                for matrix in palette: out.write(struct.pack("<16f",*matrix))
    print("Baked " + ", ".join(f"{n}:{len(s)} frames" for n,_,s in clips))

if __name__=="__main__":
    if len(sys.argv)!=4: raise SystemExit("usage: bake_animations.py skeleton.json ped.json output.bin")
    main(*sys.argv[1:])
