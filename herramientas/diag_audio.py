# SPDX-License-Identifier: GPL-2.0-only
"""Diagnostico del audio. Sin argumentos: abre la app y guarda una instantanea.
Con 'audio': parte de ella, mete unos segundos de NAVTEX, muestra las variables de la app y guarda
el audio de 12 kHz que ha recibido (work/diag/anillo.s16)."""
import subprocess, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import probar_navtex as p
import numpy as np
from emu_unicorn import run7300
from emu_unicorn.run import insert_sd
from tools.rza1h.fat32 import Fat32
from tools.rza1h.ssif import samples_source
D = p.RAIZ / "work/diag"; D.mkdir(exist_ok=True)
SNAP, SDI = D / "app.snap", D / "sd_app.img"
def simbolos(elf):
    o = subprocess.run([str(p.RAIZ / "base/arm/bin/arm-none-eabi-nm"), str(elf)], capture_output=True, text=True, check=True).stdout
    return {l.split()[-1]: int(l.split()[0], 16) for l in o.splitlines() if len(l.split()) == 3}
R, M = simbolos(p.OUT / "obj/resident.elf"), simbolos(p.OUT / "obj/module.elf")
m = run7300.machine((p.OUT / "flash_a.bin").read_bytes())
u32 = lambda a: int.from_bytes(m.uc.mem_read(a, 4), "little")
log = lambda: bytes(m.uc.mem_read(R["ic__log"] + 8, min(u32(R["ic__log"] + 4), 2048))).decode("ascii", "replace")
def ms(n):
    f = u32(p.MS) + n
    while u32(p.MS) < f: m.run(20_000_000)
t0 = time.time()
if len(sys.argv) == 1:
    SDI.unlink(missing_ok=True)
    m.bus.riic[2].targets.memory[0x50] = bytearray((p.EMU / "work/ic7300/eeprom_after_init.bin").read_bytes())
    card = insert_sd(m, SDI, 1 << 30)
    fs = Fat32.open(card.image)
    for f in (p.OUT / "MODS").iterdir(): fs.write_file(f"IC-7300/MODS/{f.name}", f.read_bytes())
    run7300.power_on_at_standby(m); m.run(2_400_000_000)
    while "loader.listed" not in log(): ms(200)
    v = m.bus.front.table[13]
    run7300.front_set(m, {13: v | 0x40}); ms(1200); run7300.front_set(m, {13: v}); ms(400)
    run7300.touch(m, 200, 50, True); ms(120); run7300.touch(m, 200, 50, False)
    while "navtex.ready" not in log(): ms(200)
    ms(300); print("audio activado:", m.uc.mem_read(0x2039038C, 1)[0], "wr:", u32(M["wr"])); m.save_snapshot(SNAP)
    print("instantanea lista", f"{time.time()-t0:.0f} s"); sys.exit()
m.load_snapshot(SNAP)
print("fuente anterior:", m.bus.ssif.sources, "ssif:", type(m.bus.ssif).__name__)
p.activar_audio(m)
m.bus.ssif.sources[0] = samples_source(p.emision(p.MENSAJE, snr_db=30), lead=0)
A, w0 = [], u32(M["wr"])
ring = u32(M["ring"])
while time.time() - t0 < 60:
    ms(250)
    w = u32(M["wr"]); n = min(w - w0, 16384)
    b = np.frombuffer(bytes(m.uc.mem_read(ring, 32768)), "<i2")
    x = b[(np.arange(w - n, w)) % 16384]; A.append(x); w0 = w
    print(f"[{time.time()-t0:3.0f} s] ms={u32(p.MS)} wr=+{n} rms={x.astype(float).std() if n else 0:.0f} " +
          " ".join(f"{k}={u32(M[k])}" for k in ("nv_on", "nv_locked", "nv_chars", "nv_errs", "nv_lost", "nv_snr", "nv_off", "rd")), flush=True)
np.concatenate(A).astype("<i2").tofile(D / "anillo.s16")
