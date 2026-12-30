# SPDX-License-Identifier: GPL-2.0-only
"""PANEL Y, K y X en la radio emulada: cada boton tiene que cambiar la radio (se lee de vuelta con su CI-V), el dial sigue siendo de la radio,
el espectro (datos de mentira) se dibuja, las teclas de menu ensenan la pantalla de la radio y nada transmite.
    base/venv/Scripts/python herramientas/probar_paneles.py y|k|x|i 1|2|3|4|5|6|7|8|9|10|11 [work/out] [en]      La prueba va en nueve partes (5: la rejilla FUNC, o las teclas del K; 6 y 7: las ventanas; 8 y 9, solo y, x: los niveles; 10: los botones y mandos de la radio). Capturas en work/prueba/paneles_y1..."""
import sys, random
from pathlib import Path
from radio_app import Radio
from radio_app import run7300
import unicorn as U
a = [x for x in sys.argv[1:] if x != "en"]; PI = a[0] == "i"; ES, PARTE, OUT, EN = 0 if PI else "ykx".index(a[0]), int(a[1]), (a[2] if a[2:] else "work/out"), "en" in sys.argv
U_ = a[0].upper(); SET = f"IC-7300/PANEL_{U_}.SET"
r = Radio(f"PANEL_{U_}.ICM", "ESTILO_" + U_, "paneles_" + a[0] + a[1] + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", b"lang=en\r\n" if EN else b"lang=es\r\n")] + ([(SET, b"PN2\x80\x80")] if PARTE == 1 else []))      # la parte 1, con el sonido puesto; las demas, como sale de fabrica
uc = r.m.uc; tx = [0]; mal = []
uc.hook_add(U.UC_HOOK_CODE, lambda *x: tx.__setitem__(0, tx[0] + 1), None, 0x2005FA30, 0x2005FA30)
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
import re
CAB = (Path(__file__).resolve().parents[1] / "mods/comun/panel/panel.h").read_text(encoding="utf-8")
N = [x.strip()[2:] for x in re.search(r"enum \{ (P_S,.*?) \};", CAB, re.S)[1].split(",")]; N[-1] = "N"
HOJ = [x.strip()[2:] for x in re.search(r"enum \{ (H_NO.*?) \};", CAB, re.S)[1].split(",")]
VEN = [x.strip()[2:] for x in re.search(r"enum \{ (V_NO.*?) \};", CAB, re.S)[1].split(",")]
_t = (Path(__file__).resolve().parents[1] / "mods/comun/panel/ventanas.c").read_text(encoding="utf-8"); _t = _t[_t.index("static const Fun FUN[]"):_t.index("#define N_FUN")]
FUN = [m[0] or m[1] for m in re.findall(r'NV\(P_\w+, "([^"]*)"|\{ "([^"]*)", "[^"]*", -?\w+, A_', _t)]      # la rejilla, por su nombre en espanol
def P(n):
    i = N.index(n); return int.from_bytes(r.mem("P", 4 * len(N))[4 * i:4 * i + 4], "little", signed=True)
def orden(t):                                            # como si llegara por la clavija REMOTE: lo que tiene la radio de verdad
    b, Q = bytes.fromhex(t), 0x20396AD4
    uc.mem_write(Q + 0xCA, b"\0"); uc.mem_write(Q + 1, (b"\xE0" + b + b"\xFD").ljust(100, b"\0")); uc.mem_write(Q + 0x65, bytes([len(b) + 3])); uc.mem_write(Q, b"\1")
    for _ in range(40):
        r.ms(5)
        if not r.u8(Q): break
    s = bytes(uc.mem_read(Q + 0x66, 100)); uc.mem_write(Q + 0xCA, b"\0")
    return s[2:s.find(b"\xFD")].hex() if b"\xFD" in s else "?"
sec = [0]
def onda(veces=1):                                       # un barrido como los de la radio, alrededor del dial
    f = r.u32(0x203FA170 + 28) or 14100000
    for _ in range(veces):
        sec[0] += 1; b = bytearray(random.Random(sec[0]).choices(range(12, 26), k=475))
        for x, h in ((60, 90), (130, 140), (237, 150), (300, 60), (410, 110)):
            for d in range(-4, 5): b[x + d] = max(b[x + d], h * (5 - abs(d)) // 5)
        uc.mem_write(0x203DEFB1, bytes(b)); uc.mem_write(0x203FA170, sec[0].to_bytes(4, "little")); uc.mem_write(0x203FA170 + 16, (25000).to_bytes(4, "little")); r.ms(80)
def frec():
    s = orden("03")[2:]; return sum(int(s[2 * i:2 * i + 2]) * 100 ** i for i in range(5))
def cambia(x, y, ord_, nombre, luego=700):
    a0 = orden(ord_); r.toca(x, y, 90, luego); b0 = orden(ord_); debe(a0 != b0 and b0 != "?" and not b0.startswith("fa"), f"{nombre}: {a0} -> {b0}")
HY = (118, 108, 118)[ES]; Y0 = HY + 36; AL = 270 - Y0
def cel(i, nx, y, h): return 6 + 470 * (i % nx) // nx + 470 // nx // 2, y + h * (i // nx) + h // 2 - 2
def dado(x, y, luego=350): r.toca(x, y, 90, luego)
def fun(nombre, espera=700):                             # abre FUNC, busca la pagina y toca su celda
    if r.var("hoja") != HOJ.index("MENU"): dado(*((370, 8), None, (364, 255) if r.var("hoja") == 0 else (440, Y0 - 19))[ES], 400)
    if r.var("hoja") != HOJ.index("MENU"): dado(*((370, 8), None, (364, 255))[ES], 400)
    k = FUN.index(nombre); y1 = (272, 0, 244)[ES]
    for _ in range(3):
        if r.var("V_pag") % 3 == k // 25: break
        dado(446, y1 - 14, 400)
    i = k % 25 + 1; dado(480 * (i % 7) // 7 + 34, 119 + (y1 - 119) * (i // 7) // 4 + (y1 - 119) // 8, espera)
MEN = "RECEP.,TRANSM.,CW,FM,SPL/RIT,MEMORIAS,BARRIDO,TECLEAR,ESPECTRO,MEDIDOR.,ECUALIZ.,NIVELES,AJUSTES,VER RADIO,AYUDA,CERRAR".split(",")
def menu(n, espera=700):                                 # abre una hoja desde MENU, o desde FUNC
    if ES != 1: return fun(MEN[n], espera)
    dado(440, 255 if r.var("hoja") == 0 else Y0 - 19, 300)
    if r.var("hoja") == 0: dado(440, 255, 300)
    dado(*cel(n, 4, Y0, AL // 4), espera)
def abre(x, y, nombre):                                  # una ventana; devuelve donde cae su tecla i, de nx
    dado(x, y, 500); debe(VEN[r.var("ventana")] == nombre, f"se abre {nombre}")
    def tecla(i, nx):
        w = 56 * nx + 8; x0 = max(2, min(478 - w, r.var("V_x") - w // 2)); return x0 + 32 + 56 * (i % nx), HY + 1 + 18 + 15 + 30 * (i // nx)
    return tecla
fuera = lambda: dado(400 if r.var("V_x") < 240 else 60, 150, 500)      # al espectro, donde no hay ventana
bcd = lambda n: "".join(f"{n // 100 ** i % 100:02d}" for i in range(5))      # como lo manda la radio, del reves
def elige(x, y, nombre, nx, ops, o):                     # abre, elige y mira la radio: la ventana se cierra sola
    for i, v in ops:
        k = abre(x, y, nombre); dado(*k(i, nx), 500); s = orden(o)[len(o):]; debe(s.startswith(v) and r.var("ventana") == 0, f"{nombre} {i}: {s}")
def prueba(x, y, o, t, veces=1):                         # cambia, y con veces vuelve a donde estaba
    a0 = orden(o); vistos = [a0]
    for _ in range(veces): dado(x, y); vistos.append(orden(o))
    debe(len(set(vistos[:-1] if veces > 1 else vistos)) == max(veces, 2) and (veces == 1 or vistos[-1] == a0), f"{t}: " + " ".join(v[len(o):] for v in vistos))
def sube(x, y, w, o, t, f=.65):                          # arrastrar una barra hasta ahi
    a0 = orden(o); r.arrastra(x + 20, y, x + int(w * f), y); r.ms(300); v = orden(o); n = int(v[len(o):]); debe(v != a0 and abs(n - 255 * f) < 12, f"{t}: {a0[len(o):]} -> {n}")
r.espera("paneles.listo", 8000); orden("1a05007100"); r.ms(2200)      # sin avisos de CI-V: el emulador se los devuelve a la radio y le quitan DATA
frente = "MODO DATA FIL HZB ATT PRE AGC NB NR ANF MN SPLIT RIT ANCHO LOCK SCOPE SPAN OVF".split()
debe(all(P(n) >= 0 for n in frente), "lee la radio: " + " ".join(f"{n}={P(n)}" for n in frente))
modo = lambda: orden("2600")[4:]
if PARTE == 1 and not PI:                                           # la pantalla principal
    r.foto("sin_datos"); onda(26); r.foto("panel"); debe(orden("2710") == "271001", "el espectro, encendido")
    if ES == 1:
        B = [(447, 18), (447, 54), (447, 90), (447, 124), (447, 156), (447, 188)]
        for (x, y), (o, n_, n) in zip(B, (("11", "ATT", 2), ("1602", "PRE", 3), ("1612", "AGC", 3), ("1622", "NB", 2), ("1640", "NR", 2))): prueba(x, y, o, n_, n)
        prueba(135, 71, "1a03", "FIL", 3); x, y = B[5]; e = []
        for _ in range(4): e.append(orden("1641")[-1] + orden("1648")[-1]); dado(x, y)
        debe(e == ["00", "10", "01", "00"], f"NOTCH: {e}")
    v = lambda: r.var("X_vista"); v0 = v()
    S = lambda: (lambda b: (b[3] & 127) | (b[4] & 127) << 7 | (b[5] & 3) << 14)(r.fs().read_file(SET))
    for x, g, n_ in (((120, 1, "3D"), (200, 2, "MULTI")), ((377, 1, "CASCADA"),), ((140, 1, "3D"), (196, 2, "MULTI"), (252, 2048, "EXPAND")))[ES]:
        dado(x, 255); debe(v() == v0 ^ g, f"{n_}: {v()}"); onda(8); r.foto("vista_" + n_.lower()); debe(S() == v(), f"{n_}, guardado"); dado(x, 255); debe(v() == v0, f"{n_}, vuelta"); onda(3)
    if ES == 0:
        for g, n_ in ((4096, "en alto"), (128, "uno solo"), (0, "a los lados")): dado(280, 255, 700); onda(6); debe(v() == g and S() == g, f"PANTALLA, {n_}: {v()}"); r.foto("pantalla_" + n_.replace(" ", "_"))
    if ES != 1:
        for x, y, g, n, n_ in ((100, 200, 12, 3, "tiempo de la onda"), (350, 200, 16, 2, "ancho del AF-FFT")):
            q = []
            for _ in range(n): q.append(v() & g); dado(x, y)
            debe(len(set(q)) == n and v() & g == q[0], f"{n_}: {q}")
    prueba((40, 103, 28)[ES], 255, "271400", "CENTER/FIX", 2)
    prueba((40, 308, 308)[ES], 255, "271700" if ES else "271400", "HOLD" if ES else "D-MODE", 2)
    X, yy = ((262, 49), (34, 86), (48, 66))[ES]; f0 = frec()
    dado(X + 38, yy); f1 = frec(); debe(f1 > f0, f"tocar una cifra: {f0} -> {f1}"); dado(X + 38, yy + (16 if ES < 2 else 20)); debe(frec() == f0, "y por debajo, vuelve")
    if ES != 1: dado((450, 300)[ES // 2], (62, 78)[ES // 2]); debe(HOJ[r.var("hoja")] == "TEC", "tocar los Hz: teclear"); dado(440, Y0 - 19, 500); r.tecla(14, 4, 90, 500); debe(r.var("hoja") == 0, "EXIT")
    dado(*((110, 60), (340, 96), (400, 80))[ES]); debe(frec() != 0, "A/B"); dado(*((110, 60), (340, 96), (400, 80))[ES]); debe(frec() == f0, "A/B, vuelta")
    onda(3); dado(130, 150); f1 = frec(); debe(f1 != f0, f"tocar el espectro: {f0} -> {f1}")
    run7300.dial(r.m, 40); r.ms(500); debe(frec() != f1, f"el dial es el de la radio: {f1} -> {frec()}"); r.foto("dial")
    dado(*((60, 95), (70, 30), (70, 30))[ES]); debe(HOJ[r.var("hoja")] == "MED", "tocar el medidor: los medidores"); r.ms(800); r.foto("medidores"); r.tecla(14, 4, 90, 500); debe(r.var("hoja") == 0, "EXIT cierra la hoja")
    menu(13); r.foto("escondido"); debe(r.var("oculto") == 1, "VER LA RADIO"); dado(300, 8, 900); debe(r.var("oculto") == 0, "PANEL: vuelve"); r.foto("vuelta")
    menu(14, 900); r.foto("ayuda"); debe(r.var("pag") == 4, "la ayuda"); dado(60, 246, 900); debe(r.var("pag") == 0, "vuelve de la ayuda")
if PARTE == 2:                                           # bandas, teclear, modos, niveles, espectro
    dado(34, 255) if ES == 1 else None; dado(*((317, 8), (103, 255), (20, 68))[ES]); h = AL // 2
    for i, lo, hi in ((2, 7000, 7300), (0, 1800, 2000), (9, 50000, 54000), (10, 70200, 70200), (4, 14000, 14350)): dado(*cel(i, 6, Y0, h), 800); debe(lo <= frec() / 1000 <= hi, f"banda {i}: {frec()}")
    dado(*cel(11, 6, Y0, h)); debe(HOJ[r.var("hoja")] == "TEC", "TECLEAR")
    def teclea(t):
        for c in t: dado(*cel({".": 5, "<": 6, "0": 11}.get(c, (int(c) - 1 if c.isdigit() and int(c) < 6 else int(c) + 1) if c.isdigit() else 0), 7, Y0, h), 160)
        dado(*cel(13, 7, Y0, h), 600); return frec()
    debe(teclea("7.0745") == 7074500, "7.0745"); r.foto("teclear"); debe(teclea("3573") == 3573000, "3573"); debe(teclea("144.<<<<14.1") == 14100000, "borrar y 14.1"); prueba(*cel(12, 7, Y0, h), "10", "PASO", 9)
    r.tecla(14, 4, 90, 500); debe(r.var("hoja") == 0, "EXIT cierra")
    if ES == 1:
        dado(171, 255); h = AL // 3
        for i, m in ((0, 0), (1, 1), (2, 3), (3, 7), (4, 4), (5, 8), (6, 2), (7, 5), (1, 1)): dado(*cel(i, 4, Y0, h)); debe(modo()[:2] == f"{m:02x}", f"modo {m}: {modo()}")
        y = Y0 + 2 * h; dado(*cel(0, 6, y, h)); debe(modo()[2:4] == "01", f"DATA: {modo()}"); r.foto("modo"); dado(*cel(0, 6, y, h)); debe(modo()[2:4] == "00", "DATA, fuera")
        for f in (1, 3, 2): dado(*cel(f, 6, y, h)); debe(modo()[4:] == f"0{f}", f"FIL{f}")
        prueba(340, y + 15, "1a03", "ancho -"); prueba(455, y + 15, "1a03", "ancho +"); r.tecla(14, 4, 90, 500); dado(34, 255)
    menu(11); r.ms(600); h = AL // 4
    for i, c in enumerate(("1401", "1402", "1403", "140a", "140b", "1412", "1406", "140c")): sube((8, 246)[i // 4], Y0 + h * (i % 4) + 18, 226, c, f"nivel {i}")
    r.foto("niveles"); menu(8); r.ms(700); h = AL // 2
    for i, v in ((0, 2500), (3, 25000), (7, 500000), (4, 50000)): dado(*cel(i, 8, Y0, h)); s = orden("271500")[6:]; debe(sum(int(s[2 * q:2 * q + 2]) * 100 ** q for q in range(5)) == v, f"ancho {v}: {s}")
    prueba(*cel(0, 4, Y0 + h, h), "271400", "FIJO", 2); prueba(*cel(1, 4, Y0 + h, h), "271700", "CONGELAR", 2); prueba(262, Y0 + h + 20, "271900", "nivel -"); prueba(455, Y0 + h + 20, "271900", "nivel +"); r.foto("espectro")
    dado(356, Y0 - 19, 900); h = AL // 2; debe(HOJ[r.var("hoja")] == "ONDA2", "MAS")
    for i, c, t, n in ((0, "271a00", "VELOCIDAD", 3), (1, "271d00", "VBW", 2), (2, "271c", "CENTRO", 3), (3, "271600", "BORDES", 3), (4, "271b", "VER EN TX", 2), (5, "271400", "MODO", 2)): prueba(*cel(i, 4, Y0, h), c, t, n)
    r.foto("espectro2")
if PARTE == 3:                                           # recepcion, transmision, CW, FM, split
    menu(0, 1300); h = AL * 30 // 115; hs = (AL - 2 * h) // 2; ys = Y0 + 2 * h
    for i, c, t, n in ((0, "11", "ATT", 2), (1, "1602", "PRE", 3), (2, "1665", "IP+", 2), (3, "1612", "AGC", 3), (4, "1a04", "TIEMPO AGC", 14), (5, "1656", "FILTRO", 2), (6, "1622", "NB", 2), (7, "1640", "NR", 2)): prueba(*cel(i, 6, Y0, h), c, t, n)
    dado(*cel(8, 6, Y0, h)); dado(*cel(8, 6, Y0, h)); debe(orden("1648") == "164801", "NOTCH manual"); prueba(*cel(9, 6, Y0, h), "1657", "ANCHO NOTCH", 3); prueba(*cel(11, 6, Y0, h), "1645", "MONITOR", 2)
    sube(8, ys + 18, 160, "1407", "PBT interior"); sube(8, ys + hs + 18, 160, "1408", "PBT exterior", .35); sube(184, ys + 18, 160, "140d", "NOTCH", .3); sube(184, ys + hs + 18, 160, "1402", "GANANCIA RF"); r.foto("recepcion")
    dado(340, Y0 - 19, 600); debe(orden("1407") == "14070128" and orden("1408") == "14080128", "PBT A 0")
    menu(1, 1300); h = AL * 30 // 115; hs = (AL - h) // 3
    for i, c, t, n in ((0, "1644", "COMP", 2), (1, "1658", "ANCHO TX", 3), (2, "1645", "MONITOR", 2), (3, "1646", "VOX", 2), (4, "1c01", "ACOPLADOR", 2)): prueba(*cel(i, 5, Y0, h), c, t, n)
    for i, c in enumerate(("140a", "140b", "140e", "1415", "1416", "1417")): sube((8, 246)[i // 3], Y0 + h + hs * (i % 3) + 18, 226, c, f"barra de TX {i}")
    r.foto("transmision"); menu(2, 1000); h = AL * 45 // 115; hs = (AL - h) // 2; prueba(*cel(0, 5, Y0, h), "1647", "BK-IN", 3)
    dado(*cel(1, 5, Y0, h)); debe(modo()[:2] == "03", "CW"); dado(*cel(2, 5, Y0, h)); debe(modo()[:2] == "07", "CW-R")
    for i, c in enumerate(("140c", "1409", "140f", "140a")): sube((8, 246)[i // 2], Y0 + h + hs * (i % 2) + 20, 226, c, f"barra de CW {i}", .45)
    r.foto("cw"); menu(3, 1000); h = AL // 3; dado(*cel(0, 4, Y0, h)); debe(modo()[:2] == "05", "FM"); r.ms(900)
    prueba(*cel(1, 4, Y0, h), "1642", "TONO TX", 2); prueba(*cel(1, 4, Y0 + h, h), "1643", "TSQL", 2); prueba(455, Y0 + 15, "1b00", "tono +"); prueba(262, Y0 + 15, "1b00", "tono -"); prueba(455, Y0 + h + 15, "1b01", "TSQL +"); sube(8, Y0 + 2 * h + 20, 464, "1403", "SQUELCH", .3); r.foto("fm")
    menu(4, 1000); prueba(*cel(0, 6, Y0, h), "0f", "SPLIT", 2); dado(*cel(2, 6, Y0, h), 600); debe(orden("2501")[4:] == orden("2500")[4:], "A=B")
    dif = lambda: (lambda b: sum(int(b[2 * i:2 * i + 2]) * 100 ** i for i in range(5)))(orden("2501")[4:]) - frec()
    for i, d in ((3, 1000), (4, 5000), (5, -5000)): dado(*cel(i, 6, Y0, h), 700); debe(dif() == d and orden("0f") == "0f01", f"SPLIT {d}: {dif()}")
    prueba(*cel(6, 6, Y0, h), "2101", "RIT", 2); prueba(*cel(7, 6, Y0, h), "2102", "XIT", 2); dado(455, Y0 + h + 15); dado(455, Y0 + h + 15); debe(orden("2100") == "2100200000", f"RIT +20: {orden('2100')}")
    for _ in range(4): dado(262, Y0 + h + 15)
    debe(orden("2100") == "2100200001", f"RIT -20: {orden('2100')}"); r.ms(500); r.foto("split"); dado(*cel(8, 6, Y0, h)); debe(orden("2100")[4:8] == "0000", "RIT A CERO")
if PARTE == 4:                                           # memorias, barrido, ecualizador, ajustes, cerrar
    menu(5, 2500); h = AL // 4; r.foto("memorias"); E = lambda: [r.mem("R_mem", 160)[20 * i + 15] for i in range(8)]
    debe(E() == [1] * 8, f"ocho vacias: {E()}"); m = lambda i: ((100, 340)[i // 4], Y0 + h * (i % 4) + h // 2 - 2)
    dado(353, Y0 - 19); debe(r.var("R_mguarda") == 1, "GUARDAR"); f0 = frec(); dado(*m(2), 1200); debe(E()[2] == 2 and len(orden("1a000003")) > 60, f"guardada en la 3: {E()}")
    run7300.dial(r.m, 200); r.ms(400); f1 = frec(); dado(353, Y0 - 19); dado(*m(2), 500); debe(r.var("R_mconf") == 3 and r.var("R_mguarda") == 1, "llena: pide otro toque"); r.foto("confirma"); a0 = orden("1a000003"); dado(353, Y0 - 19); debe(orden("1a000003") == a0, "sin el segundo toque, no se toca")
    dado(*m(2), 900); debe(frec() == f0, f"va a la memoria: {frec()}"); r.foto("elegida"); dado(215, Y0 - 19, 700); debe(frec() == f1, f"VFO: {frec()}")
    dado(*m(2), 900); dado(277, Y0 - 19, 900); debe(frec() == f0, "M > VFO"); dado(127, Y0 - 19, 2500); debe(r.var("R_mpag") == 12, "pagina de P1 y P2"); r.foto("p1p2")
    hzm = lambda c: (lambda b: sum(int(b[2 * i:2 * i + 2]) * 100 ** i for i in range(5)))(orden(c)[10:])
    f0 = frec(); dado(353, Y0 - 19); dado(*m(3), 500); dado(*m(3), 1000); debe(hzm("1a000100") == f0, f"guardada en P1, que ya venia llena: {hzm('1a000100')}"); run7300.dial(r.m, 4000); r.ms(300)
    f1 = frec(); dado(353, Y0 - 19); dado(*m(4), 500); dado(*m(4), 1000); debe(hzm("1a000101") == f1 > f0, f"guardada en P2: {hzm('1a000101')}"); dado(*m(4), 700)      # en la memoria: el barrido tiene que volver al VFO
    menu(6, 800); h = AL // 3; r.foto("barrido"); sube(8, Y0 + 2 * h + 25, 270, "1403", "SQUELCH", .5)
    for i in range(4):
        dado(*cel(i, 6, Y0, h), 900); f = [frec()]
        for _ in range(3): r.ms(250); f.append(frec())
        debe(len(set(f)) > 1 and r.var("R_barre") and (i > 1 or all(f0 - 100 <= v <= f1 + 100 for v in f)), f"busca {i}: {f}"); r.foto(f"barrido{i}") if i == 2 else None
        dado(*cel(5, 6, Y0, h), 500); f = frec(); r.ms(500); debe(frec() == f and not r.var("R_barre"), "PARAR")
    dado(*cel(6, 7, Y0 + h + 13, h - 6)); dado(334, Y0 + 2 * h + 25); dado(428, Y0 + 2 * h + 25)
    menu(10, 1300); h = AL // 3
    for i, c in enumerate(("1a050002", "1a050003", "1a050012", "1a050013")): a0 = orden(c); r.arrastra((8, 246)[i // 2] + 20, Y0 + h * (i % 2) + 20, (8, 246)[i // 2] + 180, Y0 + h * (i % 2) + 20); r.ms(400); debe(a0[-2:] == "05" and orden(c)[-2:] == "08", f"ecualizador {i}: {orden(c)}")
    prueba(218, Y0 + 2 * h + 15, "1a050001", "corta bajo +"); prueba(262, Y0 + 2 * h + 15, "1a050001", "corta sobre -"); r.foto("ecualizador")
    menu(12, 900); h = AL * 4 // 11; r.foto("ajustes"); prueba(*cel(1, 3, Y0, h), "1650", "BLOQUEO", 2); prueba(*cel(2, 3, Y0, h), "10", "PASO DEL DIAL", 9); sube(8, Y0 + 2 * h + 20, 464, "1419", "BRILLO"); dado(*cel(3, 3, Y0, h)); id0 = r.var("idioma"); dado(*cel(0, 3, Y0, h), 600); debe(r.var("idioma") != id0, "IDIOMA"); r.foto("idioma"); dado(*cel(0, 3, Y0, h), 600)
    r.tecla(14, 4, 90, 500); menu(15, 900); r.foto("cerrada"); debe(r.var("m_on") == 0 and "paneles.off" in r.log(), "CERRAR APP")
NIVELES = (("NIV. REF.", "271900"), ("BRILLO", "1419"), ("POTENCIA", "140a"), ("MICRO", "140b"), ("NIV. PROC", "140e"), ("NIV. MONI", "1415"), ("NIV. NB", "1412"), ("NIV. DNR", "1406"), ("VOLUMEN", "1401"), ("GAN. RF", "1402"), ("SQUELCH", "1403"),
    ("VEL. CW", "140c"), ("TONO CW", "1409"), ("RET. BK", "140f"), ("GAN. VOX", "1416"), ("ANTI VOX", "1417"))
def ventana_nivel(n, o):                                 # + y - con la ventana del nivel, y arrastrar su barra
    debe(VEN[r.var("ventana")] == "NIV", f"{n}: su ventana"); y = HY + 1 + 38; a0 = orden(o); r.toca(380, y, 90, 500); a1 = orden(o); r.toca(100, y, 90, 500); a2 = orden(o); r.toca(100, y, 90, 500); a3 = orden(o)
    debe(a0 != a1 or a2 != a3, f"{n}: " + " ".join(x[len(o):] for x in (a0, a1, a2, a3)))
    if o != "271900": r.arrastra(160, y, 240, y); r.ms(400); s = int(orden(o)[len(o):]); debe(abs(s - 127) < 14, f"{n}, la barra a la mitad: {s}")
if PARTE == 5 and ES != 1:                               # la rejilla de funciones, celda a celda
    debe(len(FUN) == 65, f"{len(FUN)} funciones"); onda(10)
    for n, o, k in (("ATT", "11", 2), ("IPO", "1602", 3), ("AGC", "1612", 3), ("NB", "1622", 2), ("DNR", "1640", 2), ("SPLIT", "0f", 2), ("PROC", "1644", 2), ("VOX", "1646", 2), ("ACOPL.", "1c01", 2), ("MONI", "1645", 2), ("RIT", "2101", 2), ("XIT", "2102", 2), ("BK-IN", "1647", 3), ("TONO TX", "1642", 2),
        ("TSQL", "1643", 2), ("IP+", "1665", 2), ("FORMA", "1656", 2), ("TWIN PK", "164f", 2), ("PASO", "10", 9), ("BLOQUEO", "1650", 2)):
        if n == "TONO TX": orden("0605")
        if n == "TWIN PK": orden("0604")
        if n == "IP+": orden("0601"); r.ms(300)
        r.ms(300) if n in ("TONO TX", "TWIN PK") else None
        a0 = orden(o); q = [a0]
        for _ in range(k): fun(n, 350); q.append(orden(o))
        debe(len(set(q[:-1])) == k and q[-1] == a0 and HOJ[r.var("hoja")] == "MENU", f"FUNC {n}: " + " ".join(x[len(o):] for x in q))
    orden("0601"); r.ms(400)
    for p in range(3):
        while r.var("V_pag") % 3 != p: dado(446, (258, 0, 230)[ES], 400)
        r.ms(1500); r.foto(f"func{p + 1}")
    dado(34, 130, 400); debe(r.var("V_pag") % 3 == 0, "PAG: la siguiente")
    run7300.dial(r.m, 40); r.ms(500); f0 = frec(); fun("A/B"); f1 = frec(); fun("A/B"); debe(frec() == f0 and f1 != f0, f"A/B: {f0} {f1}"); fun("A=B"); debe(orden("2501")[4:] == orden("2500")[4:], "A=B")
    for n, h in (("BANDA", "BANDA"), ("TECLEAR", "TEC"), ("MEDIDOR.", "MED"), ("BARRIDO", "SCAN")): fun(n); debe(HOJ[r.var("hoja")] == h, f"FUNC {n}")
    for n, w in (("VELOC.", "VEL"), ("MODO", "MODO"), ("FILTRO", "DSP")): fun(n); debe(VEN[r.var("ventana")] == w and r.var("hoja") == 0, f"FUNC {n}: su ventana")
    v0 = r.var("X_vista"); fun("VISTA"); debe(r.var("X_vista") != v0, "VISTA"); fun("VISTA"); fun("DECIR"); fun("RIT A 0"); debe(orden("2100")[4:8] == "0000", "RIT A 0")
    fun("NB"); dado(377, (258, 0, 230)[ES], 400); debe(r.var("hoja") == 0, "VOLVER")
if PARTE in (8, 9) and ES != 1:                          # los niveles, uno a uno
    for n, o in NIVELES[8 * (PARTE - 8):][:8]:
        fun(n, 500); ventana_nivel(n, o)
    r.foto("nivel"); dado(150, 40, 300)
if PARTE == 5 and ES == 1:                               # las teclas de abajo, con MORE, y EXTEND
    onda(10); dado(240, 255, 500); ventana_nivel("REF.LEV", "271900"); r.foto("ref"); dado(447, 220, 500); ventana_nivel("MAX-Po", "140a"); r.tecla(14, 4, 90, 500); debe(r.var("ventana") == 0, "EXIT cierra la ventana")
    elige(171, 255, "SPAN", 4, ((0, bcd(500000)), (7, bcd(2500)), (4, bcd(25000))), "271500")
    dado(34, 255); debe(r.var("V_mas") == 1, "MORE"); r.foto("mas"); prueba(240, 255, "0f", "SPLIT", 2)
    for x, h in ((103, "BANDA"), (171, "MODO"), (308, "SCAN"), (377, "MEM")): dado(x, 255, 700); debe(HOJ[r.var("hoja")] == h, h); r.tecla(14, 4, 90, 500); debe(r.var("hoja") == 0, "EXIT")
    dado(445, 255, 700); debe(r.var("X_vista") & 2048, "EXTEND"); onda(30); r.foto("extend"); f0 = frec(); dado(72, 50); debe(frec() > f0, "con EXTEND, las cifras"); dado(72, 66); debe(frec() == f0, "y por debajo"); onda(3); dado(130, 120); debe(frec() != f0, "y el espectro")
    dado(34, 255); elige(171, 255, "SPAN", 4, ((3, bcd(50000)), (4, bcd(25000))), "271500"); onda(10); r.foto("extend2"); dado(34, 255); dado(445, 255, 700); debe(not r.var("X_vista") & 2048, "EXTEND, fuera"); onda(10); r.foto("normal"); dado(34, 255); debe(r.var("V_mas") == 0, "MORE, vuelta")
if PARTE in (6, 7) and ES != 1 and not PI:                          # las ventanas
    onda(12)
    if ES == 0: dado(280, 255, 500); dado(280, 255, 700)      # un solo VFO: sus celdas
    y = (98, 0, 106)[ES]; X = {0: (23, 69, 115, 161, 207, 253), 2: (34, 103, 445, 240, 309, 377)}[ES]; sp = ((360, 255), 0, (84, 255))[ES]; m = ((445, 26), 0, (25, 85))[ES]
if PARTE == 6 and ES != 1 and not PI:
    elige(X[0], y, "ATT", 2, ((1, "20"), (0, "00")), "11"); elige(X[1], y, "PRE", 3, ((2, "02"), (0, "00"), (1, "01")), "1602"); elige(X[3], y, "AGC", 3, ((0, "01"), (2, "03"), (1, "02")), "1612")
    for i, e in ((1, "10"), (2, "01"), (0, "00")): k = abre(X[2], y, "NOTCH"); dado(*k(i, 3), 600); e1 = orden("1641")[-1] + orden("1648")[-1]; debe(e1 == e and r.var("ventana") == 0, f"NOTCH {i}: {e1}")
    prueba(X[4], y, "1622", "NB", 2); prueba(X[5], y, "1640", "DNR", 2)
    if ES == 2:
        for i in (0, 2, 1): k = abre(171, y, "FIL"); dado(*k(i, 3), 600); debe(modo()[4:] == f"0{i + 1}", f"FIL{i + 1}: {modo()}")
    for i, w in enumerate((0, 1, 3, 7, 2, 5, 4, 8)): k = abre(*m, "MODO"); dado(*k(i, 4), 600); debe(modo()[:2] == f"{w:02x}" and r.var("ventana") == 0, f"modo {w}: {modo()}")
    k = abre(*m, "MODO"); dado(*k(1, 4), 600); k = abre(*m, "MODO"); r.foto("v_modo"); dado(*k(8, 4), 600); debe(modo()[2:4] == "01", f"DATA: {modo()}"); k = abre(*m, "MODO"); dado(*k(8, 4), 600); debe(modo()[2:4] == "00", "DATA, fuera")
    for i in (0, 2, 1): k = abre(*m, "MODO"); dado(*k(9 + i, 4), 600); debe(modo()[4:] == f"0{i + 1}", f"FIL{i + 1}")
if PARTE == 7 and ES != 1 and not PI:
    elige(*sp, "SPAN", 4, ((0, bcd(500000)), (7, bcd(2500)), (2, bcd(100000)), (4, bcd(25000))), "271500")
    onda(4); k = abre(*sp, "SPAN"); r.foto("v_span"); dado(*sp, 500); debe(r.var("ventana") == 0, "la misma tecla la cierra"); abre(*sp, "SPAN"); a0 = frec(); s0 = orden("271500"); fuera(); debe(r.var("ventana") == 0 and frec() == a0 and orden("271500") == s0, "tocar fuera la cierra, y no mueve el dial"); abre(*sp, "SPAN"); r.tecla(14, 4, 90, 500); debe(r.var("ventana") == 0, "EXIT la cierra")
    if ES == 0:
        for i, e in ((0, "02"), (1, "01"), (2, "00")): k = abre(440, 255, "VEL"); dado(*k(i, 4), 600); debe(orden("271a00")[6:] == e, f"SPEED {i}")
        k = abre(440, 255, "VEL"); dado(*k(3, 4), 600); debe(orden("271700")[6:] == "01", "STOP"); k = abre(440, 255, "VEL"); dado(*k(2, 4), 600); debe(orden("271700")[6:] == "00" and orden("271a00")[6:] == "00", "y otra vez en marcha")
    for i in (range(6) if ES == 0 else range(4)):
        k = abre(*((80, 36), 0, (240, 30))[ES], "MED"); dado(*k(i, 3 if ES == 0 else 4), 500); q = r.var("X_vista"); debe((q >> 8 & 7 if ES == 0 else q >> 5 & 3) == i and r.var("ventana") == 0, f"medidor {i}"); r.foto(f"medidor{i}")
    x0 = lambda: max(2, min(242, r.var("V_x") - 118)); abre(*((380, 98), 0, (400, 30))[ES], "DSP"); a0 = [orden("1407"), orden("1408")]
    dado(x0() + 212, HY + 50); a1 = [orden("1407"), orden("1408")]; debe(a1[0] > a0[0] and a1[1] > a0[1], f"SHIFT: {a0} {a1}"); dado(x0() + 25, HY + 50); r.foto("v_shift")
    dado(x0() + 90, HY + 97); debe(r.var("V_pest") == 1, "WIDTH"); prueba(x0() + 25, HY + 50, "1a03", "WIDTH -"); prueba(x0() + 212, HY + 50, "1a03", "WIDTH +")
    dado(x0() + 148, HY + 97); dado(x0() + 212, HY + 50, 500); debe(orden("1648") == "164801", "NOTCH: se pone"); prueba(x0() + 212, HY + 50, "140d", "NOTCH +"); r.foto("v_notch")
    dado(x0() + 206, HY + 97); a0 = orden("1408"); prueba(x0() + 212, HY + 50, "1407", "INNER +"); debe(orden("1408") == a0, "INNER: el otro no se mueve"); dado(20, 200, 500)
    dado(435, (8, 0, 257)[ES], 500); ventana_nivel("el nivel de arriba" if ES == 0 else "MULTI", "271900"); dado(20, 200, 500)
    dado((120, 0, 140)[ES], 255); onda(20); r.foto("cascada"); abre(*sp, "SPAN"); r.foto("cascada_v"); onda(6); r.tecla(14, 4, 90, 500); r.foto("cascada_sin"); debe(r.var("ventana") == 0, "sobre la cascada")
    if ES == 0:                                          # dos en alto: la fila del otro VFO
        dado(280, 255, 600); dado(280, 255, 900); debe(r.var("X_vista") & 4096, "en alto"); r.foto("alto")
        for x, o, n in ((23, "0f", "SPLIT"), (69, "2101", "RIT"), (115, "2102", "XIT")): prueba(x, 215, o, n, 2)
        run7300.dial(r.m, 40); r.ms(500); f0 = frec(); dado(207, 215); f1 = frec(); dado(207, 215); debe(f1 != f0 and frec() == f0, f"A/B: {f0} {f1}"); dado(253, 215); debe(orden("2501")[4:] == orden("2500")[4:], "A=B"); dado(161, 215); debe(HOJ[r.var("hoja")] == "SPLIT", "Hz: SPLIT Y RIT"); r.tecla(14, 4, 90, 500)
    else:
        dado(252, 255, 600); onda(15); r.foto("expand"); f0 = frec(); dado(86, 40); debe(frec() > f0, "con EXPAND, las cifras"); dado(86, 60); debe(frec() == f0, "y por debajo")
        HY = 92; elige(34, 80, "ATT", 2, ((1, "20"), (0, "00")), "11")
    r.foto("fin")
if PARTE == 6 and ES == 1:                               # el espectro de tres maneras, con una ventana encima
    onda(12); dado(377, 255); onda(8); r.foto("sin_cascada"); k = abre(171, 255, "SPAN"); onda(4); r.foto("v_span"); r.tecla(14, 4, 90, 500); onda(4); r.foto("sin_ventana"); dado(377, 255); onda(8)
    k = abre(171, 255, "SPAN"); onda(6); r.foto("cascada_v"); a0 = frec(); s0 = orden("271500"); fuera(); debe(r.var("ventana") == 0 and frec() == a0 and orden("271500") == s0, "tocar fuera la cierra, y no mueve el dial"); r.foto("cascada_sin")
    for _ in range(2): menu(12, 900); dado(*cel(4, 3, Y0, AL * 4 // 11), 600); v1 = r.var("X_vista") & 128; r.tecla(14, 4, 90, 500); onda(4); r.foto(f"vfos{v1}")
    debe(r.var("X_vista") & 128 == 0, "1 VFO y 2 VFO")
if PARTE == 10:                                          # los botones y los mandos de la radio
    def tec(n, ms=120, luego=500): r.tecla(13 + n // 8, n % 8, ms, luego)
    def gira(b, n):                                      # un mando: su contador en la tabla del frontal
        run7300.front_set(r.m, {b: (r.m.bus.front.table[b] + n) & 255}); r.ms(400)
    def corta(n, o, nombre, veces):
        a0 = orden(o); q = [a0]
        for _ in range(veces): tec(n); q.append(orden(o))
        debe(len(set(q[:-1])) == veces and q[-1] == a0, f"{nombre}: " + " ".join(x[len(o):] for x in q))
    H = lambda: HOJ[r.var("hoja")]; V = lambda: VEN[r.var("ventana")]; suelto = lambda: debe(r.var("t_apr") == 0 and r.u32(r.R["ic__input_grab"]) == 0, "la entrada vuelve a la radio")
    onda(4); corta(8, "1602", "P.AMP", 3); corta(10, "1622", "NB", 2); corta(11, "1640", "NR", 2); corta(2, "1646", "VOX", 2); suelto()
    e = []
    for _ in range(4): e.append(orden("1641")[-1] + orden("1648")[-1]); tec(9)
    debe(e == ["00", "10", "01", "00"], f"NOTCH: {e}")
    a0 = orden("11"); tec(8, 900); a1 = orden("11"); tec(8, 900); debe(a0 != a1 and orden("11") == a0, f"P.AMP larga, el atenuador: {a0} {a1}")
    nb = orden("1622"); tec(10, 900); debe(V() == "NIV" and orden("1622") == nb, "NB larga: su nivel"); r.foto("nb"); a0 = orden("1412"); gira(29, 5); debe(orden("1412") > a0, f"MULTI: NB {a0} {orden('1412')}")
    r.ms(3200); debe(V() == "NO", "la ventana se quita sola"); tec(26); debe(V() == "NIV", "MULTI: ensena el nivel"); v = r.var("V_niv"); tec(26); debe(r.var("V_niv") != v, "MULTI otra vez: el siguiente")
    tec(26, 900); a0 = orden("271900"); gira(29, 3); a1 = orden("271900"); gira(29, 253); debe(a0 != a1 and orden("271900") == a0, f"MULTI: nivel de referencia {a0} {a1}"); r.foto("ref_multi")
    tec(3); debe(H() == ("AJU", "MENU", "AJU")[ES], "MENU: " + H()); tec(3); debe(H() == "NO", "MENU otra vez: se cierra"); tec(4); debe(H() == ("MENU", "RX", "MENU")[ES], "FUNCTION: " + H()); r.foto("function"); tec(12); debe(H() == "NO", "EXIT")
    v = r.var("X_vista"); tec(5); debe(r.var("X_vista") == v ^ (2048 if PI else 1), "M.SCOPE"); tec(5); tec(5, 900); debe(H() == "ONDA", "M.SCOPE larga"); tec(12); tec(6, 120, 900); debe(H() == "NIVEL", "QUICK: " + H()); tec(12); suelto()
    f0 = frec(); tec(16); f1 = frec(); debe(f1 != f0, f"A/B, de la radio: {f0} {f1}"); tec(16); tec(23); debe(orden("0f") == "0f01", "SPLIT, de la radio"); r.ms(500); debe(P("SPLIT") == 1, "y el panel lo sabe"); tec(23)
    tec(20); debe(orden("2101") == "210101", "RIT, de la radio"); a0 = orden("2100"); gira(29, 4); debe(orden("2100") != a0 and orden("271900") == "271900000000"[:len(orden("271900"))] or orden("2100") != a0, f"y con RIT, el MULTI es suyo: {a0} {orden('2100')}"); r.foto("rit"); tec(20)
    a0 = orden("1407") + orden("1408"); gira(27, 5); debe(orden("1407") + orden("1408") != a0, "TWIN PBT, de la radio"); r.ms(300); debe(P("PBT1") == int(orden("1407")[4:]), "y el panel lo sabe")
    f0 = frec(); run7300.dial(r.m, 30); r.ms(400); debe(frec() != f0, "el dial"); tec(3, 1000); debe(r.var("oculto") == 1, "MENU larga: la pantalla de la radio"); r.foto("radio")
    tec(3); r.foto("menu_radio"); suelto(); tec(12); dado(300, 8, 900); debe(r.var("oculto") == 0, "y se vuelve"); tec(6, 1500, 900); r.foto("lista"); tec(12)
if PI and PARTE == 1:                                    # las tres pantallas, las teclas de abajo y las cifras
    S = lambda: (lambda b: (b[3] & 127) | (b[4] & 127) << 7 | (b[5] & 3) << 14)(r.fs().read_file(SET)); v = lambda: r.var("X_vista"); v0 = v()
    r.foto("sin_datos"); onda(26); r.foto("panel"); debe(orden("2710") == "271001", "el espectro, encendido")
    for x, g, n_ in ((330, 2, "AUDIO"), (390, 128, "DUAL"), (450, 2048, "EXPD")): dado(x, 255); debe(v() == v0 ^ g, f"{n_}: {v()}"); onda(8); r.foto("vista_" + n_.lower()); debe(S() == v(), f"{n_}, guardado"); dado(x, 255); debe(v() == v0, f"{n_}, vuelta"); onda(3)
    for g in (1, 2, 0): dado(270, 255); onda(4); r.ms(700); debe((v() >> 14 & 3) == g and S() == v(), f"GAIN {g}"); r.foto(f"gain{g}")
    dado(100, 80); debe(v() & 8192, "la S, en dBm"); onda(2); r.foto("dbm"); dado(100, 80); debe(not v() & 8192, "y en S")
    prueba(90, 255, "271400", "CENT/FIX", 2); prueba(150, 255, "271700", "HOLD", 2)
    f0 = frec(); dado(48, 46); f1 = frec(); debe(f1 > f0, f"tocar una cifra: {f0} -> {f1}"); dado(48, 66); debe(frec() == f0, "y por debajo, vuelve"); dado(205, 56); debe(HOJ[r.var("hoja")] == "TEC", "tocar los Hz: teclear"); r.tecla(14, 4, 90, 500)
    dado(48, 46); f0 = frec()                            # el A, en otra frecuencia que el B
    for x, y in ((360, 56), (360, 32)): dado(x, y); f1 = frec(); dado(x, y); debe(frec() == f0 and f1 != f0, f"A/B: {f1}")
    onda(3); dado(130, 160); f1 = frec(); debe(f1 != f0, f"tocar el espectro: {f0} -> {f1}"); run7300.dial(r.m, 40); r.ms(500); debe(frec() != f1, "el dial es el de la radio")
    dado(390, 255); onda(5); f0 = frec(); dado(64, 46); debe(frec() > f0, "un VFO: las cifras"); dado(64, 68); debe(frec() == f0, "y por debajo"); dado(290, 32); debe(frec() != f0, "un VFO: A/B"); dado(290, 32)
    for i, o, n_, n in ((0, "1602", "P.AMP", 3), (1, "11", "ATT", 2), (4, "1622", "NB", 2), (5, "1640", "NR", 2), (7, "2101", "RIT", 2)): prueba(358 + 80 * (i & 1), 34 + 24 * (i >> 1), o, "un VFO: " + n_, n)
    r.foto("uno"); dado(390, 255); menu(13); debe(r.var("oculto") == 1, "VER LA RADIO"); r.foto("escondido"); dado(300, 8, 900); debe(r.var("oculto") == 0, "PANEL: vuelve"); menu(14, 900); debe(r.var("pag") == 4, "la ayuda"); r.foto("ayuda"); dado(60, 246, 900); debe(r.var("pag") == 0, "vuelve de la ayuda")
if PI and PARTE == 6:                                    # los ajustes y sus ventanas
    onda(12); y = 103; X = lambda i: 30 + 60 * i
    prueba(X(0), y, "1602", "P.AMP", 3); prueba(X(1), y, "11", "ATT", 2); prueba(X(4), y, "1622", "NB", 2); prueba(X(5), y, "1640", "NR", 2); prueba(X(6), y, "0f", "SPLIT", 2); prueba(X(7), y, "2101", "RIT", 2)
    elige(X(2), y, "AGC", 3, ((0, "01"), (2, "03"), (1, "02")), "1612")
    for i, e in ((1, "10"), (2, "01"), (0, "00")): k = abre(X(3), y, "NOTCH"); dado(*k(i, 3), 600); e1 = orden("1641")[-1] + orden("1648")[-1]; debe(e1 == e and r.var("ventana") == 0, f"NOTCH {i}: {e1}")
    m = (30, 32)
    for i, w in enumerate((0, 1, 3, 7, 2, 5, 4, 8)): k = abre(*m, "MODO"); dado(*k(i, 4), 600); debe(modo()[:2] == f"{w:02x}" and r.var("ventana") == 0, f"modo {w}: {modo()}")
    k = abre(*m, "MODO"); dado(*k(1, 4), 600); k = abre(*m, "MODO"); r.foto("v_modo"); dado(*k(8, 4), 600); debe(modo()[2:4] == "01", f"DATA: {modo()}"); r.foto("data")
if PI and PARTE == 7:
    onda(12); sp = (30, 255)
    elige(*sp, "SPAN", 4, ((0, bcd(500000)), (7, bcd(2500)), (4, bcd(25000))), "271500"); onda(4); k = abre(*sp, "SPAN"); onda(4); r.foto("v_span"); a0 = frec(); fuera(); debe(r.var("ventana") == 0 and frec() == a0, "tocar fuera la cierra"); onda(2); r.foto("sin_ventana")
    for i, e in ((0, "02"), (1, "01"), (2, "00")): k = abre(210, 255, "VEL"); dado(*k(i, 4), 600); debe(orden("271a00")[6:] == e, f"SPEED {i}")
    for i in range(6): k = abre(360, 80, "MED"); dado(*k(i, 3), 500); debe(r.var("X_vista") >> 8 & 7 == i and r.var("ventana") == 0, f"medidor {i}"); r.foto(f"medidor{i}")
    abre(95, 32, "DSP"); r.foto("v_dsp"); fuera(); dado(435, 8, 500); ventana_nivel("el nivel de arriba", "271900"); dado(20, 200, 500)
    dado(450, 255, 600); onda(30); r.foto("expd"); f0 = frec(); dado(48, 46); debe(frec() > f0, "con EXPD, las cifras"); dado(48, 66); debe(frec() == f0, "y por debajo"); run7300.dial(r.m, 400); r.ms(300); onda(6); r.foto("expd_dial"); k = abre(*sp, "SPAN"); dado(*k(3, 4), 600); onda(4); r.foto("expd_span")
if PARTE == 11:                                          # el sonido al hablar
    orden("2600010002"); r.ms(500); menu(1, 900); dado(340, Y0 - 19, 1300); debe(HOJ[r.var("hoja")] == "AUD", "SONIDO"); h = AL // 4; r.foto("sonido")
    for i, n in ((1, "MID"), (2, "NAR"), (0, "WIDE")): dado(*cel(i, 5, Y0, h), 900); debe(orden("1658") == f"16580{i}", f"{n}: {orden('1658')}"); debe(P("TBC") == int(orden(f"1a05001{4 + i}")[-2:]), f"sus cortes: {P('TBC')}")
    prueba(*cel(3, 5, Y0, h), "1644", "COMP", 2); prueba(*cel(4, 5, Y0, h), "1645", "MONITOR", 2); y = Y0 + h + 14
    for x, q, n in ((218, "31", "corta bajo +"), (24, "30", "corta bajo -"), (262, "20", "corta sobre -"), (455, "30", "corta sobre +")): dado(x, y, 500); debe(orden("1a050014")[-2:] == q, f"{n}: {orden('1a050014')}")
    for x, c, n in ((8, "1a050012", "graves"), (168, "1a050013", "agudos")): a0 = orden(c); r.arrastra(x + 72, Y0 + 2 * h + 18, x + 120, Y0 + 2 * h + 18); r.ms(400); debe(orden(c) != a0, f"{n}: {a0} {orden(c)}")
    sube(328, Y0 + 2 * h + 18, 144, "140b", "MICRO"); sube(8, Y0 + 3 * h + 18, 226, "140e", "COMPRESOR"); sube(246, Y0 + 3 * h + 18, 226, "1415", "MONITOR")
    orden("1a05001412"); orden("164401"); orden("165801"); r.ms(1500); dado(340, Y0 - 19, 1200); debe((orden("1658"), orden("1a050014"), orden("1644")) == ("165800", "1a05001430", "164400"), f"ESSB: {orden('1658')} {orden('1a050014')} {orden('1644')}"); r.foto("essb")
    orden("2600050001"); r.ms(1500); r.foto("en_fm"); a0 = orden("1a050014"); dado(218, y); debe(orden("1a050014") == a0, "en FM no cambia los cortes de SSB")
no = [x for x in r.log().split("\n") if "paneles.no" in x]; debe(not no, f"la radio no ha dicho que no: {no[:6]}")
debe(not tx[0], "no transmite")
print("RESULTADO: PANELES", a[0], PARTE, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
