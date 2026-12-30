# SPDX-License-Identifier: GPL-2.0-only
"""El teclado y los avisos del armazon (mods/comun/marco) en la radio emulada."""
FI = ("1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm_. "), ("1234567890", "()[]{}+=&%", "#@!$~^',;-", "\x01\x01/:?*_. ")
def teclea(r, t, ok=True, borra=0):
    """escribe t en el teclado abierto; borra: cuantas letras quitar antes"""
    num = 0
    for _ in range(borra): r.toca(450, 205, 60, 60)
    for c in t.lower():
        if c == " ": r.toca(234, 249, 60, 80); continue
        for n in (num, 1 - num):
            d = [(f, l.index(c)) for f, l in enumerate(FI[n]) if c in l]
            if d: break
        if n != num: r.toca(150, 249, 60, 100); num = n
        f, k = d[0]; r.toca(4 + 47 * k + 22, 60 + 42 * f + 19, 60, 80)
    if ok: r.toca(430, 249, 90, 500)
