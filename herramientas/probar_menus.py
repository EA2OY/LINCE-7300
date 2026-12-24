# SPDX-License-Identifier: GPL-2.0-only
"""El menu comun en cada app de la IC-7300 emulada, desde la primera vez que se abre: idioma, ayuda, bandas y modos.
    base/venv/Scripts/python herramientas/probar_menus.py ft8|imagen|wspr|navtex [carpeta_compilacion] [en]"""
import sys
from radio_app import Radio
a = [x for x in sys.argv[2:] if x != "en"]; caso, out, EN = sys.argv[1], (a[0] if a else "work/out"), "en" in sys.argv[2:]
app, marca, listo, dial = {"ft8": ("FT8.ICM", "slot_seq", "ft8.voice_ready", 14074000), "imagen": ("IMAGEN.ICM", "im_images", "imagen.ready", 14230000),
                           "wspr": ("WSPR.ICM", "ws_turns", "wspr.ready", 14095600), "navtex": ("NAVTEX.ICM", "nv_msgs", "navtex.ready", 516300)}[caso]
FT8 = caso == "ft8"; mal = []


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


r = Radio(app, marca, f"menu_{caso}{'_en' if EN else ''}", out, [], idioma=False)
pag = lambda: r.var("page") if FT8 else r.var("men_pag")
r.pon_hora(5, 11, 30); r.espera(listo, 30000); r.ms(1500); r.foto("1_idioma"); debe(pag() == (6 if FT8 else 5), "la primera vez pregunta el idioma")
r.toca(350 if EN else 120, 120); r.ms(1200); r.foto("2_app"); debe(pag() == 0 and r.var("idioma") == EN, "idioma elegido")
if FT8: r.toca(240, 200); r.ms(900); r.foto("2b_panel")
menu = lambda: (r.toca(430, 248 if FT8 else 258), r.ms(900))
menu(); r.foto("3_menu"); debe(pag() == (3 if FT8 else 1), "menu")
r.toca(100, 120); r.ms(900); r.foto("4_ayuda"); r.toca(60, 248); r.ms(700)
r.toca(100, 60); r.ms(900); r.foto("5_bandas")
x, y = {"ft8": (400, 82), "imagen": (400, 50), "wspr": (400, 98), "navtex": (80, 50)}[caso]
r.toca(x, y); r.ms(1500); r.foto("6_en_banda"); debe(pag() == 0, "la radio acepta la banda")
hz = r.var("ic__freq") if "ic__freq" in r.M else None; r.paso("dial", hz, [l for l in r.log().split() if "banda" in l or "ft8.band" in l])
if FT8: menu(); r.toca(350, 180); r.ms(900); r.foto("7_ajustes"); r.toca(60, 248); r.ms(600); r.toca(60, 248); r.ms(600)
if caso in ("imagen", "wspr"):
    r.toca(250 if caso == "imagen" else 60, 258); r.ms(900); r.foto("7_modos"); r.toca(240, 45); r.ms(1500); r.foto("8_otro_modo"); menu(); r.toca(100, 60); r.ms(900); r.foto("9_bandas"); r.toca(60, 248); r.ms(600); r.toca(60, 248); r.ms(600)
s = r.fs().read_file("IC-7300/LINCE.SET"); debe(s.startswith(b"lang=en" if EN else b"lang=es"), repr(s))
menu(); r.toca(400, 248); r.ms(1500); r.foto("99_cerrada"); debe(r.var({"ft8": "launched", "imagen": "im_on", "wspr": "ws_on", "navtex": "nv_on"}[caso]) == 0, "CERRAR APP la cierra")
print("RESULTADO: menu", caso, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
