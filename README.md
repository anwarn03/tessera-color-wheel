# Tessera Color Wheel

A planned lightweight, local RGB/HSV color-wheel tile for [Tessera](https://github.com/MaxGramser/homeassistant_espscreen) and Home Assistant lights.

> **Status: design / not installable yet.** The firmware component, translations, and manifest have not been implemented or tested. Do not add this repository to a production Tessera screen yet.

## Goal

Offer a touch-friendly circular color picker on a 480×480 Guition ESP32-S3 display, connected to a chosen Home Assistant `light` entity (initially tested with Nanoleaf Matter over Thread).

### Proposed first version

- An **independent plugin tile** (not a replacement for Tessera's built-in light control).
- Full-page color-wheel interaction if supported by the installed Tessera plugin API.
- Hue and saturation selection, brightness and on/off controls.
- Home Assistant light action, with state feedback.
- Reusable with RGB/RGBW lights beyond Nanoleaf.
- No Bluetooth, cloud service, or external images required.
- Memory-conscious drawing and rate-limited color updates.

## Technical constraints to verify

1. Confirm the installed Tessera firmware/plugin API version; the upstream development API may be newer than the installed release.
2. Use official `tessera::Plugin`, tile or popup APIs and declared Home Assistant action permissions.
3. Confirm whether a full-page plugin tile or plugin-owned popup can host a touch-drag color wheel on this firmware.
4. Avoid a 480×480 full-color bitmap: it would consume significant RAM. Prefer procedural drawing or a compact generated asset, benchmarked on hardware.
5. Check available heap/PSRAM, firmware size, touch performance and Home Assistant feedback before calling this stable.
6. Run the official plugin checker, preview/build checks and an isolated device test before publishing a release.

## Reference implementation

Official template and guidelines: [MaxGramser/tessera-plugins/template](https://github.com/MaxGramser/tessera-plugins/tree/main/template) and [making a plugin](https://github.com/MaxGramser/tessera-plugins/blob/main/docs/MAKING_A_PLUGIN.md).

## Development

Development takes place on the `feature/color-wheel-prototype` branch until the component compiles and works on the target screen. The existing screen setup and other plugins are not modified by this repository.
