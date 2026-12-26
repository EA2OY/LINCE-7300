/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - PANELES, estilo K: medidor de aguja con luz, dos VFO, curva y cascada, y teclas a la derecha y abajo. Dibujo propio, al estilo de los Kenwood grandes. */
#include <string.h>
#include "panel.h"
#define FONDO  0x040506
#define BLANCO 0xF8F8F8
#define GRIS   0x888C90
#define APAGA  0x505458
#define ROJO   0xF03020
#define VERDE  0x30B848
#define CELES  0x40C0F8
#define TINTA  0x201810
#define DX 415                                           /* donde empiezan las teclas de la derecha */
#define OY (108 - DY)
#define DY ((X_vista & 2048u) ? 36 : 0)                  /* EXTEND: sin el medidor grande, y el espectro mas alto */
static void caja(int x, int y, int w, const char *t, uint32_t f, uint32_t b, uint32_t c) { L_redonda(x, y, w, 13, f, f, b); L_centro(x, w, y + 1, t, 0, c); }

static void medidor(void)
{
    static const Arco S = { "S", 1, 12, 143, 18 }, W = { "PO", 1, 22, 132, 30 }, R = { "SWR", 3, 34, 114, 42 };
    static const char *const E[8] = { "1", "3", "5", "7", "9", "+20", "40", "60" }, *const EW[5] = { 0, "25", "50", "75", "100" }, *const ER[5] = { 0, "2", "3", "4", "5" };
    static const int16_t V[8] = { 55, 166, 277, 387, 498, 665, 832, 960 };
    const uint32_t rj = 0xC81810;
    const int al = P[P_TX] > 0 && P[P_ALC] > 0 ? P[P_ALC] > 200 ? 200 : (int)P[P_ALC] : 0;
    L_caja(0, 0, 156, 64, FONDO);
    L_redonda(1, 1, 153, 62, 0xFFF8E0, 0xF0D8A0, 0x806840);
    Pz_arco(4, &S, 0, 498, 18, TINTA); Pz_arco(4, &S, 498, 1000, 22, rj);
    for (int i = 0; i < 8; i++) Pz_raya(4, &S, V[i], 3, E[i], i > 4 ? rj : TINTA);
    for (int i = 0; i < 5; i++) Pz_raya(4, &S, 110 * i + 1, 2, 0, TINTA);
    Pz_arco(4, &W, 0, 1000, 16, TINTA);
    for (int i = 0; i < 5; i++) Pz_raya(4, &W, i * 834 / 4, 2, EW[i], TINTA);
    Pz_arco(4, &R, 0, 1000, 14, TINTA);
    for (int i = 0; i < 5; i++) Pz_raya(4, &R, i * 200, 2, ER[i], TINTA);
    Pz_nombre(4, &S, TINTA); Pz_nombre(4, &W, TINTA); Pz_nombre(4, &R, TINTA);
    L_txt(30, 50, "ALC", 0, rj); L_caja(56, 54, 60, 4, 0xD8B888); L_caja(56, 54, al * 60 / 200, 4, rj);
    Pz_aguja(4, &S, &R, Pz_cae(0, Pz_uno()), 26);
    Z_pon(0, 0, 156, 64, A_HOJA, H_MED);
}
static uint32_t k_medidor(void) { return K_(K_(K_(1, P[P_TX] > 0), P[P_TX] > 0 ? P[P_ALC] : 0), Pz_uno() != Pz_va(0) ? (int32_t)R_ms : Pz_uno()); }

/* a la derecha del medidor: hora, potencia, RIT y la barra de la senal */
static void dos(char *b, uint32_t v) { b[0] = (char)('0' + v / 10u % 10u); b[1] = (char)('0' + v % 10u); }
static void datos(void)
{
    static const char *const E[8] = { "1", "3", "5", "7", "9", "+20", "40", "60" };
    static const int16_t V[8] = { 55, 166, 277, 387, 498, 665, 832, 960 };
    char b[20];
    L_caja(156, 0, DX - 156, 64, FONDO);
    dos(b, R_hora.day); b[2] = '/'; dos(b + 3, R_hora.month); b[5] = '/'; dos(b + 6, R_hora.year % 100u); b[8] = 0; L_txt(162, 3, b, 0, CELES);
    dos(b, R_hora.hour); b[2] = ':'; dos(b + 3, R_hora.min); b[5] = 0; L_txt(226, 3, b, 0, CELES);
    /* el RIT, en kHz */
    const int32_t r = P[P_RITHZ], a = r < 0 ? -r : r;
    const int on = P[P_RIT] > 0;
    b[0] = r < 0 && on ? '-' : ' '; b[1] = (char)('0' + (on ? a / 1000 % 10 : 0)); b[2] = '.'; b[3] = (char)('0' + (on ? a / 100 % 10 : 0)); dos(b + 4, on ? (uint32_t)(a % 100) : 0u); b[6] = 0;
    L_txt(160, 24, "RIT", 0, on ? BLANCO : APAGA);
    L_dcha(258, 21, b[0] == ' ' ? b + 1 : b, 2, on ? BLANCO : APAGA);
    Z_pon(156, 0, 102, 42, A_HOJA, H_SPLIT);
    /* la senal, en barra */
    const int tx = P[P_TX] > 0, v = Pz_cae(2, tx ? 0 : Pz_uno());
    L_txt(262, 8, "S", 0, BLANCO);
    L_caja(272, 17, 68, 1, BLANCO); L_caja(340, 17, 70, 1, ROJO);
    for (int i = 0; i < 8; i++) { const int x = 272 + 138 * V[i] / 1000; L_caja(x, 18, 1, 3, i > 4 ? ROJO : BLANCO); L_centro(x - 14, 28, 5, E[i], 0, i > 4 ? ROJO : BLANCO); }
    for (int i = 0; i < 46; i++) L_caja(272 + 3 * i, 23, 2, 8, i * 1000 < v * 46 ? CELES : 0x102028);
    M_s(P[P_S], b); L_dcha(410, 33, tx ? "TX" : b, 0, tx ? ROJO : GRIS);
    Z_pon(258, 0, DX - 258, 42, A_HOJA, H_MED);
    caja(160, 48, 32, "VOX", FONDO, GRIS, BLANCO); L_txt(196, 49, P[P_VOX] > 0 ? "ON" : "OFF", 0, P[P_VOX] > 0 ? VERDE : GRIS);
    caja(226, 48, 38, "PROC", FONDO, GRIS, BLANCO); L_txt(268, 49, P[P_COMP] > 0 ? "ON" : "OFF", 0, P[P_COMP] > 0 ? VERDE : GRIS);
    Z_pon(156, 44, 134, 20, A_HOJA, H_TX);
    if (P[P_VD] >= 0) { Pz_dec1(b, M_vd(P[P_VD]), " V"); L_txt(300, 49, b, 0, GRIS); }
    if (P[P_OVF] > 0) L_dcha(410, 49, "OVF", 0, ROJO); else if (P[P_LOCK] > 0) L_dcha(410, 49, "LOCK", 0, 0xF8B020);
}
static uint32_t k_datos(void)
{
    static const uint8_t K[] = { P_RIT, P_RITHZ, P_VOX, P_COMP, P_OVF, P_LOCK, P_TX, P_S };
    uint32_t h = K_(K_(2, R_hora.hour * 60 + R_hora.min), M_vd(P[P_VD]));
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return K_(h, (P[P_TX] > 0 ? 0 : Pz_uno()) != Pz_va(2) ? (int32_t)R_ms : 0);
}

static void vfo(void)
{
    static const char *const AG[4] = { "AGC", "AGC-F", "AGC-M", "AGC-S" };
    const int o = -DY;
    char b[24];
    const int tx = P[P_TX] > 0, sp = P[P_SPLIT] > 0;
    const int32_t ag = P[P_AGC];
    L_caja(0, o + 64, DX, 44, FONDO);
    L_txt(3, o + 66, R_modo(), 0, BLANCO); Z_pon(0, o + 64, 46, 44, A_HOJA, H_MODO);
    caja(2, o + 79, 32, "RX", tx ? FONDO : VERDE, tx ? 0x204028 : VERDE, tx ? 0x305838 : 0x001000);
    caja(2, o + 93, 32, "TX", tx && !sp ? ROJO : FONDO, sp ? 0x402018 : 0xB02018, tx && !sp ? BLANCO : sp ? 0x502820 : 0xD03020);
    L_txt(57, o + 66, "VFO A", 0, BLANCO);
    F_ancho(b + 6, R_hz_ancho()); memcpy(b, "FIL", 3); b[3] = (char)(P[P_FIL] > 0 ? '0' + P[P_FIL] : '-'); b[4] = b[5] = ' ';
    const int uno = UNO, fx = uno ? 40 : 102, fy = uno ? o + 80 : o + 66, ax = uno ? 40 : 176, ay = uno ? o + 94 : o + 66;      /* con un solo VFO, lo pequeno a la izquierda y la frecuencia mas grande */
    L_txt(fx, fy, b, 0, 0xC0C8D0); Z_pon(fx - 4, fy - 2, 74, 15, A_FIL, 0);
    L_redonda(ax, ay - 1, 16, 13, VERDE, 0x187028, VERDE); L_centro(ax, 16, ay, "A", 0, 0x001000);
    L_txt(ax + 21, ay, AG[ag > 0 && ag < 4 ? ag : 0], 0, BLANCO);
    if (uno) {
        L_txt(108, o + 66, "A/B", 0, GRIS); Z_pon(98, o + 64, 42, 15, A_AB, 0);
        Dib_cifras(144, o + 65, R_hz, 3, BLANCO, 0x808488);
        return;
    }
    Dib_cifras(42, o + 78, R_hz, 4, BLANCO, 0x808488);
    L_caja(256, o + 68, 1, 36, 0x282C30);
    L_txt(262, o + 66, "VFO B", 0, sp ? BLANCO : GRIS);
    L_dcha(410, o + 66, "A/B", 0, APAGA);
    if (sp) caja(306, o + 65, 40, "SPLIT", ROJO, ROJO, BLANCO);
    if (P[P_HZB] > 0) { F_hz(b, (uint32_t)P[P_HZB]); L_dcha(411, o + 85, b, 2, sp ? BLANCO : 0x90969C); }
    Z_pon(256, o + 64, DX - 256, 44, A_AB, 0);
}
static uint32_t k_vfo(void)
{
    static const uint8_t K[] = { P_MODO, P_DATA, P_FIL, P_ANCHO, P_HZB, P_SPLIT, P_TX, P_AGC };
    uint32_t h = K_(3 + (X_vista & 128u), (int32_t)R_hz);
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- la curva sobre su cuadricula y, si se quiere, la cascada ---- */
#define GX 3
#define GW 408
#define GY (OY + 25)
#define FIN 223                                          /* la fila de despues */
static uint32_t vista, limpia = 1;
static void etiqueta(int x, int w, const char *t) { L_caja(x, OY, w, 12, 0xE0E0E0); L_centro(x, w, OY + 1, t, 0, 0x101010); }
static void onda(void)
{
    const int cas = !(X_vista & 1u), cy = cas ? GY + (FIN - GY) * 41 / 90 : FIN;
    char s[20];
    static int era;
    if (cy != era) { era = cy; limpia = 1; }             /* con cascada o sin ella, o mas alto: lo de antes no vale */
    if (limpia || lz[FIN * LW + 1] != C(0x606468)) {
        L_caja(0, OY, DX, 236 - OY, FONDO);
        L_marco(0, OY + 12, DX - 1, 224 - OY, 0x384048);
        L_caja(1, FIN, DX - 3, 1, 0x606468);
        if (cas) L_caja(GX, cy, GW, FIN - cy, 0x102080);
        limpia = 0;
    }
    L_deg(0, OY, DX - 1, 12, 0x707478, 0x202428);
    etiqueta(4, 40, "MAIN");
    etiqueta(50, 60, P[P_SFIJO] > 0 ? "FIXED" : "CENTER");
    L_txt(130, OY + 1, "Bandscope", 0, 0xF8F060);
    if (R_hay_onda) { strcpy(s, "SPAN "); F_num(s + 5, (R_onda.high - R_onda.low) / 1000); strcat(s, "kHz"); L_txt(222, OY + 1, s, 0, BLANCO); }
    etiqueta(340, 70, P[P_ATT] > 0 ? "ATT: 20dB" : "ATT: OFF");
    if (!R_hay_onda) {
        L_caja(GX, OY + 14, GW, FIN - OY - 14, 0x080C14);
        L_centro(GX, GW, OY + 46, T("SIN DATOS DE ESPECTRO", "NO SCOPE DATA"), 1, GRIS);
        L_centro(GX, GW, OY + 68, T("Toca aqui para encenderlo", "Touch here to turn it on"), 0, 0xF8F060);
        L_caja(1, FIN + 1, DX - 3, 11, FONDO);
        Z_pon(0, OY, DX, 236 - OY, A_SCOPE, 0);
        limpia = 1;
        return;
    }
    const int32_t w = R_onda.high - R_onda.low;
    int32_t lo, hi;
    R_banda_paso(&lo, &hi);
    L_caja(1, OY + 13, DX - 3, GY - OY - 13, FONDO);
    F_hz(s, (uint32_t)R_onda.low); L_txt(GX + 1, OY + 13, s, 0, BLANCO);
    F_hz(s, (uint32_t)R_onda.high); L_dcha(GX + GW - 1, OY + 13, s, 0, BLANCO);
    L_deg(GX, GY, GW, cy - GY, 0x101018, 0x080810);
    for (int i = 0; i <= 10; i++) L_caja(GX + (GW - 1) * i / 10, GY, 1, cy - GY, 0x484C50);
    for (int y = GY; y < cy; y += cas ? 10 : 15) L_caja(GX, y, GW, 1, 0x484C50);
    int xa = 0, xb = 0, xd = -1;
    if (w > 0) {
        xa = (int)((int64_t)((int32_t)R_hz + lo - R_onda.low) * (GW - 1) / w); xb = (int)((int64_t)((int32_t)R_hz + hi - R_onda.low) * (GW - 1) / w);
        xd = (int)((int64_t)((int32_t)R_hz - R_onda.low) * (GW - 1) / w);
    }
    int ya = 0;
    const uint8_t tr = C(0xE8E8F8), az = C(0x3038A0), ac = C(0x5868E0);
    for (int i = 0; i < GW; i++) {
        const int a = i * 475 / GW, b = a < 474 ? a + 1 : a, n = R_onda.level[a] > R_onda.level[b] ? R_onda.level[a] : R_onda.level[b];
        const int y = cy - 1 - (n > 160 ? 160 : n) * (cy - GY - 3) / 160, y0 = i && ya < y ? ya : y, y1 = i && ya > y ? ya : y;
        for (int q = y1 + 1; q < cy; q++) lz[q * LW + GX + i] = i >= xa && i <= xb ? ac : az;
        for (int q = y0; q <= y1; q++) lz[q * LW + GX + i] = tr;
        ya = y;
    }
    if (xd >= 0 && xd < GW) {
        L_caja(GX + xd, GY, 1, cy - GY, 0xF06050);
        for (int i = 0; i < 6; i++) L_caja(GX + xd - 5 + i, GY - 6 + i, 11 - 2 * i, 1, ROJO);
    }
    if (cas && R_onda.seq != vista) {                    /* la cascada baja una linea */
        static const uint32_t c[5] = { 0x1828B8, 0x2888D8, 0x60E0D8, 0xE8E850, 0xF03818 };
        for (int y = FIN - 1; y > cy; y--) memcpy(lz + y * LW + GX, lz + (y - 1) * LW + GX, GW);
        for (int i = 0; i < GW; i++) { const int v = R_onda.level[i * 475 / GW], k = v >= 160 ? 19 : v * 20 / 160; lz[cy * LW + GX + i] = C(L_mezcla(c[k * 4 / 20], c[k * 4 / 20 + 1], k * 4 % 20 * 16 / 20) & 0xF8F8F8u); }
    }
    vista = R_onda.seq;
    L_caja(1, FIN + 1, DX - 3, 11, FONDO);
    for (int i = 0; i <= 4; i++) {                       /* a cada lado del centro, en kHz */
        const int32_t f = w / 4 * (i - 2), a = f < 0 ? -f : f;
        char *p = s;
        if (f) *p++ = f < 0 ? '-' : '+';
        F_num(p, a / 1000);
        if (a % 1000) { const uint32_t n = (uint32_t)strlen(s); s[n] = '.'; s[n + 1u] = (char)('0' + a / 100 % 10); s[n + 2u] = 0; }
        if (i == 0) L_txt(GX, FIN + 1, s, 0, 0xC8CCD0); else if (i == 4) L_dcha(GX + GW, FIN + 1, s, 0, 0xC8CCD0); else L_centro(GX + GW * i / 4 - 30, 60, FIN + 1, s, 0, 0xC8CCD0);
    }
    Z_pon(GX, OY + 12, GW, 224 - OY, A_ONDA, 0);
    Z_pon(0, OY, DX, 13, A_HOJA, H_ONDA2);
}
static uint32_t k_onda(void) { return K_(K_(K_(K_(K_(K_(5, (int32_t)R_onda.seq), (int32_t)R_hay_onda), (int32_t)R_hz), R_onda.low), P[P_ANCHO] + 100 * P[P_MODO] + (int32_t)idioma), ((int32_t)X_vista & 1) + 2 * P[P_SFIJO] + 8 * P[P_ATT]); }

/* ---- las teclas de la derecha: lo que son y como estan ---- */
static void lado(int de, int hasta, int y0, int alto)
{
    static const char *const AG[4] = { "--", "FAST", "MID", "SLOW" }, *const PR[3] = { "OFF", "PRE 1", "PRE 2" };
    const int32_t pre = P[P_PRE], agc = P[P_AGC];
    char w[12];
    if (P[P_PWR] < 0) strcpy(w, "--"); else strcpy(F_num(w, (P[P_PWR] * 100 + 127) / 255), " %");
    const struct { const char *t, *v; int a, g; } M[7] = { { "ATT", P[P_ATT] > 0 ? "20 dB" : "OFF", A_ATT, 0 }, { "P.AMP", pre < 0 || pre > 2 ? "--" : PR[pre], A_PRE, 0 }, { "AGC", agc < 1 || agc > 3 ? "--" : AG[agc], A_AGC, 0 },
        { "NB", P[P_NB] > 0 ? "ON" : "OFF", A_NB, 0 }, { "NR", P[P_NR] > 0 ? "ON" : "OFF", A_NR, 0 }, { "NOTCH", P[P_ANF] > 0 ? "AUTO" : P[P_MN] > 0 ? "MANUAL" : "OFF", A_NOTCH, 0 }, { "MAX-Po", w, A_NIV, P_PWR } };
    L_caja(DX, y0, 480 - DX, alto, FONDO);
    for (int i = de; i < hasta; i++) {
        const int h = alto / (hasta - de), y = y0 + h * (i - de);
        L_deg(DX + 3, y + 1, 61, h - 4, 0x303236, 0x202226);
        L_caja(DX + 3, y + h - 3, 61, 1, 0x909498);
        L_txt(DX + 9, y + h / 2 - 13, M[i].t, 0, BLANCO);
        L_txt(DX + 9, y + h / 2 - 1, M[i].v, 0, strcmp(M[i].v, "OFF") ? BLANCO : 0xA0A4A8);
        Z_pon(DX, y, 480 - DX, h, M[i].a, M[i].g);
    }
}
static void lado1(void) { lado(0, 3, 0, 108); }
static void lado2(void) { lado(3, 7, 108, 128); }
static uint32_t k_lado1(void) { return K_(K_(K_(6, P[P_ATT]), P[P_PRE]), P[P_AGC]); }
static uint32_t k_lado2(void) { return K_(K_(K_(K_(K_(7, P[P_NB]), P[P_NR]), P[P_ANF]), P[P_MN]), P[P_PWR]); }

/* abajo: con MORE, otras siete */
static void teclas(void)
{
    const char *const N[2][7] = { { "MORE", "CTR/FIX", "SPAN", "REF.LEV", T("PAUSA", "PAUSE"), T("CASCADA", "WATERF."), "MENU" }, { "MORE", T("BANDA", "BAND"), T("MODO", "MODE"), "SPLIT", "SCAN", "M.LIST", "EXTEND" } };
    static const uint8_t A[2][7] = { { A_MORE, A_SFIJO, A_VENT, A_NIV, A_HOLD, A_VISTA, A_HOJA }, { A_MORE, A_HOJA, A_HOJA, A_SPLIT, A_HOJA, A_HOJA, A_VISTA } };
    static const int16_t G[2][7] = { { 0, 0, V_SPAN, P_REF, 0, 1, H_MENU }, { 0, H_BANDA, H_MODO, 0, H_SCAN, H_MEM, 2048 } };
    const uint32_t m = V_mas & 1u;
    const int on[2][7] = { { 0, 0, 0, 0, P[P_HOLD] > 0, !(X_vista & 1u), 0 }, { 1, 0, 0, P[P_SPLIT] > 0, R_barre != 0, 0, (X_vista & 2048u) != 0 } };
    L_caja(0, 236, 480, 36, FONDO);
    for (int i = 0; i < 7; i++) {
        const int x = 480 * i / 7, w = 480 * (i + 1) / 7 - x;
        L_deg(x + 2, 239, w - 4, 28, 0x383A3E, 0x202226);
        L_caja(x + 2, 267, w - 4, 2, on[m][i] ? VERDE : 0x909498);
        L_centro(x, w, 247, N[m][i], 0, BLANCO);
        Z_pon(x, 236, w, 36, A[m][i], G[m][i]);
    }
}
static uint32_t k_teclas(void) { return K_(K_(K_(K_(K_(8 + idioma, P[P_SPLIT] > 0), (int32_t)X_vista & 2049), (int32_t)V_mas & 1), P[P_HOLD] > 0), R_barre != 0); }

/* con EXTEND, arriba solo una linea: la hora, la barra de la senal y los avisos */
static void linea(void)
{
    static const char *const E[8] = { "1", "3", "5", "7", "9", "+20", "40", "60" };
    static const int16_t V[8] = { 55, 166, 277, 387, 498, 665, 832, 960 };
    const int tx = P[P_TX] > 0, v = Pz_cae(2, Pz_uno());
    char b[20];
    L_caja(0, 0, DX, 28, FONDO);
    dos(b, R_hora.hour); b[2] = ':'; dos(b + 3, R_hora.min); b[5] = 0; L_txt(4, 2, b, 0, CELES);
    if (P[P_RIT] > 0) { strcpy(b, "RIT "); F_num(b + 4, P[P_RITHZ]); L_txt(4, 14, b, 0, BLANCO); }
    L_txt(72, 14, tx ? "PO" : "S", 0, BLANCO);
    for (int i = 0; i < 8; i++) if (!tx) L_centro(90 + 260 * V[i] / 1000 - 14, 28, 2, E[i], 0, i > 4 ? ROJO : BLANCO);
    for (int i = 0; i < 65; i++) L_caja(90 + 4 * i, 16, 3, 9, i * 1000 < v * 65 ? tx ? ROJO : CELES : 0x102028);
    if (tx) strcpy(F_num(b, M_w(P[P_PO])), " W"); else M_s(P[P_S], b);
    L_dcha(410, 14, b, 0, tx ? ROJO : BLANCO);
    if (P[P_OVF] > 0) L_dcha(410, 2, "OVF", 0, ROJO); else if (P[P_LOCK] > 0) L_dcha(410, 2, "LOCK", 0, 0xF8B020);
    Z_pon(0, 0, 66, 28, A_HOJA, H_SPLIT); Z_pon(66, 0, DX - 66, 28, A_HOJA, H_MED);
}
static uint32_t k_linea(void)
{
    static const uint8_t K[] = { P_RIT, P_RITHZ, P_OVF, P_LOCK, P_TX, P_S, P_PO };
    uint32_t h = K_(9, R_hora.hour * 60 + R_hora.min);
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return K_(h, Pz_uno() != Pz_va(2) ? (int32_t)R_ms : 0);
}
static const Zona_p Z[] = { { 0, 0, 156, 64, medidor, k_medidor, 40 }, { 156, 0, DX - 156, 64, datos, k_datos, 60 }, { 0, 64, DX, 44, vfo, k_vfo, 0 }, { DX, 0, 480 - DX, 108, lado1, k_lado1, 0 },
    { 0, 108, DX, 128, onda, k_onda, 60 }, { DX, 108, 480 - DX, 128, lado2, k_lado2, 0 }, { 0, 236, 480, 36, teclas, k_teclas, 0 } };
static const Zona_p ZG[] = { { 0, 0, DX, 28, linea, k_linea, 40 }, { 0, 28, DX, 44, vfo, k_vfo, 0 }, { DX, 0, 480 - DX, 108, lado1, k_lado1, 0 },
    { 0, 72, DX, 164, onda, k_onda, 60 }, { DX, 108, 480 - DX, 128, lado2, k_lado2, 0 }, { 0, 236, 480, 36, teclas, k_teclas, 0 } };
const Estilo ESTILO_K = { "K", Z, 7, 108, FONDO, BLANCO, 0x50D068, 0x383A3E, 0x202226, 0x808488 };
const Estilo ESTILO_KG = { "K", ZG, 6, 108, FONDO, BLANCO, 0x50D068, 0x383A3E, 0x202226, 0x808488 };
