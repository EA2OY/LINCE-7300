/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: para tests/test_68k.py */
#include "../mods/emula/src/emu.h"
#include "../mods/emula/src/m68k.h"
uint32_t rom_tam, rom_paginas; uint8_t **rom_tabla;
uint8_t *Pg(uint32_t n) { (void)n; return 0; }
static int fuera; int k_impar;
uint32_t k_lee16(uint32_t a) { (void)a; fuera = 1; return 0; }
uint32_t k_lee8(uint32_t a) { (void)a; fuera = 1; return 0; }
void k_esc16(uint32_t a, uint32_t v) { (void)a; (void)v; fuera = 1; }
void k_esc8(uint32_t a, uint32_t v) { (void)a; (void)v; fuera = 1; }
void k_atiende(uint32_t n) { (void)n; }
__declspec(dllexport) int prueba(uint32_t *r, uint8_t *m)
{
    static M68 k;
    K = &k; memset(K, 0, sizeof k); k_ram = m; fuera = k_impar = 0;
    for (int i = 0; i < 8; i++) { K->d[i] = r[i]; K->a[i] = r[8 + i]; }
    K->s = 1; K->pc = r[16]; M68_PonSR(r[17]);
    M68_Corre(1);
    for (int i = 0; i < 8; i++) { r[i] = K->d[i]; r[8 + i] = K->a[i]; }
    r[16] = K->pc; r[17] = M68_SR();
    return fuera || k_impar;                             /* en direccion impar, el de verdad da error: no hay nada que comparar */
}
