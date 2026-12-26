# SPDX-License-Identifier: GPL-2.0-only
"""JUEGOS en la radio emulada: abre los juegos de un grupo, juega un poco con cada uno, los fotografia y mira a donde va el sonido.
    base/venv/Scripts/python herramientas/probar_juegos.py [grupo 0-3 | todos] [work/out] [en]
Comprueba: el sonido entra solo por el camino de escuchar (altavoz), nunca por el de transmitir; la radio no pasa a transmitir;
con el VOX puesto no suena; al salir se calla. Capturas en work/prueba/juegos_N/."""
import sys
from radio_app import Radio
import unicorn as U                                      # despues de radio_app, que elige cual
g = int(sys.argv[1]) if len(sys.argv) > 1 else 0
OUT = sys.argv[2] if len(sys.argv) > 2 else "work/out"
en = len(sys.argv) > 3
N = (12, 7, 8, 5)
def wav():
    n = 4800000
    c = b"RIFF" + (n + 36).to_bytes(4, "little") + b"WAVEfmt " + bytes([16, 0, 0, 0, 1, 0, 1, 0, 0x40, 0x1F, 0, 0, 0x80, 0x3E, 0, 0, 2, 0, 16, 0]) + b"data" + n.to_bytes(4, "little")
    return c + bytes(n)
r = Radio("JUEGOS.ICM", "J_puntos", f"juegos_{g}", OUT, archivos=(("IC-7300/LINCESON.WAV", wav()), ("IC-7300/LINCE.SET", b"lang=en\r\n" if en else b"lang=es\r\n")))
cuenta = {"altavoz": 0, "transmitir": 0}; mal = []; pico = 0; ticks = 0
def pasa(uc, a, n, k):
    if k == "transmitir": cuenta[k] += 1; return
    cuenta[k] += 1
    global pico
    pico = max(pico, abs(int.from_bytes(uc.mem_read(uc.reg_read(U.arm_const.UC_ARM_REG_R0), 2), "little", signed=True)))
def cuenta_tick(uc, a, n, k):
    global ticks
    ticks += 1
for a, k in ((0x2005F91C, "altavoz"), (0x2005FA30, "transmitir")): r.m.uc.hook_add(U.UC_HOOK_CODE, pasa, k, a, a)
r.espera("juegos.listos", 6000); r.ms(500)
t = (r.M["m_es_ea2oy_juegos__on_tick"] + r.u32(r.R["ic__mod_delta"])) & 0xFFFFFFFE; r.m.uc.hook_add(U.UC_HOOK_CODE, cuenta_tick, None, t, t)
r.foto("lista_a")
if g: r.toca(10 + 95 * g + 30, 18); r.foto("lista")
for i in range(N[g]):
    r.toca(8 + 158 * (i % 3) + 60, 60 + 47 * (i // 3)); r.ms(300)
    if i == 0: r.foto("ayuda")
    r.toca(240, 150); r.ms(1200)
    for x, y in ((240, 120), (60, 230), (430, 200), (200, 160)) if g != 1 else ((21, 223), (21, 163), (81, 162), (300, 240)):
        r.toca(x, y, 100, 350)
    r.ms(700); r.foto(f"{g}{i:02d}")
    if g == 0:                                            # con el dedo puesto: cuantas veces por segundo se redibuja
        from emu_unicorn import run7300
        a = ticks; run7300.touch(r.m, 240, 120, True); r.ms(1000); run7300.touch(r.m, 240, 120, False); r.ms(100)
        print("juego", i, ":", ticks - a, "vueltas por segundo", flush=True)
        if ticks - a < 15: mal.append(f"juego {i}: va lento")
    if r.u8(0x203902CB): mal.append(f"juego {i}: transmite")
    r.toca(450, 10)
    r.ms(200)
r.foto("fin")
print("sonido:", cuenta, "maximo", pico, "empezado", r.log().count("son.empieza"))
if cuenta["transmitir"]: mal.append("suena por el camino de transmitir")
if not cuenta["altavoz"] or pico < 200: mal.append("no suena")
a = cuenta["altavoz"]; r.ms(400); a = cuenta["altavoz"]; r.ms(800)
if cuenta["altavoz"] > a: mal.append("en la lista sigue sonando")
v = r.u8(0x203DE175); r.m.uc.mem_write(0x203DE175, bytes([v | 0x40]))          # VOX puesto
a = cuenta["altavoz"]; r.toca(60, 60); r.toca(240, 150); r.ms(2500); r.foto("vox")
if cuenta["altavoz"] > a: mal.append("suena con el VOX puesto")
r.m.uc.mem_write(0x203DE175, bytes([v])); r.ms(2500)
if cuenta["altavoz"] == a: mal.append("al quitar el VOX no vuelve el sonido")
v = r.u8(0x203DE175); r.m.uc.mem_write(0x203DE175, bytes([v | 0x40])); r.ms(300); a = cuenta["altavoz"]; r.ms(800)
if cuenta["altavoz"] > a: mal.append("al poner el VOX no se calla")
print("RESULTADO: juegos", g, "FAIL" if mal else "PASS", mal)
