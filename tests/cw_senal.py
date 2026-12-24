# SPDX-License-Identifier: GPL-3.0-only
"""Telegrafia para las pruebas: manipulador con flancos de 5 ms, vaiven de mano y desvanecimiento."""
import numpy as np
FS = 12000
M = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/?=", ".- -... -.-. -.. . ..-. --. .... .. .--- -.- .-.. -- -. --- .--. --.- .-. ... - ..- ...- .-- -..- -.-- --.. "
         "----- .---- ..--- ...-- ....- ..... -.... --... ---.. ----. -..-. ..--.. -...-".split()))


def cw(texto, wpm, hz, vaiven=0.0, qsb=0.0, sem=1):
    g, u, r = np.random.default_rng(sem), 1.2 / wpm, []
    for p in texto.split(" "):
        for c in p:
            for e in M[c]:
                r += [(1, u * (3 if e == "-" else 1)), (0, u)]
            r[-1] = (0, 3 * u)
        r[-1] = (0, 7 * u)
    env = np.concatenate([np.full(max(1, int(d * (1 + g.normal() * vaiven) * FS)), float(v)) for v, d in r])
    k = np.hanning(int(0.005 * FS) + 2); env = np.convolve(env, k / k.sum(), "same")
    t = np.arange(len(env)) / FS
    return env * np.sin(2 * np.pi * hz * t + sem) * (1 - qsb * (0.5 + 0.5 * np.sin(2 * np.pi * t / 7)))


def mezcla(partes, ruido_db=0.0, sem=2):
    """partes: (inicio s, SNR en 2500 Hz, senal de amplitud 1)"""
    n = int(max(a * FS + len(x) for a, _, x in partes) + 10 * FS)
    s = np.random.default_rng(sem).normal(size=n) * np.sqrt((FS / 2) / 2500)
    for a, db, x in partes:
        i = int(a * FS); s[i:i + len(x)] += x * np.sqrt(2) * 10 ** (db / 20)
    return s * 0.02
