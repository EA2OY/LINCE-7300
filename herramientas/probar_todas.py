# SPDX-License-Identifier: GPL-2.0-only
"""Las once apps juntas en la SD: se abren una tras otra desde la lista, dos vueltas, sin apagar la radio.
    base/venv/Scripts/python herramientas/probar_todas.py [work/out]
Comprueba que cada una arranca con su memoria despues de cerrarse la anterior. Capturas en work/prueba/todas/."""
import re, sys
from radio_app import Radio
OUT = sys.argv[1] if len(sys.argv) > 1 else "work/out"
APPS = [("ft8", "ft8.voice_ready"), ("texto", "texto.ready"), ("js8", "js8.ready"), ("imagen", "imagen.ready"), ("wspr", "wspr.ready"), ("jtty", "jtty.ready"), ("navtex", "navtex.on"), ("morse", "morse.on"), ("juegos", "juegos.on"), ("paneles", "paneles.on"), ("antena", "antena.on")]      # como salen en la lista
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
        for _ in range(4):
            if pag() == i // 4: break
            r.toca(449, 162)
        antes = len(r.log())
        r.toca(200, 50 + 62 * (i % 4))
        for _ in range(200):
            if marca in r.log()[antes:]: break
            r.ms(50)
        r.ms(800)
        t = r.log()[antes:]
        ok = marca in t and not re.search(r"no_mem|sin memoria|fail|alloc.*=00000000", t, re.I)
        r.paso("bien:" if ok else "MAL:", "vuelta", vuelta, n)
        if not ok: mal.append((vuelta, n)); print(t)
        if vuelta == 1: r.foto(n)
print("RESULTADO: todas", "FAIL" if mal else "PASS", mal)
