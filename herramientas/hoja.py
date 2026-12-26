# SPDX-License-Identifier: GPL-3.0-only
"""Varias capturas en una sola imagen: python hoja.py SALIDA.png COLUMNAS captura..."""
import sys
from PIL import Image
c = int(sys.argv[2]); f = [Image.open(x).convert("RGB") for x in sys.argv[3:]]; w, h = f[0].size
o = Image.new("RGB", (c * (w + 6), -(-len(f) // c) * (h + 6)), (90, 0, 90))
for i, x in enumerate(f): o.paste(x, (i % c * (w + 6), i // c * (h + 6)))
o.save(sys.argv[1])
