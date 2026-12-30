# SPDX-License-Identifier: GPL-3.0-only
"""El mapa del mundo y la tabla de paises de LOGBOOK y DX-MAP: mods/comun/mundo.h
    base/venv/Scripts/python herramientas/mundo_datos.py
Tierra: Natural Earth, 1:50m (dominio publico). Paises: cty.dat, de AD1C (MIT). Los dos, en base/fuentes, que no va a Git.
La tierra son 720 x 360 casillas de medio grado, por filas de norte a sur y de -180 a 180: tiradas alternas de mar y tierra (0 a 254; 255 sigue)."""
import json, re, struct
from pathlib import Path
from PIL import Image, ImageDraw
import numpy as np
R = Path(__file__).resolve().parents[1]; F = R / "base/fuentes"
K = 8; W, H = 720, 360
im = Image.new("L", (W * K, H * K)); d = ImageDraw.Draw(im); pol = []
for f in json.loads((F / "naturalearth/ne_50m_land.geojson").read_text(encoding="utf-8"))["features"]:
    g = f["geometry"]
    for p in (g["coordinates"] if g["type"] == "MultiPolygon" else [g["coordinates"]]):
        pol.append(p)
        P = lambda r: [((x + 180) * 2 * K, (90 - y) * 2 * K) for x, y in r]
        d.polygon(P(p[0]), fill=255)
        for h in p[1:]: d.polygon(P(h), fill=0)
a = np.asarray(im, dtype=np.float32).reshape(H, K, W, K).mean((1, 3)) / 255 > .45
for p in pol:                                            # las islas pequenas, al menos una casilla
    x = [q[0] for q in p[0]]; y = [q[1] for q in p[0]]
    c = min(W - 1, int((sum(x) / len(x) + 180) * 2)), min(H - 1, int((90 - sum(y) / len(y)) * 2))
    if max(x) - min(x) < 3 and max(y) - min(y) < 3 and not a[max(0, c[1] - 1):c[1] + 2, max(0, c[0] - 1):c[0] + 2].any(): a[c[1], c[0]] = 1
rle, n, v = [], 0, 0
for b in a.reshape(-1).astype(int).tolist() + [-1]:
    if b == v: n += 1; continue
    while n >= 255: rle.append(255); n -= 255
    rle.append(n); v = b; n = 1
s = 0
E = []
def hsh(t):
    h = 2166136261
    for c in t.encode("latin1", "replace")[:23]: h = (h ^ c) * 16777619 & 0xFFFFFFFF
    return h
for b in (F / "cty/cty.dat").read_text(encoding="latin1").replace("\r", "").split(";"):
    q = [x.strip() for x in b.strip("\n").split("\n")[0].split(":")]
    if len(q) < 8: continue
    E.append((hsh(q[0]), round(float(q[4]) * 100), round(-float(q[5]) * 100), round(-float(q[6]) * 4), "EU NA SA AF AS OC AN".split().index(q[3]), int(q[1]), int(q[2]), q[0]))
E.sort(); assert len({e[0] for e in E}) == len(E)
o = "/* SPDX-License-Identifier: GPL-3.0-only - Hecho con herramientas/mundo_datos.py. Tierra: Natural Earth (dominio publico). Paises: cty.dat, AD1C (MIT) */\n#include <stdint.h>\n"
o += "#ifdef MUNDO_TIERRA\nstatic const uint8_t TIERRA[%d] = {\n" % len(rle) + "".join(",".join(map(str, rle[i:i + 60])) + ",\n" for i in range(0, len(rle), 60)) + "};\n#endif\n"
o += "/* fnv1a del nombre de CTY.BIN; grados por 100; hora local menos UTC, en cuartos; continente, zonas CQ e ITU */\ntypedef struct { uint32_t h; int16_t la, lo; int8_t utc; uint8_t con, cq, itu; } Pais;\n#define N_PAIS %du\nstatic const Pais PAISES[N_PAIS] = {\n" % len(E)
o += "".join("{%du,%d,%d,%d,%d,%d,%d},%s" % (*e[:7], "\n" if i % 6 == 5 else "") for i, e in enumerate(E)) + "\n};\n"
(R / "mods/comun/mundo.h").write_text(o, encoding="ascii", newline="\n")
print(len(rle), "octetos de tierra;", len(E), "paises;", round(a.mean() * 100, 1), "%")
Image.fromarray((a * 255).astype("uint8")).save(R / "work/mundo.png")
