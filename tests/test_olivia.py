# SPDX-License-Identifier: GPL-3.0-only
"""base/venv/Scripts/python tests/test_olivia.py EXE_RX EXE_TX CARPETA_TEMPORAL
El emisor es el de fldigi (tests/olivia_tx.cpp). SNR en 2500 Hz."""
import difflib, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
rx, tx, tmp = sys.argv[1], sys.argv[2], Path(sys.argv[3]); tmp.mkdir(parents=True, exist_ok=True)
FS, T = 12000, "CQ CQ DE EA2OY EA2OY JESUS IN NAVARRA PSE K"
MODOS = [("8", "250", 0), ("16", "500", 0), ("32", "1000", 0), ("8", "500", 0), ("16", "1000", 0), ("4", "250", 0), ("64", "2000", 0), ("4", "250", 1), ("8", "250", 1)]


def caso(m, snr=None, hz=0.0, ppm=0, minimo=0.97, desv=0.0):
    k = f"{m}_{snr}_{hz}_{ppm}"; f = tmp / f"{k}.raw"
    t, w, c = MODOS[m]
    if snr is not False:
        subprocess.run([tx, t, w, str(c), T, str(f)], check=True); x = np.fromfile(f, float)
        x /= np.sqrt((x ** 2).mean())
        if hz or desv:                                                     # desplaza en frecuencia
            X = np.fft.fft(x); X[len(x) // 2:] = 0; n = np.arange(len(x)) / FS
            x = 2 * np.real(np.fft.ifft(X) * np.exp(2j * np.pi * (hz * n + desv * n * n / 2 / n[-1])))
        if ppm: x = np.interp(np.arange(int(len(x) / (1 + ppm / 1e6))) * (1 + ppm / 1e6), np.arange(len(x)), x)
        x = np.concatenate([np.zeros(FS * 3 + 1234), x, np.zeros(FS * 9)])
    else: x = np.zeros(FS * 240)
    if snr is not None: x = x * 10 ** ((snr or 0) / 20) + np.random.default_rng(4).normal(size=len(x)) * np.sqrt(FS / 2 / 2500)
    else: x = x + np.random.default_rng(4).normal(size=len(x)) * 0.03
    (np.clip(x * 0.05, -1, 1) * 32767).astype("<i2").tofile(f)
    p = subprocess.run([rx, str(m), str(f)], capture_output=True); f.unlink()
    o, e = p.stdout.decode("latin1"), p.stderr.decode()
    if snr is False: return len(o) <= 6, f"{'CON' if c else 'OL'} {t}/{w} solo ruido 240 s: {len(o)} caracteres {o!r}"
    q = difflib.SequenceMatcher(None, T, o, False).ratio()
    return q >= minimo and abs(int(e.split()[0]) - 1500 - hz) <= max(20, int(w) / int(t)), f"{'CON' if c else 'OL'} {t}/{w} SNR {snr} desvio {hz} Hz +{desv} reloj {ppm}: {100 * q:.0f} %  {e.strip()}" + ("" if q >= minimo else f"  {o!r}")


casos = [lambda m=m: caso(m, hz=(0, 37, -90, 55, -20, 13, 5, -70, 110)[m]) for m in range(9)]
casos += [lambda m=m, s=s, q=q: caso(m, s, 21.0, minimo=q) for m, s, q in ((2, -9, .97), (2, -11, .97), (2, -13, 0), (1, -11, .97), (1, -13, 0), (0, -11, .97), (0, -13, 0), (7, -7, .9), (7, -9, 0))]
casos += [lambda: caso(2, -5, 10, 150), lambda: caso(0, -5, -30, -150), lambda: caso(0, 0, 0, desv=12.0)]
casos += [lambda m=m: caso(m, False) for m in (0, 1, 2, 7)]
with ThreadPoolExecutor(6) as ex: res = list(ex.map(lambda f: f(), casos))
for ok, t in res: print("PASS" if ok else "FAIL", t)
mal = sum(not ok for ok, _ in res); print("RESULTADO:", "PASS" if not mal else f"FAIL ({mal})"); sys.exit(bool(mal))
