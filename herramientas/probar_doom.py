# SPDX-License-Identifier: GPL-3.0-only
"""DOOM en la radio emulada. Hace falta un WAD de cada uno: variable WAD, con la ruta de DOOM1.WAD (no va en el repositorio).
    WAD=... probar_doom.py PARTE [salida] [en]      partes: falta, portada, juego, teclas, partidas, ajustes, cierra, fin, sonido, nivelN (1 a 9)"""
import os, struct, sys
import radio_app as ra
from radio_app import run7300
PARTE = sys.argv[1]; OUT = sys.argv[2] if len(sys.argv) > 2 else "work/dd"; EN = "en" in sys.argv[3:]
mal = 0
def debe(si, que):
    global mal
    if not si: mal += 1
    r.paso("bien" if si else "MAL", que)
AR = [("IC-7300/DOOM.BIN", (ra.p.RAIZ / "mods/doom/DOOM.BIN").read_bytes())]
if PARTE != "falta": AR.append(("IC-7300/DOOM/DOOM1.WAD", open(os.environ["WAD"], "rb").read()))
r = ra.Radio("DOOM.ICM", "j_abierto", "doom_" + PARTE + ("_en" if EN else ""), OUT, AR, idioma=not EN)
LISTA, PORTADA, NUEVA, JUEGO, PAUSA, PARTIDAS, AJ, TECLAS = range(8)
pag = lambda: r.var("pag")
def gira(n): run7300.front_set(r.m, {24: (r.m.bus.front.table[24] + n) & 255})
def dedo(x, y, si): run7300.touch(r.m, x, y, si)
def hasta(p, ms=20000):
    while ms > 0 and pag() != p: r.ms(200); ms -= 200
    return pag() == p
def cps(): return [int(l.split("=")[1], 16) for l in r.log().splitlines() if "doom.fps" in l]
def man(): a = r.mem("d_man", 21); q = struct.unpack("<3i3?", a[:15]); return dict(zip("ade lat giro corre fuego usa".split(), q)) | {"sola": a[20]}
def foto_p(): b = r.mem("j_foto", 4); q = r.m.uc.mem_read(struct.unpack("<I", b)[0], 14); return dict(zip("dif ep mapa vida arma com seg".split(), struct.unpack("<4x6BH", q[:12])))
B = {"menu": (13, 3), "func": (13, 4), "mscope": (13, 5), "quick": (13, 6), "exit": (14, 4), "sube": (15, 2), "baja": (15, 3), "vm": (15, 1), "rit": (15, 4), "clear": (15, 6), "vox": (13, 2), "pamp": (14, 0), "notch": (14, 1), "nb": (14, 2), "nr": (14, 3), "ab": (15, 0), "split": (15, 7)}
def aprieta(*n):
    t = {}
    for k in n: t[B[k][0]] = t.get(B[k][0], r.m.bus.front.table[B[k][0]]) | 1 << B[k][1]
    run7300.front_set(r.m, t)
def suelta(): run7300.front_set(r.m, {b: 0 for b in (13, 14, 15)})
r.espera("doom.listo", 8000)
if PARTE == "falta":
    r.ms(800); debe(pag() == LISTA and r.var("nw") == 0, "avisa de que falta el WAD"); r.foto("1")
else:
    debe(hasta(PORTADA), "portada"); r.ms(600); r.foto("0_portada")
if PARTE not in ("falta", "ajustes"):
    r.toca(145, 245); r.ms(400); debe(pag() == NUEVA, "partida nueva"); r.foto("1_nueva")
    for _ in range(int(PARTE[5]) - 1 if PARTE.startswith("nivel") else 0): r.toca(440, 90); r.ms(250)
    r.toca(200, 190); debe(hasta(JUEGO, 30000), "empieza"); r.ms(3500); r.foto("2_juego")
if PARTE == "teclas":
    d = man(); debe(d["ade"] == 0 and d["giro"] == 0 and not d["fuego"], f"quieto {d}")
    for n, c, v in (("pamp", "ade", 100), ("notch", "ade", -100), ("menu", "lat", -100), ("func", "lat", 100), ("split", "fuego", True), ("ab", "usa", True), ("mscope", "fuego", True), ("quick", "usa", True), ("sube", "fuego", True), ("baja", "usa", True), ("rit", "corre", False)):
        aprieta(n); r.ms(150); debe(man()[c] == v, f"{n}: {man()}"); suelta(); r.ms(100)
    aprieta("pamp", "split"); r.ms(150); d = man(); debe(d["ade"] == 100 and d["fuego"], "dos a la vez"); suelta(); r.ms(100)
    gira(-8); g = 0
    for _ in range(6): r.ms(20); g = max(g, man()["giro"])
    debe(g > 100, f"DIAL a la izquierda: {g}"); r.ms(500); debe(man()["giro"] == 0, "se para"); r.foto("3_giro")
    dedo(62, 120, True); r.ms(200); d = man(); debe(d["ade"] > 60 and d["sola"], f"palanca adelante {d}"); dedo(105, 164, True); r.ms(200); d = man(); debe(d["giro"] < -200, f"palanca a la derecha {d}"); r.foto("4_palanca"); dedo(105, 164, False); r.ms(150); debe(man()["giro"] == 0 and man()["ade"] == 0, "al soltar, quieto")
    dedo(428, 176, True); r.ms(150); debe(man()["fuego"], "boton FUEGO"); dedo(428, 176, False); r.ms(300); debe(not man()["fuego"], "y se suelta")
    r.toca(440, 25); r.ms(500); r.foto("5_mapa"); aprieta("vm"); r.ms(100); suelta(); r.ms(300)
    r.tecla(14, 4); r.ms(500); debe(pag() == PAUSA, "pausa"); r.foto("6_pausa"); print(foto_p()); debe(foto_p()["arma"] == 1 and foto_p()["seg"] > 3, "ficha")
    r.toca(280, 70); r.ms(600); debe(pag() == JUEGO, "sigue"); r.toca(180, 262); r.ms(1500); r.foto("7_sigue")
if PARTE == "partidas":
    aprieta("pamp"); r.ms(1500); suelta(); r.tecla(14, 4); r.ms(400); r.toca(410, 70); r.ms(500); debe(pag() == PARTIDAS, "partidas"); r.foto("3_vacias"); r.toca(100, 90); r.ms(300); debe(hasta(PAUSA), "guarda"); r.ms(300); r.foto("4_guardada"); s1 = foto_p()
    r.toca(410, 70); r.ms(500); r.foto("5_fichas"); r.toca(20, 15); r.ms(400); r.toca(280, 230); debe(hasta(PORTADA), "portada"); r.ms(900); r.foto("6_portada"); r.toca(50, 245); debe(hasta(JUEGO), "SEGUIR"); r.ms(1500); r.foto("7_seguir")
    r.tecla(14, 4); r.ms(400); r.toca(280, 120); r.ms(500); r.foto("8_cargar"); r.toca(100, 90); debe(hasta(JUEGO), "carga la 1"); r.ms(1500); r.foto("9_cargada"); r.tecla(14, 4); r.ms(400); debe(foto_p()["mapa"] == s1["mapa"] and foto_p()["vida"] == s1["vida"], f"{s1} {foto_p()}")
    r.toca(410, 230); r.ms(1500); print([(e.name if hasattr(e, "name") else e) for e in r.fs().listdir("IC-7300/DOOM/SAVES")] if hasattr(r.fs(), "listdir") else "")
if PARTE == "cierra":
    r.tecla(14, 4); r.ms(400); r.lista(); r.toca(200, 50); r.ms(1500); r.foto("3_fuera"); debe("marco.off" in r.log() and "doom.guarda=00000001" in r.log(), "se cierra y guarda")
    r.lista(); r.toca(200, 50); r.ms(2500); r.foto("4_otra_vez"); debe(pag() == PAUSA, "vuelve en pausa"); r.toca(280, 70); r.ms(1500); debe(pag() == JUEGO, "sigue"); r.foto("5_sigue"); r.tecla(14, 4); r.ms(400); debe(foto_p()["seg"] >= 3 and not r.u8(0x203902CB), "la misma partida, y no transmite")
if PARTE == "fin":                                       # pone a mano el fin de nivel: gameaction = ga_completed, en globals_t
    def g8(o, *b): r.m.uc.mem_write(r.var("_g") + o, bytes(b))
    g8(212, 6); r.ms(3000); r.foto("3_cuenta"); r.toca(240, 120); r.ms(700); r.toca(240, 120); r.ms(2500); r.foto("4_sigue"); r.toca(240, 120)
    r.ms(5000); r.foto("5_nivel2"); r.tecla(14, 4); r.ms(400); debe(foto_p()["mapa"] == 2, f"nivel 2 {foto_p()}"); r.toca(280, 70); r.ms(600)
if PARTE == "sonido":
    import unicorn as U
    cuenta = {"altavoz": 0, "transmitir": 0}; ms = []
    def pasa(uc, a, n, k):
        cuenta[k] += 1
        if k == "altavoz": ms.append(int.from_bytes(uc.mem_read(uc.reg_read(U.arm_const.UC_ARM_REG_R0), 2), "little", signed=True))
    for a, k in ((0x2005F91C, "altavoz"), (0x2005FA30, "transmitir")): r.m.uc.hook_add(U.UC_HOOK_CODE, pasa, k, a, a)
    r.ms(1500); a = len(ms); aprieta("sube"); r.ms(1500); suelta(); b = len(ms); print(cuenta, max(map(abs, ms[:a] or [0])), max(map(abs, ms[a:] or [0])))
    debe(a > 0 and max(map(abs, ms)) > 1500, "suena"); debe(not cuenta["transmitir"], "nada al transmisor"); debe(not r.u8(0x203902CB), "no transmite")
    r.tecla(14, 4); r.ms(500); a = len(ms); r.ms(800); debe(len(ms) == a or not any(ms[a + 1:]), "en la pausa se calla")
if PARTE == "ajustes":
    r.toca(335, 245); r.ms(500); debe(pag() == AJ, "ajustes"); r.foto("1_ajustes"); v = r.var("idioma"); r.toca(390, 54); r.ms(500); debe(r.var("idioma") != v, "idioma"); r.foto("2_idioma"); r.toca(390, 54); r.ms(400); r.toca(390, 134); r.ms(300); debe(r.mem("cfg", 8)[5] == 5, "musica")
    r.arrastra(200, 240, 200, 60); r.ms(700); r.foto("3_mas"); r.arrastra(200, 240, 200, 40); r.arrastra(200, 240, 200, 40); r.ms(900); r.foto("4_fin"); r.toca(20, 15); debe(hasta(PORTADA), "vuelve"); r.ms(400)
    r.toca(430, 245); r.ms(400); r.foto("5_menu"); r.toca(330, 90); r.ms(500); debe(pag() == TECLAS, "teclas"); r.foto("6_teclas"); r.toca(80, 64); r.ms(400); r.foto("7_espera"); r.tecla(13, 2); r.ms(300); debe(r.mem("cfg", 32)[16] == 2, f"tecla nueva {r.mem('cfg', 32)[16:28]}"); r.toca(410, 15); r.ms(300); debe(r.mem("cfg", 32)[16] == 8, "de fabrica")
if PARTE.startswith("nivel") and pag() == JUEGO:
    dedo(62, 130, True)
    for i in range(6): r.ms(1500); dedo(62 + (30 if i & 1 else -20), 125, True); r.foto(f"3_{i}")
    dedo(62, 130, False)
print(cps(), r.log().splitlines()[-int(os.environ.get("LOG", 12)):])
r.paso("RESULTADO:", "FAIL" if mal else "PASS", mal); sys.exit(mal > 0)
