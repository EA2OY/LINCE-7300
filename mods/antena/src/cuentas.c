/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ANTENA, las cuentas. Todo con enteros */
#include <string.h>
#include "antena.h"
const Banda BAN[N_BAN] = {
    { "160", 1810000, 2000000 }, { "80", 3500000, 3800000 }, { "60", 5351500, 5366500 }, { "40", 7000000, 7200000 }, { "30", 10100000, 10150000 }, { "20", 14000000, 14350000 },
    { "17", 18068000, 18168000 }, { "15", 21000000, 21450000 }, { "12", 24890000, 24990000 }, { "10", 28000000, 29700000 }, { "6", 50000000, 52000000 }, { "4", 70000000, 70500000 } };
int En_banda(uint32_t hz) { for (uint32_t i = 0; i < N_BAN; i++) if (hz >= BAN[i].lo && hz <= BAN[i].hi) return 1; return 0; }

static uint32_t raiz(uint32_t v) { uint32_t r = 0; for (uint32_t b = 1u << 15; b; b >>= 1) if ((r + b) * (r + b) <= v) r += b; return r; }
/* Entre los puntos medidos. Lo que vuelve, al cuadrado, es casi una parabola alrededor de la resonancia: la curva se hace con el cuadrado, y el
 * minimo sale en su sitio aunque caiga entre dos puntos. Un punto suelto sin medir (ocupado) se salta; dos seguidos dejan hueco */
uint32_t Rho_en(const Medida *m, uint32_t hz)
{
    const uint32_t n = m->n < N_PUN ? m->n : N_PUN;
    const Punto *p[4] = { 0 };                           /* los dos de antes y los dos de despues */
    uint32_t i = 0, sin = 0;
    if (!n || hz < m->p[0].hz || hz > m->p[n - 1u].hz) return SIN_RHO;
    for (; i < n && m->p[i].hz <= hz; i++) {
        if (m->p[i].st == P_BIEN) { p[0] = sin > 1u ? 0 : p[1]; p[1] = &m->p[i]; sin = 0; } else sin++;
    }
    if (!p[1]) return SIN_RHO;
    if (p[1]->hz == hz) return p[1]->rho;
    for (; i < n && !p[2]; i++) if (m->p[i].st == P_BIEN) p[2] = &m->p[i]; else sin++;
    if (!p[2] || sin > 1u) return SIN_RHO;
    for (sin = 0; i < n && !p[3] && sin < 2u; i++) if (m->p[i].st == P_BIEN) p[3] = &m->p[i]; else sin++;
#define CU(q) ((int32_t)((uint32_t)(q)->rho * (q)->rho / 16u))
    const int32_t y1 = CU(p[1]), y2 = CU(p[2]), dx = (int32_t)((p[2]->hz - p[1]->hz) / 16u);
    if (dx <= 0) return p[1]->rho;
    /* las pendientes en los dos puntos, con sus vecinos (que pueden no estar a la misma distancia), por dx */
    const int32_t s = y2 - y1, t = (int32_t)((uint64_t)(hz - p[1]->hz) * 1024u / (p[2]->hz - p[1]->hz));
    int32_t m1 = s, m2 = s;
    if (p[0]) { const int32_t da = (int32_t)((p[1]->hz - p[0]->hz) / 16u); if (da > 0) { const int64_t sa = (int64_t)(y1 - CU(p[0])) * dx / da; m1 = (int32_t)((sa * dx + (int64_t)s * da) / (dx + da)); } }
    if (p[3]) { const int32_t db = (int32_t)((p[3]->hz - p[2]->hz) / 16u); if (db > 0) { const int64_t sb = (int64_t)(CU(p[3]) - y2) * dx / db; m2 = (int32_t)((sb * dx + (int64_t)s * db) / (dx + db)); } }
    if (!p[0]) m1 = 2 * s - m2;
    if (!p[3]) m2 = 2 * s - m1;
    const int64_t c2 = 3 * (int64_t)s - 2 * (int64_t)m1 - m2, c3 = (int64_t)m1 + m2 - 2 * (int64_t)s;
    int64_t v = y1 + ((((c3 * t) / 1024 + c2) * t) / 1024 + m1) * t / 1024;
    const int32_t lo = (y1 < y2 ? y1 : y2) / 4, hi = y1 > y2 ? y1 : y2;      /* ni se inventa un minimo mucho mejor, ni pasa del mayor */
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    const uint32_t r = raiz((uint32_t)v * 16u);
    return r > 4096u ? 4096u : r;
}
#define PASOS 480u
static uint32_t hz_de(const Medida *m, uint32_t i) { const uint32_t a = m->p[0].hz; return a + (uint32_t)((uint64_t)(m->p[m->n - 1u].hz - a) * i / PASOS); }
int Minimo(const Medida *m, uint32_t *hz, uint32_t *rho)
{
    uint32_t mi = SIN_RHO, a = 0, b = 0, pri = PASOS + 1u, ult = 0;
    if (!m->n) return 0;
    for (uint32_t i = 0; i <= PASOS; i++) {
        const uint32_t r = Rho_en(m, hz_de(m, i));
        if (r == SIN_RHO) continue;
        if (pri > PASOS) pri = i;
        ult = i;
        if (r < mi) { mi = r; a = b = i; } else if (r == mi && b + 1u == i) b = i;
    }
    if (mi == SIN_RHO) return 0;
    *hz = hz_de(m, (a + b) / 2u);
    *rho = mi;
    return a == pri || b == ult ? 2 : 1;
}
uint32_t Ancho(const Medida *m, uint32_t tope, int *abierto)
{
    uint32_t h, r, k = 0;
    *abierto = 0;
    if (!Minimo(m, &h, &r) || roe(r) > tope) return 0;
    while (k < PASOS && hz_de(m, k) < h) k++;
    uint32_t a = k, b = k, v;
    while (a && (v = Rho_en(m, hz_de(m, a - 1u))) != SIN_RHO && roe(v) <= tope) a--;
    if (!a || Rho_en(m, hz_de(m, a - 1u)) == SIN_RHO) *abierto = 1;
    while (b < PASOS && (v = Rho_en(m, hz_de(m, b + 1u))) != SIN_RHO && roe(v) <= tope) b++;
    if (b == PASOS || Rho_en(m, hz_de(m, b + 1u)) == SIN_RHO) *abierto = 1;
    return hz_de(m, b) - hz_de(m, a);
}
/* 20 log10(4096 / r), en centesimas */
static int32_t veces_db(uint32_t r)
{
    static const uint16_t T[17] = { 0, 53, 102, 149, 194, 237, 277, 316, 352, 387, 421, 453, 485, 515, 544, 572, 602 };      /* 20 log10(1 + i/16) */
    int32_t d = 0;
    if (!r) return 9999;
    while (r < 4096u) { r *= 2u; d += 602; }
    if (r >= 8192u) return 0;
    const uint32_t f = r - 4096u, i = f / 256u;          /* de 1 a 2: se quita lo que se paso */
    d -= T[i] + (int32_t)((uint32_t)(T[i + 1u] - T[i]) * (f % 256u) / 256u);
    return d < 0 ? 0 : d;
}
int32_t Retorno(uint32_t rho) { const int32_t d = veces_db(rho); return (d + 5) / 10; }
int32_t PerdidaRoe(uint32_t rho)                         /* -10 log10(1 - rho^2) */
{
    if (rho >= 4090u) return 9999;
    const uint32_t q = 4096u - rho * rho / 4096u;
    return (veces_db(q ? q : 1u) + 1) / 2;
}
/* lo que mide media onda (dipolo, las dos ramas) o un cuarto (vertical) de hilo: 142,5 / MHz y 71,25 / MHz metros */
int32_t Largo(uint32_t es, uint32_t q, int vertical)
{
    if (es < 100000u || q < 100000u) return 0;
    const int64_t k = vertical ? 7125000000ll : 14250000000ll;
    return (int32_t)(k / q - k / es);
}
static uint32_t tabla(const int16_t (*t)[2], uint32_t n, int32_t v)
{
    for (uint32_t i = 1; i < n; i++) if (v <= t[i][0]) return (uint32_t)(t[i - 1u][1] + (v - t[i - 1u][0]) * (t[i][1] - t[i - 1u][1]) / (t[i][0] - t[i - 1u][0]));
    return (uint32_t)t[n - 1u][1];
}
/* el medidor de ROE de la radio, con su tabla (0x20199BBA) */
uint32_t Roe_radio(int32_t v)
{
    static const int16_t T[10][2] = { { 0, 100 }, { 48, 150 }, { 80, 200 }, { 105, 250 }, { 120, 300 }, { 159, 400 }, { 195, 500 }, { 229, 1000 }, { 241, 2000 }, { 255, 9999 } };
    return v < 0 ? 0u : tabla(T, 10, v);
}
/* y el de potencia: va con la tension, no con los vatios (0x20199BAE). 50 son 10 W; 143, 50 W; 213, 100 W */
uint32_t W_radio(int32_t v)
{
    static const int16_t T[6][2] = { { 0, 0 }, { 5, 100 }, { 50, 316 }, { 143, 707 }, { 213, 1000 }, { 255, 1176 } };
    const uint32_t r = v < 0 ? 0u : tabla(T, 6, v);
    return (r * r + 5000u) / 10000u;
}

char *F_num(char *b, uint32_t v) { char t[12]; uint32_t k = 0; do t[k++] = (char)('0' + v % 10u); while ((v /= 10u)); while (k) *b++ = t[--k]; *b = 0; return b; }
char *F_mhz(char *b, uint32_t hz)
{
    const uint32_t k = (hz + 500u) / 1000u;
    b = F_num(b, k / 1000u); *b++ = '.';
    for (uint32_t d = 100; d; d /= 10u) *b++ = (char)('0' + k / d % 10u);
    *b = 0;
    return b;
}
char *F_roe(char *b, uint32_t r)
{
    if (r >= 9999u) { *b++ = '9'; *b++ = '9'; *b++ = '+'; *b = 0; return b; }
    if (r >= 1000u) return F_num(b, (r + 50u) / 100u);
    b = F_num(b, r / 100u); *b++ = '.'; *b++ = (char)('0' + r / 10u % 10u); *b++ = (char)('0' + r % 10u); *b = 0;
    return b;
}
char *F_dec(char *b, int32_t v) { if (v < 0) { *b++ = '-'; v = -v; } b = F_num(b, (uint32_t)v / 10u); *b++ = '.'; *b++ = (char)('0' + v % 10); *b = 0; return b; }
