#!/usr/bin/env python3
"""Make the Steam library images in deck/package/art/ from DCSS's own title
art and logo. Needs Pillow. Run from anywhere; the images are committed.

    cover.png   600x900   library grid (portrait)
    wide.png    920x430   library grid (landscape), recent games
    hero.png    1920x620  banner at the top of the game's page
    logo.png              drawn over the banner
"""
import os
from PIL import Image

here = os.path.dirname(os.path.abspath(__file__))
tiles = os.path.join(here, "..", "..", "crawl-ref", "source", "dat", "tiles")
out = os.path.join(here, "art")
os.makedirs(out, exist_ok=True)


def load(name):
    return Image.open(os.path.join(tiles, name)).convert("RGBA")


def cover(img, w, h, focus_y=0.5):
    """Scale img to fill w x h and crop, keeping focus_y (0 top, 1 bottom)."""
    s = max(w / img.width, h / img.height)
    img = img.resize((round(img.width * s), round(img.height * s)), Image.LANCZOS)
    x = (img.width - w) // 2
    y = round((img.height - h) * focus_y)
    return img.crop((x, y, x + w, y + h))


logo = load("logo.png")
ignis = load("title_kaonedong_ignis_the_dying_flame.png")
djinn = load("title_SpinningBird_djinn_sears_gnolls.png")

# Portrait: Ignis already has the logo at the top.
cover(ignis, 600, 900, 0.0).convert("RGB").save(os.path.join(out, "cover.png"))

# Landscape: the djinn scene without its own logo, with ours over it.
wide = cover(djinn.crop((0, 0, djinn.width, int(djinn.height * 0.72))),
             920, 430, 0.35)
lw = 520
lg = logo.resize((lw, round(logo.height * lw / logo.width)), Image.LANCZOS)
shade = Image.new("RGBA", wide.size, (0, 0, 0, 0))
for y in range(wide.height):
    a = max(0, min(200, int((y - 200) * 1.2)))
    shade.paste((0, 0, 0, a), (0, y, wide.width, y + 1))
wide = Image.alpha_composite(wide, shade)
wide.alpha_composite(lg, ((920 - lw) // 2, 430 - lg.height - 12))
wide.convert("RGB").save(os.path.join(out, "wide.png"))

# Banner: Steam draws logo.png over it, so no logo here.
hero = cover(djinn.crop((0, 0, djinn.width, int(djinn.height * 0.72))),
             1920, 620, 0.3)
hero.convert("RGB").save(os.path.join(out, "hero.png"))

logo.save(os.path.join(out, "logo.png"))
