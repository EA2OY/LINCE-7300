# SPDX-License-Identifier: GPL-2.0-only
"""Ensayo de Neo Geo: cuantas instrucciones de la CPU de la radio cuesta un cuadro.  base/venv/Scripts/python tests/neogeo/ensayo.py JUEGO.neo CUADROS [cada]
Presupuesto por cuadro a 60 por segundo, imitando la radio (5 instrucciones por pulso de 32 MHz): 2,67 millones. El juego lo pone cada uno."""
import re, struct, subprocess, sys
from collections import OrderedDict
from pathlib import Path
import numpy as np
from PIL import Image
from unicorn import *
from unicorn.arm_const import *
R = Path(__file__).resolve().parents[2]; W = R / "work/neogeo"; W.mkdir(parents=True, exist_ok=True); B = R / "base/arm/bin/arm-none-eabi-"
t = (R / "mods/emula/src/m68k.c").read_text(encoding="utf-8").replace("a >= 0xE00000u", "(a >> 16) == 0x10u")
# las esperas de estos juegos llevan una cuenta en memoria: vale con que los registros no cambien en tres vueltas
assert "oc_n && !k_sucio" in t; t = t.replace("oc_n && !k_sucio", "oc_n && (!k_sucio || oc_n > 2u)"); s = str(R / "mods/emula/src").replace("\\", "/")
(W / "m68k_neo.c").write_text(re.sub(r'#include "(emu|m68k)\.h"', rf'#include "{s}/\1.h"', t), encoding="utf-8")
subprocess.run([str(B) + "gcc", "-O2", "-marm", "-mcpu=cortex-a9", "-mfloat-abi=soft", "-ffreestanding", "-fno-tree-loop-distribute-patterns", "-w", "-nostdlib", "-I", str(W), "-Ttext=0x10000000",
                "-Wl,-e,prepara", str(R / "tests/neogeo/neo.c"), "-lgcc", "-o", str(W / "neo.elf")], check=True)
subprocess.run([str(B) + "objcopy", "-O", "binary", str(W / "neo.elf"), str(W / "neo.bin")], check=True)
S = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.run([str(B) + "nm", str(W / "neo.elf")], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3}
d = Path(sys.argv[1]).read_bytes(); P, SF, M, V1, V2, C = struct.unpack("<6I", d[4:28]); p = np.frombuffer(d[4096:4096 + P], "<u2").byteswap().tobytes(); c = d[4096 + P + SF + M + V1 + V2:][:C]
u = Uc(UC_ARCH_ARM, UC_MODE_ARM); u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A9) if hasattr(u, "ctl_set_cpu_model") else None
for a, n in ((0x10000000, 0x400000), (0x20000000, 0x800000), (0x30000000, (C + 0xFFFFF) & ~0xFFFFF), (0x08000000, 0x100000)): u.mem_map(a, n)
u.mem_write(0x10000000, (W / "neo.bin").read_bytes()); u.mem_write(0x20000000, p); u.mem_write(0x30000000, c)
cuenta = [0]


def llama(f, mide=False):
    cuenta[0] = 0; u.reg_write(UC_ARM_REG_SP, 0x080FFF00); u.reg_write(UC_ARM_REG_LR, 0x08000000); u.emu_start(S[f], 0x08000000); return cuenta[0]


L = lambda n: struct.unpack("<I", u.mem_read(S[n], 4))[0]
llama("prepara"); N, cada = int(sys.argv[2]), int(sys.argv[3]) if len(sys.argv) > 3 else 300
med = []; ses = {k: [OrderedDict(), 0] for k in (512, 1024, 2048, 4096, 8192)}      # 700 KB de dibujos, en trozos de esos octetos
for q in range(1, N + 1):
    en = q % cada < 6
    if en: h = u.hook_add(UC_HOOK_BLOCK, lambda uc, a, n, x: cuenta.__setitem__(0, cuenta[0] + n // 4)); u.ctl_flush_tb()
    a = llama("cpu_cuadro"); b = llama("dibuja") if en or q % 2 == 0 else 0
    if en: u.hook_del(h); u.ctl_flush_tb()
    if b or q % 2 == 0:
        n = L("n_tile"); us = np.frombuffer(bytes(u.mem_read(S["usados"], n * 2)), "<u2").tolist()
        for k, (o, _) in ses.items():
            for i in dict.fromkeys(j * 128 // k for j in us):
                if i in o: o.move_to_end(i)
                else:
                    ses[k][1] += 1; o[i] = 1
                    if len(o) > 716800 // k: o.popitem(last=False)
    if en: med.append((q, a, b, n))
    if q % cada == 0:
        im = np.frombuffer(bytes(u.mem_read(S["px"], 224 * 352)), np.uint8).reshape(224, 352)[:, 16:336]; Image.fromarray(im).save(W / f"n{q:05d}.png")
        cp = u.mem_read(S["cpu"] + 64, 4); f = {k: v[1] for k, v in ses.items()}
        for v in ses.values(): v[1] = 0
        print(q, "pc", hex(struct.unpack("<I", cp)[0]), "fase", L("fase"), "| 68000", round(np.mean([m[1] for m in med]) / 1e6, 2), "M, dibujo", round(np.mean([m[2] for m in med]) / 1e6, 2), "M, dibujos", n, "| lecturas de la SD por trozo", f, flush=True); med = []
