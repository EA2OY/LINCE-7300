/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver selcal.h */
#define FFT_N 2048u
#include "../../comun/fft.h"
#include "selcal.h"
#include <string.h>
#define WN 1600u                                         /* ventana: 200 ms */
#define HOP 400u                                         /* 50 ms */
#define BIN 3.90625f
#define B0 70
#define B1 412
const char SC_L[SC_N + 1u] = "ATBUCVDWEXFYGZH1J2K3L4M5P6Q7R8S9";
float sc_niv[SC_N];
uint32_t sc_pulso;
static float hz_[SC_N], ven[WN];
static int16_t bu[WN];
static uint32_t bn, tr;                                  /* tr: trozos de 50 ms desde el principio */
typedef struct { float f1, f2; uint32_t n, ini, fin; } Pulso;
static Pulso ac, an;                                     /* el que suena y el de antes */
static uint32_t hueco;
static void (*da)(const char *, int);
void Sc_Empieza(void (*f)(const char *, int))
{
    Fft_Tabla();
    for (uint32_t i = 0; i < SC_N; i++) hz_[i] = powf(10.f, 2.495f + .0225f * (float)i);      /* 312,6 Hz y de 0,0225 en 0,0225 decadas */
    for (uint32_t i = 0; i < WN; i++) ven[i] = .5f - .5f * cosf(6.2831853f * (float)i / (float)WN);
    da = f; bn = tr = 0; memset(&ac, 0, sizeof ac); memset(&an, 0, sizeof an); sc_pulso = 0;
}
/* con cada corrimiento, lo que se aparta el peor tono. Las letras de siempre tienen ventaja sobre las nuevas */
static void descifra(const Pulso *a, const Pulso *b)
{
    const float f[4] = { a->f1, a->f2, b->f1, b->f2 };
    float mejor = 9.f;
    int co = 0;
    uint8_t k[4] = { 0, 0, 0, 0 };
    for (int nuevas = 0; nuevas < 2; nuevas++) for (int d = -40; d <= 40; d++) {
        float peor = 0;
        uint8_t q[4];
        for (uint32_t i = 0; i < 4u; i++) {
            float m = 1e9f;
            for (uint32_t j = 0; j < SC_N; j += nuevas ? 1u : 2u) { const float e = fabsf(f[i] - (float)d - hz_[j]); if (e < m) { m = e; q[i] = (uint8_t)j; } }
            if (m > peor) peor = m;
        }
        const float c = peor + .15f * (d < 0 ? -(float)d : (float)d) + (nuevas ? 1.f : 0.f);
        if (peor < 5.f && c < mejor) { mejor = c; co = d; memcpy(k, q, 4); }
    }
    if (mejor >= 9.f || k[0] == k[1] || k[2] == k[3] || k[0] == k[2] || k[0] == k[3] || k[1] == k[2] || k[1] == k[3]) return;     /* no se repiten letras */
    const char c[5] = { SC_L[k[0]], SC_L[k[1]], SC_L[k[2]], SC_L[k[3]], 0 };
    da(c, co);
}
static void cierra(void)
{
    if (ac.n >= 11u && ac.n <= 28u) {
        ac.f1 /= (float)ac.n; ac.f2 /= (float)ac.n;
        if (an.n && ac.ini - an.fin <= 10u) { descifra(&an, &ac); an.n = 0; }
        else an = ac;
    }
    ac.n = 0; sc_pulso = 0;
}
static float fino(const float *p, int i)                 /* la cima, por la parabola */
{
    const float a = logf(p[i - 1] + 1e-9f), b = logf(p[i] + 1e-9f), c = logf(p[i + 1] + 1e-9f), d = a - 2.f * b + c;
    return ((float)i + (d < -1e-6f ? .5f * (a - c) / d : 0)) * BIN;
}
static void trozo(void)
{
    static float re[2048], im[2048], p[B1 + 3];
    float tot = 1e-9f;
    memset(im, 0, sizeof im);
    for (uint32_t i = 0; i < 2048u; i++) re[i] = i < WN ? (float)bu[i] * ven[i] / 32768.f : 0;
    Fft(re, im, 2048);
    for (int i = B0 - 2; i < B1 + 3; i++) p[i] = re[i] * re[i] + im[i] * im[i];
    for (int i = B0; i < B1; i++) tot += p[i];
    int a = B0, b = -1;
    float t = 0;
    for (int i = B0; i < B1; i++) if (p[i] > p[a]) a = i;
    for (int i = B0; i < B1; i++) if ((i < a - 3 || i > a + 3) && p[i] >= p[i - 1] && p[i] >= p[i + 1] && (b < 0 || p[i] > p[b])) b = i;
    if (b < 0) b = B0;
    for (int i = B0; i < B1; i++) if ((i < a - 4 || i > a + 4) && (i < b - 4 || i > b + 4) && p[i] > t) t = p[i];
    float ea = 0, eb = 0;
    for (int i = -3; i <= 3; i++) { if (a + i >= B0 && a + i < B1) ea += p[a + i]; if (b + i >= B0 && b + i < B1 && (b + i < a - 3 || b + i > a + 3)) eb += p[b + i]; }
    for (uint32_t i = 0; i < SC_N; i++) { const int k = (int)(hz_[i] / BIN + .5f); sc_niv[i] += (sqrtf((p[k - 1] + p[k] + p[k + 1]) / tot) - sc_niv[i]) * .5f; }
    const int bien = (ea + eb) > .45f * tot && p[b] > .04f * p[a] && t < .4f * p[b];
    const float fa = fino(p, a), fb = fino(p, b), f1 = fa < fb ? fa : fb, f2 = fa < fb ? fb : fa;
    if (bien && ac.n && (fabsf(ac.f1 / (float)ac.n - f1) > 7.f || fabsf(ac.f2 / (float)ac.n - f2) > 7.f)) cierra();
    if (bien) { if (!ac.n) { ac.f1 = ac.f2 = 0; ac.ini = tr; } ac.f1 += f1; ac.f2 += f2; ac.n++; ac.fin = tr; hueco = 0; sc_pulso = ac.n > 4u; }
    else if (ac.n && ++hueco > 2u) cierra();
    tr++;
}
void Sc_Mete(const int16_t *x, uint32_t n)
{
    for (; n; n--) { bu[bn++] = *x++; if (bn == WN) { trozo(); memmove(bu, bu + HOP, (WN - HOP) * 2u); bn = WN - HOP; } }
}
