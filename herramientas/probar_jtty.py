# SPDX-License-Identifier: GPL-3.0-only
"""La app JTTY en la IC-7300 emulada.
    base/venv/Scripts/python herramientas/probar_jtty.py oir|tx|menu [carpeta_compilacion] [en]
PCBIN: carpeta con jtty.exe (tests/compilar_jtty.sh)"""
import os, subprocess, sys
from pathlib import Path
from radio_app import Radio, np
import unicorn
from unicorn.arm_const import UC_ARM_REG_R0
a = [x for x in sys.argv[2:] if x != "en"]; caso, out, EN = sys.argv[1], (a[0] if a else "work/out"), "en" in sys.argv[2:]
EXE = str(Path(os.environ["PCBIN"]) / "jtty.exe"); mal = []


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def corre(*x): return subprocess.run([EXE, *map(str, x)], capture_output=True, check=True).stdout.decode("latin1").replace("\r", "").split("\n")[:-1]


def escribe(s):
    F = ("1234567890", "QWERTYUIOP", "ASDFGHJKL/", "ZXCVBNM.-?")
    for c in s:
        if c == " ": r.toca(70, 215, 80, 100); continue
        f = next(i for i, l in enumerate(F) if c in l); r.toca(26 + 47 * F[f].index(c), 67 + 37 * f, 80, 100)


def suena(lista, seg):
    """lista: (cuando s, texto, hz, snr)"""
    y = np.random.default_rng(4).normal(size=int(seg * 12000)); f = r.dest / "x.s16"
    for t, m, hz, snr in lista:
        corre("onda", m, hz, f); x = np.fromfile(f, "<i2") / 14000.0; n = len(x) * 3 // 2; X = np.zeros(n // 2 + 1, complex); Z = np.fft.rfft(x); X[:len(Z)] = Z[:len(X)]; x = np.fft.irfft(X, n) * 1.5
        i = int(t * 12000); y[i:i + n] += x[:len(y) - i] * np.sqrt(2 * 10 ** (snr / 10) * 2500 / 6000)
    f.unlink(missing_ok=True); r.suena(y, 0.03)


def hasta(f, limite, paso=250):
    n = 0
    while not f() and n < limite: r.ms(paso); n += paso
    return f()


arch = [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=EA2OY\r\nmygrid=IN91\r\n")] if caso != "menu" else []
r = Radio("JTTY.ICM", "jt_leidos", f"jtty_{caso}{'_en' if EN else ''}", out, arch, idioma=caso != "menu")
r.espera("jtty.ready", 20000); r.ms(1200); debe(r.var("jt_mem_ok") == 1, "memoria")
leer = lambda: (r.lista(), r.toca(200, 50), r.ms(2500), r.fs().read_file("IC-7300/JTTY.TXT").decode("latin1"))[-1]
if caso == "oir":
    L = [(1.0, "CQ EA1ABC CQ", 700, -6), (1.4, "G4XYZ TU CQ DL1AAA CQ", 1100, 0), (2.0, "EA2OY 599 IN73", 1500, -9), (1.7, "HOLA A TODOS, PROBANDO JTTY DESDE LEON CON 5 W: 73", 2000, 3)]
    r.foto("1_abierta"); suena(L, 32); r.ms(9000); r.foto("2_oyendo"); r.ms(19000); r.foto("3_leido"); r.paso("leidos:", r.var("jt_leidos"), "tarde:", r.var("jt_tarde"), "ocupado %:", r.var("jt_ocupa"), "tope:", r.var("jt_tope"))
    debe(r.var("jt_tarde") == 0, "da tiempo"); debe(r.var("jt_leidos") == 4, "cuatro mensajes")
    r.toca(60, 258); r.ms(900); r.foto("4_filtro"); r.toca(240, 45); r.ms(1200); r.foto("5_cq_y_yo"); debe(r.var("ver") == 1, "solo CQ y lo mio")
    r.toca(110, 163); r.ms(900); r.foto("6_contesta"); debe(r.var("men_pag") == 8, "tocar un indicativo abre los textos"); r.toca(200, 45); r.ms(900); r.foto("7_control"); s = r.mem("tx_edit", 40).split(b"\0")[0].decode(); debe(s.strip() == "EA1ABC 599 001", f"texto listo: {s!r}"); r.toca(40, 250); r.ms(600)
    s = leer(); print(s)
    for _, t, *_ in L: debe(t + "\r\n" in s, t)
elif caso == "tx":
    tx = []
    r.m.uc.hook_add(unicorn.UC_HOOK_CODE, lambda uc, a_, n, u: r.var("voz_estado") == 3 and tx.append(bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R0), 12))), begin=0x2005FA30, end=0x2005FA30)
    def lee(quiere):
        x = np.frombuffer(b"".join(tx), "<i2"); tx.clear(); f = r.dest / "t.s16"; f.write_bytes(np.concatenate([np.zeros(4000, "<i2"), x]).astype("<i2").tobytes()); o = corre("oye", f); f.unlink(); debe(len(o) == 1 and o[0].split(" dB ")[1] == quiere, f"lo emitido se lee: {o}")
    r.toca(310, 258); r.ms(900); r.toca(125, 250); r.ms(900); r.foto("2_textos"); r.toca(80, 50); r.ms(900); r.foto("3_cq"); r.toca(430, 250)
    debe(hasta(lambda: r.var("voz_estado") == 3, 40000, 100), "emite"); r.ms(1200); r.foto("4_emite"); hasta(lambda: r.var("voz_estado") != 3, 20000); r.ms(1000); debe(r.var("voz_fin", True) == 3, "acaba sola"); lee("CQ EA2OY CQ"); r.foto("5_fin")
    suena([(0.5, "EA2OY EA1ABC", 1234, 0)], 9); hasta(lambda: r.var("jt_leidos"), 9000); r.ms(1500); debe(r.var("jt_leidos") == 1, "vuelve a oir despues de emitir"); r.ms(1500); r.toca(52 + 12 * 8, 163 + 17); r.ms(900); r.paso(r.log()[-300:]); r.paso([r.var(k) for k in ("men_pag", "tx_pide", "tx_n", "voz_estado", "jt_hidden", "shown", "back", "msg_n")], r.mem("fila_msg", 5), r.mem("fila_de", 5)); debe(r.var("men_pag") == 8, "toca su indicativo"); r.foto("6_textos"); r.toca(40, 250); r.ms(700)
    r.toca(310, 258); r.ms(900); escribe("EA1ABC DE EA2OY HOLA"); r.foto("7_escrito"); r.toca(430, 250); debe(hasta(lambda: r.var("voz_estado") == 3, 40000, 100), "emite"); hasta(lambda: r.var("voz_estado") != 3, 30000); r.ms(800); lee("EA1ABC DE EA2OY HOLA"); r.foto("8_fin")
    r.toca(310, 258); r.ms(900); r.toca(200, 250); r.ms(700); r.toca(430, 250); hasta(lambda: r.var("voz_estado") == 3, 40000, 100); r.ms(1500); r.toca(310, 258); r.ms(1500); debe(r.var("voz_estado") != 3 and not r.var("tx_n"), "PARA corta")
    s = leer(); print(s); debe(s.count(" TX  ") == 3 and "1234 Hz  TX  EA1ABC DE EA2OY HOLA" in s, "queda apuntado, y contesta en su frecuencia")
else:
    pag = lambda: r.var("men_pag")
    r.foto("1_idioma"); debe(pag() == 5, "la primera vez pregunta el idioma"); r.toca(350 if EN else 120, 120); r.ms(1200); r.foto("2_app"); debe(pag() == 0 and r.var("idioma") == EN, "idioma")
    r.toca(310, 258); r.ms(900); r.foto("3_indicativo"); debe(pag() == 6, "sin indicativo no se transmite: lo pide")
    for _ in range(8): r.toca(400, 215, 80, 100)
    escribe("EA2OY"); r.toca(430, 250); r.ms(900); r.foto("4_teclado"); debe(pag() == 0 and r.var("tec_abierto") == 1, "sigue con el teclado"); r.toca(40, 250); r.ms(700)
    menu = lambda: (r.toca(445, 258), r.ms(900)); menu(); r.foto("5_menu"); r.toca(100, 120); r.ms(900); r.foto("6_ayuda"); r.toca(60, 248); r.ms(700); r.toca(100, 60); r.ms(900); r.foto("7_bandas"); r.toca(400, 50); r.ms(1500); r.foto("8_en_20m"); debe("menu.banda=00000000" in r.log() and pag() == 0, "la radio acepta la banda")
    menu(); r.toca(350, 180); r.ms(900); debe(pag() == 0 and r.var("msg_n") == 0, "borra la lista"); menu(); r.toca(400, 248); r.ms(1500); r.foto("9_cerrada"); debe(r.var("jt_on") == 0, "CERRAR APP la cierra")
r.paso(" ".join(l for l in r.log().split() if "jtty" in l or "voz" in l)[-700:])
print("RESULTADO: jtty", caso, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
