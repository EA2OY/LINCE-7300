/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver modem.h */
#include "modem.h"
#include <math.h>
#include <string.h>
#define HZ 8000.f
#define ND 5u
#define LM 27u
typedef struct {
    float cm, sm, cs, ss;                                /* giro por muestra de cada tono */
    float am, bm, as, bs;                                /* osciladores */
    float r[4][LM], s[4];                                /* lo multiplicado del ultimo bit, y sus sumas */
    float peso, ph, em, es;
    int16_t corrido;
    uint8_t antes, tono, unos, dentro;
    uint32_t sh, nb, n;
    uint8_t b[PK_MAX];
} Dem;
static Dem de[ND];
static uint32_t nd, L, k_, n_mues, u_crc, u_cuando;
static float paso;
static void (*sale)(const uint8_t *, uint32_t, int);
uint32_t pk_buenas, pk_malas;
float pk_nivel;
uint16_t aprs_fcs(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xFFFF;
    for (; n; n--) { c ^= *p++; for (int b = 0; b < 8; b++) c = c & 1u ? c >> 1 ^ 0x8408u : c >> 1; }
    return (uint16_t)(c ^ 0xFFFFu);
}
void Pk_Empieza(uint32_t bd, void (*f)(const uint8_t *, uint32_t, int))
{
    static const float P[3] = { 1.f, 1.8f, .6f };
    memset(de, 0, sizeof de);
    sale = f; nd = bd == 300u ? 5u : 3u; L = bd == 300u ? 27u : 7u; paso = (float)bd / HZ; k_ = 0; pk_buenas = pk_malas = 0; u_crc = 0x10000u;
    for (uint32_t i = 0; i < nd; i++) {
        Dem *const d = &de[i];
        d->corrido = (int16_t)(bd == 300u ? ((int)i - 2) * 40 : 0);
        const float a = 6.2831853f * (bd == 300u ? 1600.f + (float)d->corrido : 1200.f) / HZ, b = 6.2831853f * (bd == 300u ? 1800.f + (float)d->corrido : 2200.f) / HZ;
        d->cm = cosf(a); d->sm = sinf(a); d->cs = cosf(b); d->ss = sinf(b);
        d->am = d->as = 1.f; d->peso = bd == 300u ? 1.f : P[i]; d->em = d->es = 1.f;
    }
}
static void bit(Dem *d, uint32_t tono)
{
    const uint32_t b = tono == d->tono;                  /* NRZI: si no cambia, un 1 */
    d->tono = (uint8_t)tono;
    d->sh = d->sh >> 1 | b << 7;
    if (b) {
        if (++d->unos >= 7u) { d->dentro = 0; d->unos = 7; return; }     /* siete seguidos: fuera */
    } else {
        const uint32_t u = d->unos;
        d->unos = 0;
        if (u == 6u) {                                   /* la bandera: acaba una trama y empieza otra */
            if (d->dentro && d->nb % 8u == 7u && d->n >= 17u) {         /* los siete primeros bits de la bandera ya habian entrado */
                const uint32_t n = d->n - 2u;
                const uint16_t c = aprs_fcs(d->b, n);
                if (d->b[n] == (c & 255u) && d->b[n + 1u] == c >> 8) {
                    if (c != u_crc || n_mues - u_cuando > 8000u) { pk_buenas++; sale(d->b, n, d->corrido); }
                    u_crc = c; u_cuando = n_mues;
                } else if (d == de) pk_malas++;
            }
            d->dentro = 1; d->nb = d->n = 0;
            return;
        }
        if (u == 5u) return;                             /* el cero de relleno */
    }
    if (!d->dentro) return;
    if (d->n >= PK_MAX) { d->dentro = 0; return; }
    if (!(d->nb & 7u)) d->b[d->n] = 0;
    d->b[d->n] = (uint8_t)(d->b[d->n] | b << (d->nb & 7u));
    if (++d->nb & 7u) return;
    const uint32_t c = d->b[d->n++] >> 1;                /* una direccion empieza por seis letras o cifras: si no, es ruido */
    if (d->n <= 6u && ((d->b[d->n - 1u] & 1u) || !(c == ' ' || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')))) d->dentro = 0;
}
void Pk_Mete(const int16_t *x, uint32_t n)
{
    for (; n; n--, n_mues++) {
        const float v = (float)*x++ / 32768.f;
        pk_nivel += ((v < 0 ? -v : v) - pk_nivel) * .001f;
        for (uint32_t i = 0; i < nd; i++) {
            Dem *const d = &de[i];
            float t = d->am * d->cm - d->bm * d->sm; d->bm = d->am * d->sm + d->bm * d->cm; d->am = t;
            t = d->as * d->cs - d->bs * d->ss; d->bs = d->as * d->ss + d->bs * d->cs; d->as = t;
            const float p[4] = { v * d->am, v * d->bm, v * d->as, v * d->bs };
            for (int j = 0; j < 4; j++) { d->s[j] += p[j] - d->r[j][k_]; d->r[j][k_] = p[j]; }
            if (!k_) {                                   /* que los redondeos no se acumulen */
                for (int j = 0; j < 4; j++) { float z = 0; for (uint32_t q = 0; q < L; q++) z += d->r[j][q]; d->s[j] = z; }
                float g = 1.5f - .5f * (d->am * d->am + d->bm * d->bm); d->am *= g; d->bm *= g;
                g = 1.5f - .5f * (d->as * d->as + d->bs * d->bs); d->as *= g; d->bs *= g;
            }
            const float m = sqrtf(d->s[0] * d->s[0] + d->s[1] * d->s[1]), s = sqrtf(d->s[2] * d->s[2] + d->s[3] * d->s[3]) * d->peso;
            const uint32_t to = m > s;
            if (to != d->antes) { d->antes = (uint8_t)to; const float e = d->ph > .5f ? d->ph - 1.f : d->ph; d->ph -= e * (d->dentro && d->n > 2u ? .12f : .35f); }
            const float q = d->ph;
            d->ph += paso;
            if (q < .5f && d->ph >= .5f) bit(d, to);
            if (d->ph >= 1.f) d->ph -= 1.f;
        }
        if (++k_ == L) k_ = 0;
    }
}
int Pk_Ocupado(void) { for (uint32_t i = 0; i < nd; i++) if (de[i].dentro && de[i].n >= 6u) return 1; return 0; }
