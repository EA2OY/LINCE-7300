/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - PANELES: las ventanas pequenas que se abren encima del espectro, y la rejilla de funciones de los estilos Y y X. */
#include <string.h>
#include "panel.h"
volatile uint32_t ventana, V_niv = P_REF, V_pest, V_pag, V_mas;
volatile int32_t V_x = 240;
/* ---- lo que vale cada cosa, en letra ---- */
static const struct { uint8_t p, u; const char *es, *en; } NIV[] = {      /* u: en cuantos pasos se cuenta */
    { P_REF, 0, "NIVEL REF.", "D-LEVEL" }, { P_PWR, 100, "POTENCIA", "RF POWER" }, { P_MIC, 100, "MICRO", "MIC GAIN" }, { P_COMPN, 10, "NIVEL PROC", "PROC LEVEL" }, { P_MONN, 100, "NIVEL MONI", "MONI LEVEL" },
    { P_NBN, 100, "NIVEL NB", "NB LEVEL" }, { P_NRN, 100, "NIVEL DNR", "DNR LEVEL" }, { P_AF, 100, "VOLUMEN", "AF GAIN" }, { P_RF, 100, "GAN. RF", "RF GAIN" }, { P_SQL, 100, "SQUELCH", "SQUELCH" },
    { P_KEY, 42, "VELOC. CW", "CW SPEED" }, { P_PITCH, 120, "TONO CW", "CW PITCH" }, { P_BKD, 110, "RET. BK-IN", "BK-DELAY" }, { P_VOXN, 100, "GAN. VOX", "VOX GAIN" }, { P_AVOX, 100, "ANTI VOX", "ANTI VOX" }, { P_BRILLO, 100, "BRILLO", "DIMMER" } };
#define N_NIV (int)(sizeof NIV / sizeof *NIV)
static int niv_de(int p) { for (int i = 0; i < N_NIV; i++) if (NIV[i].p == p) return i; return 0; }
const char *V_nombre(void) { const int i = niv_de((int)V_niv); return idioma ? NIV[i].en : NIV[i].es; }
int V_sube(int g)                                        /* un paso mas o menos: el valor nuevo, de 0 a 255 */
{
    if (V_niv == P_NRN) { const int n = (P[P_NRN] >> 4) + g; return (n < 0 ? 0 : n > 15 ? 15 : n) * 16 + 8; }      /* la radio lo guarda de 0 a 15 */
    const int u = NIV[niv_de((int)V_niv)].u;
    int v = (P[V_niv] * u + 127) / 255 + g;
    if (v < 0) v = 0;
    if (v > u) v = u;
    return (v * 255 + u / 2) / u;
}
static const char *const PASOS[9] = { "10 Hz", "100 Hz", "1 kHz", "5 kHz", "9 kHz", "10 kHz", "12.5k", "20 kHz", "25 kHz" };
static void un_dec(char *b, int v, const char *u) { b = F_num(b, v / 10); *b++ = '.'; *b++ = (char)('0' + v % 10); strcpy(b, u); }
void V_valor(int p, char *b)
{
    static const char *const AG[4] = { "--", "FAST", "MID", "SLOW" }, *const PR[3] = { "IPO", "AMP1", "AMP2" }, *const BK[3] = { "OFF", "SEMI", "FULL" }, *const VE[3] = { "FAST", "MID", "SLOW" };
    const int32_t v = P[p];
    if (p == P_REF) { const int32_t a = v < 0 ? -v : v; char *q = b; if (v) *q++ = v < 0 ? '-' : '+'; un_dec(q, (int)a / 10, " dB"); return; }
    if (p == P_RITHZ) { char *q = b; if (v > 0) *q++ = '+'; F_num(q, v); return; }
    if (p == P_GAN) { strcpy(b, (X_vista >> 14 & 3u) == 1u ? "x2" : (X_vista >> 14 & 3u) == 2u ? "x4" : "x1"); return; }
    if (p == P_DBM) { strcpy(b, X_vista & 8192u ? "dBm" : "S"); return; }
    if (v < 0) { strcpy(b, "--"); return; }
    switch (p) {
    case P_ATT: strcpy(b, v ? "20 dB" : "OFF"); break;
    case P_PRE: strcpy(b, v < 3 ? PR[v] : "--"); break;
    case P_AGC: strcpy(b, v < 4 ? AG[v] : "--"); break;
    case P_BK: strcpy(b, v < 3 ? BK[v] : "--"); break;
    case P_SVEL: strcpy(b, P[P_HOLD] > 0 ? "STOP" : v < 3 ? VE[v] : "--"); break;
    case P_SFIJO: strcpy(b, v ? T("FIJO", "FIX") : "CENTER"); break;
    case P_ANF: strcpy(b, v ? "AUTO" : P[P_MN] > 0 ? "MAN" : "OFF"); break;
    case P_MODO: strcpy(b, R_modo()); break;
    case P_FIL: b[0] = 'F'; b[1] = 'I'; b[2] = 'L'; b[3] = (char)('0' + v % 10); b[4] = 0; break;
    case P_ANCHO: F_ancho(b, R_hz_ancho()); break;
    case P_PASO: strcpy(b, v < 9 ? PASOS[v] : "--"); break;
    case P_FORMA: strcpy(b, v ? "SOFT" : "SHARP"); break;
    case P_SPAN: F_ancho(b, 2 * v); break;
    case P_KEY: strcpy(F_num(b, 6 + (v * 42 + 127) / 255), T(" ppm", " wpm")); break;
    case P_PITCH: strcpy(F_num(b, 300 + (v * 120 + 127) / 255 * 5), " Hz"); break;
    case P_BKD: un_dec(b, 20 + (v * 110 + 127) / 255, " d"); break;
    case P_NRN: F_num(b, v >> 4); break;
    case P_COMPN: F_num(b, (v * 10 + 127) / 255); break;
    default:
        for (int i = 1; i < N_NIV; i++) if (NIV[i].p == p) { strcpy(F_num(b, (v * 100 + 127) / 255), " %"); return; }
        strcpy(b, v ? "ON" : "OFF");
    }
}

/* ---- las ventanas ---- */
typedef struct { const char *t; int on, a, g; } Op;
#define PON(p, v) A_PON, (p) << 8 | (v)
static int que(Op *o, const char **t, int *nx, int *kw)  /* las teclas de la que esta abierta */
{
    int n = 0;
#define OP(...) o[n++] = (Op){ __VA_ARGS__ }
    *nx = 4; *kw = 56;
    switch (ventana) {
    case V_MED: {
        static const char *const M[6] = { "PO", "COMP", "ALC", "VDD", "ID", "SWR" };
        *t = "METER";
        if (V_equis) { *nx = 4; for (int i = 2; i < 6; i++) OP(M[i], (int)(X_vista >> 5 & 3u) == i - 2, A_MED, i - 2); }
        else { *nx = 3; for (int i = 0; i < 6; i++) OP(M[i], (int)(X_vista >> 8 & 7u) == i, A_MED, i); }
        break;
    }
    case V_SPAN: {
        static const char *const M[8] = { "1000k", "500k", "200k", "100k", "50k", "20k", "10k", "5k" };
        static const int32_t H[8] = { 500000, 250000, 100000, 50000, 25000, 10000, 5000, 2500 };
        *t = "SPAN";
        for (int i = 0; i < 8; i++) OP(M[i], P[P_SPAN] == H[i], A_SPAN, 7 - i);
        break;
    }
    case V_VEL:
        *t = "SPEED";
        OP("SLOW", P[P_SVEL] == 2 && P[P_HOLD] <= 0, PON(P_SVEL, 2)); OP("MID", P[P_SVEL] == 1 && P[P_HOLD] <= 0, PON(P_SVEL, 1)); OP("FAST", P[P_SVEL] == 0 && P[P_HOLD] <= 0, PON(P_SVEL, 0)); OP("STOP", P[P_HOLD] > 0, A_HOLD, 0);
        break;
    case V_ATT: *t = "ATT"; *nx = 2; OP("OFF", P[P_ATT] == 0, PON(P_ATT, 0)); OP("20 dB", P[P_ATT] > 0, PON(P_ATT, 1)); break;
    case V_PRE: *t = "IPO"; *nx = 3; OP("IPO", P[P_PRE] == 0, PON(P_PRE, 0)); OP("AMP1", P[P_PRE] == 1, PON(P_PRE, 1)); OP("AMP2", P[P_PRE] == 2, PON(P_PRE, 2)); break;
    case V_AGC: *t = "AGC"; *nx = 3; OP("FAST", P[P_AGC] == 1, PON(P_AGC, 1)); OP("MID", P[P_AGC] == 2, PON(P_AGC, 2)); OP("SLOW", P[P_AGC] == 3, PON(P_AGC, 3)); break;
    case V_NOTCH: *t = "NOTCH"; *nx = 3; OP("OFF", P[P_ANF] == 0 && P[P_MN] <= 0, PON(P_ANF, 0)); OP("AUTO", P[P_ANF] > 0, PON(P_ANF, 1)); OP("MAN", P[P_MN] > 0 && P[P_ANF] <= 0, PON(P_ANF, 2)); break;
    case V_FIL: *t = T("FILTRO", "FILTER"); *nx = 3; OP("FIL1", P[P_FIL] == 1, A_FIL, 1); OP("FIL2", P[P_FIL] == 2, A_FIL, 2); OP("FIL3", P[P_FIL] == 3, A_FIL, 3); break;
    case V_MODO: {
        static const char *const M[8] = { "LSB", "USB", "CW", "CW-R", "AM", "FM", "RTTY", "RTTY-R" };
        static const uint8_t H[8] = { 0, 1, 3, 7, 2, 5, 4, 8 };
        *t = T("MODO", "MODE");
        for (int i = 0; i < 8; i++) OP(M[i], P[P_MODO] == H[i], A_MODO, H[i]);
        OP("DATA", P[P_DATA] > 0, A_DATA, 0); OP("FIL1", P[P_FIL] == 1, A_FIL, 1); OP("FIL2", P[P_FIL] == 2, A_FIL, 2); OP("FIL3", P[P_FIL] == 3, A_FIL, 3);
        break;
    }
    default: *t = 0; break;
    }
    return n;
}
#define KH 30
void V_caja(const Estilo *e, int *x, int *y, int *w, int *h)
{
    Op o[12];
    const char *t;
    int nx, kw;
    const int n = que(o, &t, &nx, &kw);
    if (ventana == V_DSP) { *w = 236; *h = 112; }
    else if (ventana == V_NIV) { *w = 330; *h = 62; }
    else { *w = nx * kw + 8; *h = 18 + (n + nx - 1) / nx * KH + 4; }
    *x = V_x - *w / 2;
    if (*x > 478 - *w) *x = 478 - *w;
    if (*x < 2) *x = 2;
    *y = e->hoja_y + 1;
}
static void llave(int x, int y, int w, int h, const char *t, int on)
{
    L_redonda(x, y, w, h, on ? 0x585C60 : 0xF0F0F0, on ? 0x383C40 : 0xB0B4B8, 0x202020);
    L_centro(x, w, y + h / 2 - 6, t, 0, on ? 0xF8F8F8 : 0x101010);
}
void V_pinta(const Estilo *e)
{
    Op o[12];
    const char *t;
    char b[24];
    int nx, kw, x, y, w, h;
    const int n = que(o, &t, &nx, &kw);
    V_caja(e, &x, &y, &w, &h);
    if (ventana == V_DSP) {                              /* el filtro: lo que se mueve, en grande, y cuatro pestanas */
        static const char *const N[4] = { "SHIFT", "WIDTH", "NOTCH", "INNER" };
        const uint32_t q = V_pest & 3u;
        const int32_t s = q == 0 ? (P[P_PBT1] + P[P_PBT2]) / 2 - 128 : q == 2 ? P[P_NPOS] - 128 : P[P_PBT1] - 128, m = P[q == 2 ? P_NPOS : P_PBT1];
        L_caja(x, y, w, h, 0x000000);
        L_marco(x, y, w, h, 0xA0A4A8);
        for (int i = 0; i <= 12; i++) L_caja(x + 18 + i * 200 / 12, y + 8, 1, i % 3 ? 4 : 8, 0xC0C0C0);      /* la regla, y donde esta */
        L_caja(x + 18, y + 7, 201, 1, 0xC0C0C0);
        const int c = q == 1 ? (int)(P[P_ANCHO] < 0 ? 0 : P[P_ANCHO] > 40 ? 40 : P[P_ANCHO]) * 200 / 40 : m < 0 ? 100 : 100 + (int)s * 100 / 128;
        for (int i = 0; i < 5; i++) L_caja(x + 18 + c - 4 + i, y + 18 + 4 - i, 9 - 2 * i, 1, 0xF82008);
        if (q == 1) { F_ancho(b, R_hz_ancho()); if (R_hz_ancho() < 1000) strcat(b, " Hz"); }
        else if (m < 0) strcpy(b, "--");
        else { char *p = b; if (s > 0) *p++ = '+'; strcpy(F_num(p, s * 100 / 128), " %"); }
        L_cursiva = 4;
        L_txt(x + 54, y + 41, N[q], 1, 0xF8F8F8);
        L_dcha(x + 180, y + 41, q == 2 && P[P_MN] <= 0 ? "OFF" : b, 1, 0xF8A010);
        L_cursiva = 0;
        llave(x + 5, y + 32, 42, 34, "-", 0); Z_pon(x, y + 24, 50, 50, A_DSPM, -1);
        llave(x + w - 47, y + 32, 42, 34, "+", 0); Z_pon(x + w - 50, y + 24, 50, 50, A_DSPM, 1);
        for (uint32_t i = 0; i < 4; i++) {
            L_caja(x + 2 + 58 * (int)i, y + 82, 57, 28, i == q ? 0xF0F0F0 : 0x303234);
            L_centro(x + 2 + 58 * (int)i, 57, y + 90, N[i], 0, i == q ? 0x101010 : 0xF0F0F0);
            Z_pon(x + 1 + 58 * (int)i, y + 76, 58, 36, A_DSP, (int)i);
        }
        return;
    }
    L_redonda(x, y, w, h, 0x484C50, 0x383C40, 0xB0B4B8);
    L_centro(x, w, y + 3, ventana == V_NIV ? V_nombre() : t, 0, 0xF8F8F8);
    if (ventana == V_NIV) {                              /* lo que en esos equipos mueve el mando */
        const int32_t v = P[V_niv], m = V_niv == P_REF ? (v + 2000) * 206 / 4000 : v < 0 ? 0 : (v > 255 ? 255 : v) * 206 / 255;
        V_valor((int)V_niv, b);
        L_dcha(x + w - 8, y + 3, b, 0, 0xF8A010);
        llave(x + 5, y + 20, 48, 36, "-", 0); Z_pon(x, y + 16, 56, h - 16, A_MAS, -1);
        llave(x + w - 53, y + 20, 48, 36, "+", 0); Z_pon(x + w - 56, y + 16, 56, h - 16, A_MAS, 1);
        L_redonda(x + 58, y + 26, 214, 24, 0x000000, 0x101214, 0x808488);
        if (m > 0) L_deg(x + 62, y + 29, (int)m, 18, 0x7080F0, 0x3848A0);
        if (V_niv != P_REF) Z_pon(x + 57, y + 16, 216, h - 16, A_NIVEL, (int)V_niv << 8);
        return;
    }
    for (int i = 0; i < n; i++) {
        const int kx = x + 4 + kw * (i % nx), ky = y + 18 + KH * (i / nx);
        llave(kx + 1, ky + 1, kw - 2, KH - 2, o[i].t, o[i].on);
        Z_pon(kx, ky, kw, KH, o[i].a, o[i].g);
    }
}
uint32_t V_clave(void)
{
    uint32_t h = K_(K_(K_(K_(K_(11u + ventana, V_x), (int32_t)V_niv), (int32_t)V_pest), (int32_t)X_vista), (int32_t)idioma);
    static const uint8_t K[] = { P_MODO, P_DATA, P_FIL, P_ATT, P_PRE, P_AGC, P_ANF, P_MN, P_SPAN, P_SVEL, P_HOLD, P_ANCHO, P_PBT1, P_PBT2, P_NPOS };
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return K_(h, P[V_niv]);
}

/* ---- la rejilla de funciones: nombre y valor ---- */
typedef struct { const char *es, *en; int16_t p; uint8_t a; int16_t g; } Fun;
#define NV(p, es, en) { es, en, p, A_NIV, p }
static const Fun FUN[] = {
    NV(P_REF, "NIV. REF.", "D-LEVEL"), { "VELOC.", "D-SPEED", P_SVEL, A_VENT, V_VEL }, NV(P_BRILLO, "BRILLO", "DIMMER"), { "BANDA", "BAND", -1, A_HOJA, H_BANDA }, { "MODO", "MODE", P_MODO, A_VENT, V_MODO }, { "TECLEAR", "KEYPAD", -1, A_HOJA, H_TEC },
    { "ATT", "ATT", P_ATT, A_ATT, 0 }, { "IPO", "IPO", P_PRE, A_PRE, 0 }, { "NOTCH", "NOTCH", P_ANF, A_NOTCH, 0 }, { "AGC", "AGC", P_AGC, A_AGC, 0 }, { "NB", "NB", P_NB, A_NB, 0 }, { "DNR", "DNR", P_NR, A_NR, 0 }, { "FILTRO", "FILTER", P_ANCHO, A_VENT, V_DSP },
    { "SPLIT", "SPLIT", P_SPLIT, A_SPLIT, 0 }, { "A/B", "A/B", -1, A_AB, 0 }, { "A=B", "A=B", -1, A_IGUAL, 0 }, { "PROC", "PROC", P_COMP, A_COMP, 0 }, { "VOX", "VOX", P_VOX, A_VOX, 0 }, { "ACOPL.", "TUNER", P_TUNER, A_TUNER, 0 }, { "MONI", "MONI", P_MON, A_MON, 0 },
    NV(P_PWR, "POTENCIA", "RF POWER"), NV(P_MIC, "MICRO", "MIC GAIN"), NV(P_COMPN, "NIV. PROC", "PROC LEV"), NV(P_MONN, "NIV. MONI", "MONI LEV"), NV(P_NBN, "NIV. NB", "NB LEVEL"),
    NV(P_NRN, "NIV. DNR", "DNR LEV"), NV(P_AF, "VOLUMEN", "AF GAIN"), NV(P_RF, "GAN. RF", "RF GAIN"), NV(P_SQL, "SQUELCH", "SQUELCH"), { "RIT", "RIT", P_RIT, A_RIT, 0 }, { "XIT", "XIT", P_DTX, A_DTX, 0 }, { "RIT A 0", "CLEAR", P_RITHZ, A_RIT0, 0 },
    { "BK-IN", "BK-IN", P_BK, A_BK, 0 }, NV(P_KEY, "VEL. CW", "CW SPEED"), NV(P_PITCH, "TONO CW", "CW PITCH"), NV(P_BKD, "RET. BK", "BK-DELAY"), NV(P_VOXN, "GAN. VOX", "VOX GAIN"), NV(P_AVOX, "ANTI VOX", "ANTI VOX"), { "TONO TX", "TX TONE", P_TONO, A_TONO, 0 },
    { "TSQL", "TSQL", P_TSQL, A_TSQL, 0 }, { "IP+", "IP+", P_IPP, A_IPP, 0 }, { "FORMA", "FIL SHAPE", P_FORMA, A_FORMA, 0 }, { "TWIN PK", "TWIN PK", P_PICO, A_PICO, 0 }, { "PASO", "STEP", P_PASO, A_PASO, 0 }, { "BLOQUEO", "LOCK", P_LOCK, A_LOCK, 0 },
    { "BARRIDO", "SCAN", -1, A_HOJA, H_SCAN }, { "MEMORIAS", "MEM LIST", -1, A_HOJA, H_MEM }, { "DECIR", "SPEAK", -1, A_HABLA, 0 },
    { "RECEP.", "RECEIVE", -1, A_HOJA, H_RX }, { "TRANSM.", "TRANSMIT", -1, A_HOJA, H_TX }, { "CW", "CW", -1, A_HOJA, H_CW }, { "FM", "FM", -1, A_HOJA, H_FM }, { "SPL/RIT", "SPL/RIT", -1, A_HOJA, H_SPLIT }, { "ESPECTRO", "SCOPE", -1, A_HOJA, H_ONDA },
    { "MEDIDOR.", "METERS", -1, A_HOJA, H_MED }, { "ECUALIZ.", "EQUALIZ.", -1, A_HOJA, H_EQ }, { "VOZ TX", "TX AUDIO", -1, A_HOJA, H_AUD }, { "SEÑALES", "SIGNALS", P_GAN, A_VISTA, 16384 }, { "MEDID. S", "S METER", P_DBM, A_VISTA, 8192 }, { "NIVELES", "LEVELS", -1, A_HOJA, H_NIVEL }, { "VISTA", "DISP", -1, A_DISP, 0 }, { "AJUSTES", "SETTINGS", -1, A_HOJA, H_AJU },
    { "VER RADIO", "SEE RADIO", -1, A_RADIO, 0 }, { "AYUDA", "HELP", -1, A_AYUDA, 0 }, { "CERRAR", "CLOSE", -1, A_CIERRA, 0 } };
#define N_FUN (int)(sizeof FUN / sizeof *FUN)
void V_funciones(const Estilo *e)
{
    const int nx = 7, y0 = e->hoja_y, y1 = V_equis ? 244 : 272, n = nx * 4 - 3, pags = (N_FUN + n - 1) / n;
    const int pag = (int)(V_pag % (uint32_t)pags);
    char b[24];
    L_caja(0, y0, 480, 272 - y0, 0x000000);
    for (int i = 0; i < nx * 4; i++) {
        const int x = 480 * (i % nx) / nx, w = 480 * (i % nx + 1) / nx - x, y = y0 + 1 + (y1 - y0 - 1) * (i / nx) / 4, h = y0 + 1 + (y1 - y0 - 1) * (i / nx + 1) / 4 - y, k = pag * n + i - 1;
        const char *t, *v = 0;
        int a = A_PAGF, g = 1, on = 0;
        if (!i) { char *p = b; strcpy(p, T("PAG. ", "PAGE ")); p = F_num(p + 5, pag + 1); *p++ = '/'; F_num(p, pags); t = b; }
        else if (i == nx * 4 - 2) { t = T("VOLVER", "BACK"); a = A_HOJA; g = H_NO; }
        else if (i == nx * 4 - 1) t = T("SIGUE", "FWD");
        else if (k >= N_FUN) { L_caja(x + 1, y + 1, w - 2, h - 2, 0x101112); continue; }
        else {
            const Fun *f = &FUN[k];
            t = idioma ? f->en : f->es; a = f->a; g = f->g;
            if (f->p >= 0) { V_valor(f->p, b); v = b; }
            on = f->a == A_NIV ? (uint32_t)f->p == V_niv : f->p >= 0 && f->a != A_VENT && f->a != A_RIT0 && f->p != P_AGC && f->p != P_PASO && f->p != P_FORMA && P[f->p] > 0;
            if (f->p == P_ANF && P[P_MN] > 0) on = 1;
        }
        if (!i) L_deg(x + 1, y + 1, w - 2, h - 2, 0xF0F0F0, 0xB0B4B8); else L_deg(x + 1, y + 1, w - 2, h - 2, e->tecla_a, e->tecla_b);
        if (on) L_marco(x + 1, y + 1, w - 2, h - 2, e->vivo);
        if (v) { L_centro(x, w, y + h / 2 - 12, t, 0, 0xF8F8F8); L_centro(x, w, y + h / 2, v, 0, on ? 0xF8A010 : 0xB0B4B8); }
        else L_centro(x, w, y + h / 2 - 6, t, 0, i ? 0xF8F8F8 : 0x101010);
        Z_pon(x, y, w, h, a, g);
    }
    if (V_equis) e->z[e->nz - 1].pinta();                /* en ese estilo, las teclas de abajo siguen a la vista */
}
