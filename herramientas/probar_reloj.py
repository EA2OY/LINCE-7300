# SPDX-License-Identifier: GPL-2.0-only
"""RELOJ PATRON en la radio emulada.  base/venv/Scripts/python herramientas/probar_reloj.py chu|wwv [carpeta] [en]"""
import sys
from pathlib import Path
import numpy as np
from radio_app import Radio
import probar_navtex as p
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests")); from test_reloj_selcal import chu, wwv
a = [x for x in sys.argv[1:] if x != "en"]; Q, OUT, EN = a[0], (a[1] if len(a) > 1 else "work/out"), "en" in sys.argv; mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
r = Radio("RELOJ.ICM", "seguro", f"reloj_{Q}" + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmygrid=IN80\r\n")], ruido=200)
r.pon_hora(22, 7, 0); r.espera("reloj.listo", 8000); r.ms(400); r.foto("vacia"); W = Q == "wwv"
r.toca(70 if not W else 345, 17, 90, 1200); debe(r.var("dl_hz") == (3330000 if not W else 10000000) and r.var("dl_modo") == (2 if W else 1), f"frecuencia {r.var('dl_hz')}")
# el reloj de la radio: UTC + 1, y ADEL ms adelantado. La senal empieza en el segundo S0 de las 21:07 UTC
ADEL = 420 if not W else -1300; S0 = 29 if not W else 50
x = np.concatenate([np.zeros(24000)] + [chu(364, 21, 7, s, fs=12000) for s in range(31, 40)] + [np.zeros(12000)]) if not W else np.concatenate([wwv(364, 21, 6, fs=12000)[-120000:], wwv(364, 21, 7, fs=12000), wwv(364, 21, 8, fs=12000), np.zeros(12000)])
if not W: x = x[12000:]; S0 = 30
t0 = r.u32(p.MS); d = r.suena(x, .3, 0); ini = 21 * 3600 + (7 if not W else 6) * 60 + S0; ult = -1; fotos = 0
while r.u32(p.MS) - t0 < d + 700:
    ms = r.u32(p.MS) - t0 + ADEL; s = ini + ms // 1000 + 3600
    if s != ult: ult = s; r.pon_hora(s // 3600, s // 60 % 60, s % 60, 30)
    r.ms(max(1, min(200, 1000 - ms % 1000)))
    if not fotos and r.u32(p.MS) - t0 > d // 2: fotos = 1; r.foto("a_medias")
v = r.var("dif", True); r.foto("resultado"); r.paso(f"tramas {r.var('tramas')}, dif {v} ms, confianza {r.var('seguro')}, golpe, huso {r.var('huso', True)}")
viaje = 19 if not W else 28; debe(r.var("hay_dif") == 1 and abs(v - (ADEL - viaje)) < 40, f"desfase {v} ms; puesto {ADEL} y descontados unos {viaje} de viaje"); debe(r.var("huso", True) == 2, "UTC +1"); debe(r.var("v_dia") & 0xFFFF == 364 and r.var("v_ano") & 0xFFFF == 2026 if not W else True, "dia y ano")
debe(r.var("v_s") // 60 == 21 * 60 + (7 if not W else 8), f"hora {r.var('v_s')}"); r.toca(70, 246, 90, 400); debe(r.var("hay_dif") == 0 and r.var("n_md") == 0, "empezar otra vez"); r.toca(420, 246, 90, 400); r.foto("menu"); r.tecla(14, 4); r.tecla(14, 4); r.ms(2500); debe(r.var("m_on") == 0, "cierra")
print("RESULTADO: RELOJ", Q, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
