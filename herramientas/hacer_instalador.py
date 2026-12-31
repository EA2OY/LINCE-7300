# SPDX-License-Identifier: GPL-2.0-only
"""Crea work/LINCE-7300-<version>.zip: el instalador para quien no quiera compilar. Lleva solo lo nuestro, nada de Icom.
    base/venv/Scripts/python herramientas/hacer_instalador.py VERSION     (despues de compilar en work/out)
Falla si las fuentes no estan en un commit, si un cambio repite el byte de Icom o si algo coincide con su firmware."""
import hashlib, json, re, struct, subprocess, sys, zipfile
from pathlib import Path
R = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(R / "base/ic705-emulator"))
from tools.ic7300dat import format as F
VER, OUT, INS = sys.argv[1], R / "work/out", R / "herramientas/instalador"
sha = lambda b: hashlib.sha256(b).hexdigest().upper()
git = lambda *a: subprocess.run(["git", "-C", str(R), *a], capture_output=True, text=True, check=True).stdout.strip()
if git("status", "--porcelain", "--", "mods", "parches", "herramientas/instalador"):
    sys.exit("hay fuentes sin guardar en un commit: lo publicado tiene que corresponder a un commit (GPL)")
stock, mod = (R / "firmware/7300_143.dat").read_bytes(), (OUT / "mod.dat").read_bytes()
da, db = F.parse(stock), F.parse(mod)
pa, pb = da.program(), db.program()
pay = json.loads((OUT / "report.json").read_text(encoding="utf-8"))["payload"]
ini = int(pay["start"], 16) - F.PROGRAM_LOAD
fin = ini + pay["limit"]
while pb[fin - 1] == 0xFF:
    fin -= 1
assert len(pa) == len(pb) and set(pa[ini:fin]) == {255}, "la zona del cargador no esta vacia en el oficial"
cambios, i = [(ini, pb[ini:fin])], 0
while i < len(pa):                              # fuera de esa zona, solo los bytes que cambian
    if pa[i] != pb[i] and not ini <= i < fin:
        j = i
        while pa[j] != pb[j] and not ini <= j < fin:
            j += 1
        cambios.append((i, pb[i:j])); i = j
    else:
        i += 1
lince = b"LNC1" + struct.pack("<I", len(cambios)) + b"".join(struct.pack("<II", a + F.PROGRAM_LOAD, len(b)) + b for a, b in cambios)
apps = {f"MODS/{p.name}": p.read_bytes() for p in sorted((OUT / "MODS").iterdir())} | {"JS8.BIN": (R / "mods/js8/JS8.BIN").read_bytes(), "COCHES.BIN": (R / "mods/coches/COCHES.BIN").read_bytes(), "DOOM.BIN": (R / "mods/doom/DOOM.BIN").read_bytes(), "FT8/CTY.BIN": (R / "mods/ft8/CTY.BIN").read_bytes()}      # el diccionario de JS8, al lado de mod.dat

# nada de Icom: ningun trozo de 16 bytes (que no sea relleno) esta en su firmware
imagenes = [stock, pa, *(da.part_image(n) for n in F.PARTS)]
def cuenta(t, k):                               # 1, 2, 3... en 32 bits, empiece donde empiece
    n = int.from_bytes(t[k:k + 4], "little")
    return 0 < n < 65536 and t == struct.pack("<6I", *range(n - 1, n + 5))[4 - k:20 - k]
CTCSS = (670, 693, 719, 744, 770, 797, 825, 854, 885, 915, 948, 974, 1000, 1035, 1072, 1109, 1148, 1188, 1230, 1273, 1318, 1365, 1413, 1462, 1514, 1567, 1598, 1622, 1655, 1679,
         1713, 1738, 1773, 1799, 1835, 1862, 1899, 1928, 1966, 1995, 2035, 2065, 2107, 2181, 2257, 2291, 2336, 2418, 2503, 2541)
# pasos del ADPCM de 4 bits, el estandar IMA/DVI (los usan los WAV de la radio, FONIA y ESCANER); los del ADPCM-A del YM2610 (EMULA NEO) son un trozo de la misma serie
IMA = (7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
       724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
       15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767)
PUBLICO = (struct.pack("<50H", *CTCSS), struct.pack("<8I", 2500, 5000, 10000, 25000, 50000, 100000, 250000, 500000),      # tonos normalizados; anchos del espectro, de la guia CI-V de Icom
           bytes(4) + b"RIFF" + bytes(4) + b"WAVE", b"You can transmit",
           struct.pack("<32H", *(1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577, 0, 0)),   # distancias de DEFLATE (RFC 1951), para los PNG
           struct.pack("<33H", *(0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0, 0)),   # y sus longitudes
           bytes((16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15, 0)),                           # y el orden de sus codigos
           b"0123456789ABCDEF" + bytes(8), bytes(12) + struct.pack("<8H", 1, 2, 3, 4, 5, 7, 9, 13),                  # las cifras de red.inc; y las distancias de DEFLATE con los ceros de delante (NAVEGADOR). Miradas el 31-12-2026
           bytes(4) + struct.pack("<89H", *IMA),
           struct.pack("<12H", 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334),                             # dias del ano antes de cada mes (DX MAP)
           struct.pack("<6I", 1, 10, 100, 1000, 10000, 100000),                                                    # potencias de diez (APRS). Estas tres filas, miradas el 30-12-2026
           bytes.fromhex("0506060606070707080808080909090a"))                                                # una rampa de la tabla de oscurecer colores de CARRERAS (coches_datos.py). Antes: cabecera de un WAV y una frase de la ayuda de PANELES. Mirados uno a uno el 26 y el 27-12-2026
comun = lambda t: any(t in q for q in PUBLICO) or all(y - x == 1 for x, y in zip(t, t[1:])) or t.lower() == b"0123456789abcdef" or any(cuenta(t, k) for k in range(4))    # numeros seguidos y cifras: de nadie
trozos = set()
for im in imagenes:
    for d in range(0, len(im) - 15, 4):
        trozos.add(im[d:d + 16])
mal = 0
for n, b in {"lince.bin": lince, **apps}.items():
    hay = [k for k in range(len(b) - 15) if len(set(b[k:k + 16])) > 5 and not comun(b[k:k + 16]) and b[k:k + 16] in trozos]
    if hay:
        mal += len(hay)
        print(f"{n}: {len(hay)} coincidencias; {[(hex(k), b[k:k + 16].hex()) for k in hay[:12]]}")
fuera = sum(len(b) for _, b in cambios[1:])
print(f"cargador {fin - ini} bytes; {len(cambios) - 1} retoques, {fuera} bytes; coincidencias con el firmware de Icom: {mal}")
if mal and "--ver" not in sys.argv:
    sys.exit("hay coincidencias: mirarlas una a una (--ver) antes de publicar")

com = git("rev-parse", "HEAD")
ps = (R / "herramientas/compilar.ps1").read_text(encoding="utf-8")
print("commits en compilar.ps1:", re.findall(r"[0-9a-f]{40}", ps))
datos = {"version": VER, "commit": com, "firmware": sha(stock), "resultado": sha(mod),
         "archivos": [{"nombre": n.replace("/", "\\"), "sha256": sha(b)} for n, b in {"lince.bin": lince, **apps}.items()]}
crlf = lambda s: s.replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8")
leeme = (INS / "LEEME.txt").read_text(encoding="utf-8").replace("@VERSION@", VER).replace("@COMMIT@", com).replace("@CARGADOR@", re.search(r"ic_cfw_apps.*?([0-9a-f]{40})", ps, re.S)[1])
arch = {"LEEME.txt": b"\xef\xbb\xbf" + crlf(leeme), "Instalar.cmd": crlf((INS / "Instalar.cmd").read_text(encoding="ascii")),
        "instalar.ps1": crlf((INS / "instalar.ps1").read_text(encoding="ascii")), "datos.json": crlf(json.dumps(datos, indent=1)),
        "lince.bin": lince, **apps, "Manual.pdf": (R / "docs/LINCE-7300-Manual.pdf").read_bytes(), "AVISOS.md": (R / "AVISOS.md").read_bytes()}
for o, d in (("LICENSE", "GPL-3.0.txt"), ("LICENSES/GPL-2.0-only.txt", "GPL-2.0-only.txt"), ("LICENSES/MIT-ic_cfw_apps.txt", "MIT-ic_cfw_apps.txt"), ("mods/ft8/LICENSE-ft8_lib.txt", "MIT-ft8_lib.txt"), ("mods/lq/LICENSE-lq_lib.txt", "MIT-lq_lib.txt"), ("LICENSES/MIT-cty.txt", "MIT-cty.txt"), ("LICENSES/LGPL-2.1-x6100.txt", "LGPL-2.1-x6100.txt")):
    arch["LICENCIAS/" + d] = (R / o).read_bytes()
for q in sorted((R / "base/ic_cfw_apps/third_party").rglob("*")):
    if q.is_file() and re.match(r"(LICEN|COPYING)", q.name, re.I):
        arch["LICENCIAS/" + "-".join(q.relative_to(R / "base/ic_cfw_apps/third_party").parts) + ("" if q.suffix else ".txt")] = q.read_bytes()
z = R / f"work/LINCE-7300-{VER}.zip"
with zipfile.ZipFile(z, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as f:
    for n, b in arch.items():
        f.writestr(zipfile.ZipInfo(f"LINCE-7300-{VER}/{n}", (2026, 12, 30, 0, 0, 0)), b, zipfile.ZIP_DEFLATED)
print(z.name, z.stat().st_size, "bytes", sha(z.read_bytes()))
print("\n".join(sorted(arch)))
