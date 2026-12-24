# SPDX-License-Identifier: GPL-3.0-only
"""base/venv/Scripts/python tests/test_cw.py EJECUTABLE CARPETA_TEMPORAL"""
import difflib, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from cw_senal import FS, cw, mezcla, np
exe, tmp = sys.argv[1], Path(sys.argv[2]); tmp.mkdir(parents=True, exist_ok=True)
T = "CQ CQ DE EA2OY EA2OY K = R UR RST 599 NAME JESUS QTH NAVARRA = HW? 73 TU"
T2 = "TEST EA1ABC 5NN 14 QRZ? DL5XYZ 5NN 230 TU LZ2/ON4KST QSL VIA BURO GL"


def oye(nombre, x):
    f = tmp / f"{nombre}.raw"; (np.clip(x, -1, 1) * 32767).astype("<i2").tofile(f)
    o = subprocess.run([exe, str(f)], capture_output=True, text=True).stdout; f.unlink()
    d = {}
    for l in o.splitlines():
        c, hz, wpm, t = l.split("|", 3); d.setdefault(int(c), []).append((int(hz), int(wpm), t))
    return [(v[-1][0], v[-1][1], " ".join(t for _, _, t in v)) for v in d.values()]


def igual(a, b):
    return difflib.SequenceMatcher(None, a.replace(" ", ""), b.replace(" ", "").replace("<BT>", "="), False).ratio()


def caso(nombre, partes, minimo, basura=0):
    """partes: (inicio, snr, texto, wpm, hz, vaiven, qsb)"""
    r = oye(nombre, mezcla([(a, s, cw(t, w, h, v, q, i + 1)) for i, (a, s, t, w, h, v, q) in enumerate(partes)]))
    ok, txt, libres = True, [], list(r)
    for a, s, t, w, h, v, q in partes:
        c = [x for x in libres if abs(x[0] - h) < 40]
        m = max(c, key=lambda x: igual(t, x[2]), default=None)
        e = igual(t, m[2]) if m else 0
        for x in c: libres.remove(x)
        ok &= e >= minimo
        txt.append(f"{h} Hz {w} ppm {s:+} dB: {100 * e:.0f} % (dice {m[1] if m else '-'} ppm)")
    malas = sum(len(x[2]) for x in libres); ok &= malas <= basura
    return ok, f"{nombre}: " + "; ".join(txt) + f"; basura {malas}" + ("" if ok else f"\n      {r}")


def nada(nombre, x, tope):
    r = oye(nombre, x); n = sum(len(t) for _, _, t in r)
    return n <= tope, f"{nombre}: {n} caracteres falsos {r if n > tope else ''}"


L = np.arange(60 * FS) / FS
casos = [lambda w=w: caso(f"limpia{w}", [(1, 10, T if w > 8 else "CQ DE EA2OY K", w, 700, 0, 0)], 0.97) for w in (6, 12, 20, 30, 45)]
casos += [lambda s=s, m=m: caso(f"debil{s}", [(1, s, T, 20, 850, 0, 0)], m) for s, m in ((-3, 0.95), (-6, 0.9), (-8, 0.75))]
def filtrado(x):                            # filtro CW de 500 Hz de la radio
    F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / FS); F[(f < 350) | (f > 850)] *= 0.001
    return np.fft.irfft(F, len(x))


def filtro():
    r = oye("filtro", filtrado(mezcla([(1, 5, cw(T, 22, 600))]))); n = max((igual(T, t[2]) for t in r), default=0)
    return n > 0.93 and len(r) == 1, f"con filtro de 500 Hz: {100 * n:.0f} % {'' if len(r) == 1 else r}"


def vuelve():
    """contesta otra estacion casi en el mismo tono: el texto sale entero, en la misma fila o en otra"""
    a, b = "CQ DE EA2OY K", "EA2OY DE EA1ABC KN"
    r = oye("vuelve", mezcla([(1, 8, cw(a, 20, 700, 0, 0, 1)), (35, 8, cw(b, 25, 710, 0, 0, 2))]))
    t = " ".join(x[2] for x in r).replace("<KN>", "KN"); n = igual(a + " " + b, t)
    return n > 0.95, f"vuelve: {100 * n:.0f} % {t}"


casos += [filtro, lambda: nada("ruido filtrado", filtrado(mezcla([(0, 0, np.zeros(120 * FS))])), 6), lambda: caso("mano", [(1, 6, T, 18, 600, 0.12, 0)], 0.9), lambda: caso("desvanece", [(1, 8, T + " " + T2, 22, 1000, 0.05, 0.85)], 0.85),
          lambda: caso("seis", [(1, 10, T, 20, 400, 0, 0), (2, 5, T2, 26, 700, 0, 0), (0, 0, T, 15, 1050, 0.05, 0), (4, 15, T2, 32, 1500, 0, 0),
                                (3, 3, T, 24, 2000, 0, 0), (2, 8, T2, 18, 2600, 0.05, 0)], 0.93),
          lambda: caso("vecinas", [(1, 5, T, 20, 700, 0, 0), (2, 5, T2, 25, 800, 0, 0)], 0.93),
          lambda: caso("vecina fuerte", [(1, 0, T, 20, 700, 0, 0), (1.5, 18, T2, 25, 900, 0, 0)], 0.85),
          vuelve,
          lambda: nada("ruido", mezcla([(0, 0, np.zeros(120 * FS))]), 6), lambda: nada("portadora", mezcla([(0, 10, np.sin(2 * np.pi * 900 * L))]), 3)]
with ThreadPoolExecutor(6) as ex:
    res = list(ex.map(lambda f: f(), casos))
for ok, t in res: print("PASS" if ok else "FAIL", t)
mal = sum(not ok for ok, _ in res); print("RESULTADO:", "PASS" if not mal else f"FAIL ({mal})"); sys.exit(bool(mal))
