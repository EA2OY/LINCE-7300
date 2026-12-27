/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: una instruccion suelta de cada procesador de 8 bits, para tests/test_8bit.py */
#include <stdlib.h>
#ifdef DE_NES
#include "../mods/emula/src/nes.c"
void Au(int32_t v) { (void)v; }
/* r: pc a x y s p; m: 64 KB (solo 0-7FF y 6000-7FFF). Devuelve los ciclos */
__declspec(dllexport) int prueba(uint32_t *r, uint8_t *m)
{
    static uint8_t *tab[4], hoja[4][8192];
    if (!N) { N = calloc(1, sizeof *N); rom_tabla = tab; for (int i = 0; i < 4; i++) tab[i] = hoja[i]; rom_paginas = 4; n_prg8 = 4; n_chr1 = 8; rom_entera = 1; mapa = 0; mapea(); }
    memcpy(N->ram, m, 2048); memcpy(N->wram, m + 0x6000, 8192); N->wr_on = 1;
    N->pc = (uint16_t)r[0]; N->a = (uint8_t)r[1]; N->x = (uint8_t)r[2]; N->y = (uint8_t)r[3]; N->s = (uint8_t)r[4]; N->p = (uint8_t)r[5]; N->nmi = N->irq = N->jam = 0;
    N->cic = 1; corre();
    r[0] = N->pc; r[1] = N->a; r[2] = N->x; r[3] = N->y; r[4] = N->s; r[5] = N->p;
    memcpy(m, N->ram, 2048); memcpy(m + 0x6000, N->wram, 8192);
    return 1 - N->cic;
}
#elif defined(DE_GB)
#include "../mods/emula/src/gb.c"
void Au(int32_t v) { (void)v; }
/* r: pc sp a f b c d e h l; memoria: C000-DFFF y FF80-FFFE */
__declspec(dllexport) int prueba(uint32_t *r, uint8_t *m)
{
    static uint8_t *tab[4], hoja[4][8192];
    if (!G) { G = calloc(1, sizeof *G); rom_tabla = tab; for (int i = 0; i < 4; i++) tab[i] = hoja[i]; rom_paginas = 4; rom_entera = 1; n_bk = 2; G->rb = 1; mapea(); }
    memcpy(G->wram, m + 0xC000, 8192); memcpy(G->hram, m + 0xFF80, 127);
    G->pc = (uint16_t)r[0]; G->sp = (uint16_t)r[1]; G->a = (uint8_t)r[2]; G->f = (uint8_t)r[3]; G->b = (uint8_t)r[4]; G->c = (uint8_t)r[5]; G->d = (uint8_t)r[6]; G->e = (uint8_t)r[7]; G->h = (uint8_t)r[8]; G->l = (uint8_t)r[9];
    G->cic = 1; G->halt = 0; una();
    r[0] = G->pc; r[1] = G->sp; r[2] = G->a; r[3] = G->f; r[4] = G->b; r[5] = G->c; r[6] = G->d; r[7] = G->e; r[8] = G->h; r[9] = G->l;
    memcpy(m + 0xC000, G->wram, 8192); memcpy(m + 0xFF80, G->hram, 127);
    return 1 - G->cic;
}
#else
#include <string.h>
#include "../mods/emula/src/z80.h"
static uint8_t *mm; static uint32_t sal;
static uint8_t le(uint32_t a) { return mm[a]; }
static void es(uint32_t a, uint8_t v) { mm[a] = v; }
static uint8_t en(uint32_t p) { return (uint8_t)(p * 7u + (p >> 8) + 3u); }
static void sa(uint32_t p, uint8_t v) { sal = p << 8 | v; }
/* r: pc sp af bc de hl ix iy af2 bc2 de2 hl2 i r wz iff im salida */
__declspec(dllexport) int prueba(uint32_t *r, uint8_t *m)
{
    static Z80 z;
    Z = &z; memset(Z, 0, sizeof z); mm = m; z80_lee = le; z80_escribe = es; z80_entra = en; z80_sale = sa; sal = 0;
    Z->pc = (uint16_t)r[0]; Z->sp = (uint16_t)r[1]; Z->a = (uint8_t)(r[2] >> 8); Z->f = (uint8_t)r[2]; Z->b = (uint8_t)(r[3] >> 8); Z->c = (uint8_t)r[3]; Z->d = (uint8_t)(r[4] >> 8); Z->e = (uint8_t)r[4]; Z->h = (uint8_t)(r[5] >> 8); Z->l = (uint8_t)r[5];
    Z->ix = (uint16_t)r[6]; Z->iy = (uint16_t)r[7]; Z->af2 = (uint16_t)r[8]; Z->bc2 = (uint16_t)r[9]; Z->de2 = (uint16_t)r[10]; Z->hl2 = (uint16_t)r[11]; Z->i = (uint8_t)r[12]; Z->r = (uint8_t)r[13]; Z->wz = (uint16_t)r[14]; Z->iff1 = Z->iff2 = r[15] & 1u; Z->im = (uint8_t)r[16];
    Z80_Corre(1);
    r[0] = Z->pc; r[1] = Z->sp; r[2] = (uint32_t)Z->a << 8 | Z->f; r[3] = (uint32_t)Z->b << 8 | Z->c; r[4] = (uint32_t)Z->d << 8 | Z->e; r[5] = (uint32_t)Z->h << 8 | Z->l; r[6] = Z->ix; r[7] = Z->iy; r[8] = Z->af2; r[9] = Z->bc2; r[10] = Z->de2; r[11] = Z->hl2; r[12] = Z->i; r[15] = Z->iff2; r[16] = Z->im; r[17] = sal;
    return Z->halt ? 4 : 1 - Z->cic;
}
#endif
