/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ANTENA, las cuentas. Todo con enteros */
#include <string.h>
#include "antena.h"
const Banda BAN[N_BAN] = {
    { "160", 1810000, 2000000 }, { "80", 3500000, 3800000 }, { "60", 5351500, 5366500 }, { "40", 7000000, 7200000 }, { "30", 10100000, 10150000 }, { "20", 14000000, 14350000 },
    { "17", 18068000, 18168000 }, { "15", 21000000, 21450000 }, { "12", 24890000, 24990000 }, { "10", 28000000, 29700000 }, { "6", 50000000, 52000000 }, { "4", 70000000, 70500000 } };
int En_banda(uint32_t hz) { for (uint32_t i = 0; i < N_BAN; i++) if (hz >= BAN[i].lo && hz <= BAN[i].hi) return 1; return 0; }

/* entre los puntos medidos, una curva suave que no se sale de los dos vecinos. Con un hueco entre medias, SIN_RHO */
uint32_t Rho_en(const Medida *m, uint32_t hz)
{
    const uint32_t n = m->n < N_PUN ? m->n : N_PUN;
    for (uint32_t i = 0; i < n; i++) {
        const Punto *a = &m->p[i];
        if (a->hz == hz) return a->st == P_BIEN ? a->rho : SIN_RHO;
        if (i + 1u >= n || hz < a->hz) return SIN_RHO;
        const Punto *b = a + 1;
        if (hz >= b->hz) continue;
        if (a->st != P_BIEN || b->st != P_BIEN || b->hz <= a->hz) return SIN_RHO;
        const int32_t t = (int32_t)((uint64_t)(hz - a->hz) * 256u / (b->hz - a->hz)), y1 = a->rho, y2 = b->rho;
        const int32_t y0 = i && a[-1].st == P_BIEN ? a[-1].rho : 2 * y1 - y2, y3 = i + 2u < n && b[1].st == P_BIEN ? b[1].rho : 2 * y2 - y1;
        const int32_t c1 = y2 - y0, c2 = 2 * y0 - 5 * y1 + 4 * y2 - y3, c3 = 3 * y1 - y0 - 3 * y2 + y3;
        int32_t v = y1 + (((((c3 * t) / 256 + c2) * t) / 256 + c1) * t) / 512;
        int32_t lo = y1 < y2 ? y1 : y2, hi = y1 < y2 ? y2 : y1;
        lo -= 200; hi += 200;                            /* un minimo puede caer un poco por debajo de los dos */
        if (v < lo) v = lo;
        if (v > hi) v = hi;
        return (uint32_t)(v < 0 ? 0 : v > 4096 ? 4096 : v);
    }
    return SIN_RHO;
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
/* el medidor de ROE de la radio: 48 es 1,5; 80 es 2; 120 es 3 (guia CI-V) */
uint32_t Roe_radio(int32_t v) { return v < 0 ? 0u : v <= 48 ? 100u + 50u * (uint32_t)v / 48u : v <= 80 ? 150u + 50u * (uint32_t)(v - 48) / 32u : v <= 120 ? 200u + 100u * (uint32_t)(v - 80) / 40u : 300u + 5u * (uint32_t)(v - 120); }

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
