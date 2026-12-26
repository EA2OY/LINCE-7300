# SPDX-License-Identifier: GPL-3.0-only
"""Detector de balizas NCDXF en el PC. BANCO = programa de tests/banco_balizas.c
    base/venv/Scripts/python tests/test_balizas.py"""
import os, subprocess, sys, numpy as np
FS = 12000; M = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789", ".- -... -.-. -.. . ..-. --. .... .. .--- -.- .-.. -- -. --- .--. --.- .-. ... - ..- ...- .-- -..- -.-- --.. ----- .---- ..--- ...-- ....- ..... -.... --... ---.. ----.".split()))
C = "4U1UN VE8AT W6WX KH6RS ZL6B VK6RBP JA2IGY RR9O VR2B 4S7B ZS6DN 5Z4B 4X6TU OH2B CS3B LU4AA OA4B YV5B".split()


def turno(call, hz=1000.0, ppm=22.0, tarde=0.0, rayas=True):
    dit = int(FS * 1.2 / ppm); e = []
    for l in call:
        for m in M[l]: e += [1] * dit * (3 if m == "-" else 1) + [0] * dit
        e += [0] * 2 * dit
    e = [0] * int((0.2 + tarde) * FS) + e
    if rayas:
        for a in (1, .316, .1, .0316): e += [a] * FS + [0] * int(.15 * FS)
    e = np.array((e + [0] * 10 * FS)[:10 * FS], float); return e * np.sin(2 * np.pi * hz * np.arange(len(e)) / FS) * np.sqrt(2)


def prueba(x, cual):
    y = np.concatenate([np.zeros(2 * FS), x]) if len(x) == 10 * FS else x
    return subprocess.run([os.environ["BANCO"], str(cual)], input=y.clip(-32000, 32000).astype("<i2").tobytes(), capture_output=True, check=True).stdout.split()


def main():
    g = np.random.default_rng(4); ruido = lambda: g.normal(size=12 * FS) * 300 * np.sqrt(FS / 2 / 2500); mal = 0
    for db in (0, -8, -12, -15, -18):
        ok = err = 0
        for k in range(18):
            r = prueba(ruido() + np.concatenate([np.zeros(2 * FS), turno(C[k], 1000 + g.uniform(-25, 25), 22, g.uniform(-.2, 1.0))]) * 300 * 10 ** (db / 20), k); ok += r[0] == b"1"; err = max(err, abs(int(r[1]) - db)) if r[0] == b"1" else err
        print(f"{db:4} dB: {ok}/18, error de medida hasta {err} dB"); mal += db >= -12 and ok < 17
    f = sum(prueba(ruido(), k % 18)[0] == b"1" for k in range(54)); print("ruido solo:", f, "de 54"); mal += f > 0
    f = sum(prueba(ruido() + np.concatenate([np.zeros(2 * FS), turno(C[(k * 7 + 3) % 18 if (k * 7 + 3) % 18 != k % 18 else (k + 1) % 18])]) * 300, k % 18)[0] == b"1" for k in range(36)); print("otra baliza:", f, "de 36"); mal += f > 1
    f = sum(prueba(ruido() + np.concatenate([np.zeros(FS), turno("CQTESTDE", 1000, g.uniform(18, 30)), np.zeros(FS)]) * 300, k % 18)[0] == b"1" for k in range(36)); print("otro CW encima:", f, "de 36"); mal += f > 1
    f = prueba(ruido() + 900 * np.sin(2 * np.pi * 1000 * np.arange(12 * FS) / FS), 3)[0]; print("portadora fija:", f); mal += f == b"1"
    print("RESULTADO:", "PASS" if not mal else "FAIL"); sys.exit(bool(mal))


if __name__ == "__main__": main()
