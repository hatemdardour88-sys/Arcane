from __future__ import annotations

from math import hypot
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
SIZE = 1024


def cubic(p0: tuple[float, float], p1: tuple[float, float],
          p2: tuple[float, float], p3: tuple[float, float],
          steps: int = 180) -> list[tuple[int, int]]:
    points: list[tuple[int, int]] = []
    for index in range(steps + 1):
        t = index / steps
        u = 1.0 - t
        x = (u ** 3) * p0[0] + 3 * (u ** 2) * t * p1[0] + 3 * u * (t ** 2) * p2[0] + (t ** 3) * p3[0]
        y = (u ** 3) * p0[1] + 3 * (u ** 2) * t * p1[1] + 3 * u * (t ** 2) * p2[1] + (t ** 3) * p3[1]
        points.append((round(x), round(y)))
    return points


def colour_mix(a: tuple[int, int, int], b: tuple[int, int, int], t: float) -> tuple[int, int, int]:
    t = max(0.0, min(1.0, t))
    return tuple(round(a[i] * (1.0 - t) + b[i] * t) for i in range(3))


def ribbon_colour(x: int) -> tuple[int, int, int]:
    stops = [(0, (120, 226, 244)), (520, (112, 164, 255)), (1023, (194, 151, 250))]
    for index in range(len(stops) - 1):
        x0, c0 = stops[index]
        x1, c1 = stops[index + 1]
        if x <= x1:
            return colour_mix(c0, c1, (x - x0) / (x1 - x0))
    return stops[-1][1]


def build_artwork() -> Image.Image:
    transparent = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    background = Image.new("RGBA", (SIZE, SIZE))
    pixels = background.load()

    for y in range(SIZE):
        for x in range(SIZE):
            diagonal = (x * 0.62 + y * 0.38) / (SIZE - 1)
            base = colour_mix((18, 22, 36), (7, 9, 17), diagonal)
            distance = hypot(x - 505, y - 420)
            halo = max(0.0, 1.0 - distance / 690.0) ** 2
            pixels[x, y] = (
                min(255, round(base[0] + 20 * halo)),
                min(255, round(base[1] + 28 * halo)),
                min(255, round(base[2] + 58 * halo)),
                255,
            )

    rounded = Image.new("L", (SIZE, SIZE), 0)
    ImageDraw.Draw(rounded).rounded_rectangle((22, 22, 1002, 1002), radius=232, fill=255)
    icon = Image.composite(background, transparent, rounded)

    first = cubic((225, 820), (245, 480), (390, 205), (512, 205))
    second = cubic((512, 205), (634, 205), (779, 480), (799, 820))
    arch = first + second[1:]

    # A low, soft halo gives the glass ribbon separation from the dark surface.
    glow_mask = Image.new("L", (SIZE, SIZE), 0)
    glow_draw = ImageDraw.Draw(glow_mask)
    glow_draw.line(arch, fill=145, width=236, joint="curve")
    cap = 118
    for x, y in (arch[0], arch[-1]):
        glow_draw.ellipse((x-cap, y-cap, x+cap, y+cap), fill=145)
    glow_mask = glow_mask.filter(ImageFilter.GaussianBlur(58))
    glow_mask = ImageChops.multiply(glow_mask, rounded)
    glow = Image.new("RGBA", (SIZE, SIZE), (87, 126, 222, 0))
    glow.putalpha(glow_mask.point(lambda value: round(value * 0.52)))
    icon = Image.alpha_composite(icon, glow)

    # The ribbon uses a left-to-right cyan, ice-blue and lavender gradient.
    ribbon = Image.new("RGBA", (SIZE, SIZE))
    ribbon_pixels = ribbon.load()
    for x in range(SIZE):
        colour = ribbon_colour(x)
        for y in range(SIZE):
            light = 1.0 - 0.10 * (y / (SIZE - 1))
            ribbon_pixels[x, y] = (
                round(colour[0] * light),
                round(colour[1] * light),
                round(colour[2] * light),
                255,
            )

    ribbon_mask = Image.new("L", (SIZE, SIZE), 0)
    ribbon_draw = ImageDraw.Draw(ribbon_mask)
    ribbon_width = 162
    ribbon_draw.line(arch, fill=255, width=ribbon_width, joint="curve")
    end_radius = ribbon_width // 2
    for x, y in (arch[0], arch[-1]):
        ribbon_draw.ellipse((x-end_radius, y-end_radius, x+end_radius, y+end_radius), fill=255)
    icon = Image.composite(ribbon, icon, ribbon_mask)

    # A restrained specular edge suggests glass without adding a noisy 3-D effect.
    highlight = cubic((242, 770), (263, 465), (402, 274), (506, 274), 120)
    shine = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    ImageDraw.Draw(shine).line(highlight, fill=(255, 255, 255, 100), width=7)
    icon = Image.alpha_composite(icon, shine)

    outline = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    ImageDraw.Draw(outline).rounded_rectangle(
        (22, 22, 1002, 1002), radius=232,
        outline=(255, 255, 255, 26), width=3,
    )
    icon = Image.alpha_composite(icon, outline)
    return icon.resize((512, 512), Image.Resampling.LANCZOS)


def main() -> None:
    ASSETS.mkdir(parents=True, exist_ok=True)
    icon = build_artwork()
    icon.save(ASSETS / "arcane.png", format="PNG", optimize=True)
    icon.save(
        ASSETS / "arcane.ico",
        format="ICO",
        sizes=[(256, 256), (128, 128), (64, 64), (48, 48), (32, 32), (16, 16)],
    )
    print("Generated assets/arcane.png and assets/arcane.ico")


if __name__ == "__main__":
    main()
