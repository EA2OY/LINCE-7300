# SPDX-License-Identifier: GPL-2.0-only
"""ARCHIVOS en la radio emulada, con una tarjeta inventada.
    base/venv/Scripts/python herramientas/probar_archivos.py 1..6 [carpeta_compilacion] [en]
1: portada, carpetas, orden, busqueda y menu. 2: copiar, mover, nombres repetidos y parar. 3: carpeta nueva, cambiar nombre, borrar.
4: fotos BMP, PNG y JPG. 6: sonido. 5: registro ADIF, tablas, textos y bytes; mandos."""
import io, math, random, struct, sys
from PIL import Image, ImageDraw
from radio_app import Radio
from emu_unicorn import run7300
a = [x for x in sys.argv[1:] if x != "en"]; PARTE, OUT, EN = int(a[0]), (a[1] if a[1:] else "work/out"), "en" in sys.argv
mal = []
rnd = random.Random(5)
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
def dibujo(w, h, t):
    im = Image.new("RGB", (w, h)); d = ImageDraw.Draw(im)
    for y in range(h):
        d.line((0, y, w, y), fill=(40 + 120 * y // h, 90 + 100 * y // h, 200 - 120 * y // h))
    d.ellipse((w * .62, h * .12, w * .82, h * .12 + w * .2), fill=(255, 220, 90))
    d.polygon([(0, h), (w * .3, h * .45), (w * .55, h * .8), (w * .75, h * .55), (w, h)], fill=(30, 90, 50))
    for i in range(8): d.rectangle((i * w // 8, 0, (i + 1) * w // 8, h // 12), fill=[(255, 255, 255), (255, 255, 0), (0, 255, 255), (0, 255, 0), (255, 0, 255), (255, 0, 0), (0, 0, 255), (0, 0, 0)][i])
    d.text((w * .1, h * .3), t, fill=(255, 255, 255)); return im
def guarda(im, f, **k): b = io.BytesIO(); im.save(b, f, **k); return b.getvalue()
def wav(s, hz=8000, bits=16, can=1):
    n = int(s * hz); m = b"".join(struct.pack("<h", int(12000 * math.sin(i * 440 * 6.2832 / hz) * (0.3 + 0.7 * abs(math.sin(i * 3.14 / hz))))) * can for i in range(n))
    return b"RIFF" + struct.pack("<I", 36 + len(m)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, can, hz, hz * can * 2, can * 2, bits) + b"data" + struct.pack("<I", len(m)) + m
def adif(n):
    s = "LINCE 7300\r\n<ADIF_VER:5>3.1.4 <EOH>\r\n"
    for i in range(n):
        c = rnd.choice(["DL", "F", "G", "I", "OH", "JA", "K", "LU"]) + str(rnd.randrange(10)) + "".join(rnd.choice("ABCDXYZ") for _ in range(3))
        s += f"<CALL:{len(c)}>{c} <QSO_DATE:8>202612{1 + i % 26:02d} <TIME_ON:6>{i % 24:02d}{i * 7 % 60:02d}00 <BAND:3>20m <FREQ:6>14.074 <MODE:3>FT8 <RST_SENT:3>-0{i % 9} <RST_RCVD:3>-1{i % 9} <GRIDSQUARE:4>JO{i % 90 + 10} <EOR>\r\n"
    return s.encode()
FOTO = dibujo(480, 272, "CAPTURA")
VARIOS = [("LEEME.TXT", b"; Notas\r\nUna linea corta.\r\n" + b"Esta es una linea larga que tiene que dar la vuelta porque no cabe en la pantalla de la radio, que es bastante estrecha. " * 3 + b"\r\nFIN\r\n"),
    ("IC-7300/Capture/CAP_0001.BMP", guarda(FOTO, "BMP")), ("IC-7300/Capture/CAP_0002.PNG", guarda(dibujo(480, 272, "PNG"), "PNG")), ("IC-7300/Capture/PALETA.BMP", guarda(FOTO.convert("P", palette=Image.ADAPTIVE), "BMP")),
    ("Fotos/VACACIONES.JPG", guarda(dibujo(1600, 1200, "JPG"), "JPEG", quality=85)), ("Fotos/GRIS.JPG", guarda(dibujo(640, 480, "GRIS").convert("L"), "JPEG")), ("Fotos/PROGRE.JPG", guarda(dibujo(320, 200, "P"), "JPEG", progressive=True)), ("Fotos/ALFA.PNG", guarda(dibujo(700, 300, "RGBA").convert("RGBA"), "PNG")), ("Fotos/ROTA.PNG", b"\x89PNG\r\n\x1a\n" + bytes(300)),
    ("IC-7300/Voice/20261224/20261224_101500.WAV", wav(4)), ("IC-7300/Voice/20261224/20261224_111500.WAV", wav(1.5, 22050, 16, 2)),
    ("IC-7300/FT8/LOG.ADI", adif(300)), ("IC-7300/ANTENA/M1.CSV", b"ANTENA;1;14000000;14350000\r\nHz;R;X;ROE\r\n" + b"".join(f"{14000000 + i * 8000};50;0;{1.1 + abs(i - 22) * .06:.2f}\r\n".encode() for i in range(44))),
    ("Tablas/DATOS.CSV", "Indicativo;Nombre;Nota\r\n".encode() + b"".join(f"EA{i}ABC;Persona {i};una nota algo larga del numero {i} para que haya que mover\r\n".encode() for i in range(60))),
    ("RARO.XYZ", bytes(range(256)) * 20)]
VARIOS += [(f"Muchos/archivo_{i:03d}.txt", b"hola %d\r\n" % i) for i in range(1, 41)] + [("Muchos/dentro/uno.txt", b"1"), ("Muchos/dentro/dos.txt", b"22"), ("GRANDE.DAT", bytes(rnd.randrange(256) for _ in range(4096)) * 100)]
def monta():
    global r
    r = Radio("ARCHIVOS.ICM", "clip_corta", f"archivos_{PARTE}" + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", b"lang=en\r\n" if EN else b"lang=es\r\n"), *VARIOS]); r.espera("archivos.listo", 8000); r.ms(900)
def V(n): return r.var(n)
def nombres():                                           # lo que hay en la lista, en su orden
    ne = V("ne"); o = struct.unpack(f"<{ne}H", bytes(r.m.uc.mem_read(V("ord"), 2 * ne))); e = V("ent"); s = V("pool"); L = []
    for i in o:
        k = r.u32(e + 16 * i + 8); b = bytes(r.m.uc.mem_read(s + k, 240)); L.append(b[:b.index(0)].decode("utf-8"))
    return L
def ruta(): b = r.mem("ruta", 240); return b[:b.index(0)].decode()
def fila(n):                                             # toca esa fila, moviendo la lista si hace falta
    return donde(n, lambda x, y: r.toca(x, y, 90, 700))
def donde(n, f, x=200):
    i = nombres().index(n) if isinstance(n, str) else n
    for _ in range(40):
        y = 34 + i * 40 - V("li") // 16 + 20
        if 50 < y < 252: f(x, y); return
        r.arrastra(240, 200 if y > 200 else 80, 240, 90 if y > 200 else 190); r.ms(900)
    debe(0, f"llegar a la fila {n}")
def atras(): r.toca(20, 15, 90, 700)
def espera_trabajo(t=30000):
    n = 0
    while V("j_est") and V("j_est") != 2 and n < t: r.ms(100); n += 100
    r.ms(400)
def existe(p):
    r.ms(900)                                            # la radio tarda un poco en dejarlo escrito
    try: return r.fs().read_file(p)
    except Exception: return None
def escribe(t):                                          # con el teclado de la pantalla
    F = ["1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm_. "]
    for c in t:
        for f, l in enumerate(F):
            if c.lower() in l and c != " ": r.toca(4 + 47 * l.index(c.lower()) + 22, 60 + 42 * f + 19, 60, 90)
        if c == " ": r.toca(230, 250, 60, 90)
def tarjeta(): r.toca(200, 70, 90, 1200)
monta()
if PARTE == 1:
    r.foto("01_inicio"); debe(V("kb_total") > 1000000 and 0 < V("kb_libre") < V("kb_total"), f"sitio: {V('kb_libre')} de {V('kb_total')} KB")
    tarjeta(); r.foto("02_raiz"); L = nombres(); debe(ruta() == "S:" and L[:4] == ["Fotos", "IC-7300", "Muchos", "Tablas"] and "LEEME.TXT" in L, f"la raiz: {L}")
    fila("Muchos"); debe(ruta() == "S:\\Muchos" and V("ne") == 41, f"dentro de una carpeta ({V('ne')})"); r.foto("03_muchos"); L = nombres(); debe(L[0] == "dentro" and L[1] == "archivo_001.txt" and L[40] == "archivo_040.txt", "carpetas primero y en orden")
    r.arrastra(240, 220, 240, 60); r.ms(700); debe(V("li") > 1600, "se arrastra y sigue sola"); r.foto("04_movida")
    r.toca(418, 15, 90, 500); r.foto("05_orden"); r.toca(380, 32 + 4 + 34 * 4 + 15, 90, 700); debe(nombres()[1] == "archivo_040.txt", "al reves"); r.toca(418, 15, 90, 500); r.toca(380, 32 + 4 + 34 * 4 + 15, 90, 700)
    atras(); debe(ruta() == "S:", "la flecha sube"); r.toca(460, 15, 90, 500); r.foto("06_menu"); r.toca(380, 32 + 4 + 34 * 2 + 15, 90, 700); r.foto("07_cuadricula"); debe(V("cuadros") == 1, "en cuadricula"); atras(); debe(V("pag") == 0, "de la raiz a la portada")
    debe(sum(1 for k in range(256) if r.mem("rgb_de", 1024)[4 * k:4 * k + 3] != b"\0\0\0") < 256, f"colores: {sum(1 for k in range(256) if r.mem('rgb_de', 1024)[4 * k:4 * k + 3] != bytes(3))}")
    r.toca(60, 150, 90, 2500); r.ms(9000); r.foto("08_imagenes"); debe(V("ne") == 8, f"imagenes de toda la tarjeta: {V('ne')}"); atras()
    r.toca(290, 150, 90, 2500); r.foto("09_registros"); debe(any("LOG.ADI" in x for x in nombres()), "registros"); atras()
    r.toca(460, 15, 90, 500); r.toca(380, 32 + 4 + 15, 90, 700); r.foto("10_teclado"); escribe("archivo_01"); r.foto("11_escrito"); r.toca(430, 250, 90, 2500); r.foto("12_encontrados"); debe(V("ne") == 10, f"busqueda: {V('ne')}")
    atras(); atras(); r.toca(460, 15, 90, 500); r.toca(380, 32 + 4 + 34 + 15, 90, 700); debe(V("idioma") == (0 if EN else 1), "cambia de idioma"); r.foto("13_idioma"); r.ms(1500); debe(b"lang=" + (b"es" if EN else b"en") in (existe("IC-7300/LINCE.SET") or b""), "y se guarda")
    r.toca(460, 15, 90, 500); r.toca(380, 32 + 4 + 34 * 2 + 15, 90, 700); r.foto("14_ayuda"); r.toca(100, 60, 90, 600); r.foto("15_tema"); r.tecla(14, 4); r.tecla(14, 4); r.tecla(14, 4); r.ms(500); debe(V("m_on") == 0, "EXIT en la portada cierra la app")
if PARTE == 2:
    tarjeta(); fila("Muchos")
    donde("dentro", lambda x, y: r.toca(x, y, 800, 500)); debe(V("nsel") == 1, "mantener elige"); fila("archivo_001.txt"); fila("archivo_002.txt"); debe(V("nsel") == 3, "y tocar anade"); r.foto("01_elegidos")
    r.toca(200, 15, 90, 600); debe(V("clip_n") == 3 and not V("sel_on"), "copiar"); r.foto("02_pegar"); atras(); fila("Tablas"); r.toca(410, 252, 90, 300); espera_trabajo(); r.foto("03_pegado")
    debe(existe("Tablas/dentro/dos.txt") == b"22" and existe("Tablas/dentro/uno.txt") == b"1" and existe("Tablas/archivo_002.txt") == b"hola 2\r\n" and existe("Muchos/archivo_002.txt"), "copiado, con la carpeta y lo de dentro")
    r.toca(410, 252, 90, 300); espera_trabajo(); r.foto("04_repetido"); debe(V("j_est") == 2, "pregunta por los repetidos"); r.toca(240, 0, 10, 100)
    n0 = V("ne"); r.toca(240, 175, 90, 300); espera_trabajo(); debe(V("ne") == n0 + 3 and "archivo_001 (2).txt" in nombres() and existe("Tablas/dentro (2)/uno.txt") == b"1", f"guardar los dos {nombres()}"); r.foto("05_los_dos")
    r.toca(410, 252, 90, 300); espera_trabajo(); r.toca(110, 175, 90, 300); espera_trabajo(); debe(V("ne") == n0 + 3, "dejar: no toca nada")
    r.toca(290, 252, 90, 500); debe(V("clip_n") == 0, "cancelar")
    donde("archivo_001 (2).txt", lambda x, y: r.toca(x, y, 800, 500)); r.toca(280, 15, 90, 600); atras(); fila("Fotos"); r.toca(410, 252, 90, 300); espera_trabajo(); debe(existe("Fotos/archivo_001 (2).txt") == b"hola 1\r\n" and existe("Tablas/archivo_001 (2).txt") is None and V("clip_n") == 0, "mover"); r.foto("06_movido")
    atras(); donde("Muchos", lambda x, y: r.toca(x, y, 800, 500)); r.toca(200, 15, 90, 600); fila("Muchos"); r.toca(410, 252, 90, 300); espera_trabajo(); r.foto("07_en_si"); debe(V("j_est") == 0 and V("en") == 2, "una carpeta dentro de si misma: no"); r.toca(240, 170, 90, 400); r.toca(290, 252, 90, 500); atras()
    donde("GRANDE.DAT", lambda x, y: r.toca(x, y, 800, 500)); r.toca(200, 15, 90, 600); fila("Fotos"); r.toca(410, 252, 60, 0); r.ms(60); r.foto("08_copiando"); espera_trabajo(); debe(existe("Fotos/GRANDE.DAT") == dict(VARIOS)["GRANDE.DAT"], "un archivo grande, igual al original"); debe(not any("COPIA" in n.upper() for n, _, _ in r.fs().listdir("Fotos")), "sin restos")
if PARTE == 3:
    tarjeta(); r.toca(460, 15, 90, 500); r.toca(380, 32 + 4 + 34 + 15, 90, 700); escribe("Mis cosas"); r.foto("01_teclado"); r.toca(430, 250, 90, 1200); r.foto("02_hecha"); debe("Mis cosas" in nombres(), "carpeta nueva")
    r.toca(460, 15, 90, 500); r.toca(380, 32 + 4 + 34 + 15, 90, 700); escribe("Mis cosas"); r.toca(430, 250, 90, 900); r.foto("03_repetida"); debe(sum(x == "Mis cosas" for x in nombres()) == 1, "la misma, no")
    def fila_menu(n, i, tot):                            # los tres puntos
        donde(n, lambda x, y: r.toca(454, y, 90, 500)); r.foto("04_puntos"); r.toca(400, r.u32((r.M["me"] + r.u32(r.R["ic__mod_delta"])) + 8) + 4 + (28 if tot > 7 else 34) * i + 12, 90, 700)
    fila_menu("Mis cosas", 4, 7); r.foto("05_nombre")
    for _ in range(9): r.toca(450, 205, 60, 120)
    r.foto("05_vacio"); q = r.u8(int.from_bytes(r.mem("te", 8)[4:], "little")); debe(q == 0, f"borrar letras: {q}")
    escribe("Otras"); r.toca(430, 250, 90, 1200); debe("Otras" in nombres() and "Mis cosas" not in nombres(), "cambiar el nombre")
    fila_menu("LEEME.TXT", 5, 8); r.foto("06_detalles"); debe(V("en") == 2, "detalles"); r.tecla(14, 4)
    fila_menu("Muchos", 6, 7); r.foto("07_borrar"); r.toca(150, 180, 90, 600); debe(existe("Muchos/archivo_001.txt") is not None, "cancelar no borra")
    fila_menu("Muchos", 6, 7); r.toca(340, 180, 90, 300); espera_trabajo(); r.foto("08_borrada"); debe("Muchos" not in nombres() and not any(n == "Muchos" for n, _, _ in r.fs().listdir("")), "borrada, con todo lo de dentro")
    fila_menu("IC-7300", 6, 7); r.foto("09_ojo"); r.tecla(14, 4); debe(existe("IC-7300/MODS/ARCHIVOS.ICM") is not None, "la de la radio avisa, y EXIT no borra")
if PARTE == 4:
    r.toca(60, 150, 90, 2500); r.ms(9000); r.foto("01_rejilla"); L = nombres()
    for n in ("CAP_0001.BMP", "CAP_0002.PNG", "PALETA.BMP", "VACACIONES.JPG", "GRIS.JPG", "ALFA.PNG", "PROGRE.JPG", "ROTA.PNG"):
        i = next(k for k, x in enumerate(L) if x.endswith(n)); r.toca(60 + 118 * (i % 4), 34 + 92 * (i // 4) + 40, 90, 300)
        for _ in range(200):
            r.ms(100)
            if V("v_que") == 1 and "archivos.visor=1" in r.log()[-60:]: break
        r.ms(600); r.foto("02_" + n[:4] + n[-3:]); debe(V("v_que") == 1 and V("i_mal") == (2 if n[0:2] in ("PR", "RO") else 0), f"{n}: {V('i_mal')} {V('iw')}x{V('ih')} de {V('iw0')}x{V('ih0')}")
        if n[:3] == "VAC": r.toca(240, 252, 90, 700); r.foto("03_ampliada"); r.arrastra(300, 200, 100, 80); r.ms(400); r.foto("04_movida")
        r.tecla(14, 4); r.ms(900); debe(V("v_que") == 0, "EXIT vuelve")
    r.foto("05_vuelta")
if PARTE == 6:
    r.toca(180, 150, 90, 2500); r.foto("06_sonidos"); debe(V("ne") >= 2, "sonidos")
    fila(next(i for i, x in enumerate(nombres()) if x.endswith("101500.WAV"))); r.ms(3000); r.foto("07_onda"); debe(V("v_que") == 2 and V("onda_n") == 440 and V("s_dur") == 32000, f"abre el sonido ({V('s_dur')})")
    r.toca(240, 222, 90, 300)
    for _ in range(60):
        if V("ar") > 6000: break
        r.ms(100)
    r.foto("08_sonando"); debe(V("s_on") == 1 and V("ar") > 2000 and V("pico") > 9000, f"suena: {V('ar')} muestras, pico {V('pico')}"); r.toca(240, 222, 90, 400); debe(V("s_on") == 0, "pausa"); r.toca(350, 100, 90, 500); debe(abs(V("s_base") - 24000) < 600, f"tocar la onda va alli ({V('s_base')})")
    r.toca(240, 222, 90, 300); a1 = r.log().count("archivos.visor"); r.ms(3500); r.foto("09_final"); debe(V("s_on") == 0 or r.log().count("archivos.visor") > a1, "al acabar, la siguiente o para"); r.tecla(14, 4); r.ms(600); debe(V("son_on") == 0, "al salir, calla")
if PARTE == 5:
    r.toca(290, 150, 90, 2500); fila(next(i for i, x in enumerate(nombres()) if x.endswith("LOG.ADI"))); r.ms(800); r.foto("01_log"); debe(V("v_que") == 3 and V("nq") == 300, f"contactos: {V('nq')}")
    r.arrastra(240, 230, 240, 70); r.ms(900); r.foto("02_log_abajo"); r.toca(150, 120, 90, 700); r.foto("03_contacto"); debe(V("q_ve") > 0, "un contacto"); r.tecla(14, 4); debe(V("q_ve") == 0 and V("v_que") == 3, "vuelve al registro")
    r.toca(424, 15, 90, 600); escribe("dl"); r.toca(430, 250, 90, 700); r.foto("04_busca"); debe(0 < V("nq_v") < 200, f"busca DL: {V('nq_v')}"); r.tecla(14, 4); r.tecla(14, 4); debe(V("v_que") == 0, "sale"); atras()
    r.toca(60, 228, 90, 2500); r.foto("05_tablas"); fila(next(i for i, x in enumerate(nombres()) if x.endswith("M1.CSV"))); r.ms(600); r.foto("06_roe"); debe(V("v_que") == 7 and V("rn") == 44, f"medida de ANTENA: {V('rn')}"); r.toca(424, 15, 90, 600); r.foto("07_roe_tabla"); r.tecla(14, 4)
    fila(next(i for i, x in enumerate(nombres()) if x.endswith("DATOS.CSV"))); r.ms(600); r.arrastra(400, 150, 200, 150); r.foto("08_tabla"); debe(V("nc") == 3 and V("nf") == 61, "tabla"); r.tecla(14, 4); atras()
    tarjeta(); fila("LEEME.TXT"); r.ms(500); r.foto("09_texto"); debe(V("v_que") == 5 and V("nl") > 6, f"texto con vueltas: {V('nl')} lineas"); r.toca(450, 15, 90, 500); r.toca(400, 32 + 4 + 15, 90, 600); r.foto("10_grande"); r.tecla(14, 4)
    fila("RARO.XYZ"); r.ms(500); r.foto("11_bytes"); debe(V("v_que") == 6, "lo raro, en bytes"); r.tecla(14, 4)
    for _ in range(4): run7300.front_set(r.m, {29: (r.m.bus.front.table[29] + 1) & 255}); r.ms(250)
    r.foto("12_foco"); debe(V("foco", ) < 100, f"MULTI mueve el marco: {V('foco')}")
debe(r.var("voz_estado") == 0 if "voz_estado" in r.M else True, "no transmite")
print("RESULTADO: ARCHIVOS", PARTE, "FAIL " + str(mal) if mal else "PASS")
