# web: cabins-pictures.py <a folder with the large pictures> : cuts those that apps/cabins names (src/pictures.ts) into its three widths, in apps/cabins/public/pictures,
# and says how much that is. The large ones are made with velvet/3d; they aren't kept in the repository. Needs Pillow with WebP.
import os
import re
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
APP = os.path.join(HERE, "..", "..", "apps", "cabins")
# Width and quality: a large one is seen from further away for its size, and its noise is what costs.
WIDTHS = ((480, 64), (960, 54), (1600, 42))

names = re.findall(r'^  "([a-z0-9-]+)":$|^  "([a-z0-9-]+)": "', open(os.path.join(APP, "src", "pictures.ts"), encoding="utf8").read().split("const OWN")[0], re.M)
there = os.path.join(APP, "public", "pictures")
os.makedirs(there, exist_ok=True)
total = 0
for name in sorted({a or b for a, b in names}):
    large = Image.open(os.path.join(sys.argv[1], name + ".webp")).convert("RGB")
    for width, quality in WIDTHS:
        to = os.path.join(there, f"{name}-{width}.webp")
        large.resize((width, round(width * large.height / large.width)), Image.LANCZOS).save(to, quality=quality, method=6)
        total += os.path.getsize(to)
print(f"{len(names)} pictures in {len(WIDTHS)} widths: {total / 1e6:.2f} MB")
