# SPDX-License-Identifier: GPL-2.0-only
"""Lo que hacen con Internet LOGBOOK, DX MAP, APRS y RELOJ, con un ESP32 de mentira. probar_red.py logbook|dxmap|aprs|reloj [carpeta]"""
import struct, sys, urllib.parse
from pathlib import Path
from radio_app import Radio
from esp32_falso import Esp32
q = sys.argv[1]; malo = 0
def debe(c, t, *a):
    global malo; malo += not c; print("  ok  " if c else "  MAL ", t, *a, flush=True)
reg = lambda c, d, h, f, m: b"".join(b"<%s:%d>%s" % (k, len(v), v) for k, v in ((b"CALL", c), (b"QSO_DATE", d), (b"TIME_ON", h), (b"FREQ", f), (b"MODE", m), (b"RST_SENT", b"-05"))) + b"<EOR>\r\n"
adi = b"<EOH>\r\n" + reg(b"K1JT", b"20261230", b"120000", b"14.025", b"CW") + reg(b"EA8ZZ", b"20261231", b"090000", b"7.074", b"FT8") + reg(b"XX1ZZ", b"20261231", b"100000", b"27.555", b"SSB")
net = struct.pack("<II24s24s32s32s16s", 1, 1, b"", b"EA2TEST", b"", b"clave&1", b"")
APP = {"logbook": ("LOGBOOK", "n_pas"), "dxmap": ("DXMAP", "c_pt"), "aprs": ("APRS", "tramas"), "reloj": ("RELOJ", "tramas")}[q]
r = Radio(APP[0] + ".ICM", APP[1], "red_" + q, sys.argv[2] if len(sys.argv) > 2 else "work/n_" + q, [("IC-7300/MODS/BUS.TXT", b"3"), ("IC-7300/LINCE.SET", b"lang=es\r\nmycall=EA2TEST\r\nmygrid=IN91\r\n"), ("IC-7300/FT8LOG.ADI", adi), ("IC-7300/LOGNET.SET", net),
    ("IC-7300/FT8/CTY.BIN", (Path(__file__).resolve().parents[1] / "mods/ft8/CTY.BIN").read_bytes())])
r.pon_hora(13, 27, 10, 31, 12, 26)
e = Esp32(r, hora=1798718400.0 + 1200.4)
e.paginas["wwv.txt"] = b"Solar flux 111 and estimated planetary A-index 20.\nThe estimated planetary K-index at 0300 UTC on 31 December was 3.33.\n"
r.ms(5000)
if q == "logbook":
    from marco_prueba import teclea
    e.paginas["hamdb"] = b'{"hamdb": {"version": "1", "callsign": {"call":"W1AW","class":"C","grid":"FN31pr","fname":"","name":"ARRL HQ","addr2":"Newington","state":"CT","country":"United States"}}}'
    sub = []
    def eqsl(u): d = urllib.parse.parse_qs(u.split("?")[1]); sub.append(d); return b"<HTML>Result: 1 out of 1 records added<BR>" if len(sub) == 1 else b"Warning: Y=2026 Bad record: Duplicate<BR>"
    e.paginas["eqsl.cc"] = eqsl
    r.toca(68, 253, 90, 500); teclea(r, "w1aw"); r.ms(3500); r.foto("1_quien"); debe(r.mem("r_quien", 18) == b"ARRL HQ, Newington", "nombre y ciudad", r.mem("r_quien", 24)); r.toca(100, 17); r.foto("2_activacion"); r.toca(414, 17); r.ms(400); r.foto("3_internet")
    r.toca(160, 193); r.ms(500); r.foto("4_pregunta"); debe(not sub, "no sube sin preguntar"); r.toca(384, 178); r.ms(300)
    if not sub: r.toca(384, 200)
    r.ms(6000); r.foto("5_subidos"); debe(len(sub) == 2, "suben dos; el de 27 MHz, no", len(sub), r.var("r_mal"))
    if sub: debe("<CALL:4>K1JT" in sub[0]["ADIFData"][0] and "<BAND:3>20M" in sub[0]["ADIFData"][0] and sub[0]["EQSL_PSWD"] == ["clave&1"], "el registro", sub[0]["ADIFData"])
elif q == "dxmap":
    rr = lambda c, l, f: f'<receptionReport receiverCallsign="{c}" receiverLocator="{l}" senderCallsign="EA2TEST" senderLocator="IN91" frequency="{f}" mode="FT8" sNR="-5" />\n'
    e.paginas["pskreporter"] = ("<receptionReports >" + "".join(rr(f"K{i % 10}A{chr(65 + i // 10)}", f"FN{i % 10}{i // 10}", 14074500) for i in range(60)) + rr("JA1XYZ", "PM95", 7074900) + rr("JA1XYZ", "PM95", 7074950) + "</receptionReports>").encode()
    r.ms(4000); r.foto("1_mapa"); debe(r.var("sol_sfi") == 111, "indices"); r.toca(436, 255); r.ms(400); r.foto("2_menu"); r.toca(340, 128); r.ms(16000); r.foto("3_me_oyen"); debe(r.var("oyen") == 2 and r.var("n_pt") == 61, "quien me oye", r.var("oyen"), r.var("n_pt"))
elif q == "aprs":
    e.telnet["rotate.aprs2.net"] = [b"# aprsc 3.0.2\r\n", b"# logresp EA2TEST unverified, server T2\r\nEA4RCR-10>APE32L,TCPIP*,qAC,APRSTH:!4019.51NL00352.10W#PHG1060/A=002164|rem-esp.es\r\nEA4URA-10>APLRG1,TCPIP*,qAC,T2SPAIN2:=4020.38NL00349.21W&Otra Forma de Hacer Radio (Batt=4.23V)\r\n"]
    r.toca(436, 255); r.ms(400); r.foto("1_menu"); r.toca(300, 198) ; r.ms(500); r.foto("1b"); r.ms(7000); r.foto("2_lista"); debe(r.var("n_es") == 2, "dos estaciones de Internet", r.var("n_es"), e.mandado); debe(r.var("tramas") == 0, "no cuentan como oidas"); r.toca(200, 40); r.ms(500); r.foto("3_ficha")
else:
    r.ms(8000); r.foto("1_reloj"); r.toca(418, 245); r.ms(400); r.foto("2_menu"); ck = r.mem("ck", 8); print("  ic_clock:", ck.hex())
    debe(r.var("sol_sfi") == 111, "indices")
print(r.log()[-300:] if malo else ""); print("RESULTADO:", "FAIL" if malo else "PASS")
