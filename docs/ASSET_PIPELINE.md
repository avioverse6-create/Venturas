# GamerX.mp All Textures — source-first import

Official catalogue: https://gamerx.mp/objects/textures/

The catalogue states that it contains 32,282 GTA San Andreas and SA-MP textures,
extracted at original dimensions and transparency. It provides individual PNG
downloads and category browsing (roads, grass/ground, walls, concrete, roofs,
wood, metal, glass/windows, plants/trees and more).

## Non-negotiable source policy

Every final surface texture used by Venturas must be an original texture downloaded
from GamerX.mp. Do not substitute Unreal starter content, marketplace packs, generated
images, or textures from other websites. If a desired texture is not yet downloaded,
leave the greybox material visibly provisional.

## Source selection already catalogued

`assets/texture-manifest.csv` is a source selection index. Texture names and TXD
associations were transcribed from GamerX.mp texture/object catalogue pages. It is
not proof that PNGs have been downloaded. The current manifest contains 122 catalogued texture names. Rows still say `downloaded=no`
and `alpha_status=unknown` until the original PNG is inspected.

The exact PNG download action is provided on each texture file page. For example,
GamerX.mp's `runwayx.txd` page lists the texture `kb_bckdrp` at 256×256 px.
Object detail pages also list texture names and source TXD used by their models.

## Intake

1. Open a texture or TXD page on GamerX.mp.
2. Download its original PNG using the site's Download PNG control.
3. Put the PNG unchanged in `assets/gamerx/raw/`.
4. Record the exact page, texture name, original TXD, dimensions and alpha status in
   `assets/texture-manifest.csv`.
5. Do not rename the source file; the texture name should remain recognizable.

## Unreal import

Enable the Unreal Editor **Python Editor Script Plugin**, open the project, then run
`tools/import_gamerx_textures.py` from the Unreal Python console or an Editor Utility.
It imports only PNGs whose manifest rows explicitly say `downloaded=yes`, matching the exact texture name to the PNG filename. It rejects missing/duplicate approved files and warns about unapproved PNGs. Imported assets go to `/Game/Venturas/Textures/GamerX`, with world texture LOD grouping, mip generation and streaming enabled. Inspect alpha-bearing
foliage/sign textures and set their material blend mode deliberately; the importer
does not guess masked/translucent material intent.

## Mobile rules

- Preserve original source PNGs in the raw archive; do not overwrite them with compressed copies.
- Use mipmaps and texture streaming.
- Validate ASTC support and an ETC2 fallback on target Android devices.
- Avoid loading all 32,282 textures into memory. The entire catalogue is the allowed
  source library; only textures actually used by the current world should be cooked
  into the mobile build.
- Record every final imported texture in the manifest and verify the source page.

## Current honest status

No original PNG files have been committed yet. This repository now contains the source
manifest and an Unreal batch-import script, not the texture payload itself. The web
catalogue is accessible, but the current development environment cannot directly
download its binary files; use the official per-texture PNG downloads and then run the
importer. Check GamerX.mp usage terms before redistributing source PNGs in a public
repository or shipped game.


## Automated verify → import → material build

After placing unchanged GamerX PNGs in `assets/gamerx/raw/`:

1. Install Pillow in the local Python environment and run `python tools/validate_gamerx_intake.py` for a dry run.
2. Review the report. Run `python tools/validate_gamerx_intake.py --write-manifest` to save verified dimensions, alpha status and `downloaded=yes` flags.
3. In Unreal Editor, run `tools/import_gamerx_textures.py`.
4. Then run `tools/build_gamerx_materials.py`. It creates one opaque material per approved texture under `/Game/Venturas/Materials/GamerX` and writes `Saved/GamerXMaterialMap.csv` for the world-material assignment pass.

The material builder uses the verified manifest alpha flag: PNGs with alpha become two-sided masked materials with the alpha channel connected to Opacity Mask; PNGs without alpha become opaque. Review foliage and glass cutout edges in Unreal before shipping; true translucent glass still needs a dedicated material setup. It also cannot create road materials until verified road PNGs have been added to the manifest and downloaded. The source catalogue has many road textures, but do not infer a texture filename from a category label.


## Current world bindings

`AVenturasCityBlockout` now attempts to load generated GamerX materials by their deterministic asset paths:
- Buildings: `M_GX_brickred`
- Sidewalks: `M_GX_concretenewb256`
- Grass/ground: `M_GX_des_dirtgrassmixbmp`
- Tree trunk/bark: `M_GX_kbtree3_test`
- Tree crown/foliage: `M_GX_vegaspalm01_128`

If a texture has not been downloaded, verified, imported and built, the corresponding component stays without that final material. No default engine texture is substituted. Road asphalt and road markings still need exact GamerX source texture entries before the road component can be bound.
