#!/usr/bin/env python3
"""Inventory numeric VCS2OMP Pawn object placements; does not copy game assets."""
from __future__ import annotations
import argparse, csv, re
from pathlib import Path

CALLS = ("VCSCreateDynamicObject", "CreateDynamicObject")

def strip_comments(source: str) -> str:
    source = re.sub(r"/\*.*?\*/", "", source, flags=re.S)
    return re.sub(r"//[^\n]*", "", source)

def split_args(text: str):
    out, start, depth, quote, escaped = [], 0, 0, None, False
    for i, ch in enumerate(text):
        if quote:
            if escaped: escaped = False
            elif ch == "\\": escaped = True
            elif ch == quote: quote = None
        elif ch in ('"', "'"): quote = ch
        elif ch in "([{": depth += 1
        elif ch in ")]}": depth -= 1
        elif ch == "," and depth == 0:
            out.append(text[start:i].strip()); start = i + 1
    out.append(text[start:].strip())
    return out

def iter_calls(source: str):
    for name in CALLS:
        needle, pos = name + "(", 0
        while (i := source.find(needle, pos)) >= 0:
            if i > 0 and (source[i - 1].isalnum() or source[i - 1] == "_"):
                pos = i + len(needle)
                continue
            opening = i + len(name)
            depth, quote, escaped = 0, None, False
            for j in range(opening, len(source)):
                ch = source[j]
                if quote:
                    if escaped: escaped = False
                    elif ch == "\\": escaped = True
                    elif ch == quote: quote = None
                elif ch in ('"', "'"): quote = ch
                elif ch == "(": depth += 1
                elif ch == ")":
                    depth -= 1
                    if depth == 0:
                        yield name, source[opening+1:j]
                        pos = j + 1
                        break
            else:
                break

def number(value: str) -> float:
    value = value.strip()
    if not re.fullmatch(r"[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?", value):
        raise ValueError(value)
    return float(value)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("pawn_file", type=Path)
    parser.add_argument("--output", type=Path, default=Path("vcs2omp-placement-inventory.csv"))
    args = parser.parse_args()
    source = strip_comments(args.pawn_file.read_text(encoding="utf-8", errors="replace"))
    rows, rejected = [], 0
    for name, body in iter_calls(source):
        parts = split_args(body)
        try:
            if len(parts) < 7: raise ValueError("too few arguments")
            model = int(parts[0], 0)
            x, y, z, rx, ry, rz = (number(v) for v in parts[1:7])
            # VCSCreateDynamicObject applies the source map's generated offsets.
            if name == "VCSCreateDynamicObject":
                x += 8500.0
                y -= 4000.0
            rows.append((model, x, y, z, rx, ry, rz, name))
        except ValueError:
            rejected += 1
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(("model_id","x","y","z","rot_x","rot_y","rot_z","source_call"))
        writer.writerows(rows)
    print(f"placements={len(rows)} rejected={rejected} output={args.output}")
    if not rows: raise SystemExit("No numeric placements parsed; inspect source syntax.")
if __name__ == "__main__":
    main()
