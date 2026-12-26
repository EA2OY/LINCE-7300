# SPDX-License-Identifier: GPL-3.0-only
"""Balizas NCDXF y saltos de banda de la app WSPR, en la IC-7300 emulada.
    base/venv/Scripts/python herramientas/probar_balizas.py balizas|saltos|paginas [carpeta_compilacion] [en]"""
import sys
sys.path.insert(0, "tests")
from radio_app import Radio, np
from test_balizas import turno, C
a = [x for x in sys.argv[2:] if x != "en"]; caso, out, EN = sys.argv[1], (a[0] if a else "work/out"), "en" in sys.argv[2:]; mal = []
arch = [("IC-7300/LINCE.SET", b"lang=" + (b"en" if EN else b"es") + b"\r\nmycall=EA2OY\r\nmygrid=IN91\r\n")]
if caso == "saltos": arch.append(("IC-7300/WSPR.SET", b"bandas_rx=40\r\nbandas_tx=32\r\n"))
r = Radio("WSPR.ICM", "ws_turns", f"balizas_{caso}{'_en' if EN else ''}", out, arch)
r.espera("wspr.ready", 8000)


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def modo(x): r.toca(60, 258); r.ms(700); r.toca(x, 45); r.ms(1500)
def dial(): return r.log()


if caso == "balizas":
    r.pon_hora(5, 12, 1); modo(400); debe(r.var("ws_cal") == 2, "modo balizas"); r.foto("1_sin_banda")
    r.toca(445, 258); r.ms(900); r.toca(100, 60); r.ms(900); r.foto("2_bandas"); r.toca(80, 60); r.ms(1500); debe("menu.banda=00000000" in r.log(), "elige 20 M")
    n = 0
    r.pon_hora(5, 12, 27); r.ms(500)
    while r.var("sec_in") < 30: r.ms(20)
    x = np.concatenate([turno(C[3]) * 0.5, np.zeros(120000), turno(C[5]) * 0.05, turno("CQDE") * 0.3])
    r.suena(np.concatenate([x, np.zeros(24000)]), 0.3, 30); r.ms(8500); r.foto("3_kh6rs"); r.ms(32500); r.foto("4_cuadro")
    d = [v - 256 if v > 127 else v for v in r.mem("bal_db", 90)][:18]; r.paso(d)
    debe(d[3] > 0 and d[5] > -30, "oye KH6RS y VK6RBP"); debe(d[4] == -99 and d[6] == -99, "ni ZL6B, que calla, ni un CQ cualquiera en el turno de JA2IGY"); debe(d[5] < d[3], "la fuerte, mas fuerte")
    r.toca(62 + 23 * 3 + 8, 155 + 18 + 5); r.ms(900); r.foto("5_tocada"); debe(r.var("bal_sel") == 3, "tocar una casilla")
    s = r.fs().read_file("IC-7300/BALIZAS.TXT").decode(); r.paso(s); debe(s.count("\r\n") == 2 and "14100 KH6RS" in s and "BL10 " in s, "BALIZAS.TXT")
    r.toca(312, 258); r.ms(500); r.pon_hora(5, 14, 58); r.ms(3500); debe("wspr.salta=%08x" % 18109000 + "" in r.log(), "salta a 17 M al acabar el ciclo"); r.foto("6_salta")
elif caso == "saltos":
    r.pon_hora(5, 11, 50); r.ms(500); r.toca(312, 258); r.ms(900); r.toca(350, 258); r.ms(2500); debe(r.var("ws_tx") == 1, "activada"); r.foto("1_activada")
    for i in range(40):
        r.ms(500)
        if r.var("voz_estado") == 2 and "wspr.salta" in r.log(): break
    r.ms(12000 if i < 20 else 6000); debe("wspr.salta=%08x" % 7038600 + "" in r.log(), "salta a 40 M"); debe(r.var("ws_tx_n") == 0 and r.var("voz_estado") != 3, "en 40 M no transmite: no esta marcada"); r.foto("2_en_40")
    r.pon_hora(5, 13, 52); r.ms(5500); debe("wspr.salta=%08x" % 14095600 + "" in r.log(), "salta a 20 M"); r.ms(6000); debe(r.var("ws_tx_n") == 1 and r.var("voz_estado") == 3, "en 20 M si transmite"); r.foto("3_en_20")
else:
    r.toca(445, 258); r.ms(900); r.foto("1_menu"); r.toca(350, 180); r.ms(1200); r.foto("2_saltos"); debe(r.var("men_pag") == 8, "pagina de saltos")
    r.toca(80, 70 + 18); r.ms(900); r.toca(400, 88); r.ms(900); r.toca(400, 88); r.ms(1200); r.foto("3_marcadas"); debe(r.var("hop_rx") == 40 and r.var("hop_tx") == 32, "40 oye, 20 oye y emite")
    r.toca(400, 240); r.ms(1200); r.foto("4_resumen"); r.toca(60, 240); r.ms(900); r.toca(60, 240); r.ms(2500); s = r.fs().read_file("IC-7300/WSPR.SET").decode(); debe("bandas_rx=40" in s and "bandas_tx=32" in s, "guardado")
r.paso(" ".join(l for l in r.log().split() if "wspr" in l or "menu" in l)); print("RESULTADO: balizas", caso, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
