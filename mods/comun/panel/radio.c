/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - PANELES: preguntar y mandar a la radio con sus propias ordenes CI-V (ic_civ). Nada de aqui transmite. */
#include <string.h>
#include "panel.h"
int32_t P[P_N];
uint32_t R_hz, R_ms, R_hay_onda;
struct ic_clock R_hora;
struct ic_scope R_onda;
enum { F_B, F_N, F_F, F_M, F_RIT, F_SP, F_REF_, F_TON, F_H, F_L, F_M2 };        /* un octeto, cuatro cifras, frecuencia, modo, RIT, ancho del espectro, nivel del espectro */
#define HJ(h) (1u << (h))
typedef struct { uint8_t p, f, n, c[4]; uint32_t h; } Preg;     /* h: solo con esas hojas abiertas; 0, siempre */
static const Preg LENTAS[] = {
    { P_MODO, F_M, 2, { 0x26, 0 }, 0 }, { P_MODOB, F_M2, 2, { 0x26, 1 }, HJ(H_NO) }, { P_HZB, F_F, 2, { 0x25, 1 }, 0 }, { P_ATT, F_B, 1, { 0x11 }, 0 }, { P_PRE, F_B, 2, { 0x16, 0x02 }, 0 }, { P_AGC, F_B, 2, { 0x16, 0x12 }, 0 },
    { P_NB, F_B, 2, { 0x16, 0x22 }, 0 }, { P_NR, F_B, 2, { 0x16, 0x40 }, 0 }, { P_ANF, F_B, 2, { 0x16, 0x41 }, 0 }, { P_MN, F_B, 2, { 0x16, 0x48 }, 0 }, { P_COMP, F_B, 2, { 0x16, 0x44 }, HJ(H_AUD) | HJ(H_TX) | HJ(H_NO) },
    { P_VOX, F_B, 2, { 0x16, 0x46 }, HJ(H_TX) | HJ(H_NO) }, { P_BK, F_B, 2, { 0x16, 0x47 }, HJ(H_NO) | HJ(H_CW) }, { P_SPLIT, F_B, 1, { 0x0F }, 0 }, { P_RIT, F_B, 2, { 0x21, 1 }, 0 }, { P_RITHZ, F_RIT, 2, { 0x21, 0 }, 0 },
    { P_AF, F_N, 2, { 0x14, 0x01 }, HJ(H_NIVEL) | HJ(H_NO) }, { P_RF, F_N, 2, { 0x14, 0x02 }, HJ(H_NIVEL) | HJ(H_RX) }, { P_SQL, F_N, 2, { 0x14, 0x03 }, HJ(H_NIVEL) | HJ(H_FM) | HJ(H_SCAN) }, { P_PWR, F_N, 2, { 0x14, 0x0A }, HJ(H_NIVEL) | HJ(H_NO) | HJ(H_TX) | HJ(H_CW) }, { P_MIC, F_N, 2, { 0x14, 0x0B }, HJ(H_AUD) | HJ(H_NIVEL) | HJ(H_TX) },
    { P_NBN, F_N, 2, { 0x14, 0x12 }, HJ(H_NIVEL) }, { P_NRN, F_N, 2, { 0x14, 0x06 }, HJ(H_NIVEL) }, { P_KEY, F_N, 2, { 0x14, 0x0C }, HJ(H_NIVEL) | HJ(H_CW) }, { P_ANCHO, F_B, 2, { 0x1A, 0x03 }, 0 }, { P_TUNER, F_B, 2, { 0x1C, 1 }, HJ(H_NO) | HJ(H_TX) },
    { P_LOCK, F_B, 2, { 0x16, 0x50 }, 0 }, { P_VD, F_N, 2, { 0x15, 0x15 }, 0 }, { P_SCOPE, F_B, 2, { 0x27, 0x10 }, 0 }, { P_SFIJO, F_B, 3, { 0x27, 0x14, 0 }, 0 }, { P_SPAN, F_SP, 3, { 0x27, 0x15, 0 }, 0 },
    { P_HOLD, F_B, 3, { 0x27, 0x17, 0 }, HJ(H_ONDA) | HJ(H_NO) }, { P_REF, F_REF_, 3, { 0x27, 0x19, 0 }, HJ(H_ONDA) },
    { P_OVF, F_B, 2, { 0x15, 0x07 }, 0 },
    { P_IPP, F_B, 2, { 0x16, 0x65 }, HJ(H_RX) }, { P_AGCT, F_B, 2, { 0x1A, 0x04 }, HJ(H_RX) }, { P_PBT1, F_N, 2, { 0x14, 0x07 }, HJ(H_RX) | HJ(H_NO) }, { P_PBT2, F_N, 2, { 0x14, 0x08 }, HJ(H_RX) | HJ(H_NO) },
    { P_NPOS, F_N, 2, { 0x14, 0x0D }, HJ(H_RX) | HJ(H_NO) }, { P_NANCHO, F_B, 2, { 0x16, 0x57 }, HJ(H_RX) | HJ(H_NO) }, { P_FORMA, F_B, 2, { 0x16, 0x56 }, HJ(H_RX) }, { P_PICO, F_B, 2, { 0x16, 0x4F }, HJ(H_RX) },
    { P_TBW, F_B, 2, { 0x16, 0x58 }, HJ(H_TX) | HJ(H_AUD) }, { P_TBC, F_B, 4, { 0x1A, 5, 0, 0x14 }, HJ(H_AUD) }, { P_COMPN, F_N, 2, { 0x14, 0x0E }, HJ(H_TX) | HJ(H_AUD) }, { P_MON, F_B, 2, { 0x16, 0x45 }, HJ(H_AUD) | HJ(H_NO) | HJ(H_TX) | HJ(H_RX) }, { P_MONN, F_N, 2, { 0x14, 0x15 }, HJ(H_TX) | HJ(H_AUD) },
    { P_VOXN, F_N, 2, { 0x14, 0x16 }, HJ(H_TX) }, { P_AVOX, F_N, 2, { 0x14, 0x17 }, HJ(H_TX) }, { P_PITCH, F_N, 2, { 0x14, 0x09 }, HJ(H_CW) | HJ(H_NO) }, { P_BKD, F_N, 2, { 0x14, 0x0F }, HJ(H_CW) },
    { P_TONO, F_B, 2, { 0x16, 0x42 }, HJ(H_FM) }, { P_TSQL, F_B, 2, { 0x16, 0x43 }, HJ(H_FM) }, { P_TONF, F_TON, 2, { 0x1B, 0 }, HJ(H_FM) }, { P_TSQF, F_TON, 2, { 0x1B, 1 }, HJ(H_FM) },
    { P_DTX, F_B, 2, { 0x21, 2 }, HJ(H_NO) | HJ(H_SPLIT) }, { P_PASO, F_B, 1, { 0x10 }, HJ(H_TEC) | HJ(H_AJU) }, { P_BRILLO, F_N, 2, { 0x14, 0x19 }, HJ(H_AJU) },
    { P_SVEL, F_B, 3, { 0x27, 0x1A, 0 }, HJ(H_ONDA2) | HJ(H_NO) }, { P_STX, F_B, 2, { 0x27, 0x1B }, HJ(H_ONDA2) }, { P_SCEN, F_B, 2, { 0x27, 0x1C }, HJ(H_ONDA2) }, { P_SVBW, F_B, 3, { 0x27, 0x1D, 0 }, HJ(H_ONDA2) },
    { P_SBORDE, F_B, 3, { 0x27, 0x16, 0 }, HJ(H_ONDA2) },
    { P_EQB, F_B, 4, { 0x1A, 5, 0, 2 }, HJ(H_EQ) }, { P_EQT, F_B, 4, { 0x1A, 5, 0, 3 }, HJ(H_EQ) }, { P_EQTB, F_B, 4, { 0x1A, 5, 0, 0x12 }, HJ(H_EQ) | HJ(H_AUD) }, { P_EQTT, F_B, 4, { 0x1A, 5, 0, 0x13 }, HJ(H_EQ) | HJ(H_AUD) },
    { P_EQH, F_H, 4, { 0x1A, 5, 0, 1 }, HJ(H_EQ) }, { P_EQL, F_L, 4, { 0x1A, 5, 0, 1 }, HJ(H_EQ) } };
#define N_LENTAS (sizeof LENTAS / sizeof *LENTAS)
static const Preg OYE[] = { { P_S, F_N, 2, { 0x15, 0x02 }, 0 }, { P_TX, F_B, 2, { 0x1C, 0 }, 0 } };
static const Preg EMITE[] = { { P_PO, F_N, 2, { 0x15, 0x11 }, 0 }, { P_ALC, F_N, 2, { 0x15, 0x13 }, 0 }, { P_SWR, F_N, 2, { 0x15, 0x12 }, 0 }, { P_COM, F_N, 2, { 0x15, 0x14 }, 0 },
    { P_ID, F_N, 2, { 0x15, 0x16 }, 0 }, { P_TX, F_B, 2, { 0x1C, 0 }, 0 } };

static int32_t bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t dec(uint32_t v) { return (uint8_t)(v / 10u % 10u << 4 | v % 10u); }
static int32_t hz5(const uint8_t *a)                      /* -1 si no son cifras, o pasa de 100 MHz */
{
    int32_t v = 0;
    if (a[4] || (a[3] >> 4) > 9) return -1;
    for (int i = 4; i >= 0; i--) { if ((a[i] >> 4) > 9 || (a[i] & 15) > 9) return -1; v = v * 100 + bcd(a[i]); }
    return v;
}
static void a5(uint8_t *a, uint32_t hz) { for (int i = 0; i < 5; i++) { a[i] = dec(hz % 100u); hz /= 100u; } }

/* el ecualizador: cada modo tiene su punto del menu. 0: ese modo no lo tiene */
static uint8_t eq_punto(int p)
{
    static const uint8_t K[5][5] = { { 0x01, 0x02, 0x03, 0x12, 0x13 }, { 0x04, 0x05, 0x06, 0x17, 0x18 }, { 0x07, 0x08, 0x09, 0x19, 0x20 }, { 0x10, 0, 0, 0, 0 }, { 0x11, 0, 0, 0, 0 } };
    const int32_t m = P[P_MODO];
    const int f = m == 0 || m == 1 ? 0 : m == 2 ? 1 : m == 5 ? 2 : m == 3 || m == 7 ? 3 : 4;
    return K[f][p == P_EQB ? 1 : p == P_EQT ? 2 : p == P_EQTB ? 3 : p == P_EQTT ? 4 : 0];
}
static int pregunta(const Preg *q)
{
    uint8_t a[24], c[4];
    memcpy(c, q->c, 4);
    if (q->p >= P_EQB && q->p <= P_EQL) {
        c[3] = eq_punto(q->p);
        if (!c[3]) { P[q->p] = -1; return 1; }
    }
    if (q->p == P_TBC) {                                 /* los cortes de WIDE, MID o NAR: el que este puesto */
        if (P[P_TBW] < 0 || P[P_TBW] > 2) { P[P_TBC] = -1; return 1; }
        c[3] = (uint8_t)(0x14 + P[P_TBW]);
    }
    const int n = ic_civ(c, q->n, a, sizeof a), k = q->n;
    if (n == IC_CIV_E_BUSY) return 0;
    int32_t v = -1;
    const uint8_t *d = a + k;
    const int m = n - k;
    if (m >= 1)
        switch (q->f) {
        case F_B: v = q->c[0] == 0x1A ? bcd(d[0]) : d[0]; break;
        case F_N: if (m >= 2) v = bcd(d[0]) * 100 + bcd(d[1]); break;
        case F_F: if (m >= 5) v = hz5(d); break;
        case F_M: if (m >= 3) { v = d[0]; P[P_DATA] = d[1]; P[P_FIL] = d[2]; } break;
        case F_M2: if (m >= 3) v = d[0] | (d[1] > 0) << 8 | (d[2] & 15) << 16; break;
        case F_RIT: v = 0; if (m >= 3) { v = bcd(d[1]) * 100 + bcd(d[0]); if (d[2]) v = -v; } break;
        case F_SP: if (m >= 5) v = hz5(d); break;
        case F_TON: if (m >= 2) v = bcd(d[m - 2]) * 100 + bcd(d[m - 1]); break;
        case F_H: v = bcd(d[0]); break;
        case F_L: if (m >= 2) v = bcd(d[1]); break;
        case F_REF_: v = 0; if (m >= 3) { v = bcd(d[0]) * 100 + bcd(d[1]); if (d[2]) v = -v; } break;
        default: break;
        }
    if (q->p == P_RITHZ || q->p == P_REF) { if (m >= 3) P[q->p] = v; }
    else P[q->p] = v;
    return 1;
}
static uint32_t repasa;                                  /* tras un cambio, tantas preguntas seguidas de los ajustes: uno puede mover otro (ATT quita el previo) */
static uint32_t luego, pareja;                                 /* lo que hay que preguntar ya, por haberlo cambiado: 1 + el sitio en LENTAS */
static void otra_vez(int p) { for (uint32_t i = 0; i < N_LENTAS; i++) if (LENTAS[i].p == p) luego = i + 1u; }

void R_mira(int p, int q) { pareja = 0; if (q) { otra_vez(q); pareja = luego; } otra_vez(p); }

/* ---- ordenes: se guardan y salen de una en una ---- */
static struct { uint8_t n, p, c[12]; } cola[8];
static uint32_t cw, cr;
static void manda(int p, const uint8_t *c, uint32_t n)
{
    if (cw - cr >= 8u) return;
    cola[cw % 8u].n = (uint8_t)n;
    cola[cw % 8u].p = (uint8_t)p;
    memcpy(cola[cw % 8u].c, c, n);
    cw++;
}
static void manda3(int p, uint32_t a, uint32_t b, int32_t v) { const uint8_t c[3] = { (uint8_t)a, (uint8_t)b, (uint8_t)v }; manda(p, c, 3); P[p] = v; }
static void nivel(int p, int32_t v)
{
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    for (uint32_t i = 0; i < N_LENTAS; i++)
        if (LENTAS[i].p == p) {
            const uint8_t c[4] = { LENTAS[i].c[0], LENTAS[i].c[1], dec((uint32_t)v / 100u), dec((uint32_t)v % 100u) };
            if (cw != cr && cola[(cw - 1u) % 8u].p == p) cw--;      /* al arrastrar, solo la ultima */
            manda(p, c, 4);
            P[p] = v;
        }
}
static void frecuencia(uint32_t hz)
{
    uint8_t c[6] = { 0x05 };
    if (hz < 30000u || hz > 74800000u) return;
    a5(c + 1, hz);
    manda(P_MODO, c, 6);
}
/* los tonos de FM, en decimas de Hz */
static const uint16_t TON[50] = { 670, 693, 719, 744, 770, 797, 825, 854, 885, 915, 948, 974, 1000, 1035, 1072, 1109, 1148, 1188, 1230, 1273, 1318, 1365, 1413, 1462, 1514, 1567, 1598, 1622, 1655, 1679, 1713, 1738, 1773,
    1799, 1835, 1862, 1899, 1928, 1966, 1995, 2035, 2065, 2107, 2181, 2257, 2291, 2336, 2418, 2503, 2541 };
uint32_t R_tono(int32_t v) { uint32_t i = 0; while (i < 49u && TON[i] < v) i++; return i; }
Memo R_mem[8];
int32_t R_mpag, R_melige = -1, R_mconf;
uint32_t R_mguarda, R_barre;
char R_tec[12];
static uint32_t barre_ms;
static void mem_pide(void) { for (int i = 0; i < 8; i++) R_mem[i].estado = 0; }
static void manda1(int p, uint8_t a) { manda(p, &a, 1); }
static void canal(int32_t n) { const uint8_t c[3] = { 0x08, dec((uint32_t)n / 100u), dec((uint32_t)n % 100u) }; manda(P_MODO, c, 3); }
static void onda3(int p, uint8_t s, int32_t v) { const uint8_t c[4] = { 0x27, s, 0, (uint8_t)v }; manda(p, c, 4); P[p] = v; }
static void rit(int32_t v)
{
    if (v > 9999) v = 9999;
    if (v < -9999) v = -9999;
    const uint32_t u = (uint32_t)(v < 0 ? -v : v);
    const uint8_t c[5] = { 0x21, 0, dec(u % 100u), dec(u / 100u), v < 0 };
    manda(P_RITHZ, c, 5);
    P[P_RITHZ] = v;
}
static void eq(int p, int32_t v) { const uint8_t c[5] = { 0x1A, 5, 0, eq_punto(p), dec((uint32_t)v) }; if (c[3]) { manda(p, c, 5); P[p] = v; } }
static void eq_hl(int32_t h, int32_t l)
{
    if (P[P_EQH] < 0 || P[P_EQL] < 0 || h < 0 || h > 20 || l < 5 || l > 25 || h >= l) return;
    const uint8_t c[6] = { 0x1A, 5, 0, eq_punto(P_EQH), dec((uint32_t)h), dec((uint32_t)l) };
    manda(P_EQH, c, 6);
    P[P_EQH] = h; P[P_EQL] = l;
}
/* 7.074 son MHz; 7074, kHz; menos de 100 sin punto, MHz */
static uint32_t tecleado(void)
{
    uint32_t e = 0, d = 0, nd = 0, punto = 0;
    for (const char *s = R_tec; *s; s++) {
        if (*s == '.') { punto = 1; continue; }
        if (!punto) e = e * 10u + (uint32_t)(*s - '0');
        else if (nd < 6u) { d = d * 10u + (uint32_t)(*s - '0'); nd++; }
    }
    if (!punto && e >= 100u) return e < 80000u ? e * 1000u : 0u;
    while (nd++ < 6u) d *= 10u;
    return e < 80u ? e * 1000000u + d : 0u;
}
static void tecla(int g)
{
    uint32_t n = (uint32_t)strlen(R_tec);
    if (g == 12) { const uint32_t f = tecleado(); if (f >= 30000u && f <= 74800000u) { frecuencia(f); R_tec[0] = 0; } }
    else if (g == 11) { if (n) R_tec[n - 1u] = 0; }
    else if (n < 9u && !(g == 10 && strchr(R_tec, '.'))) { R_tec[n] = g == 10 ? '.' : (char)('0' + g); R_tec[n + 1u] = 0; }
}
static void memoria(int32_t i)                           /* se ha tocado una de la lista */
{
    const int32_t n = R_mpag * 8 + i + 1;
    if (n > N_CAN) return;
    const uint32_t st = R_mem[i].estado;
    if (!R_mguarda) {
        if (st == 2u) { canal(n); manda1(P_MODO, 0x08); R_melige = n; }
        return;
    }
    if (!st) return;
    if (st == 2u && R_mconf != n) { R_mconf = n; return; }       /* si hay algo, se pide otro toque */
    canal(n);
    manda1(P_MODO, 0x09);
    R_mconf = 0;
    R_mguarda = 0;
    R_melige = n;
    R_mem[i].estado = 0;
}
/* poner un ajuste en un valor, sin pasar por los demas */
static void pon(int p, int32_t v)
{
    switch (p) {
    case P_ATT: { const uint8_t c[2] = { 0x11, v ? 0x20 : 0 }; manda(P_ATT, c, 2); P[P_ATT] = c[1]; break; }
    case P_PRE: manda3(P_PRE, 0x16, 0x02, v); break;
    case P_AGC: manda3(P_AGC, 0x16, 0x12, v); break;
    case P_ANF:                                          /* 0 no, 1 automatico, 2 manual */
        manda3(P_ANF, 0x16, 0x41, v == 1);
        manda3(P_MN, 0x16, 0x48, v == 2);
        break;
    case P_TBW: manda3(P_TBW, 0x16, 0x58, v); P[P_TBC] = -1; break;
    case P_SVEL: onda3(P_SVEL, 0x1A, v); if (P[P_HOLD] > 0) onda3(P_HOLD, 0x17, 0); break;
    default: break;
    }
}
void R_pregunta_todo(void) { repasa = 60; }
#define CICLO(p, a, b, tope) manda3(p, a, b, P[p] < 0 || P[p] >= (tope) ? 0 : P[p] + 1)
static uint32_t banda_pide;                              /* 1..10: leer el registro de esa banda e ir a el */
void R_haz(int a, int g)
{
    static const uint32_t SP[8] = { 2500, 5000, 10000, 25000, 50000, 100000, 250000, 500000 };
    if (ic_tx_state() > 0 && a != A_NIVEL && a != A_TEC && !(a == A_MAS && V_niv != P_REF)) /* transmitiendo no se cambia nada, salvo los niveles */
        return;
    switch (a) {
    case A_ATT: { const uint8_t c[2] = { 0x11, P[P_ATT] > 0 ? 0 : 0x20 }; manda(P_ATT, c, 2); P[P_ATT] = c[1]; break; }
    case A_PRE: manda3(P_PRE, 0x16, 0x02, P[P_PRE] >= 2 || P[P_PRE] < 0 ? 0 : P[P_PRE] + 1); break;
    case A_AGC: manda3(P_AGC, 0x16, 0x12, P[P_AGC] >= 3 || P[P_AGC] < 1 ? 1 : P[P_AGC] + 1); break;
    case A_NB: manda3(P_NB, 0x16, 0x22, P[P_NB] <= 0); break;
    case A_NR: manda3(P_NR, 0x16, 0x40, P[P_NR] <= 0); break;
    case A_NOTCH:                                        /* no, automatico, manual */
        if (P[P_ANF] > 0) { manda3(P_ANF, 0x16, 0x41, 0); manda3(P_MN, 0x16, 0x48, 1); }
        else if (P[P_MN] > 0) manda3(P_MN, 0x16, 0x48, 0);
        else manda3(P[P_ANF] < 0 ? P_MN : P_ANF, 0x16, P[P_ANF] < 0 ? 0x48 : 0x41, 1);
        break;
    case A_COMP: manda3(P_COMP, 0x16, 0x44, P[P_COMP] <= 0); break;
    case A_VOX: manda3(P_VOX, 0x16, 0x46, P[P_VOX] <= 0); break;
    case A_BK: manda3(P_BK, 0x16, 0x47, P[P_BK] >= 2 || P[P_BK] < 0 ? 0 : P[P_BK] + 1); break;
    case A_LOCK: manda3(P_LOCK, 0x16, 0x50, P[P_LOCK] <= 0); break;
    case A_SPLIT: { const uint8_t c[2] = { 0x0F, P[P_SPLIT] <= 0 }; manda(P_SPLIT, c, 2); P[P_SPLIT] = c[1]; break; }
    case A_RIT: manda3(P_RIT, 0x21, 1, P[P_RIT] <= 0); break;
    case A_RIT0: { const uint8_t c[5] = { 0x21, 0, 0, 0, 0 }; manda(P_RITHZ, c, 5); P[P_RITHZ] = 0; break; }
    case A_TUNER: manda3(P_TUNER, 0x1C, 1, P[P_TUNER] <= 0); break;
    case A_AB: { const uint8_t c[2] = { 0x07, 0xB0 }; manda(P_MODO, c, 2); break; }
    case A_IGUAL: { const uint8_t c[2] = { 0x07, 0xA0 }; manda(P_HZB, c, 2); break; }
    case A_FIL: case A_MODO: case A_DATA: {              /* 26: modo, datos y filtro de una vez */
        uint8_t c[5] = { 0x26, 0, (uint8_t)P[P_MODO], (uint8_t)(P[P_DATA] > 0), (uint8_t)P[P_FIL] };
        if (P[P_MODO] < 0) break;
        if (a == A_FIL) c[4] = (uint8_t)(g ? g : P[P_FIL] >= 3 ? 1 : P[P_FIL] + 1);
        else if (a == A_MODO) { c[2] = (uint8_t)g; c[3] = 0; }
        else c[3] = !c[3];
        if (c[2] != 0 && c[2] != 1 && c[2] != 2 && c[2] != 5) c[3] = 0;      /* DATA solo en LSB, USB, AM y FM */
        P[P_MODO] = c[2]; P[P_DATA] = c[3]; P[P_FIL] = c[4];
        manda(P_MODO, c, 5);
        otra_vez(P_ANCHO);
        break;
    }
    case A_ANCHO: {
        const int32_t t = P[P_MODO] == 2 ? 49 : P[P_MODO] == 4 || P[P_MODO] == 8 ? 31 : 40, v = P[P_ANCHO] + g;
        if (P[P_ANCHO] >= 0 && v >= 0 && v <= t) { const uint8_t c[3] = { 0x1A, 3, dec((uint32_t)v) }; manda(P_ANCHO, c, 3); P[P_ANCHO] = v; }
        break;
    }
    case A_BANDA:
        if (g <= 10) banda_pide = (uint32_t)g; else frecuencia(70200000u);
        break;
    case A_NIVEL: {
        const int p = g >> 8;
        int32_t v = g & 255;
        if ((p == P_PBT1 || p == P_PBT2 || p == P_NPOS) && v > 121 && v < 135) v = 128;      /* el centro, facil de encontrar */
        nivel(p, v);
        break;
    }
    case A_EQ: eq(g >> 8, ((g & 255) * 10 + 127) / 255); break;
    case A_EQH: eq_hl(P[P_EQH] + g, P[P_EQL]); break;
    case A_EQL: eq_hl(P[P_EQH], P[P_EQL] + g); break;
    case A_IPP: CICLO(P_IPP, 0x16, 0x65, 1); break;
    case A_AGCT: { const int32_t v = P[P_AGCT] < 0 || P[P_AGCT] >= 13 ? 0 : P[P_AGCT] + 1; const uint8_t c[3] = { 0x1A, 4, dec((uint32_t)v) }; manda(P_AGCT, c, 3); P[P_AGCT] = v; break; }
    case A_PBT0: nivel(P_PBT1, 128); nivel(P_PBT2, 128); break;
    case A_NANCHO: CICLO(P_NANCHO, 0x16, 0x57, 2); break;
    case A_FORMA: CICLO(P_FORMA, 0x16, 0x56, 1); break;
    case A_TBW: CICLO(P_TBW, 0x16, 0x58, 2); break;
    case A_TBL: case A_TBH: {                            /* los cortes: decenas, el de arriba (2500, 2700, 2800, 2900); unidades, el de abajo (100, 200, 300, 500) */
        const int32_t v = P[P_TBC], h = v / 10 + (a == A_TBH ? g : 0), l = v % 10 + (a == A_TBL ? g : 0);
        if (v < 0 || P[P_MODO] > 1 || P[P_TBW] < 0 || h < 0 || h > 3 || l < 0 || l > 3) break;
        const uint8_t c[5] = { 0x1A, 5, 0, (uint8_t)(0x14 + P[P_TBW]), (uint8_t)(h << 4 | l) };
        manda(P_TBC, c, 5); P[P_TBC] = h * 10 + l;
        break;
    }
    case A_ESSB: {                                       /* lo mas ancho que da la radio, y sin compresor */
        static const uint8_t c[5] = { 0x1A, 5, 0, 0x14, 0x30 };
        manda3(P_TBW, 0x16, 0x58, 0); manda(P_TBC, c, 5); P[P_TBC] = 30; manda3(P_COMP, 0x16, 0x44, 0);
        break;
    }
    case A_PICO: CICLO(P_PICO, 0x16, 0x4F, 1); break;
    case A_MON: CICLO(P_MON, 0x16, 0x45, 1); break;
    case A_TONO: CICLO(P_TONO, 0x16, 0x42, 1); if (P[P_TONO] > 0) P[P_TSQL] = 0; break;
    case A_TSQL: CICLO(P_TSQL, 0x16, 0x43, 1); if (P[P_TSQL] > 0) P[P_TONO] = 0; break;
    case A_TONF: case A_TSQF: {
        const int p = a == A_TONF ? P_TONF : P_TSQF;
        const uint32_t v = TON[(R_tono(P[p]) + (uint32_t)(50 + g)) % 50u];
        const uint8_t c[5] = { 0x1B, p == P_TSQF, 0, dec(v / 100u), dec(v % 100u) };
        manda(p, c, 5);
        P[p] = (int32_t)v;
        break;
    }
    case A_DTX: CICLO(P_DTX, 0x21, 2, 1); break;
    case A_RITD: rit(P[P_RITHZ] + g); if (P[P_RIT] <= 0 && P[P_DTX] <= 0) manda3(P_RIT, 0x21, 1, 1); break;
    case A_SPLITQ: {                                     /* el otro VFO, a tantos Hz, y split */
        uint8_t c[7] = { 0x25, 1 };
        const uint8_t m[5] = { 0x26, 1, (uint8_t)P[P_MODO], (uint8_t)(P[P_DATA] > 0), (uint8_t)P[P_FIL] };
        const uint8_t sp[2] = { 0x0F, 1 };
        if (P[P_MODO] < 0) break;
        a5(c + 2, (uint32_t)((int32_t)R_hz + g));
        manda(P_HZB, c, 7);
        manda(P_HZB, m, 5);
        manda(P_SPLIT, sp, 2);
        break;
    }
    case A_PASO: { const uint8_t c[2] = { 0x10, (uint8_t)(P[P_PASO] < 0 || P[P_PASO] >= 8 ? 0 : P[P_PASO] + 1) }; manda(P_PASO, c, 2); P[P_PASO] = c[1]; break; }
    case A_SVEL: onda3(P_SVEL, 0x1A, P[P_SVEL] < 0 || P[P_SVEL] >= 2 ? 0 : P[P_SVEL] + 1); break;
    case A_SVBW: onda3(P_SVBW, 0x1D, P[P_SVBW] == 0); break;
    case A_SBORDE: onda3(P_SBORDE, 0x16, P[P_SBORDE] < 1 || P[P_SBORDE] >= 3 ? 1 : P[P_SBORDE] + 1); break;
    case A_STX: CICLO(P_STX, 0x27, 0x1B, 1); break;
    case A_SCEN: CICLO(P_SCEN, 0x27, 0x1C, 2); break;
    case A_VFO: manda1(P_MODO, 0x07); R_melige = -1; break;
    case A_MVFO: manda1(P_MODO, 0x0A); manda1(P_MODO, 0x07); R_melige = -1; break;
    case A_MEM: memoria(g); break;
    case A_MPAG: R_mpag = (R_mpag + 13 + g) % 13; R_mconf = 0; mem_pide(); break;
    case A_MGUARDA: R_mguarda = !R_mguarda; R_mconf = 0; break;
    case A_SCAN: {
        const uint8_t c[2] = { 0x0E, (uint8_t)g };
        if (g > 0 && g < 0x20) { manda1(P_MODO, 0x07); R_melige = -1; }      /* en una memoria, la radio barreria las memorias */
        if (g == 0x22) manda1(P_MODO, 0x08);
        manda(P_MODO, c, 2);
        if (g < 0xA0) { R_barre = g ? 1u + (uint32_t)g : 0u; barre_ms = R_ms; }
        break;
    }
    case A_TEC: tecla(g); break;
    case A_HABLA: { static const uint8_t c[2] = { 0x13, 0 }; manda(P_MODO, c, 2); break; }
    case A_CIFRA: frecuencia((uint32_t)((int32_t)R_hz + g)); break;
    case A_ONDA: {
        const int32_t paso = P[P_MODO] == 2 || P[P_MODO] == 5 ? 1000 : 100;
        const int32_t w = R_onda.high - R_onda.low;
        if (w > 0) frecuencia((uint32_t)((R_onda.low + (int32_t)((int64_t)w * g / 474) + paso / 2) / paso * paso));
        break;
    }
    case A_SPAN: { uint8_t c[8] = { 0x27, 0x15, 0 }; a5(c + 3, SP[g & 7]); manda(P_SPAN, c, 8); P[P_SPAN] = (int32_t)SP[g & 7]; break; }
    case A_SFIJO: { const uint8_t c[4] = { 0x27, 0x14, 0, P[P_SFIJO] <= 0 }; manda(P_SFIJO, c, 4); P[P_SFIJO] = c[3]; break; }
    case A_HOLD: { const uint8_t c[4] = { 0x27, 0x17, 0, P[P_HOLD] <= 0 }; manda(P_HOLD, c, 4); P[P_HOLD] = c[3]; break; }
    case A_REF: {
        int32_t v = P[P_REF] + g * 50, u;
        if (v > 2000) v = 2000;
        if (v < -2000) v = -2000;
        u = v < 0 ? -v : v;
        const uint8_t c[6] = { 0x27, 0x19, 0, dec((uint32_t)u / 100u), dec((uint32_t)u % 100u), v < 0 };
        manda(P_REF, c, 6); P[P_REF] = v;
        break;
    }
    case A_PON: pon(g >> 8, g & 255); break;
    case A_MAS:
        if (V_niv == P_REF) R_haz(A_REF, g);
        else if (P[V_niv] >= 0) nivel((int)V_niv, V_sube(g));
        break;
    case A_DSPM:                                         /* la ventana del filtro */
        if (V_pest == 1u) R_haz(A_ANCHO, g);
        else if (V_pest == 2u) { if (P[P_MN] <= 0) pon(P_ANF, 2); else if (P[P_NPOS] >= 0) nivel(P_NPOS, P[P_NPOS] + 2 * g); }
        else {
            if (P[P_PBT1] >= 0) nivel(P_PBT1, P[P_PBT1] + 4 * g);
            if (V_pest == 0u && P[P_PBT2] >= 0) nivel(P_PBT2, P[P_PBT2] + 4 * g);
        }
        break;
    case A_SCOPE: manda3(P_SCOPE, 0x27, 0x10, 1); break;
    default: break;
    }
}

static uint32_t abierto, era;                            /* era: 1 + si el espectro estaba puesto al abrir */
void R_abre(void) { for (int i = 0; i < P_N; i++) P[i] = -1; P[P_RITHZ] = P[P_REF] = 0; abierto = 1; era = 0; cw = cr = 0; banda_pide = 0; R_mguarda = 0; R_mconf = 0; R_barre = 0; R_melige = -1; R_tec[0] = 0; mem_pide(); }
void R_deja(void)
{
    if (abierto && era == 1u) { static const uint8_t c[3] = { 0x27, 0x10, 0 }; ic_civ(c, 3, 0, 0); }
    abierto = 0;
}
static uint32_t onda_ms;
/* las senales, por 2 o por 4: se estira lo que sale del ruido, y el ruido se queda donde esta. Es solo el dibujo: la radio no cambia */
static void amplia(const struct ic_scope *s)
{
    const uint32_t g = X_vista >> 14 & 3u;
    int suelo = 0;
    if (g) {                                             /* el ruido: por debajo esta un tercio de los puntos */
        uint16_t c[161] = { 0 };
        for (int i = 0; i < 475; i++) c[s->level[i] > 160 ? 160 : s->level[i]]++;
        for (int n = c[0]; n < 158 && suelo < 160; n += c[++suelo]) {}
    }
    for (int i = 0; i < 475; i++) {
        const int v = s->level[i] > 160 ? 160 : s->level[i], n = v <= suelo ? v : suelo + (v - suelo) * (g == 2u ? 4 : g ? 2 : 1);
        R_onda.level[i] = (uint8_t)(n > 160 ? 160 : n);
    }
}
static int mem_lee(void)                                 /* una memoria de la pagina; 1: ha preguntado */
{
    for (int i = 0; i < 8; i++) {
        Memo *m = &R_mem[i];
        const uint32_t n = (uint32_t)(R_mpag * 8 + i + 1);
        if (m->estado || n > N_CAN) continue;
        const uint8_t c[4] = { 0x1A, 0, dec(n / 100u), dec(n % 100u) };
        uint8_t a[48];
        const int k = ic_civ(c, 4, a, sizeof a);
        if (k == IC_CIV_E_BUSY) return 1;
        if (k < 43) { m->estado = 1; return 1; }
        if (hz5(a + 5) < 0) { m->estado = 1; return 1; }
        m->hz = (uint32_t)hz5(a + 5);
        m->modo = a[10];
        m->datos = a[12] >> 4;
        for (int j = 0; j < 10; j++) m->nombre[j] = a[33 + j] >= 32 && a[33 + j] < 127 ? (char)a[33 + j] : ' ';
        m->nombre[10] = 0;
        for (int j = 9; j >= 0 && m->nombre[j] == ' '; j--) m->nombre[j] = 0;
        m->estado = 2;
        return 1;
    }
    return 0;
}
void R_paso(void)
{
    static uint32_t i, j, t, hz0;
    R_hz = ic_frequency_hz();
    if (R_hz != hz0) { hz0 = R_hz; barre_ms = R_ms; }
    if (R_barre && R_ms - barre_ms > 6000u) R_barre = 0;      /* parado: se acabo, o hay una senal */
    ic_clock(&R_hora);
    const uint32_t hubo = R_onda.seq;
    static struct ic_scope cruda;                        /* como viene; R_onda, con las senales por 2 o por 4 */
    const int hay = ic_scope(&cruda);
    if (hay) { R_onda.low = cruda.low; R_onda.high = cruda.high; }
    if (hay && cruda.seq != hubo) { amplia(&cruda); R_onda.seq = cruda.seq; onda_ms = R_ms; R_hay_onda = 1; }
    else if (R_ms - onda_ms > 2500u) R_hay_onda = 0;
    if (cr != cw) {
        const int r = ic_civ(cola[cr % 8u].c, cola[cr % 8u].n, 0, 0);
        if (r == IC_CIV_E_BUSY) return;
        otra_vez(cola[cr % 8u].p == P_ATT ? P_PRE : P_ATT);      /* el atenuador y el previo se mueven el uno al otro */
        pareja = cola[cr % 8u].p == P_ATT || cola[cr % 8u].p == P_PRE ? luego : 0u;
        otra_vez(cola[cr % 8u].p);
        repasa = 45;
        if (r) ic_log_u32("paneles.no", (uint32_t)cola[cr % 8u].c[0] << 8 | cola[cr % 8u].c[1]);
        cr++;
        return;
    }
    if (banda_pide) {
        const uint8_t c[4] = { 0x1A, 1, dec(banda_pide), 1 };
        uint8_t a[24];
        const int n = ic_civ(c, 4, a, sizeof a);
        if (n == IC_CIV_E_BUSY) return;
        if (n >= 11) {                                   /* frecuencia, modo y filtro del registro */
            const uint8_t m[5] = { 0x26, 0, a[9], (uint8_t)(n > 11 && a[11] >> 4 ? 1 : 0), a[10] };
            frecuencia((uint32_t)hz5(a + 4));
            if (a[10] >= 1 && a[10] <= 3) manda(P_MODO, m, 5);
        }
        banda_pide = 0;
        return;
    }
    if (luego) { if (pregunta(&LENTAS[luego - 1u])) { luego = pareja; pareja = 0; } return; }
    if (era == 0u && P[P_SCOPE] >= 0) {
        era = 1u + (P[P_SCOPE] > 0);
        if (era == 1u) R_haz(A_SCOPE, 0);
        return;
    }
    if (repasa) repasa--;
    if (++t % 3u && !repasa) {                                      /* de cada tres, dos son de los medidores */
        const int tx = P[P_TX] > 0;
        const uint32_t n = tx ? sizeof EMITE / sizeof *EMITE : sizeof OYE / sizeof *OYE;
        j = (j + 1u) % n;
        pregunta(tx ? &EMITE[j] : &OYE[j]);
    } else {
        static uint32_t de_hoja, k, nv;
        const uint32_t hj = hoja == H_MENU ? ~0u : HJ(hoja);      /* la rejilla de funciones lo ensena todo */
        if (hoja == H_MEM && mem_lee()) return;
        if (ventana == V_NIV && P[P_TX] <= 0 && ++nv % 4u == 0u) { otra_vez((int)V_niv); return; }
        de_hoja = !de_hoja;                              /* a medias entre lo de siempre y lo de la hoja abierta */
        uint32_t *const q = de_hoja && hj ? &k : &i;
        for (uint32_t v = 0; v < N_LENTAS; v++) {
            *q = (*q + 1u) % N_LENTAS;
            const uint32_t h = LENTAS[*q].h;
            if (q == &k ? h & hj : !h) { pregunta(&LENTAS[*q]); break; }
        }
    }
}

/* ---- pasar a lo que se lee ---- */
int32_t R_hz_ancho(void)
{
    const int32_t v = P[P_ANCHO];
    if (P[P_MODO] == 5) return P[P_FIL] == 1 ? 15000 : P[P_FIL] == 2 ? 10000 : 7000;
    if (v < 0) return 0;
    if (P[P_MODO] == 2) return 200 * (v + 1);
    return v < 10 ? 50 * (v + 1) : 600 + 100 * (v - 10);
}
void R_banda_paso(int32_t *lo, int32_t *hi)
{
    const int32_t w = R_hz_ancho();
    if (P[P_MODO] == 1) { *lo = 1500 - w / 2; *hi = 1500 + w / 2; }
    else if (P[P_MODO] == 0) { *lo = -1500 - w / 2; *hi = -1500 + w / 2; }
    else { *lo = -w / 2; *hi = w / 2; }
}
const char *R_modo_de(int32_t m, int32_t datos)
{
    static const char *const M[9] = { "LSB", "USB", "AM", "CW", "RTTY", "FM", "WFM", "CW-R", "RTTY-R" }, *const D[6] = { "LSB-D", "USB-D", "AM-D", "CW", "RTTY", "FM-D" };
    return m < 0 || m > 8 ? "---" : datos > 0 && m < 6 ? D[m] : M[m];
}
const char *R_modo(void) { return R_modo_de(P[P_MODO], P[P_DATA]); }
char *F_num(char *p, int32_t n)
{
    char b[12];
    int k = 0;
    uint32_t u = n < 0 ? (uint32_t)-n : (uint32_t)n;
    if (n < 0) *p++ = '-';
    do { b[k++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (k) *p++ = b[--k];
    *p = 0;
    return p;
}
void F_hz(char *b, uint32_t hz)
{
    b = F_num(b, (int32_t)(hz / 1000000u));
    *b++ = '.';
    for (uint32_t d = 100000u; d; d /= 10u) {
        *b++ = (char)('0' + hz / d % 10u);
        if (d == 1000u) *b++ = '.';
    }
    *b = 0;
}
void F_ancho(char *b, int32_t hz)
{
    if (hz < 1000) { F_num(b, hz); return; }
    b = F_num(b, hz / 1000);
    if (hz % 1000) { *b++ = '.'; *b++ = (char)('0' + hz / 100 % 10); if (hz / 10 % 10) *b++ = (char)('0' + hz / 10 % 10); }
    *b++ = 'k'; *b = 0;
}
int M_s(int32_t v, char *b)                              /* 0000 S0, 0120 S9, 0241 S9+60 */
{
    if (v < 0) v = 0;
    char *p = b;
    if (X_vista & 8192u) strcpy(F_num(b, v <= 120 ? -127 + (v * 54 + 60) / 120 : -73 + ((v > 241 ? 121 : v - 120) * 60 + 60) / 121), " dBm");      /* S9 son -73 dBm en onda corta; sale del medidor S: aproximado */
    else *p++ = 'S';
    if (X_vista & 8192u) {}
    else if (v <= 120) F_num(p, v * 9 / 120);
    else { *p++ = '9'; *p++ = '+'; F_num(p, (v - 120) * 60 / 121); }
    return v > 241 ? 1000 : v * 1000 / 241;
}
static int entre(const int16_t (*t)[2], int n, int v)    /* en una tabla, unido con rectas */
{
    for (int i = 1; i < n; i++) if (v <= t[i][0]) return t[i - 1][1] + (v - t[i - 1][0]) * (t[i][1] - t[i - 1][1]) / (t[i][0] - t[i - 1][0]);
    return t[n - 1][1];
}
/* la aguja de la radio va con la tension, no con los vatios: 0005 es 1 W, 0050 son 10, 0143 son 50 y 0213 son 100 (tabla 0x20199BAE y ajuste de fabrica). Aqui, la raiz de los vatios, por cien */
int M_w(int32_t v)
{
    static const int16_t T[6][2] = { { 0, 0 }, { 5, 100 }, { 50, 316 }, { 143, 707 }, { 213, 1000 }, { 255, 1176 } };
    const int r = v < 0 ? 0 : entre(T, 6, v);
    return (r * r + 5000) / 10000;
}
int M_comp(int32_t v) { static const int16_t T[3][2] = { { 0, 0 }, { 130, 15 }, { 241, 30 } }; return v < 0 ? 0 : entre(T, 3, v); }
int M_vd(int32_t v) { return v <= 0 ? 0 : v < 13 ? (int)v * 100 / 13 : 100 + (int)(v - 13) * 60 / 228; }                         /* 0013 10 V, 0241 16 V */
int M_id(int32_t v) { return v <= 0 ? 0 : v <= 97 ? (int)v * 100 / 97 : v <= 146 ? 100 + (int)(v - 97) * 50 / 49 : 150 + (int)(v - 146) * 100 / 95; }
int M_swr(int32_t v)                                      /* por diez; la tabla de la radio, 0x20199BBA */
{
    static const int16_t T[10][2] = { { 0, 10 }, { 48, 15 }, { 80, 20 }, { 105, 25 }, { 120, 30 }, { 159, 40 }, { 195, 50 }, { 229, 100 }, { 241, 200 }, { 255, 999 } };
    return v < 0 ? 10 : entre(T, 10, v);
}
