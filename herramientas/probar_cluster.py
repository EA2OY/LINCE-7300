# SPDX-License-Identifier: GPL-2.0-only
"""DX CLUSTER en la radio emulada, con un ESP32 de mentira. probar_cluster.py [normal|pierde|sin] [carpeta]
normal: telnet y webs, filtros, sintonia y spot; pierde: se pierde una trama de cada cinco; sin: sin aparato, y sin Internet"""
import struct, sys
from radio_app import Radio
from esp32_falso import Esp32
import probar_navtex as p
q = sys.argv[1] if len(sys.argv) > 1 else "normal"
malo = 0
def debe(c, t, *a):
    global malo; malo += not c; print("  ok  " if c else "  MAL ", t, *a, flush=True)
adi = b"<EOH>\r\n<CALL:4>K1JT<FREQ:6>14.025<MODE:2>CW<QSO_DATE:8>20260101<TIME_ON:4>1200<EOR>\r\n<CALL:5>EA8ZZ<FREQ:5>7.074<MODE:3>FT8<QSO_DATE:8>20260101<TIME_ON:4>1200<EOR>\r\n"
r = Radio("CLUSTER.ICM", "n_vis", "cluster_" + q, sys.argv[2] if len(sys.argv) > 2 else "work/c1", [("IC-7300/MODS/BUS.TXT", b"3"), ("IC-7300/LINCE.SET", b"lang=es\r\nmycall=EA2TEST\r\nmygrid=IN91\r\n"), ("IC-7300/FT8LOG.ADI", adi)])
r.pon_hora(13, 20)                                       # hora local; UTC + 1
hora = 1798718400.0 + 1200.4                             # 12:20:00,4 UTC del 31-12-2026
if q == "sin":
    r.ms(3000); r.foto("1_sin_esp"); debe(r.var("red_hay") == 0, "sin aparato lo dice")
    e = Esp32(r, internet=False); r.ms(4000); r.foto("2_sin_internet"); debe(r.var("red_hay") == 1, "con aparato y sin Internet, lo dice")
    e.internet = True; r.ms(7000); debe(r.var("red_hay") == 2, "vuelve Internet"); sys.exit(print("RESULTADO:", "FAIL" if malo else "PASS"))
e = Esp32(r, hora=hora); e.pierde = 5 if q == "pierde" else 0
L = lambda de, f, c, n, h: f"DX de {de + ':':<10}{f:>8}  {c:<13}{n:<31}{h}Z\r\n".encode()
e.telnet["ea4ure.com"] = [b"Bienvenido a EA4URE-2\r\nlogin: ", b"Hola EA2TEST\r\n" + L("EA1ABC", "14025.0", "K1JT", "CQ", "1219") + L("EA5JLX", "7075.9", "GU4WRP", "FT8 -12", "1218") + L("DL1AA", "14195.0", "JA1XYZ", "", "1217") + L("DL1AA", "3795.0", "EA8ZZ", "ssb", "1216")]
e.paginas["pota"] = b'[{"spotId": 1, "activator": "EA1CR/P", "frequency": "7135", "mode": "SSB", "reference": "ES-0123", "spotTime": "2026-12-31T12:19:18", "spotter": "EA4XX", "name": "Monte Alhoya"}, {"spotId": 2, "activator": "W1AW", "frequency": "21044", "mode": "CW", "reference": "US-1", "spotTime": "2026-12-31T10:00:00", "spotter": "K1A", "name": "viejo"}]'
e.paginas["dxsummit"] = b'[{"info": "FT4", "de_call": "MM0HVU-@", "frequency": 21141.2, "time": "2026-12-31T12:15:46", "dx_call": "4X5MZ", "id": 9}]'
e.paginas["wwv.txt"] = b"Solar flux 111 and estimated planetary A-index 20.\nThe estimated planetary K-index at 0300 UTC on 31 December was 3.33.\n"
def modo(): return r.m.uc.mem_read
r.ms(16000 if q == "normal" else 32000); r.foto("1_lista")
debe(("ea4ure.com", b"EA2TEST\r\n") in e.mandado, "entra con el indicativo", e.mandado[:2])
debe(r.var("n_vis") == 6 and r.var("n_sp") == 6, "seis spots; el de hace mas de una hora, fuera", r.var("n_vis"), r.var("n_sp"))
if q == "normal":
    debe(r.var("sol_sfi") == 111 and r.var("sol_k10") == 33, "indices solares"); debe(len(e.pedido) == 3, "tres paginas pedidas", e.pedido)
    fr = lambda: r.u32(p.FREC) if hasattr(p, "FREC") else None
    r.toca(150, 63); r.ms(1500); r.foto("2_toca"); log = r.log(); debe("cluster.sintoniza=006cdeb8" in log or "cluster.sintoniza=006cdf18" in log, "tocar sintoniza", [l for l in log.splitlines() if "sintoniza" in l])
    r.toca(40, 38); r.ms(500); r.toca(4 + 3 * 79 + 30, 40); r.foto("3_filtros"); r.toca(350, 246); r.ms(900); r.foto("4_40m"); debe(r.var("n_vis") == 2, "filtro de 40 m", r.var("n_vis"))
    r.toca(40, 38); r.ms(500); r.toca(100, 246); r.toca(410, 134); r.toca(350, 246); r.ms(900); debe(r.var("n_vis") == 5, "sin los ya trabajados en esa banda", r.var("n_vis"))
    r.toca(150, 63, dur=900); r.ms(600); r.foto("5_detalle"); r.tecla(13, 0) if False else r.toca(120, 200); r.ms(500)
    r.toca(110, 38); r.ms(700); r.foto("6_spot"); debe(len(e.mandado) == 1, "nada mandado sin confirmar")
    debe(r.var("ck_ok") if "ck_ok" in r.M else 1, "hora")
if malo: print([x for x in e.dicho if x[1] in ("0x53", "0x54", "0x56")]); print(r.log()[-300:])
print("RESULTADO:", "FAIL" if malo else "PASS")
