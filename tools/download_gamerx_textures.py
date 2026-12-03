#!/usr/bin/env python3
"""Download original PNGs from GamerX TXD texture pages for manifest-approved names.

Usage:
  python tools/download_gamerx_textures.py                 # dry run
  python tools/download_gamerx_textures.py --download      # fetch matching PNGs
  python tools/download_gamerx_textures.py --download --limit 20

The script discovers PNG links from GamerX pages instead of guessing CDN paths.
It never substitutes generated or third-party images.
"""
import argparse
import csv
import os
import re
import sys
import time
from html.parser import HTMLParser
from urllib.parse import urljoin, urlparse, unquote, urlencode, parse_qsl, urlunparse
from urllib.request import Request, urlopen
from urllib.error import HTTPError

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(ROOT, "assets", "texture-manifest.csv")
RAW_DIR = os.path.join(ROOT, "assets", "gamerx", "raw")
BASE = "https://gamerx.mp/objects/textures/"
USER_AGENT = "Venturas-GamerX-Asset-Intake/1.0 (original texture downloader)"

class LinkParser(HTMLParser):
    def __init__(self):
        super().__init__()
        self.links = []
    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        if tag == "a" and a.get("href"):
            self.links.append((a["href"], a.get("download", "")))
        if tag == "img" and a.get("src"):
            self.links.append((a["src"], a.get("alt", "")))

def fetch(url, referer=None):
    headers = {
        "User-Agent": "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36",
        "Accept": "image/avif,image/webp,image/apng,image/svg+xml,image/*,*/*;q=0.8",
        "Accept-Language": "en-US,en;q=0.9",
    }
    if referer:
        headers["Referer"] = referer
    req = Request(url, headers=headers)
    try:
        with urlopen(req, timeout=30) as response:
            if response.status != 200:
                raise RuntimeError("HTTP {} for {}".format(response.status, url))
            return response.read()
    except HTTPError as exc:
        body = exc.read(400).decode("utf-8", errors="replace").replace("\n", " ")
        raise RuntimeError("HTTP {} for {} ({}): {}".format(
            exc.code, url, exc.headers.get("Content-Type", "unknown"), body[:240]
        )) from exc

def page_for_txd(txd):
    stem = os.path.splitext(os.path.basename(txd))[0]
    slug = re.sub(r"[^a-zA-Z0-9_-]+", "-", stem).strip("-").lower()
    return urljoin(BASE, slug + "/")

def resolve_texture_page(object_page, txd_name, html_cache):
    """Follow the TXD link published by the GamerX object page.

    The manifest's source_page is authoritative; do not infer a texture-page
    URL from the TXD filename when the object page already links to it.
    """
    if object_page not in html_cache:
        html_cache[object_page] = fetch(object_page).decode("utf-8", errors="replace")
    html = html_cache[object_page]
    parser = LinkParser()
    parser.feed(html)
    expected = os.path.splitext(os.path.basename(txd_name))[0].lower()
    for href, hint in parser.links:
        absolute = urljoin(object_page, href)
        parsed = urlparse(absolute)
        path = parsed.path.rstrip("/").lower()
        if "/objects/textures/" in path and path.rsplit("/", 1)[-1] == expected:
            return absolute.rstrip("/") + "/"
    raise ValueError("object page does not link to TXD texture page: {}".format(object_page))


def discover_pngs(page_url, texture_name, html_cache):
    if page_url not in html_cache:
        html_cache[page_url] = fetch(page_url).decode("utf-8", errors="replace")
    html = html_cache[page_url]
    parser = LinkParser()
    parser.feed(html)
    matches = []
    for href, hint in parser.links:
        absolute = urljoin(page_url, href)
        parsed = urlparse(absolute)
        # Match GamerX's Download PNG URL parameter order exactly.
        if parsed.path.endswith("/texture.png"):
            params = dict(parse_qsl(parsed.query, keep_blank_values=True))
            if "tex" in params and "txd" in params:
                query = urlencode([("tex", params["tex"]), ("txd", params["txd"])])
                absolute = urlunparse(parsed._replace(query=query))
        parsed = urlparse(absolute)
        params = dict(parse_qsl(parsed.query, keep_blank_values=True))
        texture_param = unquote(params.get("tex", "")).lower()
        filename = unquote(os.path.basename(parsed.path))
        if parsed.path.endswith("/texture.png") and texture_param == texture_name.lower():
            matches.append(absolute)
            continue
        if not filename.lower().endswith(".png"):
            continue
        stem = os.path.splitext(filename)[0].lower()
        hint_text = (hint or "").lower()
        if stem == texture_name.lower() or texture_name.lower() in hint_text:
            matches.append(absolute)
    # Stable unique ordering; prefer an exact filename match.
    return sorted(set(matches), key=lambda u: (os.path.splitext(os.path.basename(urlparse(u).path))[0].lower() != texture_name.lower(), u))

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--download", action="store_true", help="actually download PNG files")
    ap.add_argument("--limit", type=int, default=0, help="maximum number of textures to process")
    ap.add_argument("--delay", type=float, default=0.4, help="seconds between requests")
    args = ap.parse_args()

    with open(MANIFEST, newline="", encoding="utf-8-sig") as f:
        rows = list(csv.DictReader(f))
    pending = [r for r in rows if r.get("downloaded", "").strip().lower() != "yes"]
    if args.limit:
        pending = pending[:args.limit]
    os.makedirs(RAW_DIR, exist_ok=True)

    found = saved = failed = 0
    html_cache = {}
    texture_page_cache = {}
    for row in pending:
        name = row["texture_name"].strip()
        txd = row["source_txd"].strip()
        object_page = row.get("source_page", "").strip()
        target = os.path.join(RAW_DIR, name + ".png")
        if os.path.isfile(target):
            print("[SKIP] {} already exists; validate it before marking approved".format(name))
            continue
        try:
            if not object_page:
                raise ValueError("manifest row has no source_page for {}".format(name))
            # The manifest may point either to the TXD page itself or to the
            # object page. Resolve the real TXD page, then follow the exact
            # Download PNG href published by GamerX; never synthesize URLs.
            if "/objects/textures/" in urlparse(object_page).path:
                texture_page = object_page.rstrip("/") + "/"
            else:
                texture_page = resolve_texture_page(object_page, txd, html_cache)
            candidates = discover_pngs(texture_page, name, html_cache)
            if not candidates:
                raise ValueError("GamerX TXD page has no Download PNG link for {}".format(name))
            image_url = candidates[0]
            print("[FETCH] {} -> {}".format(name, image_url))
            found += 1
            if args.download:
                # GamerX's visible Download PNG link omits the .txd suffix.
                # Probe the literal link first, then the filename form in case
                # the endpoint and page renderer use different TXD keys.
                parsed_image = urlparse(image_url)
                image_params = dict(parse_qsl(parsed_image.query, keep_blank_values=True))
                txd_key = image_params.get("txd", "")
                download_candidates = [image_url]
                if txd_key and not txd_key.lower().endswith(".txd"):
                    alt_params = dict(image_params)
                    alt_params["txd"] = txd_key + ".txd"
                    download_candidates.append(urlunparse(parsed_image._replace(
                        query=urlencode([("tex", image_params.get("tex", name)),
                                         ("txd", alt_params["txd"])])
                    )))
                data = None
                errors = []
                for candidate_url in download_candidates:
                    try:
                        candidate_data = fetch(candidate_url, referer=texture_page)
                        if not candidate_data.startswith(bytes((137, 80, 78, 71, 13, 10, 26, 10))):
                            raise ValueError("response is not a PNG")
                        data = candidate_data
                        if candidate_url != image_url:
                            print("[RETRY-SUCCESS] {}".format(candidate_url))
                        break
                    except Exception as candidate_error:
                        errors.append(str(candidate_error))
                if data is None:
                    raise RuntimeError("all GamerX PNG URL forms failed: " + " | ".join(errors))
                with open(target, "wb") as out:
                    out.write(data)
                saved += 1
                print("[SAVED] {} ({} bytes)".format(target, len(data)))
            time.sleep(max(0.0, args.delay))
        except Exception as exc:
            failed += 1
            print("[ERROR] {}: {}".format(name, exc), file=sys.stderr)

    print("\nSummary: {} matching links, {} PNGs downloaded, {} unresolved.".format(found, saved, failed))
    if not args.download:
        print("Dry run only. Re-run with --download to save original PNGs.")
    if failed:
        sys.exit(2)

if __name__ == "__main__":
    main()
