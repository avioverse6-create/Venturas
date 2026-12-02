# Venturas

Mobile 3D open-world prototype in C++.

## Current milestone: gameplay foundation

- C++17 engine-independent gameplay library.
- Medium district blockout with roads, sidewalks, building lots, trees and grass material slots.
- Basic axis-separated obstacle collision.
- Mobile joystick input model with walk/run and idle-look states.
- Compact HUD data model for health, armour, cash and minimap visibility.
- CMake test target.

This is an early prototype foundation, **not yet a playable Android game**. Rendering,
touchscreen integration, asset import, character rig/animation playback and Android
packaging remain upcoming milestones.

## Build and test

Requires CMake 3.20+ and a C++17 compiler.

```sh
cmake -S . -B build -DVENTURAS_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Visual and asset direction

GamerX.mp — All Textures is the intended texture catalogue:
https://gamerx.mp/objects/textures/

Import only selected textures needed by the scene. Keep a source manifest, alpha
channels and mipmaps; prepare ASTC/ETC2 mobile variants. Textures do not create meshes,
UVs, skeletons or animation clips; those assets must be supplied separately.

See [asset pipeline](docs/ASSET_PIPELINE.md) and [roadmap](docs/ROADMAP.md).
