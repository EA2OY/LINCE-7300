# SPDX-License-Identifier: GPL-2.0-only
"""LINCE-BUS: octetos de verdad por los puertos REMOTE y USB de la radio emulada, con la app ARCHIVOS abierta.
    base/venv/Scripts/python herramientas/probar_lincebus.py puerto|raton|teclas|tarjeta|servicios|apagado [carpeta_compilacion]"""
import struct, sys, zlib
from radio_app import Radio
import lincebus_pc as bus
from lincebus_pc import trama
caso, out = sys.argv[1], (sys.argv[2:] + ["work/out"])[0]
mal = []
def debe(c, t, *a):
    r.paso("bien:" if c else "MAL:", t, *a)
    if not c: mal.append(t)


def manda(f, puerto=0, espera=400): return bus.manda(r, f, puerto, espera)
def pide(sub, d=b"", puerto=0, seq=None): return bus.pide(r, sub, d, puerto, seq)
def raton(x, y, b=0, rueda=0): return pide(0x11, struct.pack("<HHBb", x, y, b, rueda))
def tecla(k, abajo): return pide(0x10, struct.pack("<HBB", k, 0, abajo))
LARGO = bytes(range(256)) * 5 + b"fin"
r = Radio("ARCHIVOS.ICM", "idioma", "lincebus_" + caso, out,
          [("IC-7300/MODS/BUS.TXT", b"0" if caso == "apagado" else b"3"), ("IC-7300/PRUEBA/LARGO.BIN", LARGO), ("IC-7300/PRUEBA/UNO.TXT", b"hola")])
r.ms(1500)
R = r.R
if caso == "apagado":
    f = manda(trama(1, 1)); debe(f is not None and f[4] == 0xFA, "apagado: la radio contesta FA, como sin LINCE", f and f.hex())
elif caso == "puerto":
    for q, n in ((0, "REMOTE"), (1, "USB")):
        a = pide(1, puerto=q); debe(a and a[:3] == b"\x01\x00\x08" and a[4] == 0, "PING por " + n, a and a.hex())
    f = manda(b"\xfe\xfe\x94\xe0\x03\xfd"); debe(f is None, "el CI-V de siempre no se toca (contesta a E0)")
    c = r.m.bus.civ[0].frames; debe(any(x[2:5] == b"\xe0\x94\x03" for x in c), "y contesta la frecuencia", c[-1].hex())
    a = trama(1, 9); f = manda(a[:-2] + bytes([a[-2] ^ 1]) + b"\xfd"); debe(f and f[4] == 0xFA, "suma mala: FA")
    f = manda(trama(0x31, 7, b"a\xfcb", crudo=True)); debe(f is None, "una trama con FC dentro la tira la radio", f and f.hex())
    a = pide(0x31, b"\xfb\xfc\xfd\xfe\xff"); debe(a == b"\0", "con el escape FB llegan FB a FF")
    a = pide(0x31, b"x"); debe(a is None or a[:1] == b"\x80", "la segunda linea espera a que se lea la primera", a)
    a = pide(0x40); debe(a and struct.unpack("<IIHH", a[:12])[2] == 1, "DIAG cuenta la trama mala", a and a.hex())
elif caso == "raton":
    r.foto("0"); raton(200, 100); r.ms(200); r.foto("1_cursor"); raton(300, 160); r.ms(200); r.foto("2_mueve")
    from PIL import Image, ImageChops
    a, b = (Image.open(r.dest / f"{n}.png").convert("RGB") for n in ("0", "2_mueve"))
    debe(ImageChops.difference(a.crop((190, 90, 230, 130)), b.crop((190, 90, 230, 130))).getbbox() is None, "el cursor devuelve lo que tapaba")
    debe(ImageChops.difference(a.crop((296, 156, 316, 180)), b.crop((296, 156, 316, 180))).getbbox() is not None, "y se ve en el sitio nuevo")
    raton(440, 258); raton(440, 258, 1); r.ms(150); raton(440, 258, 0); r.ms(900); r.foto("3_clic")
    c = Image.open(r.dest / "3_clic.png").convert("RGB"); debe(ImageChops.difference(b.crop((0, 40, 480, 230)), c.crop((0, 40, 480, 230))).getbbox() is not None, "clic izquierdo: como el dedo")
    raton(100, 258, 2); raton(100, 258, 0); r.ms(900); r.foto("4_derecho")
    d = Image.open(r.dest / "4_derecho.png").convert("RGB"); debe(ImageChops.difference(c.crop((0, 0, 90, 230)), d.crop((0, 0, 90, 230))).getbbox() is not None, "clic derecho: EXIT, sube una carpeta")
    r.ms(5600); r.foto("5_quieto"); e = Image.open(r.dest / "5_quieto.png").convert("RGB")
    debe(ImageChops.difference(d, e).getbbox() is not None and e.getpixel((101, 262)) == e.getpixel((130, 250)), "a los 5 segundos se quita")
    raton(200, 100, 1); r.ms(200); debe(r.u32(R["mb"]) == 1, "boton apretado"); r.ms(1700); debe(r.u32(R["mb"]) == 0, "sin noticias en 1,5 s, se suelta")
elif caso == "teclas":
    tecla(0x106, 1); r.ms(60); debe(r.u32(R["kpad"]) == 1, "flecha arriba, como un mando"); tecla(ord("z"), 1); r.ms(60); debe(r.u32(R["kpad"]) == 17, "y Z a la vez")
    tecla(0x106, 0); r.ms(60); debe(r.u32(R["kpad"]) == 16, "suelta una sola"); r.ms(1700); debe(r.u32(R["kpad"]) == 0, "enchufe fuera: ninguna tecla pegada")
    for _ in range(20): tecla(ord("a"), 1); tecla(ord("a"), 0)
    debe(r.u32(R["kpad"]) == 0, "con la cola llena tampoco se queda pegada")
    for j in (0, 1):
        pide(0x12, struct.pack("<BHbbbb", j, 0x11, -100, 50, 0, 0)); r.ms(40)
    debe(r.u32(R["pad"]) == 0x11 and r.u32(R["pad"] + 4) == 0x11 and r.u32(R["stick"]) & 0xFFFF == 0x329C, "dos mandos a la vez")
    pide(0x13, struct.pack("<hBB", -5, 0, 0)); pide(0x13, struct.pack("<hBB", 7, 0, 1)); debe(r.u32(R["dmain"]) == 0xFFFFFFFB and r.u32(R["dmulti"]) == 7, "mando de sintonia")
elif caso == "tarjeta":
    n, i = [], 0
    while (a := pide(0x20, struct.pack("<H", i) + b"PRUEBA")) and a[0] == 0: n.append((a[10:], struct.unpack("<I", a[2:6])[0])); i += 1
    debe(sorted(n) == [(b"LARGO.BIN", len(LARGO)), (b"UNO.TXT", 4)] and a[0] == 4, "lista de una carpeta", n)
    d = b""
    while (a := pide(0x21, struct.pack("<IB", len(d), 40) + b"PRUEBA/LARGO.BIN")) and a[0] == 0: d += a[5:]
    debe(d == LARGO, "leer un archivo con todos los octetos", len(d))
    a = pide(0x23, b"\0PRUEBA/LARGO.BIN"); debe(a == b"\0" + struct.pack("<II", len(LARGO), zlib.crc32(LARGO)), "largo y CRC32", a and a.hex())
    debe(pide(0x22, b"\0PRUEBA/UNO.TXT")[0] == 0, "abrir para escribir"); k = 0; q = LARGO[100:420]
    while k < len(q): a = pide(0x22, b"\1" + struct.pack("<I", k) + q[k:k + 32]); k += 32
    debe(r.fs().read_file("IC-7300/PRUEBA/UNO.TXT") == b"hola", "hasta cerrar, el viejo sigue ahi")
    debe(pide(0x22, b"\2")[0] == 0, "cerrar"); a = pide(0x23, b"\0PRUEBA/UNO.TXT"); debe(a == b"\0" + struct.pack("<II", len(q), zlib.crc32(q)), "escrito entero", a.hex())
    r.ms(1500); x = r.fs().read_file("IC-7300/PRUEBA/UNO.TXT"); debe(x == q, "y en la tarjeta", len(x))
    debe(pide(0x23, b"\1PRUEBA/UNO.TXT")[0] == 0 and pide(0x21, struct.pack("<IB", 0, 9) + b"PRUEBA/UNO.TXT")[0] == 1, "borrar")
    for x in (b"MODS/LIST.TXT", b"mods/LIST.TXT", b"../UNO.TXT", b"PRUEBA/../MODS/LIST.TXT", b"Setting/A.TXT", b"mod.dat", b"C:/A.TXT"):
        debe(pide(0x22, b"\0" + x)[0] == 3 and pide(0x23, b"\1" + x)[0] == 3, "no deja tocar " + x.decode())
else:
    n, i = [], 0
    while (a := pide(2, bytes([0, i]))) and a[0] == 0: n.append(a[2:]); i += 1
    debe(len(n) == 1 and b"ARCHIVOS" in n[0].upper() or b"FILE" in n[0].upper(), "lista de apps", n)
    debe(pide(2, bytes([1, 0])) == b"\0", "abrir una app"); r.ms(1200); r.foto("1_abierta"); debe(pide(1)[4] == 0, "abierta")
    debe(pide(0x32, struct.pack("<HBBBBBHB", 2026, 12, 30, 12, 0, 0, 0, 2) + b"IN80DJ") == b"\0" and r.m.uc.mem_read(R["place"], 6) == b"IN80DJ", "la cuadricula del GPS")
    debe(pide(0x30) == b"\4\0\0\0\0", "sin mensajes leidos")
    pide(0x12, struct.pack("<BHbbbb", 0, 0x3000, 0, 0, 0, 0)); r.ms(900); pide(0x12, struct.pack("<BHbbbb", 0, 0x3000, 0, 0, 0, 0)); r.ms(700); r.foto("2_lista"); debe(r.u32(R["open_now"]) == 1, "START y SELECT un segundo: la lista de apps")
print("RESULTADO:", caso, "FAIL " + "; ".join(mal) if mal else "PASS")
sys.exit(bool(mal))
