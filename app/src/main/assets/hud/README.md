# SA-MP HUD assets

This Android HUD port incorporates the weapon icon PNG assets from
[akacross/hud](https://github.com/akacross/hud), a customizable SA-MP HUD
implementation by akacross.

The source project is licensed under GNU GPL v3. The license text is included
as `AKACROSS-GPL-3.0.txt`. The original MoonLoader/Lua runtime is not bundled
or executed by Venturas; its HUD layout and assets are being ported to the
native Android OpenGL ES renderer.

Original resource directory:
https://github.com/akacross/hud/tree/main/resource/hud/weapons


## Mobile touch controls

The on-foot joystick placement is ported from the public SA-MP Android client
fork's `TouchDefaultPhoneWidescreen.cfg` (PedMove and ThumbCircle layout):
https://github.com/vinterely/samp-android-launcher-32-64bit/blob/main/app/src/main/assets/data/TouchDefaultPhoneWidescreen.cfg

The original configuration belongs to the source project under Apache-2.0;
Venturas reimplements the touch zone and circular control in its own OpenGL ES
renderer. No GTA:SA game binaries or proprietary character models are copied.

The health/armour bar proportions, colours and outline treatment are ported from
akacross/hud's default SA-MP HUD configuration and bar renderer.
