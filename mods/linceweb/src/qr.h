/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: codigos QR (ISO/IEC 18004), de octetos, versiones 1 a 5, correccion L */
#ifndef QR_H
#define QR_H
#include <stdint.h>
#define QR_MAX 106u
extern uint8_t qr_m[37][37];                             /* 1: negro */
int Qr_Haz(const char *s);                               /* los modulos de lado (21 a 37), o 0 si no cabe */
#endif
