# SPDX-License-Identifier: GPL-2.0-only
"""La IC-7300 emulada, con firmware oficial, instala work/out/mod.dat desde la SD con su propio menu.
    base/venv/Scripts/python herramientas/probar_actualizacion.py
Comprueba: cara A identica, cara B = mod.dat, EEPROM (ajustes y calibracion), y que un corte de luz a mitad de la
escritura deja la radio arrancando con el firmware oficial. Unos 6 minutos."""
import sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import probar_navtex as p
from emu_unicorn import run7300
from emu_unicorn.gui import shown as frame
from emu_unicorn.run import insert_sd
from tools.ic7300dat import format as F
from tools.rza1h.fat32 import Fat32
from tools.rza1h.machine import SpibscFlash

# sin tiempos de espera de la memoria: lo escrito es lo mismo y se tarda mucho menos
SpibscFlash.PROGRAM_S, SpibscFlash.ERASE_S = 0.0, {k: 0.0 for k in SpibscFlash.ERASE_S}
d = p.DEST / "actualizacion"; d.mkdir(parents=True, exist_ok=True)
of = F.parse((p.RAIZ / "firmware/7300_143.dat").read_bytes())
datos = (p.OUT / "mod.dat").read_bytes(); mod = F.parse(datos).main
eep0 = bytes((p.EMU / "work/ic7300/eeprom_after_init.bin").read_bytes())
CARA, ESTADO = 0x20390398, 0x2039030F
t0 = time.time()
paso = lambda *a: print(f"[{time.time() - t0:4.0f} s]", *a, flush=True)


def radio(img, eep):
    m = run7300.machine(img)
    m.bus.riic[2].targets.memory[0x50] = bytearray(eep)
    run7300.power_on_at_standby(m)
    return m


m = radio(F.main_flash_image(of, "ab", "a"), eep0)
(d / "sd.img").unlink(missing_ok=True)
card = insert_sd(m, d / "sd.img", 1 << 30)
Fat32.open(card.image).write_file("IC-7300/7300MOD.DAT", datos)
u8 = lambda a, m=m: m.uc.mem_read(a, 1)[0]
ms = lambda n: m.run(int(n * 400_000))
flash = lambda: bytes(m.uc.mem_read(0x18000000, 0x1000000))
eeprom = lambda: bytes(m.bus.riic[2].targets.memory[0x50])
fotos = [0]


def toca(x, y, dur=120, luego=700):
    run7300.touch(m, x, y, True); ms(dur); run7300.touch(m, x, y, False); ms(luego)
    fotos[0] += 1
    im = frame(m)
    if im: im.save(d / f"{fotos[0]:02}.png")


m.run(3_000_000_000)
v = m.bus.front.table[13]
run7300.front_set(m, {13: v | 8}); ms(120); run7300.front_set(m, {13: v}); ms(700)     # MENU
antes, eep1 = flash(), eeprom()
# SET, pagina 2, tarjeta SD, pagina 2, actualizar, bajar x2, Si, No guardar ajustes, el archivo
for x, y in ((400, 150), (448, 150), (200, 117), (448, 150), (200, 117), (448, 150), (448, 150), (220, 244),
             (370, 191), (200, 55)):
    toca(x, y)
ms(1500)
m.after_reset.append(run7300.power_on_at_standby)
run7300.touch(m, 220, 244, True)                                                      # Si, mantenido 1,5 s
paso("escribiendo")
medio, n = None, 0
ojo = next(i for i in range(0x4B0000, 0x4C0000) if mod[F.SIDE_B_FROM + i - 0x400000] not in (antes[i], 0xFF))      # un octeto que cambie, a media escritura
while time.time() - t0 < 560 and not m.resets:
    ms(5); n += 1
    if n == 300: run7300.touch(m, 220, 244, False)
    if medio is None and u8(0x18000000 + ojo) == mod[F.SIDE_B_FROM + ojo - 0x400000]:
        medio = flash(); reg = list(m.bus.spibsc.log)
        paso("copia de un corte a mitad: marca", medio[0x7F0000:0x7F0010].hex())
    if not m.resets: reg = list(m.bus.spibsc.log)
donde = [x[1] for x in reg]
arranque = [q for q in donde if q < 0x10000]
ult_b = max(i for i, x in enumerate(donde) if 0x400000 <= x < 0x7F0000)
marca = [i for i, x in enumerate(donde) if x >= 0x7F0000 and reg[i][0] == "program"]
paso("reinicio", [hex(r[1]) for r in m.resets])
while time.time() - t0 < 620 and not (u8(ESTADO) == 1 and m.bus.gpu.total >= 9874):
    ms(100)
ms(1500)
x, e = flash(), eeprom()
im = frame(m)
if im: im.save(d / "99_arranca_la_nuestra.png")
n = len(mod) - F.SIDE_B_FROM
r = {"arranca en la cara B": u8(CARA) == 0,
     "nada escrito en el arranque": not arranque,
     "cara A identica": x[:0x400000] == antes[:0x400000],
     "cara B = mod.dat": x[0x400000:0x400000 + n] == mod[F.SIDE_B_FROM:],
     "la marca se escribe la ultima": bool(marca) and marca[0] > ult_b,
     "resto igual": x[0x650000:0x7F0000] == antes[0x650000:0x7F0000] and x[0x800000:] == antes[0x800000:]}
dif = [i for i in range(len(e)) if e[i] != eep1[i]]
print("EEPROM: bytes distintos tras actualizar:", len(dif), [hex(i) for i in dif[:40]], "de", len(e))
if medio:
    c = radio(medio, eep1); c.run(3_000_000_000)
    r["corte a mitad: arranca la oficial"] = u8(CARA, c) == 1 and u8(ESTADO, c) == 1 and c.bus.gpu.total >= 9874
else:
    r["corte a mitad: arranca la oficial"] = False
for k, b in r.items(): print(f"  {k}: {b}")
print("RESULTADO:", "PASS" if all(r.values()) else "FAIL")
