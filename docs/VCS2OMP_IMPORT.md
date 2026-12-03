# VCS2OMP world import status

Source: https://github.com/spicybung/VCS2OMP, branch `omp`, pinned at
`09665d2596201d8f2ee8e45f80e04243a0093c4c`.
The source repository declares GPL-3.0 and contains a Pawn/open.mp filterscript,
DFF models, and TXD texture dictionaries.

## Rights and attribution

The project owner has confirmed that the required permissions for the VCS2OMP
model and texture resources are in place. The Android package step copies the
source repository's GPL license and README into `assets/world/`. Preserve those
notices and any applicable third-party attribution when distributing the game.

## Implemented import pipeline

- Parse numeric `VCSCreateDynamicObject` calls, `AddSimpleModel` registrations,
  and fallback DFF names from the Pawn source.
- Apply the source-defined world shift (+8500 X, -4000 Y) to object placements.
- Decode DFF geometry and TXD textures with `rwfury`, export shared PNG textures,
  per-model triangle buffers, and per-model instance transform streams.
- Resolve the three placed model IDs not present in the AddSimpleModel registry
  through their source comment names and matching DFF assets.
- Generate conservative rotated AABB collision bounds from imported model bounds.
  These are approximate blockers, not original per-triangle COL collision meshes.
- Load instance manifests in the Android renderer, stream model GPU resources near
  the player, and draw visible instances with GLES 3 instancing.
- Load generated collision bounds into the spatially indexed collision world.

The Android workflow pins the source revision and validates placement/model counts,
collision output, and license/README packaging before compiling the APK.

## Runtime changes and remaining validation

The legacy blockout ground, hard-coded SA props, SA world texture loading, and
legacy procedural collision boxes are disabled. The character remains in bind
pose; animation palette updates are disabled. Touch-look uses normalized input
and smoothed camera targets. The player spawn is aligned with the VCS2OMP
`gotovc` coordinates in the runtime Y-up basis.

The converter and runtime integration have been committed to the working branch,
but the full asset conversion has not yet been executed in CI and the game has
not been validated on a physical Android device. The generated AABB collisions
are intentionally approximate; original COL data, frustum culling/LOD, and
on-device performance tuning remain follow-up work. No final APK is claimed.
