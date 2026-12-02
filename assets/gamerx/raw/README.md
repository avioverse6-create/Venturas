# GamerX original PNG intake

Place unchanged PNG downloads from the official GamerX.mp texture pages in this folder.

Rules:
- Keep the original texture name as the PNG filename (for example, `texture_name.png`).
- Do not put JPG conversions, screenshots, edited images, or textures from other sources here.
- For each downloaded file, update the matching row in `assets/texture-manifest.csv`: set `downloaded=yes` only after checking the PNG against its GamerX source page.
- Keep `source_page` populated. Record dimensions and alpha information in the manifest when verified.
- The Unreal importer ignores files unless their manifest row says `downloaded=yes`; it also checks for missing and duplicate files.

The repository intentionally does not contain texture binaries yet. Check GamerX.mp's terms before redistributing downloaded assets.
