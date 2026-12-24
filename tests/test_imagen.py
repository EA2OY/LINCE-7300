# SPDX-License-Identifier: GPL-3.0-only
"""Prueba los receptores SSTV y WEFAX en el PC. SSTV: emisor ajeno (pySSTV); fax: emisor propio de aqui.
    base/venv/Scripts/python tests/test_imagen.py EJECUTABLE CARPETA_TEMPORAL"""
import subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image
from imagen_senal import FS, carta, error, error_mapa, fax_audio, mapa, modos, sstv_audio
exe, tmp = sys.argv[1], Path(sys.argv[2]); tmp.mkdir(parents=True, exist_ok=True)

def corre(modo, x, nombre):
    x = np.concatenate([np.zeros(6000), x, np.zeros(9000)])
    raw = tmp / f"{nombre}.raw"; sal = tmp / f"{nombre}.pnm"
    (np.clip(x * 0.25, -1, 1) * 32767).astype("<i2").tofile(raw)
    o = subprocess.run([exe, modo, str(raw), str(sal)], capture_output=True, text=True).stdout.strip()
    raw.unlink()
    try: im = Image.open(sal); im.load()
    except Exception: im = None
    if im: im.save(tmp / f"{nombre}.png")
    return o, im


def sstv(nombre, snr=None, ppm=0):
    cl = modos[nombre]
    if cl is None: return f"{nombre}: pySSTV no lo tiene", None
    im = carta(cl.WIDTH, cl.HEIGHT)
    o, r = corre("sstv", sstv_audio(nombre, im, snr, ppm), f"{nombre.replace(' ', '')}_{snr}_{ppm}")
    if r: r = r.resize(im.size, Image.BOX)    # pySSTV emite Martin M2 con 160 puntos por linea
    e = error(r, im) if r else 999
    ok = nombre in o and e < (14 if snr is None else 32)
    return f"{nombre:11} SNR {snr} ppm {ppm}: error medio {e:5.1f}/255  {o}", ok


def fax(lpm, blanco, snr=None, ppm=0, lineas=220):
    im = mapa(lineas)
    o, r = corre(f"fax{lpm}", fax_audio(lpm, im, blanco, snr, ppm), f"fax{lpm}_{'b' if blanco else 'n'}_{snr}_{ppm}")
    e, mejor = error_mapa(r, im, True)
    ok = e < (16 if snr is None else 30 if snr > 5 else 45) and "parada 1" in o
    return f"FAX {lpm} pulso {'blanco' if blanco else 'negro '} SNR {snr} ppm {ppm}: error medio {e:5.1f}/255 (desfase {mejor})  {o}", ok


casos = [(sstv, (m,)) for m in modos] + [(sstv, ("Martin M1", 10)), (sstv, ("PD 120", 15)), (sstv, ("PD 180", None, 300)), (sstv, ("Scottie S1", None, -300)),
         (sstv, ("Robot 36", 15))] + [(fax, (l, b)) for l in (120, 90, 60) for b in (True, False)] + [(fax, (120, True, 10)), (fax, (120, True, None, 200)), (fax, (120, True, 5, -200)), (fax, (60, False, 5, 100))]
with ThreadPoolExecutor(6) as ex:
    res = list(ex.map(lambda c: c[0](*c[1]), casos))
mal = 0
for t, ok in res:
    print("PASS" if ok else "----" if ok is None else "FAIL", t); mal += ok is not None and not ok
print("RESULTADO:", "PASS" if not mal else f"FAIL ({mal})")
sys.exit(bool(mal))
