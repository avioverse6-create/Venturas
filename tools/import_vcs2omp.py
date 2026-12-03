#!/usr/bin/env python3
"""Parse VCS2OMP model registrations and world placements into portable manifests."""
from __future__ import annotations
import argparse, csv, json, math, re
from pathlib import Path

def strip_comments(source: str) -> str:
    # Preserve quoted strings while removing Pawn line/block comments.
    out=[]; i=0; quote=None; escaped=False
    while i < len(source):
        ch=source[i]; nxt=source[i+1] if i+1<len(source) else ""
        if quote:
            out.append(ch)
            if escaped: escaped=False
            elif ch=="\\": escaped=True
            elif ch==quote: quote=None
            i+=1; continue
        if ch in ('"', "'"):
            quote=ch; out.append(ch); i+=1; continue
        if ch=="/" and nxt=="/":
            i+=2
            while i<len(source) and source[i]!="\n": i+=1
            continue
        if ch=="/" and nxt=="*":
            i+=2
            while i+1<len(source) and source[i:i+2]!="*/": i+=1
            i=min(len(source),i+2); continue
        out.append(ch); i+=1
    return "".join(out)

def split_args(text: str):
    out=[]; start=depth=0; quote=None; escaped=False
    for i,ch in enumerate(text):
        if quote:
            if escaped: escaped=False
            elif ch=="\\": escaped=True
            elif ch==quote: quote=None
        elif ch in ('"', "'"): quote=ch
        elif ch in "([{": depth+=1
        elif ch in ")]}": depth-=1
        elif ch=="," and depth==0: out.append(text[start:i].strip()); start=i+1
    out.append(text[start:].strip())
    return out

def iter_calls(source: str, names):
    for name in names:
        needle=name+"("; pos=0
        while (i:=source.find(needle,pos))>=0:
            if i>0 and (source[i-1].isalnum() or source[i-1]=="_"):
                pos=i+len(needle); continue
            opening=i+len(name); depth=0; quote=None; escaped=False
            for j in range(opening,len(source)):
                ch=source[j]
                if quote:
                    if escaped: escaped=False
                    elif ch=="\\": escaped=True
                    elif ch==quote: quote=None
                elif ch in ('"', "'"): quote=ch
                elif ch=="(": depth+=1
                elif ch==")":
                    depth-=1
                    if depth==0:
                        yield name,source[opening+1:j]
                        pos=j+1; break
            else: break

def number(value: str) -> float:
    value=value.strip()
    if not re.fullmatch(r"[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?",value):
        raise ValueError(value)
    result = float(value)
    if not math.isfinite(result):
        raise ValueError(value)
    return result

def pawn_string(value: str) -> str:
    value=value.strip()
    if len(value)<2 or value[0]!='"' or value[-1]!='"': raise ValueError(value)
    return bytes(value[1:-1],"utf-8").decode("unicode_escape")

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("pawn_file",type=Path)
    ap.add_argument("--output",type=Path,default=Path("vcs2omp-placements.csv"))
    ap.add_argument("--models-output",type=Path,default=Path("vcs2omp-models.csv"))
    ap.add_argument("--fallbacks-output",type=Path,default=Path("vcs2omp-fallbacks.csv"))
    ap.add_argument("--summary",type=Path,default=None)
    args=ap.parse_args()
    raw_source=args.pawn_file.read_text(encoding="utf-8",errors="replace")
    source=strip_comments(raw_source)
    models={}; bad_models=0
    for name,body in iter_calls(source,("AddSimpleModel","AddSimpleModelTimed")):
        p=split_args(body)
        try:
            if len(p)<5: raise ValueError("too few arguments")
            model_id=int(p[2],0); dff=pawn_string(p[3]); txd=pawn_string(p[4])
            if not dff.lower().endswith(".dff") or not txd.lower().endswith(".txd"): raise ValueError("unexpected asset path")
            item={"model_id":model_id,"dff":dff,"txd":txd,"timed":name=="AddSimpleModelTimed"}
            if model_id in models and models[model_id]!=item: raise ValueError(f"conflicting model id {model_id}")
            models[model_id]=item
        except (ValueError,UnicodeDecodeError): bad_models+=1
    rows=[]; rejected=0
    for _,body in iter_calls(source,("VCSCreateDynamicObject",)):
        p=split_args(body)
        # The source also contains the helper's function declaration.
        # It is not a placement and must not inflate rejected-placement counts.
        if not p or p[0].strip() == "modelid":
            continue
        try:
            if len(p)<7: raise ValueError("too few arguments")
            model=int(p[0],0); x,y,z,rx,ry,rz=(number(v) for v in p[1:7])
            # This Pawn helper adds the generated world shift (+8500, -4000).
            x+=8500.0; y-=4000.0
            rows.append((model,x,y,z,rx,ry,rz))
        except ValueError: rejected+=1
    args.output.parent.mkdir(parents=True,exist_ok=True)
    with args.output.open("w",newline="",encoding="utf-8") as f:
        w=csv.writer(f); w.writerow(("model_id","x","y","z","rot_x","rot_y","rot_z")); w.writerows(rows)
    args.models_output.parent.mkdir(parents=True,exist_ok=True)
    with args.models_output.open("w",newline="",encoding="utf-8") as f:
        w=csv.writer(f); w.writerow(("model_id","dff","txd","timed"))
        for mid,item in sorted(models.items()): w.writerow((mid,item["dff"],item["txd"],int(item["timed"])))
    used={row[0] for row in rows}
    missing=sorted(used-set(models))
    fallback_names={}
    for line in raw_source.splitlines():
        match=re.search(r"VCSCreateDynamicObject\s*\(\s*(-?\d+)\s*,[^;]*;\s*//\s*([A-Za-z0-9_.-]+)",line)
        if match:
            mid=int(match.group(1))
            if mid in missing: fallback_names.setdefault(mid,match.group(2).split(".")[0])
    args.fallbacks_output.parent.mkdir(parents=True,exist_ok=True)
    with args.fallbacks_output.open("w",newline="",encoding="utf-8") as f:
        w=csv.writer(f); w.writerow(("model_id","dff_stem"))
        for mid,stem in sorted(fallback_names.items()): w.writerow((mid,stem))
    unresolved_fallbacks=sorted(set(missing)-set(fallback_names))
    summary={"placements":len(rows),"registered_models":len(models),"used_model_ids":len(used),
             "used_without_registration":missing,"fallback_names":fallback_names,
             "unresolved_fallback_ids":unresolved_fallbacks,
             "rejected_placements":rejected,"rejected_model_registrations":bad_models}
    if args.summary:
        args.summary.parent.mkdir(parents=True,exist_ok=True)
        args.summary.write_text(json.dumps(summary,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(summary,sort_keys=True))
    if not rows: raise SystemExit("No numeric VCSCreateDynamicObject placements parsed")
    if unresolved_fallbacks:
        raise SystemExit(f"Missing source-name fallback for model IDs: {unresolved_fallbacks}")
    if rejected:
        raise SystemExit(f"Rejected {rejected} numeric VCSCreateDynamicObject placements")
    if missing: print(f"Unregistered base-game model IDs (not AddSimpleModel assets): {missing}")
if __name__=="__main__": main()
