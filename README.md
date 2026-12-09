# Tessera Color Wheel

A full-page light tile for the 4-inch Guition ESP32-S3-4848S040 (480 × 480). Select a colour-capable Home Assistant light as the tile's entity. A Matter light uses its existing Home Assistant integration.

Drag around the ring for hue, drag radially inside it for saturation, or slide the bottom bar for brightness. The control you first touch stays selected through the gesture. The centre shows the selected colour and brightness immediately. The power label toggles the light through Tessera's tap handler.

While the selected value changes, the tile sends a typed `light.turn_on` action with `hs_color` and `brightness_pct` at most once per 125 ms. The release sends the final selection immediately, including when a preview was just sent. A lost press cancels the gesture. Home Assistant state updates received during the gesture leave the preview under the finger's control. The local swatch shows the requested colour. The light's response depends on Home Assistant and the device.

## Set up

For an isolated test screen, open Tessera’s Plugins page, choose **Add with a link**, enter this repository, then choose **Test a branch** and enter `feature/color-wheel-prototype`. Adding the plugin to a device starts a firmware build and update. Reserve that step for the hardware acceptance test. In the layout editor, place **Color wheel** as a full-page tile and choose the colour light that Home Assistant exposes.

## Existing notification plugins

Tessera 0.4.104 uses ESPHome 2026.9.0 and plugin API 0.29. The wheel requires API 0.25 and now permits that toolchain. Its CI also retains the Tessera 0.4.116 profile.

Adding a plugin recompiles the screen firmware. A local notification plugin must remain included in the generated plugins YAML and build. A custom installation of `imessage_banner` has not been supplied for a combined test. Preserve its source folder, configuration and working firmware before installing the wheel on that screen.

## Validation

The workflow pins the Tessera firmware and plugin tools, runs the official manifest check and strict light/dark Guition preview, simulates finger movement, inspects the native API actions, and compiles the ESP32-S3 firmware with the ESPHome version shipped by each pinned Tessera release. The test fixture uses a simulated Nanoleaf light. The screen and physical light still require an acceptance test for touch accuracy, actual response time, memory under load and final colour.

The official preview can be reproduced with `python tools/preview.py /path/to/this/repo --board guition --strict` from the plugin tools repository after its setup. See [Tessera's testing guide](https://github.com/MaxGramser/tessera-plugins/blob/2a2bc9d864a46a9f69ea495073ee00705bea1ce1/docs/TESTING.md) and [the validation workflow](.github/workflows/validate.yml).

## Resources

Paired Guition builds of Tessera 0.4.116 (firmware 0.73.0) with ESPHome 2026.11.1 produced these local results. Both used the same board configuration and test credentials. Enabling the first plugin also links the Tessera plugin host.

| Measure | Base | With wheel | Increase |
| --- | ---: | ---: | ---: |
| Application image, bytes | 2,961,040 | 3,011,840 | 50,800 |
| Linker-reported RAM, bytes | 169,883 | 170,515 | 632 |

The application slot is 8,126,464 bytes. The local ESP-IDF component manager used its direct parent PID fallback because macOS restricted process enumeration. The upstream firmware, compiler and libraries were used for both images.

One drawing object paints the 36 ring sectors. Four labels and seven basic LVGL objects are retained in total. Tessera's rough layout estimates (100 bytes per label and 80 per block) imply about 960 bytes for those objects before styles, text, callbacks, tile state and allocator overhead. The manifest reserves 12,000 bytes per tile. The plugin does not retain a colour bitmap. A 480 × 480 RGB565 bitmap alone would require 460,800 bytes. Peak heap and frame time require measurements on the panel.

## License

MIT. The firmware component links into Tessera firmware distributed under AGPL-3.0.
