/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver anillo.h. Se incluye en una fuente de cada app */
#include "anillo.h"
#include <string.h>
#include "ic705.h"
volatile uint32_t an_n, an_pct;
uint8_t an_pico[AN_NT];
static uint8_t *an_b;
static An_Est an_e[AN_NT], an_w;
static const int8_t AN_I[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
static const int16_t AN_P[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408,
    449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
static void an_da(An_Est *e, uint32_t c)
{
    const int32_t p = AN_P[e->i];
    int32_t d = p >> 3;
    if (c & 4u) d += p;
    if (c & 2u) d += p >> 1;
    if (c & 1u) d += p >> 2;
    e->v += c & 8u ? -d : d;
    if (e->v > 32767) e->v = 32767; else if (e->v < -32768) e->v = -32768;
    e->i += AN_I[c & 7u];
    if (e->i < 0) e->i = 0; else if (e->i > 88) e->i = 88;
}
static uint32_t an_cod(An_Est *e, int32_t x)
{
    int32_t p = AN_P[e->i], d = x - e->v;
    uint32_t c = 0;
    if (d < 0) { c = 8; d = -d; }
    if (d >= p) { c |= 4u; d -= p; }
    if (d >= p >> 1) { c |= 2u; d -= p >> 1; }
    if (d >= p >> 2) c |= 1u;
    an_da(e, c);
    return c;
}
int An_Empieza(void) { if (!an_b && (an_b = ic_alloc(AN_NT * AN_TR / 2u))) memset(an_b, 0, AN_NT * AN_TR / 2u); return an_b != 0; }
void An_Mete(const int16_t *x, uint32_t n)
{
    if (!an_b) return;
    uint32_t w = an_n;
    for (; n; n--, w++) {
        const uint32_t t = w / AN_TR % AN_NT, k = w % (AN_NT * AN_TR), a = (uint32_t)(*x < 0 ? -*x : *x) >> 7;
        if (!(w % AN_TR)) { an_e[t] = an_w; an_pico[t] = 0; }
        if (a > an_pico[t]) an_pico[t] = (uint8_t)(a > 255u ? 255u : a);
        const uint32_t c = an_cod(&an_w, *x++);
        an_b[k >> 1] = (uint8_t)(k & 1u ? an_b[k >> 1] | c << 4 : c);
    }
    an_n = w;
}
uint32_t An_Primera(void) { const uint32_t n = an_n, t = n / AN_TR; return t < AN_NT - 2u ? 0 : (t - (AN_NT - 2u)) * AN_TR; }
int16_t An_Lee(An_Est *e, uint32_t pos)
{
    if (!(pos % AN_TR)) *e = an_e[pos / AN_TR % AN_NT];
    const uint32_t k = pos % (AN_NT * AN_TR);
    an_da(e, an_b[k >> 1] >> (k & 1u ? 4 : 0) & 15u);
    return (int16_t)e->v;
}
int An_Guarda(const char *ruta, uint32_t de, uint32_t a)
{
    static uint8_t b[4096];
    static const uint8_t C[44] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0, 0x40, 0x1F, 0, 0, 0x80, 0x3E, 0, 0, 2, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0 };
    const uint32_t l = (a - de) * 2u;
    An_Est e = { 0, 0 };
    if (!an_b || a <= de) return 0;
    ic_file_delete(ruta);
    const int f = ic_file_open(ruta, 1);
    if (f < 0) return 0;
    memcpy(b, C, 44);
    for (uint32_t i = 0; i < 4u; i++) { b[4u + i] = (uint8_t)((l + 36u) >> 8u * i); b[40u + i] = (uint8_t)(l >> 8u * i); }
    int ok = ic_file_write(f, b, 44) == 44;
    for (uint32_t p = de; ok && p < a;) {
        uint32_t k = 0;
        for (; k < sizeof b && p < a; k += 2u, p++) { const int16_t v = An_Lee(&e, p); b[k] = (uint8_t)v; b[k + 1u] = (uint8_t)((uint16_t)v >> 8); }
        ok = ic_file_write(f, b, k) == (int)k && !ic_module_stopping();
        an_pct = (p - de) * 100u / (a - de);
        ic_sleep_ms(1);
    }
    ok = ic_file_close(f) == 0 && ok;
    if (!ok) ic_file_delete(ruta);
    return ok;
}
