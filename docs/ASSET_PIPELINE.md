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
