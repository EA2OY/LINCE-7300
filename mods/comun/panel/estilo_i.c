/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - PANELES, estilo I: medidores de segmentos, uno o dos VFO, y el espectro a todo lo ancho con su cascada. Dibujo propio, al estilo de los Icom grandes.
 * Tres pantallas: dos VFO, uno solo con los ajustes a la derecha, y el espectro ampliado (EXPD). Como se comporta el de verdad: docs/PANELES-DISENO.md */
#include <string.h>
#include "panel.h"
#define FONDO  0x000000
#define BLANCO 0xF8F8F8
#define GRIS   0x909498
#define APAGA  0x585C60
#define CELES  0x48C8F8
#define ROJO   0xF03020
#define VERDE  0x30C050
#define NARAN  0xF8A020
#define HY 118                                           /* donde empiezan las hojas y las ventanas */
#define TEC 236                                          /* las teclas de abajo */
static void boton(int x, int y, int w, int h, const char *t, uint32_t c) { L_redonda(x, y, w, h, 0x3070B0, 0x103860, 0x5890C8); L_centro(x, w, y + h / 2 - 6, t, 0, c); }
static void tapa(int x, int y, int w, int h, const char *t, uint32_t c) { L_redonda(x, y, w, h, 0x383C40, 0x181A1C, 0x606468); L_centro(x, w, y + h / 2 - 6, t, 0, c); }

/* ---- la franja de arriba ---- */
static void franja(void)
{
    char b[16];
    L_caja(0, 0, 480, 22, FONDO);
    b[0] = (char)('0' + R_hora.hour / 10); b[1] = (char)('0' + R_hora.hour % 10); b[2] = ':'; b[3] = (char)('0' + R_hora.min / 10); b[4] = (char)('0' + R_hora.min % 10); b[5] = 0;
    L_txt(6, 5, b, 0, BLANCO);
    const struct { const char *t; int on; uint32_t c; } F[8] = { { "OVF", P[P_OVF] > 0, ROJO }, { "LOCK", P[P_LOCK] > 0, NARAN }, { "TUNE", P[P_TUNER] > 0, ROJO }, { "VOX", P[P_VOX] > 0, CELES }, { "COMP", P[P_COMP] > 0, CELES }, { "MONI", P[P_MON] > 0, CELES },
        { "BK-IN", P[P_BK] > 0 && (P[P_MODO] == 3 || P[P_MODO] == 7), CELES }, { "NB", 0, 0 } };
    for (int i = 0, x = 48; i < 8; i++) if (F[i].on && x + L_ancho(F[i].t, 0) < 286) x = L_txt(x, 5, F[i].t, 0, F[i].c) + 7;
    boton(290, 1, 54, 19, T("BANDA", "BAND"), BLANCO); Z_pon(284, 0, 62, 24, A_HOJA, H_BANDA);
    boton(347, 1, 48, 19, "FUNC", BLANCO); Z_pon(346, 0, 51, 24, A_HOJA, H_MENU);
    tapa(398, 1, 81, 19, V_nombre(), NARAN); Z_pon(397, 0, 83, 24, A_NIV, (int)V_niv);
}
static uint32_t k_franja(void)
{
    static const uint8_t K[] = { P_OVF, P_LOCK, P_VOX, P_COMP, P_MON, P_TUNER, P_BK, P_MODO };
    uint32_t h = K_(K_(10 + idioma, R_hora.hour * 60 + R_hora.min), (int32_t)V_niv);
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- los letreros de un VFO: que hace, su modo y su filtro ---- */
static const char *modo_b(void) { const int32_t m = P[P_MODOB]; return m < 0 ? "---" : R_modo_de(m & 255, m >> 8 & 1); }
static void luz(int x, int y, int tx, int viva)          /* TX en rojo al emitir; el que va a emitir, con el borde rojo */
{
    const uint32_t c = !tx ? VERDE : viva ? ROJO : 0x902820;
    L_redonda(x, y, 26, 15, tx && viva ? ROJO : FONDO, tx && viva ? 0xA01008 : FONDO, c);
    L_centro(x, 26, y + 2, tx ? "TX" : "RX", 0, tx && viva ? BLANCO : c);
}
static void letrero(int x, int y, int b)                 /* b: el otro VFO */
{
    char s[24];
    const int sp = P[P_SPLIT] > 0, tx = P[P_TX] > 0;
    if (b) tapa(x, y, 56, 17, modo_b(), GRIS); else boton(x, y, 56, 17, R_modo(), BLANCO);
    strcpy(s, "FIL"); const int32_t f = b ? P[P_MODOB] < 0 ? 0 : P[P_MODOB] >> 16 & 15 : P[P_FIL]; s[3] = f > 0 && f < 10 ? (char)('0' + f) : '-'; s[4] = 0;
    if (!b) { strcat(s, " "); F_ancho(s + 5, R_hz_ancho()); }
    tapa(x + 60, y, b ? 40 : 66, 17, s, b ? GRIS : BLANCO);
    if (b) { Z_pon(x - 2, y - 2, 238, 21, A_AB, 0); if (sp) luz(x + 104, y + 1, 1, tx); }
    else { Z_pon(x - 2, y - 2, 60, 22, A_VENT, V_MODO); Z_pon(x + 58, y - 2, 72, 22, A_VENT, V_DSP); luz(x + 130, y + 1, tx && !sp, tx); }
}
static void rit(int x, int y)
{
    char b[20];
    if (P[P_RIT] <= 0 && P[P_DTX] <= 0) return;
    strcpy(b, P[P_RIT] > 0 ? P[P_DTX] > 0 ? "R/X " : "RIT " : "XIT ");
    F_num(b + 4, P[P_RITHZ]);
    L_txt(x, y, b, 0, NARAN);
}
static uint32_t k_frente(void)
{
    static const uint8_t K[] = { P_MODO, P_DATA, P_FIL, P_ANCHO, P_TX, P_SPLIT, P_RIT, P_DTX, P_RITHZ, P_HZB, P_MODOB };
    uint32_t h = K_(1 + idioma, (int32_t)R_hz);
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- los medidores ---- */
static uint32_t cual(void) { return (X_vista >> 8 & 7u) % 6u; }
static void med_s(int x, int y, int w, int num)          /* la S, y su valor detras */
{
    char b[16];
    const int tx = P[P_TX] > 0, s = Pz_cae(0, tx ? 0 : Pz_uno());
    Pz_segmentos(x, y, w - num, E_S, s, tx ? -1 : Pz_tope(s), !tx);
    if (num) { M_s(P[P_S], b); L_dcha(x + w, y + 9, tx ? "--" : b, 0, tx ? APAGA : BLANCO); }
}
static void med_q(int x, int y, int w, int num)          /* la escala elegida: potencia, ROE, ALC... */
{
    char b[16];
    const uint32_t q = cual();
    const int v = Pz_cae(1, Pz_val(q, b)), viva = P[P_TX] > 0 || q == E_VDD;
    Pz_segmentos(x, y, w - num, q, v, -1, viva);
    if (num) L_dcha(x + w, y + 9, b, 0, viva ? BLANCO : APAGA);
}
static uint32_t k_medidores(void)
{
    char b[16];
    const int u = P[P_TX] > 0 ? 0 : Pz_uno(), d = Pz_val(cual(), b);
    return K_(K_(K_(2, P[P_TX]), (int32_t)X_vista & 0x2700), u != Pz_va(0) || d != Pz_va(1) || Pz_tope(0) > u ? (int32_t)R_ms : u * 1001 + d);
}

/* ---- los ajustes: nombre, valor y una luz si esta puesto ---- */
static void celda(int i, int x, int y, int w, int h)
{
    static const struct { const char *t; uint8_t p, a, g; } M[8] = { { "P.AMP", P_PRE, A_PRE, 0 }, { "ATT", P_ATT, A_ATT, 0 }, { "AGC", P_AGC, A_VENT, V_AGC }, { "NOTCH", P_ANF, A_VENT, V_NOTCH }, { "NB", P_NB, A_NB, 0 }, { "NR", P_NR, A_NR, 0 }, { "SPLIT", P_SPLIT, A_SPLIT, 0 }, { "RIT", P_RIT, A_RIT, 0 } };
    char b[24];
    const int on = M[i].p == P_ANF ? P[P_ANF] > 0 || P[P_MN] > 0 : M[i].p != P_AGC && P[M[i].p] > 0;
    if (M[i].p == P_PRE) strcpy(b, P[P_PRE] < 0 ? "--" : P[P_PRE] == 0 ? "OFF" : P[P_PRE] == 1 ? "1" : "2"); else if (M[i].p == P_ANF) strcpy(b, P[P_ANF] > 0 ? "AN" : P[P_MN] > 0 ? "MN" : h > 24 ? "OFF" : "NO"); else V_valor(M[i].p, b);
    L_redonda(x, y, w, h, on ? 0x3070B0 : 0x303438, on ? 0x103860 : 0x141618, on ? CELES : 0x505458);
    if (h > 24) { L_centro(x, w, y + 2, M[i].t, 0, BLANCO); L_centro(x, w, y + 14, b, 0, on ? BLANCO : CELES); }
    else { L_txt(x + 3, y + h / 2 - 6, M[i].t, 0, BLANCO); L_dcha(x + w - 3, y + h / 2 - 6, b, 0, on ? BLANCO : CELES); }
    Z_pon(x, y, w + 1, h + 1, M[i].a, M[i].g);
}
static uint32_t k_celdas(void)
{
    static const uint8_t K[] = { P_ATT, P_PRE, P_ANF, P_MN, P_AGC, P_NB, P_NR, P_SPLIT, P_RIT };
    uint32_t h = 3;
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- dos VFO ---- */
static void dos(void)
{
    char b[16];
    L_caja(0, 22, 480, 47, FONDO);
    L_caja(0, 22, 238, 1, CELES); L_caja(242, 22, 238, 1, APAGA);
    letrero(2, 24, 0); rit(164, 27);
    Dib_cifras(8, 41, R_hz, 4 | 16, BLANCO, BLANCO);
    letrero(244, 24, 1);
    if (P[P_HZB] > 0) { F_hz(b, (uint32_t)P[P_HZB]); L_dcha(470, 41, b, 4, P[P_SPLIT] > 0 ? 0xD0D4D8 : APAGA); }
    Z_pon(242, 44, 238, 25, A_AB, 0);
}
static void med_dos(void)
{
    L_caja(0, 69, 480, 20, FONDO);
    med_s(4, 69, 228, 50); med_q(246, 69, 230, 46);
    Z_pon(0, 69, 240, 20, A_VISTA, 8192); Z_pon(240, 69, 240, 20, A_VENT, V_MED);
}
static void cel_dos(void) { L_caja(0, 89, 480, 29, FONDO); for (int i = 0; i < 8; i++) celda(i, 1 + 60 * i, 90, 58, 27); }

/* ---- uno solo ---- */
static void solo(void)
{
    L_caja(0, 22, 318, 56, FONDO);
    L_caja(0, 22, 314, 1, CELES);
    letrero(4, 24, 0); rit(166, 27);
    tapa(266, 24, 46, 17, "A/B", BLANCO); Z_pon(260, 22, 58, 22, A_AB, 0);
    Dib_cifras(12, 40, R_hz, 3 | 16, BLANCO, BLANCO);
}
static void med_solo(void)
{
    L_caja(0, 78, 318, 40, FONDO);
    med_s(4, 78, 306, 54); med_q(4, 98, 306, 54);
    Z_pon(0, 78, 318, 20, A_VISTA, 8192); Z_pon(0, 98, 318, 20, A_VENT, V_MED);
}
static void cel_solo(void) { L_caja(318, 22, 162, 96, FONDO); for (int i = 0; i < 8; i++) celda(i, 320 + 80 * (i & 1), 23 + 24 * (i >> 1), 78, 22); }

/* ---- EXPD: la frecuencia y la S en una fila, y el espectro hasta arriba ---- */
static void junto(void)
{
    L_caja(0, 22, 240, 49, FONDO);
    letrero(2, 24, 0); rit(164, 27);
    Dib_cifras(8, 41, R_hz, 4 | 16, BLANCO, BLANCO);
}
static void med_junto(void)
{
    L_caja(240, 22, 240, 49, FONDO);
    med_s(246, 24, 230, 50); med_q(246, 47, 230, 50);
    Z_pon(240, 24, 240, 22, A_VISTA, 8192); Z_pon(240, 46, 240, 25, A_VENT, V_MED);
}

/* ---- el espectro: la curva y su cascada. Los barridos se guardan, y al mover el dial cada senal sigue en su frecuencia ---- */
#define FI 100
#define PU 475
static uint8_t *mem;                                     /* FI barridos de PU puntos */
static int32_t m_low[FI], m_an[FI];
static uint32_t mn, visto;
static void onda_(int oy, int fin)
{
    static const char *const VE[3] = { "FAST", "MID", "SLOW" };
    char s[48];
    const int y0 = oy + 13, y1 = fin - 13, cy = y0 + (y1 - y0) * 45 / 100;      /* la curva, hasta cy; la cascada, hasta y1 */
    L_deg(0, oy, 480, 12, 0x283038, 0x101418);
    if (!mem && !(mem = ic_alloc(FI * PU))) return;
    if (!R_hay_onda) {
        L_caja(0, oy + 12, 480, fin - oy - 12, FONDO);
        L_centro(0, 480, (y0 + y1) / 2 - 12, T("SIN DATOS DE ESPECTRO", "NO SCOPE DATA"), 1, GRIS);
        L_centro(0, 480, (y0 + y1) / 2 + 8, T("Toca aqui para encenderlo", "Touch here to turn it on"), 0, CELES);
        Z_pon(0, oy, 480, fin - oy, A_SCOPE, 0);
        return;
    }
    const int32_t w = R_onda.high - R_onda.low, low = R_onda.low;
    L_txt(4, oy, Pz_centro(), 0, CELES);
    if (P[P_HOLD] > 0) L_centro(60, 60, oy, "HOLD", 0, NARAN);
    if (X_vista >> 14 & 3u) { strcpy(s, "x"); s[1] = (X_vista >> 14 & 3u) == 1u ? '2' : '4'; s[2] = 0; L_txt(130, oy, s, 0, NARAN); }
    F_hz(s, (uint32_t)(low + w / 2)); L_centro(190, 100, oy, s, 0, BLANCO);
    strcpy(s, "SPAN "); F_ancho(s + 5, w);
    if (P[P_SVEL] >= 0 && P[P_SVEL] < 3) strcat(strcat(s, "  "), VE[P[P_SVEL]]);
    L_dcha(476, oy, s, 0, CELES);
    if (R_onda.seq != visto) {                           /* uno nuevo */
        visto = R_onda.seq;
        memcpy(mem + mn % FI * PU, R_onda.level, PU);
        m_low[mn % FI] = low; m_an[mn++ % FI] = w;
    }
    int xa = 0, xb = 0, xd = -1;
    int32_t lo, hi;
    R_banda_paso(&lo, &hi);
    if (w > 0) {
        xa = (int)((int64_t)((int32_t)R_hz + lo - low) * 479 / w); xb = (int)((int64_t)((int32_t)R_hz + hi - low) * 479 / w); xd = (int)((int64_t)((int32_t)R_hz - low) * 479 / w);
        if (xb == xa) xb++;
    }
    /* la curva */
    L_caja(0, y0 - 1, 480, cy - y0 + 1, 0x000008);
    for (int i = 1; i < 10; i++) L_caja(48 * i, y0, 1, cy - y0, 0x202830);
    for (int i = 1; i < 4; i++) L_caja(0, y0 + (cy - y0) * i / 4, 480, 1, 0x202830);
    for (int x = xa < 0 ? 0 : xa; x < xb && x < 480; x++) L_caja(x, y0, 1, cy - y0, 0x283848);
    const uint8_t *const pc = Pz_pico();
    const uint8_t borde = C(0xD8F0F8), pi = C(0x607890);
    uint8_t rel[8];
    for (int i = 0; i < 8; i++) rel[i] = C(L_mezcla(0x103060, 0x58B0E8, i * 2));
    int ya = 0;
    for (int i = 0; i < 480; i++) {
        const int a = i * PU / 480, n = R_onda.level[a] > 160 ? 160 : R_onda.level[a], y = cy - 1 - n * (cy - y0 - 2) / 160, p = i && ya < y ? ya : y, q = i && ya > y ? ya : y;
        for (int k = q + 1; k < cy; k++) lz[k * LW + i] = rel[(cy - 1 - k) * 8 / (cy - y0)];
        const int yp = cy - 1 - (pc[a] > 160 ? 160 : pc[a]) * (cy - y0 - 2) / 160;
        if (yp < p - 1) lz[yp * LW + i] = pi;
        for (int k = p; k <= q; k++) lz[k * LW + i] = borde;
        ya = y;
    }
    /* la cascada */
    uint8_t col[161];
    for (int i = 0; i <= 160; i++) col[i] = !(i % 4) || i == 160 ? Pz_calor(i) : col[i - 1];
    const uint8_t nada = C(0x000048);
    for (int y = cy; y <= y1; y++) {
        const uint32_t k = (uint32_t)(y - cy);
        uint8_t *const d = lz + y * LW;
        if (k >= mn || k >= FI) { memset(d, nada, 480); continue; }
        const uint32_t f = (mn - 1u - k) % FI;
        const uint8_t *const q = mem + f * PU;
        const int32_t dl = low - m_low[f];
        if (w <= 0 || m_an[f] != w || dl > w || dl < -w) { memset(d, nada, 480); continue; }
        const int co = (int)((int64_t)dl * PU / w);
        for (int i = 0; i < 480; i++) { const int a = i * PU / 480 + co; d[i] = a < 0 || a >= PU ? nada : col[q[a] > 160 ? 160 : q[a]]; }
    }
    /* debajo, las frecuencias */
    L_caja(0, y1 + 1, 480, 12, FONDO);
    for (int i = 0; i <= 10; i++) L_caja(i * 479 / 10, y1 + 1, 1, i & 1 ? 2 : 3, GRIS);
    for (int i = 0; i < 5; i++) {
        const int32_t f = w / 4 * (i - 2), a = f < 0 ? -f : f;
        char *p = s;
        if (!f) continue;
        *p++ = f < 0 ? '-' : '+';
        F_num(p, a / 1000);
        if (a % 1000) { const uint32_t n = (uint32_t)strlen(s); s[n] = '.'; s[n + 1u] = (char)('0' + a / 100 % 10); s[n + 2u] = 0; }
        strcat(s, "k");
        if (i == 0) L_txt(3, y1 + 1, s, 0, GRIS); else if (i == 4) L_dcha(477, y1 + 1, s, 0, GRIS); else L_centro(120 * i - 30, 60, y1 + 1, s, 0, GRIS);
    }
    if (xd >= 0 && xd < 480) {                           /* el dial */
        L_caja(xd, y0, 1, cy - y0, ROJO);
        for (int i = 0; i < 5; i++) L_caja(xd - 4 + i, y0 + i, 9 - 2 * i, 1, ROJO);
        L_centro(xd < 20 ? 0 : xd > 460 ? 440 : xd - 20, 40, y1 + 1, "M", 0, VERDE);
    }
    Z_pon(0, oy + 14, 480, fin - oy - 14, A_ONDA, 0);
    Z_pon(0, oy, 480, 14, A_HOJA, H_ONDA2);
}
#define MU 178                                           /* donde empieza el sonido, si se ve */
static void onda(void) { onda_(HY, X_vista & 2u ? TEC : MU); }
static void onda_g(void) { onda_(71, X_vista & 2u ? TEC : MU); }
static void sonido(void) { Pz_sonido(MU); }
static uint32_t k_onda(void) { return K_(Pz_k_onda(), (int32_t)(X_vista >> 14)); }

/* ---- las teclas de abajo ---- */
static void teclas(void)
{
    char s[12], v[12];
    F_ancho(s, R_onda.high - R_onda.low);
    V_valor(P_SVEL, v);
    const char *const N[8] = { "SPAN", P[P_SFIJO] > 0 ? "FIX" : "CENT", "HOLD", "SPEED", "GAIN", "AUDIO", "DUAL", "EXPD" };
    static const char *const G[4] = { "x1", "x2", "x4", "x1" };
    const char *const V[8] = { R_hay_onda ? s : "--", 0, 0, v, G[X_vista >> 14 & 3u], 0, 0, 0 };
    static const int32_t A[8] = { A_VENT, A_SFIJO, A_HOLD, A_VENT, A_VISTA, A_VISTA, A_DISP, A_VISTA }, B[8] = { V_SPAN, 0, 0, V_VEL, 16384, 2, 0, 2048 };
    const int on[8] = { 0, 0, P[P_HOLD] > 0, 0, 0, !(X_vista & 2u), !(X_vista & 128u), (X_vista & 2048u) != 0 };
    L_caja(0, TEC, 480, 36, FONDO);
    for (int i = 0; i < 8; i++) {
        const int x = 60 * i + 1;
        L_redonda(x, TEC + 1, 58, 34, on[i] ? 0x3070B0 : 0x383C40, on[i] ? 0x103860 : 0x101214, on[i] ? CELES : 0x606468);
        if (V[i]) { L_centro(x, 58, TEC + 5, N[i], 0, BLANCO); L_centro(x, 58, TEC + 19, V[i], 0, CELES); }
        else L_centro(x, 58, TEC + 12, N[i], 0, BLANCO);
        Z_pon(60 * i, TEC, 60, 36, (int)A[i], (int)B[i]);
    }
}
static uint32_t k_teclas(void) { return K_(K_(K_(K_(K_(6 + idioma, P[P_SFIJO]), (int32_t)(X_vista & 0xC882u)), (R_onda.high - R_onda.low) * (int32_t)R_hay_onda), P[P_SVEL]), P[P_HOLD]); }

#define ABAJO { 0, MU, 480, 58, sonido, Pz_k_sonido, 80 }, { 0, TEC, 480, 36, teclas, k_teclas, 0 }
/* sin el sonido a la vista, el espectro llega hasta las teclas: por eso su zona es la grande y va despues */
static const Zona_p Z[] = { { 0, 0, 480, 22, franja, k_franja, 0 }, { 0, 22, 480, 47, dos, k_frente, 0 }, { 0, 69, 480, 20, med_dos, k_medidores, 40 }, { 0, 89, 480, 29, cel_dos, k_celdas, 0 }, { 0, HY, 480, TEC - HY, onda, k_onda, 33 }, ABAJO };
static const Zona_p Z1[] = { { 0, 0, 480, 22, franja, k_franja, 0 }, { 0, 22, 318, 56, solo, k_frente, 0 }, { 0, 78, 318, 40, med_solo, k_medidores, 40 }, { 318, 22, 162, 96, cel_solo, k_celdas, 0 }, { 0, HY, 480, TEC - HY, onda, k_onda, 33 }, ABAJO };
static const Zona_p ZG[] = { { 0, 0, 480, 22, franja, k_franja, 0 }, { 0, 22, 240, 49, junto, k_frente, 0 }, { 240, 22, 240, 49, med_junto, k_medidores, 40 }, { 0, 71, 480, TEC - 71, onda_g, k_onda, 33 }, ABAJO };
#define COLORES FONDO, 0xF0F0F0, CELES, 0x383C40, 0x101214, 0x606468
const Estilo ESTILO_I = { "I", Z, 7, HY, COLORES };
const Estilo ESTILO_I1 = { "I", Z1, 7, HY, COLORES };
const Estilo ESTILO_IG = { "I", ZG, 6, HY, COLORES };
