# SPDX-License-Identifier: GPL-3.0-only
"""Prueba el enlace USB de memorias_cb.py con un puerto falso: eco, tramas ajenas, trozos y silencio."""
import sys, types
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "memorias"))
import memorias_cb as cb
puertos = []


class Falso:
    dtr = rts = True
    muda = False
    def __init__(self): self.b = b""; self.escrito = []; puertos.append(self)
    def open(self): assert self.dtr is False and self.rts is False, "DTR/RTS activos al abrir"
    def reset_input_buffer(self): self.b = b""
    def write(self, t):
        self.escrito.append(t)
        if not self.muda:                    # eco + aviso de dial a todos + respuesta
            self.b += t + bytes.fromhex("fefe0094000000001400fd") + b"\xfe\xfe\xe0\x94\x19\x00\x94\xfd"
    def read(self, n): r, self.b = self.b[:3], self.b[3:]; return r


sys.modules["serial"] = types.SimpleNamespace(Serial=Falso)
radio = cb.Radio(cb.por_usb("COMx", 19200))
radio.identifica()
puertos[0].muda = True
try:
    radio.identifica(); raise SystemExit("FAIL")
except cb.ErrorRadio as e:
    assert "no responde" in str(e)
assert len(puertos[0].escrito) == 4          # 1 + 3 intentos
print("RESULTADO: PASS USB")
