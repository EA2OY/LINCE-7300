# SPDX-License-Identifier: GPL-2.0-only
"""SELCAL, CHU y WWV con senales hechas aqui desde las normas.  base/venv/Scripts/python tests/test_reloj_selcal.py"""
import subprocess, sys
from pathlib import Path
import numpy as np
R = Path(__file__).resolve().parents[1]; W = R / "work/pc"; W.mkdir(parents=True, exist_ok=True); E = W / "test_reloj_selcal.exe"
rng = np.random.default_rng(5); FS = 8000
LET = "ATBUCVDWEXFYGZH1J2K3L4M5P6Q7R8S9"; TON = {c: 10 ** (2.495 + .0225 * i) for i, c in enumerate(LET)}
def selcal(cod, corr=0, fs=FS, dur=1.0, hueco=.2, twist=1.0):
    t = np.arange(int(dur * fs)) / fs; p = lambda a, b: .5 * np.sin(2 * np.pi * (TON[a] + corr) * t) + .5 * twist * np.sin(2 * np.pi * (TON[b] + corr) * t + 1)
    return np.concatenate([p(*cod[:2]), np.zeros(int(hueco * fs)), p(*cod[2:])])
def chu(dia, h, m, seg, ano=2026, fs=FS):
    """un segundo entero de CHU, 31 a 39"""
    x = np.zeros(fs); n = np.arange(fs) / fs
    d = f"6{dia:03d}{h:02d}{m:02d}{seg:02d}" if seg > 31 else f"02{ano:04d}3700"
    b = [int(d[i]) | int(d[i + 1]) << 4 for i in range(0, 10, 2)]; b += b if seg > 31 else [v ^ 255 for v in b]
    B = "".join("0" + "".join(str(v >> i & 1) for i in range(8)) + "11" for v in b); t0 = .5 - len(B) / 300
    f = np.full(fs, 2225.); 
    for i, c in enumerate(B): f[(n >= t0 + i / 300) & (n < t0 + (i + 1) / 300)] = 2225. if c == "1" else 2025.
    x = np.sin(2 * np.pi * np.cumsum(f) / fs) * ((n >= .01) & (n < .5)); x[:fs // 100] = np.sin(2 * np.pi * 1000 * n[:fs // 100]); return x
def wwv(dia, h, m, ano=2026, fs=FS, golpe=1000):
    """un minuto entero de WWV: golpes, tono de 500 y codigo en 100 Hz"""
    b = [0] * 60; pon = lambda s, v, n: [b.__setitem__(s + i, v >> i & 1) for i in range(n)]
    pon(4, ano % 10, 4); pon(51, ano // 10 % 10, 4); pon(10, m % 10, 4); pon(15, m // 10, 3); pon(20, h % 10, 4); pon(25, h // 10, 2); pon(30, dia % 10, 4); pon(35, dia // 10 % 10, 4); pon(40, dia // 100, 2); b[50] = b[56] = 1
    for s in range(9, 60, 10): b[s] = 2
    n = np.arange(60 * fs) / fs; q = n % 1; s = n.astype(int); du = np.array([.17, .47, .77])[np.array(b)][s]
    a = np.where(q < .03, 0, np.where(q < .03 + du, .18, .03)); a[s == 0] = 0
    x = a * np.sin(2 * np.pi * 100 * n) + np.where((q > .04) & (q < .99) & (s < 45) & (s > 0), .5, 0) * np.sin(2 * np.pi * 500 * n)
    return x + np.where((q < np.where(s == 0, .8, .005)) & (s != 29) & (s != 59), 1, 0) * np.sin(2 * np.pi * golpe * q)
if __name__ == "__main__":
    subprocess.run([sys.executable, "-m", "ziglang", "cc", "-O2", str(R / "tests/test_reloj_selcal.c"), str(R / "mods/selcal/src/selcal.c"), str(R / "mods/reloj/src/horaria.c"), "-o", str(E)], check=True)
    mal = 0
    def debe(c, t):
        global mal; print("bien:" if c else "MAL:", t); mal += not c
    def pasa(q, x, snr=None, k=.3):
        if snr is not None: x = x + rng.normal(size=len(x)) * np.sqrt(.25 / 10 ** (snr / 10) / (2500 / 4000))      # frente a una senal de potencia 0,25, en 2,5 kHz
        r = subprocess.run([str(E), q], input=(np.clip(x * k, -1, 1) * 32767).astype("<i2").tobytes(), capture_output=True); return [l.split() for l in r.stdout.decode().splitlines()], r.stderr.decode().strip()
    C16, C32 = LET[::2], LET
    def codigo(al):
        while True:
            c = [al[i] for i in rng.choice(len(al), 4, replace=False)]; p = sorted(c[:2], key=LET.index) + sorted(c[2:], key=LET.index)
            if len(set(p)) == 4: return "".join(p)
    for al, nom in ((C16, "16 tonos"), (C32, "32 tonos")):
        for snr, pide, corr in ((20, 38, 0), (3, 36, 0), (0, 28, 0), (15, 34, 8)):
            X, co = [np.zeros(8000)], [codigo(al) for _ in range(40)]
            for c in co: X += [selcal(c, corr * rng.choice([-1, 1]), dur=rng.uniform(.8, 1.2), hueco=rng.uniform(.12, .28), twist=rng.uniform(.6, 1.4)), np.zeros(8000 + int(rng.integers(0, 4000)))]
            q, _ = pasa("selcal", np.concatenate(X), snr); a = sum(c in [z[0] for z in q] for c in co); f = sum(z[0] not in co for z in q); debe(a >= pide and f <= 1, f"SELCAL {nom}, SNR {snr} dB, corrido {corr}: {a} de 40, falsos {f}")
    q, _ = pasa("selcal", np.zeros(8000 * 600), 0); debe(not q, f"SELCAL, diez minutos de ruido: {q}")
    t = np.arange(8000 * 60) / 8000; v = sum(np.sin(2 * np.pi * 130 * k * t + 3 * np.sin(2 * np.pi * 2.3 * t)) / k for k in range(1, 20)) * (np.sin(2 * np.pi * 3 * t) > -.3); q, _ = pasa("selcal", v / 3, 20); debe(not q, f"SELCAL, algo parecido a una voz: {q}")
    for snr in (20, 6):
        x = np.concatenate([np.zeros(3210), *[chu(364, 21, 7, s) for s in range(31, 40)], np.zeros(8000)]); q, i = pasa("hora", x, snr); n = [z for z in q if z[0] == "1"]
        ok = [z for z in n if z[1:5] == ["2026", "364", "21", "7"] and abs(float(z[6]) - 3210 - 8000 * (int(z[5]) - 31)) < 12]; debe(len(ok) >= (8 if snr > 10 else 5) and len(ok) == len(n), f"CHU, SNR {snr} dB: {len(ok)} de 8, error {[round((float(z[6]) - 3210 - 8000 * (int(z[5]) - 31)) / 8, 1) for z in n]} ms; {i}")
    for snr, g in ((15, 1000), (5, 1000), (0, 1000), (15, 1200)):
        d0 = 40000 + 1234; x = np.concatenate([wwv(364, 21, 6)[-d0:], wwv(364, 21, 7, golpe=g), wwv(364, 21, 8, golpe=g), wwv(364, 21, 9, golpe=g), np.zeros(4000)]) if g == 1000 else np.concatenate([np.zeros(d0), wwv(364, 21, 7, golpe=g), wwv(364, 21, 8, golpe=g), wwv(364, 21, 9, golpe=g), np.zeros(4000)])
        q, i = pasa("hora", x, snr); n = [z for z in q if z[0] != "1"]; ok = [z for z in n if z[0] == ("2" if g == 1000 else "3") and z[1:4] == ["2026", "364", "21"] and z[5] == "59" and abs(float(z[6]) - d0 - 480000 * (int(z[4]) - 7) - 59 * 8000) < 40]
        debe(len(ok) >= 2 and len(ok) == len(n), f"WWV {g}, SNR {snr} dB: {len(ok)} de 3; error {[round((float(z[6]) - d0 - 480000 * (int(z[4]) - 7) - 59 * 8000) / 8, 1) for z in n]} ms; {i}")
    q, i = pasa("hora", np.zeros(8000 * 300), 0); debe(not q, f"cinco minutos de ruido: {q} {i}"); sys.exit(bool(mal))
