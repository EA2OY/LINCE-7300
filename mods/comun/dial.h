/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: donde esta la radio, preguntado poco a poco por CI-V. Solo leer; Di_Tick, desde App_Tick */
#ifndef DIAL_H
#define DIAL_H
#include <stdint.h>
#include "ic705.h"
static volatile int32_t dl_modo = -1, dl_data = -1;      /* 0 LSB, 1 USB, 2 AM, 3 CW, 4 RTTY, 5 FM, 7 CW-R, 8 RTTY-R */
static volatile uint32_t dl_hz;
static void Dl_Tick(uint32_t ms)
{
    static uint32_t u, cual;
    uint8_t a[16];
    if (ms - u < 120u) return;
    u = ms;
    dl_hz = ic_frequency_hz();
    const uint8_t c[2][2] = { { 0x04, 0 }, { 0x1A, 0x06 } };
    cual ^= 1u;
    const int n = ic_civ(c[cual], cual ? 2 : 1, a, sizeof a);
    if (!cual && n >= 2) dl_modo = a[1] >> 4 ? -1 : a[1];
    if (cual && n >= 3) dl_data = a[2] != 0;
}
static inline const char *Dl_Nombre(void)
{
    static const char *const N[9] = { "LSB", "USB", "AM", "CW", "RTTY", "FM", "--", "CW", "RTTY" }, *const D[2] = { "LSB-D", "USB-D" };
    return dl_modo < 0 || dl_modo > 8 ? "--" : dl_data > 0 && dl_modo < 2 ? D[dl_modo] : N[dl_modo];
}
#endif
