from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageChops

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
SIZE = 1024

def load_mark_polygons() -> list[list[tuple[float, float]]]:
    # assets/arcane.svg is the single source of truth for the supplied logo.
    import re
    import xml.etree.ElementTree as ET

    svg_path = ASSETS / "arcane.svg"
    root = ET.parse(svg_path).getroot()
    polygons: list[list[tuple[float, float]]] = []
    for node in root.iter():
        if node.tag.endswith("path"):
            values = re.findall(r"[-+]?(?:\\d+(?:\\.\\d*)?|\\.\\d+)", node.attrib.get("d", ""))
            if len(values) < 6 or len(values) % 2:
                raise ValueError(f"Invalid polygon path in {svg_path}")
            polygon = [
                (float(values[index]), float(values[index + 1]))
                for index in range(0, len(values), 2)
            ]
            polygons.append(polygon)
    if not polygons:
        raise ValueError(f"No logo paths found in {svg_path}")
    return polygons


def build_icon() -> Image.Image:
    gradient_row = Image.new("RGB", (SIZE, 1))
    gradient_row.putdata([
        (
            round(18 + (35 - 18) * x / (SIZE - 1)),
            round(22 + (43 - 22) * x / (SIZE - 1)),
            round(31 + (57 - 31) * x / (SIZE - 1)),
        )
        for x in range(SIZE)
    ])
    background = gradient_row.resize((SIZE, SIZE))

    # Quiet blue-grey bloom, consistent with ARCANE's graphite theme.
    bloom = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    ImageDraw.Draw(bloom).ellipse((130, 120, 900, 890), fill=(67, 87, 116, 34))
    bloom = bloom.filter(ImageFilter.GaussianBlur(190))
    background = Image.alpha_composite(background.convert("RGBA"), bloom)

    rounded = Image.new("L", (SIZE, SIZE), 0)
    ImageDraw.Draw(rounded).rounded_rectangle(
        (12, 12, SIZE - 12, SIZE - 12), radius=226, fill=255
    )
    canvas = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    canvas = Image.composite(background, canvas, rounded)

    # Render at 1024px then downsample for clean edges at every Windows icon size.
    points = [
        [(round(x * 2), round(y * 2)) for x, y in polygon]
        for polygon in load_mark_polygons()
    ]

    shadow = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    shadow_draw = ImageDraw.Draw(shadow)
    for polygon in points:
        shadow_draw.polygon([(x, y + 13) for x, y in polygon], fill=(0, 0, 0, 85))
    shadow = shadow.filter(ImageFilter.GaussianBlur(20))
    shadow.putalpha(ImageChops.multiply(shadow.getchannel("A"), rounded))
    canvas = Image.alpha_composite(canvas, shadow)

    mark = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    mark_draw = ImageDraw.Draw(mark)
    for polygon in points:
        mark_draw.polygon(polygon, fill=(244, 247, 252, 255))
    mark.putalpha(ImageChops.multiply(mark.getchannel("A"), rounded))
    canvas = Image.alpha_composite(canvas, mark)

    rim = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    ImageDraw.Draw(rim).rounded_rectangle(
        (13, 13, SIZE - 13, SIZE - 13),
        radius=225,
        outline=(231, 239, 250, 22),
        width=3,
    )
    return Image.alpha_composite(canvas, rim)


def main() -> None:
    ASSETS.mkdir(parents=True, exist_ok=True)
    icon = build_icon()
    png = icon.resize((512, 512), Image.Resampling.LANCZOS)
    png_path = ASSETS / "arcane.png"
    ico_path = ASSETS / "arcane.ico"
    png.save(png_path, format="PNG", optimize=True)
    icon.save(
        ico_path,
        format="ICO",
        sizes=[(256, 256), (128, 128), (64, 64), (48, 48), (32, 32), (16, 16)],
    )
    if not png_path.is_file() or not ico_path.is_file():
        raise RuntimeError("ARCANE icon generation did not create both output files.")
    if png.size != (512, 512):
        raise RuntimeError("ARCANE PNG icon has an unexpected size.")
    print("Generated the supplied ARCANE mark as assets/arcane.png and assets/arcane.ico")


if __name__ == "__main__":
    main()
