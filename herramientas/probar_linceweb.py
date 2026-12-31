# SPDX-License-Identifier: GPL-2.0-only
"""LINCE WEB en la radio emulada, con un ESP32 de mentira. probar_linceweb.py [red|hora|version] [carpeta]"""
import sys
from radio_app import Radio
from esp32_falso import Esp32
q = sys.argv[1] if len(sys.argv) > 1 else "red"
malo = 0
def debe(c, t, *a):
    global malo; malo += not c; print("  ok  " if c else "  MAL ", t, *a, flush=True)
r = Radio("LINCEWEB.ICM", "red_hay", "linceweb_" + q, sys.argv[2] if len(sys.argv) > 2 else "work/c2", [("IC-7300/MODS/BUS.TXT", b"3"), ("IC-7300/LINCE.SET", b"lang=es\r\nmycall=EA2TEST\r\nmygrid=IN91\r\n")])
r.pon_hora(13, 27, 10)                                   # el reloj de la radio, siete minutos mal
e = Esp32(r, hora=1798718400.0 + 1200.4)                 # 12:20:00,4 UTC
r.ms(3500); r.foto("1_estado"); debe(r.var("red_hay") == 2 and r.mem("es", 1)[0] == 1, "encuentra el aparato")
if q == "red":
    r.toca(400, 100); r.foto("2_qr_wifi"); r.toca(180, 15); r.ms(3500); r.foto("3_wifi"); debe(r.var("n_rd") == 3 and r.var("n_gu") == 1, "tres redes y una guardada", r.var("n_rd"), r.var("n_gu"))
    r.toca(100, 141); r.ms(1500); r.foto("4_libre"); debe(e.guardadas == ["CASA", "Playa libre"], "se conecta a la libre", e.guardadas)
    r.toca(300, 15); r.foto("5_ajustes"); r.toca(80, 158); r.ms(800); debe(e.hid == 0, "apaga el teclado"); r.toca(240, 158); r.ms(800); debe(e.sens == 3, "velocidad", e.sens)
    r.toca(420, 15); r.ms(1500); r.foto("6_remoto"); r.toca(426, 65); r.ms(1200); debe(e.mascara == 6, "apaga rigctld", e.mascara)
elif q == "hora":
    r.ms(6000); k = r.var("ho_ver") if "ho_ver" in r.M else None
    r.toca(300, 15); r.ms(400); r.foto("2_en_hora"); print("  ordenes de hora:", sum(o == 0x50 for o, d in e.ordenes))
    r.toca(160, 200); r.ms(1500); r.foto("3_apagada"); print("  BUS.TXT", r.fs().read_file("IC-7300/MODS/BUS.TXT")); debe(r.fs().read_file("IC-7300/MODS/BUS.TXT")[:2] == b"3n", "se guarda", r.fs().read_file("IC-7300/MODS/BUS.TXT"), r.fs().listdir("IC-7300/MODS"))
else:
    e.paginas["api.github"] = b'[{"url": "x", "tag_name": "v0.10-beta", "name": "LINCE"}]'
    r.ms(2500); r.toca(80, 246); r.ms(1500); r.foto("2_version"); debe(r.var("ver_e") == 2, "hay version nueva: 0.10 es mas que 0.9", r.var("ver_e"))
print(r.log()[-400:] if malo else "")
print("RESULTADO:", "FAIL" if malo else "PASS")
