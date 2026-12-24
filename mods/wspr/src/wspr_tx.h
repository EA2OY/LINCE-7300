/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: emisor WSPR-2, 8 kHz */
#ifndef WSPR_TX_H
#define WSPR_TX_H
#include <stdint.h>
#define WTX_MUESTRAS 884736u                      /* 162 simbolos de 8192/12000 s */
int     Wtx_Codifica(const char *call, const char *grid, int dbm, uint8_t s[162]);   /* mensaje normal; 0 si el indicativo no cabe */
int     Wtx_Dbm(int dbm);                         /* el valor permitido mas cercano (acaba en 0, 3 o 7) */
void    Wtx_Init(const uint8_t s[162], float hz, uint32_t silencio);     /* silencio: muestras antes de empezar */
int16_t Wtx_Muestra(int *fin);
#endif
