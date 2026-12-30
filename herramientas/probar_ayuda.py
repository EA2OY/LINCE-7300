# SPDX-License-Identifier: GPL-2.0-only
"""La ayuda de cada app en la radio emulada: el indice, todas las paginas de todos los temas, y volver con el boton y con EXIT.
    base/venv/Scripts/python herramientas/probar_ayuda.py ft8|lq|texto|js8|jtty|imagen|wspr|navtex|morse|juegos|panel_y|panel_k|panel_x|panel_i|antena [carpeta] [en]   Capturas en work/prueba/ayuda_APP."""
import sys
from radio_app import Radio
a = [x for x in sys.argv[2:] if x != "en"]; app, out, EN = sys.argv[1], (a[0] if a else "work/out"), "en" in sys.argv[2:]
marca, listo = {"ft8": ("slot_seq", "ft8.voice_ready"), "lq": ("Lq_Lee", "ft8.voice_ready"), "texto": ("tx_saved", "texto.ready"), "js8": ("js_tramas", "js8.ready"), "jtty": ("jt_leidos", "jtty.ready"),
                "imagen": ("im_images", "imagen.ready"), "wspr": ("ws_turns", "wspr.ready"), "navtex": ("nv_msgs", "navtex.ready"), "morse": ("n_esc", "morse.listo"),
                "juegos": ("J_puntos", "juegos.listos"), "panel_y": ("ESTILO_Y", "paneles.listo"), "panel_k": ("ESTILO_K", "paneles.listo"), "panel_x": ("ESTILO_X", "paneles.listo"), "panel_i": ("ESTILO_I", "paneles.listo"), "antena": ("M_fase", "antena.lista")}[app]
r = Radio(f"{app.upper()}.ICM", marca, f"ayuda_{app}{'_en' if EN else ''}", out, [("IC-7300/LINCE.SET", b"lang=en\r\n" if EN else b"lang=es\r\n")])
mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
def en():                                                # -1 cerrada, 0 en el indice, 1 en un tema
    ab = {"ft8": lambda: r.var("page") == 5, "lq": lambda: r.var("page") == 5, "morse": lambda: r.var("pag") == 4, "panel_y": lambda: r.var("pag") == 4, "panel_k": lambda: r.var("pag") == 4, "panel_x": lambda: r.var("pag") == 4, "panel_i": lambda: r.var("pag") == 4, "antena": lambda: r.var("pag") == 4, "juegos": lambda: r.var("en_ayuda")}.get(app, lambda: r.var("men_pag") == 4)()
    return -1 if not ab else 0 if r.var("ay_tema") == 99 else 1
def abre():
    if app in ("ft8", "lq"):
        if r.var("page") != 3: r.toca(240, 200); r.ms(700); r.toca(430, 248); r.ms(700)
        r.toca(100, 120)
    elif app == "morse": r.toca(214, 18)
    elif app == "juegos": r.toca(148, 250)
    elif app == "panel_k": r.tecla(13, 3); r.ms(300); r.toca(315, 250)                                   # MENU, AYUDA
    elif app[:5] == "panel":                             # FUNC, pagina 3
        y = {"panel_y": 253, "panel_i": 251, "panel_x": 230}[app]; r.tecla(13, 4); r.ms(300); r.toca(446, y); r.ms(300); r.toca(446, y); r.ms(300); r.toca(34, {"panel_y": 215, "panel_i": 213, "panel_x": 199}[app])
    elif app == "antena": r.toca(440, 12); r.ms(500); r.toca(61, 178); r.ms(400)
    else:
        if r.var("men_pag") != 1: r.toca(450, 258); r.ms(600)
        r.toca(100, 120)
    r.ms(600)
r.espera(listo, 30000); r.ms(900); abre(); debe(en() == 0, "se abre la ayuda"); r.foto("indice")
n = 0
while n < 10:
    r.toca(120 + 236 * (n & 1), 42 + 38 * (n // 2)); r.ms(350)
    if en() != 1: break
    for p in range(9):
        debe(r.var("ay_tema") == n and r.var("ay_pag") == p, f"tema {n + 1}, pagina {p + 1}"); r.foto(f"{n + 1:02d}_{p + 1}"); r.toca(400, 246); r.ms(350)
        if en() == 1 and r.var("ay_pag") == p: r.toca(60, 246); r.ms(350)
        if en() != 1: break
    debe(en() == 0, "al acabar, el indice"); n += 1
debe(n >= 5, f"{n} temas"); r.toca(120, 42); r.ms(300); debe(en() == 1, "otra vez el primero"); r.tecla(14, 4, 90, 400); debe(en() == 0, "EXIT: al indice")
r.toca(60, 246); r.ms(500); debe(en() == -1, "VOLVER: sale de la ayuda"); r.foto("fuera")
print("RESULTADO: ayuda", app, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
