# SPDX-License-Identifier: GPL-3.0-only
"""La pantalla grande y el texto verde en la IC-7300 emulada.
    base/venv/Scripts/python herramientas/probar_pantalla.py texto|js8|jtty|navtex|wspr|ft8 [carpeta_compilacion]
Abre la app, pone los dos ajustes en el menu y mira: filas, frecuencia al girar el dial, que tocar arriba no llega a la radio,
que la linea de arriba devuelve la normal, y que todo queda guardado en la SD."""
import sys
from radio_app import Radio
from emu_unicorn import run7300
caso = sys.argv[1]; out = sys.argv[2] if len(sys.argv) > 2 else "work/out"; mal = []
app, marca, on, tapado = {"texto": ("TEXTO", "tx_saved", "tx_on", "tx_hidden"), "js8": ("JS8", "js_tramas", "js_on", "js_hidden"), "jtty": ("JTTY", "jt_leidos", "jt_on", "jt_hidden"),
    "navtex": ("NAVTEX", "nv_msgs", "nv_on", "nv_hidden"), "wspr": ("WSPR", "ws_on", "ws_on", "ws_hidden"), "ft8": ("FT8", "launched", "launched", "radio_busy")}[caso]
FT8 = caso == "ft8"


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def dial(n): run7300.dial(r.m, n)


def hz(): return r.var("vis_hz")


def pixel(x0, y0, x1, y1, f):
    """cuantos puntos de esa zona de la foto cumplen f(r, g, b)"""
    from PIL import Image
    r.foto("z"); im = Image.open(r.dest / "z.png").convert("RGB"); (r.dest / "z.png").unlink(); return sum(f(*im.getpixel((x, y))) for x in range(x0, x1) for y in range(y0, y1))


verde = lambda a, b, c: b > 90 and a < b * .5 and c < b * .5
r = Radio(f"{app}.ICM", marca, f"pantalla_{caso}", out, [("IC-7300/LINCE.SET", b"lang=es\r\nmycall=EA2OY\r\nmygrid=IN91\r\n")])
r.espera({"texto": "texto.ready", "js8": "js8.ready", "jtty": "jtty.ready", "navtex": "navtex.ready", "wspr": "wspr.ready", "ft8": "ft8.cfg_lines"}[caso], 30000); r.ms(2500)
ajustes = lambda: r.fs().read_file("IC-7300/LINCE.SET").decode()
if FT8:
    r.toca(240, 200); r.ms(900); r.toca(430, 248); r.ms(900); r.foto("1_menu"); r.toca(100, 188); r.ms(900); r.toca(350, 192); r.ms(1500); r.foto("2_colores")
    debe(r.var("mi_verde") == 1, "texto verde"); r.toca(60, 248); r.ms(700); r.toca(60, 248); r.ms(1200); r.foto("3_verde"); debe(pixel(0, 0, 480, 220, verde) > 100, "se ve verde"); debe("green=1" in ajustes(), "guardado")
else:
    menu = lambda: (r.toca(445, 258), r.ms(900))
    r.foto("1_normal"); debe(r.var("vis_filas") == 5, "de fabrica, cinco filas"); menu(); r.foto("2_menu"); r.toca(100, 180); r.ms(900); r.foto("3_ajustes")
    r.toca(350, 120); r.ms(1000); r.toca(350, 180); r.ms(1200); r.foto("4_elegido"); debe(r.var("men_pag") == 5 and r.var("mi_grande") == 1 and r.var("mi_verde") == 1, "grande y verde")
    r.toca(60, 245); r.ms(700); r.toca(60, 245); r.ms(2500); r.foto("5_grande"); debe(r.var("vis_filas") == 13 and r.var("men_pag") == 0 and r.var("shown") == 1, "trece filas"); debe("big=1" in ajustes() and "green=1" in ajustes(), "guardado en la SD")
    debe(pixel(0, 0, 200, 18, verde) > 60, "la frecuencia, en verde"); debe(pixel(100, 40, 480, 100, lambda a, b, c: a + b + c > 60) == 0, "el numero grande no se ve")
    f0 = hz(); dial(40); r.ms(1500); f1 = hz(); r.foto("6_dial"); r.paso("dial:", f0, "->", f1); debe(f1 > f0, "el dial sigue moviendo la radio, y se ve")
    r.toca(200, 60); r.ms(500); r.toca(30, 60); r.ms(500); r.toca(65, 40); r.ms(1200); r.foto("7_toques"); debe(r.var(tapado) == 0 and r.var("shown") == 1 and hz() == f1, "tocar donde estaba la radio no le llega")
    debe(r.var("vis_filas") == 13, "sigue grande"); dial(10); r.ms(1200); debe(hz() > f1, "y el dial funciona despues de tocar")
    menu(); r.toca(60, 245); r.ms(1500); r.foto("8_tras_menu"); debe(r.var("vis_filas") == 13, "tras el menu, grande"); dial(5); r.ms(1200); f2 = hz(); debe(f2 > f1, "y con el dial")
    if caso == "wspr": r.toca(310, 258); r.ms(1500); r.foto("9_pagina_tx"); debe(r.var("vis_filas") == 5, "la pagina de transmitir, a tamano normal"); r.toca(60, 258); r.ms(1500); debe(r.var("vis_filas") == 13, "y vuelve")
    r.toca(200, 8); r.ms(1800); r.foto("A_vuelve"); debe(r.var("vis_filas") == 5 and "big=0" in ajustes(), "la linea de arriba devuelve la normal")
    debe(pixel(100, 40, 400, 100, lambda a, b, c: a > 200 and b > 200) > 300, "la frecuencia grande de la radio, otra vez")
    menu(); r.toca(400, 248); r.ms(1500); r.foto("B_cerrada"); debe(r.var(on) == 0, "se cierra")
print("RESULTADO: pantalla", caso, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
