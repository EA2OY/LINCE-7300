# SPDX-License-Identifier: GPL-2.0-only
"""Prueba memorias_cb.py contra el firmware 1.43 emulado: carga, no pisar, restaurar y pantalla.
Partes (se pueden lanzar a la vez): AM, USB, LSB, FM. FM incluye elegir las memorias y la foto; AM, el rechazo."""
import json, sys, tempfile
from pathlib import Path
R = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(R / "herramientas"), str(R / "memorias")]
import memorias_cb as cb
from radio_emulada import RadioEmulada

assert len(set(cb.CANALES)) == 40 and cb.CANALES[8] == 27065 and cb.CANALES[18] == 27185 and cb.CANALES[39] == 27405
PARTE = sys.argv[1]
emu = RadioEmulada()
radio = cb.Radio(emu.orden)
radio.identifica()
tmp = tempfile.mkdtemp()
todas = lambda: {n: radio.leer(n) for n in range(1, 100)}

propia = cb.memoria_cb(1, "USB")[:-10] + b"MI MEMORIA"
radio.escribir(5, propia)
inicio = todas()
if PARTE == "AM":
    try:
        cb.cargar(radio, "FM", 1, tmp); raise SystemExit("FAIL: ha pisado una memoria ocupada")
    except cb.ErrorRadio as e:
        print("rechazo correcto:", e); assert "--desde 6" in str(e)
    assert todas() == inicio, "FAIL: escribio algo pese al rechazo"

for modo in (PARTE,):
    cb.cargar(radio, modo, 51, tmp)
    m = todas()
    assert all(m[50 + c] == cb.memoria_cb(c, modo) for c in range(1, 41)) and m[5] == propia
    copia = sorted(Path(tmp).glob("copia_*.json"))[-1]
    if modo != "FM":
        cb.restaurar(radio, copia); assert todas() == inicio, "FAIL: restaurar"
        print("RESULTADO: PASS", modo); raise SystemExit

# usar las memorias como las usaria la radio: elegir memoria y leer frecuencia y modo
assert emu.orden(b"\xfe\xfe\x94\xe0\x08\xfd")[4:-1] == b"\xfb"
for c in range(1, 41):
    assert radio.orden(b"\x08" + cb.bcd(50 + c, 4)) == b"\xfb"
    f = radio.orden(b"\x03")[1:]; mo = radio.orden(b"\x04")[1:]
    assert int(f[::-1].hex()) == cb.CANALES[c - 1] * 1000 and mo == b"\x05\x02", (c, f.hex(), mo.hex())
radio.orden(b"\x08" + cb.bcd(59, 4))
(R / "work/prueba").mkdir(parents=True, exist_ok=True)
emu.foto(R / "work/prueba/cb09.png")

radio.escribir(60, propia)                    # el usuario cambia una despues: restaurar la respeta
cb.restaurar(radio, copia)
assert todas() == {**inicio, 60: propia}
print("RESULTADO: PASS FM")
