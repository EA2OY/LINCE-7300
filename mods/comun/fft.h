/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: FFT de base 2, en su sitio. n, potencia de dos hasta FFT_N. Solo en el hilo */
#ifndef FFT_H
#define FFT_H
#include <math.h>
#include <stdint.h>
#ifndef FFT_N
#define FFT_N 1024u
#endif
static float fft_c[FFT_N / 2u], fft_s[FFT_N / 2u];
static void Fft_Tabla(void) { for (uint32_t i = 0; i < FFT_N / 2u; i++) { const float a = 6.2831853f * (float)i / (float)FFT_N; fft_c[i] = cosf(a); fft_s[i] = -sinf(a); } }
static void Fft(float *re, float *im, uint32_t n)
{
    for (uint32_t i = 1, j = 0; i < n; i++) {
        uint32_t b = n >> 1;
        for (; j & b; b >>= 1) j ^= b;
        j ^= b;
        if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    for (uint32_t l = 1; l < n; l <<= 1) {
        const uint32_t p = FFT_N / (2u * l);
        for (uint32_t k = 0; k < l; k++) {
            const float c = fft_c[k * p], s = fft_s[k * p];
            for (uint32_t i = k; i < n; i += 2u * l) {
                const float a = re[i + l] * c - im[i + l] * s, b = re[i + l] * s + im[i + l] * c;
                re[i + l] = re[i] - a; im[i + l] = im[i] - b;
                re[i] += a; im[i] += b;
            }
        }
    }
}
#endif
