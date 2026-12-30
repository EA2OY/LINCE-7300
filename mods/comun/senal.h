/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: el S-meter por CI-V, y su valor en dBm (S9 = -73, 6 dB por punto, como la carta S de la IARU) */
#ifndef SENAL_H
#define SENAL_H
#include <stdint.h>
#include "ic705.h"
static volatile int32_t se_s = -1;                       /* 0..255; -1 sin leer */
static volatile uint32_t se_n;                           /* lecturas */
static inline int32_t Se_dBm(int32_t s) { return s < 0 ? -127 : s <= 120 ? -127 + (s * 54 + 60) / 120 : -73 + ((s > 241 ? 121 : s - 120) * 60 + 60) / 121; }
static void Se_Lee(void)                                 /* desde ui.tick */
{
    static const uint8_t C[2] = { 0x15, 0x02 };
    uint8_t a[8];
    if (ic_civ(C, 2, a, sizeof a) < 4) return;
    se_s = (a[2] & 15) * 100 + (a[3] >> 4) * 10 + (a[3] & 15); se_n++;
}
#endif
