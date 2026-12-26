# SPDX-License-Identifier: GPL-2.0-only
"""MORSE en la radio emulada: lo que sale hacia el altavoz se descifra aqui y se compara con lo que la app dice que manda;
se contesta en el teclado, unas veces bien y otras mal, y la velocidad tiene que subir y bajar.
    base/venv/Scripts/python herramientas/probar_morse.py [work/out]      Capturas en work/prueba/morse/."""
import sys, numpy as np
from radio_app import Radio
import unicorn as U                                      # despues de radio_app, que elige cual
OUT = sys.argv[1] if len(sys.argv) > 1 else "work/out"
r = Radio("MORSE.ICM", "n_esc", "morse", OUT)            # sin el WAV: aqui lo crea la app
muestras, tx = [], [0]
def alt(uc, a, n, k): muestras.append(bytes(uc.mem_read(uc.reg_read(U.arm_const.UC_ARM_REG_R0), 12)))
def mal_tx(uc, a, n, k): tx[0] += 1
r.m.uc.hook_add(U.UC_HOOK_CODE, alt, None, 0x2005F91C, 0x2005F91C)
r.m.uc.hook_add(U.UC_HOOK_CODE, mal_tx, None, 0x2005FA30, 0x2005FA30)
r.espera("morse.listo", 6000); r.ms(500); r.foto("menu")
r.espera("son.wav=", 90000); r.paso("WAV creado:", r.log().split("son.wav")[1][:12])
COD = dict(zip("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/", "----- .---- ..--- ...-- ....- ..... -.... --... ---.. ----. .- -... -.-. -.. . ..-. --. .... .. .--- -.- .-.. -- -. --- .--. --.- .-. ... - ..- ...- .-- -..- -.-- --.. -..-.".split()))
LET = {v: k for k, v in COD.items()}
def lee(s, ppm):
    e = np.convolve(np.abs(s.astype(float)), np.ones(40) / 40, "same"); on = e > e.max() * .4
    c = np.flatnonzero(np.diff(on.astype(int))); u = 9600 / ppm; t = ""; sim = ""
    for a, b in zip(c[::2], c[1::2]):
        if sim and a - fin > 2 * u: t += LET.get(sim, "?"); sim = ""
        sim += "-" if b - a > 2 * u else "."; fin = b
    return t + LET.get(sim, "?")
cad = lambda n, k=12: r.mem(n, k).split(b"\0")[0].decode()
FIL = ("1234567890", "QWERTYUIOP", "ASDFGHJKL/", "ZXCVBNM<")
def pulsa(c):
    if c == "OK": return r.toca(430, 250, 80, 120)
    f = next(i for i, t in enumerate(FIL) if c in t); r.toca(24 + 48 * FIL[f].index(c), 142 + 36 * f, 80, 80)
def espera(v, limite=20000):
    t = r.u32(0) if False else 0
    while r.var("est") != v and t < limite: r.ms(50); t += 50
    return t < limite
mal = []
muestras.clear(); r.toca(200, 60 + 46 * 3); r.ms(300)    # indicativos
for i, ok in enumerate((1, 1, 1, 0, 1, 0)):
    if i: muestras.clear()
    if not espera(1): mal.append("no manda"); break
    pide, v = cad("pide"), r.var("ppm")
    r.ms(int(1200 * 60 / v * len(pide) / 5) + 1500)
    o = lee(np.frombuffer(b"".join(muestras), "<i2"), v)
    if i == 0: r.foto("indicativo")
    for c in (pide if ok else pide[:-1]): pulsa(c)
    if i == 1: r.foto("escribiendo")
    pulsa("OK"); r.ms(100); v2 = r.var("ppm")
    if i in (0, 3): r.foto("bien" if ok else "mal")
    print(f"mandado {pide} a {v} ppm; descifrado {o}; contestado {'bien' if ok else 'mal'}; ahora {v2} ppm")
    if o != pide: mal.append(f"suena {o}, no {pide}")
    if (v2 > v) != bool(ok): mal.append("la velocidad no va donde debe")
    espera(0) if i < 5 else None
r.toca(450, 10); r.ms(500); r.foto("resultado"); r.toca(330, 225); r.ms(300)
r.toca(200, 60); r.ms(300); espera(1); r.ms(1500); r.foto("letras"); p1 = cad("pide"); pulsa(p1); r.ms(100); r.foto("letra_bien")
if r.var("buenos") != 1: mal.append("letras")
r.toca(450, 10); r.ms(300); r.toca(330, 225); r.ms(300)
r.toca(200, 60 + 46 * 4); r.ms(4000); q = r.mem("pu", 36); ind = q[:12].split(b"\0")[0].decode(); r.foto("pileup")
for c in ind[:2]: pulsa(c)
pulsa("OK"); r.foto("pileup_trozo")
for c in ind: pulsa(c)
pulsa("OK"); r.foto("pileup_bien")
if r.var("buenos") != 1: mal.append("pile-up")
r.toca(450, 10); r.ms(300); r.toca(330, 225); r.ms(300); r.toca(320, 18); r.ms(300); r.foto("ajustes")
r.toca(450, 60); r.toca(450, 60 + 184); r.ms(400); r.foto("ajustes_en")
r.tecla(23, 0) if False else r.toca(420, 18); r.ms(300); r.toca(420, 18); r.ms(800); r.foto("cerrada")
n = len(muestras); r.ms(800)
if len(muestras) > n: mal.append("cerrada sigue sonando")
fs = r.fs(); print("en la SD:", "IC-7300/MORSE.REC", len(fs.read_file("IC-7300/MORSE.REC")))
if tx[0]: mal.append("suena por el camino de transmitir")
print("transmitir:", tx[0], "RESULTADO: morse", "FAIL" if mal else "PASS", mal)
