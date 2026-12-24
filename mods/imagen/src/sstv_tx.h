/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: emisor SSTV, 8 kHz, los modos de sstv_modes.c */
#ifndef SSTV_TX_H
#define SSTV_TX_H
#include <stdint.h>
#define STX_W 320u
#define STX_H 256u
/* rgb: 320 x 256 x 3, debe seguir ahi; filas: las que tiene. Devuelve las muestras que dura */
uint32_t Stx_Init(uint32_t modo, const uint8_t *rgb, uint32_t filas);
uint32_t Stx_Dura(uint32_t modo);
int16_t  Stx_Muestra(int *fin);
#endif
