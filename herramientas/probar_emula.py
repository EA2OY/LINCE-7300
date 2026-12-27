# SPDX-License-Identifier: GPL-3.0-only
"""EMULA en la radio emulada, con los cartuchos propios de roms_prueba.py.
    probar_emula.py PARTE [salida] [en]     partes: lista, consolas, mandos, partidas, ajustes, archivos"""
import os, sys
from pathlib import Path
import radio_app as ra
from radio_app import run7300
PARTE = sys.argv[1]; OUT = sys.argv[2] if len(sys.argv) > 2 else "work/e1"; EN = "en" in sys.argv[3:]
ROMS = Path(os.environ["ROMS"])
mal = 0
def debe(si, que):
    global mal
    if not si: mal += 1
    r.paso("bien" if si else "MAL", que)
arch = [(f"IC-7300/ROMS/{f.name}", f.read_bytes()) for f in sorted(ROMS.iterdir()) if f.suffix[1:] in ("NES", "GB", "GBC", "SMS", "GG", "MD", "BIN")]
arch += [("IC-7300/ROMS/Un juego con el nombre muy largo que no cabe en la pantalla.nes", (ROMS / "PRUEBA.NES").read_bytes()), ("IC-7300/ROMS/MALO.NES", b"esto no es un juego" * 40), ("IC-7300/ROMS/COSA.ZIP", b"PK" * 100), ("IC-7300/ROMS/LEEME.TXT", b"hola"), ("IC-7300/ROMS/Otros/MIO.GB", (ROMS / "PRUEBA.GB").read_bytes())]
r = ra.Radio("EMULA.ICM", "cuadro_n", "emula_" + PARTE + ("_en" if EN else ""), OUT, [] if PARTE == "vacia" else arch, idioma=not EN)
r.espera("emula.listo", 8000); r.ms(600)
LISTA, JUEGO, PAUSA, AJ, TEC, PART = range(6)
pag = lambda: r.var("pag")
B = dict(arr=8, aba=9, izq=10, der=11, a=16, b=23, c=17, start=18, sel=19, exit=12, menu=3, func=4, mscope=5, quick=6, multi=26, pbt=27)
def tecla(n, dur=120, luego=400): p = B[n]; r.tecla(13 + p // 8, p % 8, dur, luego)
def aprieta(*n):
    d = {}
    for k in n: p = B[k]; d[13 + p // 8] = d.get(13 + p // 8, r.m.bus.front.table[13 + p // 8]) | 1 << p % 8
    run7300.front_set(r.m, d)
def suelta(): run7300.front_set(r.m, {i: 0 for i in range(13, 18)})
def gira(b, n): run7300.front_set(r.m, {b: (r.m.bus.front.table[b] + n) & 255}); r.ms(300)
bot = lambda: r.var("em_botones")
nombres = sorted([Path(n).name for n, _ in arch if n.count("/") == 2 and not n.endswith("TXT")], key=str.upper)
def abre(n):                                             # por su sitio en la lista: la carpeta va la primera
    if pag() == PAUSA: r.toca(410, 230); r.ms(700)
    i = nombres.index(n) + 1
    while (y := 68 + 40 * i + 20 - r.var("li") // 16) > 250: r.arrastra(200, 240, 200, 120); r.ms(700)
    while (y := 68 + 40 * i + 20 - r.var("li") // 16) < 75: r.arrastra(200, 120, 200, 240); r.ms(700)
    r.toca(150, y); r.ms(500)
def ventana():                                           # la pregunta de seguir: a empezar
    if pag() == PAUSA: r.toca(170, 175); r.ms(500)
if PARTE in ("lista", "vacia"):
    debe(pag() == LISTA, "sale la lista"); debe(r.var("ne") == (0 if PARTE == "vacia" else len(nombres) + 1), f"juegos {r.var('ne')} de {len(nombres) + 1}")
    r.foto("1_lista")
    if PARTE == "lista":
        r.arrastra(200, 240, 200, 90); r.ms(900); r.foto("2_mas"); debe(r.var("li") > 0, "se arrastra")
        r.arrastra(200, 90, 200, 250); r.arrastra(200, 90, 200, 250); r.ms(900)
        r.toca(150, 88); r.ms(500); r.foto("3_carpeta"); debe(r.var("ne") == 1, "entra en la carpeta"); r.toca(20, 15); r.ms(500); debe(r.var("ne") == len(nombres) + 1, "y vuelve")
        r.toca(462, 128); r.ms(300); r.foto("4_menu"); r.toca(350, 146); r.ms(500); r.toca(400, 50); r.ms(500); r.foto("5_favoritos"); debe(r.var("ne") == 1, "favorito puesto")
        r.toca(230, 50); r.ms(400); r.foto("6_recientes"); r.toca(60, 50); r.ms(400)
        r.toca(455, 15); r.ms(300); r.foto("7_menu"); tecla("exit")
        abre("MALO.NES"); r.foto("8_malo"); debe(pag() == LISTA, "el malo no se abre"); r.ms(2500)
        abre("COSA.ZIP"); r.foto("9_zip"); debe(pag() == LISTA, "el zip no se abre")
if PARTE in ("consolas", "consolas2"):
    for n in (("PRUEBA.NES", "MMC3.NES", "PRUEBA.GB", "COLOR.GBC", "PRUEBA.SMS") if PARTE == "consolas" else ("PRUEBA.GG", "PRUEBA.MD", "SOMBRAS.MD", "GRANDE.BIN")):
        abre(n); ventana(); debe(pag() == JUEGO, n + " se abre")
        a = r.var("cuadro_n"); t = r.u32(ra.p.MS); r.ms(1500); k = (r.var("cuadro_n") - a) * 1000 / (r.u32(ra.p.MS) - t)
        debe(50 < k < 62, f"cuadros por segundo: {k:.1f}"); debe(r.var("nc_") < 64 if "nc_" in r.M else True, "colores"); r.foto("c_" + n.replace(".", "_"))
        tecla("exit"); debe(pag() == PAUSA, "pausa"); r.ms(300); r.foto("p_" + n.replace(".", "_"))
if PARTE == "mandos":
    abre("PRUEBA.NES"); ventana()
    for k, v in dict(arr=1, aba=2, izq=4, der=8, a=16, b=32, start=1024, sel=2048, menu=4, func=8, mscope=32, quick=16, multi=1024, pbt=2048).items():
        aprieta(k); r.ms(150); debe(bot() == v, f"tecla {k}: {bot()}"); suelta(); r.ms(100)
    aprieta("der", "a"); r.ms(150); debe(bot() == 24, "derecha y A a la vez"); suelta(); r.ms(100); debe(bot() == 0, "al soltar, nada")
    cx, cy = r.var("cx"), r.var("cy")
    for (dx, dy), v in {(0, -35): 1, (0, 35): 2, (-35, 0): 4, (35, 0): 8, (25, -25): 9, (-25, 25): 6}.items():
        run7300.touch(r.m, cx + dx, cy + dy, True); r.ms(150); debe(bot() == v, f"cruceta {dx},{dy}: {bot()}")
        if v == 9: r.foto("1_cruceta")
        run7300.touch(r.m, cx + dx, cy + dy, False); r.ms(120)
    d = 480 - cx
    for x, y, v, n in ((d + 24, 150, 16, "A"), (d - 26, 206, 32, "B"), (d - 1, 178, 48, "A y B"), (d, 58, 1024, "START"), (40, 58, 2048, "SELECT")):
        run7300.touch(r.m, x, y, True); r.ms(150); debe(bot() == v, f"toca {n}: {bot()}"); run7300.touch(r.m, x, y, False); r.ms(120)
    r.toca(d, 20); debe(r.var("son_vol") == 3, "volumen"); r.foto("2_volumen"); r.toca(40, 20); debe(pag() == PAUSA, "el boton de menu")
    abre("PRUEBA.MD"); ventana(); d = 480 - r.var("cx")
    for k, v in dict(b=16, a=32, c=64, mscope=16, quick=32).items(): aprieta(k); r.ms(150); debe(bot() == v, f"MD {k}"); suelta(); r.ms(100)
    for y, v in ((112, 64), (170, 32), (228, 16)):
        run7300.touch(r.m, d, y, True); r.ms(150); debe(bot() == v, f"MD toca {y}: {bot()}"); run7300.touch(r.m, d, y, False); r.ms(100)
if PARTE == "partidas":
    abre("PRUEBA.MD"); ventana(); r.ms(500); tecla("exit"); r.toca(410, 70); r.ms(500); debe(pag() == PART, "guardar"); r.toca(100, 90); r.ms(1200); debe("emula.guarda" in r.log(), "guardada"); r.foto("1_pausa")
    r.toca(280, 125); r.ms(700); r.foto("2_cargar"); r.toca(100, 90); r.ms(900); debe(pag() == JUEGO and "emula.carga" in r.log(), "cargada"); r.foto("3_sigue")
    tecla("exit"); r.toca(410, 230); r.ms(1200); debe(pag() == LISTA, "otro juego")
    abre("PRUEBA.MD"); r.foto("4_seguir"); debe(pag() == PAUSA, "pregunta si seguir"); r.toca(320, 175); r.ms(900); debe(pag() == JUEGO, "sigue")
    print(sorted(e for e in r.fs().listdir("IC-7300/ROMS/SAVES")) if hasattr(r.fs(), "listdir") else "")
if PARTE == "ajustes":
    abre("PRUEBA.NES"); ventana(); tecla("exit"); r.toca(280, 180); r.ms(500); r.foto("1_ajustes"); debe(pag() == AJ, "ajustes")
    v = r.var("idioma"); r.toca(390, 54); r.ms(500); r.foto("2_idioma"); debe(r.var("idioma") != v, "idioma"); r.toca(390, 54); r.ms(400)
    for k in (1, 2):
        r.toca(390, 94); r.ms(200); tecla("exit"); r.toca(280, 70); r.ms(700); r.foto(f"3_tam{k}"); debe(pag() == JUEGO, "tamano"); tecla("exit"); r.toca(280, 180); r.ms(400)
    r.toca(390, 214); r.ms(500); r.foto("4_teclas"); debe(pag() == TEC, "teclas"); r.toca(240, 64); r.ms(400); r.foto("5_espera"); B["vox"] = 2; tecla("vox"); debe(r.mem("cfg", 40)[4 + 14 + 0 + 4] == 2 or 2 in r.mem("cfg", 40)[18:30], "tecla cambiada"); r.foto("6_teclas")
    tecla("exit"); tecla("exit"); tecla("exit"); r.ms(400); debe(pag() == JUEGO, "de vuelta"); aprieta("vox"); r.ms(150); debe(bot() == 16, f"VOX es A: {bot()}"); suelta()
    tecla("exit"); r.toca(280, 180); r.ms(300); gira(24, 8); r.arrastra(200, 240, 200, 60); r.arrastra(200, 240, 200, 60); r.ms(700); r.foto("7_mas")
print([l for l in r.log().splitlines() if "fps" in l or "queda" in l or ".mem" in l])
r.paso("RESULTADO:", "FAIL" if mal else "PASS", mal); sys.exit(mal > 0)
