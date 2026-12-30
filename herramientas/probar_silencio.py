# SPDX-License-Identifier: GPL-2.0-only
"""Los juegos callan la recepcion (SQL a tope) mientras estan abiertos y la dejan como estaba al cerrar.
    base/venv/Scripts/python herramientas/probar_silencio.py JUEGOS|EMULA|DOOM|RACING [carpeta_compilacion]"""
import sys
from radio_app import Radio
app, dest = sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "work/out"
MARCA = "juegos.on" if app == "JUEGOS" else "marco.on"
mal = []
def debe(v, t):
    print("bien" if v else "MAL", t, flush=True)
    if not v: mal.append(t)
def civ(r, t):
    """una orden CI-V como si llegara por el puerto; la respuesta sin cabecera"""
    uc, b, Q = r.m.uc, bytes.fromhex(t), 0x20396AD4
    uc.mem_write(Q + 0xCA, b"\0"); uc.mem_write(Q + 1, (b"\xE0" + b + b"\xFD").ljust(100, b"\0")); uc.mem_write(Q + 0x65, bytes([len(b) + 3])); uc.mem_write(Q, b"\1")
    for _ in range(40):
        r.ms(5)
        if not r.u8(Q): break
    s = bytes(uc.mem_read(Q + 0x66, 100)); uc.mem_write(Q + 0xCA, b"\0")
    return s[2:s.find(b"\xFD")].hex() if b"\xFD" in s else "?"
for calla in (1, 0):
    r = Radio(app + ".ICM", "ic__log", "sil_%s_%d" % (app[:4], calla), dest, [("IC-7300/LINCE.SET", b"lang=es\r\nmute=%d\r\n" % calla)])
    r.espera(MARCA, 9000)
    if calla: r.espera("radio.callada", 4000)
    r.ms(900); r.foto("0")
    v = civ(r, "1403"); print("abierta", v)
    antes = "14030000"
    debe((v == "14030255") == bool(calla), "callada con el ajuste puesto" if calla else "sin el ajuste no se toca")
    if calla:
        r.tecla(14, 4); r.espera("radio.devuelta", 4000)
        v = civ(r, "1403"); print("al cerrar", v); debe(v == antes, "al cerrar, como estaba")
        r.lista(); r.toca(200, 50); r.ms(1500); debe(civ(r, "1403") == "14030255", "al abrir otra vez, callada")
        civ(r, "14030040"); r.tecla(14, 4); r.ms(1500)
        debe(civ(r, "1403") == "14030040", "si el operador ha movido el SQL, se respeta")
print("RESULTADO: silencio", app, "FALLA" if mal else "PASS"); sys.exit(bool(mal))
