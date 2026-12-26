# SPDX-License-Identifier: GPL-2.0-only
"""Transmision de Olivia, SSTV y WSPR en la IC-7300 emulada. Nada sale a una radio.
    base/venv/Scripts/python herramientas/probar_tx.py olivia|sstv|wspr [carpeta_compilacion] [llena] [para] [pd290] [sin-indicativo]
llena: las ocho memorias de voz tienen grabaciones del usuario, que deben quedar como estaban. para: se corta a medias. pd290: el SSTV mas largo, 290 s.
sin-indicativo: FT8.SET no lo trae; la app debe abrir el teclado y no transmitir.
PCBIN = carpeta con los programas del PC (olivia_rx: receptor de fldigi; imagen y wspr: tests/banco_*.c).
Las muestras se toman donde la radio las entrega a su DSP."""
import io, os, subprocess, sys
from pathlib import Path
from radio_app import Radio, np                      # antes que unicorn: elige el corregido
import unicorn
from unicorn.arm_const import UC_ARM_REG_R0
from PIL import Image, ImageDraw
OPC = [a for a in sys.argv[2:] if a in ("llena", "para", "pd290", "sin-indicativo")]; resto = [a for a in sys.argv[2:] if a not in OPC]
caso, out = sys.argv[1], (resto[0] if resto else "work/out"); PC = Path(os.environ["PCBIN"])
LLENA, PARA = "llena" in OPC, "para" in OPC
EMITE, TX_BL = 3, 0x2005FA30
mal = []


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def wav(k):
    d = (np.random.default_rng(k).normal(size=4000 * k) * 3000).astype("<i2").tobytes()
    return b"RIFF" + (36 + len(d)).to_bytes(4, "little") + b"WAVEfmt \x10\0\0\0\1\0\1\0\x40\x1f\0\0\x80\x3e\0\0\2\0\x10\0data" + len(d).to_bytes(4, "little") + d


def foto():
    im = Image.new("RGB", (640, 480), (20, 60, 140)); d = ImageDraw.Draw(im)
    for i in range(12): d.rectangle((40 + 47 * i, 60, 80 + 47 * i, 200), fill=((i * 73) % 256, (i * 151) % 256, (i * 37) % 256))
    d.ellipse((200, 230, 440, 460), fill=(240, 200, 60)); d.rectangle((60, 260, 160, 440), fill=(250, 250, 250)); d.rectangle((480, 260, 600, 440), fill=(180, 30, 40))
    return im


arch = {"olivia": [("IC-7300/TEXTO.SET", b"mode=OL8500\r\n")], "wspr": [("IC-7300/WSPR.SET", b"dbm=30\r\n")], "sstv": []}[caso]
arch.append(("IC-7300/FT8.SET", b"".join(b"relleno%02d=1\r\n" % i for i in range(60)) + (b"mycall=\r\n" if "sin-indicativo" in OPC else b"mycall=EA2OY\r\n") + b"mygrid=IN91\r\n"))
if caso == "sstv":
    b = io.BytesIO(); foto().save(b, "BMP"); arch.append(("IC-7300/SSTVTX1.BMP", b.getvalue()))
mias = {f"IC-7300/VoiceTx/voicetx{k}.wav": wav(k) for k in range(1, 9)} if LLENA else {}
arch += list(mias.items())
app, marca, listo = {"olivia": ("TEXTO.ICM", "tx_saved", "texto.ready"), "wspr": ("WSPR.ICM", "ws_turns", "wspr.ready"), "sstv": ("IMAGEN.ICM", "im_images", "imagen.ready")}[caso]
r = Radio(app, marca, "_".join(["tx", caso, *OPC]), out, arch)
r.pon_hora(5, 11, 30); r.espera(listo, 8000); r.ms(500)
tx = []


def en_tx(uc, a, n, u):
    if r.var("voz_estado") == EMITE: tx.append(bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R0), 12)))


r.m.uc.hook_add(unicorn.UC_HOOK_CODE, en_tx, begin=TX_BL, end=TX_BL)
if caso == "olivia":
    r.toca(314, 258); r.ms(600); r.foto("1_teclado"); debe(r.var("tec_abierto") == 1, "se abre el teclado")
    if "sin-indicativo" not in OPC: r.toca(126, 250); r.ms(900); r.foto("1b_textos"); r.toca(80, 50); r.ms(900)   # TEXTOS y el primero: CQ
    for x, y in ((25 + 47 * 6, 95 + 0), (25 + 47 * 2, 132), (25, 65)): r.toca(x, y, 80, 120)
    r.ms(300); r.foto("2_escrito"); texto = "CQ CQ CQ DE EA2OY EA2OY EA2OY PSE K UD1"; r.toca(430, 250)
elif caso == "sstv":
    r.toca(355, 258); r.ms(800); r.toca(400, 212); n = 0
    while r.var("p_rows") != 256 and n < 20000: r.ms(200); n += 200
    r.ms(1500); r.foto("1_pagina"); debe(r.var("tx_pag") == 1 and r.var("p_rows") == 256, f"carga la foto de la SD en {n} ms")
    if "pd290" in OPC: r.toca(400, 175); r.ms(800); r.foto("1b_modos"); r.toca(83, 198); r.ms(800)
    r.toca(400, 212)
else:
    r.toca(314, 258); r.ms(700); r.foto("1_pagina"); r.toca(350, 258)
if "sin-indicativo" in OPC:
    if caso == "olivia":                                                 # medio indicativo y VOLVER: no vale, lo vuelve a pedir
        debe(r.var("tec_abierto") == 1 and r.var("men_pag") == 6, "UD1 no es un indicativo: el OK no lo acepta")
        for x, y in ((122, 104), (25, 141), (75, 67)): r.toca(x, y, 80, 120)
        r.ms(300); r.foto("a_medias"); r.toca(40, 250); r.ms(800); r.toca(314, 258); r.ms(800)
        debe(r.var("men_pag") == 6, "un indicativo a medias no se queda puesto")
    r.ms(6000); r.foto("pide"); debe(r.var("tec_abierto") == 1, "se abre el teclado"); debe(not tx and "voz.lista_T" not in r.log() and r.var("voz_estado") != EMITE, "no prepara ni transmite nada")
    print("RESULTADO: tx", caso, *OPC, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
r.espera("voz.lista_T", 120000); r.paso("memoria preparada: T" + r.log().split("voz.lista_T=")[1][:8].lstrip("0"))
r.espera("voz.emite", 150000); r.ms(4000); r.foto("3_emite"); debe(len(tx) > 100, f"sale audio: {len(tx) * 6} muestras")
if caso == "wspr": debe(r.var("sec_in") in range(2, 9), f"empieza al principio del minuto par: segundo {r.var('sec_in')} a los 4 s")
if PARA:
    {"olivia": lambda: r.toca(314, 258, 80, 0), "sstv": lambda: r.toca(400, 212, 80, 0), "wspr": lambda: r.toca(350, 258, 80, 0)}[caso](); r.ms(700)
    n = len(tx); r.ms(2000); debe(len(tx) == n and r.var("voz_estado") != EMITE, "se corta con el boton"); r.foto("4_cortada")
    debe(r.m.uc.mem_read(0x203903F0, 1)[0] == 0, "la radio vuelve a recibir")
else:
    ult = 0
    while "voz.fin" not in r.log():
        r.ms(5000)
        if len(tx) == ult: break
        ult = len(tx)
        if len(tx) * 6 // 8000 % 60 < 5: r.paso("emitiendo", len(tx) * 6 // 8000, "s")
    r.ms(1500); r.foto("4_fin")
    x = np.frombuffer(b"".join(tx), "<i2"); f = r.dest / "tx.s16"; x.tofile(f)
    debe("voz.fin=00000003" in r.log(), f"termina sola, {len(x) / 8000:.1f} s, pico {np.abs(x.astype(int)).max()}")
    y = np.concatenate([x / 32768, np.zeros(-len(x) % 8000)]); Y = np.fft.rfft(y)
    y = np.concatenate([np.zeros(24000 if caso != "wspr" else 0), np.fft.irfft(np.concatenate([Y, np.zeros(len(y) * 3 // 4 + 1 - len(Y))]), len(y) * 3 // 2) * 1.5, np.zeros(24000)])
    if caso == "wspr": y = np.concatenate([y, np.zeros(120 * 12000)])[:120 * 12000]
    g = r.dest / "tx.12k"; (y * 32767 * 0.5).astype("<i2").tofile(g)
    if caso == "olivia":
        s = subprocess.run([PC / "olivia_rx.exe", "8", "500", "0", f], capture_output=True).stdout.decode("latin1"); debe(texto in s, f"fldigi lee {s!r}")
    elif caso == "wspr":
        s = subprocess.run([PC / "wspr.exe", g], capture_output=True).stdout.decode(); debe(s.split()[:3] == ["EA2OY", "IN91", "30"], f"nuestro receptor lee {s.strip()!r}")
    else:
        p = r.dest / "recibida.ppm"; s = subprocess.run([PC / "imagen.exe", "sstv", g, p], capture_output=True).stdout.decode(); q = Image.open(p); q.load(); q.save(r.dest / "recibida.png")
        ref = foto().crop((20, 0, 620, 480)).resize((320, 256), Image.BOX); a, b = np.asarray(q.convert("RGB").resize((320, 256)), float), np.asarray(ref, float)
        debe(np.abs(a - b)[45:].mean() < 14, f"imagen recibida, error {np.abs(a - b)[45:].mean():.1f}/255; {s.strip()}")
        debe(np.abs(a - b)[12:39, 8:100].mean() > 20, "lleva el indicativo escrito")
    g.unlink()
r.lista(); r.toca(200, 50); r.ms(9000)
for i in range(40):
    fs = r.fs(); hay = {f"IC-7300/VoiceTx/{n.lower()}" for n, d, _ in fs.listdir("IC-7300/VoiceTx") if not d} if any(n.upper() == "VOICETX" for n, _, _ in fs.listdir("IC-7300")) else set()
    raiz = [n for n, d, _ in fs.listdir("IC-7300")]
    if hay == set(mias) and not any("FT8VTX" in n for n in raiz): break
    r.ms(500)
debe(hay == set(mias) and all(fs.read_file(n) == b for n, b in mias.items()), f"las memorias de voz quedan como estaban ({len(mias)})")
debe(not any("FT8VTX" in n for n in raiz), "sin marcas ni copias olvidadas")
if caso == "olivia" and not PARA:
    s = fs.read_file("IC-7300/OLIVIA.TXT").decode("latin1"); debe(texto in s and " TX " in s, "lo emitido, en OLIVIA.TXT: " + repr(s))
r.paso(" ".join(l for l in r.log().split() if "voz" in l))
print("RESULTADO: tx", caso, *OPC, "PASS" if not mal else f"FAIL {mal}")
sys.exit(bool(mal))
