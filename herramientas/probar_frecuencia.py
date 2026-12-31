# SPDX-License-Identifier: GPL-2.0-only
"""La radio va sola a la frecuencia del modo, una vez, y luego el dial es libre.  probar_frecuencia.py APP [carpeta] [no]    (no: con el ajuste quitado)"""
import sys
from radio_app import Radio, run7300
a = [x for x in sys.argv[2:] if x != "no"]; q, NO = sys.argv[1], "no" in sys.argv[2:]
APP = {"ft8": ("FT8", "slot_seq", 14074000), "lq": ("LQ", "Lq_Lee", 14084000), "texto": ("TEXTO", "tx_saved", 14060000), "js8": ("JS8", "js_tramas", 14078000), "wspr": ("WSPR", "ws_turns", 14095600), "imagen": ("IMAGEN", "im_images", 14230000),
       "jtty": ("JTTY", "jt_leidos", 14090000), "navtex": ("NAVTEX", "nv_msgs", 516300), "hell": ("HELL", "desde", 14063000), "aprs": ("APRS", "tramas", 14103000)}[q]
malo = 0
def debe(c, t, *x):
    global malo; malo += not c; print("  ok  " if c else "  MAL ", t, *x, flush=True)
r = Radio(APP[0] + ".ICM", APP[1], "frec_" + q + ("_no" if NO else ""), a[0] if a else "work/n_" + q, [("IC-7300/LINCE.SET", b"lang=es\r\nmycall=EA2TEST\r\nmygrid=IN91\r\n" + (b"auto=0\r\n" if NO else b""))])
dial = lambda: r.u32(0x20390710)
d0 = dial(); r.ms(9000); r.foto("1_abre"); print("  dial antes", d0, "despues", dial())
if NO: debe(dial() == d0, "con el ajuste quitado no se mueve", dial())
elif APP[2]: debe(dial() == APP[2], "va a su frecuencia", dial())
else: debe(dial() != d0, "va a su frecuencia", dial())
d1 = dial()
for _ in range(6): run7300.dial(r.m, 40); r.ms(200)
d2 = dial(); r.ms(4000); debe(d2 != d1 and dial() == d2, "se gira el dial y ahi se queda", d1, d2, dial())
if q in ("texto", "imagen", "wspr") and not NO:
    r.toca(440, 258); r.ms(900); r.toca(100, 60); r.ms(900); r.foto("2_bandas"); r.toca({"texto": 240, "imagen": 240, "wspr": 80}[q], {"texto": 50, "imagen": 50, "wspr": 98}[q]); r.ms(1500); f = dial(); print("  por el menu", f)
    r.toca(250 if q == "imagen" else 50, 258); r.ms(900); r.foto("3_modos"); r.toca(240, 45); r.ms(2500); r.foto("4_otro"); debe(dial() != f and 4e6 < dial() < 9e6, "otro modo, en la misma banda", dial())
if q == "ft8" and not NO:
    r.toca(240, 200); r.ms(900); r.toca(430, 248); r.ms(900); r.toca(100, 60); r.ms(900); r.foto("3_bandas"); r.toca(320, 248); r.ms(1500); r.foto("4_quitada"); debe(b"auto=0" in r.fs().read_file("IC-7300/LINCE.SET"), "el ajuste se guarda")
print("  ", [l for l in r.log().split() if "sola" in l]); print("RESULTADO:", "FAIL" if malo else "PASS")
