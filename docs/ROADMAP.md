# Development roadmap

## Prototype foundation
- [x] C++ gameplay core, movement state and basic collision abstraction.
- [x] Unreal Engine 5 C++ project scaffold.
- [x] Procedural medium-district blockout with instanced roads, sidewalks, buildings, trees and grass placeholders.
- [x] Third-person capsule pawn and camera.
- [x] Evening lighting setup and compact HUD mockup.

## Next milestones
1. Build and open the Unreal project in the target UE5 installation; fix any engine-version/API differences.
2. Import selected GamerX.mp textures and create road, sidewalk, wall, roof, grass, bark and foliage materials.
3. Replace primitive blockout with modular building, road, curb, lamp and vegetation meshes.
4. Import a rigged character and connect idle, walk and run animations.
5. Add a touch joystick, right-side camera drag and responsive mobile HUD.
6. Replace the static minimap mockup with a player-following map/capture.
7. Package Android ARM64 Development and profile on real target phones.
