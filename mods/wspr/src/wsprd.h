/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - receptor WSPR-2. Sin memoria propia. */
#ifndef WSPRD_H
#define WSPRD_H
#include <stdint.h>
typedef struct { char call[14], grid[8]; int8_t dbm, snr, drift; int16_t dt10; int32_t hz10; } Wspr_Spot;   /* hz10: audio x10 */
uint32_t Wsprd_Bytes(void);
void     Wsprd_Init(void *mem);
/* empieza a guardar 119,5 s alrededor de center_hz (WSPR: 1500). El turno anterior queda aparte para descifrarlo. */
void     Wsprd_Begin(void *mem, float center_hz);
void     Wsprd_Feed(void *mem, const int16_t *x, uint32_t n); /* 12 kHz */
uint32_t Wsprd_Fill(const void *mem);                         /* muestras guardadas a 375 Hz */
int      Wsprd_Full(const void *mem);
/* Descifra el turno que se esta guardando al llamar. busy() se llama a menudo: puede seguir con Feed e incluso
 * empezar UN turno nuevo; si devuelve 1 se abandona. */
uint32_t Wsprd_Decode(void *mem, Wspr_Spot *out, uint32_t max, int (*busy)(void));
/* Portadora mas fuerte de los ultimos n (<= 8192) puntos: frecuencia de audio en Hz; *ratio: cuanto destaca (dB) */
float    Wsprd_Tone(void *mem, uint32_t n, float *ratio);
int      Wsprd_Unpack(const uint8_t *msg, Wspr_Spot *s);
#endif
