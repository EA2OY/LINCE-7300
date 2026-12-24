# SPDX-License-Identifier: GPL-3.0-only
"""Senales para probar SSTV (emisor ajeno, pySSTV) y fax (emisor propio)."""
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
import pysstv.color as C
FS = 12000


def carta(w, h):
    im = Image.new("RGB", (w, h))
    y, x = np.mgrid[0:h, 0:w]
    a = np.stack([255 * x / w, 255 * y / h, 255 * (1 - x / w)], -1).astype(np.uint8)
    im = Image.fromarray(a); d = ImageDraw.Draw(im)
    for i, c in enumerate(["white", "yellow", "cyan", "lime", "magenta", "red", "blue", "black"]):
        d.rectangle([w * i // 8, 0, w * (i + 1) // 8 - 1, h // 5], fill=c)
    d.ellipse([w // 3, h // 3, 2 * w // 3, 5 * h // 6], outline="white", width=4)
    d.text((w // 10, h // 2), "EA2OY 7300", fill="black", font_size=h // 9)
    return im


def fase_audio(frec):                              # frecuencia por muestra -> audio
    return np.sin(2 * np.pi * np.cumsum(frec) / FS)


def ruido(x, snr, sem):                      # SNR en 2500 Hz
    if snr is None: return x
    r = np.random.default_rng(sem).normal(size=len(x)) * np.sqrt(0.5 / 10 ** (snr / 10) * (FS / 2) / 2500)
    return x + r


def desde_tonos(tonos, ppm=0):
    """(Hz, ms) -> audio, con los bordes en su muestra fraccionaria."""
    f, d = np.array(tonos, float).T
    fin = np.cumsum(d) * FS / 1000 * (1 + ppm / 1e6)
    n = int(fin[-1])
    return fase_audio(f[np.minimum(np.searchsorted(fin, np.arange(n), "right"), len(f) - 1)])


def error(a, b):
    a, b = np.asarray(a, float), np.asarray(b, float)
    if a.shape != b.shape: return 999.0
    return float(np.abs(a - b).mean())


class PD50(C.PD90):              # pySSTV no lo trae: el mismo formato con 0,286 ms por punto
    VIS_CODE, PIXEL = 93, 0.286


modos = {"Robot 36": C.Robot36, "Martin M1": C.MartinM1, "Martin M2": C.MartinM2, "Scottie S1": C.ScottieS1,
         "Scottie S2": C.ScottieS2, "Scottie DX": C.ScottieDX, "PD 50": PD50, "PD 90": C.PD90, "PD 120": C.PD120,
         "PD 160": C.PD160, "PD 180": C.PD180, "PD 240": C.PD240, "PD 290": C.PD290, "SC2-180": C.WraaseSC2180}


def sstv_audio(nombre, im, snr=None, ppm=0):
    g = modos[nombre](im, FS, 16); g.vox_enabled = False
    return ruido(desde_tonos(list(g.gen_freq_bits()), ppm), snr, 5)


def mapa(lineas, w=1810):
    im = Image.new("L", (w, lineas), 255); d = ImageDraw.Draw(im)
    for k in range(6): d.ellipse([200 * k + 60, 20, 200 * k + 420, 190], outline=0, width=5)
    d.text((300, 60 if lineas > 100 else 2), "METEO EA2OY 1013 hPa", fill=0, font_size=60 if lineas > 100 else lineas * 3 // 4)
    d.rectangle([0, 0, w - 1, lineas - 1], outline=0, width=6)
    return im.filter(ImageFilter.GaussianBlur(1))


def fax_audio(lpm, im, blanco, snr=None, ppm=0, fase=40, tono=5, parada=5, giro=0.0):
    """tono de inicio 300 Hz, lineas de fase (pulso blanco o negro), mapa y parada 450 Hz"""
    w, lineas = im.size
    T = FS * 60 / lpm * (1 + ppm / 1e6)
    alterna = lambda hz, s: np.where((np.arange(int(s * FS)) * hz * 2 // FS) % 2, 2300.0, 1500.0)
    n = np.arange(int(fase * T))
    a = np.asarray(im, float)
    k = np.arange(len(n), len(n) + int(lineas * T)) - len(n) + giro * T
    img = 1500 + 800 * a[np.minimum((k / T).astype(int), lineas - 1), np.minimum(((k / T) % 1 * w).astype(int), w - 1)] / 255
    f = np.concatenate([alterna(300, tono), np.where((((n / T) % 1) < 0.05) == blanco, 2300.0, 1500.0), img, alterna(450, parada)])
    return ruido(fase_audio(f), snr, 6)


def error_lineas(r, im):
    """como error_mapa, pero cada linea puede ir corrida hasta 60 puntos: huecos de audio, no fallos de imagen"""
    R, a = np.asarray(r.convert("L"), float), np.asarray(im, float)
    return float(np.mean([min(np.abs(np.roll(l, k) - m).mean() for k in range(-60, 61, 2)) for l, m in zip(R[1:-1], a[1:-1])]))


def error_mapa(r, im, detalle=False):
    a, e, mejor = np.asarray(im, float), 999, None
    lineas = len(a)
    if r and r.size[1] > lineas // 2:        # la primera linea puede variar en una o dos
        R = np.asarray(r.convert("L"), float)
        for k in range(-3, 4):
            m = min(lineas, len(R) + k) - max(0, k)
            v = np.abs(R[max(0, -k):max(0, -k) + m - 3] - a[max(0, k):max(0, k) + m - 3]).mean()
            if v < e: e, mejor = v, k
    return (e, mejor) if detalle else e
