from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
ASSETS.mkdir(parents=True, exist_ok=True)
SIZE = 1024

base = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
gradient = Image.new("RGBA", (SIZE, SIZE))
pixels = gradient.load()
start, end = (25, 25, 39), (74, 55, 93)
for y in range(SIZE):
    for x in range(SIZE):
        t = (x + y) / (2 * (SIZE - 1))
        pixels[x, y] = tuple(round(start[i] * (1 - t) + end[i] * t) for i in range(3)) + (255,)

mask = Image.new("L", (SIZE, SIZE), 0)
ImageDraw.Draw(mask).rounded_rectangle((24, 24, 1000, 1000), radius=230, fill=255)
icon = Image.composite(gradient, base, mask)
draw = ImageDraw.Draw(icon)
draw.line([(280, 720), (500, 270), (744, 720)], fill=(248, 246, 250, 255), width=82, joint="curve")
draw.rounded_rectangle((365, 565, 640, 640), radius=36, fill=(248, 246, 250, 255))
draw.ellipse((620, 250, 720, 350), fill=(246, 155, 119, 255))
draw.ellipse((650, 280, 690, 320), fill=(48, 39, 61, 255))

icon.resize((512, 512), Image.Resampling.LANCZOS).save(ASSETS / "arcane.png", optimize=True)
icon.save(ASSETS / "arcane.ico", format="ICO",
          sizes=[(256, 256), (128, 128), (64, 64), (48, 48), (32, 32), (16, 16)])
print("Generated assets/arcane.png and assets/arcane.ico")
