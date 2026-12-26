/* SPDX-License-Identifier: GPL-3.0-only - EA2OY (ver rsid.h) */
#include "rsid.h"
#include <math.h>
#include <string.h>

#define N      1024u                                     /* la mitad es senal: medio tono por raya */
#define SIM    512u                                      /* muestras de un simbolo, a 5512,5 por segundo */
#define PASO   (12000.0f / 5512.5f)
#define RAYAS  448u                                      /* tono mas bajo: de 300 a 2700 Hz */
#define DESDE  56u
#define HIST   29u                                       /* medios simbolos entre el primero y el ultimo, y uno */
#define FALLOS 3u                                        /* simbolos mal, de 15 */

typedef struct {
    void (*oye)(uint32_t k, int32_t hz);
    uint32_t n, nb, h, llenos, calla;
    float pos, ant;
    uint8_t cod[16][15];
    float buf[SIM], cs[N / 2u][2], z[N][2], p[RAYAS + 32u];
    uint8_t max[HIST][RAYAS];
} Rs;

/* multiplicar por dos en GF(16), con x^4 + x^3 + 1 */
static uint32_t por(uint32_t a, uint32_t b)
{
    uint32_t r = 0;
    for (; b; b >>= 1) {
        if (b & 1u)
            r ^= a;
        a = a & 8u ? a << 1 ^ 25u : a << 1;
    }
    return r;
}

static void codifica(uint32_t c, uint8_t t[15])
{
    static const uint8_t raiz[12] = { 2, 4, 8, 9, 11, 15, 7, 14, 5, 10, 13, 3 };
    memset(t, 0, 15);
    t[0] = (uint8_t)(c >> 8 & 15u);
    t[1] = (uint8_t)(c >> 4 & 15u);
    t[2] = (uint8_t)(c & 15u);
    for (uint32_t i = 0; i < 12u; i++) {
        for (uint32_t j = 14; j; j--)
            t[j] = (uint8_t)(t[j - 1u] ^ por(t[j], raiz[i]));
        t[0] = (uint8_t)por(t[0], raiz[i]);
    }
}

uint32_t Rs_Bytes(void) { return sizeof(Rs); }

void Rs_Init(void *mem, const uint16_t *codigos, uint32_t n, void (*oye)(uint32_t, int32_t))
{
    Rs *const r = mem;
    memset(r, 0, sizeof *r);
    r->oye = oye;
    r->n = n < 16u ? n : 16u;
    for (uint32_t i = 0; i < r->n; i++)
        codifica(codigos[i], r->cod[i]);
    for (uint32_t i = 0; i < N / 2u; i++) {
        r->cs[i][0] = cosf(6.28318531f * (float)i / N);
        r->cs[i][1] = -sinf(6.28318531f * (float)i / N);
    }
}

static void medio_simbolo(Rs *r)
{
    float (*const z)[2] = r->z;
    for (uint32_t i = 0; i < N; i++) {                   /* al reves de bits, con ceros detras */
        uint32_t j = 0;
        for (uint32_t b = 0; b < 10u; b++)
            j |= (i >> b & 1u) << (9u - b);
        z[j][0] = i < SIM ? r->buf[i] : 0.0f;
        z[j][1] = 0.0f;
    }
    for (uint32_t m = 1; m < N; m <<= 1)
        for (uint32_t k = 0; k < m; k++) {
            const float c = r->cs[k * (N / 2u / m)][0], s = r->cs[k * (N / 2u / m)][1];
            for (uint32_t i = k; i < N; i += 2u * m) {
                float *const a = z[i], *const b = z[i + m];
                const float x = b[0] * c - b[1] * s, y = b[0] * s + b[1] * c;
                b[0] = a[0] - x; b[1] = a[1] - y;
                a[0] += x; a[1] += y;
            }
        }
    for (uint32_t i = 0; i < RAYAS + 32u; i++) {
        const float *const a = z[DESDE + i];
        r->p[i] = a[0] * a[0] + a[1] * a[1];
    }
    uint8_t *const m = r->max[r->h];
    for (uint32_t i = 0; i < RAYAS; i++) {
        uint32_t k = 0;
        for (uint32_t j = 1; j < 16u; j++)
            if (r->p[i + 2u * j] > r->p[i + 2u * k])
                k = j;
        m[i] = (uint8_t)k;
    }
    r->h = (r->h + 1u) % HIST;                           /* ahora, el mas viejo */
    if (r->calla)
        r->calla--;
    if (r->llenos < HIST && ++r->llenos < HIST)
        return;
    uint32_t mejor = FALLOS + 1u, cual = 0, raya = 0;
    for (uint32_t i = 0; i < RAYAS; i++)
        for (uint32_t c = 0; c < r->n; c++) {
            uint32_t mal = 0;
            for (uint32_t s = 0; s < 15u && mal < mejor; s++)
                mal += r->max[(r->h + 2u * s) % HIST][i] != r->cod[c][s];
            if (mal < mejor) {
                mejor = mal; cual = c; raya = i;
            }
        }
    if (mejor <= FALLOS && !r->calla) {
        r->calla = 2u * RS_PAUSA;                        /* el mismo sale tambien medio simbolo y una raya mas alla */
        r->oye(cual, (int32_t)((float)(DESDE + raya + 14u) * (5512.5f / N) + 0.5f));      /* el centro es el tono 7 */
    }
}

void Rs_Feed(void *mem, const float *x, uint32_t n)
{
    Rs *const r = mem;
    for (uint32_t i = 0; i < n; i++) {
        for (; r->pos < 1.0f; r->pos += PASO) {
            r->buf[r->nb++] = r->ant + (x[i] - r->ant) * r->pos;
            if (r->nb == SIM) {
                medio_simbolo(r);
                memmove(r->buf, r->buf + SIM / 2u, SIM / 2u * sizeof *r->buf);
                r->nb = SIM / 2u;
            }
        }
        r->pos -= 1.0f;
        r->ant = x[i];
    }
}

/* ---- emitir ---- */
#define LARGO(k) ((k) * 8192000u / 11025u)               /* muestras hasta el simbolo k */
static uint8_t tono[15];
static uint32_t at, sim, fase;
static float abajo;

uint32_t Rs_Emite(uint16_t codigo, int32_t hz)
{
    codifica(codigo, tono);
    at = sim = fase = 0;
    abajo = (float)hz - 7.0f * 11025.0f / 1024.0f;
    return LARGO(RS_PAUSA);
}

int16_t Rs_Muestra(int *fin)
{
    float y = 0.0f;
    if (sim < 15u) {
        fase += (uint32_t)((abajo + (float)tono[sim] * 11025.0f / 1024.0f) * (4294967296.0f / 8000.0f));
        y = sinf(1.4629180792e-9f * (float)(int32_t)fase);
        const uint32_t queda = LARGO(15u) - at;
        y *= at < 40u ? (float)at / 40.0f : queda < 40u ? (float)queda / 40.0f : 1.0f;      /* sin chasquidos */
    }
    if (++at >= LARGO(sim + 1u) && ++sim >= RS_PAUSA)
        *fin = 1;
    return (int16_t)(16000.0f * y);
}
