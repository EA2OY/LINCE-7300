/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: EMULA, el YM2612 de la Mega Drive: seis voces de cuatro operadores, y la de muestras */
#ifndef YM_H
#define YM_H
#include <stdint.h>
typedef struct { uint32_t fase, paso; uint16_t att, sl, tl; uint8_t est, on, ar, d1, d2, rr, ks, mul, dt, am, rar, rd1, rd2, rrr; } YmOp;
typedef struct { YmOp o[4]; int16_t fb[2]; uint16_t fn; uint8_t blo, alg, fbk, pan, ams, pms, kc, alto; } YmCh;
typedef struct {
    YmCh c[6];
    uint16_t f3[3]; uint8_t b3[3], a3, modo, dir[2], dac_on, lfo_on, lfo_v, est; uint8_t lfo; int16_t dac; int32_t dacs, dacn;
    uint32_t cnt, eac, lac; int32_t ta, tb; uint16_t na; uint8_t nb;
} Ym;
void Ym_Reinicia(Ym *y);
void Ym_Escribe(Ym *y, uint32_t p, uint8_t v);           /* p: 0 a 3 */
void Ym_Linea(Ym *y, int32_t n);                         /* pasan n / 256 de sus muestras: relojes y muestra directa */
int32_t Ym_Muestra(Ym *y);                               /* una, a 8 kHz */
#endif
