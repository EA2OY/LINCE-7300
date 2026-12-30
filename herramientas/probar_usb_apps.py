# SPDX-License-Identifier: GPL-2.0-only
"""Teclado y mandos USB, por LINCE-BUS, dentro de las apps, sin tocar la pantalla de la radio.
    base/venv/Scripts/python herramientas/probar_usb_apps.py texto|ft8|logbook|archivos|juegos|coches|doom|emula|neogeo [carpeta_compilacion] [ROM]
doom: WAD=ruta. emula y neogeo: la ROM, en la orden."""
import os, struct, sys
from pathlib import Path
from radio_app import Radio
import lincebus_pc as bus
caso = sys.argv[1]; out = (sys.argv[2:] + ["work/out"])[0]; mal = []
ICM, MARCA = {"texto": ("TEXTO", "tx_mode"), "ft8": ("FT8", "ft8_draws"), "logbook": ("LOGBOOK", "n_pas"), "archivos": ("ARCHIVOS", "ent"), "juegos": ("JUEGOS", "J_puntos"), "coches": ("RACING", "g_porton_w"), "doom": ("DOOM", "j_abierto"), "emula": ("EMULA", "cuadro_n"), "neogeo": ("EMUNEO", "neo_pag")}[caso]
arch = [("IC-7300/MODS/BUS.TXT", b"3"), ("IC-7300/LINCE.SET", b"lang=es\r\n" + (b"" if caso == "ft8" else b"mycall=EA2OY\r\nmygrid=IN91\r\n"))]
if caso == "doom": arch.append(("IC-7300/DOOM/DOOM1.WAD", Path(os.environ["WAD"]).read_bytes())); arch.append(("IC-7300/DOOM.BIN", Path(Path(__file__).resolve().parents[1] / "mods/doom/DOOM.BIN").read_bytes()))
if caso == "coches": arch.append(("IC-7300/COCHES.BIN", Path(Path(__file__).resolve().parents[1] / "mods/coches/COCHES.BIN").read_bytes()))
if caso in ("emula", "neogeo"): J = Path(sys.argv[3]); arch.append(("IC-7300/ROMS/" + J.name, J.read_bytes()))
r = Radio(ICM + ".ICM", MARCA, "usb_" + caso, out, arch)


def debe(c, t, *a):
    r.paso("bien:" if c else "MAL:", t, *a)
    if not c: mal.append(t)


ARR, ABA, IZQ, DER, A, B, C, D, START = 1, 2, 4, 8, 16, 32, 64, 128, 0x1000
def mando(b, j=0, x=0, y=0): bus.pide(r, 0x12, struct.pack("<BHbbbb", j, b, x, y, 0, 0))
def pulsa(b, luego=250, j=0): mando(b, j); mando(0, j); r.ms(luego)
def letra(k, luego=30):
    bus.pide(r, 0x10, struct.pack("<HBB", k, 0, 1)); bus.pide(r, 0x10, struct.pack("<HBB", k, 0, 0)); r.ms(luego)
def tiene(b, seg=1200):                                  # mantiene el boton: hay que repetir antes de 1,5 s
    for _ in range(seg // 600): mando(b); r.ms(600)


r.ms(2500); r.foto("0")
if caso == "texto":
    for c in "cq test": letra(ord(c))
    r.ms(300); r.foto("1_escribe"); debe(r.mem("tec_abierto", 1) == b"\1", "escribir abre el teclado"); t = bytes(r.m.uc.mem_read(r.u32((r.M["t_txt"] + r.u32(r.R["ic__mod_delta"])) & 0xFFFFFFFF), 40)).split(b"\0")[0]
    debe(t.strip() == b"CQ TEST", "lo escrito", t); letra(0x103); letra(0x103); r.ms(200)
    letra(0x102, 700); r.foto("2_esc"); debe(r.mem("tec_abierto", 1) == b"\0", "Esc lo cierra")
    letra(0x111, 400); r.foto("3_f1"); debe(r.mem("tec_abierto", 1) == b"\1" and r.var("tx_on") == 1, "F1 pone el primer texto, sin transmitir")
    letra(0x102, 700); debe(bus.pide(r, 0x31, b"HOLA 73") == b"\0", "texto desde el ordenador"); r.ms(500); r.foto("4_pc"); debe(r.mem("tec_abierto", 1) == b"\1", "se escribe, sin transmitir")
elif caso == "ft8":
    r.toca(240, 158); r.ms(700); r.toca(430, 246); r.ms(500); r.foto("0b"); r.toca(240, 60); r.ms(700); debe(r.var("page") == 2, "pide el indicativo"); [letra(0x103) for _ in range(12)]; [letra(ord(c)) for c in "ea2oyx"]; letra(0x103); r.ms(300); r.foto("1_escribe"); debe(r.mem("kb_text", 6) == b"EA2OY\0", "indicativo a teclado", r.mem("kb_text", 8)); letra(0x101, 1500); r.foto("2_enter"); debe(r.mem("mi_call", 6) == b"EA2OY\0" or r.var("kb_item") == 1, "ENTER lo guarda")
elif caso == "logbook":
    [letra(ord(c), 60) for c in "ea1abc 59 59"]; r.ms(400); r.foto("1_escribe"); letra(0x101, 900); r.foto("2_linea"); debe(r.mem("fo", 6) == b"EA1ABC", "la linea rellena la ficha", r.mem("fo", 12)); letra(0x101, 2500); r.foto("3_apuntado"); a = r.fs().read_file("IC-7300/LINCELOG.ADI") if hasattr(r.fs(), "read_file") else b""; debe(b"EA1ABC" in a, "ENTER lo apunta", len(a))
elif caso == "archivos":
    r.toca(455, 16); r.ms(500); r.foto("1_menu"); r.toca(380, 32 + 2 * 34 + 20); r.ms(500); r.foto("2_puertos"); r.toca(380, 32 + 20 + 34); r.ms(1800); r.foto("3_remote"); debe(r.fs().read_file("IC-7300/MODS/BUS.TXT")[:1] == b"1", "guarda REMOTE", r.fs().read_file("IC-7300/MODS/BUS.TXT"))
elif caso == "juegos":
    r.toca(60, 60); r.ms(600); pulsa(A, 700); r.foto("1_juego"); x = r.var("px", True); pulsa(IZQ); debe(r.var("px", True) == x - 1, "cruceta a la izquierda"); letra(0x109, 200); debe(r.var("px", True) == x, "flecha derecha del teclado")
    pulsa(START); debe(r.var("pausa") == 1, "START: pausa"); pulsa(START); debe(r.var("pausa") == 0, "y sigue")
else:
    pulsa(ABA); pulsa(ARR); r.foto("1_foco")
    if caso == "coches":
        for i in range(3): pulsa(A, 1500); r.foto(f"2_{i}")
        r.ms(6000); tiene(A, 3000); r.foto("3_corre"); mando(A, 0, 100); r.ms(300); r.foto("4_gira"); debe(r.m.uc.mem_read(r.R["pad"], 2) == b"\x10\0", "acelera y gira con el palo")
    if caso == "doom":
        pulsa(DER); pulsa(A, 900); r.foto("2_nueva"); pulsa(A, 900); pulsa(A, 9000); r.foto("3_antes"); tiene(ARR, 1800); r.foto("4_anda"); tiene(IZQ, 1200); r.foto("5_gira"); mando(A); r.ms(150); r.foto("6_dispara"); mando(0); debe(r.var("corre") == 1, "empieza y se juega sin tocar la pantalla")
    if caso in ("emula", "neogeo"):
        for i in range(3):
            if r.var("maq") == 0 or r.var("pag") != 1: pulsa(A, 2500); r.foto(f"2_{i}")
        r.ms(1500); debe(r.var("pag") == 1, "abre el juego con el mando"); mando(A | ARR); mando(B | DER, 1); r.ms(200)
        debe(r.var("em_botones") & 0x3F == 17 and r.var("em_bot2") & 0x3F == 40, "dos jugadores a la vez", r.var("em_botones"), r.var("em_bot2"))
        mando(0); mando(0, 1); r.ms(200); debe(r.var("em_botones") == 0, "sueltos"); r.foto("3_juego")
        pulsa(0x4000, 700); debe(r.var("pag") == 2, "MENU: pausa"); r.foto("4_pausa")
        c = (r.M["cfg"] + r.u32(r.R["ic__mod_delta"])) & 0xFFFFFFFF; n = 4 + 15 + 12 + 200                             # el ajuste de mandos cambiados: el 1 lleva al jugador 2
        for i in range(5): pulsa(ABA, 120)               # AJUSTES, con el mando
        r.foto("4_foco"); pulsa(A, 700)
        debe(r.var("pag") == 3, "AJUSTES"); fila = 12 if caso == "neogeo" else 18
        for _ in range(fila + 1): pulsa(ABA, 90)
        r.ms(300); r.foto("5_ajuste"); pulsa(A, 1500); debe(r.u8(c + n) == 1, "MANDOS USB 1 Y 2: CAMBIADOS"); r.foto("6_cambiados")
        for _ in range(4):
            if r.var("pag") == 1: break
            pulsa(0x4000, 700)
        debe(r.var("pag") == 1, "vuelve al juego", r.var("pag")); mando(A | ARR); mando(B | DER, 1); r.ms(200)
        debe(r.var("em_botones") & 0x3F == 40 and r.var("em_bot2") & 0x3F == 17, "los dos, cambiados", r.var("em_botones"), r.var("em_bot2")); mando(0); mando(0, 1); r.ms(200)
r.foto("9"); print("RESULTADO:", caso, "FAIL " + "; ".join(mal) if mal else "PASS"); sys.exit(bool(mal))
