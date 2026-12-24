# SPDX-License-Identifier: GPL-3.0-only
"""base/venv/Scripts/python tests/test_wspr.py EXE_RX EXE_SIMBOLOS CARPETA_TEMPORAL. SNR en 2500 Hz."""
import subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
rx, tx, tmp = sys.argv[1], sys.argv[2], Path(sys.argv[3]); tmp.mkdir(parents=True, exist_ok=True)
FS = 12000


def senal(call, grid, dbm, hz, snr, dt=0.0, deriva=0.0):
    s = np.array([int(c) for c in subprocess.run([tx, call, grid, str(dbm)], capture_output=True, text=True, check=True).stdout])
    n = np.arange(162 * 8192); f = hz + (np.repeat(s, 8192) - 1.5) * FS / 8192 + deriva * (n / len(n) - 0.5)
    x = np.sin(2 * np.pi * np.cumsum(f) / FS) * np.sqrt(2) * 10 ** (snr / 20); y = np.zeros(FS * 120)
    a = int((1 + dt) * FS); i0, i1 = max(a, 0), min(a + len(x), len(y)); y[i0:i1] = x[i0 - a:i1 - a]
    return y


def oye(k, y, sem):
    y = y + np.random.default_rng(sem).normal(size=len(y)) * np.sqrt(FS / 2 / 2500)
    f = tmp / f"{k}.raw"; (np.clip(y * 0.05, -1, 1) * 32767).astype("<i2").tofile(f)
    p = subprocess.run([rx, str(f)], capture_output=True, text=True); f.unlink()
    return [l.split() for l in p.stdout.splitlines()], p.stderr.strip()


def uno(a):
    nombre, l, snr, dt, der, veces, minimo = a
    ok, det = 0, ""
    for v in range(veces):
        r, t = oye(f"{nombre}{l[0]}{der}{snr}{v}", senal(*l, 1430 + 17.3 * v, snr, dt, der), 10 + v)
        b = [x for x in r if x[:3] == [l[0], l[1], str(l[2])]]; ok += bool(b)
        if b: det = f"SNR {b[0][3]} dt {b[0][4]} Hz {b[0][5]} deriva {b[0][6]}; {t}"
        if len(r) > len(b): det += f" DE MAS {r}"; ok -= 99
    return ok >= minimo, f"{nombre} {snr} dB: {ok}/{veces}  {det}"


def varias():
    L = [("EA2OY", "IN91", 37, 1412, -10), ("K1ABC", "FN42", 33, 1433.3, -18), ("G4XYZ", "IO91", 23, 1460, -22), ("DL1AA", "JO62", 30, 1481.7, -5),
         ("VK3QQ", "QF22", 37, 1502, -24), ("JA1AAA", "PM95", 40, 1523, -15), ("LU1DZ", "GF05", 20, 1550, -20), ("F5ZZ", "JN18", 10, 1580, 0)]
    r, t = oye("varias", sum(senal(*l, dt=(i % 3) * 0.7 - 0.7, deriva=(i % 2) * 1.0) for i, l in enumerate(L)), 77)
    ok = {tuple(x[:3]) for x in r} == {(a, b, str(c)) for a, b, c, *_ in L}
    return ok, f"ocho a la vez: {len(r)} {t}" + ("" if ok else f" {r}")


def nada(s):
    r, t = oye(f"nada{s}", np.zeros(FS * 120), 500 + s); return not r, f"solo ruido {s}: {r} {t}"


E = ("EA2OY", "IN91", 37)
def tono(hz, snr, tope):
    n = np.arange(12 * FS); y = np.sqrt(2) * 10 ** (snr / 20) * np.sin(2 * np.pi * hz * n / FS) + np.random.default_rng(3).normal(size=len(n)) * np.sqrt(FS / 2 / 2500)
    f = tmp / f"tono{hz}{snr}.raw"; (np.clip(y * 0.05, -1, 1) * 32767).astype("<i2").tofile(f)
    a, r = map(float, subprocess.run([rx, "1000", str(f)], capture_output=True, text=True).stdout.split()); f.unlink()
    return abs(a - hz) <= tope, f"tono {hz} Hz {snr} dB: {a} Hz, destaca {r} dB"


casos = [lambda a=a: uno(a) for a in (("normal", E, -10, 0, 0, 2, 2), ("debil", E, -24, 0, 0, 4, 4), ("debil", E, -26, 0, 0, 8, 6), ("debil", E, -28, 0, 0, 8, 2), ("tarde", E, -20, 3.0, 0, 2, 2),
         ("pronto", E, -20, -1.5, 0, 2, 2), ("deriva", E, -20, 0, 3.0, 2, 2), ("deriva", E, -20, 0, -2.0, 2, 2), ("otro", ("W1AW", "FN31", 60), -20, 0, 0, 1, 1), ("otro", ("9A1CC", "JN75", 0), -20, 0, 0, 1, 1))]
casos += [lambda: tono(1003.217, 20, .003), lambda: tono(958.38, 0, .01), lambda: tono(1041.9, -15, .03), varias] + [lambda s=s: nada(s) for s in range(6)]
with ThreadPoolExecutor(6) as ex: res = list(ex.map(lambda f: f(), casos))
for ok, t in res: print("PASS" if ok else "FAIL", t)
mal = sum(not ok for ok, _ in res); print("RESULTADO:", "PASS" if not mal else f"FAIL ({mal})"); sys.exit(bool(mal))
