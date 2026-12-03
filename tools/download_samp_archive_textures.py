#!/usr/bin/env python3
"""Fetch explicitly mapped original GTA SA textures from the Prineside archive.

These are SA game textures, not GamerX custom TXD exports. Source TXD and URL
are recorded in assets/samp-texture-manifest.csv; files are kept separate from
assets/gamerx/raw so the two provenances cannot be confused.
"""
import csv
import hashlib
import os
import sys
import time
from urllib.request import Request, urlopen
from urllib.error import HTTPError
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(ROOT, "assets", "samp-texture-manifest.csv")
OUT = os.path.join(ROOT, "assets", "samp", "raw")
PNG_MAGIC = b"\x89PNG\r\n\x1a\n"

def main():
    os.makedirs(OUT, exist_ok=True)
    with open(MANIFEST, newline="", encoding="utf-8-sig") as f:
        rows = list(csv.DictReader(f))
    ok = failed = 0
    report = []
    for row in rows:
        name = row["texture_name"].strip()
        url = row["download_url"].strip()
        path = os.path.join(OUT, name + ".png")
        try:
            req = Request(url, headers={
                "User-Agent": "Venturas-SA-Texture-Intake/1.0",
                "Accept": "image/png,image/*;q=0.9,*/*;q=0.8",
                "Referer": row["source_page"].strip(),
            })
            with urlopen(req, timeout=40) as response:
                data = response.read()
                ctype = response.headers.get("Content-Type", "")
            if not data.startswith(PNG_MAGIC):
                raise ValueError("not PNG (Content-Type {}; first bytes {})".format(
                    ctype, data[:16].hex()))
            with open(path, "wb") as out:
                out.write(data)
            with Image.open(path) as im:
                im.verify()
            with Image.open(path) as im:
                width, height = im.size
                mode = im.mode
            digest = hashlib.sha256(data).hexdigest()
            report.append((name, row["source_txd"], width, height, mode, len(data), digest, url))
            print("[OK] {} {}x{} {} {} bytes sha256={}".format(
                name, width, height, mode, len(data), digest))
            ok += 1
        except Exception as exc:
            failed += 1
            print("[ERROR] {}: {}".format(name, exc), file=sys.stderr)
        time.sleep(0.25)

    report_path = os.path.join(ROOT, "assets", "samp-texture-validation.csv")
    with open(report_path, "w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["texture_name", "source_txd", "width", "height", "mode",
                         "bytes", "sha256", "download_url"])
        writer.writerows(report)
    print("Summary: {} validated PNGs, {} failed.".format(ok, failed))
    if failed:
        sys.exit(1)

if __name__ == "__main__":
    main()
