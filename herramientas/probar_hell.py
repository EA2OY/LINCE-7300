# SPDX-License-Identifier: GPL-2.0-only
"""FELD-HELL en la radio emulada.  base/venv/Scripts/python herramientas/probar_hell.py [carpeta] [en]"""
import sys
from pathlib import Path
import numpy as np
from radio_app import Radio
from marco_prueba import teclea
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests")); from test_hell import hell, lee
a = [x for x in sys.argv[1:] if x != "en"]; OUT, EN = (a[0] if a else "work/out"), "en" in sys.argv; mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
r = Radio("HELL.ICM", "desde", "hell" + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=EA1AAA\r\nmygrid=IN80\r\n")], ruido=300)
r.pon_hora(0, 30); r.espera("hell.listo", 8000); r.ms(400)
def gris(ini, fin): b = r.m.uc.mem_read(r.var("he_b"), 65536); return np.array([b[i % 65536] for i in range(ini, fin)], float)
r.toca(260, 254, 90, 400); r.foto("frec"); r.toca(240, 125, 90, 1200); debe(r.var("dl_hz") == 14063000 and r.var("dl_modo") == 1, f"frecuencia {r.var('dl_hz')}")
TX = "CQ CQ DE DL1XYZ DL1XYZ PSE K"; w0 = r.var("he_w"); d = r.suena(hell(TX, 1400, 12000, 1500), .25, 0); r.ms(3000); r.toca(221, 45, 90, 300); t = r.mem("cfg", 8); debe(abs(int.from_bytes(t[6:8], "little") - 1400) <= 10, f"al tocar coge la senal: {int.from_bytes(t[6:8], 'little')} Hz")
r.ms(d - 3300); r.foto("inclinada"); L = lee(gris(w0 + 490 * 4, r.var("he_w")), 17); r.paso("leido:", L); debe("XYZ" in L, "se lee")
for _ in range(15): r.toca(20 if 1 else 119, 254, 60, 60)
r.ms(300); r.foto("recta"); debe(int.from_bytes(r.mem("cfg", 6)[4:6], "little", signed=True) == -15, "inclinacion -0,15 %"); r.toca(180, 254, 90, 400); r.foto("pequena"); r.arrastra(100, 150, 190, 150); r.ms(200); debe(int.from_bytes(r.mem("cfg", 6)[4:6], "little", signed=True) != -15, "arrastrar tambien inclina")
r.toca(440, 254, 90, 400); r.foto("menu"); r.toca(330, 111, 90, 400); debe(r.mem("cfg", 6)[4:6] == b"\0\0", "a cero"); r.toca(180, 254, 90, 300)
r.toca(350, 254, 90, 400); r.foto("textos"); r.toca(300, 48, 90, 600); debe(not r.var("tx_quiere") and "voz.emite" not in r.log(), "sin su indicativo no contesta")
r.toca(350, 254, 90, 400); r.toca(300, 160, 90, 500); teclea(r, "dl1xyz"); r.ms(300); r.toca(350, 254, 90, 400); w1 = r.var("he_w"); r.toca(300, 76, 90, 0); r.espera("voz.emite", 15000); w1 = r.var("he_w"); r.ms(5000); r.foto("tx"); r.espera("hell.tx", 40000); L = lee(gris(w1, r.var("he_w")), 40); r.paso("transmitido:", L); debe("DL1XYZ DE EA1AAA RST 599 599" in L, "sale el informe"); r.ms(600); r.foto("despues")
r.toca(350, 254, 90, 400); r.toca(300, 216, 90, 500); r.foto("apuntar"); r.toca(330, 178, 90, 900); A = r.fs().read_file("IC-7300/LINCELOG.ADI").decode(); r.paso(A.split("\r\n")[-2]); debe("<CALL:6>DL1XYZ" in A and "<MODE:4>HELL" in A and "<QSO_DATE:8>20261223" in A and "<TIME_ON:6>2330" in A, "apuntado, en UTC del dia anterior")
r.toca(350, 254, 90, 400); r.toca(300, 20, 90, 0); r.espera("voz.emite", 15000); 
n = r.log().count("hell.tx"); r.ms(1500); r.toca(200, 150, 90, 900); debe(r.log().count("hell.tx") > n or r.var("voz_estado") != 3, "tocar corta"); r.ms(500); r.tecla(14, 4); r.ms(2500); debe(r.var("m_on") == 0, "cierra")
print("RESULTADO: HELL", "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
