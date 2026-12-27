# SPDX-License-Identifier: GPL-3.0-only
"""Hace mods/comun/letra2.h: la letra de los menus, la ayuda y los juegos. Aileron (CC0, la que trae Pillow) metida en la
misma celda de 12 x 14 que la letra de puntos del SDK, para no mover nada de sitio; con acentos y con lo que baja de la linea.
    base/venv/Scripts/python herramientas/letra_apps.py [muestra.png]"""
import sys
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFont
F = ImageFont.load_default(96); T0, B0 = F.getbbox("H")[1], F.getbbox("H")[3]; E = 14 / (B0 - T0); K = 8
LETRAS = "".join(map(chr, range(33, 127))) + "áéíóúñüÁÉÍÓÚÑÜ¿¡"
BASE = dict(zip("áéíóúñüÁÉÍÓÚÑÜ¿¡", "aeiounuAEIOUNU?!"))         # la letra que trae Pillow no tiene acentos: se le ponen aqui
ARR = 4                                                  # filas por encima de la mayuscula, para los acentos

def acento(c, g):
    if c in "¿¡": o = Image.new("L", (12, 21)); o.paste(g.crop((0, ARR, 11, ARR + 14)).rotate(180), (0, ARR + 3)); return o
    alta = c.isupper(); y = 0 if alta else ARR; g = g.copy()
    if c == "í": g.paste(0, (0, 0, 12, ARR + 3))         # sin el punto
    m = Image.new("L", (12 * K, 21 * K)); d = ImageDraw.Draw(m); X = 5.5 * K
    if c in "ñÑ": d.line([(X - 3.2 * K, (y + 2.1) * K), (X - 1.3 * K, (y + 1) * K), (X + 1.3 * K, (y + 2) * K), (X + 3.2 * K, (y + .9) * K)], fill=255, width=round(1.4 * K), joint="curve")
    elif c in "üÜ":
        for s in (-2, 2): d.ellipse((X + (s - 1) * K, (y + .4) * K, X + (s + 1) * K, (y + 2.4) * K), fill=255)
    else: d.polygon([(X + .6 * K, y * K), (X + 3 * K, y * K), (X + .5 * K, (y + 2.8) * K), (X - 1.1 * K, (y + 2.8) * K)], fill=255)
    return ImageChops.lighter(g, m.resize((12, 21), Image.BOX).point(lambda v: min(3, (v + 50) // 85)))

def glifo(c):
    """12 x 21: ARR filas de acento, 14 de letra y 3 de lo que baja"""
    if c in BASE: return acento(c, glifo(BASE[c]))
    g = Image.new("L", (300, 320)); d = ImageDraw.Draw(g)
    for dx in (0, 1.6, 3.2): x = Image.new("L", g.size); ImageDraw.Draw(x).text((90 + dx, 100 - T0), c, font=F, fill=255); g = ImageChops.lighter(g, x)
    d = ImageDraw.Draw(g); n = round(1.9 / E)
    if c == "0":                                         # con barra: en los indicativos no se confunde con la O
        a, b, y, z = *[g.getbbox()[i] for i in (0, 2)], 100, 100 + B0 - T0; d.line((a + .32 * (b - a), z - .27 * (z - y), a + .68 * (b - a), y + .27 * (z - y)), fill=255, width=round(1.3 / E))
    if c == "I":                                         # con remates, para que no parezca una l ni un 1
        a, _, b, _ = g.getbbox(); m = (a + b) // 2; w = round(3.6 / E)
        d.rectangle((m - w, 100, m + w, 100 + n - 2), fill=255); d.rectangle((m - w, 100 + B0 - T0 - n + 2, m + w, 100 + B0 - T0), fill=255)
    x0, _, x1, _ = g.getbbox(); w = max(2, min(11 if c in "MWmw@%" else 10, round((x1 - x0) * E)))
    y0 = 100 - round(ARR / E); g = g.crop((x0, y0, x1, y0 + round(21 / E))).resize((w * K, 21 * K), Image.LANCZOS)
    o = Image.new("L", (12 * K, 21 * K)); o.paste(g, ((11 - w + (c in "MWmw")) // 2 * K, 0))
    if c in "()[]{}|/\\$@Qj,;_":                          # estas, encogidas o subidas hasta caber en las 14 filas
        _, a, _, b = o.getbbox(); a1 = max(a, ARR * K); h = min(b - a, 18 * K - a1); h = b - a if c in ",;_" else h; q = o.crop((0, a, 12 * K, b)).resize((12 * K, h), Image.LANCZOS)
        if c != "j": o = Image.new("L", o.size); o.paste(q, (0, 18 * K - h if c in ",;_" else a1))
    o = o.resize((12, 21), Image.BOX).point(lambda v: min(3, (v + 50) // 85))
    if c not in "gjpqy": o.paste(0, (0, ARR + 14, 12, 21))       # nada fuera de la celda: las apps borran 14 filas
    o.paste(0, (0, 0, 12, ARR)); return o

def main():
    bits, pos, filas = bytearray(), [], []
    for c in LETRAS:
        g = glifo(c); _, y0, _, y1 = g.getbbox(); pos.append(len(bits)); filas.append(y0 << 5 | y1 - y0 if y0 < 8 else 7 << 5 | y1 - 7); y0 = min(y0, 7)
        for y in range(y0, y1):
            v = 0
            for x in range(12): v = v << 2 | g.getpixel((x, y))
            bits += v.to_bytes(3, "big")
    raros = [ord(c) for c in LETRAS[94:]]
    o = f"""/* SPDX-License-Identifier: CC0-1.0 - hecho con herramientas/letra_apps.py: Aileron, de Sora Sagano (CC0) */
#define L2_ARR {ARR}
static const uint8_t l2_raras[] = {{ {', '.join(map(str, raros))} }};      /* tras las 94 del ASCII, en Latin-1 */
static const uint16_t l2_pos[] = {{ {', '.join(map(str, pos))} }};
static const uint8_t l2_filas[] = {{ {', '.join(map(str, filas))} }};      /* tres bits: la primera fila; cinco: cuantas */
static const uint8_t l2_bits[] = {{ {', '.join(map(str, bits))} }};        /* doce puntos de cuatro grises por fila */
"""
    (Path(__file__).resolve().parents[1] / "mods/comun/letra2.h").write_text(o, encoding="utf-8", newline="\n"); print(len(bits) + 3 * len(pos), "bytes")
    if len(sys.argv) > 1:
        im = Image.new("RGB", (474, 140), (12, 16, 20))
        for j, s in enumerate(["BLOQUES SERPIENTE RANA 0123456789 MW", "CQ CQ DE EA2OY -15dB +20Hz LETRAS 2/40", "Toca un tema. ¿Pulsa GRUPOS /4?% ÁÉÍÑÓ", "abcdefghijklmnopqrstuvwxyz áéíóúñü@", "IIII lili O0O0 Il1 (a) [b] {c} <> = \"&#"]):
            for i, c in enumerate(s):
                if c != " ": im.paste((230, 230, 230), (3 + 12 * i, 4 + 27 * j), glifo(c).point(lambda v: v * 85))
        im.resize((1422, 420), 0).save(sys.argv[1])
main()
