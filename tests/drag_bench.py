"""Run inside the official preview environment with tessera-plugins/tools on PYTHONPATH."""
import asyncio
import json
import math
import time

import bench


class GestureBench(bench.Bench):
    def heard(self, call):
        if call.service == "light.turn_on" and hasattr(self, "colors"):
            assert call.data["entity_id"] == "light.nanoleaf"
            self.colors.append({
                "t": time.monotonic(),
                "hs": json.loads(call.data_template["hs_color"]),
                "brightness": int(call.data_template["brightness_pct"]),
            })
        super().heard(call)

    async def taps(self, compiled, origins, grid, boxes, out, view):
        await super().taps(compiled, origins, grid, boxes, out, view)
        # Pixel coordinates of the official 480 x 480 Guition fixture.
        x, y = 240, 235
        self.colors = []
        for i in range(31):
            angle = math.radians(i * 3)
            px, py = round(x + 122 * math.cos(angle)), round(y + 122 * math.sin(angle))
            await self.call("render_finger", x=px, y=py, down=True)
            await asyncio.sleep(0.026)
            if i in (0, 30):
                image = await self.render(f"held-{i}", keep=False)
                pixel = image.getpixel((x, y))
                if i == 0:
                    first_pixel = pixel
                else:
                    assert pixel != first_pixel, "swatch stayed still while the finger moved"
        previews = self.colors.copy()
        assert len(previews) >= 3, previews
        assert all(b["t"] - a["t"] >= 0.100 for a, b in zip(previews, previews[1:])), previews
        assert len({c["hs"][0] for c in previews}) >= 3, previews
        await self.call("render_finger", x=px, y=py, down=False)
        await asyncio.sleep(0.35)
        assert len(self.colors) == len(previews) + 1, self.colors
        assert abs(self.colors[-1]["hs"][0] - 90) <= 2, self.colors[-1]
        print("Hue trace", json.dumps(self.colors), flush=True)
        for label, start, end in [
            ("saturation", (240, 235), (294, 235)),
            ("brightness", (70, 402), (300, 402)),
        ]:
            self.colors.clear()
            points = [tuple(round(a + (b - a) * n / 20) for a, b in zip(start, end))
                      for n in range(21)]
            await self.finger(points, rest=0.16, step=0.035)
            await asyncio.sleep(0.35)
            assert len(self.colors) >= 3, (label, self.colors)
            values = [c["hs"][1] if label == "saturation" else c["brightness"] for c in self.colors]
            assert values[-1] > values[0] + 35, (label, values)
            assert len(set(values[:-1])) >= 2, (label, values)
            print(label, values, flush=True)


bench.Bench = GestureBench
raise SystemExit(bench.main())
