# The picture on the front of the launcher's box while there is no game folder: a trooper of our own facing a bug on a
# ridge, drawn from shapes, so that the repository holds nothing of the game. Run after a change:
#   uv run --no-project --with pillow engine/launcher/art/make_art.py
#   pwsh -File tools/make-icon.ps1 -Out <any.ico> -Png engine/launcher/art/icon.png
import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

HERE = Path(__file__).resolve().parent
SCALE = 2  # drawn twice as large and scaled down, for smooth edges
W, H = 900, 1000
SKY_TOP, SKY_LOW = (7, 13, 26), (58, 82, 126)
RIDGE, GROUND = (30, 30, 48), (14, 14, 22)
BUG, SUIT, VISOR = (8, 8, 14), (10, 16, 24), (184, 196, 208)
FLASH = (255, 196, 96)


def pts(*points):
    return [(x * SCALE, y * SCALE) for x, y in points]


def disc(d, x, y, r, fill):
    d.ellipse(pts((x - r, y - r), (x + r, y + r)), fill=fill)


def limb(d, points, width, fill):
    d.line(pts(*points), fill=fill, width=width * SCALE, joint="curve")
    for x, y in points[1:-1]:
        disc(d, x, y, width / 2, fill)


def sky():
    image = Image.new("RGB", (W * SCALE, H * SCALE))
    d = ImageDraw.Draw(image)
    for y in range(H):
        t = min(1.0, y / (H * 0.68))
        colour = tuple(round(a + (b - a) * t) for a, b in zip(SKY_TOP, SKY_LOW))
        d.rectangle(pts((0, y), (W, y + 1)), fill=colour)
    rng = random.Random(7)
    for _ in range(260):
        x, y = rng.uniform(0, W), rng.uniform(0, H * 0.45)
        disc(d, x, y, rng.choice([0.8, 0.8, 1.2, 1.8]), (210, 220, 240))
    disc(d, 700, 210, 120, (150, 92, 92))
    disc(d, 672, 188, 112, (178, 112, 100))
    return image


def ridge(d, rng, base, height, colour):
    points = [(0, H)]
    x = 0
    while x <= W + 60:
        points.append((x, base - rng.uniform(0, height)))
        x += rng.uniform(40, 90)
    points.append((W, H))
    d.polygon(pts(*points), fill=colour)


def bug(d, cx, cy):
    # Legs first, then abdomen, thorax and head with two jaws.
    for side in (-1, 1):
        for reach, lift, foot in ((150, 190, 250), (250, 150, 215), (330, 70, 190)):
            limb(d, [(cx + side * 40, cy), (cx + side * reach * 0.7, cy - lift),
                     (cx + side * reach, cy - lift * 0.25), (cx + side * (reach + 36), cy + foot)], 17, BUG)
    d.ellipse(pts((cx - 105, cy - 130), (cx + 105, cy + 40)), fill=BUG)
    d.ellipse(pts((cx - 70, cy - 30), (cx + 70, cy + 80)), fill=BUG)
    d.ellipse(pts((cx - 46, cy + 40), (cx + 46, cy + 120)), fill=BUG)
    for side in (-1, 1):
        limb(d, [(cx + side * 30, cy + 90), (cx + side * 82, cy + 140), (cx + side * 26, cy + 196)], 15, BUG)
        disc(d, cx + side * 20, cy + 76, 7, FLASH)


def trooper(d, x, y):
    limb(d, [(x - 24, y + 120), (x - 62, y + 230), (x - 74, y + 340)], 46, SUIT)
    limb(d, [(x + 30, y + 120), (x + 70, y + 232), (x + 66, y + 340)], 46, SUIT)
    d.polygon(pts((x - 74, y - 40), (x + 66, y - 52), (x + 48, y + 140), (x - 46, y + 140)), fill=SUIT)
    disc(d, x - 68, y - 28, 34, SUIT)
    disc(d, x + 62, y - 40, 34, SUIT)
    disc(d, x + 4, y - 104, 50, SUIT)
    limb(d, [(x + 14, y - 112), (x + 50, y - 108)], 16, VISOR)
    # Rifle up and to the right, towards the bug.
    limb(d, [(x - 66, y - 26), (x - 40, y + 56), (x + 36, y + 20)], 32, SUIT)
    limb(d, [(x + 62, y - 36), (x + 116, y + 4), (x + 132, y - 34)], 32, SUIT)
    limb(d, [(x + 16, y + 34), (x + 120, y - 30), (x + 220, y - 92)], 26, SUIT)
    limb(d, [(x + 92, y - 20), (x + 108, y + 26)], 18, SUIT)


def flash(image, x, y):
    glow = Image.new("RGBA", image.size, (0, 0, 0, 0))
    g = ImageDraw.Draw(glow)
    disc(g, x, y, 58, FLASH + (170,))
    glow = glow.filter(ImageFilter.GaussianBlur(26 * SCALE))
    image.paste(glow, (0, 0), glow)
    d = ImageDraw.Draw(image)
    rays = []
    for n in range(16):
        angle = n * math.pi / 8
        length = 46 if n % 2 == 0 else 14
        rays.append((x + math.cos(angle) * length, y + math.sin(angle) * length))
    d.polygon(pts(*rays), fill=(255, 232, 180))


def main():
    image = sky()
    d = ImageDraw.Draw(image)
    rng = random.Random(3)
    ridge(d, rng, 690, 110, RIDGE)
    bug(d, 560, 420)
    ridge(d, rng, 850, 60, GROUND)
    trooper(d, 250, 560)
    flash(image, 484, 460)
    image.resize((W, H), Image.LANCZOS).save(HERE / "title.png", optimize=True)


if __name__ == "__main__":
    main()
