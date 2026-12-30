# SPDX-License-Identifier: GPL-2.0-only
"""El modem de APRS contra un modulador hecho aparte en Python, y lo que transmite (de JJ1BBY) contra el modem. base/venv/Scripts/python tests/test_aprs.py"""
import subprocess, sys, os
from pathlib import Path
import numpy as np
R = Path(__file__).resolve().parents[1]; W = R / "work/pc"; W.mkdir(parents=True, exist_ok=True)
CC = [sys.executable, "-m", "ziglang", "cc", "-O2"]; E = W / "test_aprs.exe"
subprocess.run(CC + [str(R / "tests/test_aprs.c"), str(R / "mods/aprs/src/modem.c"), str(R / "mods/aprs/src/aprs_tx.c"), "-o", str(E)], check=True)
def fcs(b):
    c = 0xFFFF
    for v in b:
        for i in range(8): c = (c >> 1) ^ 0x8408 if (c ^ (v >> i)) & 1 else c >> 1
    return c ^ 0xFFFF
def trama(de, a, via, info):
    d = lambda s, u: bytes(ord(x) << 1 for x in s.split("-")[0].ljust(6)) + bytes([0x60 | int((s + "-0").split("-")[1]) << 1 | u])
    q = [a, de] + via; return b"".join(d(s, i == len(q) - 1) for i, s in enumerate(q)) + b"\x03\xf0" + info
def modula(f, bd, fm, fs, hz=8000, previas=20, twist=1.0):
    f = f + fcs(f).to_bytes(2, "little"); B = [0, 1, 1, 1, 1, 1, 1, 0] * previas; u = 0
    for v in f:
        for i in range(8):
            b = v >> i & 1; B.append(b); u = u + 1 if b else 0
            if u == 5: B.append(0); u = 0
    B += [0, 1, 1, 1, 1, 1, 1, 0] * 3; t, T = 1, []
    for b in B:
        t ^= 1 - b; T.append(t)
    n = int(len(T) * hz / bd); T = np.array(T)[np.minimum((np.arange(n) * bd / hz).astype(int), len(T) - 1)]
    return np.sin(2 * np.pi * np.cumsum(np.where(T, fm, fs)) / hz) * np.where(T, 1, twist)
def rx(x, bd): r = subprocess.run([str(E), str(bd)], input=(np.clip(x, -1, 1) * 32000).astype("<i2").tobytes(), capture_output=True); return [(bytes.fromhex(l.split()[0]), int(l.split()[1])) for l in r.stdout.decode().splitlines()]
rng = np.random.default_rng(1); mal = 0
def debe(c, t):
    global mal; print("bien:" if c else "MAL:", t); mal += not c
F = [trama(f"EA{i % 9 + 1}ABC-{i % 16}", "APRS", ["WIDE1-1", "WIDE2-1"][:i % 3], b"!4138.50N/00053.20W>Prueba numero %d" % i + bytes(rng.integers(32, 126, i % 40))) for i in range(30)]
def ronda(bd, fm, fs, snr, corr=0, twist=1.0):
    X = [np.zeros(1000)]
    for f in F: X += [modula(f, bd, fm + corr, fs + corr, twist=twist), np.zeros(700 + int(rng.integers(0, 60)))]
    x = np.concatenate(X); p = .5; bw = 2500 / 4000                       # SNR en 2,5 kHz
    x = .3 * x + rng.normal(size=len(x)) * .3 * np.sqrt(p / 10 ** (snr / 10) / bw); return sum(f in [q[0] for q in rx(x, bd)] for f in F)
for bd, fm, fs, L in ((1200, 1200, 2200, ((30, 30), (12, 28), (9, 20))), (300, 1600, 1800, ((30, 30), (6, 28), (3, 8)))):
    for snr, pide in L: n = ronda(bd, fm, fs, snr); debe(n >= pide, f"{bd} baudios, SNR {snr} dB: {n} de 30")
for c in (-90, -60, 60, 90): n = ronda(300, 1600, 1800, 12, c); debe(n >= 28, f"300, el dial corrido {c} Hz: {n} de 30")
for t in (.5, 2): n = ronda(1200, 1200, 2200, 20, 0, t); debe(n >= 28, f"1200, el tono agudo a {t}: {n} de 30")
debe(ronda(1200, 1200, 2200, -20) == 0, "ruido: nada")
for bd in (300, 1200):
    x = np.frombuffer(subprocess.run([str(E), "tx", str(bd)], capture_output=True).stdout, "<i2") / 32768; q = rx(x, bd); debe(len(q) == 1 and q[0][0] == trama("EA1AAA-7", "APZ73L", ["WIDE1-1"], b">PRUEBA DE LINCE"), f"lo que transmite la app a {bd}: {q and q[0][0][16:]}")
sys.exit(bool(mal))
