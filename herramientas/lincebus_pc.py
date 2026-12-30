# SPDX-License-Identifier: GPL-3.0-only
"""LINCE-BUS desde fuera de la radio: como se hacen y se leen las tramas. Lo usan las pruebas; sirve de muestra para otro aparato."""
from radio_app import p
FC = 0xFB                                                # nunca FC: la radio tira la trama


def crc8(b):
    c = 0
    for v in b:
        c ^= v
        for _ in range(8): c = (c << 1 ^ 7) & 255 if c & 128 else c << 1
    return c


def cuerpo(b): return b"".join(bytes([FC, v - FC]) if v >= FC else bytes([v]) for v in b)
def trama(sub, seq, d=b"", crudo=False):
    b = bytes([sub, seq, len(d)]) + d; b += bytes([crc8(b)])
    return b"\xfe\xfe\x94\xe8\x7f" + (b if crudo else cuerpo(b)) + b"\xfd"


def abre(f):
    b, i, o = f[5:-1], 0, bytearray()
    while i < len(b):
        if b[i] == FC: i += 1; o.append(FC + b[i])
        else: o.append(b[i])
        i += 1
    return bytes(o)


SEQ = 0
def manda(r, f, puerto=0, espera=400):
    """la respuesta entera, o None"""
    c = r.m.bus.civ[puerto]; n = len(c.frames); c.send(f); fin = r.u32(p.MS) + espera
    while r.u32(p.MS) < fin:
        r.m.run(4_000_000)
        n2 = [x for x in c.frames[n:] if x[2:3] == b"\xe8"]
        if n2: r.ms(12); return n2[0]
    return None


def pide(r, sub, d=b"", puerto=0, seq=None):
    global SEQ
    if seq is None: SEQ = (SEQ + 1) & 255; seq = SEQ
    for _ in range(80):
        f = manda(r, trama(sub, seq, d), puerto)
        if not f or f[4] != 0x7F: return None
        b = abre(f); assert crc8(b) == 0 and b[0] == sub and b[1] == seq and b[2] == len(b) - 4 and len(f) <= 102, f.hex()
        if b[3:-1][:1] != b"\x80" or sub == 1: return b[3:-1]
        r.ms(20)
    return None
