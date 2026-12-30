# SPDX-License-Identifier: GPL-2.0-only
"""SELCAL en la radio emulada.  base/venv/Scripts/python herramientas/probar_selcal.py [carpeta] [en]"""
import sys
from pathlib import Path
import numpy as np
from radio_app import Radio
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests")); from test_reloj_selcal import selcal
a = [x for x in sys.argv[1:] if x != "en"]; OUT, EN = (a[0] if a else "work/out"), "en" in sys.argv; mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
r = Radio("SELCAL.ICM", "n_lg", "selcal" + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\n"), ("IC-7300/SELCAL.TXT", b"ABCD EC-ABC A330\r\nbm-gh;Avion de prueba\r\nXX\r\nT2BM CS-XYZ")], ruido=300)
r.pon_hora(8, 30, 15); r.espera("selcal.listo", 8000); r.ms(400); r.foto("vacia")
r.toca(66, 254, 90, 400); r.foto("zonas"); r.toca(150, 18, 90, 500); r.foto("frec"); r.toca(230, 74, 90, 1500); debe(r.var("dl_hz") == 8906000 and r.var("dl_modo") == 1, f"8906 USB: {r.var('dl_hz')}")
C = ["BMGH", "T2BM", "ABCD", "QSFJ", "BMGH"]; z = np.zeros(12000 * 2)
from test_reloj_selcal import LET
ord_ = lambda c: "".join(sorted(c[:2], key=LET.index) + sorted(c[2:], key=LET.index)); C = [ord_(c) for c in C]
d = r.suena(np.concatenate([np.concatenate([selcal(c, 3, 12000), z]) for c in C]), .25); r.ms(1500); r.foto("tono"); r.espera("selcal.codigo", 5000); r.ms(400); r.foto("aviso"); r.ms(d - 1900)
debe(r.var("n_lg") == 4 and r.log().count("selcal.codigo") == 5, f"cuatro codigos, uno repetido: {r.var('n_lg')}"); r.foto("lista"); r.toca(200, 91, 90, 500); r.foto("ficha"); r.tecla(14, 4)
L = r.fs().read_file("IC-7300/LOG/SELCAL.CSV").decode(); debe(L.count("\r\n") == 6 and ",8906,BMGH,Avion de prueba" in L and ",ABCD,EC-ABC A330" in L, "registro: " + L.split("\r\n")[1]); debe(",QSFJ,\r" in L or any(",%s,\r" % c in L for c in C), "sin nombre, vacio"); debe("CS-XYZ" in L, "la ultima linea, sin salto")
r.toca(196, 254, 90, 300); debe(r.mem("cfg", 5)[4] == 0, "AVISO: NO"); r.toca(312, 254, 90, 300); debe(r.var("n_lg") == 0, "borrar"); r.toca(420, 254, 90, 400); r.foto("menu"); r.tecla(14, 4); r.tecla(14, 4); r.ms(2500); debe(r.var("m_on") == 0, "cierra")
print("RESULTADO: SELCAL", "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
