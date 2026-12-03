# Asset licenses

## Daytime sky panorama

- Asset: Realistic Daytime Cumulus Sky
- Source: https://3d.freegameui.net/en/skyboxes/realistic-day-cumulus
- License: CC0 1.0 (public domain dedication)
- Runtime file: app/src/main/assets/sky/realistic_day_cumulus.png
- The Android CI workflow fetches the original PNG and verifies that it is packaged in the APK.

The sky panorama is rendered as an equirectangular environment background. It follows camera rotation, but is independent of player/world translation.
