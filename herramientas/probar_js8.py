# SPDX-License-Identifier: GPL-3.0-only
"""La app JS8 en la IC-7300 emulada.
    base/venv/Scripts/python herramientas/probar_js8.py oir|tx|rapido|repite|menu|sin_dic [carpeta_compilacion] [en]
PCBIN: carpeta con js8.exe (tests/compilar_js8.sh)"""
import os, subprocess, sys
from pathlib import Path
from radio_app import Radio, np
import unicorn
from unicorn.arm_const import UC_ARM_REG_R0
a = [x for x in sys.argv[2:] if x != "en"]; caso, out, EN = sys.argv[1], (a[0] if a else "work/out"), "en" in sys.argv[2:]
EXE = str(Path(os.environ["PCBIN"]) / "js8.exe"); RAIZ = Path(__file__).resolve().parents[1]; mal = []
MODO = 1 if caso in ("rapido", "repite") else 0; NSPS, TURNO, ESP = ((1280, 15, 500), (800, 10, 200))[MODO]


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def corre(*x, entra=""): return subprocess.run([EXE, *map(str, x)], input=entra.encode(), capture_output=True, check=True, cwd=RAIZ).stdout.decode("latin1").replace("\r", "").split("\n")[:-1]
def tramas(de, loc, txt): return corre("cod", MODO, de, loc, entra=txt + "\n")[0].split(",")


def onda(tr, hz, snr, dt):                                               # un turno a 12 kHz
    to = np.array([int(c) for c in corre("tonos", MODO, entra=tr + "\n")[0]]); n = NSPS * 3 // 2
    x = np.sin(2 * np.pi * np.cumsum(hz + np.repeat(to, n) * 8000 / NSPS) / 12000); y = np.zeros(TURNO * 12000); i = int((ESP + dt) * 12); y[i:i + len(x)] = x[:len(y) - i]
    return y * np.sqrt(2 * 10 ** (snr / 10) * 2500 / 6000)


def escribe(s):
    F = ("1234567890", "QWERTYUIOP", "ASDFGHJKL/", "ZXCVBNM.-?")
    for c in s:
        if c == " ": r.toca(70, 215, 80, 100); continue
        f = next(i for i, l in enumerate(F) if c in l); r.toca(26 + 47 * F[f].index(c), 67 + 37 * f, 80, 100)


def turnos(lista):
    """lista: por estacion (de, locator, texto, hz, snr, retraso ms); empieza en el turno siguiente. Devuelve cuantos turnos"""
    T = [(tramas(d, l, t), hz, s, dt) for d, l, t, hz, s, dt in lista]; n = max(len(t[0]) for t in T); y = np.random.default_rng(4).normal(size=(n * TURNO + 3) * 12000)
    for tr, hz, s, dt in T:
        for i, x in enumerate(tr): y[i * TURNO * 12000:][:TURNO * 12000] += onda(x, hz, s, dt)
    if (r.var("proximo") - r.var("wr")) & 0xFFFFFFFF > 0x7FFFFFFF or (r.var("proximo") - r.var("wr")) // 8 < 1200: r.ms(1500)
    r.suena(y, 0.03, (r.var("proximo") - r.var("wr")) // 8); return n


def hasta(f, limite, paso=250):
    n = 0
    while not f() and n < limite: r.ms(paso); n += paso
    return f()


arch = [("IC-7300/JS8.SET", b"mode=" + (b"FAST" if MODO else b"NORMAL") + b"\r\n")]
if caso != "sin_dic": arch.append(("IC-7300/JS8.BIN", (RAIZ / "mods/js8/JS8.BIN").read_bytes()))
if caso != "menu": arch.append(("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=EA2OY\r\nmygrid=IN91\r\n"))
r = Radio("JS8.ICM", "js_tramas", f"js8_{caso}{'_en' if EN else ''}", out, arch, idioma=caso != "menu")
r.pon_hora(5, 11, 50 if not MODO else 55); r.espera("js8.ready", 20000); r.ms(1200)
debe(r.var("js_mem_ok") == 1 and r.var("js_dic") == (caso != "sin_dic"), "memoria y diccionario")
leer = lambda: (r.lista(), r.toca(200, 50), r.ms(2500), r.fs().read_file("IC-7300/JS8.TXT").decode("latin1"))[-1]
if caso != "menu":
    r.foto("1_abierta"); debe(hasta(lambda: r.var("hay_hora"), 20000), "coge el turno del reloj")
if caso == "oir":
    L = [("EA1ABC", "IN73", "EA2OY SNR -12", 700, -8, 700), ("G4XYZ", "IO91", "EA2OY MSG HELLO FROM LONDON ANTENNA IS A DIPOLE", 1200, -5, 650), ("K1ABC", "FN42", "CQ CQ CQ FN42", 1800, -15, 720), ("F/EA3DE/P", "JN02", "EA5GHI BUENOS DIAS", 2200, -3, 690),
         ("DL1AAA", "JO31", "HB JO31", 560, -10, 710)]
    n = turnos(L); r.paso("turnos:", n); k = sum(len(tramas(d, l, t)) for d, l, t, *_ in L); hasta(lambda: r.var("js_tramas") >= k - 1, n * TURNO * 1000 + 8000); r.foto("2_oyendo"); hasta(lambda: r.var("js_tramas") >= k, 22000); r.ms(1200); r.foto("3_leido")
    debe(r.var("js_tramas") == k, f"{r.var('js_tramas')} tramas de {k}"); r.paso("ms de descifrado en el emulador:", [int(l.split("=")[1], 16) for l in r.log().split() if "turno_ms" in l])
    r.toca(200, 200); r.ms(900); r.foto("4_contesta"); debe(r.var("tec_abierto") == 1, "tocar un mensaje abre el teclado"); r.toca(40, 250); r.ms(600)
    turnos([(d, l, t.split(" MSG")[0], *z) for d, l, t, *z in L]); hasta(lambda: r.var("ajuste"), 2 * TURNO * 1000 + 8000); r.ms(500); r.paso("ajuste de hora:", r.var("ajuste", True), "ms"); debe(600 <= r.var("ajuste", True) <= 800, "los turnos se ajustan a lo que se oye"); r.foto("5_final"); r.toca(362, 258); r.ms(600); r.foto("6_arriba")
    s = leer(); print(s)
    for t in ("-08 dB", "EA1ABC: EA2OY SNR -12", "G4XYZ: EA2OY MSG HELLO FROM LONDON ANTENNA IS A DIPOLE\r\n", "K1ABC: @ALLCALL CQ CQ CQ FN42", "F/EA3DE/P: EA5GHI  BUENOS DIAS", "DL1AAA: @HB HEARTBEAT JO31"): debe(t.replace("  ", " ") in s.replace("  ", " "), t)
    debe(r.var("js_lost") == 0, "ningun turno perdido")
elif caso in ("tx", "rapido", "sin_dic"):
    tx, ini = {}, {}
    def oye(uc, a_, n, u):
        if r.var("voz_estado") != 3: return
        b, k = bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R0), 12)), len(ini) if any(v is None for v in ini.values()) else r.var("tx_i"); k = r.var("tx_i"); tx.setdefault(k, []).append(b)
        if k not in ini and any(b): ini[k] = (r.var("wr") - r.var("tx_ini"))
    if caso == "tx":
        turnos([("EA1ABC", "IN73", "CQ CQ CQ IN73", 1000, -5, 0)]); hasta(lambda: r.var("js_tramas"), 2 * TURNO * 1000 + 6000); r.ms(1000); r.foto("2_cq"); r.toca(200, 165); r.ms(900); r.foto("3_teclado"); debe(r.var("tec_abierto") == 1, "toca el CQ")
        r.toca(125, 250); r.ms(900); r.foto("3b_textos"); r.toca(400, 50); r.ms(900); escribe("BUENAS TARDES DESDE ZARAGOZA"); quiere = "EA2OY: EA1ABC SNR -05 BUENAS TARDES DESDE ZARAGOZA"
    elif caso == "rapido": r.toca(310, 258); r.ms(900); r.toca(125, 250); r.ms(900); r.toca(80, 50); r.ms(900); quiere = "EA2OY: @ALLCALL CQ CQ CQ IN91 "
    else: debe(r.var("js_dic") == 0, "sin diccionario"); r.foto("2_aviso"); r.toca(310, 258); r.ms(900); escribe("HOLA"); r.toca(430, 250); r.ms(1500); debe(r.var("tx_no") == 2 and not r.var("tx_n"), "lo que no puede escribir, lo dice"); r.foto("3_no"); r.toca(310, 258); r.ms(900); escribe("EA1ABC EN 40"); quiere = "EA2OY: EA1ABC EN 40"
    r.m.uc.hook_add(unicorn.UC_HOOK_CODE, oye, begin=0x2005FA30, end=0x2005FA30)
    r.foto("4_escrito"); r.toca(430, 250); debe(hasta(lambda: r.var("tx_n"), 20000, 100), "prepara las tramas"); n = r.var("tx_n"); r.ms(500); r.foto("5_espera")
    for i in range(n): debe(hasta(lambda: r.var("tx_i") == i + 1 and r.var("voz_estado") == 3, (TURNO + 40) * 1000), f"emite la trama {i + 1} de {n}"); r.ms(3000); r.foto(f"6_tx{i + 1}"); hasta(lambda: r.var("voz_estado") != 3, 20000)
    r.ms(1500); r.foto("7_fin"); debe(r.var("tx_n") == 0 and r.var("voz_fin", True) == 3, "acaba sola"); fs = []; debe(all(0 <= v < 400 for v in ini.values()), f"cada trama empieza en su sitio: {ini} muestras tarde")
    for k, v in sorted(tx.items()):
        x = np.frombuffer(b"".join(v), "<i2").astype(float); i = int(np.argmax(x != 0)); x = x[i:]; y = np.random.default_rng(k).normal(size=(TURNO + 6) * 8000) * 200; at = 24000 + ESP * 8; y[at:at + len(x)] += x; f = r.dest / f"t{k}.s16"; y.clip(-32768, 32767).astype("<i2").tofile(f); fs.append(f)
        debe(abs(np.count_nonzero(x) - 79 * NSPS) < 2500, f"trama {k}: {len(x) / 8000:.2f} s")
    o = [l.split("|", 1)[1] for l in corre("rxp", MODO, *fs) if l[0] != "#"]; [f.unlink() for f in fs]; t = "".join(o); quiere = quiere.replace("-05", t.split("SNR ")[1][:3]) if "SNR " in t and "SNR -05" in quiere else quiere      # el que haya medido
    debe(" ".join(t.split()) == " ".join(quiere.split()), f"lo emitido se lee: {t!r}")
    if caso == "sin_dic":
        r.toca(310, 258); r.ms(900); escribe("EA1ABC"); r.toca(430, 250); hasta(lambda: r.var("tx_n"), 20000, 100); r.ms(300); r.toca(310, 258); r.ms(1500); debe(r.var("tx_n") == 0 and r.var("voz_estado") != 3, "PARA antes de empezar"); r.foto("8_parada")
    s = leer(); print(s); debe(" TX  " in s, "queda apuntado")
elif caso == "oidas":                                                     # la lista, una orden con un toque, el buzon y la contestacion automatica
    def emitido():
        debe(hasta(lambda: r.var("tx_n"), 100000, 100), "prepara la trama"); s = r.mem("tx_sale", 60).split(b"\0")[0].decode(); hasta(lambda: not r.var("tx_n"), 60000, 200); r.ms(500); return s
    r.toca(445, 258); r.ms(900); r.foto("2_menu"); r.toca(350, 180); r.ms(900); r.foto("3_vacia"); debe(r.var("men_pag") == 11, "pagina de oidas"); r.toca(330, 245); r.ms(900); r.foto("4_auto"); debe(r.var("oid_auto") == 1, "AUTO encendido"); r.toca(40, 245); r.ms(900); r.foto("4b_barra")
    turnos([("EA1ABC", "IN73", "EA2OY SNR?", 700, -5, 0), ("DL1AAA", "JO31", "HB JO31", 560, -8, 0)]); s = emitido(); debe(s.startswith("EA1ABC SNR "), f"contesta solo a SNR?: {s}"); r.foto("5_contestado")
    turnos([("G4XYZ", "IO91", "EA2OY MSG NOS VEMOS EL SABADO EN 40 METROS", 1200, -3, 0), ("F5XYZ", "JN02", "@ALLCALL SNR?", 1900, -3, 0)]); hasta(lambda: r.var("oid_nuevos"), 100000); s = emitido(); debe(s == "G4XYZ ACK", f"da el recibido y no contesta a los grupos: {s}"); r.foto("6_barra")
    turnos([("EA1ABC", "IN73", "EA2OY HEARING?", 700, -5, 0)]); s = emitido(); debe(s.startswith("EA1ABC HEARING ") and "G4XYZ" in s and "DL1AAA" in s, f"a quien oye: {s}")
    r.toca(445, 258); r.ms(900); r.toca(350, 180); r.ms(900); r.foto("7_oidas"); debe(r.var("oid_n") == 4, "cuatro oidas"); r.toca(200, 245); r.ms(900); r.foto("8_buzon"); r.toca(200, 40); r.ms(900); r.foto("9_mensaje"); debe(r.var("oid_nuevos") == 0, "leido"); r.toca(60, 245); r.ms(700); r.toca(60, 245); r.ms(700)
    r.toca(330, 245); r.ms(700); debe(r.var("oid_auto") == 0, "AUTO apagado"); r.toca(200, 40 + 27); r.ms(900); r.foto("10_ordenes"); debe(r.var("men_pag") == 12, "ordenes"); r.toca(240, 50); s = emitido(); debe(s.endswith(" GRID?"), f"orden con un toque: {s}")
    n = r.log().count("voz.emite"); turnos([("EA1ABC", "IN73", "EA2OY SNR?", 700, -5, 0)]); r.ms(2 * TURNO * 1000); debe(r.log().count("voz.emite") == n, "apagado no contesta")
    r.toca(445, 258); r.ms(900); r.toca(350, 180); r.ms(900); r.toca(200, 40); r.ms(900); r.toca(240, 190); r.ms(900); r.foto("11_a_su_buzon"); debe(b" MSG " in r.mem("tx_edit", 40) and r.var("tec_abierto") == 1, "MENSAJE deja escrito a quien va"); r.toca(40, 250); r.ms(700)
    s = r.fs().read_file("IC-7300/JS8BUZON.TXT").decode("latin1"); r.paso(repr(s)); debe(s.count("\r\n") == 1 and s.rstrip().endswith("G4XYZ NOS VEMOS EL SABADO EN 40 METROS"), "guardado en la SD")
elif caso == "repite":                                                    # CQ repetido, dos veces; y otra vez, parado a mano en la espera
    def pon(n):
        r.toca(310, 258); r.ms(900); r.toca(342, 250); r.ms(900); debe(r.var("men_pag") == 10, "pagina de CQ repetido")
        for _ in range(n): r.toca(330, 178); r.ms(300)
    pon(8); r.toca(330, 125); r.ms(500); r.foto("2_cq"); debe(r.var("rep_veces") == 2 and r.var("rep_pausa") == 5, "dos veces, 5 s"); r.toca(400, 248)
    debe(hasta(lambda: r.var("tx_n"), 30000, 100), "prepara"); n = r.var("tx_n"); debe(hasta(lambda: not r.var("tx_n"), 60000, 200), "primera"); r.ms(1500); r.foto("3_espera"); debe(r.var("rep_on") == 1, "espera")
    debe(hasta(lambda: not r.var("rep_on"), 90000, 200), "acaba sola"); r.ms(500); r.foto("4_fin"); debe(r.log().count("voz.emite") == 2 * n and r.var("rep_van") == 2, f"dos llamadas de {n} tramas")
    pon(0); r.toca(400, 248); hasta(lambda: r.var("tx_n"), 30000, 100); hasta(lambda: not r.var("tx_n"), 60000, 200); r.ms(1000); r.toca(310, 258); r.ms(12000); debe(not r.var("rep_on") and not r.var("tx_n") and r.log().count("voz.emite") == 3 * n, "PARA en la espera: no sale mas")
else:
    pag = lambda: r.var("men_pag")
    r.foto("1_idioma"); debe(pag() == 5, "la primera vez pregunta el idioma"); r.toca(350 if EN else 120, 120); r.ms(1200); r.foto("2_app"); debe(pag() == 0 and r.var("idioma") == EN, "idioma")
    r.toca(310, 258); r.ms(900); r.foto("3_indicativo"); debe(pag() == 6, "sin indicativo no se transmite: lo pide")
    for _ in range(8): r.toca(400, 215, 80, 100)
    escribe("EA2OY"); r.toca(430, 250); r.ms(900); r.foto("4_locator"); debe(pag() == 7, "y el locator"); escribe("IN91"); r.toca(430, 250); r.ms(900); r.foto("5_teclado"); debe(pag() == 0 and r.var("tec_abierto") == 1, "sigue con el teclado"); r.toca(40, 250); r.ms(700)
    menu = lambda: (r.toca(445, 258), r.ms(900)); menu(); r.foto("6_menu"); r.toca(100, 120); r.ms(900); r.foto("7_ayuda"); r.toca(60, 248); r.ms(700)
    r.toca(100, 60); r.ms(900); r.foto("8_bandas"); r.toca(400, 50); r.ms(1500); r.foto("9_en_40m"); debe("menu.banda=00000000" in r.log() and pag() == 0, "la radio acepta la banda")
    r.toca(60, 258); r.ms(900); r.foto("10_modos"); r.toca(400, 45); r.ms(1500); debe(r.var("js_modo") == 2, "turbo"); r.foto("11_turbo"); debe(b"mode=TURBO" in r.fs().read_file("IC-7300/JS8.SET"), "recuerda la velocidad")
    debe(hasta(lambda: r.var("turno_seq") > 2, 40000), "turnos de 6 s"); menu(); r.toca(400, 248); r.ms(1500); r.foto("12_cerrada"); debe(r.var("js_on") == 0, "CERRAR APP la cierra")
r.paso(" ".join(l for l in r.log().split() if "js8" in l or "voz" in l)[-700:])
print("RESULTADO: js8", caso, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
