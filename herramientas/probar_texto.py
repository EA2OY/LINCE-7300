# SPDX-License-Identifier: GPL-2.0-only
"""La app de texto en la IC-7300 emulada: idioma, menu, bandas, y RTTY / PSK31 de ida y vuelta.
    base/venv/Scripts/python herramientas/probar_texto.py menu|rtty|psk31|cw|oir_cw|contacto|varias|centrar|rsid [carpeta_compilacion] [en]
PCBIN: carpeta con teletipo.exe (tests/test_teletipo.c); rsid: ademas rsid.exe (tests/test_rsid.c), emisor.exe y olivia_rx.exe"""
import os, subprocess, sys
from pathlib import Path
from radio_app import Radio, np
import unicorn
from unicorn.arm_const import UC_ARM_REG_R0
a = [x for x in sys.argv[2:] if x != "en"]; caso, out, EN = sys.argv[1], (a[0] if a else "work/out"), "en" in sys.argv[2:]
PC = Path(os.environ["PCBIN"]); mal = []


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def escribe(s):
    F = ("1234567890", "QWERTYUIOP", "ASDFGHJKL/", "ZXCVBNM.-?")
    for c in s:
        if c == " ": r.toca(70, 215, 80, 100); continue
        f = next(i for i, l in enumerate(F) if c in l); r.toca(26 + 47 * F[f].index(c), 67 + 37 * f, 80, 100)


L = b"en" if EN else b"es"
arch = [] if caso == "menu" else [("IC-7300/LINCE.SET", b"lang=" + L + b"\r\nmycall=EA2OY\r\nmygrid=IN91\r\n")]
arch.append(("IC-7300/TEXTO.SET", b"mode=" + {"rtty": b"RTTY", "contacto": b"RTTY", "varias": b"PSK31", "psk31": b"PSK31"}.get(caso, b"CW") + b"\r\n"))
r = Radio("TEXTO.ICM", "tx_saved", f"texto_{caso}{'_en' if EN else ''}", out, arch, idioma=caso != "menu")
r.pon_hora(5, 11, 30); r.espera("texto.ready", 8000); r.ms(1200)
if caso == "menu":
    r.foto("1_idioma"); debe(r.var("men_pag") == 5, "la primera vez pregunta el idioma")
    r.toca(350 if EN else 120, 120); r.ms(800); debe(r.var("men_pag") == 0 and r.var("idioma") == EN, "idioma elegido"); r.foto("2_cw")
    r.toca(450, 258); r.ms(700); r.foto("3_menu"); r.toca(100, 180, 120, 800); r.foto("3b_idioma"); r.toca(60, 245, 120, 800)
    r.toca(350, 60); r.ms(700); r.foto("4_indicativo"); debe(r.var("men_pag") == 6, "pide el indicativo")
    for _ in range(8): r.toca(400, 215, 80, 100)
    escribe("EA2OY"); r.toca(430, 250); r.ms(900); debe(r.var("men_pag") == 0, "indicativo aceptado")
    r.toca(450, 258); r.ms(700); r.toca(100, 120); r.ms(700); r.foto("5_ayuda"); r.toca(60, 245); r.ms(500); r.toca(60, 245); r.ms(500)
    r.toca(60, 258); r.ms(900); r.foto("6_modos"); r.toca(400, 45); r.ms(900); debe(r.var("tx_mode") == 2, "PSK31"); r.foto("7_psk31")
    r.toca(450, 258); r.ms(700); r.toca(100, 60); r.ms(800); r.foto("8_bandas"); r.toca(240, 98); r.ms(1200); r.foto("9_en_20m")
    debe("menu.banda=00000000" in r.log(), "la radio acepta la banda")
    s = r.fs().read_file("IC-7300/LINCE.SET"); debe(s == b"lang=" + L + b"\r\nmycall=EA2OY\r\nmygrid=\r\nname=\r\nqth=\r\nnr=1\r\nbig=0\r\ngreen=0\r\n", repr(s))
    s = r.fs().read_file("IC-7300/TEXTOS.TXT").decode(); debe(s.count("\r\n") == 13 and ("ANSWER=" if EN else "RESPONDE=") in s, "deja los textos en la SD, en su idioma")
    s = r.fs().read_file("IC-7300/TEXTO.SET"); debe(b"mode=PSK31" in s, "recuerda el modo")
elif caso == "cw":
    r.toca(310, 258); r.ms(800); r.foto("1_teclado"); escribe("CQ DE EA2OY"); r.toca(430, 250); r.ms(1500); r.foto("2_sin_cw"); r.paso(r.log()[-200:])
    debe(r.var("voz_fin", True) == -5, "en USB avisa de poner CW y BK-IN")
    r.toca(450, 258); r.ms(700); r.toca(100, 60); r.ms(800); r.toca(80, 98); r.ms(1500); r.foto("3_14060")
    r.m.uc.mem_write(0x203DE17B, b"\1")                                  # BK-IN puesto, como con FUNCTION
    r.toca(310, 258); r.ms(800); escribe("CQ DE EA2OY K"); r.toca(430, 250); r.ms(3000); r.foto("4_emite"); debe(r.var("cw_sale") == 1 and "texto.cw_emite" in r.log(), "la radio manipula")
    n = 0
    while r.var("cw_sale") and n < 40000: r.ms(500); n += 500
    r.ms(1500); r.foto("5_fin"); debe(r.var("voz_fin", True) in (0, 3) and "texto.cw_fin=00000003" in r.log(), f"acaba sola a los {n + 3000} ms, voz_fin {r.var('voz_fin', True)}")
    r.toca(310, 258); r.ms(800); escribe("TEST TEST TEST TEST TEST"); r.toca(430, 250); r.ms(3000); r.toca(310, 258); r.ms(1500)
    debe(r.var("cw_sale") == 0 and r.m.uc.mem_read(0x203903F0, 1)[0] == 0, "PARA la corta"); r.foto("6_cortada")
elif caso == "contacto":                                                 # tocar un indicativo, textos, datos, log, cambiar un texto y CQ repetido
    def cad(n, k=240): return r.mem(n, k).split(b"\0")[0].decode("latin1")
    def pag(): return r.var("men_pag")
    g = r.dest / "x.s16"; subprocess.run([PC / "teletipo.exe", "tx", "0", "1310", "CQ CQ DE EA1ABC EA1ABC K", g], check=True, capture_output=True)
    x = np.fromfile(g, "<i2") / 32768; X = np.fft.rfft(x); N = len(x); y = np.fft.irfft(np.concatenate([X, np.zeros(N * 3 // 4 + 1 - len(X))]), N * 3 // 2) * 1.5; g.unlink()
    r.ms(int(r.suena(y, 0.2)) + 1500); r.foto("1_leido"); n = r.var("line_n"); L = r.mem("lines", 39 * 64); f = [L[39 * i:39 * i + 39].split(b"\0")[0].decode("latin1") for i in range(n)]; r.paso(f)
    i = next(k for k, l in enumerate(f) if "EA1ABC" in l); r.toca(4 + 12 * (f[i].index("EA1ABC") + 3), 155 + 16 * i + 8); r.ms(900); r.foto("2_textos")
    debe(pag() == 8 and "EA1ABC" in r.log(), "tocar un indicativo saca los textos para esa estacion")
    r.toca(400, 50); r.ms(900); r.foto("3_responde"); debe(cad("tx_edit") == "EA1ABC DE EA2OY EA2OY K ", f"RESPONDE: {cad('tx_edit')!r}")
    r.toca(26 + 47 * 3, 215); r.toca(26 + 47 * 3, 215); escribe("PSE "); debe(cad("tx_edit") == "EA1ABC DE EA2OY EA2OY PSE K ", f"cursor: {cad('tx_edit')!r}")
    r.toca(260, 215); r.ms(600); r.foto("4_signos"); r.toca(26 + 47, 104); r.toca(26, 104); r.toca(26 + 47 * 4, 141); r.toca(260, 215); r.ms(500); r.foto("5_letras")
    debe(cad("tx_edit") == "EA1ABC DE EA2OY EA2OY PSE :,K ", f"signos en mitad del texto: : y , entran; %, que en RTTY no existe, no: {cad('tx_edit')!r}")
    r.toca(270, 250); r.ms(900); r.foto("6_datos"); debe(pag() == 9, "DATOS"); r.toca(350, 50); r.ms(800); escribe("PEPE"); r.toca(430, 250); r.ms(900)
    r.toca(350, 145); r.ms(800); escribe("045"); r.toca(430, 250); r.ms(900); r.foto("7_datos"); r.toca(400, 248); r.ms(3500); r.foto("8_apuntado")
    s = r.fs().read_file("IC-7300/LINCELOG.ADI").decode("latin1"); r.paso(s)
    debe(all(k in s for k in ("<EOH>", "<CALL:6>EA1ABC ", "<MODE:4>RTTY ", "<NAME:4>PEPE ", "<STX:4>0001 ", "<SRX:3>045 ", "<QSO_DATE:8>20261224 ", "<TIME_ON:6>0411", "<BAND:", "<STATION_CALLSIGN:5>EA2OY ", "<EOR>")), "log ADIF en UTC")
    debe(r.var("mi_nr") == 2, "el numero de concurso sube solo")
    r.toca(100, 50); r.ms(800); escribe("F5XYZ"); r.toca(430, 250); r.ms(900); r.toca(400, 248); r.ms(3500)
    s = r.fs().read_file("IC-7300/LINCELOG.ADI").decode("latin1"); debe(s.count("<EOR>") == 2 and s.count("<EOH>") == 1 and "<CALL:6>EA1ABC " in s and "<CALL:5>F5XYZ " in s, "el segundo contacto se anade detras")
    r.toca(60, 248); r.ms(900); r.toca(126, 250); r.ms(900); r.toca(180, 248); r.ms(900); r.toca(80, 190); r.ms(900); r.foto("9_cambiar"); escribe("QRV 40"); r.toca(125, 250); r.toca(430, 250); r.ms(3000); r.foto("10_cambiado")
    s = r.fs().read_file("IC-7300/TEXTOS.TXT").decode("latin1"); debe("LIBRE 1=QRV 40" in s and "<MYCALL>" in s.split("LIBRE 1=")[1].split("\r")[0], "guarda el texto cambiado: " + s.split("LIBRE 1=")[1].split("\r")[0])
    r.toca(300, 248); r.ms(900); r.foto("11_cq"); debe(pag() == 10, "CQ repetido"); r.toca(330, 125); r.ms(500)
    for _ in range(8): r.toca(330, 178); r.ms(350)
    r.ms(500); r.foto("12_cq_dos"); debe(r.var("rep_veces") == 2 and r.var("rep_pausa") == 5, f"dos veces, cada {r.var('rep_pausa')} s"); r.toca(400, 248); n = 0
    veces = lambda: r.log().count("voz.emite")
    while r.var("rep_on") and n < 90000:
        r.ms(500); n += 500
        if n == 3000: r.foto("13_repite")
    r.ms(1500); r.foto("14_fin"); debe(veces() == 2 and r.var("rep_van") == 2, f"llama dos veces y para: {veces()}, a los {n} ms")
    r.toca(310, 258); r.ms(900); r.toca(198, 250); r.ms(500); r.foto("15_ultimo"); debe(cad("tx_edit").startswith("CQ CQ CQ DE EA2OY"), "ULTIMO")
elif caso in ("varias", "centrar"):                                      # la lista de estaciones, elegir con el dedo y centrar el dial
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests")); from cw_senal import cw
    def oye(*xs):                                                        # (retraso, tono, texto)
        s = [(int(t * 12000), 0.12 * (cw(q, 22, hz) if caso == "centrar" else psk(q, hz))) for t, hz, q in xs]; y = np.zeros(max(a + len(x) for a, x in s))
        for a, x in s: y[a:a + len(x)] += x
        return r.suena(y, 1.0)
    def psk(t, hz):
        g = r.dest / f"x{hz}.s16"; subprocess.run([PC / "teletipo.exe", "tx", "1", str(hz), t, g], check=True, capture_output=True); x = np.fromfile(g, "<i2") / 16000; g.unlink()
        X = np.fft.rfft(x); N = len(x) // 4 * 4; X = np.fft.rfft(x[:N]); return np.fft.irfft(np.concatenate([X, np.zeros(N * 3 // 4 + 1 - len(X))]), N * 3 // 2) * 1.5
    dial = lambda: r.u32(0x20390710)
    r.toca(450, 258); r.ms(700); r.toca(100, 60); r.ms(800); r.toca(240, 98); r.ms(1200); d0 = dial(); r.paso("dial", d0)
    if caso == "varias":
        ms = oye((0, 1500, "CQ CQ DE EA1ABC EA1ABC K EA1ABC EA1ABC"), (1, 900, "CQ DE F5XYZ F5XYZ PSE K F5XYZ"), (2, 2100, "DL1AAA DE I2XXX UR 599 599 ROMA K"))
        r.toca(200, 258); r.ms(int(ms) + 500); r.foto("1_lista"); debe(r.var("lista") == 1, "tocar los Hz saca la lista")
        T = r.mem("seen", 16 * 6); f = [int.from_bytes(T[16 * i + 4:16 * i + 8], "little") for i in range(6)]; r.paso("filas", f)
        debe(all(any(abs(h - q) < 12 for h in f) for q in (900, 1500, 2100)), "las tres estaciones, en la lista")
        k = next(i for i, h in enumerate(f) if abs(h - 900) < 12); r.toca(200, 155 + 15 * k + 7); r.ms(1200); r.foto("2_elegida")
        L = r.mem("lines", 39 * 64); s = " ".join(L[39 * i:39 * i + 39].split(b"\0")[0].decode("latin1") for i in range(r.var("line_n"))); r.paso(s)
        debe(r.var("lista") == 0 and "F5XYZ" in s and "EA1ABC" not in s, "tocarla la deja sola en pantalla"); debe(abs(r.var("tx_hz") - 900) < 12, "y se le contesta en su tono")
        r.toca(200, 258); r.ms(900); r.toca(20, 155 + 15 * k + 7); r.ms(1000); debe(abs(dial() - (d0 - 600)) < 15, f"tocar sus Hz mueve el dial a {dial()}, 600 Hz por debajo"); r.foto("3_centrada")
        ms = oye((0, 1500, "F5XYZ DE EA2OY F5XYZ DE EA2OY K")); r.ms(int(ms) + 500); r.foto("4_despues"); debe(abs(dial() - (d0 - 600)) < 15, "suena en el centro: no se mueve mas")
        r.lista(); r.toca(200, 50); r.ms(6000); s = r.fs().read_file("IC-7300/PSK.TXT").decode("latin1"); r.paso(s); debe(all(c in s for c in ("EA1ABC", "F5XYZ", "I2XXX")), "las tres, en el archivo")
    else:
        ms = oye((0, 600, "CQ DE EA1ABC EA1ABC K"), (0.5, 1000, "TEST F5XYZ F5XYZ TEST F5XYZ")); r.ms(int(ms) + 500); r.foto("1_dos")
        T = r.mem("seen", 16 * 6); f = [int.from_bytes(T[16 * i + 4:16 * i + 8], "little") for i in range(6)]; r.paso("filas", f)
        k = next(i for i, h in enumerate(f) if abs(h - 1000) < 25); r.toca(20, 155 + 15 * k + 7); r.ms(700); d = d0 - dial(); debe(360 <= d <= 440, f"primero prueba {d} Hz por debajo"); r.foto("2_centrada")
        ms = oye((0, 1400, "TEST F5XYZ F5XYZ TEST F5XYZ")); r.ms(int(ms)); d = dial() - d0; debe(360 <= d <= 440, f"suena mas lejos: era al otro lado, {d} Hz por encima"); r.foto("3_al_otro_lado")
        debe(r.var("lado", True) == 1, "y lo recuerda"); r.ms(3000); ms = oye((0, 600, "TEST F5XYZ F5XYZ TEST")); r.ms(int(ms) + 1000); r.foto("4_en_su_sitio"); debe(360 <= dial() - d0 <= 440, "y ahi se queda")
elif caso == "rsid":                                                     # el aviso de modo de fldigi: oirlo y pasarse, y emitirlo
    g = r.dest / "x.s16"
    def pc(*o): subprocess.run([PC / o[0], *map(str, o[1:]), g], check=True, capture_output=True); return np.fromfile(g, "<i2") / 32768
    def a12(x): x = x[:len(x) // 4 * 4]; X = np.fft.rfft(x); N = len(x); return np.fft.irfft(np.concatenate([X, np.zeros(N * 3 // 4 + 1 - len(X))]), N * 3 // 2) * 1.5
    y = a12(np.concatenate([pc("rsid.exe", "emite", 69, 1200), pc("emisor.exe", "olivia", 0, 1200, "CQ DE EA1ABC EA1ABC K")]))
    ms = int(r.suena(y, 0.2)); r.ms(2500); r.foto("1_avisa"); debe(r.var("tx_mode") == 4, "pasa solo a Olivia 8/250"); r.ms(ms); r.foto("2_leido")
    L = r.mem("lines", 39 * 64); s = " ".join(L[39 * i:39 * i + 39].split(b"\0")[0].decode("latin1") for i in range(r.var("line_n"))); r.paso(s)
    debe("RSID: OL" in s and "EA1ABC" in s, "lo dice, y lee lo que sigue"); debe(abs(r.var("tx_hz") - 1200) < 12, "y se contesta en su tono"); debe("texto.lost" not in r.log() and r.var("tx_lost") == 0, "sin perder audio")
    r.toca(450, 258); r.ms(700); r.foto("3_menu"); r.toca(350, 120); r.ms(900); r.foto("4_menu_tx"); debe(r.var("rsid") == 2 and r.var("men_pag") == 1, "OIR Y TX, y se ve"); r.toca(60, 245); r.ms(3000)
    debe(b"rsid=OIRYTX" in r.fs().read_file("IC-7300/TEXTO.SET"), "se recuerda"); tx = []
    r.m.uc.hook_add(unicorn.UC_HOOK_CODE, lambda uc, a, n, u: tx.append(bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R0), 12))) if r.var("voz_estado") == 3 else None, begin=0x2005FA30, end=0x2005FA30)
    r.toca(310, 258); r.ms(800); escribe("EA2OY"); r.toca(430, 250); r.espera("voz.emite", 120000); r.espera("voz.fin", 60000)
    np.frombuffer(b"".join(tx), "<i2").tofile(g); s = subprocess.run([PC / "rsid.exe", "lee", g], capture_output=True).stdout.decode().split(); debe(s[:1] == ["69"] and abs(int(s[1]) - 1200) < 15, f"lo emitido empieza con su RSID: {s}")
    x = np.fromfile(g, "<i2"); hz = int(s[1]) if len(s) > 1 else 1200; X = np.fft.rfft(x.astype(float)); d = round((1500 - hz) * len(x) / 8000); np.fft.irfft(np.roll(X, d), len(x)).astype("<i2").tofile(g)
    s = subprocess.run([PC / "olivia_rx.exe", "8", "250", "0", g], capture_output=True).stdout.decode("latin1"); g.unlink(); debe("EA2OY" in s, f"y fldigi lee el texto: {s!r}")
elif caso == "oir_cw":                                                   # cuatro estaciones de telegrafia a la vez
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests")); from cw_senal import cw, mezcla
    r.suena(mezcla([(1, 12, cw("CQ CQ DE EA1ABC EA1ABC K", 20, 520, 0.05)), (0.5, 8, cw("CQ TEST DE F5XYZ F5XYZ TEST", 28, 900)), (2, 15, cw("EA3DEF DE EA2OY UR 599 599 BK", 18, 1350)), (1.5, 10, cw("DE G4ABC QRS PSE K", 14, 1900))]), 0.2)
    r.ms(19000); r.foto("1_leido"); r.ms(3000); r.foto("2_final"); r.lista(); r.toca(200, 50); r.ms(9000)
    s = r.fs().read_file("IC-7300/CW.TXT").decode("latin1"); debe(all(c in s for c in ("EA1ABC", "F5XYZ", "599 599", "G4ABC")), repr(s))
else:
    m = {"rtty": 0, "psk31": 1}[caso]; g = r.dest / "x.s16"
    subprocess.run([PC / "teletipo.exe", "tx", str(m), "1310", "CQ CQ DE EA2OY EA2OY K. RST 599 HOLA HOLA QTH ZARAGOZA", g], check=True, capture_output=True)
    x = np.fromfile(g, "<i2") / 32768; X = np.fft.rfft(x); N = len(x); y = np.fft.irfft(np.concatenate([X, np.zeros(N * 3 // 4 + 1 - len(X))]), N * 3 // 2) * 1.5
    r.ms(int(r.suena(y, 0.2)) + 1500); r.foto("1_leido")
    tx = []
    r.m.uc.hook_add(unicorn.UC_HOOK_CODE, lambda uc, a, n, u: tx.append(bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R0), 12))) if r.var("voz_estado") == 3 else None, begin=0x2005FA30, end=0x2005FA30)
    r.toca(310, 258); r.ms(800); r.foto("2_teclado"); escribe("DE EA2OY 73"); r.toca(430, 250); r.espera("voz.emite", 120000); r.ms(3000); r.foto("3_emite"); r.espera("voz.fin", 60000); r.ms(1500); r.foto("4_fin")
    np.frombuffer(b"".join(tx), "<i2").tofile(g); x = np.fromfile(g, "<i2") / 32768; x = np.concatenate([np.zeros(8000), x, np.zeros(8000)]); x = x[:len(x) // 4 * 4]; X = np.fft.rfft(x); N = len(x)
    y = np.fft.irfft(np.concatenate([X, np.zeros(N * 3 // 4 + 1 - len(X))]), N * 3 // 2) * 1.5 + np.random.default_rng(1).normal(size=N * 3 // 2) * 0.02; (y * 32000).clip(-32768, 32767).astype("<i2").tofile(g)
    s = subprocess.run([PC / "teletipo.exe", "rx", str(m), g], capture_output=True).stdout.decode("latin1"); g.unlink(); debe("DE EA2OY 73" in s, f"lo emitido se lee: {s!r}")
    r.lista(); r.toca(200, 50); r.ms(9000); s = r.fs().read_file(f"IC-7300/{'RTTY' if not m else 'PSK'}.TXT").decode("latin1"); debe("HOLA HOLA QTH ZARAGOZA" in s and "DE EA2OY 73" in s and " TX " in s, repr(s))
print("RESULTADO: texto", caso, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
