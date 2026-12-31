/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver qr.h */
#include <string.h>
#include "qr.h"
uint8_t qr_m[37][37];
static uint8_t fijo[37][37];
static int n;
static uint8_t por(uint8_t a, uint8_t b) { uint32_t r = 0; for (int i = 7; i >= 0; i--) { r = r << 1 ^ (r >> 7) * 0x11Du; r ^= (b >> i & 1u) * a; } return (uint8_t)r; }
static void pon(int x, int y, int v) { if (x >= 0 && y >= 0 && x < n && y < n) { qr_m[y][x] = (uint8_t)(v != 0); fijo[y][x] = 1; } }
static void ojo(int cx, int cy) { for (int y = -4; y <= 4; y++) for (int x = -4; x <= 4; x++) { const int a = x < 0 ? -x : x, b = y < 0 ? -y : y, d = a > b ? a : b; pon(cx + x, cy + y, d != 2 && d != 4); } }
static int tapa(int k, int x, int y)
{
    switch (k) { case 0: return (x + y) % 2 == 0; case 1: return y % 2 == 0; case 2: return x % 3 == 0; case 3: return (x + y) % 3 == 0; case 4: return (x / 3 + y / 2) % 2 == 0;
    case 5: return x * y % 2 + x * y % 3 == 0; case 6: return (x * y % 2 + x * y % 3) % 2 == 0; default: return ((x + y) % 2 + x * y % 3) % 2 == 0; }
}
static void forma(int k)                                 /* los 15 bits de forma: L y la mascara */
{
    const uint32_t d = 1u << 3 | (uint32_t)k;
    uint32_t r = d;
    for (int i = 0; i < 10; i++) r = r << 1 ^ (r >> 9) * 0x537u;
    const uint32_t b = (d << 10 | r) ^ 0x5412u;
#define B(i) ((int)(b >> (i) & 1u))
    for (int i = 0; i < 6; i++) pon(8, i, B(i));
    pon(8, 7, B(6)); pon(8, 8, B(7)); pon(7, 8, B(8));
    for (int i = 9; i < 15; i++) pon(14 - i, 8, B(i));
    for (int i = 0; i < 8; i++) pon(n - 1 - i, 8, B(i));
    for (int i = 8; i < 15; i++) pon(8, n - 15 + i, B(i));
    pon(8, n - 8, 1);
}
static int feo(void)                                     /* cuanto cuesta leerlo: filas iguales, cuadros y mezcla */
{
    int p = 0, negros = 0;
    for (int v = 0; v < 2; v++) for (int y = 0; y < n; y++) { int s = 0, c = 2; for (int x = 0; x < n; x++) { const int q = v ? qr_m[x][y] : qr_m[y][x]; if (q == c) { if (++s == 5) p += 3; else if (s > 5) p++; } else { c = q; s = 1; } } }
    for (int y = 0; y < n - 1; y++) for (int x = 0; x < n - 1; x++) { const int q = qr_m[y][x]; if (q == qr_m[y][x + 1] && q == qr_m[y + 1][x] && q == qr_m[y + 1][x + 1]) p += 3; }
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) negros += qr_m[y][x];
    const int d = negros * 20 - n * n * 10;
    return p + (d < 0 ? -d : d) / (n * n) * 10;
}
int Qr_Haz(const char *s)
{
    static const uint8_t DA[5] = { 19, 34, 55, 80, 108 }, EC[5] = { 7, 10, 15, 20, 26 };
    uint8_t d[134], g[26]; uint32_t k = 0;
    const uint32_t l = (uint32_t)strlen(s);
    int v = 0;
    while (v < 5 && l + 2u > DA[v]) v++;
    if (v == 5) return 0;
    const uint32_t nd = DA[v], ne = EC[v];
    memset(d, 0, sizeof d); memset(qr_m, 0, sizeof qr_m); memset(fijo, 0, sizeof fijo);
    d[0] = (uint8_t)(0x40u | l >> 4); d[1] = (uint8_t)(l << 4);
    for (uint32_t i = 0; i < l; i++) { d[1 + i] |= (uint8_t)((uint8_t)s[i] >> 4); d[2 + i] = (uint8_t)((uint8_t)s[i] << 4); }
    for (uint32_t i = l + 2u; i < nd; i++) d[i] = (i - l) & 1u ? 0x11u : 0xECu;
    memset(g, 0, sizeof g); g[ne - 1u] = 1;              /* el divisor de Reed-Solomon */
    for (uint32_t i = 0, r = 1; i < ne; i++, r = por((uint8_t)r, 2)) for (uint32_t j = 0; j < ne; j++) { g[j] = por(g[j], (uint8_t)r); if (j + 1u < ne) g[j] ^= g[j + 1u]; }
    for (uint32_t i = 0; i < nd; i++) { const uint8_t f = d[i] ^ d[nd]; memmove(d + nd, d + nd + 1, ne - 1u); d[nd + ne - 1u] = 0; for (uint32_t j = 0; j < ne; j++) d[nd + j] ^= por(g[j], f); }
    n = 21 + 4 * v;
    for (int i = 0; i < n; i++) { pon(6, i, i % 2 == 0); pon(i, 6, i % 2 == 0); }
    if (v) for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) pon(n - 7 + x, n - 7 + y, (x == 2 || x == -2 || y == 2 || y == -2) || (!x && !y));
    ojo(3, 3); ojo(n - 4, 3); ojo(3, n - 4);
    forma(0);
    for (int x = n - 1; x > 0; x -= 2) { if (x == 6) x = 5; for (int i = 0; i < n; i++) for (int j = 0; j < 2; j++) { const int c = x - j, y = (x + 1) & 2 ? i : n - 1 - i; if (!fijo[y][c] && k < (nd + ne) * 8u) { qr_m[y][c] = d[k >> 3] >> (7u - (k & 7u)) & 1u; k++; } } }
    int mejor = 0, menos = 1 << 30;
    for (int p = 0; p < 9; p++) {                        /* las ocho mascaras, y al final la mejor */
        const int m = p < 8 ? p : mejor;
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) if (!fijo[y][x]) qr_m[y][x] ^= (uint8_t)tapa(m, x, y);
        forma(m);
        if (p == 8) break;
        const int f = feo(); if (f < menos) { menos = f; mejor = m; }
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) if (!fijo[y][x]) qr_m[y][x] ^= (uint8_t)tapa(m, x, y);
    }
    return n;
}
