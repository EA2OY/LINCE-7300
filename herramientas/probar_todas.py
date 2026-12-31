# SPDX-License-Identifier: GPL-2.0-only
"""Todas las apps juntas en la SD: se abren una tras otra desde la lista, dos vueltas, sin apagar la radio.
    base/venv/Scripts/python herramientas/probar_todas.py [work/out]
Comprueba que cada una arranca con su memoria despues de cerrarse la anterior. Capturas en work/prueba/todas/."""
import re, sys
from PIL import Image
from radio_app import Radio
OUT = sys.argv[1] if len(sys.argv) > 1 else "work/out"
MARCAS = {"ft8": "ft8.voice_ready", "navtex": "navtex.on", "morse": "morse.on", "juegos": "juegos.on", "panel_y": "paneles.on", "panel_k": "paneles.on", "panel_x": "paneles.on", "panel_i": "paneles.on", "antena": "antena.on", "archivos": "marco.on", "emula": "marco.on", "coches": "marco.on", "doom": "marco.on", "wxfax": "marco.on", "logbook": "marco.on", "dxmap": "marco.on", "fonia": "marco.on", "audiolab": "marco.on", "escaner": "marco.on", "aprs": "marco.on", "selcal": "marco.on", "reloj": "marco.on", "hell": "marco.on", "neogeo": "marco.on", "cluster": "marco.on", "linceweb": "marco.on", "navegador": "marco.on", "lq": "ft8.voice_ready"}
import tomllib; from pathlib import Path
def _orden(p): return tomllib.loads((p / "module.toml").read_text(encoding="utf-8"))["launcher"]["order"]
APPS = [(p.name, MARCAS.get(p.name, p.name + ".ready")) for p in sorted((p.parent for p in (Path(__file__).resolve().parents[1] / "mods").glob("*/module.toml")), key=_orden)]      # como salen en la lista
r = Radio("FT8.ICM", "ic__log", "todas", OUT, todas=True)
r.pon_hora(8, 30)
mal, primera = [], True
r.foto("lista_1")
r.toca(449, 162); r.ms(300); r.foto("lista_2")
r.toca(449, 247); r.ms(500)
for vuelta in (1, 2):
    for i, (n, marca) in enumerate(APPS):
        r.lista()
        pag = lambda: r.u32(r.R["ic__launch_page"])
        for _ in range(10):
            if pag() == i // 4: break
            r.toca(449, 162)
        antes = len(r.log())
        r.toca(200, 50 + 62 * (i % 4))
        for _ in range(200):
            if marca in r.log()[antes:]: break
            r.ms(50)
        r.ms(800)
        for _ in range(12):                                   # que ademas se vea: abajo, sin app, la pantalla es negra
            r.foto("mira"); im = Image.open(r.dest / "mira.png").convert("L").crop((0, 152, 480, 272))
            visto = sum(im.histogram()[60:]) > 150 or im.getextrema()[0] > 0
            if visto: break
            r.ms(400)
        t = r.log()[antes:]
        ok = visto and marca in t and not re.search(r"no_mem|sin.memoria|fail|alloc.*=00000000", t, re.I)
        r.paso("bien:" if ok else "MAL:", "vuelta", vuelta, n, "" if visto else "NO SE VE")
        if not ok: mal.append((vuelta, n)); print(t)
        if vuelta == 1: r.foto(n)
print("RESULTADO: todas", "FAIL" if mal else "PASS", mal)
