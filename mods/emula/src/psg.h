/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: EMULA, el SN76489 de las Sega: tres tonos y un ruido */
#ifndef PSG_H
#define PSG_H
#include <stdint.h>
typedef struct { uint16_t r[8]; int32_t cnt[4]; uint16_t lfsr; uint8_t cual, sal[4], pan; } Psg;
void Psg_Reinicia(Psg *p);
void Psg_Escribe(Psg *p, uint8_t v);
int32_t Psg_Muestra(Psg *p, int32_t n);                  /* la media de n pasos (reloj / 16) */
#endif
