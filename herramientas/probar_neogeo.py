# SPDX-License-Identifier: GPL-3.0-only
"""NEOGEO en la radio emulada, con un juego .NEO de cada uno (ninguno va en Git, ni sus fotos).
    probar_neogeo.py JUEGO.neo [salida] [en] [seg=N] [ipt=5]     abre, mide, empieza a jugar, pausa, guarda, carga y sale
Con ipt=5 el emulador va al paso de la radio de verdad (de serie, 12, corre mas que ella)."""
import sys
from pathlib import Path
import radio_app as ra
from radio_app import run7300
J = Path(sys.argv[1]); OUT = next((a for a in sys.argv[2:] if a.startswith("work")), "work/out"); EN = "en" in sys.argv[2:]
IPT = int(next((a[4:] for a in sys.argv[2:] if a.startswith('ipt=')), 5))
SEG = int(next((a[4:] for a in sys.argv[2:] if a.startswith("seg=")), 12))
mal = 0
def debe(si, que):
    global mal
    if not si: mal += 1
    r.paso("bien" if si else "MAL", que)
r = ra.Radio("EMUNEO.ICM", "neo_pag", "neogeo_" + J.stem.replace(" ", "")[:12] + ("_en" if EN else ""), OUT, [("IC-7300/ROMS/" + J.name, J.read_bytes()), ("IC-7300/ROMS/MALO.NEO", b"no es un juego " * 5000)], idioma=not EN)
from emu_unicorn.run import UnicornMachine
UnicornMachine.INSNS_PER_TICK = r.m.INSNS_PER_TICK = IPT          # 5: como la radio de verdad
r.espera("neogeo.listo", 8000); r.ms(600)
LISTA, JUEGO, PAUSA, AJ, TEC, PART = range(6)
pag = lambda: r.var("pag")
T = dict(der=11, arr=8, a=16, b=23, c=17, d=20, start=18, sel=19, exit=12)
def tecla(n, dur=150, luego=300): p = T[n]; r.tecla(13 + p // 8, p % 8, dur, luego)
def mide(ms):
    a, t = r.var("cuadro_n"), r.u32(ra.p.MS); r.ms(ms); return (r.var("cuadro_n") - a) * 1000 / (r.u32(ra.p.MS) - t)
r.foto("1_lista"); debe(r.var("ne") == 2, "salen los dos juegos")
malo = 0 if "MALO.NEO" < J.name.upper() else 1
r.toca(150, 88 + 40 * malo); r.ms(700); debe(pag() == LISTA, "el malo no se abre"); r.ms(2500)
r.toca(150, 88 + 40 * (1 - malo)); r.ms(900); debe(pag() == JUEGO, "se abre"); r.foto("2_abre")
for k in range(SEG // 4): r.paso(f"{(k + 1) * 4} s: {mide(4000):.1f} cuadros por segundo"); r.foto(f"3_{k}")
for k in range(3): tecla("sel"); tecla("start"); r.ms(1500)
r.foto("4_empieza")
for k in range(4): tecla("a"); tecla("start"); r.ms(2500); r.foto(f"5_{k}")
debe(r.mem("E", 4) is not None, "sigue viva")
v = mide(5000); debe(v > 45, f"jugando: {v:.1f} cuadros por segundo"); r.foto("6_juega")
tecla("exit"); r.ms(400); debe(pag() == PAUSA, "pausa"); r.foto("7_pausa")
r.toca(410, 70); r.ms(500); debe(pag() == PART, "guardar"); r.toca(100, 90); r.ms(2500); debe("emula.guarda" in r.log(), "guardada"); r.foto("8_guardada")
if pag() == PAUSA: r.toca(280, 125); r.ms(700); r.toca(100, 90); r.ms(1500); debe(pag() == JUEGO and "emula.carga" in r.log(), "cargada"); r.foto("9_carga")
tecla("exit"); r.toca(280, 180); r.ms(500); debe(pag() == AJ, "ajustes"); r.foto("a_ajustes"); r.arrastra(200, 240, 200, 60); r.arrastra(200, 240, 200, 60); r.ms(600); r.foto("b_ajustes")
print([l for l in r.log().splitlines() if "fps" in l or "queda" in l or ".mem" in l][-6:])
r.paso("RESULTADO:", "FAIL" if mal else "PASS", mal); sys.exit(mal > 0)
