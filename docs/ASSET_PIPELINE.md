# GamerX texture pipeline
Source catalogue: https://gamerx.mp/objects/textures/

Use selected GamerX.mp textures for asphalt, markings, concrete, grass, soil, bark,
foliage, plaster, brick, roof, glass and metal. Maintain a manifest containing source
page, filename, dimensions, alpha channel and material slot. Keep alpha for foliage,
generate mipmaps, and prepare ASTC plus ETC2 Android variants.

Do not bulk-import thousands of images into the mobile build. Select only materials
used by the current district and validate UV scale, seams and compression on devices.

Textures are not geometry. Roads, buildings, trees and props require meshes and UVs.
The character requires a skinned mesh, skeleton and separate idle/walk/run animation
clips. Evening ambience is primarily lighting, sky, exposure and street lights; use
catalogue sky textures only if a suitable source is present.


## Source-of-truth rule
**Every texture shipped in the game must come from the GamerX.mp All Textures catalogue.**
Do not fill missing slots with engine starter textures, marketplace packs, generated
textures or unrelated websites. Temporary greybox geometry may remain untextured while
the correct catalogue assets are being selected.

Place downloaded, permitted source files under `assets/gamerx/raw/`. For every imported
texture, record the exact catalogue page, original filename, intended material slot,
dimensions and alpha-channel status in `assets/texture-manifest.csv`. Keep original
files unchanged in the source archive; create mobile-compressed derivatives during the
Unreal import/build pipeline. Verify the catalogue's usage terms before redistributing
any downloaded files in this repository or a packaged game.

No GamerX texture files have been added yet. The manifest currently records the source
catalogue only; this is intentional and must not be mistaken for completed imports.
