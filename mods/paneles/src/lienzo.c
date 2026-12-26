/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: dibujar en memoria, con bordes suaves */
#include <string.h>
#include "lienzo.h"
typedef struct { uint8_t alto, primera, n; const uint16_t *p; const uint8_t *a, *b; } Letra;
#include "letra.h"
uint8_t *lz;
int ly0, ly1 = LH;
static uint32_t rgb_de[256];
#define NC 1024u
static uint32_t c_k[NC];                                 /* rgb + 1 */
static uint8_t c_v[NC];

void L_olvida(void) { memset(c_k, 0, sizeof c_k); memset(rgb_de, 0, sizeof rgb_de); }
uint8_t C(uint32_t rgb)
{
    rgb &= 0xFFFFFFu;
    const uint32_t h = (rgb * 2654435761u) >> 22;
    if (c_k[h] != rgb + 1u) {
        c_v[h] = L_color(0xFF000000u | rgb);
        if (!c_v[h]) { c_k[h] = 0; return 0; }           /* la pantalla esta ocupada: no vale */
        c_k[h] = rgb + 1u;
        if (!rgb_de[c_v[h]])
            rgb_de[c_v[h]] = rgb;
    }
    return c_v[h];
}

uint32_t L_mezcla(uint32_t a, uint32_t b, int t)
{
    uint32_t r = 0;
    for (int s = 0; s < 24; s += 8) {
        const int ca = (int)(a >> s & 255u), cb = (int)(b >> s & 255u);
        r |= (uint32_t)(ca + (cb - ca) * t / 16) << s;
    }
    return r;
}
/* las mezclas de los bordes, con pocos colores: la pantalla solo tiene 256 */
static uint8_t cm(uint8_t debajo, uint32_t rgb, int t)
{
    if (t >= 16) return C(rgb);
    const uint32_t m = L_mezcla(rgb_de[debajo], rgb, t) & 0xE0E0E0u;
    return C(m | m >> 3 | (m >> 6 & 0x030303u));
}
void L_punto(int x, int y, uint32_t rgb, int t)
{
    if (t <= 0 || x < 0 || y < ly0 || x >= LW || y >= ly1) return;
    uint8_t *p = lz + y * LW + x;
    *p = cm(*p, rgb, t);
}
void L_caja(int x, int y, int w, int h, uint32_t rgb)
{
    if (x < 0) { w += x; x = 0; }
    if (y < ly0) { h -= ly0 - y; y = ly0; }
    if (x + w > LW) w = LW - x;
    if (y + h > ly1) h = ly1 - y;
    if (w <= 0 || h <= 0) return;
#ifdef REVISA
    Rev_caja(x, y, w, h);
#endif
    const uint8_t c = C(rgb);
    for (uint8_t *p = lz + y * LW + x; h > 0; h--, p += LW)
        memset(p, c, (uint32_t)w);
}
void L_deg(int x, int y, int w, int h, uint32_t a, uint32_t b)
{
    const int n = h < 6 ? h : h < 60 ? 6 : 8;
    for (int i = 0; i < n; i++)
        L_caja(x, y + h * i / n, w, h * (i + 1) / n - h * i / n, n > 1 ? (L_mezcla(a, b, 16 * i / (n - 1)) & 0xF8F8F8u) : a);
}
void L_marco(int x, int y, int w, int h, uint32_t c)
{
    L_caja(x, y, w, 1, c); L_caja(x, y + h - 1, w, 1, c); L_caja(x, y, 1, h, c); L_caja(x + w - 1, y, 1, h, c);
}
void L_redonda(int x, int y, int w, int h, uint32_t a, uint32_t b, uint32_t borde)
{
    uint8_t e[4][3] = { { 0 } };
    const int ex[4] = { x, x + w - 1, x, x + w - 1 }, ey[4] = { y, y, y + h - 1, y + h - 1 };
    for (int i = 0; i < 4; i++) {
        const int sx = i & 1 ? -1 : 1, sy = i & 2 ? -LW : LW;
        const uint8_t *p = lz + ey[i] * LW + ex[i];
        if (ey[i] < ly0 || ey[i] >= ly1 || ey[i] + sy / LW < ly0 || ey[i] + sy / LW >= ly1) continue;
        e[i][0] = p[0]; e[i][1] = p[sx]; e[i][2] = p[sy];
    }
    L_deg(x + 1, y + 1, w - 2, h - 2, a, b);
    L_marco(x, y, w, h, borde);
    for (int i = 0; i < 4; i++) {                        /* las esquinas dejan ver lo de debajo */
        const int sx = i & 1 ? -1 : 1, sy = i & 2 ? -LW : LW;
        uint8_t *p = lz + ey[i] * LW + ex[i];
        if (ey[i] < ly0 || ey[i] >= ly1 || ey[i] + sy / LW < ly0 || ey[i] + sy / LW >= ly1) continue;
        p[0] = e[i][0]; p[sx] = cm(e[i][1], borde, 7); p[sy] = cm(e[i][2], borde, 7); p[sx + sy] = C(borde);
    }
}
static int raiz(int v) { int r = 0; for (int b = 1 << 14; b; b >>= 1) if ((r + b) * (r + b) <= v) r += b; return r; }
void L_linea(int x0, int y0, int x1, int y1, int g, uint32_t rgb)
{
    const int dx = x1 - x0, dy = y1 - y0, l = raiz(dx * dx + dy * dy);
    if (!l) return;
    const int m = g / 2 + 16;
    const int xa = ((x0 < x1 ? x0 : x1) - m) >> 4, xb = ((x0 > x1 ? x0 : x1) + m) >> 4, ya = ((y0 < y1 ? y0 : y1) - m) >> 4, yb = ((y0 > y1 ? y0 : y1) + m) >> 4;
    for (int y = ya; y <= yb; y++)
        for (int x = xa; x <= xb; x++) {
            const int px = x * 16 + 8 - x0, py = y * 16 + 8 - y0, a = (px * dx + py * dy) / l;
            int d = (px * dy - py * dx) / l;
            if (d < 0) d = -d;
            if (a < 0 && -a > d) d = -a;
            if (a > l && a - l > d) d = a - l;
            const int t = g / 2 + 8 - d;
            L_punto(x, y, rgb, t > 16 ? 16 : t);
        }
}
int L_cursiva;
int L_alto(int k) { return LETRAS[k].alto; }
int L_ancho(const char *s, int k)
{
    const Letra *l = &LETRAS[k];
    int w = 0;
    for (; *s; s++) {
        const uint32_t i = (uint8_t)*s - l->primera;
        w += i < l->n ? l->a[i] : 6;
    }
    return w;
}
int L_txt(int x, int y, const char *s, int k, uint32_t rgb)
{
#ifdef REVISA
    Rev_txt(x, y, L_ancho(s, k), L_alto(k), s);
#endif
    static const uint8_t t[4] = { 0, 5, 11, 16 };
    const Letra *l = &LETRAS[k];
    for (; *s; s++) {
        const uint32_t i = (uint8_t)*s - l->primera;
        if (i >= l->n) { x += 6; continue; }
        const int w = l->a[i], f = (w + 3) / 4;
        const uint8_t *b = l->b + l->p[i];
        for (int j = 0; j < l->alto; j++, b += f) {
            const int in = (l->alto - 1 - j) * L_cursiva, xx = x + (in >> 4), fr = in & 15;
            int va = 0;
            for (int q = 0; q <= w; q++) {
                const int v = q < w ? t[b[q >> 2] >> (6 - 2 * (q & 3)) & 3] : 0;
                if (v || va) L_punto(xx + q, y + j, rgb, (v * (16 - fr) + va * fr + 8) / 16);
                va = v;
            }
        }
        x += w;
    }
    return x;
}
void L_centro(int x, int w, int y, const char *s, int k, uint32_t c)
{
#ifdef REVISA
    if (L_ancho(s, k) > w) Rev_no("no cabe", s);
#endif
    L_txt(x + (w - L_ancho(s, k)) / 2, y, s, k, c);
}
void L_dcha(int x, int y, const char *s, int k, uint32_t c) { L_txt(x - L_ancho(s, k), y, s, k, c); }
