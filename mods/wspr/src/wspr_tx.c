/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - emisor WSPR-2 (formato de K1JT): 28 bits de indicativo, 15 de locator y 7 de potencia, codigo
 * convolucional K=32 r=1/2, orden de bits invertido y vector de sincronia; 4 tonos separados 12000/8192 Hz. */
#include "wspr_tx.h"
#include <math.h>
#include <string.h>

/* bit alto de cada simbolo: el vector de sincronia, 162 bits, el primero en el bit 7 */
static const uint8_t sync_v[21] = { 0xC0, 0x8E, 0x25, 0xE0, 0x25, 0x02, 0xCD, 0x1A, 0x1A, 0xA9, 0x2C, 0x6A, 0x20, 0x93, 0xB3,
                                    0x47, 0x05, 0x30, 0x1A, 0xC6, 0x00 };

static int valor(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'Z' ? c - 'A' + 10 : c == ' ' ? 36 : -1;
}

int Wtx_Dbm(int d)
{
    static const int8_t fin[10] = { 0, -1, 1, 0, -1, 2, 1, 0, -1, 1 };
    d = d < 0 ? 0 : d > 60 ? 60 : d;
    return d + fin[d % 10];
}

int Wtx_Codifica(const char *call, const char *g, int dbm, uint8_t s[162])
{
    char c[7] = "      ";
    const uint32_t n = (uint32_t)strlen(call);
    /* el numero va en la tercera posicion */
    const uint32_t de = n > 2u && call[2] >= '0' && call[2] <= '9' ? 0u : n > 1u && call[1] >= '0' && call[1] <= '9' ? 1u : 9u;
    if (de > 1u || n < 3u || n + de > 6u || strlen(g) < 4u)
        return 0;
    memcpy(c + de, call, n);
    int v[6];
    for (int i = 0; i < 6; i++) {
        v[i] = valor(c[i]);
        if (v[i] < 0 || (i == 1 && v[i] > 35) || (i > 2 && v[i] < 10))
            return 0;
    }
    if (g[0] < 'A' || g[0] > 'R' || g[1] < 'A' || g[1] > 'R' || g[2] < '0' || g[2] > '9' || g[3] < '0' || g[3] > '9')
        return 0;
    uint32_t a = (uint32_t)v[0];
    a = a * 36u + (uint32_t)v[1];
    a = a * 10u + (uint32_t)v[2];
    for (int i = 3; i < 6; i++)
        a = a * 27u + (uint32_t)(v[i] - 10);
    const uint32_t m = (uint32_t)((179 - 10 * (g[0] - 'A') - (g[2] - '0')) * 180 + 10 * (g[1] - 'A') + (g[3] - '0')) * 128u + (uint32_t)Wtx_Dbm(dbm) + 64u;
    const uint64_t msg = ((uint64_t)a << 22 | m) << 14;      /* 50 bits, arriba de 64 */
    uint32_t reg = 0, k = 0, i = 0;
    memset(s, 0, 162);
    for (uint32_t b = 0; b < 81u; b++) {
        reg = reg << 1 | (b < 50u ? (uint32_t)(msg >> (63u - b)) & 1u : 0u);
        for (uint32_t j = 0; j < 2u; j++) {
            uint32_t p = reg & (j ? 0xE4613C47u : 0xF2D05351u), r;
            p ^= p >> 16; p ^= p >> 8; p ^= p >> 4; p ^= p >> 2; p ^= p >> 1;
            do {                                  /* posicion: los 8 bits de i del reves, si cabe */
                r = i++;
                r = (r & 0xF0u) >> 4 | (r & 0x0Fu) << 4;
                r = (r & 0xCCu) >> 2 | (r & 0x33u) << 2;
                r = (r & 0xAAu) >> 1 | (r & 0x55u) << 1;
            } while (r >= 162u);
            s[r] = (uint8_t)((p & 1u) << 1);
            k++;
        }
    }
    for (uint32_t b = 0; b < 162u; b++)
        s[b] |= sync_v[b / 8u] >> (7u - b % 8u) & 1u;
    return k == 162u;
}

static uint8_t sim[162];
static uint32_t n_, calla, fase, inc[4];

void Wtx_Init(const uint8_t s[162], float hz, uint32_t silencio)
{
    memcpy(sim, s, sizeof sim);
    for (int i = 0; i < 4; i++)
        inc[i] = (uint32_t)((hz + ((float)i - 1.5f) * 1.46484375f) * 536870.912f);
    n_ = fase = 0;
    calla = silencio;
}

int16_t Wtx_Muestra(int *fin)
{
    if (calla) {
        calla--;
        return 0;
    }
    if (n_ >= WTX_MUESTRAS) {
        *fin = 1;
        return 0;
    }
    float a = 16000.0f;
    const uint32_t borde = n_ < WTX_MUESTRAS / 2u ? n_ : WTX_MUESTRAS - 1u - n_;
    if (borde < 80u)                              /* 10 ms para subir y bajar: sin chasquidos */
        a *= 0.5f - 0.5f * cosf(0.0392699f * (float)borde);
    fase += inc[sim[(uint64_t)n_ * 3u >> 14]];
    n_++;
    return (int16_t)(a * sinf(1.4629180792e-9f * (float)(int32_t)fase));
}
