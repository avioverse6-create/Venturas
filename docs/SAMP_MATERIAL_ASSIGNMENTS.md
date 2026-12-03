# SA-MP texture assignment

The source PNGs are already committed under `assets/samp/raw/`. They are not
the unrelated GamerX intake listed in `assets/texture-manifest.csv`.

The C++ runtime material catalog is
`src/assets/SampTextureCatalog.h`. Its paths are relative to the Android
application's packaged asset root; the Android packaging step must copy
`assets/samp/raw/*.png` into `assets/samp/` without renaming or recompressing.

| World surface | Source texture |
| --- | --- |
| Asphalt roads | `road1256.png` |
| Sidewalks / pavement | `vegaspavement2_256.png` |
| Terrain blend | `des_dirt2blend.png` |
| Grass terrain | `des_dirtgrassmixbmp.png` |
| Alternate grass terrain | `des_dirtgrassmixc.png` |
| Building brick walls | `brickred.png` |
| Curbs and concrete trim | `comptwall23.png` |
| Building window/facade atlas | `badhousewallb01_256.png` |
| Roofs | `genroof02_128.png` |
| Stone walls and planters | `sw_wallbrick_06.png` |
| Stucco building walls | `venbuildwh_law2.png` |
| Tree crowns / leaves | `newtreeleaves128.png` |
| Tree trunks | `sm_bark_light.png` |
| Palm trunks | `vegaspalm01_128.png` |

This is the material assignment source of truth for the C++ runtime. A catalog
entry means the mapping is defined; it does not by itself prove a rendered
Android frame. The first device build must verify PNG decode, UV orientation,
tiling scale, mipmaps, and the final appearance on buildings, roads, sidewalks,
terrain and foliage.
