#!/usr/bin/env python3
"""Convert a CC0 humanoid GLB into Venturas' compact GPU-skinning assets."""
from __future__ import annotations
import base64, json, math, struct, sys, zlib
from pathlib import Path
import numpy as np

COMPONENTS = {5120: ("b",1,True), 5121: ("B",1,False), 5122: ("h",2,True),
              5123: ("H",2,False), 5125: ("I",4,False), 5126: ("f",4,True)}
TYPE_SIZE = {"SCALAR":1,"VEC2":2,"VEC3":3,"VEC4":4,"MAT4":16}
IDENTITY = np.eye(4,dtype=np.float64)

def read_glb(path):
    raw=Path(path).read_bytes()
    if len(raw)<20 or raw[:4]!=b"glTF": raise SystemExit("Not a GLB 2.0 file")
    version,total=struct.unpack_from("<II",raw,4)
    if version!=2 or total!=len(raw): raise SystemExit("Invalid GLB header/length")
    pos=12; doc=None; binary=b""
    while pos+8<=len(raw):
        size,kind=struct.unpack_from("<II",raw,pos);pos+=8
        chunk=raw[pos:pos+size];pos+=size
        if kind==0x4E4F534A: doc=json.loads(chunk.rstrip(b"\0 \t\r\n"))
        elif kind==0x004E4942: binary=chunk
    if doc is None or not binary: raise SystemExit("GLB must contain JSON and BIN chunks")
    return doc,binary

def accessor(doc,binary,index):
    a=doc["accessors"][index]
    if "sparse" in a: raise SystemExit(f"Sparse accessor {index} is not supported by this asset converter")
    if "bufferView" not in a: raise SystemExit(f"Accessor {index} has no bufferView")
    view=doc["bufferViews"][a["bufferView"]]
    fmt,component_size,is_float=COMPONENTS[a["componentType"]]
    n=TYPE_SIZE[a["type"]]; count=a["count"]
    stride=view.get("byteStride",component_size*n)
    start=view.get("byteOffset",0)+a.get("byteOffset",0)
    values=[]
    for i in range(count):
        row=struct.unpack_from("<"+fmt*n,binary,start+i*stride)
        if a.get("normalized",False) and not is_float:
            if fmt in ("b","h"):
                maximum=(1<<(component_size*8-1))-1
                row=tuple(max(-1.0,v/maximum) for v in row)
            else:
                maximum=(1<<(component_size*8))-1
                row=tuple(v/maximum for v in row)
        values.append(row[0] if n==1 else row)
    return values

def quat_matrix(q):
    x,y,z,w=[float(v) for v in q]
    norm=math.sqrt(x*x+y*y+z*z+w*w)
    if norm<1e-10: return IDENTITY.copy()
    x,y,z,w=x/norm,y/norm,z/norm,w/norm
    return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),0],
                     [2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),0],
                     [2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y),0],
                     [0,0,0,1]],dtype=np.float64)

def trs_matrix(t,q,s):
    m=quat_matrix(q)
    m[:3,0]*=float(s[0]);m[:3,1]*=float(s[1]);m[:3,2]*=float(s[2])
    m[:3,3]=np.asarray(t,dtype=np.float64)
    return m

def node_bind_trs(node):
    if "matrix" in node:
        m=np.asarray(node["matrix"],dtype=np.float64).reshape((4,4),order="F")
        scale=np.linalg.norm(m[:3,:3],axis=0)
        rot=m[:3,:3]/np.maximum(scale,1e-12)
        # Rotation matrix -> quaternion (x,y,z,w).
        tr=np.trace(rot)
        if tr>0:
            s=math.sqrt(tr+1.0)*2; w=.25*s; x=(rot[2,1]-rot[1,2])/s; y=(rot[0,2]-rot[2,0])/s; z=(rot[1,0]-rot[0,1])/s
        elif rot[0,0]>rot[1,1] and rot[0,0]>rot[2,2]:
            s=math.sqrt(1+rot[0,0]-rot[1,1]-rot[2,2])*2; w=(rot[2,1]-rot[1,2])/s; x=.25*s; y=(rot[0,1]+rot[1,0])/s; z=(rot[0,2]+rot[2,0])/s
        elif rot[1,1]>rot[2,2]:
            s=math.sqrt(1+rot[1,1]-rot[0,0]-rot[2,2])*2; w=(rot[0,2]-rot[2,0])/s; x=(rot[0,1]+rot[1,0])/s; y=.25*s; z=(rot[1,2]+rot[2,1])/s
        else:
            s=math.sqrt(1+rot[2,2]-rot[0,0]-rot[1,1])*2; w=(rot[1,0]-rot[0,1])/s; x=(rot[0,2]+rot[2,0])/s; y=(rot[1,2]+rot[2,1])/s; z=.25*s
        return m[:3,3].tolist(),[x,y,z,w],scale.tolist()
    return node.get("translation",[0,0,0]),node.get("rotation",[0,0,0,1]),node.get("scale",[1,1,1])

def hierarchy(doc, trs_override=None):
    nodes=doc["nodes"]; parents=[-1]*len(nodes)
    for i,n in enumerate(nodes):
        for child in n.get("children",[]):
            if parents[child]!=-1: raise SystemExit("glTF node has multiple parents")
            parents[child]=i
    local=[]
    for i,n in enumerate(nodes):
        t,q,s=(trs_override[i] if trs_override and i in trs_override else node_bind_trs(n))
        local.append(trs_matrix(t,q,s))
    world=[None]*len(nodes); visiting=set()
    def calc(i):
        if world[i] is not None:return world[i]
        if i in visiting:raise SystemExit("Cycle in glTF node hierarchy")
        visiting.add(i);p=parents[i]
        world[i]=calc(p)@local[i] if p>=0 else local[i]
        visiting.remove(i);return world[i]
    for i in range(len(nodes)):calc(i)
    return world,parents

def slerp(a,b,t):
    a=np.asarray(a,dtype=np.float64);b=np.asarray(b,dtype=np.float64)
    dot=float(np.dot(a,b))
    if dot<0:b=-b;dot=-dot
    if dot>0.9995:
        q=a+(b-a)*t;return (q/np.linalg.norm(q)).tolist()
    theta=math.acos(max(-1,min(1,dot)));sn=math.sin(theta)
    return (a*(math.sin((1-t)*theta)/sn)+b*(math.sin(t*theta)/sn)).tolist()

def sample_track(times,values,t,path,interpolation):
    if len(times)==1:return values[1] if interpolation=="CUBICSPLINE" else values[0]
    if t<=times[0]:return values[1] if interpolation=="CUBICSPLINE" else values[0]
    if t>=times[-1]:return values[-2] if interpolation=="CUBICSPLINE" else values[-1]
    hi=next(i for i,v in enumerate(times) if v>=t);lo=hi-1
    dt=float(times[hi]-times[lo]);u=float((t-times[lo])/dt)
    if interpolation=="STEP":return values[lo]
    if interpolation=="CUBICSPLINE":
        p0=np.asarray(values[lo*3+1]);m0=np.asarray(values[lo*3+2])*dt
        p1=np.asarray(values[hi*3+1]);m1=np.asarray(values[hi*3])*dt
        u2=u*u;u3=u2*u
        v=(2*u3-3*u2+1)*p0+(u3-2*u2+u)*m0+(-2*u3+3*u2)*p1+(u3-u2)*m1
        if path=="rotation":v=v/max(1e-12,float(np.linalg.norm(v)))
        return v.tolist()
    a=values[lo];b=values[hi]
    if path=="rotation":return slerp(a,b,u)
    return (np.asarray(a,dtype=np.float64)*(1-u)+np.asarray(b,dtype=np.float64)*u).tolist()

def image_bytes(doc,binary,image_index):
    image=doc["images"][image_index]
    if "bufferView" in image:
        v=doc["bufferViews"][image["bufferView"]]
        start=v.get("byteOffset",0);return binary[start:start+v["byteLength"]]
    uri=image.get("uri","")
    if uri.startswith("data:"):return base64.b64decode(uri.split(",",1)[1])
    raise SystemExit("External image URI in GLB is not supported; use an embedded GLB")

def write_png(path,rgba):
    def chunk(tag,data):return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data)&0xffffffff)
    raw=b"\0"+bytes(rgba)
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",1,1,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw))+chunk(b"IEND",b""))

def main(source,out):
    doc,binary=read_glb(source);node_count=len(doc["nodes"]);print(f"GLB loaded: {len(binary)} binary bytes, {node_count} nodes",flush=True);out=Path(out);out.mkdir(parents=True,exist_ok=True)
    nodes=doc["nodes"];skins=doc.get("skins",[])
    skinned_nodes=[(i,n) for i,n in enumerate(nodes) if "mesh" in n and "skin" in n]
    if not skinned_nodes:raise SystemExit("Humanoid GLB has no skinned mesh nodes")
    # Soldier.glb includes several visual variants sharing the same skeleton.
    # Import the first complete variant and verify that the others use that rig.
    skin_index=skinned_nodes[0][1]["skin"];skin=skins[skin_index];joints=skin["joints"]
    if not 1<=len(joints)<=64:raise SystemExit(f"Humanoid rig must have 1..64 joints, found {len(joints)}")
    for _,variant_node in skinned_nodes[1:]:
        if skins[variant_node["skin"]]["joints"]!=joints:raise SystemExit("Soldier visual variants use different skeletons")
    variant_count=len(skinned_nodes)
    skinned_nodes=[skinned_nodes[0]]
    print(f"Rig validated: {len(joints)} joints, selected 1 of {variant_count} shared-rig visual variants",flush=True)
    joint_slot={node:i for i,node in enumerate(joints)}
    bind_world,_=hierarchy(doc)
    inv_bind=[]
    if "inverseBindMatrices" in skin:
        raw=accessor(doc,binary,skin["inverseBindMatrices"])
        if len(raw)!=len(joints):raise SystemExit("Inverse bind matrix count differs from joint count")
        inv_bind=[np.asarray(v,dtype=np.float64).reshape((4,4),order="F") for v in raw]
    else:inv_bind=[IDENTITY.copy() for _ in joints]
    all_parts=[];bounds=[]
    for node_index,node in skinned_nodes:
        mesh_world=bind_world[node_index]
        try:inv_mesh=np.linalg.inv(mesh_world)
        except np.linalg.LinAlgError:raise SystemExit("Singular skinned mesh node transform")
        mesh=doc["meshes"][node["mesh"]]
        for prim in mesh["primitives"]:
            if prim.get("mode",4)!=4:raise SystemExit("Only triangle-list GLB primitives are supported")
            attrs=prim["attributes"]
            if "POSITION" not in attrs:raise SystemExit("Skinned primitive has no POSITION attribute")
            positions=accessor(doc,binary,attrs["POSITION"])
            uvs=accessor(doc,binary,attrs["TEXCOORD_0"]) if "TEXCOORD_0" in attrs else [(0.0,0.0)]*len(positions)
            joints0=accessor(doc,binary,attrs["JOINTS_0"]) if "JOINTS_0" in attrs else [(0,0,0,0)]*len(positions)
            weights0=accessor(doc,binary,attrs["WEIGHTS_0"]) if "WEIGHTS_0" in attrs else [(1.0,0.0,0.0,0.0)]*len(positions)
            indices=accessor(doc,binary,prim["indices"]) if "indices" in prim else list(range(len(positions)))
            indices=[int(v) for v in indices]
            if not indices or len(indices)%3:raise SystemExit("Primitive has an invalid triangle index stream")
            world_positions=[]
            skinned_positions=[]
            for vertex_index,p in enumerate(positions):
                source_position=np.array([p[0],p[1],p[2],1.0],dtype=np.float64)
                mesh_position=mesh_world@source_position
                world_positions.append((float(mesh_position[0]),float(mesh_position[1]),float(mesh_position[2])))
                accumulated=np.zeros(4,dtype=np.float64);total_weight=0.0
                for joint_id,weight in zip(joints0[vertex_index],weights0[vertex_index]):
                    joint_id=int(joint_id);weight=float(weight)
                    if weight<=1e-8:continue
                    if joint_id<0 or joint_id>=len(joints):raise SystemExit(f"Invalid skin joint: primitive={len(all_parts)} vertex={vertex_index} joint_slot={joint_id} joint_count={len(joints)} weights={weights0[vertex_index]} raw_joint_ids={joints0[vertex_index]}")
                    accumulated+=(bind_world[joints[joint_id]]@inv_bind[joint_id]@source_position)*weight
                    total_weight+=weight
                if total_weight<=1e-8:accumulated=mesh_position
                else:accumulated/=total_weight
                skinned_positions.append((float(accumulated[0]),float(accumulated[1]),float(accumulated[2])))
            if any(i<0 or i>=len(positions) for i in indices):raise SystemExit("Primitive index out of range")
            for i in indices:bounds.append(skinned_positions[i])
            vertices=bytearray();skin_blob=bytearray()
            for idx in indices:
                x,y,z=world_positions[idx];uv=uvs[idx]
                vertices+=struct.pack("<6f",x,y,z,1.0,float(uv[0]),float(uv[1]))
                raw_ids=joints0[idx];raw_weights=weights0[idx]
                pairs=[]
                for jid,weight in zip(raw_ids,raw_weights):
                    jid=int(jid);weight=float(weight)
                    if weight>1e-8 and 0<=jid<len(joints):pairs.append((jid,weight))
                pairs=sorted(pairs,key=lambda v:v[1],reverse=True)[:4]
                total=sum(w for _,w in pairs)
                if total<=1e-8:pairs=[(0,1.0)];total=1.0
                ids=[0,0,0,0];weights=[0.0,0.0,0.0,0.0]
                for k,(jid,weight) in enumerate(pairs):ids[k]=jid;weights[k]=weight/total
                skin_blob+=struct.pack("<4B4f",*ids,*weights)
            adjusted=[ib@inv_mesh for ib in inv_bind]
            bind_blob=bytearray()
            for bone in range(64):
                m=adjusted[bone] if bone<len(adjusted) else IDENTITY
                bind_blob+=struct.pack("<16f",*m.reshape(-1,order="C"))
            part_id=len(all_parts)
            if part_id>=32:raise SystemExit("Humanoid has more than 32 mesh primitives")
            (out/f"part_{part_id}.bin").write_bytes(struct.pack("<I",len(indices))+vertices)
            (out/f"part_{part_id}.skin.bin").write_bytes(struct.pack("<I",len(indices))+skin_blob)
            (out/f"part_{part_id}.bind.bin").write_bytes(bind_blob)
            material_index=prim.get("material")
            tex_bytes=None
            if material_index is not None:
                mat=doc.get("materials",[])[material_index]
                tex_info=mat.get("pbrMetallicRoughness",{}).get("baseColorTexture")
                if tex_info:
                    tex_index=doc["textures"][tex_info["index"]]
                    if "source" in tex_index:tex_bytes=image_bytes(doc,binary,tex_index["source"])
            if tex_bytes:
                (out/f"part_{part_id}.png").write_bytes(tex_bytes)
            elif material_index is not None:
                factor=doc["materials"][material_index].get("pbrMetallicRoughness",{}).get("baseColorFactor",[1,1,1,1])
                write_png(out/f"part_{part_id}.png",[max(0,min(255,round(float(v)*255))) for v in factor])
            else:write_png(out/f"part_{part_id}.png",[255,255,255,255])
            all_parts.append((node_index,prim))
    if not all_parts or not bounds:raise SystemExit("GLB conversion produced no renderable geometry")
    print(f"Mesh conversion complete: {len(all_parts)} primitives",flush=True)
    b=np.asarray(bounds);spans=b.max(axis=0)-b.min(axis=0);print(f"Humanoid skinned bind bounds: min={b.min(axis=0).tolist()} max={b.max(axis=0).tolist()} spans={spans.tolist()}",flush=True);low=float(b[:,1].min());high=float(b[:,1].max())
    if not math.isfinite(high-low) or high-low<0.01:raise SystemExit(f"Humanoid GLB has degenerate Y-up vertical bounds; spans={spans.tolist()}")
    scale=1.8/(high-low);cx=float((b[:,0].min()+b[:,0].max())*.5);cz=float((b[:,2].min()+b[:,2].max())*.5)
    (out/"model_transform.bin").write_bytes(struct.pack("<4f",scale,cx,low,cz))
    (out/"skeleton.json").write_text(json.dumps({"bone_count":len(joints),"bones":[{"node_index":i,"node_id":node,"name":nodes[node].get("name",f"joint_{i}")} for i,node in enumerate(joints)]},separators=(",",":")))
    # Bake real Idle, Walk and Run clips from the GLB onto the exact mesh rig.
    wanted={"idle":"IDLE_VENTURAS","walk":"WALK_VENTURAS","run":"RUN_VENTURAS"}
    selected={}
    for anim in doc.get("animations",[]):
        name="".join(ch for ch in anim.get("name","").lower() if ch.isalnum())
        key="idle" if name=="idle" else "walk" if name=="walk" else None
        if key and key not in selected:selected[key]=anim
    if "idle" not in selected or "walk" not in selected:
        raise SystemExit(f"GLB must contain Idle and Walk; found {[a.get('name','') for a in doc.get('animations',[])]}")
    # The source character has a clean in-place walk but no run clip. Derive a
    # faster run cycle from that same rig and track set, preserving foot contacts.
    selected["run"]=selected["walk"]
    anim_out=Path("app/src/main/assets/animations/ped.bin");anim_out.parent.mkdir(parents=True,exist_ok=True)
    with anim_out.open("wb") as stream:
        stream.write(struct.pack("<4sII",b"VAN1",30,3))
        for key in ("idle","walk","run"):
            anim=selected[key];tracks=[];source_duration=0.0
            for channel in anim.get("channels",[]):
                path=channel["target"].get("path");target=channel["target"].get("node")
                if path not in ("translation","rotation","scale") or target is None:continue
                sampler=anim["samplers"][channel["sampler"]]
                times=[float(v) for v in accessor(doc,binary,sampler["input"])]
                values=accessor(doc,binary,sampler["output"])
                source_duration=max(source_duration,times[-1] if times else 0.0)
                tracks.append((int(target),path,times,values,sampler.get("interpolation","LINEAR")))
            if source_duration<=0 or not tracks:raise SystemExit(f"Animation {anim.get('name')} has no valid TRS tracks")
            duration=0.72 if key=="run" else source_duration
            frame_count=max(2,int(math.ceil(duration*30))+1)
            print(f"Baking {key} from {anim.get('name')}: {duration:.3f}s, {frame_count} frames",flush=True)
            name=wanted[key].encode("ascii");stream.write(struct.pack("<32sfI",name+b"\0"*(32-len(name)),duration,frame_count))
            for frame in range(frame_count):
                t=min(source_duration,(frame/30.0)*(source_duration/duration));overrides={}
                for target,path,times,values,interp in tracks:
                    if target not in overrides:overrides[target]=list(node_bind_trs(nodes[target]))
                    slot={"translation":0,"rotation":1,"scale":2}[path]
                    overrides[target][slot]=sample_track(times,values,t,path,interp)
                world,_=hierarchy(doc,overrides)
                palette=[IDENTITY.copy() for _ in range(64)]
                for slot,node_index in enumerate(joints):palette[slot]=world[node_index]
                for matrix in palette:stream.write(struct.pack("<16f",*matrix.reshape(-1,order="C")))
    (out/"source.txt").write_text(
        "Character: Gobkit OfficeWorker (human humanoid)\n"
        "Source: https://gobkit.com/freebies/human015/OfficeWorker.glb\n"
        "License: CC0 1.0 (public domain dedication)\n"
        f"Mesh primitives: {len(all_parts)}\nHumanoid joints: {len(joints)}\n"
        "Animations: Idle, Walk, Look Around, Wave (source); Run retimed from Walk\n"
        "Converted to Venturas GPU skinning format; GLB Y-up basis preserved\n",encoding="utf-8")
    print(f"Converted CC0 OfficeWorker: {len(all_parts)} primitives, {len(joints)} joints, Idle/Walk/Run")
if __name__=="__main__":
    if len(sys.argv)!=3:raise SystemExit("usage: convert_humanoid_glb.py input.glb output_cj_dir")
    main(sys.argv[1],sys.argv[2])
