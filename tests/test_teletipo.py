# SPDX-License-Identifier: GPL-3.0-only
"""EA2OY: RTTY y PSK31/63 con senales hechas aqui, por otro camino que el emisor de la app, y con el emisor de la app.
    python tests/test_teletipo.py teletipo.exe carpeta_temporal [rapido]"""
import difflib, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
EXE, TMP = sys.argv[1], Path(sys.argv[2]); TMP.mkdir(exist_ok=True)
R = Path(__file__).resolve().parents[1]
V = [int(x) for x in re.findall(r"\d+(?=,)", (R / "mods/texto/src/varicode.inc").read_text().split("*/")[1])]
L = "\0E\nA SIU\rDRJNFCKTZLWHYPQOBG\1MXV\2"; F = "\0003\n- \a87\r$4',!:(5\")2#6019?&\1./;\2"
FS = 12000
MSG = "CQ CQ CQ DE EA2OY EA2OY EA2OY PSE K. UR RST 599 599 IN91 NAME JESUS QTH ZARAGOZA HW? "


def psk(t, baud=31.25, hz=1500.0):
    b = [0] * 50
    for c in t: b += [int(x) for x in bin(V[ord(c)])[2:]] + [0, 0]
    b += [1] * 30; n = int(FS / baud); s = np.cumprod([1] + [1 if x else -1 for x in b]).astype(float)
    y = np.zeros((len(s) + 1) * n); w = np.sin(np.pi * (np.arange(2 * n) + 0.5) / (2 * n)) ** 2
    for i, v in enumerate(s): y[i * n:(i + 2) * n][:2 * n] += v * w[:len(y[i * n:(i + 2) * n])]
    return y * np.sin(2 * np.pi * hz * np.arange(len(y)) / FS)


def rtty(t, hz=1500.0, inv=False, stop=1.5):
    b, fig = [1] * 20, False
    def car(k): b.extend([0] + [k >> i & 1 for i in range(5)] + [1])
    d = []
    def uno(k): d.append([0] + [k >> i & 1 for i in range(5)])
    for c in t:
        if c in L: k, f = L.index(c), False
        else: k, f = F.index(c), True
        if c != " " and f != fig: uno(27 if f else 31); fig = f
        uno(k)
        if c == " ": fig = False
    T = FS / 45.45; e = [(1, 20 * T)]
    for q in d: e += [(x, T) for x in q] + [(1, stop * T)]
    e.append((1, 20 * T)); f, pos = [], 0.0
    for v, l in e:
        a = int(round(pos)); pos += l; f += [v] * (int(round(pos)) - a)
    f = np.array(f) * 170.0 - 85.0
    return np.sin(2 * np.pi * np.cumsum(hz + (-f if inv else f)) / FS)


def ruido(y, snr, sem, antes=1.0, desp=1.0):
    r = np.random.default_rng(sem); y = np.concatenate([np.zeros(int(antes * FS)), y, np.zeros(int(desp * FS))])
    n = r.normal(size=len(y)) * np.sqrt(0.5 * 10 ** (-snr / 10) * (FS / 2) / 2500)
    return y + n


def lee(m, y, nombre):
    f = TMP / f"{nombre}.s16"; (y / np.abs(y).max() * 25000).astype("<i2").tofile(f)
    p = subprocess.run([EXE, "rx", str(m), str(f)], capture_output=True); f.unlink()
    return p.stdout.decode("latin1"), p.stderr.decode()


def acierto(s, t):
    return sum(b.size for b in difflib.SequenceMatcher(None, t, s, autojunk=False).get_matching_blocks() if b.size > 2) / len(t)


def caso(a):
    m, snr, sem, hz, k = a; t = MSG * 2
    y = rtty(t, hz, k == "inv", 1.0 if k == "stop1" else 1.5) if m == 0 else psk(t, 31.25 * m, hz)
    s, e = lee(m, ruido(y, snr, sem), f"c{m}_{snr}_{sem}_{hz}_{k}")
    return a, acierto(s, t), s, e


mal = []
C = [(m, snr, s, hz, "") for m, lista in ((0, (20, 0, -4, -6, -8)), (1, (20, -4, -8, -10, -12)), (2, (20, 0, -5, -8))) for snr in lista for s, hz in ((1, 1500.0), (2, 873.4), (3, 2311.7))]
C += [(0, 5, 4, 1200.0, "inv"), (0, 5, 5, 1500.0, "stop1")]
with ThreadPoolExecutor(6) as ex: res = list(ex.map(caso, C))
for m in (0, 1, 2):
    print(("RTTY", "PSK31", "PSK63")[m], "  ".join(f"{snr:+d} dB: {np.mean([q for a, q, _, _ in res if a[0] == m and a[1] == snr and not a[4]]) * 100:.0f}%" for snr in dict.fromkeys(a[1] for a in C if a[0] == m and not a[4])))
for a, q, s, e in res:
    if a[1] >= 0 and q < (0.93 if a[1] >= 5 else 0.85): mal.append((a, round(q, 2))); print("MAL", a, round(q, 2), repr(s[:90]), e.replace("\n", " ")[:300])
# ruido solo, una portadora, CW y FT8 de mentira: nada
r = np.random.default_rng(9); n = np.arange(60 * FS); nada = {"ruido": r.normal(size=len(n)), "portadora": 5 * np.sin(2 * np.pi * 1500 * n / FS) + r.normal(size=len(n)),
    "cw": 5 * np.sin(2 * np.pi * 1200 * n / FS) * np.repeat(r.integers(0, 2, len(n) // 720 + 1), 720)[:len(n)] + r.normal(size=len(n)),
    "ft8": 3 * np.sin(2 * np.pi * np.cumsum(1000 + 6.25 * np.repeat(r.integers(0, 8, len(n) // 1920 + 1), 1920)[:len(n)]) / FS) + r.normal(size=len(n))}
for k, y in nada.items():
    for m in (0, 1, 2):
        s, e = lee(m, y, f"nada_{k}_{m}"); print(k, m, len(s), repr(s[:50]))
        if len(s) > 12: mal.append((k, m, len(s)))
# el emisor de la app, leido por el receptor y por una medida del espectro
for m, dsp in ((0, 330), (1, 90), (2, 170)):
    f = TMP / f"tx{m}.s16"; p = subprocess.run([EXE, "tx", str(m), "1200", MSG.strip(), str(f)], capture_output=True); x = np.fromfile(f, "<i2") / 32768; f.unlink()
    X = np.fft.rfft(x); y = np.fft.irfft(np.concatenate([X, np.zeros(len(x) * 3 // 4 + 1 - len(X))]), len(x) * 3 // 2)
    P = np.abs(X) ** 2; fr = np.arange(len(P)) * 8000 / len(x); fuera = 10 * np.log10(P[np.abs(fr - 1200) > dsp].sum() / P.sum())
    s, e = lee(m, ruido(y * 1.4, 15, 7), f"txrx{m}"); q = acierto(s, MSG.strip()); print("emisor", m, p.stdout.decode().strip(), f"leido {q * 100:.0f}%, fuera de +-{dsp} Hz {fuera:.0f} dB")
    if p.returncode or q < 0.93 or fuera > -30: mal.append(("tx", m)); print(repr(s), e)
# varias a la vez, de fuerzas distintas, una que calla y vuelve, y otra que contesta en su sitio
def varias(m, xs, seg, nombre):
    y = np.random.default_rng(5).normal(size=int(seg * FS)) * np.sqrt(0.5 * (FS / 2) / 2500)
    for t0, amp, s in xs: a = int(t0 * FS); s = s[:len(y) - a]; y[a:a + len(s)] += 10 ** (amp / 20) * s
    f = TMP / f"v_{nombre}.s16"; (y / np.abs(y).max() * 25000).astype("<i2").tofile(f)
    p = subprocess.run([EXE, "varias", str(m), str(f)], capture_output=True); f.unlink(); s = p.stdout.decode("latin1")
    return s.split("\n#")[0], [l for l in s.replace("\n#", "\n\0").split("\n\0")[1:]], p.stderr.decode()
T = [f"CQ CQ DE {c} {c} {c} PSE K {c} UR 599 599 NAME {n} QTH {q} {c} K " for c, n, q in (("EA1ABC", "LUIS", "VIGO"), ("F5XYZ", "JEAN", "PARIS"), ("DL1AAA", "HANS", "BONN"), ("G4ABC", "JOHN", "YORK"), ("I2XXX", "PAOLO", "ROMA"))]
for m, hzs in ((0, (600, 1000, 1500, 2000, 2450)), (1, (700, 860, 1500, 1590, 2300)), (2, (700, 950, 1500, 1700, 2300))):
    hace = (lambda t, h: rtty(t, h)) if m == 0 else (lambda t, h, m=m: psk(t, 31.25 * m, h))
    p, can, e = varias(m, [(0.5 + k, a, hace(t * (2 if m == 2 else 1), h)) for k, (t, h, a) in enumerate(zip(T, hzs, (12, 6, 15, 3, 9)))], 34, f"cinco{m}")
    bien = [any(t.split()[3] in c and f"QTH {t.split('QTH ')[1].split()[0]}" in c for c in can) for t in T]
    print("varias", m, bien, repr(p[:60]))
    if not all(bien): mal.append(("varias", m, bien)); print("\n".join(can)); print(e)
a, b = "CQ CQ DE EA1ABC EA1ABC PSE K ", "EA1ABC DE F5XYZ F5XYZ UR 599 K "
s1, s2 = rtty(a, 1500), rtty(b, 1503); l = len(s1) / FS
p, can, e = varias(0, [(1, 10, s1), (0, 6, rtty(T[4] * 3, 2300)), (l + 4, 10, s2)], l + len(s2) / FS + 6, "turnos")
print("turnos", repr(p));
if not ("DE EA1ABC EA1ABC PSE K" in p and "DE F5XYZ F5XYZ UR 599" in p): mal.append(("turnos",)); print("\n".join(can)); print(e)
print("RESULTADO: teletipo", "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
