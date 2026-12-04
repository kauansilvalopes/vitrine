#!/usr/bin/env python3
# Vitrine (Boxshelf PS5) - puts screenshots side by side, half size, two per row, each labelled with its file name:
# Boxshelf's capture next to Vitrine's preview of the same screen. Needs Pillow (a venv: see docs/workflow).
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   python3 tools/side-by-side.py <out.png> <a.png> <b.png> [<c.png> <d.png> ...]
import sys

from PIL import Image, ImageDraw

if len(sys.argv) < 3:
    sys.exit("usage: side-by-side.py <out.png> <a.png> [<b.png> ...]")
out, files = sys.argv[1], sys.argv[2:]
ims = [Image.open(f).convert("RGB").resize((960, 540)) for f in files]
cols = 2 if len(ims) > 1 else 1
rows = (len(ims) + cols - 1) // cols
grid = Image.new("RGB", (960 * cols, 540 * rows), (0, 0, 0))
draw = ImageDraw.Draw(grid)
for i, (im, f) in enumerate(zip(ims, files)):
    x, y = (i % cols) * 960, (i // cols) * 540
    grid.paste(im, (x, y))
    draw.rectangle([x, y, x + 520, y + 18], fill=(0, 0, 0))
    draw.text((x + 4, y + 3), f.split("/")[-1], fill=(255, 255, 0))
grid.save(out)
print(f"side by side: {out}")
