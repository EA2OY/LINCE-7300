/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: emisor Olivia y Contestia, 8 kHz */
#ifndef OLIVIA_TX_H
#define OLIVIA_TX_H
#include <stdint.h>
uint32_t Otx_Init(uint32_t modo, int32_t centro_hz, const char *texto);   /* prepara; devuelve las muestras que dura. El texto debe seguir ahi */
int16_t  Otx_Muestra(int *fin);
uint32_t Otx_Letras(void);                                                /* letras ya emitidas */
#endif
