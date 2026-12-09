# Tessera Color Wheel

A full-page light tile for the 4-inch Guition ESP32-S3-4848S040 (480 × 480). Select a colour-capable Home Assistant light as the tile's entity. A Matter light uses its existing Home Assistant integration.

Drag around the ring for hue, drag radially inside it for saturation, or slide the bottom bar for brightness. The control you first touch stays selected through the gesture. The centre shows the selected colour and brightness immediately. The power label toggles the light through Tessera's tap handler.

While the selected value changes, the tile sends a typed `light.turn_on` action with `hs_color` and `brightness_pct` at most once per 125 ms. The release sends the final selection immediately, including when a preview was just sent. A lost press cancels the gesture. Home Assistant state updates received during the gesture leave the preview under the finger's control. The local swatch shows the requested colour. The light's response depends on Home Assistant and the device.

## Validation

The workflow pins the Tessera firmware and plugin tools, runs the official manifest check and strict light/dark Guition preview, simulates finger movement, inspects the native API actions, and compiles the ESP32-S3 firmware with ESPHome 2026.11.1. The test fixture uses a simulated Nanoleaf light. The screen and physical light still require an acceptance test for touch accuracy, actual response time, memory under load and final colour.

The official preview can be reproduced with `python tools/preview.py /path/to/this/repo --board guition --strict` from the plugin tools repository after its setup. See [Tessera's testing guide](https://github.com/MaxGramser/tessera-plugins/blob/2a2bc9d864a46a9f69ea495073ee00705bea1ce1/docs/TESTING.md) and [the validation workflow](.github/workflows/validate.yml).

## Resources

One drawing object paints the 36 ring sectors. Four labels and seven basic LVGL objects are retained in total. Tessera's rough layout estimates (100 bytes per label and 80 per block) imply about 960 bytes for those objects before styles, text, callbacks, tile state and allocator overhead. The manifest reserves 12,000 bytes per tile. The plugin does not retain a colour bitmap. A 480 × 480 RGB565 bitmap alone would require 460,800 bytes. Peak heap and frame time require measurements on the panel.

## License

MIT. The firmware component links into Tessera firmware distributed under AGPL-3.0.
