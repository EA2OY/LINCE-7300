# SPDX-License-Identifier: GPL-2.0-only
"""AUDIO LAB en la radio emulada. PARTE: 1 audio y notch, antenas y senal; 2 tonos
    base/venv/Scripts/python herramientas/probar_audiolab.py PARTE [carpeta] [en]"""
import struct, sys
import numpy as np
from radio_app import Radio
a = [x for x in sys.argv[1:] if x != "en"]; PARTE, OUT, EN = a[0], (a[1] if len(a) > 1 else "work/out"), "en" in sys.argv
mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
r = Radio("AUDIOLAB.ICM", "marca", f"audiolab_{PARTE}" + ("_en" if EN else ""), OUT, [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=EA1AAA\r\nmygrid=IN80\r\n")])
r.pon_hora(8, 30); r.espera("audiolab.listo", 8000); r.ms(500)
fl = lambda n: struct.unpack("<f", r.mem(n, 4))[0]
if PARTE == "1":
    t = np.arange(12000 * 12) / 12000; r.suena(.5 * np.sin(2 * np.pi * 1230 * t) + .05 * np.sin(2 * np.pi * 2400 * t), .5); r.ms(1500)
    r.toca(60, 219, 90, 300); r.foto("audio"); debe(abs(r.var("marca") - 1230) < 9, f"AL PICO: {r.var('marca')}"); m = fl("m_db"); debe(abs(m + 12.6) < 1.5, f"nivel del tono {m:.1f} dB; RMS {fl('rms_db'):.1f}; pico {fl('pk_db'):.1f}"); debe(abs(fl("rms_db") + 15) < 1.5 and abs(fl("pk_db") + 11.3) < 1.5, "RMS y pico")
    r.toca(204, 219, 90, 700); debe(r.var("no_on") == 1 and r.var("no_pos") == round((r.var("marca") + 1040) * 255 / 5080), f"NOTCH: {r.var('no_pos')}"); r.ms(1500); r.foto("notch"); debe(b"No baja" in r.mem("no_txt", 64) or b"Not down" in r.mem("no_txt", 64), "dice que no baja (el emulador no filtra)")
    r.toca(360, 219, 90, 1500); p = r.var("no_pos"); r.toca(300, 90, 90, 300); debe(abs(r.var("marca") - 2508) < 12, f"tocar la grafica: {r.var('marca')}"); r.foto("marca"); r.toca(430, 219, 90, 900); debe(r.var("no_on") == 0, "QUITAR")
    r.toca(240, 256, 90, 400); r.toca(100, 148, 90, 0); r.ms(5000); r.foto("midiendo"); r.espera("audiolab.medida", 9000); r.ms(400); n = struct.unpack("<ffI", r.mem("ab", 12)); debe(n[2] > 80, f"antena A: {n}"); r.toca(80, 219, 90, 100); r.toca(80, 219, 90, 100); r.toca(350, 148, 90, 7000); r.foto("antenas"); debe(struct.unpack("<ffI", r.mem("ab", 24)[12:])[2] > 40, "antena B")
    r.toca(336, 256, 90, 400); r.toca(220, 210, 90, 12500); r.foto("senal"); r.toca(220, 210, 90, 900); nom = r.mem("g_ruta", 56).split(b"\0")[0].decode().replace("C:\\IC-705", "IC-7300").replace("\\", "/"); c = r.fs().read_file(nom).decode().split("\r\n"); debe(c[0].startswith("date,") and len(c) >= 12 and c[2].count(",") == 6 and c[-1] == "", f"{nom}: {len(c) - 2} lineas, {c[2]}")
    r.toca(430, 256, 90, 500); r.foto("menu"); r.toca(350, 171, 90, 600); r.foto("ayuda"); r.tecla(14, 4); r.tecla(14, 4); r.tecla(14, 4); r.ms(800); debe(r.var("m_on") == 0, "cierra")
else:
    r.toca(144, 256, 90, 400); r.foto("tonos"); r.toca(420, 83, 90, 400); r.foto("dur"); r.toca(410, 77, 90, 400); debe(r.var("t_dur") == 5, "5 s"); r.toca(240, 147, 90, 500); r.foto("aviso"); debe(r.var("tx_on") == 0, "antes avisa")
    from emu_unicorn import run7300
    r.toca(330, 166, 90, 0); r.espera("voz.emite", 15000); r.ms(1500); r.foto("tx"); r.espera("voz.muestras", 9000); r.ms(500); debe(r.var("tx_on") == 0 and r.var("voz_n") >= 42000, f"acaba sola: {r.var('voz_n')}"); r.foto("fin")
    r.toca(240, 147, 90, 0); n = r.log().count("voz.emite"); k = 0
    while r.log().count("voz.emite") < 2 and k < 9000: r.ms(50); k += 50
    r.ms(600); r.toca(20, 20); r.ms(800); debe(r.var("tx_on") == 0 and r.var("voz_estado") != 3 and r.var("voz_n") < 20000, f"un toque la para: {r.var('voz_n')}")
    o = np.frombuffer(r.mem("onda", 2050), "<i2").astype(float); x = np.concatenate([o[:-1], o[:0:-1], -o[:-1], -o[:0:-1]]); s = np.abs(np.fft.rfft(np.tile(x, 4))) ** 2; debe(10 * np.log10(s[4] / (s.sum() - s[4])) > 80, "tono sin armonicos")
    r.tecla(14, 4); r.ms(2500); debe(r.var("m_on") == 0, "cierra")
print("RESULTADO: AUDIOLAB", PARTE, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
