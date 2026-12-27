# SPDX-License-Identifier: GPL-2.0-only
"""El 68000 de EMULA frente al de Unicorn (QEMU): instrucciones al azar, mismos registros, misma memoria.
    python tests/test_68k.py m68k.dll [cuantas] [semilla]
Unicorn se cuelga o se cae con algunas: cada tanda va en su proceso, y si muere se sigue por la siguiente."""
import collections, concurrent.futures as F, ctypes as C, json, random, struct, subprocess, sys
import unicorn as U
from unicorn.m68k_const import *
sys.stdout.reconfigure(line_buffering=True)
RAM = 0xFF0000
if sys.argv[2:3] != ["tanda"]:                           # el que reparte
    N = int(sys.argv[2]) if sys.argv[2:] else 20000; sem = int(sys.argv[3]) if sys.argv[3:] else 1
    def tanda(t):
        a, b = t; sal, caidas = [], []
        while a < b:
            p = subprocess.Popen([sys.executable, __file__, sys.argv[1], "tanda", str(sem), str(a), str(b)], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
            try: o, _ = p.communicate(timeout=12)
            except subprocess.TimeoutExpired: p.kill(); o, _ = p.communicate()
            l = o.splitlines(); sal += l
            if l and l[-1] == "FIN": break
            v = [x for x in l if x.startswith("VA ")]
            if not v: caidas.append("no arranca"); break
            caidas.append(v[-1][3:]); a = int(v[-1].split()[1]) + 1
        return sal, caidas
    hechas, mal, caidas, saltadas = collections.Counter(), {}, [], 0
    with F.ThreadPoolExecutor(6) as ex:
        for sal, c in ex.map(tanda, [(a, min(a + 400, N)) for a in range(0, N, 400)]):
            caidas += c
            for x in sal:
                if x.startswith("BIEN"): hechas[int(x[5:])] += 1
                elif x == "SALTA": saltadas += 1
                elif x.startswith("MAL"): r = json.loads(x[4:]); mal.setdefault(r[0], []).append(r[1:])
    print("Unicorn se cae en", len(caidas), caidas[:12]); print("comparadas", sum(hechas.values()), dict(hechas), "saltadas", saltadas, "distintas", sum(map(len, mal.values())))
    for k, v in sorted(mal.items(), key=lambda x: -len(x[1]))[:25]: print(k, len(v), v[0][0], v[0][1][:4])
    poco = sum(hechas.values()) < N * .5 or len(hechas) < 14
    print("RESULTADO: 68000", "FAIL" if mal or poco else "PASS"); sys.exit(bool(mal or poco))
L = C.CDLL(sys.argv[1]); sem, INI, FIN = map(int, sys.argv[3:6]); rnd = random.Random()
def nueva():
    u = U.Uc(U.UC_ARCH_M68K, U.UC_MODE_BIG_ENDIAN); u.ctl_set_cpu_model(UC_CPU_M68K_M68000); u.mem_map(0xFF0000, 0x10000); u.mem_map(0, 0x1000); u.mem_write(0x100, b"\x40\xf8\x08\x00" + b"\x4e\x71" * 8); return u
DR = [UC_M68K_REG_D0 + i for i in range(8)]; AR = [UC_M68K_REG_A0 + i for i in range(8)]
regs = (C.c_uint32 * 18)(); mem = (C.c_uint8 * 65536)()
def genera():
    while 1:
        op = rnd.getrandbits(16)
        if sem % 2 == 0 and rnd.random() < .7: op = op & 0xFFF | 0x4000 * rnd.randrange(2)      # las semillas pares, mas de 0 y 4
        g = op >> 12
        if g in (10, 15): continue
        m, r = op >> 3 & 7, op & 7
        if op in (0x4AFC, 0x4E70, 0x4E72, 0x4E73) or op & 0xFFF0 == 0x4E40 or op & 0xFFF0 == 0x4E60 or op == 0x4E76: continue
        if g == 4 and (op & 0xFFC0 in (0x46C0, 0x40C0)): continue                 # SR
        if g == 0 and op & 0xFF in (0x7C, 0x3C): continue
        if g == 4 and op & 0x1C0 == 0x180: continue                                # CHK
        if g in (1, 2, 3) and (op >> 6 & 7 == 7 and op >> 9 & 7 > 1 or m == 7 and r > 4 or g == 1 and (m == 1 or op >> 6 & 7 == 1)): continue
        if g == 4 and (op & 0x1C0 == 0x1C0 or op & 0xFF80 == 0x4E80 or op & 0xFFC0 == 0x4840) and (m in (1, 3, 4) or m == 0 and op & 0xFFC0 != 0x4840 or m == 7 and r > 3): continue
        if g == 4 and op & 0xFB80 == 0x4880 and m and (m == 1 or m == (3 if not op & 0x400 else 4) or m == 7 and r > (3 if op & 0x400 else 1)): continue
        if g in (0, 4) and m == 1 and not (g == 0 and op & 0x138 == 0x108) and op & 0xFFF8 not in (0x4E58,) and op & 0xFF00 != 0x4E00: continue
        if g in (0, 4) and m == 7 and r > 1 and not (g == 4 and (op & 0x1C0 == 0x1C0 or op & 0xFF80 == 0x4E80 or op & 0xFFC0 in (0x4840, 0x44C0, 0x4C80, 0x4CC0))) and not (g == 0 and op & 0xFFC0 in (0x800,) or g == 0 and op & 0x1C0 == 0x100): continue
        if g in (8, 9, 11, 12, 13) and op & 0x100 and op >> 6 & 3 != 3 and (m == 7 and r > 1 or op & 0xF1F8 == 0xC180): continue
        if g in (9, 13) and op & 0x138 in (0x108,) and op >> 6 & 3 == 0 and (r == 7 or op >> 9 & 7 == 7): continue      # el byte con A7: el de verdad cuenta de dos en dos
        if op in (0x4E5F, 0x4E97): continue                    # UNLK A7 y JSR (A7): el 68000 mira A7 antes de moverlo; Unicorn, despues
        if g not in (1, 2, 3, 4, 6, 7) and m == 7 and r > 4 and not (g == 14 and op >> 6 & 3 != 3): continue
        return op
for it in range(INI, FIN):
    rnd.seed(sem * 10000019 + it); uc = nueva(); q = 0x4000; pc = RAM + q
    op = genera(); ext = [rnd.getrandbits(16) & 0xF8FF for _ in range(4)]      # sin escala ni formato largo: son del 68020
    print("VA", it, f"{op:04x}")
    if op & 0xFFB8 == 0x48A0: ext[0] &= ~(0x80 >> (op & 7))      # MOVEM que guarda su propio registro: el 68000 guarda el valor de antes; Unicorn, el del 68020
    if op >> 12 == 6 or (op >> 12 == 5 and op >> 3 & 31 == 25): ext[0] = rnd.randrange(-2000, 2000) * 2 & 0xFFFF; op = op & ~1 if op >> 12 == 6 else op
    d = [rnd.choice([rnd.getrandbits(32), rnd.getrandbits(32), rnd.getrandbits(5), 0, 0xFFFFFFFF, 0x80000000, 0x7FFF, 0x8000]) for _ in range(8)]
    a = [0xFF0000 | (rnd.randrange(0x1000, 0xF000) & ~1) for _ in range(8)]
    # los indices grandes se irian de la memoria: se apunta a la misma ventana de 64 KB
    ccr = rnd.getrandbits(5)
    blk = bytes(rnd.getrandbits(8) for _ in range(256)) * 256
    bcd = op & 0xF1F0 in (0x8100, 0xC100) or op & 0xFFC0 == 0x4800
    if bcd: blk = bytes(x // 16 % 10 * 16 + x % 16 % 10 for x in blk); d = [int(f"{x % 100000000:08d}", 16) for x in d]      # solo cifras de verdad: con las otras cada uno hace una cosa
    code = struct.pack(">5H", op, *ext) + b"\x4e\x71" * 4
    blk = blk[:q] + code + blk[q + len(code):]
    for i in range(8): regs[i] = d[i]; regs[8 + i] = a[i]
    regs[16] = pc; regs[17] = 0x2700 | ccr
    C.memmove(mem, blk, 65536)
    if L.prueba(regs, mem): print("SALTA"); continue       # ha tocado algo que no es la memoria
    largo = regs[16] - pc; salta = op >> 12 == 6 or op & 0xF0F8 == 0x50C8 or op >> 7 == 0x9D or op in (0x4E75, 0x4E77) or not 2 <= largo <= 10
    if not salta:                                        # leer SR desde fuera no pone al dia los indicadores: que lo escriba la propia maquina, detras
        blk = blk[:q + largo] + b"\x40\xf8\x08\x00" + blk[q + largo + 4:]
        for i in range(8): regs[i] = d[i]; regs[8 + i] = a[i]
        regs[16] = pc; regs[17] = 0x2700 | ccr; C.memmove(mem, blk, 65536); L.prueba(regs, mem)
        if bytes(mem)[q:q + largo + 4] != blk[q:q + largo + 4]: print("SALTA"); continue
    uc.mem_write(RAM, blk)
    for i in range(8): uc.reg_write(DR[i], d[i]); uc.reg_write(AR[i], a[i])
    uc.reg_write(UC_M68K_REG_SR, 0x2700 | ccr); uc.reg_write(UC_M68K_REG_A7, a[7])
    try: uc.emu_start(pc, 0xFFFFFFF0, count=1 if salta else 2)
    except U.UcError: print("SALTA"); continue
    ud = [uc.reg_read(x) for x in DR]; ua = [uc.reg_read(x) for x in AR]; up = uc.reg_read(UC_M68K_REG_PC) - (0 if salta else 4); um = bytes(uc.mem_read(RAM, 65536))
    us = regs[17] & 31 if salta else uc.mem_read(0x801, 1)[0] & 31
    k = f"{op >> 12:X}" + (f"{op >> 6 & 63:02x}" if op >> 12 in (0, 4, 5) else f"{op >> 6 & 7}" + ("r" if op >> 3 & 7 < 2 else "m"))
    print("BIEN", op >> 12)
    ms = regs[17] & 31
    if op >> 12 == 4 and op & 0xFFC0 == 0x4AC0 and op >> 3 & 7 or op >> 12 == 4 and op >> 6 & 7 == 3 and op >> 9 & 7 == 5: um = bytes(mem)      # TAS
    md, ma = list(regs[:8]), list(regs[8:16])
    if bcd: ms &= ~10; us &= ~10       # N y V de BCD: sin definir
    if op & 0xF8C0 == 0xE0C0 and op & 0x600 < 0x400: ms = us = 0; um = bytes(mem)      # AS y LS en memoria: aqui falla Unicorn (mira el bit que no es). La cuenta es la misma que en un registro
    if op & 0xF0C0 == 0x80C0 and us & 2 and ms & 2: ms &= ~12; us &= ~12                      # division que no cabe
    if (md, ma, ms, regs[16]) != (ud, ua, us, up) or bytes(mem) != um:
        print('MAL', json.dumps([k, f"{op:04x} " + " ".join(f"{x:04x}" for x in ext), [f"d{i} {d[i]:x} mio {md[i]:x} suyo {ud[i]:x}" for i in range(8) if md[i] != ud[i]] + [f"a{i} {a[i]:x} mio {ma[i]:x} suyo {ua[i]:x}" for i in range(8) if ma[i] != ua[i]] + ([f"ccr {ccr:02x} mio {ms:02x} suyo {us:02x}"] if ms != us else []) + ([f"pc mio {regs[16]:x} suyo {up:x}"] if regs[16] != up else []) + ([f"memoria {[hex(i) for i in range(65536) if mem[i] != um[i]][:6]}"] if bytes(mem) != um else []), [f"{x:x}" for x in d]]))
print("FIN")
