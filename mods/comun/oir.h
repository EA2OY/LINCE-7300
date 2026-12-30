/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: lo que recibe la radio, de 48 a 8 kHz con filtro. Solo enteros: corre en una interrupcion */
#ifndef OIR_H
#define OIR_H
#include <stdint.h>
/* x: las 36 muestras de on_audio; y: 6 a 8 kHz. Pasa hasta 3 kHz y quita lo de mas de 4,5 */
static inline void Oir_8k(const int16_t *x, int16_t y[6])
{
    static const int16_t H[24] = { -35, -30, -19, 2, 36, 82, 130, 162, 157, 95, -33, -218, -428, -610, -695, -616, -318, 219, 974, 1880, 2833, 3706, 4374, 4736 };
    static int16_t v[96];
    static uint32_t n;                                   /* anillo doble: 48 muestras seguidas siempre */
    for (uint32_t k = 0; k < 6u; k++) {
        for (uint32_t i = 0; i < 6u; i++) { v[n] = v[n + 48u] = *x++; if (++n == 48u) n = 0; }
        const int16_t *const p = v + n;
        int32_t s = 0;
        for (uint32_t i = 0; i < 24u; i++) s += H[i] * ((int32_t)p[i] + p[47u - i]) >> 1;
        s >>= 14;
        y[k] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
    }
}
#endif
