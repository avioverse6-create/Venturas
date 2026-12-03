#!/usr/bin/env python3
"""Export selected GTA SA pedestrian ANP3 clips with canonical HAnim bone tags."""
from __future__ import annotations

import json
import math
import sys
from pathlib import Path

from rwfury import Ifp

CLIPS = ("IDLE_STANCE", "WALK_player", "RUN_player")


def find_clip(animations, requested: str):
    by_name = {animation.name.casefold(): animation for animation in animations}
    clip = by_name.get(requested.casefold())
    if clip is None and requested == "IDLE_STANCE":
        clip = next(
            (a for a in animations
             if "idle" in a.name.casefold() and "stance" in a.name.casefold()),
            None,
        )
    if clip is None:
        raise SystemExit(f"Required pedestrian animation is missing: {requested}")
    return clip


def main(source: Path, output: Path) -> None:
    package = Ifp.from_file(str(source))
    if int(package.version) != 3:
        raise SystemExit(f"Expected GTA SA ANP3 ped.ifp, got version {package.version}")

    generic = package.to_generic_animation_set()
    selected = []
    for requested in CLIPS:
        animation = find_clip(generic.animations, requested)
        if not math.isfinite(float(animation.duration)) or float(animation.duration) <= 0.0:
            raise SystemExit(f"Animation {animation.name} has an invalid duration")
        tracks = []
        seen_bones = set()
        for track in animation.tracks:
            if track.bone_id < 0 or track.bone_binding == "unresolved":
                raise SystemExit(
                    f"Animation {animation.name} contains an unmapped bone track "
                    f"{track.name!r} (source ID {track.source_bone_id})"
                )
            if not track.times:
                raise SystemExit(
                    f"Animation {animation.name} contains an empty bone track {track.name!r}"
                )
            if track.bone_id in seen_bones:
                raise SystemExit(
                    f"Animation {animation.name} has duplicate HAnim bone tag {track.bone_id}"
                )
            seen_bones.add(track.bone_id)
            frames = []
            previous_time = -1.0
            for frame in track.iter_keyframes():
                if float(frame.time) <= previous_time:
                    raise SystemExit(
                        f"Non-increasing keyframe times in {animation.name}/{track.name}"
                    )
                previous_time = float(frame.time)
                values = [frame.time, *frame.rotation]
                if not all(math.isfinite(float(v)) for v in values):
                    raise SystemExit(
                        f"Non-finite keyframe in {animation.name}/{track.name}"
                    )
                item = {
                    "time": float(frame.time),
                    "rotation_xyzw": [float(v) for v in frame.rotation],
                }
                # Missing translation means retain the DFF bind-pose position.
                if frame.translation is not None:
                    if not all(math.isfinite(float(v)) for v in frame.translation):
                        raise SystemExit(
                            f"Non-finite translation in {animation.name}/{track.name}"
                        )
                    item["translation"] = [float(v) for v in frame.translation]
                if frame.scale is not None:
                    if not all(math.isfinite(float(v)) and float(v) > 0.0 for v in frame.scale):
                        raise SystemExit(
                            f"Invalid scale in {animation.name}/{track.name}"
                        )
                    item["scale"] = [float(v) for v in frame.scale]
                frames.append(item)
            tracks.append({
                "bone_tag": int(track.bone_id),
                "source_bone_id": (
                    int(track.source_bone_id)
                    if track.source_bone_id is not None else None
                ),
                "bone_name": track.name,
                "binding": track.bone_binding,
                "frames": frames,
            })
        if not tracks:
            raise SystemExit(f"Animation {animation.name} contains no resolved HAnim tracks")
        selected.append({
            "name": animation.name,
            "duration": float(animation.duration),
            "tracks": tracks,
        })

    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(
        json.dumps({
            "format": "VenturasIFP2",
            "source": source.name,
            "time_unit": "seconds",
            "rotation_order": "xyzw",
            "transform_space": "local",
            "missing_translation": "preserve_bind_pose",
            "animations": selected,
        }, separators=(",", ":")),
        encoding="utf-8",
    )
    print("Exported " + ", ".join(
        f"{a['name']} ({len(a['tracks'])} HAnim tracks)" for a in selected
    ))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: convert_ifp.py ped.ifp output.json")
    main(Path(sys.argv[1]), Path(sys.argv[2]))
