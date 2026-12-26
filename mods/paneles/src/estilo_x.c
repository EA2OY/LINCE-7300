/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - PANELES, estilo X: dos medidores con escalas en arco, el filtro con el sonido dentro, relieve o cascada, y el sonido como onda y como espectro.
 * Dibujo propio, al estilo de los Yaesu grandes. */
#include <string.h>
#include "panel.h"
#define FONDO  0x000000
#define LILA   0x6868F8
#define BLANCO 0xF8F8F8
#define GRIS   0x808080
#define BARRA  0x303030
#define ROJO   0xF82008
#define DY ((X_vista & 2048u) ? 26 : 0)                  /* lo que suben las frecuencias con EXPAND: de los medidores queda solo la escala de arriba */
/* ---- los medidores ---- */
static void cabeza(int x, int w, const char *t, const char *v)
{
    L_caja(x, 0, w, 12, BARRA);
    L_txt(x + 4, 1, t, 0, LILA);
    if (v) L_dcha(x + w - 4, 1, v, 0, BLANCO);
}
static void medidor1(void)
{
    static const Arco S = { "S", 1, 12, 152, 27 }, W = { "PO", 4, 26, 140, 41 }, K = { "COMP", 1, 38, 126, 55 };
    static const char *const E[8] = { "1", "3", "5", "7", "9", "+20", "40", "60" }, *const EW[5] = { 0, "25", "50", "75", "100" }, *const EK[4] = { 0, "10", "20", "30" };
    static const int16_t V[8] = { 55, 166, 277, 387, 498, 665, 832, 990 };
    char b[16];
    const int tx = P[P_TX] > 0, v = Pz_cae(0, Pz_uno());
    L_caja(0, 0, 162, 61, FONDO);
    if (tx) strcpy(F_num(b, M_w(P[P_PO])), " W"); else M_s(P[P_S], b);
    cabeza(1, 158, tx ? T("MEDIDOR PO", "PO METER") : T("MEDIDOR S", "S METER"), b);
    const uint32_t cs = tx ? 0x686868 : BLANCO, cl = tx ? 0x383890 : LILA, cw = tx ? BLANCO : 0x686868;
    if (DY) {                                            /* EXPAND: una sola escala, la que toca */
        static const Arco P1 = { "PO", 1, 20, 148, 27 };
        const Arco *const a = tx ? &P1 : &S;
        Pz_arco(0, a, 0, tx ? 1000 : 498, 24, BLANCO);
        if (!tx) Pz_arco(0, a, 498, 1000, 26, LILA);
        for (int i = 0; i < (tx ? 5 : 8); i++) Pz_raya(0, a, tx ? i * 834 / 4 : V[i], 3, tx ? EW[i] : E[i], !tx && i > 4 ? LILA : BLANCO);
        Pz_nombre(0, a, BLANCO);
        Pz_aguja(0, a, a, v, 24);
        Z_pon(0, 0, 162, 34, A_HOJA, H_MED);
        return;
    }
    Pz_arco(0, &S, 0, 498, 20, cs); Pz_arco(0, &S, 498, 1000, 26, cl);
    for (int i = 0; i < 8; i++) Pz_raya(0, &S, V[i], 3, E[i], i > 4 ? cl : cs);
    for (int i = 0; i < 5; i++) Pz_raya(0, &S, 110 * i + 1, 2, 0, cs);
    Pz_arco(0, &W, 0, 1000, 16, cw);
    for (int i = 0; i < 5; i++) Pz_raya(0, &W, i * 834 / 4, 2, EW[i], cw);
    Pz_raya(0, &W, 1000, 2, 0, cw);
    Pz_arco(0, &K, 0, 1000, 14, 0x686868);
    for (int i = 0; i < 4; i++) Pz_raya(0, &K, i * 333, 2, EK[i], 0x686868);
    Pz_nombre(0, &S, cs); Pz_nombre(0, &W, cw); Pz_nombre(0, &K, 0x686868);
    Pz_aguja(0, &S, &K, v, 24);
    Z_pon(0, 0, 162, 60, A_HOJA, H_MED);
}
static uint32_t k_medidor1(void) { return K_(K_(K_(1 + idioma, P[P_TX] > 0), Pz_uno()), Pz_uno() != Pz_va(0) ? (int32_t)R_ms : 0); }
static void medidor2(void)
{
    static const Arco M[4] = { { "ALC", 1, 28, 152, 18 }, { "VD", 7, 28, 142, 31 }, { "ID", 20, 36, 130, 43 }, { "SWR", 13, 46, 120, 55 } };
    static const char *const EV[4] = { 0, "12", "14", "16" }, *const EI[6] = { 0, "5", "10", "15", "20", "25" }, *const ES[5] = { 0, "2", "3", "4", "5" };
    static const char *const N[4] = { "ALC", "VDD", "ID", "SWR" };
    const uint32_t q = X_vista >> 5 & 3u;
    char b[16], t[20];
    const int v = Pz_cae(1, Pz_dos(b));
    L_caja(162, 0, 160, 61, FONDO);
    if (idioma) strcat(strcpy(t, N[q]), " METER"); else strcat(strcpy(t, "MEDIDOR "), N[q]);
    cabeza(163, 156, t, b);
    if (DY) {
        static const char *const EA[3] = { 0, "50", "100" };
        const Arco a = { N[q], 1, 34, 148, 27 };
        const int n = q == 0 ? 3 : q == 1 ? 4 : q == 2 ? 6 : 5, p = q == 0 ? 300 : q == 1 ? 333 : 200;
        Pz_arco(162, &a, 0, q ? 1000 : 600, 24, BLANCO);
        if (!q) Pz_arco(162, &a, 600, 1000, 26, LILA);
        for (int k = 0; k < n; k++) Pz_raya(162, &a, k * p, 3, q == 0 ? EA[k] : q == 1 ? EV[k] : q == 2 ? EI[k] : ES[k], BLANCO);
        Pz_nombre(162, &a, BLANCO);
        Pz_aguja(162, &a, &a, v, 24);
        Z_pon(162, 0, 160, 34, A_VENT, V_MED);
        return;
    }
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t c = i == q ? BLANCO : 0x686868;
        Pz_arco(162, &M[i], 0, i ? 1000 : 600, i == q ? 20 : 14, c);
        if (!i) Pz_arco(162, &M[0], 600, 1000, 26, q ? 0x383890 : LILA);
        Pz_nombre(162, &M[i], c);
        if (i == 1) for (int k = 0; k < 4; k++) Pz_raya(162, &M[1], k * 333, 1, EV[k], c);
        if (i == 2) for (int k = 0; k < 6; k++) Pz_raya(162, &M[2], k * 200, 1, EI[k], c);
        if (i == 3) for (int k = 0; k < 5; k++) Pz_raya(162, &M[3], k * 200, 1, ES[k], c);
    }
    Pz_aguja(162, &M[0], &M[3], v, 24);
    Z_pon(162, 0, 160, 60, A_VENT, V_MED);
}
static uint32_t k_medidor2(void) { char b[16]; const int v = Pz_dos(b); uint32_t h = K_(K_(2 + idioma, (int32_t)X_vista & 96), v != Pz_va(1) ? (int32_t)R_ms : v); for (const char *s = b; *s; s++) h = K_(h, *s); return h; }

/* ---- el filtro ---- */
static void paso(void)
{
    char b[16], f[12];
    F_ancho(f, R_hz_ancho());
    b[0] = (char)('0' + R_hora.hour / 10); b[1] = (char)('0' + R_hora.hour % 10); b[2] = ':'; b[3] = (char)('0' + R_hora.min / 10); b[4] = (char)('0' + R_hora.min % 10); b[5] = 0;
    L_caja(322, 0, 158, 94 - DY, FONDO);
    cabeza(323, 156, P[P_OVF] > 0 ? "OVF" : P[P_LOCK] > 0 ? "LOCK" : T("FILTRO", "FILTER"), b);
    if (P[P_OVF] > 0 || P[P_LOCK] > 0) { L_caja(323, 0, 60, 12, BARRA); L_txt(327, 1, P[P_OVF] > 0 ? "OVF" : "LOCK", 0, 0xF8A010); }
    const int dy = DY;
    if (P[P_RIT] > 0) { strcpy(b, "RIT "); F_num(b + 4, P[P_RITHZ]); L_dcha(476, (UNO ? 81 : 64) - dy, b, 0, 0xF8A010); }
    if (UNO) {                                           /* sin el VFO B, el filtro ocupa su sitio */
        Pz_filtro(326, 14, 150, 64 - dy, ROJO, LILA);
        Z_pon(322, 0, 158, 78 - dy, A_VENT, V_DSP);
        L_txt(328, 81 - dy, "A/B", 0, GRIS); Z_pon(322, 78 - dy, 158, 16, A_AB, 0);
        return;
    }
    Pz_filtro(338, 14, 126, 46 - dy, ROJO, LILA);
    Z_pon(322, 0, 158, 60 - dy, A_VENT, V_DSP);
    L_caja(326, 63 - dy, 1, 28, 0x303030);
    L_cursiva = 3; L_txt(332, 64 - dy, P[P_SPLIT] > 0 ? "SPLIT B" : "VFO B", 0, P[P_SPLIT] > 0 ? ROJO : GRIS); L_cursiva = 0;
    if (P[P_HZB] > 0) { F_hz(b, (uint32_t)P[P_HZB]); L_cursiva = 4; L_dcha(474, 76 - dy, b, 2, P[P_SPLIT] > 0 ? BLANCO : 0xA0A0A0); L_cursiva = 0; }
    Z_pon(326, 60 - dy, 154, 34, A_AB, 0);
}
static uint32_t k_paso(void) { return K_(K_(K_(K_(K_(K_(K_(K_(Pz_k_filtro(), (int32_t)X_vista & 128), P[P_HZB]), P[P_SPLIT]), P[P_RIT]), P[P_RITHZ]), R_hora.hour * 60 + R_hora.min), P[P_LOCK]), P[P_OVF]); }

/* ---- las frecuencias ---- */
static void caja_modo(int x, int w, int y, const char *t, uint32_t c) { L_redonda(x, y, w, 14, c, c, c); L_centro(x, w, y + 2, t, 0, 0x000000); }
static void vfo(void)
{
    const int tx = P[P_TX] > 0, y = 60 - DY;
    L_caja(0, y + 1, 322, 33, FONDO);
    if (tx) { L_redonda(1, y + 2, 46, 14, ROJO, 0xB01000, ROJO); L_centro(1, 46, y + 4, "TX", 0, BLANCO); }
    else { L_cursiva = 3; L_centro(0, 44, y + 4, "VFO", 0, BLANCO); L_cursiva = 0; }
    Z_pon(0, y, 48, 17, A_HOJA, H_BANDA);
    caja_modo(1, 50, y + 18, R_modo(), 0xF84010);
    Z_pon(0, y + 17, 52, 17, A_VENT, V_MODO);
    L_cursiva = 4;
    Dib_cifras(48, y - 3, R_hz, 3 | 16, BLANCO, BLANCO);
    L_cursiva = 0;
    L_caja(56, y + 32, 262, 1, 0xC0C0C0);
}
static uint32_t k_vfo(void)
{
    static const uint8_t K[] = { P_MODO, P_DATA, P_TX };
    uint32_t h = K_(4, (int32_t)R_hz);
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- la fila de funciones: el nombre en rojo y el valor en blanco ---- */
static void fila(void)
{
    static const char *const AG[4] = { "--", "FAST", "MID", "SLOW" }, *const IPO[3] = { "IPO", "AMP1", "AMP2" }, *const FI[4] = { "FIL", "FIL 1", "FIL 2", "FIL 3" };
    const int32_t pre = P[P_PRE], agc = P[P_AGC], fi = P[P_FIL];
    char f[12];
    F_ancho(f, R_hz_ancho());
    const struct { const char *t, *v; int a, g; } M[7] = { { "ATT", P[P_ATT] > 0 ? "20dB" : "OFF", A_VENT, V_ATT }, { "IPO", pre < 0 || pre > 2 ? "--" : IPO[pre], A_VENT, V_PRE }, { FI[fi > 0 && fi < 4 ? fi : 0], f, A_VENT, V_FIL },
        { "AGC", agc < 1 || agc > 3 ? "--" : AG[agc], A_VENT, V_AGC }, { "NB", P[P_NB] > 0 ? "ON" : "OFF", A_NB, 0 }, { "DNR", P[P_NR] > 0 ? "ON" : "OFF", A_NR, 0 }, { "NOTCH", P[P_ANF] > 0 ? "AUTO" : P[P_MN] > 0 ? "MAN" : "OFF", A_VENT, V_NOTCH } };
    const int y = 94 - DY;
    L_deg(0, y, 480, 23, 0x282828, 0x101010);
    L_caja(0, y + 23, 480, 1, 0x000000);
    for (int i = 0; i < 7; i++) {
        const int x = 480 * i / 7, w = 480 * (i + 1) / 7 - x;
        if (i) L_caja(x, y + 1, 1, 21, 0x000000);
        L_centro(x, w, y, M[i].t, 0, ROJO);
        L_centro(x, w, y + 11, M[i].v, 0, BLANCO);
        Z_pon(x, y, w, 24, M[i].a, M[i].g);
    }
}
static uint32_t k_fila(void)
{
    static const uint8_t K[] = { P_ATT, P_PRE, P_FIL, P_ANCHO, P_MODO, P_AGC, P_NB, P_NR, P_ANF, P_MN };
    uint32_t h = 5;
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- el espectro ---- */
#define OY 118
static void onda(void) { Pz_onda(OY - DY, 178, 244, 0); }
static void sonido(void) { Pz_sonido(178); }

static void teclas(void)
{
    const char *const N[7] = { P[P_SFIJO] > 0 ? T("FIJO", "FIX") : "CENTER", "SPAN", "3D", "MULTI", "EXPAND", "HOLD", "FUNC" };
    static const uint8_t A[7] = { A_SFIJO, A_VENT, A_VISTA, A_VISTA, A_VISTA, A_HOLD, A_HOJA };
    static const int16_t G[7] = { 0, V_SPAN, 1, 2, 2048, 0, H_MENU };
    const int on[7] = { 0, 0, !(X_vista & 1u), !(X_vista & 2u), (X_vista & 2048u) != 0, P[P_HOLD] > 0, hoja == H_MENU };
    L_caja(0, 244, 480, 1, FONDO);
    L_deg(0, 245, 480, 27, 0x282828, 0x101010);
    for (int i = 0; i < 7; i++) {
        if (i) L_caja(56 * i, 246, 1, 25, 0x000000);
        L_centro(56 * i, 56, 253, N[i], 0, on[i] ? LILA : BLANCO);
        Z_pon(56 * i, 244, 56, 28, A[i], G[i]);
    }
    L_redonda(394, 246, 85, 25, 0x080808, 0x080808, 0xD0D0D0);      /* lo que en esos equipos mueve el mando MULTI */
    L_centro(394, 85, 247, T("NIVEL", "MULTI"), 0, BLANCO);
    L_centro(394, 85, 258, V_nombre(), 0, 0xF84010);
    Z_pon(392, 244, 88, 28, A_NIV, (int)V_niv);
}
static uint32_t k_teclas(void) { return K_(K_(K_(K_(9 + idioma, P[P_SFIJO]), (int32_t)X_vista & 2051), P[P_HOLD] > 0), (int32_t)V_niv); }

static const Zona_p Z[] = { { 0, 0, 162, 60, medidor1, k_medidor1, 40 }, { 162, 0, 160, 60, medidor2, k_medidor2, 40 }, { 322, 0, 158, 94, paso, k_paso, 100 }, { 0, 60, 322, 34, vfo, k_vfo, 0 }, { 0, 94, 480, 24, fila, k_fila, 0 },
    { 0, OY, 480, 126, onda, Pz_k_onda, 60 }, { 0, 178, 480, 66, sonido, Pz_k_sonido, 80 }, { 0, 244, 480, 28, teclas, k_teclas, 0 } };
static const Zona_p ZG[] = { { 0, 0, 162, 34, medidor1, k_medidor1, 40 }, { 162, 0, 160, 34, medidor2, k_medidor2, 40 }, { 322, 0, 158, 68, paso, k_paso, 100 }, { 0, 34, 322, 34, vfo, k_vfo, 0 }, { 0, 68, 480, 24, fila, k_fila, 0 },
    { 0, OY - 26, 480, 152, onda, Pz_k_onda, 60 }, { 0, 178, 480, 66, sonido, Pz_k_sonido, 80 }, { 0, 244, 480, 28, teclas, k_teclas, 0 } };
const Estilo ESTILO_X = { "X", Z, 8, OY, FONDO, BLANCO, LILA, 0x303030, 0x101010, 0x606060 };
const Estilo ESTILO_XG = { "X", ZG, 8, OY - 26, FONDO, BLANCO, LILA, 0x303030, 0x101010, 0x606060 };
