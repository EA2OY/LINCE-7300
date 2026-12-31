/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: el flujo solar y los indices A y K, de la NOAA (wwv.txt). Con red.inc; Sol_Paso, en cada App_Paso, detras de Red_Paso */
#include <string.h>
#include <stdint.h>
#include "red.h"
extern volatile uint32_t ahora;
uint32_t sol_sfi, sol_a, sol_k10, sol_hay;               /* k10: el K por diez */
static uint8_t so_b[1400];
static uint32_t so_ms;
static uint32_t so_num(const char *t, const char *clave, const char *tras, uint32_t *dec)      /* el primer numero detras de clave (y de tras) */
{
    const char *p = Red_Halla(t, clave);
    if (p && tras) p = Red_Halla(p, tras);
    if (!p) return 0;
    p += strlen(tras ? tras : clave);
    uint32_t v = 0;
    while (*p == ' ' || *p == '\n' || *p == '\r') p++;
    while (*p >= '0' && *p <= '9' && v < 1000u) v = v * 10u + (uint32_t)(*p++ - '0');
    if (dec) *dec = p[0] == '.' && p[1] >= '0' && p[1] <= '9' ? (uint32_t)(p[1] - '0') : 0u;
    return v;
}
static void so_fin(int e, uint32_t n)
{
    so_b[n < sizeof so_b ? n : sizeof so_b - 1u] = 0;
    if (e != 200) { so_ms = ahora - 1740000u; return; }  /* otra vez dentro de un minuto */
    const char *const t = (const char *)so_b;
    uint32_t d = 0;
    const uint32_t f = so_num(t, "Solar flux", 0, 0), k = so_num(t, "K-index", " was ", &d);
    if (f < 50u || f > 600u || k > 9u) return;
    sol_sfi = f; sol_a = so_num(t, "A-index", 0, 0); sol_k10 = k * 10u + d; sol_hay = 1;
}
void Sol_Paso(void)
{
    if (red_hay != RED_BIEN || Red_Va() || (so_ms && (int32_t)(ahora - so_ms) < 1800000)) return;
    if (Red_Pide("https://services.swpc.noaa.gov/text/wwv.txt", 0, so_b, sizeof so_b - 1u, so_fin)) so_ms = ahora | 1u;
}
char *Sol_Texto(char *p)                                 /* SFI 111  A 20  K 3.3 */
{
    extern char *P_s(char *, const char *), *P_n(char *, uint32_t);
    *p = 0;
    if (!sol_hay) return p;
    p = P_n(P_s(p, "SFI "), sol_sfi); p = P_n(P_s(p, "  A "), sol_a); p = P_n(P_s(p, "  K "), sol_k10 / 10u);
    return P_n(P_s(p, "."), sol_k10 % 10u);
}
