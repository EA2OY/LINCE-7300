# SPDX-License-Identifier: GPL-3.0-only
"""base/venv/Scripts/python tests/test_emisores.py EMISOR OLIVIA_RX TEST_OLIVIA TEST_IMAGEN TEST_WSPR CARPETA
Lo que transmiten las apps, descifrado por programas ajenos donde los hay (fldigi) y por nuestros receptores."""
import subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent))
from imagen_senal import carta, error, modos
emi, fldigi, olv, img, wsp = sys.argv[1:6]; tmp = Path(sys.argv[6]); tmp.mkdir(parents=True, exist_ok=True)


def corre(*a): return subprocess.run([str(x) for x in a], capture_output=True)


def a12(f, g, snr=None, antes=0.5, despues=1.0, total=None):
    """8 kHz -> 12 kHz, con ruido (SNR en 2500 Hz)"""
    x = np.fromfile(f, "<i2") / 32768; x = np.concatenate([x, np.zeros(-len(x) % 8000)])
    X = np.fft.rfft(x); y = np.fft.irfft(np.concatenate([X, np.zeros(len(x) * 3 // 4 + 1 - len(X))]), len(x) * 3 // 2) * 1.5
    y = np.concatenate([np.zeros(int(antes * 12000)), y, np.zeros(int(despues * 12000))])
    if snr is not None: y = y * 10 ** (snr / 20) * 0.2 / (0.5 / 2 ** .5) * 2 ** .5 / 2 ** .5 + np.random.default_rng(1).normal(size=len(y)) * 0.2 * (6000 / 2500) ** .5
    if total: y = np.concatenate([y, np.zeros(max(0, total * 12000 - len(y)))])[:total * 12000]
    (np.clip(y * (0.25 if snr is not None else 1), -1, 1) * 32767).astype("<i2").tofile(g)


OL = [("8", "250", 0), ("16", "500", 0), ("32", "1000", 0), ("8", "500", 0), ("16", "1000", 0), ("4", "250", 0), ("64", "2000", 0), ("4", "250", 1), ("8", "250", 1)]
T = "CQ CQ DE EA2OY EA2OY PSE K 73 599 IN91"


def olivia(m, centro=1500):
    f, g = tmp / f"o{m}{centro}.s16", tmp / f"o{m}{centro}.12k"
    t, w, c = OL[m]; info = corre(emi, "olivia", m, centro, T, f).stdout.decode().strip()
    a = corre(fldigi, t, w, c, f).stdout.decode("latin1") if centro == 1500 else T
    a12(f, g, None, 2, 12); b = corre(olv, m, g).stdout.decode("latin1")
    f.unlink(); g.unlink()
    return T in a and T in b, f"{'CON' if c else 'OL'} {t}/{w} en {centro} Hz: fldigi {'bien' if T in a else repr(a)}, la app {'bien' if T in b else repr(b)}  {info}"


NOM = ["Robot 36", "Robot 72", "Martin M1", "Martin M2", "Scottie S1", "Scottie S2", "PD 90", "PD 120", "PD 50", "PD 160", "PD 180", "PD 240", "PD 290", "Scottie DX", "SC2-180"]
ENVIA = carta(320, 256)


def sstv(k):
    n = NOM[k]; f, g, p, s = (tmp / f"s{k}.{e}" for e in ("s16", "12k", "rgb", "ppm"))
    p.write_bytes(ENVIA.tobytes()); info = corre(emi, "sstv", k, 256, p, f).stdout.decode().strip()
    det = ""
    if n in modos and n != "Martin M2":            # frecuencia a cada instante, contra pySSTV (Martin M2: usa la mitad de puntos)
        cl = modos[n]; im = ENVIA.crop((0, 8, 320, 248)) if cl.HEIGHT == 240 else ENVIA
        gen = cl(im.resize((cl.WIDTH, cl.HEIGHT), Image.NEAREST), 8000, 16); gen.vox_enabled = False
        F, D = np.array(list(gen.gen_freq_bits()), float).T
        if "Scottie" in n:                          # el pulso inicial de la especificacion (Barber); pySSTV no lo emite
            i = int(np.searchsorted(np.cumsum(D), 909.9)) + 1; F, D = np.insert(F, i, 1200), np.insert(D, i, 9.0)
        fin = np.cumsum(D)
        x = np.fromfile(f, "<i2").astype(float); X = np.fft.fft(x); X[len(x) // 2:] = 0
        fr = np.angle((z := np.fft.ifft(X))[1:] * np.conj(z[:-1])) * 8000 / 2 / np.pi
        t = (np.arange(len(fr)) + 1.0) / 8; ref = F[np.minimum(np.searchsorted(fin, t, "right"), len(F) - 1)]
        sinc = (ref == 1200) & (np.roll(ref, 12) == 1200) & (np.roll(ref, -12) == 1200)      # centro de los pulsos
        e1, e2 = np.abs(fr - ref)[sinc].mean(), np.median(np.abs(fr - ref)); dt = fin[-1] - len(x) / 8
        det = f"contra pySSTV: pulsos {e1:.0f} Hz, mediana {e2:.0f} Hz, duracion {dt:+.1f} ms"
        bien = e1 < 25 and e2 < 25 and abs(dt) < 2
    else: bien = True
    a12(f, g); o = corre(img, "sstv", g, s).stdout.decode().strip()
    try: r = Image.open(s); r.load()
    except Exception: return False, f"{n}: sin imagen {o}"
    q = ENVIA.crop((0, 8, 320, 248)) if r.size[1] == 240 else ENVIA
    e = error(r.resize(q.size, Image.BOX), q); r.save(tmp / f"tx_{n.replace(' ', '')}.png")
    for z_ in (f, g, p, s): z_.unlink()
    return bien and n in o and e < 14, f"{n:11} error {e:4.1f}/255  {det}  {info}"


def wspr(call, grid, dbm, hz, snr):
    f, g = tmp / f"w{call}.s16", tmp / f"w{call}.12k"
    corre(emi, "wspr", call, grid, dbm, hz, f); a12(f, g, snr, 0, 0, 120); r = corre(wsp, g).stdout.decode().split()
    f.unlink(); g.unlink()
    return r[:3] == [call, grid, str(dbm)] and abs(float(r[5]) - hz) < 1, f"WSPR {call} a {snr} dB: {r}"


casos = [lambda m=m: olivia(m) for m in range(9)] + [lambda: olivia(0, 1290), lambda: olivia(2, 1690)] + [lambda k=k: sstv(k) for k in range(15)]
casos += [lambda a=a: wspr(*a) for a in (("EA2OY", "IN91", 37, 1500, -10), ("K1ABC", "FN42", 33, 1433.3, -22), ("9A1CC", "JN75", 0, 1587, -20))]
with ThreadPoolExecutor(8) as ex: res = list(ex.map(lambda f: f(), casos))
for ok, t in res: print("PASS" if ok else "FAIL", t)
mal = sum(not ok for ok, _ in res); print("RESULTADO:", "PASS" if not mal else f"FAIL ({mal})"); sys.exit(bool(mal))
