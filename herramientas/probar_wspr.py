# SPDX-License-Identifier: GPL-2.0-only
"""La app WSPR en la IC-7300 emulada.
    base/venv/Scripts/python herramientas/probar_wspr.py wspr|calibra [carpeta_compilacion]
wspr: un turno entero con cuatro estaciones (WSPRTX = ejecutable de tests/wspr_simbolos.c) hasta WSPR.TXT.
calibra: una portadora patron con error conocido (dial 14100 -> se finge un dial de 14995 kHz)."""
import os, subprocess, sys
from pathlib import Path
from radio_app import Radio, np
caso, out = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else "work/out")
FS = 12000
r = Radio("WSPR.ICM", "ws_turns", f"wspr_{caso}", out, [("IC-7300/LINCE.SET", b"lang=es\r\nmycall=EA2OY\r\nmygrid=IN91\r\n")])
r.espera("wspr.ready", 8000)
mal = []


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def senal(call, grid, dbm, hz, snr, dt=0.0):
    s = np.array([int(c) for c in subprocess.run([os.environ["WSPRTX"], call, grid, str(dbm)], capture_output=True, text=True, check=True).stdout])
    x = np.sin(2 * np.pi * np.cumsum(hz + (np.repeat(s, 8192) - 1.5) * FS / 8192) / FS) * np.sqrt(2) * 10 ** (snr / 20)
    return np.concatenate([np.zeros(int((1 + dt) * FS)), x, np.zeros(FS * 12)])[:FS * 121]


debe(r.var("ws_mem_ok") == 1, "hay memoria")
if caso == "wspr":
    L = [("EA1ABC", "IN73", 37, 1433, -5), ("G4XYZ", "IO91", 23, 1475, -18), ("K1ABC", "FN42", 33, 1520, -23), ("JA1AAA", "PM95", 40, 1560, -12)]
    y = sum(senal(*l, dt=i * 0.4) for i, l in enumerate(L)) + np.random.default_rng(9).normal(size=FS * 121) * np.sqrt(FS / 2 / 2500)
    r.toca(445, 258); r.ms(900); r.toca(100, 60); r.ms(900); r.toca(400, 100); r.ms(1200)       # 20 M: 14095,6
    r.pon_hora(5, 11, 58); r.ms(300)
    debe(r.var("ws_state") == 0, "espera al minuto par")
    r.suena(y, 0.03, 1700)
    r.ms(5000); r.foto("1_oye"); debe(r.var("ws_state") == 1, "empieza en el minuto par")
    for i in range(12): r.ms(10000); r.paso("turno", r.var("sec_in"), "s; muestras", "perdidas", r.var("ws_lost"))
    r.espera("wspr.decode_ms", 60000); r.ms(1500); r.foto("2_lista")
    s = r.fs().read_file("IC-7300/WSPR.TXT").decode(); print(s)
    for c, g, p, hz, snr in L:
        f = [l.split() for l in s.splitlines() if f" {c} {g} {p} " in l]
        debe(len(f) == 1 and abs(float(f[0][3]) - (14.0956 + hz / 1e6)) < 3e-6 and abs(int(f[0][2]) - snr) <= 3, f"{c}: {f}")
    debe(len(s.splitlines()) == len(L), "nada de mas")
    r.toca(445, 258); r.ms(900); r.toca(350, 180); r.ms(1200); r.toca(400, 240); r.ms(1500); r.foto("3_resumen")
    v = r.mem("res", 11 * 24)[5 * 24:6 * 24]; r.paso(v); debe(v[0] == 4 and b"JA1AAA" in v, "resumen: cuatro en 20 M, la mas lejana de Japon")
    debe(r.var("ws_state") == 1, "ya oye el turno siguiente"); r.paso("ms de descifrado en el emulador", r.var("ws_decode_ms"))
else:
    r.toca(60, 258); r.ms(700); r.toca(240, 45); r.ms(1500); r.foto("1_ayuda"); debe(r.var("ws_cal") == 1 and r.var("cal_ref") == 0, "sin patron cerca, explica que hacer")
    a = (r.M["refs"] + r.u32(r.R["ic__mod_delta"])) & 0xFFFFFFFF     # se anade "un patron" a 1 kHz del dial del emulador
    r.m.uc.mem_write(a, (14101000).to_bytes(4, "little"))
    t = np.arange(FS * 30) / FS
    r.suena(np.sin(2 * np.pi * 1007.35 * t) + np.random.default_rng(2).normal(size=len(t)) * 0.3, 0.05)
    r.m.uc.mem_write((r.M["dial"] + r.u32(r.R["ic__mod_delta"])) & 0xFFFFFFFF, b"\0\0\0\0")
    r.ms(13500); r.foto("2_medida")
    e = r.var("cal_mhz", True); debe(r.var("cal_ok") == 1 and abs(e - 7350) <= 60, f"error medido {e / 1000} Hz (7,35), {r.var('cal_ppb', True)} ppb, {r.var('cal_db', True)} dB")
r.paso(" ".join(l for l in r.log().split() if "wspr" in l))
print("RESULTADO:", caso, "PASS" if not mal else f"FAIL {mal}")
sys.exit(bool(mal))
