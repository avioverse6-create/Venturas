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
5. [x] Add first-pass left-side touch movement and right-side camera drag in a custom player controller.\n6. Add a visible virtual-stick widget, tune touch zones/sensitivity and make the HUD responsive.
7. Replace the static minimap mockup with a player-following map/capture.
8. Package Android ARM64 Development and profile on real target phones.
