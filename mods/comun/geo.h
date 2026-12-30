/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: locators, distancias, rumbos y el sol. En float: hace falta el permiso "fpu" y llamarlo desde el hilo */
#ifndef GEO_H
#define GEO_H
#include <math.h>
#include <stdint.h>
#define GEO_R 0.01745329252f
typedef struct { float la, lo; } Geo;                    /* grados; norte y este, positivos */
static inline int geo_loc(const char *g, Geo *p)          /* IN92 o IN92at: el centro */
{
    int v[6], n = 0;
    for (; g[n] && n < 6; n++) { const int c = g[n] >= 'a' ? g[n] - 32 : g[n]; v[n] = n == 2 || n == 3 ? c - '0' : c - 'A'; if (v[n] < 0 || v[n] > (n < 2 ? 17 : n < 4 ? 9 : 23)) return 0; }
    if (g[n] || (n != 4 && n != 6)) return 0;
    p->lo = -180.f + 20.f * (float)v[0] + 2.f * (float)v[2] + (n == 6 ? ((float)v[4] + .5f) / 12.f : 1.f);
    p->la = -90.f + 10.f * (float)v[1] + (float)v[3] + (n == 6 ? ((float)v[5] + .5f) / 24.f : .5f);
    return 1;
}
static inline void geo_a_loc(Geo p, char o[7])
{
    float x = p.lo + 180.f, y = p.la + 90.f;
    if (x < 0.f) x += 360.f;
    if (x >= 360.f) x -= 360.f;
    if (y > 179.999f) y = 179.999f;
    const int a = (int)(x * 12.f), b = (int)(y * 24.f);
    o[0] = (char)('A' + a / 240); o[1] = (char)('A' + b / 240); o[2] = (char)('0' + a / 24 % 10); o[3] = (char)('0' + b / 24 % 10);
    o[4] = (char)('a' + a % 24); o[5] = (char)('a' + b % 24); o[6] = 0;
}
static inline void geo_ruta(Geo a, Geo b, int *km, int *az)      /* el camino corto; el largo son 40030 - km y az + 180 */
{
    const float la = a.la * GEO_R, lb = b.la * GEO_R, d = (b.lo - a.lo) * GEO_R, s = sinf((lb - la) * .5f), t = sinf(d * .5f);
    float h = s * s + cosf(la) * cosf(lb) * t * t;
    if (h > 1.f) h = 1.f;
    *km = (int)(12742.f * asinf(sqrtf(h)) + .5f);
    float z = atan2f(sinf(d) * cosf(lb), cosf(la) * sinf(lb) - sinf(la) * cosf(lb) * cosf(d)) / GEO_R;
    if (z < 0.f) z += 360.f;
    *az = (int)(z + .5f) % 360;
}
static inline Geo geo_lejos(Geo a, float az, float km)      /* donde se llega */
{
    const float d = km / 6371.f, z = az * GEO_R, la = a.la * GEO_R;
    float s = sinf(la) * cosf(d) + cosf(la) * sinf(d) * cosf(z);
    s = s > 1.f ? 1.f : s < -1.f ? -1.f : s;
    Geo p = { asinf(s) / GEO_R, a.lo + atan2f(sinf(z) * sinf(d) * cosf(la), cosf(d) - sinf(la) * s) / GEO_R };
    if (p.lo > 180.f) p.lo -= 360.f;
    if (p.lo < -180.f) p.lo += 360.f;
    return p;
}
static inline int geo_dia(int a, int m, int d)            /* dia del ano, desde 1 */
{
    static const uint16_t A[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    return A[(m + 11) % 12] + d + (m > 2 && a % 4 == 0);
}
static inline Geo geo_sol(int dia, float h)               /* donde el sol esta en lo mas alto; h: hora UTC, con decimales */
{
    const float g = 6.2831853f * ((float)(dia - 1) + (h - 12.f) / 24.f) / 365.f, c = cosf(g), s = sinf(g), c2 = cosf(2.f * g), s2 = sinf(2.f * g);
    const float eq = 229.18f * (0.000075f + 0.001868f * c - 0.032077f * s - 0.014615f * c2 - 0.040849f * s2);
    Geo p = { (0.006918f - 0.399912f * c + 0.070257f * s - 0.006758f * c2 + 0.000907f * s2 - 0.002697f * cosf(3.f * g) + 0.00148f * sinf(3.f * g)) / GEO_R, (12.f - h) * 15.f - eq * .25f };
    while (p.lo > 180.f) p.lo -= 360.f;
    while (p.lo < -180.f) p.lo += 360.f;
    return p;
}
/* salida y puesta, en minutos UTC del dia. 0: ese dia no hay (*sale: 1 si es siempre de dia) */
static inline int geo_orto(int dia, Geo p, int *sale, int *pone)
{
    const Geo s = geo_sol(dia, 12.f);
    const float la = p.la * GEO_R, d = s.la * GEO_R, c = (-0.014539f - sinf(la) * sinf(d)) / (cosf(la) * cosf(d));
    if (c < -1.f || c > 1.f) { *sale = c < -1.f; *pone = 0; return 0; }
    const float h = acosf(c) / GEO_R, m = 720.f + (s.lo - p.lo) * 4.f;      /* el mediodia de alli; s.lo lleva la ecuacion del tiempo */
    *sale = ((int)(m - 4.f * h + 2880.5f)) % 1440;
    *pone = ((int)(m + 4.f * h + 2880.5f)) % 1440;
    return 1;
}
#endif
