# SPDX-License-Identifier: GPL-2.0-only
"""La lista de FT8 en la IC-7300 emulada: trabajadas, paises nuevos, distancia, filtros, ajustes en dos paginas y llamar a cualquiera.
    base/venv/Scripts/python herramientas/probar_ft8_lista.py [carpeta_compilacion] [auto|hound]      (FT8PC: el programa de tests/compilar_ft8_rx.sh)
La tabla de paises es de juguete, hecha aqui. auto: solo el responder solo, y con la tabla de verdad. hound: una expedicion (Fox), y los vigilados y ocultos de FT8VIG.TXT."""
import os, struct, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from radio_app import Radio
import runpy
make = runpy.run_path(str(Path(__file__).resolve().parents[1] / "base/ic_cfw_apps/tools/ft8cty/make.py"))["main"]
OUT = sys.argv[1] if len(sys.argv) > 1 else "work/out"; mal = []
D = Path(tempfile.mkdtemp()); f = lambda n: str(D / n)
Path(f("cty.dat")).write_text("".join(f"{n}:  14:  37:  EU:   40.00:     4.00:    -1.0:  {p[0]}:\n    {','.join(p)};\n" for n, p in
    (("Spain", ["EA", "EB"]), ("United States", ["K", "W", "N"]), ("Japan", ["JA", "JE"]), ("France", ["F"]), ("Bosnia-Herzegovina Larga", ["E7"]))))
make([f("cty.dat"), f("CTY.BIN")])
adi = b"otro programa <EOH>\r\n" + b"".join(b"<CALL:%d>%s <BAND:3>%s <MODE:3>FT8 <EOR>\r\n" % (len(c), c, b) for c, b in
    ((b"EA1ABC", b"20m"), (b"K1ABC", b"40m"), (b"EA5ZZ", b"20m")))


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def genera(texto, hz):
    subprocess.run([os.environ["FT8PC"], "genera", "0", texto, str(hz), f("x")], check=True, stderr=subprocess.DEVNULL)
    x = np.fromfile(f("x"), "<i2").astype(float); X = np.fft.rfft(x)
    return np.fft.irfft(np.concatenate([X, np.zeros(len(x) * 3 + 1 - len(X))]), len(x) * 6) * 6 * 256 * 0.05


r = Radio("FT8.ICM", "slot_seq", "ft8_auto" if "auto" in sys.argv else "ft8_hound" if "hound" in sys.argv else "ft8_lista", OUT, [("IC-7300/FT8LOG.ADI", adi), ("IC-7300/FT8/CTY.BIN", (Path(__file__).resolve().parents[1] / "mods/ft8/CTY.BIN" if "auto" in sys.argv else Path(f("CTY.BIN"))).read_bytes()),
          ("IC-7300/FT8.SET", b"mycall=EA2OY\r\nmygrid=IN91\r\nutc_offset=0\r\n"), *([("IC-7300/FT8VIG.TXT", b"; prueba\r\nea6*  ; amigos\r\n-EA7BAD\r\n")] if "hound" in sys.argv else []), ("IC-7300/LINCE.SET", b"lang=es\r\ncall=EA2OY\r\ngrid=IN91\r\n")])
r.espera("ft8.voice_ready", 30000); r.ms(800)
debe("ft8.log_stations=00000003" in r.log(), "lee el log"); r.toca(240, 200); r.ms(500)
menu = lambda: (r.toca(430, 248), r.ms(700))
menu(); r.toca(100, 60); r.ms(700); r.toca(400, 82); r.ms(1000)
menu(); r.foto("1_menu"); r.toca(350, 180); r.ms(900); r.foto("2_ajustes_1"); r.toca(180, 248); r.ms(900); r.foto("3_ajustes_2"); r.toca(440, 24 + 28 * 2 + 14); r.ms(500); r.foto("4_cq_dx"); r.toca(180, 248); r.ms(900); r.toca(350, 24 + 28 * 2 + 14); r.toca(350, 24 + 28 * 2 + 14); r.toca(440, 24 + 28 + 14); r.ms(500); r.foto("4b_ajustes_3")
r.toca(296, 248); r.espera("ft8.cfg_saved", 8000); r.ms(600)
aj = r.fs().read_file("IC-7300/FT8.SET"); debe(b"cq_a=1" in aj, "guarda el CQ a DX"); debe(b"auto_max=0" in aj and b"auto_dx=true" in aj, "guarda responder sin tope y a CQ DX")
r.espera("ft8.log_countries_done", 20000); r.paso("paises del log mirados")
msj = [("CQ EA1ABC IN73", 600), ("CQ K1ABC FN42", 850), ("CQ JA1XYZ PM95", 1100), ("CQ DX F5ABC JN18", 1350), ("K1ABC E74AAA -07", 1600), ("EA2OY EA3XYZ JN11", 1850), ("DL1AAA EA5ZZ RR73", 2100)]


def turno():
    s = r.var("slot_seq")
    while r.var("slot_seq") == s: r.ms(20)
    ya = (r.var("wr") - r.var("slot_mark")) & 0xFFFFFFFF
    r.aire.cosas = [(r.aire.n + (4000 - ya) * 6, genera(t, hz)) for t, hz in msj]
    n = r.var("slots"); par = r.var("slot_parity")
    while r.var("slots") == n: r.ms(50)
    r.ms(2500); return par


def fin():
    debe("ft8.overrun" not in r.log(), "sin perder audio")
    (r.dest / "registro.txt").write_text(r.log(), encoding="utf-8")
    print("RESULTADO: lista de FT8", "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))


if "hound" in sys.argv:
    debe("ft8.watched=00000002" in r.log(), "lee los vigilados")
    menu(); r.toca(350, 180); r.ms(700); r.toca(180, 248); r.ms(500); r.toca(180, 248); r.ms(500); r.toca(440, 24 + 28 * 4 + 14); r.ms(600); r.foto("20_hound_ajustes"); r.toca(296, 248); r.ms(1500)
    msj = [("CQ KH7Z BL11", 500), ("CQ EA7BAD IM76", 900), ("DL1AAA EA6XYZ JM19", 1300), ("K1ABC RR73; W9XYZ <KH7Z> -08", 700)]
    par = turno(); r.foto("21_lista"); l = r.log(); debe("K1ABC RR73; W9XYZ <KH7Z> -08" in l, "lee el mensaje doble")
    debe(r.var("nvis") == 3 and "CQ EA7BAD IM76" in l, "el oculto no sale")
    r.toca(200, 24 + 8); r.ms(500); r.toca(200, 24 + 8); r.ms(1500); r.foto("22_llama")
    debe("ft8.answer\nKH7Z" in r.log().replace("\r", ""), "llama a la expedicion")
    for _ in range(330):
        if r.var("tx_active"): break
        r.ms(100)
    debe(r.var("tx_active") == 1, "transmite"); r.paso("tono", struct.unpack("<f", r.mem("tx_hz", 4))[0])
    for _ in range(200):
        if not r.var("tx_active"): break
        r.ms(100)
    msj = [("K1ABC RR73; EA2OY <KH7Z> -12", 760)]; turno(); r.foto("23_informe")
    debe(r.var("fija") in range(740, 780), "contesta en el tono de la expedicion"); debe(b"KH7Z EA2OY R" in r.mem("cur_text", 40) + r.mem("pend_text", 40), "le da su informe")
    for _ in range(330):
        if r.var("tx_active"): break
        r.ms(100)
    debe(r.var("tx_active") == 1, "transmite el informe")
    for _ in range(200):
        if not r.var("tx_active"): break
        r.ms(100)
    msj = [("EA2OY RR73; W9XYZ <KH7Z> -10", 500)]; turno(); r.ms(800); r.foto("24_hecho")
    adi2 = r.fs().read_file("IC-7300/FT8LOG.ADI"); debe(b"KH7Z" in adi2 and b"-12" in adi2, "al log"); debe(r.var("state") == 0, "acaba sin 73")
    fin()
if "auto" in sys.argv:
    menu(); r.toca(350, 180); r.ms(700); r.toca(180, 248); r.ms(500); r.toca(180, 248); r.ms(500); r.toca(440, 24 + 14); r.ms(600); r.foto("12_auto_si"); r.toca(296, 248); r.ms(1500); r.foto("13_auto_busca")
    par = turno(); r.ms(500); r.foto("14_auto_llama"); l = r.log().replace("\r", "")
    debe("ft8.auto\n" in l and "ft8.calling\nEA3XYZ" in l, "auto: contesta a quien nos llama"); debe(r.var("my_parity") == par ^ 1, "auto: en el otro turno")
    r.toca(328, 248); r.ms(800); r.foto("15_auto_parado"); debe(r.var("state") == 0, "auto: PARAR TX")
    n = r.log().count("ft8.auto\n"); turno(); debe(r.log().count("ft8.auto\n") == n and r.var("state") == 0, "PARAR TX tambien apaga el automatico")
    fin()
turno(); r.foto("5_lista"); l = r.log()
for t, _ in msj: debe(t in l, "oye " + t)
debe(r.var("nvis") == 7, "ver TODO: 7")
for k, n, t in ((1, 4, "SOLO CQ mas lo mio: 5"), (2, 3, "CQ NUEVOS mas lo mio: 4")):
    menu(); r.toca(240, 248); r.ms(500); r.foto(f"6_menu_ver{k}"); r.toca(60, 248); r.ms(900); r.foto(f"7_ver{k}")
    debe(r.var("nvis") == n + 1, t)
r.toca(46, 248); r.ms(900); r.foto("8_franja"); r.toca(240, 200); r.ms(700)
menu(); r.toca(240, 248); r.toca(60, 248); r.ms(800)
par = turno(); r.toca(200, 24 + 16 * 4 + 8); r.ms(700); r.foto("9_elegida"); r.toca(200, 24 + 16 * 4 + 8); r.ms(1500); r.foto("10_llama")
l = r.log(); i = l.rfind("ft8.tx_free_hz=")
hz = int(l[i + 15:i + 23], 16) if i >= 0 else 0
debe("ft8.answer\nE74AAA" in l.replace("\r", ""), "llama a E74AAA, que hablaba con otro"); r.paso("hueco elegido", hz, "turno", r.var("my_parity"), "el suyo", par)
debe(r.var("my_parity") == par ^ 1, "en el turno contrario al suyo"); debe(400 <= hz <= 2350, "en un hueco")
for _ in range(310):
    if r.var("tx_active"): break
    r.ms(100)
debe(r.var("tx_active") == 1, "transmite"); r.ms(500); r.foto("11_emite"); r.toca(328, 248); r.ms(1500); debe(r.var("tx_active") == 0 and r.var("state") == 0, "PARAR TX")
fin()
