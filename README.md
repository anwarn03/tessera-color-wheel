# Tessera Color Wheel

A compact 1×1 light tile for the 4-inch Guition ESP32-S3-4848S040 (480 × 480). A short tap toggles the selected Home Assistant light; a long press opens the full-screen colour wheel. Select a colour-capable Home Assistant light as the tile's entity. A Matter light uses its existing Home Assistant integration.

Drag around the ring for hue, drag radially inside it for saturation, or slide the bottom bar for brightness. The control you first touch stays selected through the gesture. The centre shows the selected colour and brightness immediately. The small tile's swatch and on/off state follow Home Assistant.

While the selected value changes, the tile sends a typed `light.turn_on` action with `hs_color` and `brightness_pct` at most once per 80 ms. The release sends the final selection immediately, including when a preview was just sent. A lost press cancels the gesture. Home Assistant state updates received during the gesture leave the preview under the finger's control. The tile shows a coloured bulb when the light is on and a muted crossed-out bulb when it is off. The light's response depends on Home Assistant and the device.

## Set up

For an isolated test screen, open Tessera’s Plugins page, choose **Add with a link**, enter this repository, then choose **Test a branch** and enter `feature/color-wheel-prototype`. Adding the plugin to a device starts a firmware build and update. In the layout editor, place **Light** as a 1×1 tile and choose the colour light that Home Assistant exposes.

## Validation

The workflow pins the Tessera firmware and plugin tools, runs the official manifest check and strict light/dark Guition preview, simulates a short tap and long press, verifies the live colour preview and final release command, and compiles the ESP32-S3 firmware with ESPHome 2026.9.0. The test fixture uses a simulated Nanoleaf light. The screen and physical light still require an acceptance test for touch accuracy, actual response time, memory under load and final colour.

The official preview can be reproduced with `python tools/preview.py /path/to/this/repo --board guition --strict` from the plugin tools repository after its setup. See [Tessera's testing guide](https://github.com/MaxGramser/tessera-plugins/blob/2a2bc9d864a46a9f69ea495073ee00705bea1ce1/docs/TESTING.md) and [the validation workflow](.github/workflows/validate.yml).

## Resources

Paired Guition builds of Tessera 0.4.104 (firmware 0.64.0) with ESPHome 2026.9.0 produced these local results. Both used the same board configuration and test credentials. Enabling the first plugin also links Tessera's plugin host.

| Measure | Base | With wheel | Increase |
| --- | ---: | ---: | ---: |
| Application image, bytes | 2,880,815 | 2,929,131 | 48,316 |
| Linker-reported RAM, bytes | 168,835 | 169,467 | 632 |

The app slot is 8,126,464 bytes. The local ESP-IDF component manager used its direct parent PID fallback because macOS restricted process enumeration. The upstream firmware, compiler and libraries were used for both images.

One drawing object paints 240 overlapping ring sectors to make the spectrum look continuous. The compact tile and wheel retain a few labels and basic LVGL objects; Tessera's rough per-object estimate puts those at under 1 KB before styles, text, callbacks and allocator overhead. The manifest reserves 12,000 bytes per tile. The plugin does not retain a colour bitmap. A 480 × 480 RGB565 bitmap alone would require 460,800 bytes. Linker RAM is a static estimate; peak free heap and frame time still require measurements on the physical panel.

## License

MIT. The firmware component links into Tessera firmware distributed under AGPL-3.0.
