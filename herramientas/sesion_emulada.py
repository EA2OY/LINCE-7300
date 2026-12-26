# SPDX-License-Identifier: GPL-2.0-only
"""Radio emulada que se maneja paso a paso: ejecuta los archivos .py que se dejan en una carpeta y escribe su salida.
    base/venv/Scripts/python herramientas/sesion_emulada.py CARPETA oficial|flash.bin [archivo=ruta_en_la_SD ...]
Variables para esos archivos: m (maquina), toca(x,y), tecla(byte,bit,ms), foto(nombre), ms(n), u8, u32, fs()."""
import contextlib, io, sys, time, traceback
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import probar_navtex as p
from emu_unicorn import run7300
from emu_unicorn.gui import shown as frame
from emu_unicorn.run import insert_sd
from tools.ic7300dat import format as F
from tools.rza1h.fat32 import Fat32

d = Path(sys.argv[1])
img = (F.main_flash_image(F.parse((p.RAIZ / "firmware/7300_143.dat").read_bytes()), "ab", "a")
       if sys.argv[2] == "oficial" else (p.RAIZ / sys.argv[2]).read_bytes())
m = run7300.machine(img)
m.bus.riic[2].targets.memory[0x50] = bytearray((p.EMU / "work/ic7300/eeprom_after_init.bin").read_bytes())
(d / "sd.img").unlink(missing_ok=True)
card = insert_sd(m, d / "sd.img", 1 << 30)
fs = lambda: Fat32.open(card.image)
for x in sys.argv[3:]:
    a, b = x.split("=")
    fs().write_file(b, (p.RAIZ / a).read_bytes())
u8 = lambda a: m.uc.mem_read(a, 1)[0]
u32 = lambda a: int.from_bytes(m.uc.mem_read(a, 4), "little")


def ms(n):
    """Tiempo de la radio (vale tambien apagada, cuando su contador se para)."""
    m.run(int(n * 400_000))


def toca(x, y, dur=120, luego=600):
    run7300.touch(m, x, y, True); ms(dur); run7300.touch(m, x, y, False); ms(luego)


def tecla(byte, bit, dur=120, luego=600):
    v = m.bus.front.table[byte]
    run7300.front_set(m, {byte: v | bit}); ms(dur); run7300.front_set(m, {byte: v}); ms(luego)


def foto(n):
    frame(m).save(d / f"{n}.png")


run7300.power_on_at_standby(m)
m.run(2_400_000_000)
ns = dict(globals())
print("lista", flush=True)
while not (d / "fin").exists():
    for c in sorted(d.glob("*.py")):
        s = io.StringIO()
        with contextlib.redirect_stdout(s):
            try:
                exec(c.read_text(encoding="utf-8"), ns)
            except Exception:
                traceback.print_exc(file=s)
        c.rename(c.with_suffix(".hecho"))
        c.with_suffix(".txt").write_text(s.getvalue(), encoding="utf-8")
    time.sleep(0.2)
