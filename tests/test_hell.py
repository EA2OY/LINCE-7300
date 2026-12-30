# SPDX-License-Identifier: GPL-2.0-only
"""Feld-Hell: lo que transmite se mide y se lee con un lector hecho aqui, y lo recibido se compara con las letras.  base/venv/Scripts/python tests/test_hell.py"""
import re, subprocess, sys
from pathlib import Path
import numpy as np
R = Path(__file__).resolve().parents[1]; W = R / "work/pc"; W.mkdir(parents=True, exist_ok=True); E = W / "test_hell.exe"
TAB = {m[0]: np.array([[int(k) >> y & 1 for y in range(5)] for k in m[1].split(",")]) for m in re.findall(r"\{ '(.)', \{ ([\d, ]+) \}", (R / "mods/hell/src/letras.h").read_text())}
def molde(c):
    g = np.zeros((7, 7))
    if c in TAB: g[1:6, 1:6] = TAB[c]
    return g
def hell(t, hz, fs=8000, ppm=0):
    """Feld-Hell hecho aqui: 122,5 puntos por segundo"""
    p = np.concatenate([molde(c).ravel() for c in t]); n = np.arange(int(len(p) / 122.5 * fs)); e = p[np.minimum((n / fs * 122.5 * (1 + ppm / 1e6)).astype(int), len(p) - 1)]
    e = np.convolve(e, np.hanning(fs // 245 + 2) / np.hanning(fs // 245 + 2).sum(), "same"); return e * np.sin(2 * np.pi * hz * n / fs)
def lee(g, n):
    """grises (490/s) a letras: prueba los comienzos y se queda con el que mas se parece"""
    AL = list(TAB) + [" "]; M = np.array([molde(c).ravel() for c in AL]); mejor = (1e9, "")
    g = np.concatenate([g / np.percentile(g, 96), np.zeros(400)])
    for d in range(0, 12):
        q = np.add.reduceat(g[d:], np.arange(0, len(g) - d, 4))[: n * 49] / 4; q = np.pad(q, (0, n * 49 - len(q))).reshape(n, 49)
        s = ((q[:, None] - M[None]) ** 2).sum(2); k = s.argmin(1); r = s.min(1).sum()
        if r < mejor[0]: mejor = (r, "".join(AL[i] for i in k))
    return mejor[1]
if __name__ == "__main__":
    subprocess.run([sys.executable, "-m", "ziglang", "cc", "-O2", str(R / "tests/test_hell.c"), str(R / "mods/hell/src/hell.c"), "-o", str(E)], check=True); mal = 0
    def debe(c, t):
        global mal; print("bien:" if c else "MAL:", t); mal += not c
    def rx(x, hz): return np.frombuffer(subprocess.run([str(E), "rx", str(hz)], input=(np.clip(x, -1, 1) * 32767).astype("<i2").tobytes(), capture_output=True).stdout, np.uint8).astype(float)
    T = "CQ CQ DE EA1AAA EA1AAA PSE K 0123456789 THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG"; ig = lambda a: sum(x == y for x, y in zip(a, T)) / len(T); rng = np.random.default_rng(3)
    x = np.frombuffer(subprocess.run([str(E), "tx", T, "1000"], capture_output=True).stdout, "<i2") / 32768
    debe(abs(len(x) / 8000 - len(T) * .4) < .02, f"dura {len(x) / 8000:.2f} s: 2,5 letras por segundo"); F = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; f = np.fft.rfftfreq(len(x), 1 / 8000); debe(F[np.abs(f - 1000) > 400].sum() / F.sum() < 1e-3 and np.abs(x).max() < .7, f"ancho: fuera de 800 Hz, {10 * np.log10(F[np.abs(f - 1000) > 400].sum() / F.sum()):.0f} dB")
    e = np.abs(np.convolve(x * np.exp(-2j * np.pi * 1000 * np.arange(len(x)) / 8000), np.hanning(33) / 17, "same")); p = np.interp(np.arange(len(T) * 196) / 490 * 8000, np.arange(len(e)), e); debe(ig(lee(p, len(T))) == 1, "lo transmitido, leido con otro lector: " + lee(p, len(T))[:28])
    for snr, pide in ((20, 1), (6, .98), (0, .9), (-5, .5)):
        y = hell(T, 1000) * .3; y = y + rng.normal(size=len(y)) * np.sqrt(.045 / 10 ** (snr / 10) / (2500 / 4000)); t = lee(rx(y, 1000), len(T)); debe(ig(t) >= pide, f"SNR {snr} dB (tono seguido): {100 * ig(t):.0f} %  {t[:28]}")
    y = hell(T, 1030) * .3; t = lee(rx(y, 1000), len(T)); debe(ig(t) > .95, f"30 Hz fuera: {100 * ig(t):.0f} %"); sys.exit(bool(mal))
