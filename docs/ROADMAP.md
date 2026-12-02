# Development roadmap

## Prototype foundation
- [x] C++ gameplay core, movement state and basic collision abstraction.
- [x] Unreal Engine 5 C++ project scaffold.
- [x] Procedural medium-district blockout with instanced roads, sidewalks, buildings, trees and grass placeholders.
- [x] Third-person capsule pawn and camera.
- [x] Evening lighting setup and compact HUD mockup.
- [x] First-pass left-side touch movement and right-side camera drag.
- [x] Initial visual mobile control guides and player-stat-driven HUD bars.

## Next milestones
1. Open and compile the Unreal project in the target UE5 installation; resolve any engine-version/API differences.
2. Import selected GamerX.mp All Textures assets only; create mobile materials for road, sidewalk, wall, roof, grass, bark and foliage.
3. Replace primitive blockout with modular building, road, curb, lamp and vegetation meshes.
4. Import a properly licensed rigged character and connect idle, walk and run animations.
5. Make the minimap follow the player and represent the actual district layout.
6. Connect touch controls to a responsive on-screen joystick graphic, tune sensitivity and safe areas on multiple devices.
7. Package Android ARM64 Development and profile frame time, memory and thermal behaviour on real target phones.

## Non-negotiable art-source requirement
All final surface textures in the game must come from GamerX.mp — All Textures. No unrelated texture packs, generated replacements or engine starter textures may be substituted. Until selected GamerX assets are imported, greybox surfaces must remain visibly provisional/untextured.
