/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: leer spots, de una linea de cluster o del JSON de las webs. Sin nada de la radio: se prueba en el PC */
#ifndef SPOTS_H
#define SPOTS_H
#include <stdint.h>
enum { MO_CW, MO_FONIA, MO_DIGI };
typedef struct { char call[14], de[12], modo[7], ref[12], nota[34]; uint32_t hz; int16_t min; uint8_t fu, gr; } Spot;      /* min: minuto del dia UTC, -1 si no se sabe; fu: la fuente; gr: MO_ */
int  Sp_Linea(const char *l, Spot *s);                   /* 1: es un spot (DX de ...) */
enum { J_POTA, J_WWFF, J_DXSUM, J_HOLE };
void Sp_Json(const char *t, uint32_t n, int cual, void (*da)(Spot *s));      /* da: uno a uno */
void Sp_Modo(Spot *s);                                   /* pone modo y gr si no se sabe el modo */
uint32_t Sp_Dial(const Spot *s, int *modo, int *data);   /* donde poner el dial, y el modo de la radio: 0 LSB, 1 USB, 2 AM, 3 CW, 4 RTTY, 5 FM */
int  Sp_Banda(uint32_t hz);                              /* 0 = 160 m ... 11 = 6 m; 12, otra */
extern const char SP_BANDA[13][5];
#endif
