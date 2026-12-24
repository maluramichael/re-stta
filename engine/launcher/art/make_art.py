# The title picture of the launcher's box: our own drawing, computed here from shapes and a fixed seed, no pixel of
# the game (RST-4031). A ringed planet over an ice ridge, a falling drop pod, in the colours of the icon.
#   uv run --no-project --with pillow engine/launcher/art/make_art.py
# The icon: pwsh -File tools/make-icon.ps1 -Out <any.ico> -Png engine/launcher/art/icon.png
import random
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

W, H, S = 640, 800, 2  # drawn at S times the size, then scaled down for smooth edges
rng = random.Random(4031)


def box(cx, cy, rx, ry):
    return [(cx - rx) * S, (cy - ry) * S, (cx + rx) * S, (cy + ry) * S]


def layer():
    return Image.new("RGBA", (W * S, H * S))


def gradient(top, bottom):
    ramp = Image.linear_gradient("L").resize((W * S, H * S))
    return Image.composite(Image.new("RGBA", ramp.size, bottom), Image.new("RGBA", ramp.size, top), ramp)


def glow(img, shape, colour, radius):
    g = layer()
    ImageDraw.Draw(g).ellipse(shape, fill=colour)
    img.alpha_composite(g.filter(ImageFilter.GaussianBlur(radius * S)))


def ridge(img, base, height, colour, edge, steps=14):
    xs = [W * i / steps for i in range(steps + 1)]
    points = [(x, base - rng.uniform(0, height)) for x in xs]
    fine = []
    for (ax, ay), (bx, by) in zip(points, points[1:]):
        fine += [(ax, ay), ((ax + bx) / 2, (ay + by) / 2 + rng.uniform(-height, height) / 5)]
    fine.append(points[-1])
    d = ImageDraw.Draw(img)
    d.polygon([(x * S, y * S) for x, y in fine + [(W, H), (0, H)]], fill=colour)
    d.line([(x * S, y * S) for x, y in fine], fill=edge, width=2 * S)


img = gradient((8, 14, 26, 255), (46, 72, 100, 255))
d = ImageDraw.Draw(img)
for _ in range(260):
    x, y, r = rng.uniform(0, W), rng.uniform(0, H * 0.7), rng.choice((0.5, 0.5, 0.8, 1.3))
    d.ellipse(box(x, y, r, r), fill=(215, 225, 240, rng.randint(70, 230)))

# Planet with a ring: the far half of the ring first, then the body, then the near half.
cx, cy, r = 400, 250, 140


def ring(half):
    g = layer()
    gd = ImageDraw.Draw(g)
    for k, alpha in ((0, 150), (10, 90), (22, 170), (31, 60)):
        gd.arc(box(cx, cy, 196 + k, 52 + k // 4), *half, fill=(195, 205, 215, alpha), width=7 * S)
    return g.rotate(14, center=(cx * S, cy * S), resample=Image.BICUBIC)


glow(img, box(cx, cy, r + 14, r + 14), (120, 170, 220, 110), 22)
img.alpha_composite(ring((180, 360)))
planet = gradient((150, 66, 48, 255), (222, 150, 100, 255))
pd = ImageDraw.Draw(planet)
for _ in range(16):
    y = rng.uniform(cy - r, cy + r)
    pd.ellipse(box(cx + rng.uniform(-40, 40), y, r * 1.6, rng.uniform(3, 11)), fill=(120, 44, 36, rng.randint(90, 190)))
planet = planet.filter(ImageFilter.GaussianBlur(3 * S))
night = layer()
ImageDraw.Draw(night).ellipse(box(cx + 96, cy + 72, r + 10, r + 10), fill=(6, 10, 22, 220))
night = night.filter(ImageFilter.GaussianBlur(30 * S))
planet.alpha_composite(night)
disc = Image.new("L", img.size)
ImageDraw.Draw(disc).ellipse(box(cx, cy, r, r), fill=255)
planet.putalpha(ImageChops.multiply(planet.getchannel("A"), disc))
img.alpha_composite(planet)
img.alpha_composite(ring((0, 180)))

# Drop pod with its trail.
trail = layer()
ImageDraw.Draw(trail).polygon([(20 * S, 40 * S), (178 * S, 372 * S), (190 * S, 364 * S)], fill=(255, 170, 90, 170))
img.alpha_composite(trail.filter(ImageFilter.GaussianBlur(5 * S)))
glow(img, box(186, 374, 24, 24), (255, 150, 60, 190), 12)
ImageDraw.Draw(img).ellipse(box(186, 374, 8, 8), fill=(255, 236, 200, 255))

ridge(img, 620, 130, (52, 76, 108, 255), (120, 156, 190, 255))
ridge(img, 690, 90, (112, 140, 170, 255), (186, 208, 228, 255), 11)
ridge(img, 770, 70, (188, 202, 218, 255), (238, 244, 250, 255), 8)

img.resize((W, H), Image.LANCZOS).convert("RGB").save(Path(__file__).resolve().parent / "title.png", optimize=True)
