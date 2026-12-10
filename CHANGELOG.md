# Changelog

## 0.2.5

- Replace the ring and centre colour swatch with a full colour disc: hue follows direction, saturation follows distance from the centre.

## 0.2.4

- Smooth the colour wheel with 240 overlapping segments, and make the hue marker and brightness thumb easier to see.
- Show a coloured bulb when the selected light is on and a muted crossed-out bulb when it is off.

## 0.2.3

- Send Home Assistant colour previews at most once per 80 ms for more responsive drags; still send the final selection on release.

## 0.2.2

- Start with a compact light tile: short tap toggles it, long press opens the full-screen colour wheel.
- Keep the colour preview responsive when no light entity has been linked yet.

## 0.2.0

- Live hue, saturation and brightness with an immediate local swatch, rate-limited previews and final release action.
- Guition 4-inch profile and a single drawn hue ring.


## 0.1.0

- Initial experimental LVGL hue wheel as a full-page entity tile.
- Touch selection of hue, saturation and brightness.
- Home Assistant RGB light commands.
- No bitmap images or network services.
- **Not yet hardware-tested or compile-verified.**
