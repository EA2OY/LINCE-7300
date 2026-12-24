# SPDX-License-Identifier: GPL-2.0-only
"""La app TEXTO (CW / Olivia) en la IC-7300 emulada, hasta el archivo de la SD.
    base/venv/Scripts/python herramientas/probar_texto.py cw|olivia [carpeta_compilacion]
cw: cuatro estaciones a la vez. olivia: 8/500 del emisor de fldigi (OLVTX = ejecutable de tests/olivia_tx.cpp)."""
import difflib, os, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests"))
import cw_senal as C
from radio_app import Radio, np
caso, out = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else "work/out")
r = Radio("TEXTO.ICM", "tx_saved", f"texto_{caso}", out, [("IC-7300/TEXTO.SET", b"mode=OL8500\r\n")] if caso == "olivia" else [])
r.pon_hora(8, 30); r.espera("texto.ready", 8000); r.ms(500); r.foto("1_app")
mal = []


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


debe(r.var("tx_mem_ok") == 1, "hay memoria")
if caso == "cw":
    t = ["CQ CQ DE EA2OY EA2OY K", "TEST EA1ABC EA1ABC TEST", "DL5XYZ 5NN 14 14 TU", "QRL? DE LZ2XX LZ2XX K"]
    x = C.mezcla([(0.5, 12, C.cw(t[0], 25, 600)), (1, 8, C.cw(t[1], 28, 900)), (0, 5, C.cw(t[2], 22, 1400, 0.05)), (1.5, 15, C.cw(t[3], 32, 2100))])
    dur = r.suena(x[:-4 * C.FS] * 4, 1.0)
    r.ms(int(dur) - 6500); r.foto("2_recibiendo"); r.ms(6500); archivo = "CW.TXT"
else:
    f = r.dest / "tx.f64"; t = ["CQ DE EA2OY EA2OY PSE K "]
    subprocess.run([os.environ["OLVTX"], "8", "500", "0", t[0], str(f)], check=True); x = np.fromfile(f, float); f.unlink()
    dur = r.suena(np.concatenate([x, np.zeros(3 * C.FS)])); r.ms(int(dur * 0.95)); r.foto("2_recibiendo"); r.ms(3000); archivo = "OLIVIA.TXT"
r.tecla(13, 6, 1500, 500); r.toca(200, 50); r.paso("retraso del hilo", r.var("wr") - r.var("rd"), "muestras"); r.espera("texto.saved", 15000); r.ms(500)
debe(r.var("tx_on") == 0, "cerrada desde la lista")
for i in range(20):                         # la radio asienta el directorio de la SD un poco despues de cerrar
    try: s = r.fs().read_file("IC-7300/" + archivo).decode("latin1")
    except Exception as e: s = repr(e)
    if t[0][:8] in s: break
    r.ms(500)
r.paso("en la SD tras", 500 * i, "ms")
print(s)
for q in t:
    m = max((difflib.SequenceMatcher(None, q.replace(" ", ""), l.split(" ppm  ")[-1].replace(" ", ""), False).ratio() for l in s.splitlines()), default=0)
    debe(m > 0.8, f"{q}: {100 * m:.0f} %")
debe(r.var("tx_lost") == 0 and r.var("tx_file_err") == 0, "sin audio perdido ni errores de SD")
r.paso(" ".join(l for l in r.log().split() if "texto" in l))
if caso == "olivia": debe(any(f"  {hz} Hz  OL 8/500" in s for hz in range(1484, 1517)), "tono anotado en el archivo")
print("RESULTADO:", caso, "PASS" if not mal else f"FAIL {mal}")
sys.exit(bool(mal))
