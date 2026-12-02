# Unreal Engine project

Open `Venturas.uproject` with Unreal Engine 5.4 (or update EngineAssociation to
the installed compatible UE5 version), allow C++ modules to compile, then press Play.
The GameMode spawns the first procedural district blockout automatically.

This milestone is a geometry/collision prototype using Unreal's built-in primitive
meshes. It deliberately does not pretend the GamerX texture pack has been imported:
the next content pass must select individual textures, create material instances,
and assign them to road/building/foliage slots.

The character currently has a capsule and third-person camera, but no final skinned
mesh or animation blueprint yet. Keyboard and gamepad axes are configured for editor
testing. A touch joystick and HUD widget are the next UI task.

For Android, install the matching Unreal Android toolchain (Android Studio, SDK/NDK
and JDK versions required by the chosen UE release), configure Project Settings >
Platforms > Android, then package ARM64 Development first. Validate on a physical
phone before enabling shipping optimizations.
