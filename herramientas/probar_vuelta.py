# SPDX-License-Identifier: GPL-2.0-only
"""Vuelta al firmware original manteniendo POWER, en la IC-7300 emulada (cara A oficial, cara B la nuestra).
    base/venv/Scripts/python herramientas/probar_vuelta.py mod|oficial [segundos_pulsado] [sin-sd [corte|apaga]]
mod: arranca en la B, se apaga y se enciende con POWER pulsado: debe reiniciarse sola en la A.
sin-sd: el cargador no llega a reiniciar solo (se queda intentando escribir en la tarjeta), pero la marca ya esta puesta:
corte quita la alimentacion y vuelve a encender: debe salir la oficial (PASS, 24-12-2026). apaga usa POWER: sin resultado en
14 minutos de prueba, no se da por bueno.
oficial: lo mismo con las dos caras oficiales; sirve de referencia (no debe cambiar de cara)."""
import json, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import probar_navtex as p
from emu_unicorn import run7300
from emu_unicorn.run import insert_sd
from tools.ic7300dat import format as F
from tools.rza1h.fat32 import Fat32

caso = sys.argv[1]
seg = float(next((a for a in sys.argv[2:] if a[0].isdigit()), 7))
of = F.parse((p.RAIZ / "firmware/7300_143.dat").read_bytes())
img = bytearray(F.main_flash_image(of, "ab", "b"))
if caso == "mod":
    mod = F.parse((p.OUT / "mod.dat").read_bytes()).main[F.SIDE_B_FROM:]
    img[F.SIDE_B_BASE:F.SIDE_B_BASE + len(mod)] = mod
m = run7300.machine(bytes(img))
m.bus.riic[2].targets.memory[0x50] = bytearray((p.EMU / "work/ic7300/eeprom_after_init.bin").read_bytes())
card = None
if "sin-sd" not in sys.argv:
    d = p.DEST / f"vuelta_{caso}_{seg:g}"
    d.mkdir(parents=True, exist_ok=True)
    (d / "sd.img").unlink(missing_ok=True)
    card = insert_sd(m, d / "sd.img", 1 << 30)
    if caso == "mod":
        for f in (p.OUT / "MODS").iterdir():
            Fat32.open(card.image).write_file(f"IC-7300/MODS/{f.name}", f.read_bytes())
u8 = lambda a: m.uc.mem_read(a, 1)[0]
u32 = lambda a: int.from_bytes(m.uc.mem_read(a, 4), "little")
sim = json.loads((p.OUT / "report.json").read_text())["symbols"]
CARA, ESTADO = 0x20390398, 0x2039030F
LIM = 600 if "sin-sd" not in sys.argv else 2400
t0 = time.time()
paso = lambda *a: print(f"[{time.time() - t0:4.0f} s]", *a, flush=True)
flash = lambda: bytes(m.uc.mem_read(0x18000000, 0x1000000))
estado = lambda: (u8(ESTADO), *((u32(int(sim[k], 16)) for k in ("ic__ss_state", "ic__ss_log")) if caso == "mod" else ()))

run7300.power_on_at_standby(m)
m.run(3_200_000_000)
paso("encendida, cara", "BA"[u8(CARA)], "ms", u32(p.MS), estado())
assert u8(CARA) == 0
m.after_reset.append(run7300.power_on_at_standby)
run7300.power_on_at_standby(m, int(32_000_000 * seg))       # se pulsa en cuanto quede dormida
m.bus.power_key(hold_ticks=32_000_000 * 3 // 2)             # y ahora se apaga: POWER 1,5 s
ant, quieto = None, 0
while time.time() - t0 < LIM and not m.resets:
    a = u32(p.MS)
    m.run(40_000_000)
    e = estado()
    if e != ant:
        paso("ms", a, "estado", e)
        ant = e
    quieto = quieto + 1 if u32(p.MS) == a and e[0] == 1 else 0
    if quieto > 30:
        paso("PARADA: el contador no avanza"); break
    if caso == "oficial" and e[0] == 1 and a > 22000:
        break
    if "sin-sd" in sys.argv and e[1:2] == (2,):
        for _ in range(20): m.run(40_000_000)
        if "corte" in sys.argv:                          # radio nueva con la misma memoria: enchufar y encender
            otra = run7300.machine(flash())
            otra.bus.riic[2].targets.memory[0x50] = bytearray(m.bus.riic[2].targets.memory[0x50])
            m = otra
            run7300.power_on_at_standby(m)
            m.run(3_200_000_000)
            paso("corte de alimentacion y encendido normal")
            break
        if "apaga" in sys.argv:
            paso("se apaga con POWER")
            m.bus.power_key(hold_ticks=32_000_000 * 3 // 2)
            sys.argv.remove("apaga")
if m.resets:
    paso("reinicio", hex(m.resets[-1][1]))
    while time.time() - t0 < LIM + 60 and not (u8(ESTADO) == 1 and m.bus.gpu.total >= 9874):
        m.run(40_000_000)
x = flash()
igual = x[:0x7F0000] == bytes(img[:0x7F0000])
paso("cara", "BA"[u8(CARA)], "memoria interna sin tocar salvo la marca:", igual, "ms", u32(p.MS))
if card and caso == "mod":
    try: print(Fat32.open(card.image).read_file("IC-7300/SIDESW.TXT").decode().strip())
    except Exception as e: print("sin SIDESW:", e)
bien = igual and (u8(CARA) == 1) == (caso == "mod" and seg > 5) and not quieto > 30
print("RESULTADO:", sys.argv[1:], "PASS" if bien else "FAIL")
sys.exit(not bien)
