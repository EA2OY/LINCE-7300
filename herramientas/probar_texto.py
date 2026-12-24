# SPDX-License-Identifier: GPL-2.0-only
"""La app de texto en la IC-7300 emulada: idioma, menu, bandas, y RTTY / PSK31 de ida y vuelta.
    base/venv/Scripts/python herramientas/probar_texto.py menu|rtty|psk31|cw|oir_cw [carpeta_compilacion] [en]
PCBIN: carpeta con teletipo.exe (tests/test_teletipo.c)"""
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
        if c == " ": r.toca(150, 215, 80, 100); continue
        f = next(i for i, l in enumerate(F) if c in l); r.toca(26 + 47 * F[f].index(c), 67 + 37 * f, 80, 100)


L = b"en" if EN else b"es"
arch = [] if caso == "menu" else [("IC-7300/LINCE.SET", b"lang=" + L + b"\r\nmycall=EA2OY\r\nmygrid=IN91\r\n")]
arch.append(("IC-7300/TEXTO.SET", b"mode=" + {"rtty": b"RTTY", "psk31": b"PSK31"}.get(caso, b"CW") + b"\r\n"))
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
    s = r.fs().read_file("IC-7300/LINCE.SET"); debe(s == b"lang=" + L + b"\r\nmycall=EA2OY\r\nmygrid=\r\n", repr(s))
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
