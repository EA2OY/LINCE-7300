# SPDX-License-Identifier: GPL-3.0-only
"""CARRERAS en la radio emulada.
    probar_coches.py PARTE [salida] [en]      partes: menus, viaje, carrera, mandos, etapaN (0 a 5)"""
import struct, sys
import radio_app as ra
from radio_app import run7300
PARTE = sys.argv[1]; OUT = sys.argv[2] if len(sys.argv) > 2 else "work/c1"; EN = "en" in sys.argv[3:]
mal = 0
def debe(si, que):
    global mal
    if not si: mal += 1
    r.paso("bien" if si else "MAL", que)
r = ra.Radio("RACING.ICM", "g_porton_w", "coches_" + PARTE + ("_en" if EN else ""), OUT, [] if PARTE == "falta" else [("IC-7300/COCHES.BIN", (ra.p.RAIZ / "mods/coches/COCHES.BIN").read_bytes())], idioma=not EN)
r.espera("coches.listo", 8000); r.ms(1500)
MENU, ETAPA, JUEGO, PAUSA, AJ, FALTA = range(6)
CAMPOS = "fase t_fase modo etapa tramo_n vuelta puesto z x v vol_ tiempo puntos total mejor ultima t_vuelta marcha rpm choque fuera gana rec frena s0 s1".split()
def j(): return dict(zip(CAMPOS, struct.unpack("<26i", r.mem("jg", 104))))
pag = lambda: r.var("pag")
def gira(n): run7300.front_set(r.m, {24: (r.m.bus.front.table[24] + n) & 255})
def dedo(x, y, si): run7300.touch(r.m, x, y, si)
def curva(z): return struct.unpack("<h", r.m.uc.mem_read(r.var("tr") + int(z // 1280) % r.var("n_tr") * 12 + 4, 2))[0]
def piloto(ms, fotos=(), hasta=lambda q: False, nombre="v"):      # conduce mirando la curva; con el dedo
    puesto = 0; t0 = r.u32(ra.p.MS); f = list(fotos)
    while (t := r.u32(ra.p.MS) - t0) < ms:
        q = j()
        if hasta(q) or pag() != JUEGO: break
        if f and t >= f[0]: r.foto(f"{nombre}_{f.pop(0)}")
        c = curva(q["z"] + 1331 + q["v"] // 3); quiere = q["x"] - c * 3; l = -1 if quiere > 30 else 1 if quiere < -30 else 0
        fr = abs(c) > 30 and q["v"] > 66 * 256
        n = 3 if fr and not l else l
        if n != puesto:
            if puesto: dedo(60 if puesto == -1 else 420 if puesto == 1 else 240, 200, False)
            if n: dedo(60 if n == -1 else 420 if n == 1 else 240, 200, True)
            puesto = n
        r.ms(60)
    if puesto: dedo(240, 200, False); r.ms(60)
    return j()
if PARTE == "falta": debe(pag() == FALTA, "avisa de que falta el archivo"); r.foto("1")
if PARTE == "menus":
    debe(pag() == MENU, "menu"); r.foto("1_menu"); r.toca(350, 90); r.ms(500); debe(pag() == ETAPA, "circuitos"); r.foto("2_etapas"); r.toca(20, 15); r.ms(300)
    r.toca(130, 135); r.ms(500); debe(pag() == AJ, "ajustes"); r.foto("3_ajustes"); v = r.var("idioma"); r.toca(400, 54); r.ms(400); debe(r.var("idioma") != v, "idioma"); r.foto("4_idioma"); r.toca(400, 54); r.ms(300)
    r.toca(400, 134); r.ms(300); r.toca(400, 174); r.ms(300); debe(r.mem("cfg", 8)[4:7] == bytes((2, 6, 7)), f"volumenes {r.mem('cfg', 8)[4:]}"); r.arrastra(200, 240, 200, 50); r.ms(700); r.foto("5_mas"); r.arrastra(200, 240, 200, 50); r.arrastra(200, 240, 200, 50); r.ms(700); r.foto("6_fin"); r.toca(20, 15); r.ms(400); debe(pag() == MENU, "vuelve")
    r.toca(350, 135); r.ms(500); r.foto("7_ayuda"); r.tecla(14, 4); r.ms(300); r.toca(130, 180); r.ms(400); debe(r.var("idioma") != v, "idioma en el menu"); r.foto("8_ingles")
if PARTE == "mandos":
    r.toca(130, 90); r.ms(1500); debe(pag() == JUEGO, "viaje"); r.ms(3200)
    for i, (b, n) in enumerate((((3, -1), (4, 1)))): pass
    r.ms(2500); x = j()["x"]; r.tecla(13, 3, 500, 50); debe(j()["x"] < x - 40, f"MENU a la izquierda: {x} {j()['x']}"); x = j()["x"]; r.tecla(13, 4, 700, 50); debe(j()["x"] > x + 40, "FUNCTION a la derecha")
    x = j()["x"]; [(gira(-8), r.ms(60)) for _ in range(6)]; debe(j()["x"] < x - 30, f"DIAL a la izquierda {x} {j()['x']}"); r.foto("1_dial"); r.ms(700); debe(abs(r.var("volante", True)) < 10, "el DIAL vuelve al centro")
    v = j()["v"]; r.tecla(13, 6, 700, 50); debe(j()["v"] < v - 2000, f"QUICK frena {v} {j()['v']}"); r.tecla(14, 4); r.ms(300); debe(pag() == PAUSA, "pausa"); r.foto("2_pausa"); z = j()["z"]; r.ms(500); debe(j()["z"] == z, "parado"); r.toca(240, 66); r.ms(500); debe(pag() == JUEGO and j()["z"] > z, "sigue")
    r.ms(2500); r.m.uc.mem_write((r.M["cfg"] + r.u32(r.R["ic__mod_delta"])) & 0xFFFFFFFF, r.mem("cfg", 7) + b"\0"); v = j()["v"]; r.ms(700); debe(j()["v"] < v, "sin gas automatico, se para solo")
    v = j()["v"]; r.tecla(15, 0, 900, 50); debe(j()["v"] > v, f"A/B acelera {v} {j()['v']}"); v = j()["v"]; r.tecla(15, 7, 500, 50); debe(j()["v"] < v - 2000, "SPLIT frena")
    run7300.front_set(r.m, {15: 1}); r.ms(2500); run7300.front_set(r.m, {15: 2}); x = j()["x"]; [(gira(8), r.ms(60)) for _ in range(5)]; v = j()["v"]; r.foto("2b_mano"); r.ms(300); debe(j()["v"] < v and j()["x"] > x + 40, f"V/M, freno de mano: {x} {j()['x']}"); run7300.front_set(r.m, {15: 0})
    r.m.uc.mem_write((r.M["cfg"] + r.u32(r.R["ic__mod_delta"])) & 0xFFFFFFFF, r.mem("cfg", 7) + b"\1"); r.ms(1500)
    for _ in range(90):                                  # fuera de la carretera, hasta chocar
        dedo(60, 200, j()["x"] > -430); r.ms(120)
        if j()["choque"]: break
    r.ms(150); r.foto("3_choque"); debe(j()["choque"] > 0, "choque"); dedo(60, 200, False); r.ms(1800); debe(j()["choque"] == 0 and abs(j()["x"]) < 60, "vuelve a la pista")
if PARTE == "viaje":
    r.toca(130, 90); r.ms(700); r.foto("0"); q = piloto(100000, (3500, 8000, 14000, 20000, 27000, 34000, 41000, 50000), lambda q: q["tramo_n"] == 1); print(q); debe(q["tramo_n"] == 1, "primer control"); r.foto("control"); r.ms(1500); r.foto("etapa2"); q = piloto(4000, (3000,), nombre="w")
if PARTE.startswith("etapa"):
    k = int(PARTE[5]); r.toca(350, 90); r.ms(500); r.toca(100 + 230 * (k & 1), 75 + 74 * (k >> 1)); r.ms(900); r.foto("0"); q = piloto(26000, (5000, 9000, 13000, 17000, 21000, 25000)); print(q); debe(q["etapa"] == k and q["v"] > 0, "corre")
if PARTE == "carrera":
    r.toca(350, 90); r.ms(500); r.toca(100, 75); r.ms(900); q = piloto(160000, (3300, 9000, 40000), lambda q: q["fase"] == 4); print(q); debe(q["fase"] == 4, "acaba"); r.ms(2500); r.foto("fin")
print([int(l.split("=")[1], 16) for l in r.log().splitlines() if "fps" in l])
r.paso("RESULTADO:", "FAIL" if mal else "PASS", mal); sys.exit(mal > 0)
