# SPDX-License-Identifier: GPL-3.0-only
"""La app NAVTEX y DSC en la IC-7300 emulada.
    base/venv/Scripts/python herramientas/probar_dsc.py dsc|avisos|filtros [carpeta_compilacion] [en]
dsc: elegir el canal y leer un socorro y una prueba. avisos: urgente, repetido, oculto e incompleto. filtros: las paginas y lo que guardan."""
import sys
from radio_app import Radio, np
from probar_navtex import emision
a = [x for x in sys.argv[2:] if x != "en"]; caso, out, EN = sys.argv[1], (a[0] if a else "work/out"), "en" in sys.argv[2:]; mal = []


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def llamada(sym, centro=1700.0):
    """una llamada M.493 a 12 kHz: puntos, enfase y cada caracter dos veces"""
    ecc = 0
    for v in sym: ecc ^= v
    dx = [sym[0]] + sym[:-1] + [sym[-1], ecc, sym[-1], sym[-1]]; b = [i & 1 for i in range(60)]
    def c(v): u = [v >> k & 1 for k in range(7)]; n = 7 - sum(u); return u + [n >> k & 1 for k in (2, 1, 0)]
    for k in range(6): b += c(125) + c(111 - k)
    for k in range(len(dx) + 2): b += c(dx[k] if k < len(dx) else 117) + c(105 - k if k < 2 else dx[k - 2])
    f = np.repeat(np.where(np.array(b) == 1, centro - 85, centro + 85), 120); return np.concatenate([np.zeros(6000), np.sin(2 * np.pi * np.cumsum(f) / 12000), np.zeros(9000)])


def texto(*t): return np.concatenate([np.array(emision(x, 1700.0, 15.0, 25)[::4], float) / (1 << 23) / 0.3 for x in t])
def lineas(): n = r.var("line_n"); L = r.mem("lines", 39 * 64); return [L[39 * (i % 64):39 * (i % 64) + 39].split(b"\0")[0].decode("latin1") for i in range(max(0, n - 60), n)]
def sd(n): return r.fs().read_file(f"IC-7300/{n}").decode("latin1")


arch = [("IC-7300/LINCE.SET", b"lang=" + (b"en" if EN else b"es") + b"\r\nmycall=EA2OY\r\nmygrid=IN91\r\n")]
if caso == "avisos":
    arch.append(("IC-7300/NAVTEX.SET", b"hide_types=E\r\n")); V = "NAVEGACION CON CUIDADO EN ZONA NORTE"
    arch.append(("IC-7300/NAVTEX.VIS", ("EA11 H " + str((26 * 12 + 12) * 31 * 1440 + 24 * 1440 + 100) + " " + V.replace(" ", "")[:24] + "\r\n").encode()))
r = Radio("NAVTEX.ICM", "nv_msgs", f"navtex_{caso}{'_en' if EN else ''}", out, arch)
r.pon_hora(5, 11, 30); r.espera("navtex.ready", 8000); r.ms(1000)
if caso == "dsc":
    r.toca(445, 258); r.ms(900); r.foto("1_menu"); r.toca(100, 120); r.ms(900); r.foto("2_ayuda"); r.toca(60, 248); r.ms(600); r.toca(100, 60); r.ms(900); r.foto("3_bandas"); r.toca(80, 120); r.ms(1500)
    debe(r.var("nv_canal") == 2187500, f"canal DSC {r.var('nv_canal')}"); r.foto("4_dsc")
    r.ms(int(r.suena(llamada([112, 22, 41, 23, 45, 60, 101, 14, 32, 50, 8, 30, 4, 10, 109, 127]), 0.2)) + 2500); r.foto("5_socorro"); L = lineas(); r.paso(L)
    debe(any("224123456" in x and ("SPAIN" if EN else "ESPANA") in x for x in L) and any("43 25'N 008 30'W  04:10 UTC" in x for x in L) and any("2182.0 kHz" in x for x in L), "socorro: barco, posicion y donde sigue")
    r.ms(int(r.suena(llamada([120, 0, 22, 41, 2, 20, 108, 22, 97, 16, 0, 0, 118, 126, 126, 126, 126, 126, 126, 126, 117]), 0.2)) + 2500); r.foto("6_prueba"); L = lineas(); r.paso(L)
    debe(r.var("nv_llamadas") == 2 and any(("TEST" if EN else "PRUEBA") in x for x in L) and any("002241022" in x for x in L), "prueba a una costera"); s = sd("DSC.TXT"); r.paso(s); debe(s.count("=== 2026-12-24 05:11  dial 2187.5 kHz") == 2 and "M.493: 112 112 22 41 23 45 60" in s, "DSC.TXT")
elif caso == "avisos":
    x = texto("ZCZC EB47\nTEMPORAL FUERZA 9 EN FINISTERRE ESTA NOCHE\nNNNN\n", "ZCZC EA11\n" + V + "\nNNNN\n", "ZCZC EE12\nVIENTO FLOJO Y MAR RIZADA\nNNNN\n"); t = int(r.suena(x, 0.2)); r.ms(t // 3); r.foto("1_temporal"); r.ms(t - t // 3 + 1200); r.foto("2_repetido_oculto"); L = lineas(); r.paso(L)
    debe(any("EB47" in x for x in L) and any("FINISTERRE" in x for x in L), "ensena el temporal"); debe(any(("EA11 REPEATED" if EN else "EA11 REPETIDO") in x for x in L) and not any("CUIDADO" in x for x in L), "el repetido, solo una linea"); debe(any(("EE12 HIDDEN" if EN else "EE12 OCULTO") in x for x in L) and not any("RIZADA" in x for x in L), "el oculto, solo una linea")
    x = texto("ZCZC ED20\nBUSQUEDA DE UN VELERO DE DOCE METROS CASCO BLANCO CON TRES PERSONAS A BORDO\nNNNN\n"); r.ms(int(r.suena(x[:int(len(x) * 0.62)], 0.2)) + 5000); r.foto("3_salvamento"); L = lineas(); r.paso(L); debe(any(("ED20 SEARCH AND RESCUE" if EN else "ED20 BUSQUEDA Y SALVAMENTO") in x for x in L), "salvamento")
    x = texto("ZCZC EA33\nBOYA SIN LUZ EN LA ENTRADA DEL PUERTO DE GIJON SE RUEGA PRECAUCION AL NAVEGAR POR LA ZONA Y AVISAR A LA COSTERA\nNNNN\n"); r.ms(int(r.suena(x[int(len(x) * 0.28):], 0.2)) + 5000); r.foto("4_sin_principio")
    s = sd("NAVTEX.TXT"); r.paso(s); debe("TEMPORAL FUERZA 9" in s and "RIZADA" in s, "SD: el temporal y el oculto"); debe("CUIDADO" not in s, "SD: el repetido no"); debe(("(INCOMPLETE)" if EN else "(INCOMPLETO)") in s and "VELERO" in s, "SD: el cortado, marcado"); debe(("(NO BEGINNING)" if EN else "(SIN PRINCIPIO)") in s and "COSTERA" in s, "SD: el cogido a medias")
    s = sd("NAVTEX.VIS"); r.paso(s); debe("EB47" in s and "EA11" in s and "ED20" not in s, "recuerda los que llegaron enteros")
else:
    r.toca(445, 258); r.ms(900); r.toca(100, 180) if False else r.toca(350, 120); r.ms(900); r.foto("1_tipos"); debe(r.var("men_pag") == 8, "pagina de tipos"); r.toca(240, 50); r.ms(700); r.toca(400, 145); r.ms(700); r.foto("2_dos_fuera")
    r.toca(400, 248); r.ms(1500); r.foto("3_estaciones"); r.toca(400, 248); r.ms(1500); r.toca(8 + 67 * 4 + 30, 50); r.ms(1500); r.foto("4_solo_E"); r.toca(60, 248); r.ms(700); r.toca(60, 248); r.ms(2500); r.foto("5_app")
    s = sd("NAVTEX.SET"); r.paso(s); debe("hide_types=EZ" in s and "hide_stations=ABCDFGHIJKLMNOPQRSTUVWXYZ" in s, "guarda los filtros")
r.paso(r.log()[-400:]); print("RESULTADO: navtex", caso, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
