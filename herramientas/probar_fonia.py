# SPDX-License-Identifier: GPL-2.0-only
"""FONIA PRO en la radio emulada. PARTE: 1 lo recibido; 2 transmitir y repetir
    base/venv/Scripts/python herramientas/probar_fonia.py PARTE [carpeta] [en]"""
import io, sys, wave
import numpy as np
from radio_app import Radio
from emu_unicorn import run7300
a = [x for x in sys.argv[1:] if x != "en"]; PARTE, OUT, EN = a[0], (a[1] if len(a) > 1 else "work/out"), "en" in sys.argv
mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
def wav(x, hz=8000, can=1):
    b = io.BytesIO(); w = wave.open(b, "wb"); w.setnchannels(can); w.setsampwidth(2); w.setframerate(hz); w.writeframes(np.repeat((x * 32767).astype("<i2"), can).tobytes()); w.close(); return b.getvalue()
tono = lambda f, s, hz: .5 * np.sin(2 * np.pi * f * np.arange(int(s * hz)) / hz)
ARCH = [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=EA1AAA\r\nmygrid=IN80\r\n")]
if PARTE == "2": ARCH += [("IC-7300/VOZ/CQ_DX.WAV", wav(tono(800, 3, 44100), 44100, 2)), ("IC-7300/VOZ/ACTIVACION POTA.WAV", wav(tono(500, 2, 8000))), ("IC-7300/VOZ/MALO.WAV", b"RIFF1234WAVEnada" * 9), ("IC-7300/VoiceTx/voicetx2.wav", wav(tono(1000, 2, 8000)))]
r = Radio("FONIA.ICM", "o_pos", f"fonia_{PARTE}" + ("_en" if EN else ""), OUT, ARCH)
r.pon_hora(8, 30); r.espera("fonia.listo", 8000); r.espera("fonia.mensajes", 8000); r.ms(500)
def pico(x, hz=8000): return np.argmax(np.abs(np.fft.rfft(x * np.hanning(len(x))))) * hz / len(x)
if PARTE == "1":
    n0 = r.var("an_n"); t0 = r.u32(run7300 and __import__("probar_navtex").MS); r.ms(1000); v = r.var("an_n") - n0; debe(7600 < v < 8500, f"8 kHz: {v}")
    r.foto("vacia"); r.suena(np.concatenate([tono(600, 4, 12000), tono(1400, 4, 12000)]), .4); r.ms(9000); r.foto("grabado")
    r.toca(48, 127); r.ms(1500); r.foto("oyendo"); o = r.var("o_pos"); debe(r.var("oye") == 1, f"-10 s: suena desde {(r.var('an_n') - o) / 8000:.1f} s"); r.ms(1000); d = r.var("o_pos") - o; debe(6000 < d < 9500, f"avanza a 8 kHz: {d}")
    r.toca(400, 60, 90, 300); x = (r.var("an_n") - r.var("o_pos")) / 8000; debe(8 < x < 10.5, f"tocar la onda: a {x:.1f} s"); r.toca(263, 127); debe(r.var("oye") == 0, "PARAR"); r.ms(600); debe(r.var("son_on") == 0, "vuelve la radio")
    r.toca(407, 127, 90, 500); r.foto("menu_clip"); r.toca(400, 90, 90, 300); r.espera("fonia.clip", 15000); r.ms(700); r.foto("guardado")
    n = [e for e in r.fs().list_dir("IC-7300/CLIPS")] if hasattr(r.fs(), "list_dir") else None; r.paso("carpeta", n)
    nom = r.mem("c_ruta", 64).split(b"\0")[0].decode().replace("C:\\IC-705", "IC-7300").replace("\\", "/"); w = wave.open(io.BytesIO(r.fs().read_file(nom))); x = np.frombuffer(w.readframes(1 << 24), "<i2").astype(float)
    f = [pico(x[i:i + 4000]) for i in range(0, len(x) - 4000, 4000) if np.abs(x[i:i + 4000]).max() > 3000]; debe(nom.startswith("IC-7300/CLIPS/20261224-0830") and w.getframerate() == 8000 and len(f) >= 14 and all(min(abs(q - 600), abs(q - 1400)) < 5 for q in f[1:-1] if not 700 < q < 1300), f"clip {nom} {len(x) / 8000:.1f} s, tonos {sorted(set(round(q) for q in f))}")
    t = x[len(x) // 2 - 0:]; k = next(i for i in range(0, len(x), 4000) if abs(pico(x[i:i + 4000]) - 1400) < 9) + 4000; s = np.abs(np.fft.rfft(x[k:k + 8000] * np.hanning(8000))) ** 2; p = int(np.argmax(s)); debe(10 * np.log10(s[p - 3:p + 4].sum() / (s.sum() - s[p - 3:p + 4].sum())) > 20, f"calidad: {10 * np.log10(s[p - 3:p + 4].sum() / (s.sum() - s[p - 3:p + 4].sum())):.0f} dB")
    if not EN: r.ms(52000); r.toca(263, 127); r.ms(800); x = (r.var("an_n") - r.var("o_pos")) / 8000; debe(58 < x < 64, f"OIR TODO, {x:.1f} s"); r.foto("minuto")
    r.toca(437, 256, 90, 500); r.foto("menu"); r.tecla(14, 4); r.toca(437, 256, 90, 400); r.toca(370, 165, 90, 600); r.foto("ayuda"); debe(r.var("mr_ay") >= 0 if "mr_ay" in r.M else True, "ayuda"); r.tecla(14, 4); r.tecla(14, 4)
else:
    debe(r.var("n_me") == 4, f"mensajes: {r.var('n_me')}"); r.foto("mensajes")
    r.toca(215, 256, 90, 500); r.foto("pausas"); r.toca(200, 54, 90, 400); debe(r.mem("cfg", 8)[4] == 3, "pausa de 3 s")
    def sale(n0, lim=12000):
        k = 0
        while r.log().count("voz.emite") <= n0 and k < lim: r.ms(50); k += 50
        return r.log().count("voz.emite") > n0
    r.toca(240, 172); debe(sale(0), "CQ DX: transmite"); r.ms(1500); r.foto("tx"); debe(r.var("p_len") in range(23900, 24100), f"3 s cargados: {r.var('p_len')}")
    import struct; P = r.var("pcm"); x = np.frombuffer(bytes(r.m.uc.mem_read(P, 40000)), "<i2"); debe(abs(pico(x) - 800) < 5 and 15000 < np.abs(x).max() < 17000, f"el tono, {pico(x):.0f} Hz, pico {np.abs(x).max()}")
    r.ms(3500); r.foto("pausa"); r.paso(r.log()[-300:].split()); debe(r.var("vueltas") >= 1 and r.var("tx_i", True) == 1, "espera la otra vuelta"); debe(sale(1, 6000), "se repite sola"); r.ms(700); r.toca(100, 100); r.ms(900); debe(r.var("tx_i", True) == -1 and r.var("voz_estado") != 3, "un toque la para"); r.foto("parada")
    n = r.log().count("voz.emite"); r.ms(4500); debe(r.log().count("voz.emite") == n, "y no vuelve")
    r.toca(400, 172); r.ms(600); r.foto("malo"); debe(r.log().count("voz.emite") == n and r.var("tx_i", True) == -1, "el WAV malo no sale")
    r.toca(80, 214); debe(sale(n), "RADIO T2 sale"); r.ms(600); r.tecla(14, 4); r.ms(600); debe(r.var("voz_estado") != 3 and r.var("m_on") == 1, "EXIT para")
    r.tecla(14, 4); r.ms(2500); L = [q for q in range(1, 9) if (lambda f: f is not None)(next((1 for _ in [0] if __import__("contextlib") and existe(q)), None))] if False else None
    def existe(q):
        try: return len(r.fs().read_file(f"IC-7300/VoiceTx/voicetx{q}.wav"))
        except Exception: return 0
    L = {q: existe(q) for q in range(1, 9) if existe(q)}; debe(list(L) == [2], f"las memorias, como estaban: {L}")
print("RESULTADO: FONIA", PARTE, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
