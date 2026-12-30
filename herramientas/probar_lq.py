# SPDX-License-Identifier: GPL-2.0-only
"""Un contacto completo de la app LQ en la IC-7300 emulada. La otra estacion habla con los tonos de los vectores oficiales (tests/lq_vectores.json).
    base/venv/Scripts/python herramientas/probar_lq.py LQ8|LQ4|LQ2|LQ16 contesta|llama [carpeta_compilacion] [en] [snr=DB]
contesta: HB9IPH llama CQ y la app (TU2TU) le responde. llama: la app (W1AW) llama CQ y HB9IPH le responde.
Lo que la radio transmite se mide tono a tono y se comparan los grupos de Costas y el mensaje."""
import os, json, subprocess, sys
from pathlib import Path
import math
import numpy as np
from radio_app import Radio
import unicorn
from unicorn.arm_const import UC_ARM_REG_R0
R0 = Path(__file__).resolve().parents[1]; MODO, CASO = sys.argv[1:3]; M = ("LQ8", "LQ4", "LQ2", "LQ16").index(MODO); M4 = M in (1, 2); mal = []
OUT = sys.argv[3] if len(sys.argv) > 3 else "work/out"; SNR = next((float(a[4:]) for a in sys.argv if a.startswith("snr=")), 30)
V = {v[1]: v for v in json.loads((R0 / "tests/lq_vectores.json").read_text())["v"] if v[0] == (MODO if M4 else "LQ8")}        # LQ16 lleva los mismos tonos que LQ8 (test_lq.py lo comprueba)
erf = np.vectorize(math.erf); NS, TURNO = (1280, 384, 192, 2560)[M], (120000, 60000, 30000, 240000)[M]; YO = "TU2TU" if CASO == "contesta" else "W1AW"
C8, C4 = "2561304", ("1320", "3102", "0231", "2013")


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


REF = os.environ.get("LQREF")                   # con el programa de tests/lq_ref.cpp, la otra estacion es la biblioteca oficial


def oficial(*a): return subprocess.run([REF, *map(str, a)], capture_output=True, check=True).stdout.decode().strip()


def genera(texto, hz):                          # GFSK propio, a 48 kHz
    if REF:
        f = R0 / f"work/pc/ref_{MODO}_{CASO}.s16"; oficial("genera", M, texto, hz, f); x = np.fromfile(f, "<i2") / 23000; n = len(x)
        X = np.fft.rfft(x); return np.fft.irfft(X, n * 6) * 6 * 60 * 256 * np.sqrt(2 * 2500 / 24000 * 10 ** (SNR / 10))
    t = [int(c) for c in V[texto][3]]; n = NS * 6; bt = 1 if M4 else 2; k = np.pi * np.sqrt(2 / np.log(2)); e = (np.arange(3 * n) + .5) / n - 1.5
    p = (erf(k * bt * (e + .5)) - erf(k * bt * (e - .5))) / 2; f = np.zeros((len(t) + 2) * n)
    for i, s in enumerate([t[0]] + t + [t[-1]]):
        a = max(0, (i - 1) * n); b = min(len(f), (i + 2) * n); f[a:b] += s * p[a - (i - 1) * n:b - (i - 1) * n]
    f = f[n:-n]; x = np.cos(2 * np.pi * np.cumsum(hz + f * 8000 / NS) / 48000)
    return x * 60 * 256 * np.sqrt(2 * 2500 / 24000 * 10 ** (SNR / 10))          # sobre el ruido del aire de pruebas, en 2500 Hz


def tonos(y, ini, f0, n):
    q = np.arange(NS) / 8000; nt = 4 if M4 else 8; o = ""
    for i in range(n):
        b = y[ini + i * NS:ini + (i + 1) * NS]; o += str(int(np.argmax([abs(np.dot(b, np.exp(-2j * np.pi * (f0 + k * 8000 / NS) * q[:len(b)]))) for k in range(nt)])))
    return o


def lee(t):                                     # los tonos de un mensaje: su texto, si los grupos de Costas estan bien
    if M4:
        t = t[1:-1] if len(t) == 105 else t; q = [t[i:i + 4] for i in (0, 33, 66, 99)]
        if tuple(q) != C4: return "Costas " + str(q)
        d = t[4:33] + t[37:66] + t[70:99]; b = "".join(f"{(0, 1, 3, 2)[int(c)]:02b}" for c in d)
    else:
        if not all(t[i:i + 7] == C8 for i in (0, 36, 72)): return "Costas " + str([t[i:i + 7] for i in (0, 36, 72)])
        g = (0, 1, 3, 2, 5, 6, 4, 7); b = "".join(f"{g.index(int(c)):03b}" for c in t[7:36] + t[43:72])
    p = bytes(int(b[i:i + 8], 2) for i in range(0, 80, 8))
    if M4: p = bytes(a ^ c for a, c in zip(p, bytes.fromhex("4A5E89B4B08A7955BE28")))
    h = (p[:9] + bytes([p[9] & 0xF8])).hex().upper()
    return subprocess.run([str(R0 / "work/pc/test_lq.exe")], input=f"L {h}\n".encode(), capture_output=True).stdout.decode().strip()


for v in V.values():
    if lee(v[3]) != v[1]: print("la propia prueba no lee", v[1], lee(v[3])); sys.exit(1)
EN = "en" in sys.argv
r = Radio("LQ.ICM", "Lq_Lee", f"lq_{MODO}_{CASO}", OUT, [("IC-7300/LQ.SET", f"mode={MODO}\r\nmycall={YO}\r\nmygrid=IJ85\r\nutc_offset=0\r\n".encode()),
          ("IC-7300/LINCE.SET", b"lang=en\r\n" if EN else b"lang=es\r\n")], idioma=False)
r.espera("ft8.voice_ready", 30000); r.ms(800); r.toca(240, 200); r.ms(700); r.foto("1_panel")
tx = []


def en_tx(uc, a, n, u):
    if r.var("tx_active"): tx.append((r.var("wr"), bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R0), 12))))


r.m.uc.hook_add(unicorn.UC_HOOK_CODE, en_tx, begin=0x2005FA30, end=0x2005FA30)
decir, mia, dichos, tocada = ("CQ HB9IPH JN47", 0, [], 0) if CASO == "contesta" else (None, None, [], 0)
if CASO == "llama": r.toca(226, 247)
sec, ultima = r.var("slot_seq"), (r.var("slot_mark"), r.var("slot_parity"))
for _ in range(14 * TURNO // 160):
    r.ms(20)
    if r.var("slot_seq") == sec:
        if CASO == "contesta" and tocada < 3 and r.var("last_seq") >= 2 and "CQ HB9IPH" in r.log() and "ft8.answer" not in r.log():
            tocada += 1; r.ms(600); r.foto("2_cq"); r.toca(200, 32); r.toca(200, 32)
            if r.var("slot_seq") != sec: sec, ultima = r.var("slot_seq"), (r.var("slot_mark"), r.var("slot_parity"))       # LQ16 descifra antes de acabar el turno
        continue
    sec = r.var("slot_seq"); marca, par = r.var("slot_mark"), r.var("slot_parity")
    if len(tx) > 200:
        b = np.frombuffer(b"".join(x for _, x in tx), "<i2").astype(float); ini = (tx[0][0] - ultima[0]) & 0xFFFFFFFF; l = r.log(); i = l.rfind("ft8.tx_free_hz="); hz = int(l[i + 15:i + 23], 16)
        nn = 105 if M4 else 79; z = int(np.flatnonzero(b)[0]); n = min(nn, (len(b) - z) // NS + 1); t = lee(tonos(np.pad(b, (0, NS)), z, hz, n)) if n == nn else f"corta: {n}"
        if REF:
            f = R0 / f"work/pc/tx_{MODO}_{CASO}.s16"; b[z:].astype("<i2").tofile(f); o = oficial("descifra", M, f, hz); r.paso("la biblioteca oficial lee:", o); debe(o.split(" ", 2)[-1:] == [t], "lee lo mismo")
        r.paso(f"la radio transmite: {t!r}, {hz} Hz, empieza a {(ini + z) / 8:.0f} ms, {len(b) / 8000:.2f} s"); dichos.append((ultima[1], t)); tx.clear()
        if t.startswith("CQ "): decir, mia = "W1AW HB9IPH FN31 +05", 1 - ultima[1]
        elif CASO == "contesta": decir = None if t.endswith(" 73") else "TU2TU HB9IPH R-03"
        else: decir = "W1AW HB9IPH 73"
    ultima = (marca, par)
    if CASO == "contesta" and dichos and dichos[-1][1].endswith(" 73"): break
    if "ft8.log_written" in r.log() and CASO == "llama": break
    if decir and par == mia:
        ya = (r.var("wr") - marca) & 0xFFFFFFFF; r.aire.cosas = [(r.aire.n + (4000 - ya) * 6, genera(decir, 1200))]; r.paso("la estacion transmite:", decir)
r.ms(1500); r.foto("3_final"); l = r.log().replace("\r", ""); t = [d[1] for d in dichos]
if CASO == "contesta":
    debe(len(t) == 2 and t[0].startswith("HB9IPH TU2TU IJ85 ") and t[1] == "HB9IPH TU2TU 73", f"manda llamada con informe y 73: {t}"); adi = [b"<CALL:6>HB9IPH", b"<GRIDSQUARE:4>JN47", b"<RST_RCVD:3>-03"]
else:
    debe(len(t) >= 2 and t[0] == "CQ W1AW IJ85" and "ft8.log_written" in l and t[1].startswith("HB9IPH W1AW R"), f"manda CQ e informe: {t}"); adi = [b"<CALL:6>HB9IPH", b"<GRIDSQUARE:4>FN31", b"<RST_RCVD:3>+05"]
    if "ft8.log_written" in l: r.toca(328, 247); r.ms(800)
debe(len({d[0] for d in dichos}) == 1, "siempre en el mismo turno"); debe("ft8.overrun" not in l, "sin perder audio")
try: a = r.fs().read_file("IC-7300/FT8LOG.ADI")
except Exception: a = b""
r.paso(a.decode("ascii", "replace")[-330:]); debe(all(x in a for x in adi + [f"<MODE:4>MFSK <SUBMODE:{len(MODO)}>{MODO}".encode()]), "contacto en el log")
r.toca(430, 248); r.ms(800); r.foto("4_menu"); r.toca(350, 180); r.ms(900); r.foto("5_ajustes")
(r.dest / "registro.txt").write_text(r.log(), encoding="utf-8")
print("RESULTADO:", sys.argv[1:], "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
