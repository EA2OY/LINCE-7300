/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - receptor Olivia y Contestia. Sin memoria propia. */
#ifndef OLIVIA_H
#define OLIVIA_H
#include <stdint.h>
typedef struct { const char *name; uint8_t bits; uint8_t con; uint16_t bw; } Olv_Mode;
#define OLV_MODES 9u
extern const Olv_Mode olv_mode[OLV_MODES];
typedef struct { volatile uint32_t sync; volatile int32_t hz, snr10; } Olv_View;      /* hz: centro de la senal; snr10: calidad x10 */
uint32_t Olv_Bytes(void);
void Olv_Init(void *mem, uint32_t mode, int center_hz, void (*put)(char c));
void Olv_Feed(void *mem, const float *x, uint32_t n);          /* 12 kHz */
const Olv_View *Olv_Get(const void *mem);
#endif
