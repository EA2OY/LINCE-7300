# SPDX-License-Identifier: GPL-2.0-only
"""Prueba en el emulador: abrir de nuevo la lista (QUICK mantenido), tocar NAVTEX y ver que la app se cierra.
Parte de la instantanea que deja herramientas/diag_audio.py."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.argv = [sys.argv[0], "nada"]
import probar_navtex as p, subprocess
from emu_unicorn import run7300
from emu_unicorn.gui import shown as frame
from PIL import ImageChops
def simbolos(elf):
    o = subprocess.run([str(p.RAIZ / "base/arm/bin/arm-none-eabi-nm"), str(elf)], capture_output=True, text=True, check=True).stdout
    return {l.split()[-1]: int(l.split()[0], 16) for l in o.splitlines() if len(l.split()) == 3}
M, R = simbolos(p.OUT / "obj/module.elf"), simbolos(p.OUT / "obj/resident.elf")
m = run7300.machine((p.OUT / "flash_a.bin").read_bytes()); m.load_snapshot(p.RAIZ / "work/diag/app.snap")
u32 = lambda a: int.from_bytes(m.uc.mem_read(a, 4), "little")
def ms(n):
    f = u32(p.MS) + n
    while u32(p.MS) < f: m.run(20_000_000)
p.DEST.mkdir(parents=True, exist_ok=True)
antes = u32(M["nv_on"]); abierta = frame(m)
v = m.bus.front.table[13]
run7300.front_set(m, {13: v | 0x40}); ms(1200); run7300.front_set(m, {13: v}); ms(500)
run7300.touch(m, 200, 50, True); ms(120); run7300.touch(m, 200, 50, False); ms(1500)
desp = u32(M["nv_on"]); cerrada = frame(m); cerrada.save(p.DEST / "5_cerrada.png")
run7300.dial(m, 5); ms(500); frame(m).save(p.DEST / "6_dial.png")
zona = lambda i: i.crop((0, 152, 480, 272))
vacia = zona(cerrada).getextrema() == ((0, 0),) * 3      # sin espectro, la radio deja negra esa zona
ventana = ImageChops.difference(zona(abierta), zona(cerrada)).getbbox() is not None
print("nv_on antes/despues", antes, desp, "\n" + bytes(m.uc.mem_read(R["ic__log"] + 8, u32(R["ic__log"] + 4))).decode("ascii", "replace")[-160:])
print("ventana visible antes:", ventana, " zona limpia despues:", vacia)
print("RESULTADO:", "PASS" if (antes, desp) == (1, 0) and vacia and ventana else "FAIL")
