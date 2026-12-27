/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: EMULA, el 68000 de la Mega Drive */
#ifndef M68K_H
#define M68K_H
#include <stdint.h>
typedef struct {
    uint32_t d[8], a[8], pc, otra;                       /* otra: la pila que no se usa (usuario o supervisor) */
    uint32_t n, z, v, c, x;                              /* n: bit 31. z: 0 si el resultado es cero. v, c, x: 0 o 1 */
    uint8_t s, t, im, para, irq;
    int32_t cic;
} M68;
extern M68 *K;
extern uint8_t *k_ram;                                   /* 64 KB, a partir de E00000 */
uint32_t k_lee16(uint32_t a);                            /* lo que no es cartucho ni memoria */
uint32_t k_lee8(uint32_t a);
void k_esc16(uint32_t a, uint32_t v);
void k_esc8(uint32_t a, uint32_t v);
void k_atiende(uint32_t nivel);                          /* interrupcion aceptada */
void M68_Reinicia(void);
void M68_Corre(int32_t n);
uint32_t M68_SR(void);
void M68_PonSR(uint32_t v);
uint32_t M68_Lee16(uint32_t a);
#endif
