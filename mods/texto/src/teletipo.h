/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - RTTY (45,45 baudios, 170 Hz) y PSK31 / PSK63: receptor a 12 kHz y emisor a 8 kHz. Sin memoria propia el receptor. */
#ifndef TELETIPO_H
#define TELETIPO_H
#include <stdint.h>
#include "olivia.h"
enum { TTY_RTTY, TTY_PSK31, TTY_PSK63, TTY_MODES };
extern const char *const tty_mode[TTY_MODES];
uint32_t Tty_Bytes(void);
void Tty_Init(void *mem, uint32_t mode, int center_hz, void (*put)(char c));     /* busca la estacion mas fuerte; a igualdad, la del centro */
void Tty_Feed(void *mem, const float *x, uint32_t n);
void Tty_Otra(void *mem);                                    /* suelta esta y busca otra */
const Olv_View *Tty_Get(const void *mem);
uint32_t Ttx_Init(uint32_t mode, int32_t hz, const char *texto);      /* como olivia_tx.h */
int16_t  Ttx_Muestra(int *fin);
uint32_t Ttx_Letras(void);
#endif
