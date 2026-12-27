# SPDX-License-Identifier: GPL-3.0-only
"""Hace mods/comun/panel/letra.h: la letra Aileron (CC0, la que trae Pillow) en mapas de bits de cuatro grises.
    base/venv/Scripts/python herramientas/letra_panel.py"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
S = Path(__file__).resolve().parents[1] / "mods/comun/panel/letra.h"
TODAS = "".join(map(chr, range(32, 127)))
o = ["/* SPDX-License-Identifier: CC0-1.0 - hecho con herramientas/letra_panel.py: Aileron, de Sora Sagano (CC0) */"]
def hace(n, t, letras, negra):
    f = ImageFont.load_default(t); caja = [f.getbbox(c, stroke_width=0) for c in "0H8gjpq" if c in letras]; y0, y1 = min(b[1] for b in caja), max(b[3] for b in caja)
    alto = y1 - y0; bits, pos, an = bytearray(), [], []
    for c in letras:
        w = max(1, round(f.getlength(c) + (1 if negra else 0))); im = Image.new("L", (w * 4, alto)); im = Image.new("L", (w, alto)); d = ImageDraw.Draw(im)
        d.text((0, -y0), c, font=f, fill=255)
        if negra: d2 = Image.new("L", (w, alto)); ImageDraw.Draw(d2).text((1, -y0), c, font=f, fill=255); im = Image.merge("L", [Image.eval(im, lambda v: v)]); im = __import__("PIL.ImageChops", fromlist=["x"]).lighter(im, d2)
        pos.append(len(bits)); an.append(w)
        for y in range(alto):
            fila = [min(3, (im.getpixel((x, y)) + 42) // 85) for x in range(w)]; fila += [0] * (-w % 4)
            for i in range(0, len(fila), 4): bits.append(fila[i] << 6 | fila[i + 1] << 4 | fila[i + 2] << 2 | fila[i + 3])
    o.append(f"static const uint8_t le{n}_b[] = {{ {', '.join(map(str, bits))} }};")
    o.append(f"static const uint16_t le{n}_p[] = {{ {', '.join(map(str, pos))} }};\nstatic const uint8_t le{n}_a[] = {{ {', '.join(map(str, an))} }};")
    return f"{{ {alto}, {ord(letras[0])}, {len(letras)}, le{n}_p, le{n}_a, le{n}_b }}"
r = [hace(0, 12, TODAS, 1), hace(1, 16, TODAS, 1)]
o += ["#ifdef SOLO_TEXTO                                        /* sin las cifras grandes ni la mas fina */", "static const Letra LETRAS[] = { " + ", ".join(r) + " };", "#else"]
r += [hace(2, 24, "".join(map(chr, range(43, 58))), 1), hace(3, 50, "".join(map(chr, range(46, 58))), 1), hace(4, 38, "".join(map(chr, range(46, 58))), 1), hace(5, 11, TODAS, 0)]
o.append("static const Letra LETRAS[] = { " + ", ".join(r) + " };\n#endif")
S.write_text("\n".join(o) + "\n", encoding="utf-8", newline="\n"); print(S.stat().st_size, [x[:14] for x in r])
