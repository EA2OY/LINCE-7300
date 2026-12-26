/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - RSID (Reed-Solomon ID, de Patrick Lindecker, F6CTE): el pitido de 1,4 s con el que fldigi dice en que modo se va a emitir.
 * Quince tonos de una rejilla de 16, a 10,77 Hz y 92,9 ms. Los numeros de modo son los de fldigi. */
#ifndef RSID_H
#define RSID_H
#include <stdint.h>
#define RS_PAUSA 20u                                     /* simbolos que dura lo que se emite: 15, y 5 de silencio */
uint32_t Rs_Bytes(void);
/* codigos: los que se buscan, como mucho 16. oye(k, hz): el k de la lista, y su centro */
void Rs_Init(void *mem, const uint16_t *codigos, uint32_t n, void (*oye)(uint32_t k, int32_t hz));
void Rs_Feed(void *mem, const float *x, uint32_t n);     /* a 12 kHz */
uint32_t Rs_Emite(uint16_t codigo, int32_t hz);          /* prepara; devuelve las muestras que dura, a 8 kHz */
int16_t  Rs_Muestra(int *fin);
#endif
