# SPDX-License-Identifier: GPL-2.0-only
"""JUEGOS de dos jugadores en la radio emulada: TWIN PBT contra DIAL, las teclas de cada mano y dos mandos por LINCE-BUS.
    base/venv/Scripts/python herramientas/probar_dos.py accion1|accion2|mesa1|mesa2|mandos [carpeta] [en]"""
import struct, sys
from radio_app import Radio
from emu_unicorn import run7300
import lincebus_pc as bus
a = [x for x in sys.argv[1:] if x != "en"]; caso, out = a[0], (a[1:] + ["work/out"])[0]; EN = "en" in sys.argv; mal = []
r = Radio("JUEGOS.ICM", "J_puntos", "dos_" + caso + ("_en" if EN else ""), out, [("IC-7300/MODS/BUS.TXT", b"3"), ("IC-7300/LINCE.SET", b"lang=en\r\n" if EN else b"lang=es\r\n")])
MENU, FUNC, MSC, QUICK, PAMP, NOTCH, AB, ARR, ABA, RIT, CLEAR, SPLIT, XFC = 3, 4, 5, 6, 8, 9, 16, 18, 19, 20, 22, 23, 7


def debe(c, t, *x):
    r.paso("bien:" if c else "MAL:", t, *x)
    if not c: mal.append(t)


def v(n, i=0): return struct.unpack("<i", r.mem(n, 4 * i + 4)[-4:])[0]
def tecla(n, luego=60): r.tecla(13 + n // 8, n % 8, 60, luego)
def dial(n, luego=80): run7300.dial(r.m, n); r.ms(luego)
def pbt(n, luego=80): run7300.front_set(r.m, {27: (r.m.bus.front.table[27] + n) & 255}); r.ms(luego)
def mando(b, j=0): bus.pide(r, 0x12, struct.pack("<BHbbbb", j, b, 0, 0, 0, 0))
def pulsa(b, j=0, luego=60): mando(b, j); r.ms(40); mando(0, j); r.ms(luego)


def abre(g, i, nombre):                                  # en la portada, 2 JUGADORES
    r.toca(40 + 95 * g, 18); r.toca(8 + 158 * (i % 3) + 60, 60 + 47 * (i // 3)); r.ms(200)
    tecla(ARR, 200); debe(v("J_dos") == 1 and v("ayuda") == 1, nombre + ": se elige con las teclas"); r.foto(nombre + "_0")
    r.toca(300, 138 if nombre == "bloques" else 244, 90, 200); debe(v("J_dos") == 1 and v("ayuda") == 0, nombre + ": 2 JUGADORES empieza")


def fuera(nombre): r.foto(nombre + "_2"); tecla(12, 250); debe(v("jg") == 0, nombre + ": EXIT, a la lista")
def cambia(nombre, var, tam=1):                          # TWIN PBT mueve lo del 1, y el DIAL lo del 2
    x, y = v(var, 0), v(var, tam); pbt(2); debe(v(var, 0) != x and v(var, tam) == y, f"{nombre}: TWIN PBT, solo el 1", x, v(var, 0), y, v(var, tam))
    x, y = v(var, 0), v(var, tam); dial(24); debe(v(var, tam) != y and v(var, 0) == x, f"{nombre}: DIAL, solo el 2", x, v(var, 0), y, v(var, tam))


r.espera("juegos.listos", 9000); r.ms(400)
if caso == "accion1":
    abre(0, 4, "pong"); x, y = v("yo"), v("ella"); pbt(2); debe(v("yo") != x and v("ella") == y, "pong: TWIN PBT"); x = v("yo"); dial(24); debe(v("ella") != y and v("yo") == x, "pong: DIAL")
    r.foto("pong_1"); s = v("yo"); r.ms(1500); debe(v("yo") == s, "pong: la radio no juega")
    for _ in range(60):
        if v("acabada"): break
        r.ms(1000)
    r.ms(900); debe(max(v("J_puntos"), v("J_pts2")) == 7, "pong: a siete", v("J_puntos"), v("J_pts2")); r.foto("pong_fin"); tecla(MSC, 400); debe(v("J_dos") == 1 and v("acabada") == 0, "pong: otra, tambien de dos"); fuera("pong")
    abre(0, 1, "serpiente"); x = v("sp", 5); pbt(1, 250); debe(v("sp", 5) == 1 or v("sp", 3) == 1, "serpiente: el 1 gira a su derecha"); dial(12, 250); debe(v("sp", 7 + 5) == -1 or v("sp", 7 + 3) == -1, "serpiente: el 2 tambien")
    r.foto("serpiente_1"); r.ms(3500); debe(v("acabada") == 1, "serpiente: alguien choca"); r.ms(900); fuera("serpiente")
elif caso == "accion2":
    abre(0, 3, "ladrillos"); cambia("ladrillos", "pala"); tecla(AB); debe(v("pegada") == 1, "ladrillos: no saca el 2"); tecla(MSC, 700); debe(v("pegada") == 0, "ladrillos: saca el 1"); r.foto("ladrillos_1"); r.ms(1500); fuera("ladrillos")
    abre(0, 5, "invasores"); cambia("invasores", "nave_v"); r.ms(2500); r.foto("invasores_1"); fuera("invasores")
    abre(0, 6, "asteroides"); cambia("asteroides", "rumbo_"); r.ms(3000); fuera("asteroides")
    abre(0, 8, "patos"); cambia("patos", "mx_"); y = v("my_"); tecla(NOTCH); debe(v("my_") > y, "patos: NOTCH baja la mira del 1"); tecla(MSC); debe((v("tiros"), v("tiros", 1)) == (2, 3), "patos: dispara el 1"); tecla(AB); debe((v("tiros"), v("tiros", 1)) == (2, 2), "patos: dispara el 2"); fuera("patos")
elif caso == "mandos":
    abre(0, 0, "bloques"); r.ms(300); x = v("px"); pbt(-1, 200); debe(v("px") < x, "bloques: TWIN PBT"); r.foto("bloques_1"); x = v("px"); dial(20, 150); tecla(ARR); debe(v("px") == x, "bloques: el DIAL no toca al 1")
    pulsa(2, 0); pulsa(4, 1); g = v("pg"); pulsa(16, 0); debe(v("pg") != g, "bloques: A gira la del 1"); r.m.uc.mem_write((r.M["bas"] + r.u32(r.R["ic__mod_delta"])) & 0xFFFFFFFF, struct.pack("<II", 2, 3))
    pulsa(32, 0, 500); pulsa(32, 1, 500); r.foto("bloques_basura"); debe(v("bas") == 0 and v("bas", 1) == 0, "bloques: sube la basura")
    pulsa(0x1000, 1, 100); debe(v("pausa") == 1, "START del 2: pausa"); r.foto("bloques_pausa"); pulsa(0x1000, 0, 100); debe(v("pausa") == 0, "START del 1: sigue")
    for _ in range(30):
        if v("acabada"): break
        pulsa(32, 1, 180)
    debe(v("acabada") == 1, "bloques: se llena el del 2"); r.ms(900); fuera("bloques")
    abre(0, 2, "flappy"); pulsa(16, 0, 100); y = v("fv"); pulsa(16, 1, 30); debe(v("fv", 1) < v("fv"), "flappy: salta solo el 2"); r.foto("flappy_1"); r.ms(2000); debe(v("acabada") == 1, "flappy: cae uno"); r.ms(900); fuera("flappy")
    abre(0, 9, "rana"); 
    for _ in range(4):                                   # puede pillarla un coche nada mas saltar
        mando(1, 0); y = [(r.ms(10), v("ry2"), v("ry2", 1))[1:] for _ in range(8)]; mando(0, 0); r.ms(300)
        if (10, 11) in y: break
    debe((10, 11) in y, "rana: sube la 1", y)
    x = v("rx2", 1); pulsa(8, 1); debe(v("rx2", 1) == x + 32, "rana: la 2, a la derecha"); r.foto("rana_1"); r.ms(1500); fuera("rana")
elif caso == "mesa1":
    abre(1, 3, "conecta"); t = v("J_turno"); tecla(MSC if t else AB); tecla(FUNC if t else ABA); debe(v("J_turno") == t and v("m_on") == 0, "conecta: quien no tiene el turno no mueve"); r.foto("conecta_1")
    for k in range(7):
        t = v("J_turno"); c = 0 if t == v("J_turno") and k % 2 == 0 else 1
        r.toca(23 + 34 * (k % 2), 150, 80, 200)
    debe(v("acabada") == 1 and v("p_vez") == v("p_vez"), "conecta: cuatro en columna"); r.ms(900); fuera("conecta")
    abre(1, 4, "raya"); r.toca(50, 70); t = v("J_turno"); pulsa(8, t); pulsa(8, t); pulsa(16, t, 200); debe(v("J_turno") != t, "raya: el mando del que toca pone ficha"); r.foto("raya_1"); fuera("raya")
    abre(1, 5, "flota"); tecla(FUNC); tecla(FUNC); r.foto("flota_1"); tecla(MSC, 200); m = r.mem("mar", 200); debe(sum(b >> 4 & 1 for b in m[:100]) == 1 and not any(b & 16 for b in m[100:]), "flota: dispara el 1 en su mar")
    for y in range(10):
        if v("J_turno"): break
        r.toca(17 + 22 * 9, 55 + 22 * y, 80, 150)
    debe(v("J_turno") == 1, "flota: al fallar, le toca al 2"); dial(16); tecla(AB, 200); m = r.mem("mar", 200); debe(sum(b >> 4 & 1 for b in m[100:]) == 1, "flota: dispara el 2 en el suyo"); fuera("flota")
elif caso == "mesa2":
    def casilla(f, c): r.toca(21 + 30 * c, 43 + 30 * f, 80, 150)
    abre(1, 0, "ajedrez"); casilla(6, 4); casilla(4, 4); debe(v("J_turno") == 1, "ajedrez: juegan las negras"); casilla(1, 4); r.foto("ajedrez_1"); casilla(3, 4); debe(v("J_turno") == 0 and v("J_piensa") == 0, "ajedrez: y otra vez las blancas"); r.toca(365, 202); debe(v("J_turno") == 1, "ajedrez: DESHACER, una jugada"); casilla(1, 5); casilla(3, 5); casilla(4, 4); casilla(3, 5); casilla(1, 6); casilla(3, 6); casilla(7, 3); casilla(3, 7); r.ms(900); debe(v("acabada") == 1, "ajedrez: mate"); fuera("ajedrez")
    abre(1, 1, "damas"); casilla(5, 0); casilla(4, 1); debe(v("J_turno") == 1, "damas: el 2"); casilla(2, 1); casilla(3, 0); debe(v("J_turno") == 0 and v("J_piensa") == 0, "damas: el 1"); fuera("damas")
    abre(1, 2, "reversi"); casilla(2, 3) if r.mem("rv", 64)[28] == 2 and False else None; r.foto("reversi_1")
    for t in (0, 1):
        s = v("J_turno")
        for q in range(64):
            if v("J_turno") != s: break
            if r.mem("rv", 64)[q] == 0 and 2 <= q % 8 <= 5 and 2 <= q // 8 <= 5: casilla(q // 8, q % 8)
        debe(v("J_turno") == 1 - s, f"reversi: pone el {s + 1}")
    fuera("reversi")
    abre(2, 7, "parejas"); p = r.mem("pj", 24); q = [p.index(k) for k in range(12)]; carta = lambda i: r.toca(43 + 78 * (i % 6), 58 + 60 * (i // 6), 80, 150)
    s = p.rindex(p[0]); carta(0); carta(s); debe(v("J_puntos") == 1 and v("J_turno") == 0, "parejas: acierta y sigue"); l = [i for i in range(24) if i not in (0, s)]; j = next(i for i in l if p[i] != p[l[0]]); carta(l[0]); carta(j); debe(v("J_turno") == 1, "parejas: falla y pasa"); r.foto("parejas_1"); fuera("parejas")
r.toca(8 + 60, 60 if caso != "mesa2" else 60); r.ms(300); debe(v("J_dos") == 0, "otro juego: un jugador"); r.foto("9")
debe("juegos.guardado" not in r.log(), "de dos no hay record")
print("RESULTADO: dos", caso, "FAIL " + "; ".join(mal) if mal else "PASS"); sys.exit(bool(mal))
