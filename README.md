# Venturas

Mobile third-person open-world prototype in C++.

## Current implementation

- C++17 engine-independent gameplay library with movement states and collision helpers.
- Unreal Engine 5.4 C++ project scaffold in `Venturas.uproject`.
- Procedural medium-district blockout: road grid, sidewalks, building collision blocks,
  grass patches and tree placeholders using instanced meshes.
- Third-person capsule pawn and follow camera.
- Mobile touch input prototype: left-side drag movement and right-side camera drag.
- Evening lighting and a compact top-left HUD (placeholder minimap, player-driven health/armour bars and cash).\n- GamerX.mp source manifest, category index and Unreal batch PNG importer.
- CMake test target for the portable gameplay core and GitHub Actions workflow.

The project is an early prototype, **not yet a playable Android release**. The Unreal
project has not yet been compiled in an Unreal Engine installation or packaged to a
phone. The current city and HUD use placeholder geometry/graphics.

## Open in Unreal Engine

Open `Venturas.uproject` with Unreal Engine 5.4, allow C++ modules to compile, then
press Play. Setup details: [docs/UNREAL_SETUP.md](docs/UNREAL_SETUP.md).

## Build portable C++ core

Requires CMake 3.20+ and a C++17 compiler.

```sh
cmake -S . -B build -DVENTURAS_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Art direction and asset pipeline

GamerX.mp — All Textures is the intended source catalogue:
https://gamerx.mp/objects/textures/

The original GamerX PNG payloads have **not** yet been downloaded into this repository or assigned. The source manifest and batch importer are ready. The next content
pass is to select individual source textures, create mobile material instances, and
apply them to the city materials. Import only the textures needed for the current
district; preserve alpha, generate mipmaps and prepare ASTC/ETC2 variants.

Textures do not create meshes, UVs, character skeletons or animation clips; those
assets are separate work items.

See [asset pipeline](docs/ASSET_PIPELINE.md), [GamerX category index](assets/gamerx/catalogue-categories.csv), [Unreal setup](docs/UNREAL_SETUP.md),
and [roadmap](docs/ROADMAP.md).
