# Android implementation notes

The current C++ core is platform-independent. The Android app layer still needs to
be selected and integrated. Before committing to a renderer, validate target Android
OS/API levels and minimum device GPU.

Performance requirements for the first device build:
- fixed or capped frame delta for gameplay;
- texture mipmaps and ASTC/ETC2 fallback;
- LODs and frustum/occlusion culling;
- instancing for repeated trees, lamps and props;
- streamed district chunks rather than one giant scene;
- simple collision meshes, separate from render meshes;
- profile CPU/GPU frame time, memory and thermal throttling on real phones.

Do not claim stable performance until a test build has been profiled on target devices.
