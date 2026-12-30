# SPDX-License-Identifier: GPL-2.0-only
"""LOGBOOK en la radio emulada.
    base/venv/Scripts/python herramientas/probar_logbook.py 1|2|3 [carpeta] [en]
1: apuntar, repetidos, cambiar y borrar. 2: una activacion con dos referencias, contar FT8, el archivo ADIF. 3: log grande y la radio debajo."""
import re, sys
from pathlib import Path
from radio_app import Radio
from marco_prueba import teclea
from emu_unicorn import run7300
a = [x for x in sys.argv[1:] if x != "en"]; PARTE, OUT, EN = int(a[0]), (a[1] if a[1:] else "work/out"), "en" in sys.argv
mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
CAB = b"LINCE 7300\r\n<ADIF_VER:5>3.1.4 <PROGRAMID:10>LINCE-7300 <EOH>\r\n"
def reg(**k): return ("".join(f"<{n}:{len(str(v))}>{v} " for n, v in k.items()) + "<EOR>\r\n").encode()
FT8 = CAB + b"".join(reg(CALL=c, QSO_DATE=d, TIME_ON=h, BAND="20m", FREQ="14.075100", MODE="FT8", RST_SENT="-05", RST_RCVD="-11", GRIDSQUARE=g, TIME_OFF=h, STATION_CALLSIGN="EA1AAA") for c, d, h, g in
    (("F4ABC", "20261224", "071500", "JN18"), ("DL1XYZ", "20261224", "073000", "JO31"), ("G4AAA", "20260312", "120000", "IO91")))
LIN = CAB + reg(CALL="I2TEST", QSO_DATE="20261224", TIME_ON="070000", FREQ="7.030000", BAND="40m", MODE="CW", RST_SENT="599", RST_RCVD="599", STX="017", SRX="044", STATION_CALLSIGN="EA1AAA") + reg(CALL="EA5TEST", QSO_DATE="20250712", TIME_ON="070000", FREQ="7.130000", BAND="40m", MODE="SSB")
if PARTE == 3:
    FT8 = CAB + b"".join(reg(CALL=f"DL{i % 10}A{chr(65 + i % 26)}{chr(65 + i // 26 % 26)}", QSO_DATE=f"2026{1 + i // 400:02d}{1 + i % 28:02d}", TIME_ON=f"{i % 24:02d}{i % 60:02d}00", BAND="20m", FREQ="14.074500", MODE="FT8", RST_SENT="-05", RST_RCVD="-11", GRIDSQUARE="JO31") for i in range(4000))
R7 = Path(__file__).resolve().parents[1]
r = Radio("LOGBOOK.ICM", "n_pas", f"logbook_{PARTE}" + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=EA1AAA\r\nmygrid=IN80\r\n"),
    ("IC-7300/FT8/CTY.BIN", (R7 / "mods/ft8/CTY.BIN").read_bytes()), ("IC-7300/FT8LOG.ADI", FT8), ("IC-7300/LINCELOG.ADI", LIN)])
r.pon_hora(9, 30); r.espera("logbook.listo", 8000); r.espera("logbook.cargados", 60000); r.ms(1500)
lee = lambda n: r.fs().read_file("IC-7300/" + n)
def regs(b): return [campos(x) for x in re.split(rb"<EOR>", b[b.index(b"<EOH>") + 5:], flags=re.I) if b"<" in x]
def campos(x):
    d, i = {}, 0
    while (m := re.compile(rb"<(\w+):(\d+)>").search(x, i)): d[m[1].decode()] = x[m.end():m.end() + int(m[2])].decode("latin1"); i = m.end() + int(m[2])
    return d
S = lambda n: r.mem(n, 200).split(b"\0")[0].decode("latin1")
def rapida(t): r.toca(68, 253, 90, 500); teclea(r, t)
def apunta(): r.log(); n = r.log().count("logbook.apuntado"); r.toca(410, 253, 90, 400); r.espera("logbook.apuntado", 5000); r.ms(1200); return r.log().count("logbook.apuntado") > n
hz = r.u32
if PARTE == 1:
    r.foto("abierta"); debe(r.var("n_qs") == 5 and r.var("total") == 5, f"los dos logs: {r.var('n_qs')}")
    r.toca(68, 253, 90, 500); r.foto("teclado"); teclea(r, "ea5test 57 es-0123 ju", ok=False); r.ms(400); r.foto("escribiendo"); teclea(r, "an")
    r.foto("escrito"); debe(S("fo") == "EA5TEST" and r.var("rep") == 2, f"la linea, y ya se hablo otro dia: {S('fo')} {r.var('rep')}"); debe(20 < r.var("km") < 80, f"km: {r.var('km')}")
    debe(apunta(), "apuntado"); q = regs(lee("LINCELOG.ADI"))[-1]; r.paso(q)
    debe(q.get("CALL") == "EA5TEST" and q["RST_RCVD"] == "57" and q["RST_SENT"] == "59" and q["SIG"] == "POTA" and q["POTA_REF"] == "ES-0123" and q["COMMENT"] == "juan" and q["QSO_DATE"] == "20261224" and q["TIME_ON"].startswith("083") and q["STATION_CALLSIGN"] == "EA1AAA", "lo que hay en la SD"); debe(q["MODE"] == "SSB" and q["BAND"] == "20m", f"modo y banda de la radio: {q['MODE']} {q['BAND']} {q['FREQ']}")
    rapida("ea5test"); r.foto("repetido"); debe(r.var("rep") == 1, "repetido"); r.toca(186, 253, 90, 500); debe(S("fo") == "", "LIMPIAR")
    rapida("i2test 599 1205"); debe(r.var("rep") == 2, "otra banda no es repetido"); r.toca(436, 97, 90, 500); r.foto("modos"); r.toca(420, 77, 90, 600); r.foto("en_cw"); debe(apunta(), "apuntado"); q = regs(lee("LINCELOG.ADI"))[-1]; debe(q["MODE"] == "CW" and q["TIME_ON"] == "120500" and q["RST_SENT"] == "599", f"modo y hora a mano: {q}")
    r.toca(200, 220, 90, 600); r.foto("menu_fila"); r.toca(230, 148, 90, 600); r.foto("cambiando"); c = S("fo"); r.paso("se cambia", c); r.toca(330, 57, 90, 500); teclea(r, "ea2/nv-001"); debe(apunta(), "cambiado")
    b = regs(lee("LINCELOG.ADI")) + regs(lee("FT8LOG.ADI")); q = [x for x in b if x.get("CALL") == c and x.get("SIG_INFO") == "EA2/NV-001"]; debe(len(q) == 1 and q[0]["SIG"] == "SOTA" and q[0]["SOTA_REF"] == "EA2/NV-001", f"cambiado en su archivo: {q}"); debe(len(b) == 7, f"no se pierde ni se repite ninguno: {len(b)}"); debe("TIME_OFF" in q[0] or "STX" in q[0], "lo que puso la otra app sigue ahi")
    n = r.var("n_qs"); r.toca(200, 150, 90, 600); r.toca(230, 182, 90, 700); r.foto("borrar"); r.toca(150, 170, 90, 600); debe(r.var("n_qs") == n, "VOLVER no borra"); r.toca(200, 150, 90, 600); r.toca(230, 182, 90, 700); r.toca(330, 175, 90, 1800); r.foto("borrado"); b = regs(lee("LINCELOG.ADI")) + regs(lee("FT8LOG.ADI")); debe(len(b) == 6 and r.var("n_qs") == 6, f"borrado: {len(b)}")
    debe(not any("TMP" in str(x) for x in r.fs().listdir("IC-7300")) if hasattr(r.fs(), "listdir") else True, "no queda el temporal")
if PARTE == 2:
    r.toca(100, 17, 90, 700); r.foto("ficha"); r.toca(82, 64, 90, 600); r.foto("programas"); r.toca(80, 50, 90, 700); r.foto("ref"); teclea(r, "es-0123,es-0456"); r.ms(1500); r.foto("activa"); debe(r.mem("act", 5)[4] == 1, "POTA")
    debe(r.var("n_qs") == 3 and r.var("van") == 3, f"cuenta los de hoy de las otras apps: {r.var('n_qs')} {r.var('van')}"); r.toca(82, 116, 90, 500); teclea(r, "/p"); r.toca(240, 116, 90, 500); teclea(r, "in80dk", borra=4); r.ms(400); r.foto("ficha2"); r.toca(398, 116, 90, 1500); debe(r.var("n_qs") == 0, "sin las otras apps"); r.toca(398, 116, 90, 1500); r.toca(60, 17, 90, 600)
    for c in ("ea5test 59 es-0777", "ct1abc", "k1abc", "ve3xyz", "lu5abc", "ja1xyz"): rapida(c); debe(apunta(), c)
    r.foto("nueve"); debe(r.var("van") == 9, f"van {r.var('van')}"); rapida("ct1abc"); apunta(); debe(r.var("van") == 9, "un repetido no suma"); rapida("sp1abc"); apunta(); r.foto("diez"); debe(r.var("van") == 10, "diez")
    r.toca(290, 253, 90, 600); r.foto("ficha3"); r.toca(120, 205, 90, 400); r.espera("logbook.exportado", 8000); r.ms(600); r.foto("sacado")
    for ref in ("ES-0123", "ES-0456"):
        b = regs(lee(f"LOG/EA1AAA-P@{ref}-20261224.ADI")); debe(len(b) == 11 and all(q["MY_SIG_INFO"] == ref and q["MY_POTA_REF"] == ref and q["MY_SIG"] == "POTA" and q["STATION_CALLSIGN"] == "EA1AAA/P" and q["MY_GRIDSQUARE"] == "IN80DK" for q in b) and b == sorted(b, key=lambda q: q["TIME_ON"]), f"{ref}: {len(b)} contactos, {b[0]}")
    r.toca(60, 17, 90, 500); r.pon_hora(1, 0, 30, dia=25); r.ms(1500); r.foto("dia_nuevo"); debe(r.var("van") == 0 or r.var("n_qs") == 0, f"a las 00 UTC, de cero: {r.var('van')}")
    r.toca(290, 253, 90, 600); r.toca(82, 249, 90, 700); r.foto("ayuda"); r.toca(100, 60, 90, 700); r.foto("ayuda1"); r.tecla(14, 4); r.tecla(14, 4); r.tecla(14, 4); r.tecla(14, 4); debe("marco.off" in r.log() or r.var("m_on") == 0, "EXIT cierra")
if PARTE == 3:
    debe(r.var("total") == 4002, f"{r.var('total')} contactos leidos"); r.foto("grande"); r.arrastra(200, 220, 200, 150); r.ms(700); r.foto("bajando")
    grab = lambda: r.u32(r.R["ic__input_grab"]); debe(grab() == 0, "el dial es de la radio"); f0 = r.var("dl_hz"); run7300.dial(r.m, 60); r.ms(900); debe(r.var("dl_hz") != f0, f"el dial mueve la radio: {f0} -> {r.var('dl_hz')}"); r.foto("dial")
    rapida("dl3add"); f = r.var("dl_hz"); r.toca(68, 253, 90, 500); run7300.dial(r.m, 60); r.ms(600); debe(grab() == 1, "con el teclado abierto, no"); r.tecla(14, 4); r.ms(400); debe(grab() == 0 and r.var("m_on") == 1, "EXIT cierra el teclado y no la app"); debe(r.var("rep") in (1, 2), f"encontrado en 4000: {r.var('rep')}")
    r.tecla(13 + 26 // 8, 26 % 8); r.ms(300); r.foto("multi"); r.tecla(14, 4); n0 = r.var("t0") if "t0" in r.M else 0; debe(apunta(), "apuntado con el log grande"); r.ms(3000); debe(r.var("total") == 4003, "y se vuelve a leer")
print("RESULTADO: LOGBOOK", PARTE, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
