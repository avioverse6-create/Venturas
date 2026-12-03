#!/usr/bin/env python3
"""Validate and export selected GTA SA pedestrian ANP3 clips for the native runtime."""
from __future__ import annotations
import json
import sys
from pathlib import Path
from rwfury import Ifp

CLIPS = ("IDLE_STANCE", "WALK_player", "RUN_player")

def main(source: Path, output: Path) -> None:
    package = Ifp.from_file(str(source))
    if int(package.version) != 3:
        raise SystemExit(f"Expected GTA SA ANP3 ped.ifp, got version {package.version}")
    by_name = {animation.name.casefold(): animation for animation in package.animations}
    selected = []
    for requested in CLIPS:
        animation = by_name.get(requested.casefold())
        if animation is None:
            # Some compatible pedestrian packs rename the idle clip.
            if requested == "IDLE_STANCE":
                animation = next((a for a in package.animations
                                  if "idle" in a.name.casefold() and "stance" in a.name.casefold()), None)
        if animation is None:
            raise SystemExit(f"Required pedestrian animation is missing: {requested}")
        tracks = []
        for obj in animation.objects:
            bone_id = obj.resolved_bone_id
            if bone_id < 0 or not obj.frames:
                continue
            frames = []
            for frame in obj.frames:
                frames.append({
                    "time": float(frame.time),
                    "rotation": list(frame.rotation),
                    "translation": list(frame.translation),
                })
            tracks.append({"bone_id": int(bone_id), "frames": frames})
        if not tracks:
            raise SystemExit(f"Animation {animation.name} contains no usable bone tracks")
        selected.append({"name": animation.name, "duration": float(animation.duration), "tracks": tracks})
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps({"format":"VenturasIFP1","source":source.name,"animations":selected},
                                 separators=(",",":")), encoding="utf-8")
    print("Exported " + ", ".join(f"{a['name']} ({len(a['tracks'])} tracks)" for a in selected))

if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: convert_ifp.py ped.ifp output.json")
    main(Path(sys.argv[1]), Path(sys.argv[2]))
