# SPDX-License-Identifier: GPL-2.0-or-later
"""EA2OY - las tablas de DOOM que no van en el WAD, y los textos en los dos idiomas.
    base/venv/Scripts/python herramientas/doom_datos.py        escribe mods/doom/DOOM.BIN
Salen del codigo libre del juego (GPL): mods/doom/datos/tablas.c, src/deh_text.h y tables.c de GBADoom.
Cabecera: 'LDM1' y ocho posiciones: estados, seres, armas, numeros, ingles, espanol, senos y el final."""
import struct, subprocess, sys, tempfile, textwrap, re
from pathlib import Path
R = Path(__file__).resolve().parents[1]
D = R / 'mods/doom'
PROG = r'''
#include <stdio.h>
#include "doomtype.h"
#include "tablas.c"
#include "deh_text.h"
int main(void) { FILE *f = fopen("tablas.bin", "wb"); const int n[4] = { sizeof defaultStates, sizeof defaultMobjinfo, sizeof defaultWeaponinfo, sizeof defaultMiscinfo };
 fwrite(n, 4, 4, f); fwrite(defaultStates, 1, n[0], f); fwrite(defaultMobjinfo, 1, n[1], f); fwrite(defaultWeaponinfo, 1, n[2], f); fwrite(&defaultMiscinfo, 1, n[3], f); fclose(f);
 f = fopen("textos.bin", "wb");
#define X(a, b) fwrite(#a "\0" b, 1, sizeof(#a "\0" b), f);
 DEH_TEXTS(X) fputc(1, f); DEH_VANILLA_TEXTS(X) fclose(f); return 0; }
'''
def compila(t):
    (t / 'p.c').write_text(PROG)
    subprocess.run([sys.executable, '-m', 'ziglang', 'cc', '-O0', '-target', 'x86-windows-gnu', '-DHAVE_CONFIG_H', '-w', '-I' + str(D / 'datos'), '-I' + str(D / 'src'), '-I' + str(R / 'base/ic_cfw_apps/sdk/include'), 'p.c', '-o', 'p.exe'], cwd=t, check=True)
    subprocess.run([str(t / 'p.exe')], cwd=t, check=True)
    return (t / 'tablas.bin').read_bytes(), (t / 'textos.bin').read_bytes()
def pares(b):
    p = b.split(b'\0')[:-1]
    return [(p[i].decode(), p[i + 1]) for i in range(0, len(p) - 1, 2)]
def bloque(ts):
    pos, cab, cuerpo = 4 * len(ts), b'', b''
    for t in ts: cab += struct.pack('<I', pos + len(cuerpo)); cuerpo += t + b'\0'
    b = cab + cuerpo
    return b + b'\0' * (-len(b) % 8)
def main():
    with tempfile.TemporaryDirectory() as t:
        tab, tx = compila(Path(t))
    a, b = tx.split(b'\0\x01', 1)
    en, van = pares(a + b'\0'), dict(pares(b))
    nombres = [n for n, _ in en]
    ing = [van.get(n, v).rstrip(b'\n') for n, v in en]
    es = dict(l.split('|', 1) for l in (D / 'datos/textos_es.txt').read_text(encoding='utf-8').splitlines() if l)
    assert not set(es) - set(nombres), set(es) - set(nombres)
    def corta(n, v): return '\n'.join('\n'.join(textwrap.wrap(p, 50)) for p in v.split('|')) if re.match('[EPTC][1-6]TEXT', n) else v
    cas = [corta(n, es[n]).encode() if n in es else v for n, v in zip(nombres, ing)]
    for n, v in zip(nombres, cas): assert v.count(b'\n') < 17, n
    fuente = (R / 'base/fuentes/GBADoom/source/tables.c').read_text(encoding='latin-1')
    def tabla(n):
        s = fuente[re.search(n + r'\[\d+\] =', fuente).end():]; s = s[s.index('{') + 1:s.index('};')]
        return [int(x, 0) for x in re.findall(r'-?(?:0x[0-9a-fA-F]+|\d+)', re.sub(r'//[^\n]*|/\*.*?\*/', '', s, flags=re.S))]
    sen, tan, ata = tabla('finesine'), tabla('finetangent'), tabla('tantoangle')
    assert (len(sen), len(tan), len(ata)) == (10240, 4096, 2049), (len(sen), len(tan), len(ata))
    for i in range(2048): assert tan[2048 + i] == -tan[2047 - i], i
    n = struct.unpack('<4i', tab[:16]); p = 16; trozos = []
    for k in n: trozos.append(tab[p:p + k] + b'\0' * (-k % 8)); p += k
    trozos += [bloque(ing), bloque(cas), struct.pack('<10240i', *sen) + struct.pack('<2048i', *tan[2048:]) + struct.pack('<2049I', *ata) + b'\0' * 4]
    pos, cab = 40, []
    for k in trozos: cab.append(pos); pos += len(k)
    sal = b'LDM1' + struct.pack('<8I', *cab, pos) + b'\0' * 4 + b''.join(trozos)
    (D / 'DOOM.BIN').write_bytes(sal)
    print(len(sal), 'bytes;', [len(k) for k in trozos])
main()
