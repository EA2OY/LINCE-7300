# SPDX-License-Identifier: GPL-3.0-only
"""RELOJ, poner en hora la radio con Internet. probar_ponhora.py perdida|bien|noche|sin [carpeta] [en]
perdida: la radio esta en el ano 2000. bien: va en UTC+1, unos minutos mal. noche: el cambio cae en Nochevieja. sin: no hay ESP32"""
import sys
from radio_app import Radio
import probar_navtex as p
from esp32_falso import Esp32
q = sys.argv[1]; a = [x for x in sys.argv[2:] if x != "en"]; OUT, EN = (a + ["work/out"])[0], "en" in sys.argv; malo = 0
def debe(c, t, *x):
    global malo; malo += not c; print("  ok  " if c else "  MAL ", t, *x, flush=True)
r = Radio("RELOJ.ICM", "ph_ve", "ponhora_" + q + ("_en" if EN else ""), OUT, [("IC-7300/MODS/BUS.TXT", b"3"), ("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmygrid=IN91\r\n")])
bcd = lambda b: [v >> 4 << 0 and (v >> 4) * 10 + (v & 15) or v & 15 for v in b]
reloj = lambda: bcd(r.m.uc.mem_read(0x2039031F, 7))      # ano, mes, dia, semana, hora, minuto, segundo
r.pon_hora(*((3, 12, 10, 6, 1, 0) if q == "perdida" else (13, 20, 10, 31, 12, 26) if q != "noche" else (23, 50, 0, 31, 12, 26)))
e = Esp32(r, hora={"noche": 1798757970.4}.get(q, 1798718400.0 + 1175.4)) if q != "sin" else None      # 31-12-2026, 12:19:35 UTC; o 22:59:30
r.ms(3000 if e else 1500); r.foto("1_reloj"); r.toca(177, 246, 90, 1500); r.foto("2_antes"); debe(r.var("ph_ve") == 1, "abre")
if q == "sin": debe(r.var("ut_s") == 0, "sin hora, no hay boton de poner"); r.toca(370, 246, 90, 500); debe(r.var("ph_st") == 0, "y no hace nada")
else:
    if q == "perdida": debe(r.var("ph_huso", True) == 0, "sin fecha buena no inventa la hora local"); r.toca(436, 156, 90, 400)
    debe(r.var("ph_huso", True) == 4, "UTC +1", r.var("ph_huso", True)); antes = reloj(); debe(r.var("ph_st") == 0 and antes == reloj(), "no toca nada antes de pedirlo", antes)
    r.toca(374, 246, 90, 600); r.foto("3_espera"); debe(r.var("ph_st") == 1, "espera al minuto")
    for _ in range(320):
        r.ms(100)
        if r.var("ph_st") != 1: t = e.ahora(); break
    else: t = 0
    r.ms(1500); r.foto("4_hecho"); print("  la radio:", reloj(), "| UTC al ponerla: %.2f" % (t % 86400)); print("  " + "\n  ".join(l for l in r.log().splitlines() if "reloj." in l))
    debe(t and (t % 60) < 1, "en el segundo cero", t % 60); debe(r.var("ph_st") == 4, "la radio lo confirma", r.var("ph_st"))
    x = reloj(); debe(x[:3] + x[4:6] == ([26, 12, 31, 13, 20] if q != "noche" else [27, 1, 1, 0, 0]), "fecha y hora", x)
r.tecla(14, 4); r.ms(300); debe(r.var("ph_ve") == 0, "EXIT vuelve al reloj"); r.foto("5_vuelve")
print("RESULTADO:", "FAIL" if malo else "PASS")
