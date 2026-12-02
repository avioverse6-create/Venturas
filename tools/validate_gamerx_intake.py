#!/usr/bin/env python3
"""Validate original GamerX PNG intake and report dimensions/alpha.

Run from the repository root:
    python tools/validate_gamerx_intake.py
Optional:
    python tools/validate_gamerx_intake.py --write-manifest

The script never downloads, edits, converts, or renames image files. It only marks a
manifest row downloaded=yes after finding a same-named PNG and verifying it can be
opened as an image. Dimensions and alpha are written only when --write-manifest is used.
Requires Pillow: python -m pip install Pillow
"""
import argparse
import csv
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "assets" / "texture-manifest.csv"
RAW = ROOT / "assets" / "gamerx" / "raw"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--write-manifest", action="store_true",
                        help="update downloaded, dimensions and alpha_status after validation")
    args = parser.parse_args()

    try:
        from PIL import Image
    except ImportError:
        print("Pillow is required: python -m pip install Pillow", file=sys.stderr)
        return 2

    if not MANIFEST.is_file() or not RAW.is_dir():
        print("Missing manifest or assets/gamerx/raw directory.", file=sys.stderr)
        return 2

    with MANIFEST.open("r", newline="", encoding="utf-8-sig") as f:
        reader = csv.DictReader(f)
        fields = list(reader.fieldnames or [])
        rows = list(reader)

    for field in ("texture_name", "source_page", "downloaded", "alpha_status"):
        if field not in fields:
            print("Manifest missing column: " + field, file=sys.stderr)
            return 2
    if "width_px" not in fields:
        fields.append("width_px")
    if "height_px" not in fields:
        fields.append("height_px")

    pngs = {}
    for p in RAW.iterdir():
        if p.is_file() and p.suffix.lower() == ".png":
            pngs.setdefault(p.stem.casefold(), []).append(p)

    failures = 0
    verified = 0
    for row in rows:
        name = row["texture_name"].strip()
        matches = pngs.get(name.casefold(), [])
        if len(matches) != 1:
            if row["downloaded"].strip().lower() == "yes":
                print("ERROR approved file missing/duplicated: " + name)
                failures += 1
            continue
        if not row["source_page"].strip():
            print("ERROR source page missing: " + name)
            failures += 1
            continue
        path = matches[0]
        try:
            with Image.open(path) as im:
                im.verify()
            with Image.open(path) as im:
                width, height = im.size
                has_alpha = ("A" in im.getbands()) or ("transparency" in im.info)
            row["downloaded"] = "yes"
            row["alpha_status"] = "present" if has_alpha else "none"
            row["width_px"] = str(width)
            row["height_px"] = str(height)
            verified += 1
            print("OK {:<32} {:>5}x{:<5} alpha={}".format(name, width, height, has_alpha))
        except Exception as exc:
            print("ERROR {}: {}".format(name, exc))
            row["downloaded"] = "no"
            failures += 1

    approved_names = {r["texture_name"].strip().casefold()
                      for r in rows if r["downloaded"].strip().lower() == "yes"}
    extras = sorted(p.name for stem, paths in pngs.items()
                    if stem not in approved_names for p in paths)
    if extras:
        print("Unmatched/unapproved PNGs (not imported): " + ", ".join(extras))

    if args.write_manifest:
        with MANIFEST.open("w", newline="", encoding="utf-8") as f:
            writer = csv.DictWriter(f, fieldnames=fields)
            writer.writeheader()
            writer.writerows(rows)
        print("Manifest updated.")
    else:
        print("Dry run: manifest unchanged. Re-run with --write-manifest to save verified metadata.")

    print("Verified: {} | Errors: {}".format(verified, failures))
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
