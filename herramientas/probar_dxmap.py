# SPDX-License-Identifier: GPL-2.0-only
"""DX MAP en la radio emulada.
    base/venv/Scripts/python herramientas/probar_dxmap.py [carpeta] [en]"""
import struct, sys
from pathlib import Path
from radio_app import Radio
from marco_prueba import teclea
from emu_unicorn import run7300
a = [x for x in sys.argv[1:] if x != "en"]; OUT, EN = (a[0] if a else "work/out"), "en" in sys.argv
mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
CAB = b"LINCE 7300\r\n<ADIF_VER:5>3.1.4 <EOH>\r\n"
def reg(**k): return ("".join(f"<{n}:{len(str(v))}>{v} " for n, v in k.items()) + "<EOR>\r\n").encode()
D = [("JA1XYZ", "PM95", "14.075"), ("K1ABC", "FN42", "14.075"), ("DL1XYZ", "", "7.074"), ("LU5ABC", "GF05", "21.075"), ("ZS6ABC", "", "28.075"), ("VK3ABC", "QF22", "14.075"), ("EA8AAA", "", "3.574"), ("PY2ABC", "GG66", "50.313"), ("QQ0NADA", "", "14.075")]
LOG = CAB + b"".join(reg(CALL=c, QSO_DATE="20261224", TIME_ON="071500", FREQ=f, MODE="FT8", **({"GRIDSQUARE": g} if g else {})) for c, g, f in D)
R7 = Path(__file__).resolve().parents[1]
r = Radio("DXMAP.ICM", "c_pt", "dxmap" + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=EA1AAA\r\nmygrid=IN80\r\n"), ("IC-7300/FT8/CTY.BIN", (R7 / "mods/ft8/CTY.BIN").read_bytes()), ("IC-7300/FT8LOG.ADI", LOG)])
r.pon_hora(8, 30); r.espera("dxmap.listo", 8000); r.espera("dxmap.situados", 30000); r.ms(1500)
def espera_mapa():
    t = r.u32(run_ms); r.ms(300)
    while r.var("o_y", True) >= 0 or r.var("rehaz"): r.ms(50)
    r.ms(500); return r.u32(run_ms) - t
import probar_navtex as p; run_ms = p.MS
espera_mapa(); r.foto("plano"); debe(r.var("resueltos") == 8, f"8 de 9 en el mapa: {r.var('resueltos')}")
def ob(): b = r.mem("ob", 52); return struct.unpack("<iff", b[:12]) + (b[12:40].split(b"\0")[0].decode("latin1"), b[40:48].split(b"\0")[0].decode())
def busca(t): r.toca(54, 256, 90, 500); teclea(r, t); r.ms(500)
r.toca(54, 256, 90, 500); teclea(r, "ja1", ok=False); r.ms(300); r.foto("escribe"); teclea(r, "xyz"); r.ms(600); r.foto("japon"); o = ob(); debe(o[0] == 1 and abs(o[1] - 36) < 2 and abs(o[2] - 138) < 3 and "Japan" in o[3], f"JA1XYZ: {o}")
busca("FN42"); r.foto("locator"); o = ob(); debe(abs(o[1] - 42.5) < .01 and abs(o[2] + 71) < .01, f"FN42: {o}")
r.toca(162, 256, 90, 300); t = espera_mapa(); r.foto("antena"); debe(r.mem("cfg", 8)[4] == 1, f"ANTENA, dibujada en {t} ms")
busca("ZL"); r.foto("antena_zl"); r.toca(200, 60, 90, 500); r.foto("antena_toca"); o = ob(); from math import radians as R, degrees, sin, cos, atan2; d = R(o[2] + 3); az = degrees(atan2(sin(d) * cos(R(o[1])), cos(R(40.5)) * sin(R(o[1])) - sin(R(40.5)) * cos(R(o[1])) * cos(d))); debe(abs(az - degrees(atan2(80, 59))) < 1.5, f"tocar arriba a la derecha: {az:.0f} {o}")
for z in (1, 2, 0): r.toca(260, 256, 90, 300); t = espera_mapa(); r.foto(f"antena_z{z}"); debe(r.mem("cfg", 8)[5] == z, f"ZOOM {z}: {t} ms")
r.tecla(13, 5); r.ms(300); espera_mapa(); debe(r.mem("cfg", 8)[4] == 0, "M.SCOPE: el plano")
r.toca(260, 256, 90, 300); espera_mapa(); r.foto("plano_z1"); c0 = r.mem("cen", 8); r.arrastra(300, 100, 200, 60); espera_mapa(); r.foto("plano_mueve"); c1 = r.mem("cen", 8); f = lambda b: struct.unpack("<ff", b); debe(abs((f(c1)[1] - f(c0)[1]) % 360 - 37.5) < 1 and abs(f(c0)[0] - f(c1)[0] - 15) < 1, f"arrastrar: {f(c0)} {f(c1)}")
r.toca(260, 256, 90, 200); r.toca(260, 256, 90, 300); espera_mapa()
b = []
for _ in range(8): b.append(r.mem("cfg", 8)[6]); r.toca(348, 256, 90, 400); r.foto(f"banda{len(b)}") if len(b) == 1 else None
debe(b == [0, 2, 4, 6, 8, 11, 12, 0], f"BANDAS: {b}")
r.toca(436, 256, 90, 500); r.foto("menu"); r.tecla(14, 4); f0 = r.u32(r.R["ic__input_grab"]); debe(f0 == 0, "el dial es de la radio")
r.pon_hora(19, 0); r.ms(400); espera_mapa(); r.foto("tarde"); r.toca(436, 256, 90, 500); r.toca(380, 38, 90, 500); debe(ob()[0] == 0, "Quitar la marca"); r.foto("sin_marca")
r.toca(436, 256, 90, 500); r.toca(380, 72, 90, 500); teclea(r, "gf05", borra=4); r.ms(400); espera_mapa(); debe(b"mygrid=GF05" in r.fs().read_file("IC-7300/LINCE.SET"), "mi locator, guardado"); r.foto("otro_sitio"); r.toca(162, 256, 90, 300); espera_mapa(); r.foto("antena_sur")
r.tecla(14, 4); r.ms(800); debe(r.var("m_on") == 0, "EXIT cierra")
print("RESULTADO: DXMAP", "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
