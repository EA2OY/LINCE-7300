# SPDX-License-Identifier: GPL-2.0-only
"""El 6502, el de la Game Boy y el Z80 de EMULA frente a otros escritos aparte, aqui, a partir de las tablas de cada uno.
    python tests/test_8bit.py nes|gb|z80 biblioteca.dll [cuantas] [semilla]      Compara registros, memoria y ciclos."""
import ctypes as C, random, sys
cual, dll = sys.argv[1:3]; N = int(sys.argv[3]) if sys.argv[3:] else 60000; rnd = random.Random(int(sys.argv[4]) if sys.argv[4:] else 1)
L = C.CDLL(dll); R = (C.c_uint32 * 18)(); MEM = (C.c_uint8 * 65536)()
class Fuera(Exception): pass
s8 = lambda v: v - 256 if v & 128 else v
class Mem:
    def __init__(s, base, ok): s.b, s.ok, s.w = base, ok, {}
    def __getitem__(s, a):
        a = s.ok(a); return s.w.get(a, s.b[a])
    def __setitem__(s, a, v): s.w[s.ok(a)] = v & 255
# ---------------------------------------------------------------- 6502
MOD = {}; NOM = {}
def tabla6502():
    I = "ora and eor adc sta lda cmp sbc".split(); J = "asl rol lsr ror . . dec inc".split(); K = "slo rla sre rra sax lax dcp isc".split()
    M1 = ["izx", "zp", "imm", "abs", "izy", "zpx", "aby", "abx"]
    for i, n in enumerate(I):
        for k, m in enumerate(M1): NOM[i << 5 | k << 2 | 1] = (n, m)
    NOM[0x89] = ("nop", "imm")
    for i, n in enumerate(J):
        if n == ".": continue
        for k, m in ((1, "zp"), (3, "abs"), (5, "zpx"), (7, "abx")): NOM[i << 5 | k << 2 | 2] = (n, m)
        if i < 4: NOM[i << 5 | 0x0A] = (n, "acc")
    for i, n in enumerate(K):
        for k, m in enumerate(M1):
            if k == 2 or (n == "sax" and k > 5) or (n == "sax" and k == 4): continue
            if n in ("sax", "lax"): m = {"zpx": "zpy", "abx": "aby"}.get(m, m)
            if n == "lax" and k == 6: continue
            NOM[i << 5 | k << 2 | 3] = (n, m)
    for o, n, m in ((0xA2, "ldx", "imm"), (0xA6, "ldx", "zp"), (0xAE, "ldx", "abs"), (0xB6, "ldx", "zpy"), (0xBE, "ldx", "aby"), (0xA0, "ldy", "imm"), (0xA4, "ldy", "zp"), (0xAC, "ldy", "abs"), (0xB4, "ldy", "zpx"), (0xBC, "ldy", "abx"), (0x86, "stx", "zp"), (0x8E, "stx", "abs"), (0x96, "stx", "zpy"), (0x84, "sty", "zp"), (0x8C, "sty", "abs"), (0x94, "sty", "zpx"), (0xE0, "cpx", "imm"), (0xE4, "cpx", "zp"), (0xEC, "cpx", "abs"), (0xC0, "cpy", "imm"), (0xC4, "cpy", "zp"), (0xCC, "cpy", "abs"), (0x24, "bit", "zp"), (0x2C, "bit", "abs"), (0x4C, "jmp", "abs"), (0x6C, "jmpi", "abs"), (0x20, "jsr", "abs"), (0x0B, "anc", "imm"), (0x2B, "anc", "imm"), (0x4B, "alr", "imm"), (0x6B, "arr", "imm"), (0xCB, "axs", "imm"), (0xEB, "sbc", "imm")): NOM[o] = (n, m)
    for o, n in zip((0x60, 0x40, 0x08, 0x28, 0x48, 0x68, 0x88, 0xA8, 0xC8, 0xE8, 0x18, 0x38, 0x58, 0x78, 0x98, 0xB8, 0xD8, 0xF8, 0x8A, 0x9A, 0xAA, 0xBA, 0xCA, 0xEA), "rts rti php plp pha pla dey tay iny inx clc sec cli sei tya clv cld sed txa txs tax tsx dex nop".split()): NOM[o] = (n, "imp")
    for o in (0x1A, 0x3A, 0x5A, 0x7A, 0xDA, 0xFA): NOM[o] = ("nop", "imp")
    for o in (0x80, 0x82, 0xC2, 0xE2): NOM[o] = ("nop", "imm")
    for o in (0x04, 0x44, 0x64): NOM[o] = ("nop", "zp")
    for o in (0x14, 0x34, 0x54, 0x74, 0xD4, 0xF4): NOM[o] = ("nop", "zpx")
    for o in (0x1C, 0x3C, 0x5C, 0x7C, 0xDC, 0xFC): NOM[o] = ("nop", "abx")
    NOM[0x0C] = ("nop", "abs")
    for i in range(8): NOM[i << 5 | 0x10] = ("b" + str(i), "rel")
def mos(r, m):
    pc, a, x, y, s, p = r; op = m[pc]; pc += 1; n, mo = NOM[op]; e = None; cr = 0
    def rd(): nonlocal pc; v = m[pc]; pc += 1; return v
    def nz(v): nonlocal p; p = p & 0x7D | (v & 0x80) | (0 if v & 255 else 2); return v & 255
    if mo == "imm": e = pc; pc += 1
    elif mo == "zp": e = rd()
    elif mo == "zpx": e = rd() + x & 255
    elif mo == "zpy": e = rd() + y & 255
    elif mo in ("abs", "abx", "aby"): e = rd(); e |= rd() << 8; b = e; e = e + {"abs": 0, "abx": x, "aby": y}[mo] & 65535; cr = (b ^ e) >> 8 != 0
    elif mo == "izx": b = rd() + x & 255; e = m[b] | m[b + 1 & 255] << 8
    elif mo == "izy": b = rd(); b = m[b] | m[b + 1 & 255] << 8; e = b + y & 65535; cr = (b ^ e) >> 8 != 0
    ciclos = {"imm": 2, "zp": 3, "zpx": 4, "zpy": 4, "abs": 4, "abx": 4, "aby": 4, "izx": 6, "izy": 5, "imp": 2, "acc": 2, "rel": 2}[mo]
    rmw = n in "asl rol lsr ror dec inc slo rla sre rra dcp isc".split() and mo != "acc"
    if rmw: ciclos = {"zp": 5, "zpx": 6, "abs": 6, "abx": 7, "aby": 7, "izx": 8, "izy": 8}[mo]
    elif n == "sta" and mo in ("abx", "aby", "izy"): ciclos += 1
    elif cr and mo in ("abx", "aby", "izy"): ciclos += 1
    def push(v): nonlocal s; m[256 + s] = v; s = s - 1 & 255
    def pop(): nonlocal s; s = s + 1 & 255; return m[256 + s]
    def adc(v):
        nonlocal a, p; t = a + v + (p & 1); p = p & 0xBE | (t > 255) | (0x40 if (a ^ t) & (v ^ t) & 128 else 0); a = nz(t)
    def cmp(q, v): nonlocal p; p = p & 0xFE | (q >= v); nz(q - v)
    def sh(k, v):
        nonlocal p; c = p & 1
        if k == "asl": p = p & 0xFE | v >> 7; v = v << 1
        elif k == "rol": p = p & 0xFE | v >> 7; v = v << 1 | c
        elif k == "lsr": p = p & 0xFE | v & 1; v >>= 1
        else: p = p & 0xFE | v & 1; v = v >> 1 | c << 7
        return nz(v)
    if n in ("ora", "and", "eor"): v = m[e]; a = nz(a | v if n == "ora" else a & v if n == "and" else a ^ v)
    elif n == "adc": adc(m[e])
    elif n == "sbc": adc(m[e] ^ 255)
    elif n == "sta": m[e] = a
    elif n == "lda": a = nz(m[e])
    elif n == "ldx": x = nz(m[e])
    elif n == "ldy": y = nz(m[e])
    elif n == "lax": a = x = nz(m[e])
    elif n == "stx": m[e] = x
    elif n == "sty": m[e] = y
    elif n == "sax": m[e] = a & x
    elif n == "cmp": cmp(a, m[e])
    elif n == "cpx": cmp(x, m[e])
    elif n == "cpy": cmp(y, m[e])
    elif n in ("asl", "rol", "lsr", "ror"):
        if mo == "acc": a = sh(n, a)
        else: m[e] = sh(n, m[e])
    elif n in ("inc", "dec"): m[e] = nz(m[e] + (1 if n == "inc" else -1))
    elif n in ("slo", "rla", "sre", "rra"):
        v = sh({"slo": "asl", "rla": "rol", "sre": "lsr", "rra": "ror"}[n], m[e]); m[e] = v
        if n == "slo": a = nz(a | v)
        elif n == "rla": a = nz(a & v)
        elif n == "sre": a = nz(a ^ v)
        else: adc(v)
    elif n == "dcp": v = m[e] - 1 & 255; m[e] = v; cmp(a, v)
    elif n == "isc": v = m[e] + 1 & 255; m[e] = v; adc(v ^ 255)
    elif n == "bit": v = m[e]; p = p & 0x3D | v & 0xC0 | (0 if v & a else 2)
    elif n == "jmp": pc = e; ciclos = 3
    elif n == "jmpi": pc = m[e] | m[e & 0xFF00 | e + 1 & 255] << 8; ciclos = 5
    elif n == "jsr": q = pc - 1; push(q >> 8); push(q & 255); pc = e; ciclos = 6
    elif n == "rts": pc = (pop() | pop() << 8) + 1 & 65535; ciclos = 6
    elif n == "rti": p = pop() & 0xEF | 0x20; pc = pop() | pop() << 8; ciclos = 6
    elif n == "php": push(p | 0x30); ciclos = 3
    elif n == "plp": p = pop() & 0xEF | 0x20; ciclos = 4
    elif n == "pha": push(a); ciclos = 3
    elif n == "pla": a = nz(pop()); ciclos = 4
    elif n == "anc": a = nz(a & m[e]); p = p & 0xFE | a >> 7
    elif n == "alr": a = sh("lsr", a & m[e])
    elif n == "arr": a = a & m[e]; a = nz(a >> 1 | (p & 1) << 7); p = p & 0xBE | a >> 6 & 1 | ((a >> 6 ^ a >> 5) & 1) << 6
    elif n == "axs": t = (a & x) - m[e]; p = p & 0xFE | (t >= 0); x = nz(t)
    elif n[0] == "b" and n[1:].isdigit():
        k = int(n[1:]); v = s8(rd()); f = [0x80, 0x40, 1, 2][k >> 1]
        if bool(p & f) == bool(k & 1): t = pc + v & 65535; ciclos += 1 + ((t ^ pc) >> 8 != 0); pc = t
    elif n == "tax": x = nz(a)
    elif n == "tay": y = nz(a)
    elif n == "txa": a = nz(x)
    elif n == "tya": a = nz(y)
    elif n == "tsx": x = nz(s)
    elif n == "txs": s = x
    elif n == "inx": x = nz(x + 1)
    elif n == "iny": y = nz(y + 1)
    elif n == "dex": x = nz(x - 1)
    elif n == "dey": y = nz(y - 1)
    elif n in ("clc", "sec", "cli", "sei", "clv", "cld", "sed"): f = {"c": 1, "i": 4, "v": 64, "d": 8}[n[2]]; p = p & ~f | (f if n[0] == "s" else 0)
    return [pc & 65535, a, x, y, s, p | 0x20], ciclos
# ---------------------------------------------------------------- Game Boy
def sm83(r, m):
    pc, sp = r[:2]; A, F, q = r[2], r[3], {0: r[4], 1: r[5], 2: r[6], 3: r[7], 4: r[8], 5: r[9]}; t = 4
    z, n_, h, c = F >> 7, F >> 6 & 1, F >> 5 & 1, F >> 4 & 1
    def rd(): nonlocal pc, t; v = m[pc]; pc = pc + 1 & 65535; t += 4; return v
    op = m[pc]; pc = pc + 1 & 65535
    hl = lambda: q[4] << 8 | q[5]
    def get(i):
        nonlocal t
        if i == 6: t += 4; return m[hl()]
        return A if i == 7 else q[i]
    def put(i, v):
        nonlocal t, A
        if i == 6: t += 4; m[hl()] = v
        elif i == 7: A = v & 255
        else: q[i] = v & 255
    g16 = lambda i: sp if i == 3 else q[2 * i] << 8 | q[2 * i + 1]
    def p16(i, v):
        nonlocal sp
        if i == 3: sp = v & 65535
        else: q[2 * i] = v >> 8 & 255; q[2 * i + 1] = v & 255
    def push(v): nonlocal sp, t; m[sp - 1 & 65535] = v >> 8; m[sp - 2 & 65535] = v & 255; sp = sp - 2 & 65535; t += 12
    def pop(): nonlocal sp, t; v = m[sp] | m[sp + 1 & 65535] << 8; sp = sp + 2 & 65535; t += 8; return v
    def alu(k, v):
        nonlocal A, z, n_, h, c
        if k < 2: cc = c & k; s = A + v + cc; h = (A & 15) + (v & 15) + cc > 15; c = s > 255; n_ = 0; A = s & 255
        elif k in (2, 3, 7):
            cc = c if k == 3 else 0; s = A - v - cc; h = (A & 15) < (v & 15) + cc; c = s < 0; n_ = 1
            if k == 7: z = s & 255 == 0; return
            A = s & 255
        elif k == 4: A &= v; h, n_, c = 1, 0, 0
        elif k == 5: A ^= v; h = n_ = c = 0
        else: A |= v; h = n_ = c = 0
        z = A == 0
    cond = lambda i: (z if i < 2 else c) == (i & 1)
    x, y, w = op >> 6, op >> 3 & 7, op & 7
    if op == 0xCB:
        o = rd(); x, y, w = o >> 6, o >> 3 & 7, o & 7; v = get(w)
        if x == 0:
            c0 = c
            if y in (0, 2, 4): c = v >> 7; v = v << 1 | {0: c, 2: c0, 4: 0}[y]
            elif y == 6: c = 0; v = v >> 4 | v << 4
            else: c = v & 1; v = v >> 1 | {1: c << 7, 3: c0 << 7, 5: v & 128, 7: 0}[y]
            v &= 255; z = v == 0; n_ = h = 0; put(w, v)
        elif x == 1: z = not v >> y & 1; n_ = 0; h = 1
        else: put(w, v & ~(1 << y) if x == 2 else v | 1 << y)
    elif x == 1: put(y, get(w))
    elif x == 2: alu(y, get(w))
    elif x == 0:
        if w == 0:
            if y == 0: pass
            elif y == 1: a = rd() | rd() << 8; m[a] = sp & 255; m[a + 1 & 65535] = sp >> 8; t += 8
            else:
                d = s8(rd())
                if y == 3 or cond(y - 4): pc = pc + d & 65535; t += 4
        elif w == 1:
            if y & 1: a, b = hl(), g16(y >> 1); n_ = 0; h = (a & 4095) + (b & 4095) > 4095; c = a + b > 65535; p16(2, a + b); t += 4
            else: v = rd() | rd() << 8; p16(y >> 1, v)
        elif w == 2:
            a = [g16(0), g16(1), hl(), hl()][y >> 1]; t += 4
            if y & 1: A = m[a]
            else: m[a] = A
            if y >> 1 == 2: p16(2, a + 1)
            if y >> 1 == 3: p16(2, a - 1)
        elif w == 3: p16(y >> 1, g16(y >> 1) + (-1 if y & 1 else 1)); t += 4
        elif w == 4: v = get(y); h = v & 15 == 15; v = v + 1 & 255; z = v == 0; n_ = 0; put(y, v)
        elif w == 5: v = get(y); h = v & 15 == 0; v = v - 1 & 255; z = v == 0; n_ = 1; put(y, v)
        elif w == 6: put(y, rd())
        else:
            if y < 4:
                c0 = c
                if y in (0, 2): c = A >> 7; A = (A << 1 | (c if y == 0 else c0)) & 255
                else: c = A & 1; A = A >> 1 | (c if y == 1 else c0) << 7
                z = n_ = h = 0
            elif y == 4:
                k = 0
                if h or (not n_ and A & 15 > 9): k = 6
                if c or (not n_ and A > 0x99): k |= 0x60; c = 1
                A = (A - k if n_ else A + k) & 255; z = A == 0; h = 0
            elif y == 5: A ^= 255; n_ = h = 1
            elif y == 6: c = 1; n_ = h = 0
            else: c ^= 1; n_ = h = 0
    else:
        if op in (0xE0, 0xF0): a = 0xFF00 | rd(); t += 4; (m.__setitem__(a, A) if op == 0xE0 else None); A = m[a]
        elif op in (0xE2, 0xF2): a = 0xFF00 | q[1]; t += 4; (m.__setitem__(a, A) if op == 0xE2 else None); A = m[a]
        elif op in (0xEA, 0xFA): a = rd() | rd() << 8; t += 4; (m.__setitem__(a, A) if op == 0xEA else None); A = m[a]
        elif op in (0xE8, 0xF8):
            u = rd(); v = sp + s8(u) & 65535; h = (sp & 15) + (u & 15) > 15; c = (sp & 255) + u > 255; z = n_ = 0
            if op == 0xE8: sp = v; t += 8
            else: p16(2, v); t += 4
        elif w == 0:
            t += 4
            if cond(y): pc = pop(); t += 4
        elif w == 1:
            if y & 1 == 0:
                v = pop()
                if y == 6: A = v >> 8; z, n_, h, c = v >> 7 & 1, v >> 6 & 1, v >> 5 & 1, v >> 4 & 1
                else: p16(y >> 1, v)
            elif y in (1, 3): pc = pop(); t += 4
            elif y == 5: pc = hl()
            else: sp = hl(); t += 4
        elif w == 2 or op == 0xC3:
            a = rd() | rd() << 8
            if op == 0xC3 or cond(y): pc = a; t += 4
        elif w == 4 or op == 0xCD:
            a = rd() | rd() << 8
            if op == 0xCD or cond(y): push(pc); pc = a
        elif w == 5: push(((A << 8) | (z << 7 | n_ << 6 | h << 5 | c << 4)) if y == 6 else g16(y >> 1))
        elif w == 6: alu(y, rd())
        elif w == 7: push(pc); pc = y * 8
    return [pc, sp, A, int(z) << 7 | int(n_) << 6 | int(h) << 5 | int(c) << 4] + [q[i] for i in range(6)], t
# ---------------------------------------------------------------- Z80
PAR = [4 if bin(i).count("1") % 2 == 0 else 0 for i in range(256)]
def z80(r, m):
    pc, sp, af, bc, de, hl, ix, iy, af2, bc2, de2, hl2, I, _, wz, iff, im, _ = r; sal = 0
    A, F = af >> 8, af & 255; g = {"B": bc >> 8, "C": bc & 255, "D": de >> 8, "E": de & 255, "H": hl >> 8, "L": hl & 255}; XY = {"": None, "I": ix, "Y": iy}; pre = ""; t = 0
    def rd(): nonlocal pc; v = m[pc]; pc = pc + 1 & 65535; return v
    rd16 = lambda: rd() | rd() << 8
    m16 = lambda a: m[a] | m[a + 1 & 65535] << 8
    def w16(a, v): m[a] = v & 255; m[a + 1 & 65535] = v >> 8
    S53 = lambda v: v & 0xA8
    sz = lambda v: v & 0xA8 | (0 if v & 255 else 0x40)
    def HL(): return XY[pre] if pre else g["H"] << 8 | g["L"]
    def sHL(v):
        if pre: XY[pre] = v & 65535
        else: g["H"], g["L"] = v >> 8 & 255, v & 255
    N8 = "BCDEHL.A"
    def ge(i):
        n = N8[i]
        if n == "A": return A
        if pre and n in "HL": return XY[pre] >> 8 if n == "H" else XY[pre] & 255
        return g[n]
    def se(i, v):
        nonlocal A
        n = N8[i]; v &= 255
        if n == "A": A = v
        elif pre and n in "HL": XY[pre] = v << 8 | XY[pre] & 255 if n == "H" else XY[pre] & 0xFF00 | v
        else: g[n] = v
    pr = lambda a: g[a[0]] << 8 | g[a[1]]
    def spr(a, v): g[a[0]], g[a[1]] = v >> 8 & 255, v & 255
    def rp(i): return sp if i == 3 else HL() if i == 2 else pr(("BC", "DE")[i])
    def srp(i, v):
        nonlocal sp
        if i == 3: sp = v & 65535
        elif i == 2: sHL(v)
        else: spr(("BC", "DE")[i], v)
    def addr():
        nonlocal t, wz
        if not pre: return HL()
        wz = HL() + s8(rd()) & 65535; t += 8; return wz
    def push(v): nonlocal sp; sp = sp - 2 & 65535; w16(sp, v)
    def pop(): nonlocal sp; v = m16(sp); sp = sp + 2 & 65535; return v
    cond = lambda i: bool(F & (0x40, 1, 4, 0x80)[i >> 1]) == bool(i & 1)
    def alu(k, v):
        nonlocal A, F
        if k < 4 or k == 7:
            sub = k in (2, 3, 7); c = F & 1 if k in (1, 3) else 0; s = A - v - c if sub else A + v + c; res = s & 255
            hf = ((A & 15) - (v & 15) - c < 0) if sub else (A & 15) + (v & 15) + c > 15
            sa, sv = s8(A), s8(v); st = sa - sv - c if sub else sa + sv + c
            F = (res & 0x80) | (0 if res else 0x40) | ((v if k == 7 else res) & 0x28) | (0x10 if hf else 0) | (4 if not -128 <= st <= 127 else 0) | (2 if sub else 0) | (1 if s < 0 or s > 255 else 0)
            if k != 7: A = res
        else: A = [A & v, A ^ v, A | v][k - 4]; F = sz(A) | PAR[A] | (0x10 if k == 4 else 0)
    op = rd()
    while op in (0xDD, 0xFD): pre = "I" if op == 0xDD else "Y"; op = rd(); t += 4
    t += 4; x, y, z = op >> 6, op >> 3 & 7, op & 7
    if op == 0xCB:
        if pre: a = wz = HL() + s8(rd()) & 65535; o = rd(); v = m[a]; t = 23
        else: o = rd(); w = o & 7; v = m[HL()] if w == 6 else ge(w); a = HL(); t = 15 if w == 6 else 8
        x, y, w = o >> 6, o >> 3 & 7, o & 7
        if x == 1:
            b = v >> y & 1; F = F & 1 | 0x10 | (0x80 if y == 7 and b else 0) | (0 if b else 0x44) | ((wz >> 8 if pre or w == 6 else v) & 0x28); t -= 3 if pre or w == 6 else 0
        else:
            if x == 0:
                cc = F & 1
                if y in (0, 2, 4, 6): c = v >> 7; v = v << 1 & 255 | (c, 0, cc, 0, 0, 0, 1)[y]
                else: c = v & 1; v = v >> 1 | (0, c << 7, 0, cc << 7, 0, v & 128, 0, 0)[y]
                F = sz(v) | PAR[v] | c
            else: v = v & ~(1 << y) if x == 2 else v | 1 << y
            if pre or w == 6: m[a] = v
            if w != 6: pre_, pre = pre, ""; se(w, v); pre = pre_
    elif op == 0xED:
        pre = ""; op = rd(); x, y, z = op >> 6, op >> 3 & 7, op & 7; t += 4
        if x == 1:
            if z == 0:
                p = pr("BC"); v = (p * 7 + (p >> 8) + 3) & 255; t += 4; F = F & 1 | sz(v) | PAR[v]
                if y != 6: se(y, v)
            elif z == 1: sal = pr("BC") << 8 | (0 if y == 6 else ge(y)); t += 4
            elif z == 2:
                a, b, c = HL(), rp(y >> 1), F & 1; sub = not y & 1; s = a - b - c if sub else a + b + c; res = s & 65535; sa = a - 65536 if a & 32768 else a; sb = b - 65536 if b & 32768 else b; st = sa - sb - c if sub else sa + sb + c
                hf = (a & 4095) - (b & 4095) - c < 0 if sub else (a & 4095) + (b & 4095) + c > 4095
                F = res >> 8 & 0xA8 | (0 if res else 0x40) | (0x10 if hf else 0) | (4 if not -32768 <= st <= 32767 else 0) | (2 if sub else 0) | (s < 0 or s > 65535); wz = a + 1 & 65535; sHL(res); t += 7
            elif z == 3:
                a = rd16(); t += 12
                if y & 1: srp(y >> 1, m16(a))
                else: w16(a, rp(y >> 1))
            elif z == 4: v, A = A, 0; alu(2, v)
            elif z == 5: pc = pop(); t += 6
            elif z == 6: im = (0, 0, 1, 2)[y & 3]
            elif y < 4:
                t += 1
                if y == 0: I = A
                elif y == 2: A = I; F = F & 1 | sz(A) | (4 if iff & 1 else 0)
            elif y < 6:
                v = m[HL()]; t += 10
                if y == 4: m[HL()] = v >> 4 | (A & 15) << 4; A = A & 0xF0 | v & 15
                else: m[HL()] = v << 4 & 0xF0 | A & 15; A = A & 0xF0 | v >> 4
                F = F & 1 | sz(A) | PAR[A]
        elif x == 2 and y >= 4 and z < 4:
            d = -1 if y & 1 else 1; t += 8; rep = y >= 6; B = g["B"]
            if z == 0:
                v = m[HL()]; m[pr("DE")] = v; sHL(HL() + d & 65535); spr("DE", pr("DE") + d & 65535); spr("BC", pr("BC") - 1 & 65535); n = v + A; F = F & 0xC1 | (n & 8) | (0x20 if n & 2 else 0) | (4 if pr("BC") else 0); otra = pr("BC") != 0
            elif z == 1:
                v = m[HL()]; res = A - v & 255; hf = (A & 15) < (v & 15); sHL(HL() + d & 65535); spr("BC", pr("BC") - 1 & 65535); n = res - hf; F = F & 1 | res & 128 | (0 if res else 0x40) | (0x10 if hf else 0) | (4 if pr("BC") else 0) | 2 | (n & 8) | (0x20 if n & 2 else 0); otra = pr("BC") != 0 and res != 0
            elif z == 2:
                p = pr("BC"); v = (p * 7 + (p >> 8) + 3) & 255; m[HL()] = v; sHL(HL() + d & 65535); g["B"] = B - 1 & 255; k = v + (g["C"] + d & 255); F = sz(g["B"]) | (2 if v & 128 else 0) | (0x11 if k > 255 else 0) | PAR[k & 7 ^ g["B"]]; otra = g["B"] != 0
            else:
                v = m[HL()]; g["B"] = B - 1 & 255; sal = pr("BC") << 8 | v; sHL(HL() + d & 65535); k = v + g["L"]; F = sz(g["B"]) | (2 if v & 128 else 0) | (0x11 if k > 255 else 0) | PAR[k & 7 ^ g["B"]]; otra = g["B"] != 0
            if rep and otra: pc = pc - 2 & 65535; t += 5
    elif x == 1:
        if y == 6 and z == 6: pass
        elif z == 6: v = m[addr()]; pre = ""; se(y, v); t += 3
        elif y == 6: a = addr(); pre = ""; m[a] = ge(z); t += 3
        else: se(y, ge(z))
    elif x == 2:
        if z == 6: alu(y, m[addr()]); t += 3
        else: alu(y, ge(z))
    elif x == 0:
        if z == 0:
            if y == 1: n = A << 8 | F; A, F, af2 = af2 >> 8, af2 & 255, n
            elif y >= 2:
                d = s8(rd()); t += 3
                if y == 2: g["B"] = g["B"] - 1 & 255; ok = g["B"] != 0; t += 1
                else: ok = y == 3 or cond(y - 4)
                if ok: pc = pc + d & 65535; t += 5
        elif z == 1:
            if y & 1: a, b = HL(), rp(y >> 1); s = a + b; F = F & 0xC4 | s >> 8 & 0x28 | (0x10 if (a & 4095) + (b & 4095) > 4095 else 0) | (s > 65535); sHL(s & 65535); t += 7
            else: srp(y >> 1, rd16()); t += 6
        elif z == 2:
            if y < 4:
                a = pr("DE" if y & 2 else "BC"); t += 3
                if y & 1: A = m[a]
                else: m[a] = A
            else:
                a = rd16(); t += 12 if y < 6 else 9
                if y == 4: w16(a, HL())
                elif y == 5: sHL(m16(a))
                elif y == 6: m[a] = A
                else: A = m[a]
        elif z == 3: srp(y >> 1, rp(y >> 1) + (-1 if y & 1 else 1) & 65535); t += 2
        elif z in (4, 5):
            if y == 6: a = addr(); v = m[a]; t += 7
            else: v = ge(y)
            w = (v + 1 if z == 4 else v - 1) & 255; F = F & 1 | sz(w) | (0x10 if (v & 15 == 15 if z == 4 else v & 15 == 0) else 0) | (4 if v == (127 if z == 4 else 128) else 0) | (2 if z == 5 else 0)
            if y == 6: m[a] = w
            else: se(y, w)
        elif z == 6:
            if y == 6: a = addr(); m[a] = rd(); t += 6 if not pre else 3
            else: se(y, rd()); t += 3
        elif y < 4:
            cc = F & 1
            if y in (0, 2): c = A >> 7; A = A << 1 & 255 | (c if y == 0 else cc)
            else: c = A & 1; A = A >> 1 | (c if y == 1 else cc) << 7
            F = F & 0xC4 | A & 0x28 | c
        elif y == 4:
            k = (6 if F & 16 or A & 15 > 9 else 0) | (0x60 if F & 1 or A > 0x99 else 0); w = (A - k if F & 2 else A + k) & 255; F = sz(w) | PAR[w] | (A ^ w) & 16 | F & 2 | (1 if k & 0x60 else 0); A = w
        elif y == 5: A ^= 255; F = F & 0xC5 | 0x12 | A & 0x28
        elif y == 6: F = F & 0xC4 | A & 0x28 | 1
        else: F = F & 0xC4 | A & 0x28 | (16 if F & 1 else 1)
    else:
        if z == 0:
            t += 1
            if cond(y): pc = pop(); t += 6
        elif z == 1:
            if y & 1 == 0:
                v = pop(); t += 6
                if y == 6: A, F = v >> 8, v & 255
                else: srp(y >> 1, v)
            elif y == 1: pc = pop(); t += 6
            elif y == 3: bc_, de_, hl_ = pr("BC"), pr("DE"), g["H"] << 8 | g["L"]; spr("BC", bc2); spr("DE", de2); g["H"], g["L"] = hl2 >> 8, hl2 & 255; bc2, de2, hl2 = bc_, de_, hl_
            elif y == 5: pc = HL()
            else: sp = HL(); t += 2
        elif z == 2:
            a = rd16(); t += 6
            if cond(y): pc = a
        elif z == 3:
            if y == 0: pc = rd16(); t += 6
            elif y == 2: v = rd(); sal = (A << 8 | v) << 8 | A; t += 7
            elif y == 3: p = A << 8 | rd(); A = (p * 7 + (p >> 8) + 3) & 255; t += 7
            elif y == 4: v = m16(sp); w16(sp, HL()); sHL(v); t += 15
            elif y == 5: a = pr("DE"); spr("DE", g["H"] << 8 | g["L"]); g["H"], g["L"] = a >> 8, a & 255
            elif y == 6: iff = 0
            elif y == 7: iff = 1
        elif z == 4:
            a = rd16(); t += 6
            if cond(y): push(pc); pc = a; t += 7
        elif z == 5:
            if y & 1 == 0: push(A << 8 | F if y == 6 else rp(y >> 1)); t += 7
            elif y == 1: a = rd16(); push(pc); pc = a; t += 13
        elif z == 6: alu(y, rd()); t += 3
        else: push(pc); pc = y * 8; t += 7
    return [pc, sp, A << 8 | F, pr("BC"), pr("DE"), g["H"] << 8 | g["L"], XY["I"], XY["Y"], af2, bc2, de2, hl2, I, None, None, iff & 1, im, sal], t
# ----------------------------------------------------------------
tabla6502()
base = bytearray(rnd.getrandbits(8) for _ in range(65536))
def fuera(a): raise Fuera
okn = lambda a: a & 0x7FF if (a & 65535) < 0x2000 else a if 0x6000 <= a < 0x8000 else fuera(a)
okg = lambda a: a if 0xC000 <= a < 0xE000 or 0xFF80 <= a < 0xFFFF else fuera(a)
okz = lambda a: a & 65535
RARAS = {0x02, 0x12, 0x22, 0x32, 0x42, 0x52, 0x62, 0x72, 0x92, 0xB2, 0xD2, 0xF2, 0x8B, 0xAB, 0x93, 0x9B, 0x9C, 0x9E, 0x9F, 0xBB, 0}
mal, bien, salta = {}, 0, 0
ops = set()
for it in range(N):
    b = bytes(rnd.getrandbits(8) for _ in range(4)); b8 = lambda: rnd.choice((rnd.getrandbits(8), rnd.getrandbits(8), 0, 255, 127, 128))
    if cual == "nes":
        op = b[0]
        if op in RARAS: continue
        if NOM[op][1][:2] == "ab": b = bytes((op, b[1], b[2] & 31 if b[2] & 1 else 0x60 | b[2] & 31))
        pc = rnd.randrange(0x6000, 0x7FF0); r = [pc, b8(), b8(), b8(), rnd.getrandbits(8), rnd.getrandbits(8) & 0xEF | 0x20]; ok, mod = okn, mos; k = f"{op:02X} {NOM[op]}"
    elif cual == "gb":
        op = b[0]
        if op in (0x10, 0x76, 0xD3, 0xDB, 0xDD, 0xE3, 0xE4, 0xEB, 0xEC, 0xED, 0xF4, 0xFC, 0xFD, 0xF3, 0xFB, 0xD9): continue
        if op in (0xEA, 0xFA, 0x08): b = bytes((op, b[1], 0xC0 | b[2] & 31))
        if op in (0xE0, 0xF0): b = bytes((op, 0x80 | b[1] % 127))
        pc = rnd.randrange(0xC000, 0xDFF0); r = [pc, rnd.randrange(0xC004, 0xDFF0), b8(), rnd.getrandbits(8) & 0xF0, 0xC0 | b8() & 31, b8(), 0xC0 | b8() & 31, b8(), 0xC0 | b8() & 31, b8()]; ok, mod = okg, sm83; k = f"{op:02X}" + (f" {b[1]:02X}" if op == 0xCB else "")
        if op in (0xE2, 0xF2): r[5] = 0x80 | r[5] % 127
    else:
        p = rnd.choice(((), (), (0xCB,), (0xED,), (0xDD,), (0xFD,), (0xDD, 0xCB, b[2]))); b = bytes(p) + bytes(rnd.getrandbits(8) for _ in range(4))
        if p == (0xED,) and not (0x40 <= b[1] < 0x80 or b[1] & 0xE4 == 0xA0) or p == (0xED,) and b[1] in (0x4F, 0x5F, 0x7F, 0x77): continue
        i = len(p) if p in ((), (0xDD,), (0xFD,)) else 1
        if i < 2 and b[i] in (0xDD, 0xFD, 0xCB, 0xED, 0x76) and p in ((), (0xDD,), (0xFD,)): continue
        pc = rnd.randrange(0, 0xFFF0); w = lambda: b8() << 8 | b8(); r = [pc] + [w() for _ in range(11)] + [b8(), 0, w(), rnd.getrandbits(1), rnd.randrange(3), 0]; ok, mod = okz, z80; k = " ".join(f"{x:02X}" for x in b[:len(p) + 1])
    base[pc:pc + len(b)] = b; m = Mem(base, ok)
    try: q, t = mod(list(r), m)
    except Fuera: salta += 1; continue
    if any(pc <= a < pc + 4 for a in m.w): salta += 1; continue
    for i, v in enumerate(r): R[i] = v
    C.memmove(MEM, (C.c_uint8 * 65536).from_buffer(base), 65536) if it % 500 == 0 or cual != "x" else None
    tt = L.prueba(R, MEM); bien += 1; ops.add(k)
    d = [f"r{i} era {r[i]:x} suyo {R[i]:x} modelo {v:x}" for i, v in enumerate(q) if v is not None and R[i] != v]
    e = bytearray(base)
    for a, v in m.w.items(): e[a] = v
    if bytes(MEM) != bytes(e): d.append("memoria")
    if tt != t: d.append(f"ciclos {tt} modelo {t}")
    if d: mal.setdefault(k, []).append((b.hex(), d))
print("comparadas", bien, "saltadas", salta, "instrucciones distintas", len(ops), "mal", len(mal))
for k, v in sorted(mal.items())[:40]: print(k, len(v), v[0])
print("RESULTADO:", cual, "FAIL" if mal or bien < N // 4 else "PASS"); sys.exit(bool(mal))
