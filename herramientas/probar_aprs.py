# SPDX-License-Identifier: GPL-2.0-only
"""APRS en la radio emulada.  base/venv/Scripts/python herramientas/probar_aprs.py BAUDIOS [carpeta] [en]"""
import re, sys
from pathlib import Path
import numpy as np
a = [x for x in sys.argv[1:] if x != "en"]; BD, OUT, EN = int(a[0]), (a[1] if len(a) > 1 else "work/out"), "en" in sys.argv
R7 = Path(__file__).resolve().parents[1]
t = (R7 / "tests/test_aprs.py").read_text(encoding="utf-8"); exec(t[t.index("def fcs"):t.index("def rx")])      # el modulador de la prueba del PC
from radio_app import Radio
from marco_prueba import teclea
import probar_navtex as p
mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
r = Radio("APRS.ICM", "tramas", f"aprs_{BD}" + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=EA1AAA\r\nmygrid=IN80\r\n")], ruido=300)
r.pon_hora(8, 30); r.espera("aprs.listo", 8000); r.ms(400); r.foto("vacia")
r.toca(262, 255, 90, 400); r.foto("frec"); r.toca(280, 37 + (0 if BD == 300 else 68), 90, 1500); debe(r.var("dl_hz") == (10147600 if BD == 300 else 29250000), f"frecuencia {r.var('dl_hz')}")
F = (1600, 1800) if BD == 300 else (1200, 2200)
def oye(*fs):
    x = np.concatenate([np.concatenate([modula(f, BD, *F, hz=12000), np.zeros(2400)]) for f in fs]); return r.suena(x, .2)
d = oye(trama("EA5ABC-9", "APRS", ["WIDE1-1"], b"!3928.20N/00022.60W>045/036/A=000120En ruta"), trama("DL1XYZ", "APRS", [], b"=5231.10N/01324.00E-Berlin, 73"), trama("F4WX", "APRS", [], b"!4851.00N/00221.00E_220/004g010t050h65b10132")); r.ms(d + 800)
debe(r.var("tramas") == 3 and r.var("n_es") == 3, f"tres tramas: {r.var('tramas')}"); r.foto("oidas"); r.toca(200, 93, 90, 600); r.foto("ficha"); r.tecla(14, 4)
d = oye(trama("EA5ABC-9", "APRS", [], b":EA1AAA   :Hola desde el coche{07"), trama("EA5ABC-9", "APRS", [], b":OTRO     :no es para mi{08")); r.ms(d + 500); debe(r.log().count("aprs.mensaje=") + r.log().count("aprs.mensaje") >= 2, "mensajes"); r.foto("aviso"); debe(r.var("n_es") == 3, "la misma estacion no se repite")
r.toca(150, 255, 90, 500); r.foto("mensajes"); r.ms(3000); debe("voz.emite" not in r.log(), "sin TX SI no transmite")
capt = []; import unicorn as U
D = r.u32(r.R["ic__mod_delta"]); FU = (r.M["aprs_mod_start"] + D) & 0xFFFFFFFE
from unicorn import arm_const as A
r.m.uc.hook_add(U.UC_HOOK_CODE, lambda u, *k: capt.append(bytes(u.mem_read(u.reg_read(A.UC_ARM_REG_R1), u.reg_read(A.UC_ARM_REG_R2)))), None, FU, FU)
r.toca(352, 255, 90, 500); r.foto("permiso"); r.toca(330, 178, 90, 0)
def emite(n, lim=30000):
    t = r.u32(p.MS)
    while r.log().count("aprs.tx") < n and r.u32(p.MS) - t < lim: r.ms(100)
    return r.log().count("aprs.tx") >= n
r.espera("voz.emite", 15000); r.ms(600); r.foto("tx"); debe(emite(1), "sale el acuse solo"); debe(capt and capt[0].endswith(b":EA5ABC-9 :ack07") and capt[0][:14] == trama("EA1AAA", "APZ73L", ["WIDE1-1"], b"")[:14], f"acuse: {capt and capt[0][-18:]}"); r.ms(500); debe(r.var("tx_si") == 1, "TX sigue")
r.toca(118, 218, 90, 500); teclea(r, "ea5abc-9"); r.ms(300); teclea(r, "todo bien 73"); r.ms(300); r.foto("escrito"); debe(emite(2), "sale el mensaje"); m = capt[-1]; debe(b":EA5ABC-9 :Todo bien 73{" in m, f"mensaje: {m[-28:]}"); n = m[m.index(b"{") + 1:]
d = oye(trama("EA5ABC-9", "APRS", [], b":EA1AAA   :ack" + n)); r.ms(d + 900); r.foto("entregado"); debe(r.mem("ms_", 4 + 0) is not None and not r.var("tx_que"), "acuse recibido")
r.toca(360, 218, 90, 300); debe(emite(3), "baliza"); debe(re.search(rb"[!=]4030\.00N/0030\d\.\d\dW-IC-7300 LINCE|[!=]4030", capt[-1]) is not None, f"baliza: {capt[-1][-40:]}"); r.foto("baliza")
r.toca(436, 255, 90, 500); r.foto("menu"); r.tecla(14, 4); L = r.fs().read_file("IC-7300/LOG/APRS.TXT").decode(); debe(L.count("\r\n") == r.var("tramas") and "EA5ABC-9>APRS,WIDE1-1:!3928.20N" in L, "el registro"); r.toca(44, 255, 90, 400); r.foto("final")
r.tecla(14, 4); r.ms(2500); debe(r.var("m_on") == 0, "cierra")
print("RESULTADO: APRS", BD, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
