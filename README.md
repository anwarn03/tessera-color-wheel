# Tessera Color Wheel

Experimental RGB color-wheel tile for [Tessera](https://github.com/MaxGramser/homeassistant_espscreen) and Home Assistant, targeting a 480×480 Guition ESP32-S3.

**Status: experimental source code — not yet compile-tested or validated on hardware. Do not deploy on a production screen yet.**

## Version 0.1.0 prototype

- Full-page independent Tessera light tile (does **not** replace Tessera's existing light popup).
- Segmented hue ring (36 LVGL arc objects, no full-frame bitmap).
- Touch ring for hue, center for saturation and bottom bar for brightness.
- On/off action in the top-right area.
- Sends `light.turn_on` with `hs_color` and `brightness_pct`, or `light.turn_off`, over Tessera's Home Assistant action interface.
- Displays light state, brightness, and selected hue where entity attributes are available.
- English and French translations.

## Files

`tessera-plugin.yaml` describes the plugin, permission grants, full-page tile and light-domain entity.
`plugin.yaml` enables the ESPHome component.
`components/tessera_color_wheel/` contains the ESPHome binding and the C++ LVGL UI.
`translations/` contains on-screen and app strings.
`CHANGELOG.md` tracks prototype changes.

## Set up

**Do not install this experimental build on a production screen yet.** Once compilation and device tests pass, open Tessera → Plugins → Add with a link, paste this repository URL and select the test branch. Add the Color Wheel tile as a full-page light tile and select a Home Assistant RGB light entity in its settings. Keep a backup of your working firmware.

## Known limitations

- **Compilation not verified.** Tessera's installed firmware API and LVGL version need to be checked before a device build.
- The current implementation responds to **taps**, not continuous dragging. Finger-drag behavior requires a safe touch-event integration.
- The 36-hue-sector rendering is a visual approximation rather than a smooth gradient; runtime memory and performance remain unmeasured.
- The on/off command in the top-right is functional in code but does not yet update optimistically.
- No guarantee of support for white temperature controls or Nanoleaf-specific effects.
- Test on a separate configuration or back up the ESPHome firmware before flashing.

## How to validate

Follow [Tessera's official testing guide](https://github.com/MaxGramser/tessera-plugins/blob/main/docs/TESTING.md). Use the official `tools/check.py` and `tools/preview.py`, followed by a real-device test, **before** tagging a release. This repository's work is isolated on `feature/color-wheel-prototype` until those checks pass.

For testing a branch in the Tessera app, use **Plugins → Add with a link → Test a branch**, but do not attempt installation until the compiler and memory checks have passed.

## License

MIT. This repository's firmware component is intended to be linked into Tessera firmware distributed under AGPL-3.0.
