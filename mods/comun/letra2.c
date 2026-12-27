/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver letra2.h de LINCE: la letra suave de los textos a doble tamano.
 * Sustituye a ic_gfx_text (ver letra2_usa.h): misma celda, 12 x 14. Lo que baja de la linea ocupa tres filas mas. */
#include "ic705.h"
#include "ic705_ui.h"
#include "letra2.h"

static int cual(uint32_t c)
{
    if (c > 32u && c < 127u)
        return (int)c - 33;
    for (uint32_t i = 0; i < sizeof l2_raras; i++)
        if (l2_raras[i] == c)
            return 94 + (int)i;
    return c == 32u ? -1 : '?' - 33;
}
static uint32_t mezcla(uint32_t a, uint32_t b, uint32_t t)            /* de a hacia b, en tercios */
{
    uint32_t r = 0xFF000000u;
    for (uint32_t s = 0; s < 24u; s += 8u) {
        const int x = (int)(a >> s & 255u), y = (int)(b >> s & 255u);
        r |= (uint32_t)(x + (y - x) * (int)t / 3) << s;
    }
    return r;
}

/* un punto del dibujo, de 0 a 3; las filas, desde la del acento */
static uint32_t grano(int g, int x, int f)
{
    const int f0 = l2_filas[g] >> 5, n = l2_filas[g] & 31;
    if (x < 0 || x > 11 || f < f0 || f >= f0 + n)
        return 0;
    return l2_bits[l2_pos[g] + 3 * (f - f0) + x / 4] >> (6 - 2 * (x & 3)) & 3u;
}

#define TIRA 10                                          /* por tiras: la pila de la tarea de la pantalla no es nuestra */
/* s: ASCII o Latin-1. A tamano 3 y 4, el mismo dibujo, agrandado. El pequeno, y la pantalla de dos colores, con la letra de puntos */
uint32_t L2_texto(uint32_t x, uint32_t y, const char *s, int k, uint32_t argb)
{
    if (k < 2 || k > 4 || !s || ic_gfx_colors() < 256 || y >= 272u)
        return ic_gfx_text(x, y, s, k, argb);
    const int grande = k > 2, w = 6 * k, arriba = L2_ARR * k / 2, d = 2 * k;
    uint8_t b[24 * TIRA], sale[4];
    uint32_t fondo = 256;
    sale[0] = sale[1] = sale[2] = sale[3] = (uint8_t)ic_gfx_color(argb);
    for (; *s; s++, x += (uint32_t)w) {
        const int g = cual((uint8_t)*s);
        if (g < 0 || x + (uint32_t)w > 480u)
            continue;
        int f0 = l2_filas[g] >> 5, f1 = f0 + (l2_filas[g] & 31);
        if (grande) { f0 = f0 * k / 2; f1 = (f1 * k + 1) / 2; }
        if ((int)y - arriba + f0 < 0) f0 = arriba - (int)y;            /* arriba del todo, sin el acento */
        if ((int)y - arriba + f1 > 272) f1 = 272 + arriba - (int)y;
        for (; f0 < f1; f0 += TIRA) {
        const int f2 = f0 + TIRA < f1 ? f0 + TIRA : f1;
        const uint32_t y0 = (uint32_t)((int)y - arriba + f0), n = (uint32_t)(f2 - f0);
        if (!ic_gfx_copy(x, y0, (uint32_t)w, n, b, 0))
            return x;
        uint8_t *q = b;
        for (int f = f0; f < f2; f++)
            for (int i = 0; i < w; i++, q++) {
                uint32_t t;
                if (!grande)
                    t = grano(g, i, f);
                else {                                   /* entre los cuatro puntos de alrededor, en partes de d */
                    const int u = 4 * i + 2 - k, v = 4 * f + 2 - k, xx = (u + d) / d - 1, yy = (v + d) / d - 1, a = u - d * xx, c = v - d * yy;
                    t = (grano(g, xx, yy) * (uint32_t)((d - a) * (d - c)) + grano(g, xx + 1, yy) * (uint32_t)(a * (d - c))
                       + grano(g, xx, yy + 1) * (uint32_t)((d - a) * c) + grano(g, xx + 1, yy + 1) * (uint32_t)(a * c) + (uint32_t)(d * d * 2 / 5)) / (uint32_t)(d * d);
                }
                if (!t || *q == sale[3])
                    continue;
                if (t < 3u && *q != fondo) {             /* los dos grises, una vez por color de fondo */
                    fondo = *q;
                    const uint32_t c0 = ic_gfx_argb(fondo), e = c0 >> 24 ? c0 : IC_COL_BG;
                    sale[1] = (uint8_t)ic_gfx_color(mezcla(e, argb, 1));
                    sale[2] = (uint8_t)ic_gfx_color(mezcla(e, argb, 2));
                }
                *q = sale[t];
            }
        ic_gfx_copy(x, y0, (uint32_t)w, n, b, 1);
        }
    }
    return x;
}
