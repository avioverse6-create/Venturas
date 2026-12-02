# Unreal Engine project

Open `Venturas.uproject` with Unreal Engine 5.4. If you have another UE5 release,
update the `EngineAssociation` field to the installed version and regenerate project
files. Allow the C++ modules to compile, then press Play.

The GameMode spawns the first procedural district, a player pawn and an evening
lighting setup. The district currently uses Unreal's built-in primitive meshes as
temporary geometry. It has road surfaces, sidewalks, building collision blocks,
grass patches and simple tree trunk/crown placeholders. The compact top-left HUD
currently draws a static minimap mockup, health/armour bars and cash.

This is a geometry and gameplay prototype, not final art. The GamerX.mp catalogue
is the planned source for surface textures:
https://gamerx.mp/objects/textures/

The actual texture files have **not** yet been imported or assigned. The next content
pass must select specific catalogue entries, create mobile material instances, and
apply them to the road/building/foliage slots. The character is currently a capsule
with a third-person camera; it still needs a rigged mesh and animation blueprint.
Touch joystick input and a live player-position minimap are also pending.

For Android, install the Android toolchain required by the chosen Unreal release,
configure Project Settings > Platforms > Android, and package an ARM64 Development
build first. Validate on a physical phone before enabling shipping optimizations.
