# SPDX-License-Identifier: GPL-2.0-only
"""JUEGOS con las teclas y los mandos de la radio emulada, sin tocar la pantalla (salvo para abrir la app).
    base/venv/Scripts/python herramientas/probar_mandos.py PARTE [work/out] [carpeta con los WAV de BLOQUES]
PARTE: bloques, caida, patos, flechas, marco. Se pueden lanzar a la vez. Capturas en work/prueba/mandos_PARTE/."""
import re
import sys
from pathlib import Path
from radio_app import Radio
import unicorn as U
from emu_unicorn import run7300
parte = sys.argv[1]; OUT = sys.argv[2] if len(sys.argv) > 2 else "work/out"; MUS = sys.argv[3] if len(sys.argv) > 3 else ""
def wav():
    n = 4800000
    return b"RIFF" + (n + 36).to_bytes(4, "little") + b"WAVEfmt " + bytes([16, 0, 0, 0, 1, 0, 1, 0, 0x40, 0x1F, 0, 0, 0x80, 0x3E, 0, 0, 2, 0, 16, 0]) + b"data" + n.to_bytes(4, "little") + bytes(n)
arch = [("IC-7300/LINCESON.WAV", wav()), ("IC-7300/LINCE.SET", b"lang=es\r\n")]
if parte == "marco": arch.append(("IC-7300/JUEGOS.REC", b"LJ01" + (2 | 256).to_bytes(4, "little") + bytes(256)))
if MUS: arch += [("IC-7300/" + f.name, f.read_bytes()) for f in sorted(Path(MUS).glob("BLOQ*.WAV"))]
r = Radio("JUEGOS.ICM", "J_puntos", f"mandos_{parte}", OUT, archivos=tuple(arch))
mal = []; FREC = int(re.search(r"\[radio\][^\[]*?(0x[0-9A-Fa-f]{8})", re.sub(r"#.*", "", open(Path(__file__).resolve().parents[1] / "base/ic_cfw_apps/core/profiles/7300-1.43.toml", encoding="utf-8").read())).group(1), 16)
def debe(c, t):
    print("PASS" if c else "FAIL", t, flush=True)
    if not c: mal.append(t)
MENU, FUNC, MSC, QUICK, XFC, EXIT, ARR, ABA, PMULTI, PPBT = 3, 4, 5, 6, 7, 12, 18, 19, 26, 27
def tecla(n, luego=150): r.tecla(13 + n // 8, n % 8, 90, luego)
def dial(n, luego=150): run7300.dial(r.m, n); r.ms(luego)
def mando(b, n, luego=150): run7300.front_set(r.m, {b: (r.m.bus.front.table[b] + n) & 255}); r.ms(luego)
def multi(n, luego=150): mando(29, n, luego)
def pbt(n, luego=150): mando(27, n, luego)
def v(n): return r.var(n, True)
def abre(g, i, foto=""):                                 # siempre con el dedo: aqui se prueban los juegos
    r.toca(40 + 95 * g, 18); r.toca(8 + 158 * (i % 3) + 60, 60 + 47 * (i // 3)); r.ms(200)
    if foto: r.foto(foto + "_ayuda")
    tecla(MSC, 300)
def sale(): tecla(EXIT, 300)
r.espera("juegos.listos", 9000); r.ms(400)
if parte == "bloques":
    p = r.m.uc
    son = []; p.hook_add(U.UC_HOOK_CODE, lambda uc, a, n, k: son.append(int.from_bytes(uc.mem_read(uc.reg_read(U.arm_const.UC_ARM_REG_R0), 2), "little", signed=True)), None, 0x2005F91C, 0x2005F91C)
    tr = [0]; p.hook_add(U.UC_HOOK_CODE, lambda uc, a, n, k: tr.__setitem__(0, tr[0] + 1), None, 0x2005FA30, 0x2005FA30)
    if MUS: debe(v("w_hay") == 255, "los ocho WAV de la tarjeta")
    r.toca(60, 60); r.ms(2500); r.foto("ayuda"); k = len(son)
    if MUS: debe(max(map(abs, son[-400:] or [0])) > 1500, "suena la introduccion")
    r.ms(400); r.foto("portada2"); debe(v("J_normal") == 0, "MODO: CONTINUO de fabrica"); r.toca(190, 180); r.ms(200); debe(v("J_normal") == 1 and v("ayuda") == 1, "MODO: NORMAL, sin empezar"); r.foto("normal"); b = b""
    for _ in range(20):                                  # el hilo esta preparando el sonido: tarda un par de segundos
        r.ms(500)
        try: b = r.fs().read_file("IC-7300/JUEGOS.REC"); break
        except FileNotFoundError: pass
    debe(b[:4] == b"LJ01" and b[5] & 1, "el modo queda en la SD")
    r.toca(340, 180); r.ms(300); debe(v("en_ayuda") == 1 and v("ay_tema") == 2, "AYUDA abre el tema de Bloques"); r.foto("ayuda_bloques"); r.toca(60, 246); r.ms(400); debe(v("en_ayuda") == 0 and v("ayuda") == 1, "y vuelve a la portada")
    tecla(MSC, 300); r.ms(300); r.m.uc.mem_write(r.M["pt"], bytes([2, 0, 0, 0])); x = v("px"); g = v("pg")      # el cuadrado no gira
    dial(16); debe(v("px") == x + 2, f"el dial a la derecha: {x} -> {v('px')}")
    dial(-16); debe(v("px") == x, "el dial a la izquierda")
    tecla(MENU); debe(v("px") == x - 1, "MENU a la izquierda"); tecla(FUNC); debe(v("px") == x, "FUNCTION a la derecha")
    pbt(1); debe(v("px") == x + 1, "TWIN PBT a la derecha"); tecla(MSC); debe(v("pg") == (g + 1) % 4, "M.SCOPE gira"); r.foto("pieza")
    y = v("py"); multi(2, 60); debe(v("py") >= y + 2, "MULTI baja")
    a = r.var("J_puntos"); tecla(PMULTI, 300); debe(v("py") <= 2 and r.var("J_puntos") > a, "apretar MULTI: cae")
    r.ms(200); a = r.var("J_puntos"); r.foto("antes_quick"); tecla(QUICK, 300); debe(v("py") <= 2 and r.var("J_puntos") > a + 10, "QUICK: cae"); r.foto("quick")
    P = r.M["pozo"]                                      # NORMAL: diez filas y el pozo se vacia
    for modo in (1, 0):
        r.m.uc.mem_write(r.M["J_normal"], bytes([modo, 0, 0, 0])); r.m.uc.mem_write(r.M["lineas"], bytes([9, 0, 0, 0]));
        r.m.uc.mem_write(P, bytes(170) + bytes([1] * 9 + [0]) + bytes([1] * 10) + bytes([1] * 5 + [0] * 5)); tecla(QUICK, 60); r.ms(500)
        k = sum(1 for q in r.mem("pozo", 200) if q); debe(v("lineas") == 10 and (k <= 4 if modo else k > 10), f"al subir de nivel, {'NORMAL lo vacia' if modo else 'CONTINUO lo deja'}: quedan {k}")
    tecla(XFC); y = v("py"); r.foto("pausa"); n0 = len(son); r.ms(1500); debe(v("py") == y and max(map(abs, son[-300:])) < 50, "XFC: pausa, y calla")
    tecla(XFC); r.ms(1500); debe(v("py") != y, "XFC: sigue")
    for i in range(9): dial([-24, 24, -40, 40, 8, -8, 16, -16, 0][i], 60); tecla(PPBT, 100)
    r.foto("juego"); n0 = len(son); r.ms(4000); s = son[n0:]
    debe(len(s) > 4500 and (sum(q * q for q in s) / len(s)) ** .5 > 500, f"musica: {len(s)} bloques, medio {(sum(q * q for q in s) / max(1, len(s))) ** .5:.0f}")
    print("faltas de lectura de la tarjeta:", v("w_falta"));  debe(v("w_falta") < 50, "la tarjeta da abasto")
    for i in range(24):
        if v("acabada"): break
        tecla(PMULTI, 60)
    debe(v("acabada") == 1, "se llena"); r.ms(1200); r.foto("fin"); tecla(MSC, 400); debe(v("acabada") == 0, "M.SCOPE: otra partida")
    debe(tr[0] == 0, "nada por el camino de transmitir"); sale(); k = len(son); r.ms(300); k = len(son); r.ms(600); debe(len(son) == k, "en la lista se calla")
elif parte == "caida":                                   # la pieza se desliza, espera en el suelo y gira junto a la pared
    def pon(n, k): r.m.uc.mem_write(r.M[n], int(k).to_bytes(4, "little", signed=True))
    r.toca(60, 60); r.ms(900); tecla(MSC, 300); r.ms(200)
    q = [];
    for i in range(40): q.append(12 * v("py") + v("baja")); r.ms(40)
    p = [b - a for a, b in zip(q, q[1:])]; debe(min(p) >= 0 and max(p) <= 2 and sum(p) > 10, f"cae poco a poco: pasos de {min(p)} a {max(p)} puntos"); r.foto("desliza1"); r.ms(300); r.foto("desliza2")
    def al_suelo(t, g, x):
        r.m.uc.mem_write(r.M["pozo"], bytes(200)); pon("pt", t); pon("pg", g); pon("px", x); pon("py", 14); pon("baja", 0); pon("espera_n", 0)
        for _ in range(400):
            if v("suelo_ms"): break
            r.ms(20)
    al_suelo(2, 0, 4); y = v("py"); r.ms(300); debe(v("py") == y and v("pt") == 2 and not v("nace_ms"), "en el suelo aun no se fija"); g = v("pg"); tecla(MSC, 40); debe(v("pg") != g, "y se puede girar"); r.foto("suelo")
    for i in range(6): tecla([FUNC, MENU][i % 2], 120)
    debe(v("nace_ms") == 0 and v("py") > 10, "moverla le da mas tiempo"); r.ms(800); debe(v("py") < 6, "quieta medio segundo, se fija"); r.foto("fijada")
    al_suelo(0, 1, -2); tecla(MSC, 40); debe(v("pg") == 2, "la barra gira pegada a la pared"); al_suelo(0, 3, 8); tecla(MSC, 40); debe(v("pg") == 0, "y en la otra")
    r.m.uc.mem_write(r.M["pozo"], bytes(200)); pon("py", 0); pon("px", 6); pon("pt", 2); pon("pg", 0); r.tecla(13, 3, 600, 50); debe(v("px") == 0, f"MENU apretada: va hasta la pared ({v('px')})")
    sale()
elif parte == "patos":
    abre(0, 8, "patos"); r.ms(300); dial(40); multi(-2); r.foto("mira"); debe(v("mira_on") == 1, "sale la mira")
    t = v("tiros"); tecla(MSC); debe(v("tiros") == t - 1, "M.SCOPE dispara"); tecla(PMULTI, 60)
    for i in range(120):
        if v("pe_q"): break
        r.ms(100)
    debe(v("pe_q") == 1, "sale el perro si no das a ninguno")
    for i in range(6): r.ms(230); r.foto(f"perro{i}")
    r.ms(1400); r.foto("tras_perro"); dado = 0
    for i in range(260):                                  # con el dedo, a donde esta el pato
        d = [int.from_bytes(r.mem("pat", 20)[4 * q:4 * q + 4], "little", signed=True) for q in range(5)]
        if v("pe_q") > 1: dado = 1; break
        if d[4] == 1 and v("tiros") and 40 < d[1] // 256 < 170: r.toca(d[0] // 256 + 24, d[1] // 256 + 18, 40, 60)
        else: r.ms(60)
    debe(dado, "caza uno y el perro lo ensena"); r.ms(700); r.foto("contento"); sale()
elif parte == "flechas":
    abre(0, 1, "serpiente"); tecla(ARR, 250); debe(v("sdy") == -1 or v("ndy") == -1, "SERPIENTE: arriba"); tecla(MENU, 250); debe(v("sdx") == -1 or v("ndx") == -1, "SERPIENTE: izquierda"); r.foto("serpiente"); sale()
    abre(0, 2); tecla(MSC, 60); debe(v("f_ini") == 0, "FLAPPY: vuela"); sale()
    abre(0, 3); a = v("pala"); dial(80); debe(v("pala") == a + 100, "LADRILLOS: pala"); tecla(MSC); debe(v("pegada") == 0, "LADRILLOS: saca"); r.foto("ladrillos"); sale()
    abre(0, 4); a = v("yo"); multi(1); debe(v("yo") == a + 26, "PONG: MULTI"); sale()
    abre(0, 5); a = v("nave_v"); pbt(-2); debe(v("nave_v") == a - 56, "INVASORES: TWIN PBT"); r.foto("invasores"); sale()
    abre(0, 6); a = v("rumbo_"); tecla(FUNC); debe(v("rumbo_") == a + 16, "ASTEROIDES: gira"); sale()
    abre(0, 7); r.ms(600); a = v("lvy"); g = v("gas"); tecla(PMULTI, 50); tecla(PMULTI, 300); debe(v("gas") < g, "ALUNIZAJE: frena"); r.foto("luna"); sale()
    abre(0, 9); tecla(ARR); debe(v("ry2") == 10 or v("vidas") < 3, "RANA: salta"); r.foto("rana"); sale()
    abre(0, 10); a = v("p_a"); dial(40); debe(v("p_a") != a, "LABERINTO: gira"); a = (v("p_x"), v("p_y")); dial(-40); tecla(MSC, 600); debe((v("p_x"), v("p_y")) != a, "LABERINTO: anda"); r.foto("laberinto"); sale()
    abre(0, 11); tecla(FUNC); debe(v("qdx") == 1, "COMECOCOS: derecha"); r.foto("coco"); sale()
    abre(2, 1); a = r.mem("d8", 16); tecla(MENU); tecla(ABA); tecla(FUNC); debe(r.mem("d8", 16) != a, "2048"); r.foto("2048"); sale()
    abre(2, 2); r.ms(2500); tecla(FUNC); tecla(ABA); dial(40); r.foto("sudoku"); debe(v("su_c") >= 0 and v("su_n") > 1, "SUDOKU: casilla y cifra"); sale()
    abre(2, 3); a = v("sk_mov"); [tecla(q, 100) for q in (MENU, FUNC, ARR, ABA)]; debe(v("sk_mov") > a, "SOKOBAN: anda"); r.foto("sokoban"); sale()
    abre(2, 4); a = [r.mem("qn", 16)]; [(tecla(q, 80), a.append(r.mem("qn", 16))) for q in (MENU, FUNC, ARR, ABA)]; debe(len(set(a)) > 2, "QUINCE: las fichas se mueven en los dos sentidos"); sale()
    abre(3, 3); a = v("za"); dial(40); debe(v("za") == a + 30, "ZORRO: antena"); a = (v("yx"), v("yy")); tecla(MSC, 500); debe((v("yx"), v("yy")) != a, "ZORRO: anda"); r.foto("zorro"); sale()
    abre(3, 4); a = v("st_f"); dial(20); debe(v("st_f") == a + 5, "SINTONIZA: dial"); sale()
    sale(); r.ms(500); f = r.u32(FREC); dial(40, 500); g = r.u32(FREC); print("dial +40 fuera de la app:", f, "->", g); debe(g > f, "el sentido del dial es el de la frecuencia, y al salir vuelve a ser de la radio")
else:
    r.foto("lista0"); debe(v("J_normal") == 1, "el modo NORMAL de la SD se recuerda"); tecla(FUNC); r.foto("lista1"); debe(v("m_on") == 1, "marco en la lista"); dial(8); debe(v("m_i") == 1, "el dial lo mueve"); tecla(ABA); debe(v("m_i") == 4, "flecha abajo"); r.foto("lista2")
    tecla(MSC, 300); debe(r.var("jg") != 0, "M.SCOPE abre"); r.foto("abre"); sale()
    r.toca(372, 250); debe(v("dial_n") == 4, "sensibilidad del dial"); r.foto("dial"); [r.toca(372, 250, 80, 120) for _ in range(4)]; debe(v("dial_n") == 3, "da la vuelta")
    abre(1, 0); a = r.mem("juego", 128); tecla(FUNC); r.foto("ajedrez0")
    while v("m_i") // 8 < 6: tecla(ABA, 60)
    tecla(FUNC); tecla(MSC); r.foto("ajedrez1"); debe(v("cogida") >= 0, "AJEDREZ: coge un peon"); tecla(ARR); tecla(ARR); tecla(MSC, 400); r.foto("ajedrez2"); debe(r.mem("juego", 128) != a, "AJEDREZ: mueve"); r.ms(3000); r.foto("ajedrez3"); sale()
    abre(1, 3); r.ms(2500); tecla(FUNC); tecla(FUNC); tecla(MSC, 300); r.foto("conecta"); debe(v("c4_n") > 0, "4 EN RAYA: echa ficha"); sale()
    abre(2, 0); tecla(FUNC); tecla(ABA); dial(24); tecla(PMULTI); debe(v("mi_ban") == 1, "MINAS: bandera"); tecla(PMULTI); tecla(MSC); debe(v("mi_quedan") < 120 or v("acabada"), "MINAS: abre"); r.foto("minas"); sale()
    abre(3, 0); tecla(FUNC); multi(1); tecla(MSC); debe(v("ah_l") != 0, "AHORCADO: letra"); r.foto("ahorcado"); sale()
    abre(3, 1); tecla(FUNC); tecla(FUNC); tecla(MSC, 100); debe(v("qz_est") == 1, "PREFIJOS: responde"); r.foto("prefijos"); sale()
    abre(2, 6); tecla(FUNC); r.foto("simon"); sale(); r.foto("lista_fin")
if r.u8(0x203902CB): mal.append("transmite")
print("RESULTADO: mandos", parte, "FAIL" if mal else "PASS", mal)
