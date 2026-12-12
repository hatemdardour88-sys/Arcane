from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
SOURCE = ASSETS / "arcane-source.png"
PNG_OUTPUT = ASSETS / "arcane.png"
ICO_OUTPUT = ASSETS / "arcane.ico"


def main() -> None:
    if not SOURCE.is_file():
        raise FileNotFoundError(f"ARCANE source artwork is missing: {SOURCE}")

    with Image.open(SOURCE) as source:
        icon = source.convert("RGBA")
        if icon.width != icon.height:
            side = min(icon.width, icon.height)
            left = (icon.width - side) // 2
            top = (icon.height - side) // 2
            icon = icon.crop((left, top, left + side, top + side))
        if icon.size != (512, 512):
            icon = icon.resize((512, 512), Image.Resampling.LANCZOS)

    PNG_OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    icon.save(PNG_OUTPUT, format="PNG", optimize=True)
    icon.save(
        ICO_OUTPUT,
        format="ICO",
        sizes=[(256, 256), (128, 128), (64, 64), (48, 48), (32, 32), (16, 16)],
    )
    print(f"Generated {PNG_OUTPUT.relative_to(ROOT)} and {ICO_OUTPUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
