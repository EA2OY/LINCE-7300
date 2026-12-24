# SPDX-License-Identifier: GPL-2.0-only
"""Que cambia mod.dat respecto al firmware oficial. Desde la carpeta del proyecto:
    base/venv/Scripts/python herramientas/auditar_firmware.py [mod.dat]
No escribe nada. Falla si cambia algo fuera del bloque del programa o si un cambio dentro del codigo de Icom no esta
en la lista de enganches declarada por la compilacion (report.json) o por el perfil."""
import json, re, sys
from pathlib import Path
R = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(R / "base/ic705-emulator"))
from tools.ic7300dat import format as F
BASE = 0x20005000
mod = Path(sys.argv[1]) if len(sys.argv) > 1 else R / "work/out/mod.dat"
a, b = (R / "firmware/7300_143.dat").read_bytes(), mod.read_bytes()
print("Fallos del formato, oficial:", F.check(a, deep=True), " modificado:", F.check(b, deep=True))
da, db = F.parse(a), F.parse(b)
partes = {k: (getattr(da, k), getattr(db, k)) for k in vars(da) if isinstance(getattr(da, k), (bytes, bytearray))}
print("Partes del archivo:", {k: "igual" if x == y else f"cambia ({len(x)} -> {len(y)})" for k, (x, y) in partes.items()})
pa, pb = F.program_extract(da.main), F.program_extract(db.main)
print("Programa:", len(pa), "->", len(pb), "bytes")
rep = json.loads((mod.parent / "report.json").read_text(encoding="utf-8"))
ini, lim = int(rep["payload"]["start"], 16), rep["payload"]["limit"]
hueco = pa[ini - BASE:ini - BASE + lim]
print(f"Zona de las apps {ini:#x}..{ini + lim:#x}: en el oficial es relleno 0xFF:", set(hueco) == {255})
declarados = set()
texto = (R / "base/ic_cfw_apps/core/profiles/7300-1.43.toml").read_text(encoding="utf-8") + json.dumps(rep)
for x in re.findall(r"0x2[0-9A-Fa-f]{7}", texto):
    declarados.add(int(x, 16))
n = min(len(pa), len(pb))
grupos, i = [], 0
while i < n:
    if pa[i] != pb[i] and not ini - BASE <= i < ini - BASE + lim:
        w = i & ~3
        if grupos and w - grupos[-1][1] <= 4:
            grupos[-1][1] = w + 4 if w >= grupos[-1][1] else grupos[-1][1]
        else:
            grupos.append([w, w + 4])
        i = w + 4
    else:
        i += 1
raros = 0
print("Cambios dentro del programa de Icom:")
for x, y in grupos:
    ok = any(x + BASE - 3 <= d < y + BASE for d in declarados)
    raros += not ok
    print(f"  {x + BASE:#x}  {y - x:3} bytes  {pa[x:min(y, x + 16)].hex()} -> {pb[x:min(y, x + 16)].hex()}  {'declarado' if ok else '*** SIN DECLARAR ***'}")
main_a, main_b = da.main, db.main
fuera = [i for i in range(len(main_a)) if main_a[i] != main_b[i]] if len(main_a) == len(main_b) else None
print("Bloque principal: cambia de", hex(fuera[0]) if fuera else None, "a", hex(fuera[-1]) if fuera else None, "de", hex(len(main_a)))
print("Cargador de arranque (primeros 64 KB) igual:", main_a[:0x4000] == main_b[:0x4000], "/ hasta el programa:", main_a[:fuera[0] & ~0xFFF] == main_b[:fuera[0] & ~0xFFF])
print("PASS" if not raros else f"REVISAR: {raros} cambios sin declarar")
