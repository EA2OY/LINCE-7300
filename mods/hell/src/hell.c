/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver hell.h */
#include "hell.h"
#include "letras.h"
#include <math.h>
#include <string.h>
#define NT 48u                                           /* el filtro: 6 ms */
uint8_t *he_b;
volatile uint32_t he_w;
static float xi[NT], xq[NT], ht[NT], oa, ob, oc, os, pico, suelo;
static uint32_t k_, ac;
void He_Tono(float f) { oc = cosf(6.2831853f * f / 8000.f); os = sinf(6.2831853f * f / 8000.f); }
void He_Empieza(float f)
{
    float s = 0;
    for (uint32_t i = 0; i < NT; i++) s += ht[i] = .5f - .5f * cosf(6.2831853f * ((float)i + .5f) / (float)NT);
    for (uint32_t i = 0; i < NT; i++) ht[i] /= s;
    memset(xi, 0, sizeof xi); memset(xq, 0, sizeof xq); oa = 1.f; ob = 0; k_ = ac = 0; pico = suelo = 1e-4f;
    He_Tono(f);
}
static void pon(uint32_t g) { he_b[he_w % HE_N] = (uint8_t)g; he_w++; }
void He_Mete(const int16_t *x, uint32_t n)
{
    for (; n; n--) {
        const float v = (float)*x++ / 32768.f, t = oa * oc - ob * os;
        ob = oa * os + ob * oc; oa = t;
        xi[k_] = v * oa; xq[k_] = v * ob;
        if (++k_ == NT) { const float g = 1.5f - .5f * (oa * oa + ob * ob); k_ = 0; oa *= g; ob *= g; }
        ac += 490u;
        if (ac < 8000u) continue;
        ac -= 8000u;
        float a = 0, b = 0;
        for (uint32_t i = 0, j = k_; i < NT; i++) { a += xi[j] * ht[i]; b += xq[j] * ht[i]; if (++j == NT) j = 0; }
        const float m = sqrtf(a * a + b * b);
        pico = m > pico ? pico + (m - pico) * .2f : pico * .9992f;       /* sube en unos ms; baja en unos segundos */
        suelo += (m - suelo) * (m < suelo ? .05f : .002f);
        float g = (m - suelo - .15f * (pico - suelo)) / (.6f * (pico - suelo) + 1e-6f) * 15.f;
        pon(g < 0 ? 0 : g > 15.f ? 15u : (uint32_t)g);
    }
}
/* ---- transmitir ---- */
static const char *tt;
static uint32_t t_l, t_c, t_f, t_a, t_g; static float t_e, ta, tb, tc, ts;       /* letra, columna, fila; cuenta de muestras; subida */
static const uint8_t *letra(char c) { if (c >= 'a' && c <= 'z') c = (char)(c - 32); for (uint32_t i = 0; i < sizeof HL / sizeof *HL; i++) if (HL[i].c == c) return HL[i].k; return 0; }
void He_Tx(const char *t, float f) { tt = t; t_l = t_c = t_f = t_a = t_g = 0; t_e = 0; ta = 1.f; tb = 0; tc = cosf(6.2831853f * f / 8000.f); ts = sinf(6.2831853f * f / 8000.f); }
uint32_t He_Dura(const char *t) { return (uint32_t)strlen(t) * 3200u; }
int16_t He_Muestra(int *fin)
{
    const char c = tt[t_l];
    if (!c && t_e <= 0) { *fin = 1; return 0; }
    const uint8_t *const k = c ? letra(c) : 0;
    const int on = k && t_c >= 1u && t_c <= 5u && t_f >= 1u && t_f <= 5u && (k[t_c - 1u] >> (t_f - 1u) & 1u);
    t_e += on ? 1.f / 28.f : -1.f / 28.f;                /* 3,5 ms de subida y de bajada, en seno: sin chasquidos */
    if (t_e > 1.f) t_e = 1.f;
    if (t_e < 0) t_e = 0;
    const float e = .5f - .5f * cosf(3.1415927f * t_e), a = ta * tc - tb * ts;
    tb = ta * ts + tb * tc; ta = a;
    const float g = 1.5f - .5f * (ta * ta + tb * tb); ta *= g; tb *= g;
    if ((t_g += 490u) >= 8000u) { t_g -= 8000u; pon((uint32_t)(e * 15.f)); }
    if (c && (t_a += 1225u) >= 80000u) { t_a -= 80000u; if (++t_f == 7u) { t_f = 0; if (++t_c == 7u) { t_c = 0; t_l++; } } }
    return (int16_t)(22000.f * e * tb);
}
