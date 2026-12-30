# SPDX-License-Identifier: GPL-2.0-only
"""ESCANER en la radio emulada, con senales de mentira en el S-meter segun la frecuencia.
    base/venv/Scripts/python herramientas/probar_escaner.py PARTE [carpeta] [en]"""
import io, struct, sys, wave
import numpy as np
from radio_app import Radio
from marco_prueba import teclea
import probar_navtex as p
import unicorn as U
import unicorn.arm_const
a = [x for x in sys.argv[1:] if x != "en"]; PARTE, OUT, EN = a[0], (a[1] if len(a) > 1 else "work/out"), "en" in sys.argv
mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
r = Radio("ESCANER.ICM", "o_ult", f"escaner_{PARTE}" + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\n"), ("IC-7300/SCAN.TXT", b"27185 AM CANAL 19\r\n7074,5 USB FT8\r\n 14.100;cw;BALIZA\r\n\r\n")])
r.pon_hora(8, 30); r.espera("escaner.listo", 8000); r.ms(500)
# el S-meter: cada lectura de 15 02 contesta segun donde este la radio
aire = {}
CIV = r.R["ic_civ"]
def civ(uc, dirr, tam, x):
    c = bytes(uc.mem_read(uc.reg_read(U.arm_const.UC_ARM_REG_R0), 2)); an = uc.reg_read(U.arm_const.UC_ARM_REG_R2)
    if c != b"\x15\x02": return
    i = r.var("idx"); f = r.u32(r.var("ch") + 20 * i) if i < r.var("n_ch") else 0
    db = aire.get(f, -110 + (i * 7) % 5); s = round((db + 127) * 120 / 54) if db <= -73 else 120 + round((db + 73) * 121 / 60)
    uc.mem_write(an, bytes([0x15, 2, s // 100, (s // 10 % 10) << 4 | s % 10])); uc.reg_write(U.arm_const.UC_ARM_REG_R0, 4); uc.reg_write(U.arm_const.UC_ARM_REG_PC, uc.reg_read(U.arm_const.UC_ARM_REG_LR))
r.m.uc.hook_add(U.UC_HOOK_CODE, civ, None, CIV, CIV)
r.toca(48, 254, 90, 400); r.foto("rangos"); r.tecla(14, 4)
if PARTE == "1":
    debe(r.var("n_ch") == 40 and r.u32(r.var("ch") + 20 * 22) == 27255000 and r.u32(r.var("ch") + 20 * 39) == 27405000, "CB: 40 canales, el 23 en 27.255")
    h0 = r.var("dl_hz"); r.toca(158, 254, 90, 0); t = r.u32(p.MS); 
    while r.var("vuelta") < 1 and r.u32(p.MS) - t < 20000: r.ms(100)
    r.foto("buscando"); debe(r.var("vuelta") >= 1, f"una vuelta de 40 canales en {(r.u32(p.MS) - t) / 1000:.1f} s; ruido {r.var('ruido', True)}"); debe(r.var("n_lg") == 0, "sin senal no se para"); debe(-111 <= r.var("ruido", True) <= -107, "el ruido")
    aire[27185000] = -80; r.toca(429, 219, 90, 100); debe(r.mem("cfg", 21)[20] == 1, "GRABA: SI"); r.suena(.5 * np.sin(2 * np.pi * 900 * np.arange(12000 * 30) / 12000), .4)
    t = r.u32(p.MS)
    while r.var("estado") != 4 and r.u32(p.MS) - t < 20000: r.ms(50)
    r.ms(1500); r.foto("oyendo"); debe(r.var("estado") == 4 and r.var("dl_hz") == 27185000 and r.var("dl_modo") == 5, f"se queda en el canal 19, FM: {r.var('dl_hz')}")
    aire.clear(); r.espera("escaner.oido", 9000); r.ms(1500); r.foto("lista"); debe(r.var("n_lg") == 1 and r.var("estado") in (1, 2, 3), "se apunta y sigue")
    nom = r.mem("ult_wav", 64).split(b"\0")[0].decode().replace("C:\\IC-705", "IC-7300").replace("\\", "/"); w = wave.open(io.BytesIO(r.fs().read_file(nom))); x = np.frombuffer(w.readframes(1 << 22), "<i2").astype(float); f = np.argmax(np.abs(np.fft.rfft(x[-16000:]))) / 2; debe("27185_FM" in nom and 4 < len(x) / 8000 < 8 and abs(f - 900) < 5, f"{nom}: {len(x) / 8000:.1f} s, {f:.0f} Hz")
    c = r.fs().read_file("IC-7300/LOG/ESCANER.CSV").decode(); debe(c.count("\r\n") == 2 and "27185,FM," in c and ",-80," in c, c.split("\r\n")[1])
    aire[27065000] = -70; t = r.u32(p.MS)
    while r.var("estado") != 4 and r.u32(p.MS) - t < 20000: r.ms(50)
    r.toca(349, 254, 90, 900); debe(r.var("estado") != 4, "EXCLUIR: sigue"); r.ms(9000); debe(r.var("estado") != 4, "y no vuelve"); r.foto("excluida")
    r.tecla(14, 4); r.ms(700); debe(r.var("estado") == 0 and r.var("m_on") == 1, "EXIT para"); r.tecla(14, 4); r.ms(2500); debe(r.var("m_on") == 0 and r.u32(r.R.get("x", 0) or 0) is not None, "cierra"); d = [b for b in r.fs().read_file("IC-7300/ESCANER.SET")]; debe(int.from_bytes(bytes(d[24:28]), "little") == 27065000, "excluida guardada")
    r.lista(); r.toca(200, 50); r.ms(1500); debe(r.var("dl_hz") == h0, f"la radio, en su sitio: {r.var('dl_hz')} {h0}")
else:
    r.toca(48, 254, 90, 400); r.toca(80, 6 + 28 * 7 + 14, 90, 700); debe(r.var("n_ch") == 3 and r.u32(r.var("ch") + 20) == 7074500 and r.u32(r.var("ch") + 40) == 14100000, f"mi lista: {[r.u32(r.var('ch') + 20 * i) for i in range(3)]}"); r.foto("lista_sd")
    aire[14100] = -60; r.toca(158, 254, 90, 100); r.ms(3500); r.foto("lista_va"); r.tecla(14, 4); r.ms(500)
    r.toca(48, 254, 90, 400); r.toca(80, 6 + 28 * 8 + 14, 90, 700); teclea(r, "7000"); r.ms(400); teclea(r, "7200"); r.ms(400); teclea(r, "5", borra=2); r.ms(900); debe(r.var("n_ch") == 41 and r.u32(r.var("ch") + 20 * 40) == 7200000, f"mi rango: {r.var('n_ch')}"); r.foto("mi_rango")
    aire[7100000] = -90; r.toca(158, 254, 90, 0); t = r.u32(p.MS)
    while r.var("estado") != 4 and r.u32(p.MS) - t < 25000: r.ms(50)
    r.ms(500); debe(r.var("estado") == 4 and r.var("dl_hz") == 7100000, f"se para en 7100: {r.var('dl_hz')}"); aire[7100000] = -109; r.ms(1000); debe(r.var("estado") == 4, "espera"); r.ms(3000); debe(r.var("estado") != 4, "a los 3 s, sigue")
    aire[7150000] = -90; t = r.u32(p.MS)
    while r.var("estado") != 4 and r.u32(p.MS) - t < 25000: r.ms(50)
    t = r.u32(p.MS)
    while r.var("estado") == 4 and r.u32(p.MS) - t < 40000: r.ms(100)
    debe(28 < (r.u32(p.MS) - t) / 1000 < 32, f"tope de 30 s: {(r.u32(p.MS) - t) / 1000:.1f}")
    r.toca(436, 254, 90, 500); r.foto("menu"); r.toca(330, 4 + 34 * 5 + 17, 90, 600); r.foto("ayuda"); r.tecla(14, 4); r.tecla(14, 4)
print("RESULTADO: ESCANER", PARTE, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
