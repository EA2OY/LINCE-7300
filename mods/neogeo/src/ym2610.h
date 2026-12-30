/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: EMULA NEO, el chip de sonido YM2610: FM, tres tonos con ruido, seis voces de muestras y una mas */
#ifndef YM2610_H
#define YM2610_H
#include "../../emula/src/ym.h"
typedef struct { uint32_t a, fin; uint16_t ini, end; int16_t acc; uint8_t on, step, vol, pan; } VozA;
typedef struct {
    Ym fm;
    VozA va[6]; uint8_t va_tl, fin, masc, dir[2]; uint32_t va_f;
    struct { uint32_t a, f; int32_t v, ant; uint16_t ini, end, delta; int32_t step; uint8_t on, ctrl, vol, pan; } b;
    struct { uint8_t r[16]; uint32_t cnt[3], nc, ec, lfsr, resto; uint8_t sal, env, sube, quieta; } t;
} Ym2610;
extern uint32_t ym_va, ym_vb, ym_na, ym_nb;              /* donde empiezan en el archivo las muestras de A y las de B, y cuanto ocupan */
void Yo_Reinicia(Ym2610 *y);
void Yo_Escribe(Ym2610 *y, uint32_t p, uint8_t v);
uint8_t Yo_Lee(const Ym2610 *y, uint32_t p);
int32_t Yo_Muestra(Ym2610 *y);                           /* una, a 8 kHz */
#endif
