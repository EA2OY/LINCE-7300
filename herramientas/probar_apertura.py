# SPDX-License-Identifier: GPL-2.0-only
"""Una app que arranca con la lista de apps aun en pantalla: su primera peticion de pantalla falla y tiene que repetirla.
    base/venv/Scripts/python herramientas/probar_apertura.py [carpeta_compilacion] [app...]
Se fuerza: a las tres primeras llamadas de la app a ic_overlay_open se les contesta 0. Despues, la app se tiene que ver."""
import sys, tomllib
from pathlib import Path
from PIL import Image
from radio_app import Radio                       # antes que unicorn: elige cual
from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0
R = Path(__file__).resolve().parents[1]
OUT = Path(sys.argv[1] if len(sys.argv) > 1 else "work/out")


class Niega(Radio):
    niega = 0
    def lista(self):
        super().lista()
        abre = self.R["ic_overlay_open"] & ~1
        fin = max(v for v in self.R.values() if v >> 20 == abre >> 20)  # las apps van detras del cargador
        def nones(uc, dire, tam, _):
            lr = uc.reg_read(UC_ARM_REG_LR)
            if self.niega < 3 and lr > fin:                                 # las del cargador, que pasen
                self.niega += 1
                uc.reg_write(UC_ARM_REG_R0, 0); uc.reg_write(UC_ARM_REG_PC, lr)
        self.m.uc.hook_add(UC_HOOK_CODE, nones, begin=abre, end=abre)


mal = []
for a in sys.argv[2:] or sorted(p.parent.name for p in (R / "mods").glob("*/module.toml")):
    icm = {"coches": "RACING", "neogeo": "EMUNEO"}.get(a, a.upper()) + ".ICM"
    r = Niega(icm, "ic__mod_delta", f"apertura_{a}", str(OUT))
    r.ms(5000); r.foto("despues")
    im = Image.open(r.dest / "despues.png").convert("L").crop((0, 152, 480, 272))
    visto = sum(im.histogram()[60:]) + 480 * 120 // 100 * (im.getextrema()[0] > 0)
    ok = r.niega >= 1 and visto > 150
    r.paso("bien:" if ok else "MAL:", a, "veces que se le nego", r.niega, "puntos", visto)
    if not ok: mal.append(a)
print("RESULTADO: apertura", "FAIL" if mal else "PASS", mal)
