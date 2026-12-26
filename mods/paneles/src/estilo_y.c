/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - PANELES, estilo Y: tres pantallas (dos VFO a los lados, dos en alto, uno solo) y ventanas pequenas. Dibujo propio, al estilo de los Yaesu portatiles de ahora.
 * Como se comporta el de verdad: docs/PANELES-DISENO.md */
#include <string.h>
#include "panel.h"
#define FONDO   0x000000
#define LILA    0x6070D8
#define AZUL    0x1868B8
#define CIFRA   0x7080F0
#define OSCURA  0x404C98
#define BLANCO  0xF8F8F8
#define GRIS    0x808080
#define APAGA   0x505050
#define ROJO    0xE81020
#define VERDE   0x28A038
#define NARANJA 0xF88020
#define OY 118
static void chapa(int x, int y, int w, const char *t, uint32_t c) { L_redonda(x, y, w, 14, c, c, c); L_centro(x, w, y + 1, t, 0, BLANCO); }
static void hueca(int x, int y, int w, const char *t, uint32_t c) { L_redonda(x, y, w, 14, 0x000000, 0x000000, c); L_centro(x, w, y + 1, t, 0, c == BLANCO ? BLANCO : 0xA0A0A0); }

/* ---- la franja de arriba: hora, avisos, bandas, funciones y lo que se mueve ---- */
static void franja(void)
{
    char b[16];
    L_deg(0, 0, 480, 17, 0x404242, 0x282A2A);
    b[0] = (char)('0' + R_hora.hour / 10); b[1] = (char)('0' + R_hora.hour % 10); b[2] = ':'; b[3] = (char)('0' + R_hora.min / 10); b[4] = (char)('0' + R_hora.min % 10); b[5] = 0;
    L_txt(6, 3, b, 0, BLANCO);
    if (P[P_VD] >= 0) { Pz_dec1(b, M_vd(P[P_VD]), " V"); L_txt(44, 3, b, 0, 0x60D870); }
    const struct { const char *t; int on; uint32_t c; } F[7] = { { "OVF", P[P_OVF] > 0, 0xF84030 }, { "LOCK", P[P_LOCK] > 0, NARANJA }, { "VOX", P[P_VOX] > 0, BLANCO }, { "PROC", P[P_COMP] > 0, BLANCO }, { "MONI", P[P_MON] > 0, BLANCO }, { "TUNE", P[P_TUNER] > 0, BLANCO },
        { "BK-IN", P[P_BK] > 0 && (P[P_MODO] == 3 || P[P_MODO] == 7), BLANCO } };
    for (int i = 0, x = 92; i < 7; i++) if (F[i].on && x + L_ancho(F[i].t, 0) < 292) x = L_txt(x, 3, F[i].t, 0, F[i].c) + 6;
    L_redonda(294, 1, 50, 15, 0x181818, 0x181818, 0x808080); L_centro(294, 50, 3, T("BANDA", "BAND"), 0, BLANCO); Z_pon(288, 0, 58, 34, A_HOJA, H_BANDA);
    L_redonda(348, 1, 46, 15, 0x181818, 0x181818, 0x808080); L_centro(348, 46, 3, "FUNC", 0, BLANCO); Z_pon(346, 0, 50, 34, A_HOJA, H_MENU);
    L_redonda(398, 1, 80, 15, 0x181818, 0x181818, 0xC0C0C0); L_centro(398, 80, 3, V_nombre(), 0, NARANJA); Z_pon(396, 0, 84, 18, A_NIV, (int)V_niv);
}
static uint32_t k_franja(void)
{
    static const uint8_t K[] = { P_OVF, P_LOCK, P_VOX, P_COMP, P_MON, P_TUNER, P_BK, P_MODO };
    uint32_t h = K_(K_(K_(10 + idioma, R_hora.hour * 60 + R_hora.min), M_vd(P[P_VD])), (int32_t)V_niv);
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- los letreros de cada VFO ---- */
static void rxtx(int x, int y)                           /* el que se usa: recibe y, sin SPLIT, transmite */
{
    const int tx = P[P_TX] > 0, sp = P[P_SPLIT] > 0;
    chapa(x, y, 40, tx && !sp ? "TX" : sp ? "RX" : "TXRX", tx && !sp ? ROJO : sp ? VERDE : 0x902028);
}
static void principal(int x, int y) { chapa(x, y, 36, "MAIN", LILA); chapa(x + 38, y, 34, "VFO", AZUL); }
static void otro(int x, int y)
{
    chapa(x, y, 32, "SUB", 0x404880); chapa(x + 34, y, 34, "VFO", 0x184870);
    if (P[P_SPLIT] > 0) chapa(x, y + 16, 40, "TX", P[P_TX] > 0 ? ROJO : 0x902028);
}
static const char *modo_b(void) { const int32_t m = P[P_MODOB]; return m < 0 ? "---" : R_modo_de(m & 255, m >> 8 & 1); }
static void rit(int x, int y) { char b[16]; if (P[P_RIT] > 0) { strcpy(b, "RIT "); F_num(b + 4, P[P_RITHZ]); L_txt(x, y, b, 0, NARANJA); } }
static void puesto(int x, int y)                         /* solo lo que esta puesto */
{
    static const char *const AG[4] = { "AGC", "AGC-F", "AGC-M", "AGC-S" };
    const int32_t ag = P[P_AGC], pre = P[P_PRE];
    const char *const F[6] = { P[P_ATT] > 0 ? "ATT" : 0, pre == 2 ? "AMP2" : pre == 1 ? "AMP1" : "IPO", AG[ag > 0 && ag < 4 ? ag : 0], P[P_NB] > 0 ? "NB" : 0, P[P_NR] > 0 ? "NR" : 0, P[P_ANF] > 0 || P[P_MN] > 0 ? "NOTCH" : 0 };
    int w = 0;
    for (int i = 0; i < 6; i++) if (F[i]) w += L_ancho(F[i], 0) + 5;
    for (int i = 0; i < 6; i++) if (F[i] && !(i == 2 && x + w > 484)) x = L_txt(x, y, F[i], 0, i == 2 ? 0xA0A8B0 : BLANCO) + 5;
}
static uint32_t k_frente(void)
{
    static const uint8_t K[] = { P_MODO, P_DATA, P_ATT, P_PRE, P_AGC, P_NB, P_NR, P_ANF, P_MN, P_TX, P_SPLIT, P_RIT, P_RITHZ, P_HZB, P_MODOB };
    uint32_t h = K_(1 + idioma, (int32_t)R_hz);
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- el medidor: la S y, debajo, la escala que se elija ---- */
static void barra(int x, int y, const char *t, int32_t v)
{
    if (v > 255) v = 255;
    L_txt(x, y - 6, t, 0, BLANCO);
    L_caja(x + 26, y, 140, 1, 0x801018);
    if (v > 0) L_caja(x + 26, y - 1, (int)v * 140 / 255, 3, ROJO);
}
static void medidor(int ox, int y, int sub)              /* 39 filas desde y */
{
    static const char *const E[8] = { "1", "3", "5", "7", "9", "+20", "+40", "60" }, *const N[6] = { "PO", "COMP", "ALC", "VDD", "ID", "SWR" };
    static const char *const EQ[6][6] = { { 0, "25", "50", "75", "100", 0 }, { 0, "10", "20", "30", 0, 0 }, { 0, "50", "100", 0, 0, 0 }, { 0, "12", "14", "16", 0, 0 }, { 0, "5", "10", "15", "20", "25" }, { 0, "2", "3", "4", "5", 0 } };
    static const int16_t V[8] = { 55, 166, 277, 387, 498, 665, 832, 975 }, PA[6] = { 208, 330, 300, 330, 198, 200 };
    const uint32_t q = sub ? 2u : (X_vista >> 8 & 7u) % 6u;
    const int tx = P[P_TX] > 0, vivo = tx || q == 3u;
    const Arco A = { "S", 1, 11, 158, (int16_t)(y + 12) }, W = { N[q], 1, (int16_t)(q == 0u ? 22 : q == 4u ? 20 : 32), 146, (int16_t)(y + 24) };
    char b[16];
    const int s = Pz_cae(sub ? 1 : 0, sub ? Pz_val(2, b) : tx ? Pz_val(q, b) : Pz_uno());
    const uint32_t c = sub || tx ? 0x787878 : BLANCO, w = (sub ? tx : vivo) ? BLANCO : 0x787878;
    L_caja(ox, y, 168, 39, FONDO);
    Pz_arco(ox, &A, 0, 498, 20, c); Pz_arco(ox, &A, 498, 1000, 28, sub || tx ? 0x383E70 : LILA);
    for (int i = 0; i < 8; i++) Pz_raya(ox, &A, V[i], 3, E[i], i > 4 ? sub || tx ? 0x383E70 : LILA : c);
    Pz_arco(ox, &W, 0, 1000, 20, w);
    for (int i = 0; i < 6 && i * PA[q] <= 1000; i++) Pz_raya(ox, &W, i * PA[q], 2, EQ[q][i], w);
    Pz_nombre(ox, &A, c); Pz_nombre(ox, &W, w);
    if (!sub || tx) Pz_aguja(ox, &A, &W, s, 40);
    barra(ox + 1, y + 35, sub ? "PWR" : "VOL", P[sub ? P_PWR : P_AF]);
    if (sub) Z_pon(ox, y, 168, 39, A_HOJA, H_MED); else Z_pon(ox, y, 168, 39, A_VENT, V_MED);
}
static uint32_t k_medidores(void)
{
    char b[16];
    const int tx = P[P_TX] > 0, u = tx ? Pz_val((X_vista >> 8 & 7u) % 6u, b) : Pz_uno(), d = Pz_val(2, b);
    return K_(K_(K_(K_(K_(K_(2, P[P_AF]), P[P_PWR]), P[P_TX]), (int32_t)X_vista & 0x700), M_vd(P[P_VD])), u != Pz_va(0) || d != Pz_va(1) ? (int32_t)R_ms : u * 1001 + d);
}

/* ---- la fila de ajustes: nombre y valor; al tocarla, su ventana ---- */
static void celdas(int x0, int y, int w, int h, int sub)
{
    static const struct { const char *t; uint8_t p, a, g; } M[2][6] = { { { "ATT", P_ATT, A_VENT, V_ATT }, { "IPO", P_PRE, A_VENT, V_PRE }, { "DNF", P_ANF, A_VENT, V_NOTCH }, { "AGC", P_AGC, A_VENT, V_AGC }, { "NB", P_NB, A_NB, 0 }, { "DNR", P_NR, A_NR, 0 } },
        { { "SPLIT", P_SPLIT, A_SPLIT, 0 }, { "RIT", P_RIT, A_RIT, 0 }, { "XIT", P_DTX, A_DTX, 0 }, { "Hz", P_RITHZ, A_HOJA, H_SPLIT }, { "A/B", P_N, A_AB, 0 }, { "A=B", P_N, A_IGUAL, 0 } } };
    char b[24];
    L_deg(x0, y, w * 6, h, 0x303234, 0x141618);
    for (int i = 0; i < 6; i++) {
        const int x = x0 + w * i;
        if (i) L_caja(x, y + 1, 1, h - 2, 0x000000);
        if (M[sub][i].p == P_N) L_centro(x, w, y + h / 2 - 6, M[sub][i].t, 0, BLANCO);
        else { V_valor(M[sub][i].p, b); L_centro(x, w, y + h / 2 - 13, M[sub][i].t, 0, 0xB0B8C0); L_centro(x, w, y + h / 2, b, 0, BLANCO); }
        Z_pon(x, y, w, h, M[sub][i].a, M[sub][i].g);
    }
}
static uint32_t k_celdas(void)
{
    static const uint8_t K[] = { P_ATT, P_PRE, P_ANF, P_MN, P_AGC, P_NB, P_NR };
    uint32_t h = 3;
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- las teclas del espectro ---- */
static void teclas(void)
{
    char s[12];
    F_ancho(s, R_onda.high - R_onda.low);
    char v[12];
    V_valor(P_SVEL, v);
    const int alto = Est_de(0) == &ESTILO_Y2;            /* sin espectro, sus teclas se apagan */
    const char *const N[6] = { "D-MODE", "3D", "MULTI", T("PANTALLA", "DISP"), "SPAN", "SPEED" }, *const V[6] = { P[P_SFIJO] > 0 ? T("FIJO", "FIX") : "CENTER", 0, 0, alto ? T("EN ALTO", "UP/DOWN") : X_vista & 128u ? "1 VFO" : "2 VFO", R_hay_onda ? s : "--", v };
    static const uint8_t A[6] = { A_SFIJO, A_VISTA, A_VISTA, A_DISP, A_VENT, A_VENT }, G[6] = { 0, 1, 2, 0, V_SPAN, V_VEL };
    const int on[6] = { 0, !(X_vista & 1u), !(X_vista & 2u), 0, 0, 0 };
    L_deg(0, 237, 480, 35, 0x303232, 0x0C0E10);
    L_caja(0, 236, 480, 1, 0x505050);
    for (int i = 0; i < 6; i++) {
        const uint32_t c = alto && i != 3 ? APAGA : BLANCO;
        if (i) L_caja(80 * i, 239, 1, 31, 0x000000);
        if (V[i]) { L_centro(80 * i, 80, 240, N[i], Dib_cabe(80, N[i]), c); L_centro(80 * i, 80, 256, V[i], 0, alto && i != 3 ? APAGA : NARANJA); }
        else L_centro(80 * i, 80, 247, N[i], 1, alto ? APAGA : on[i] ? LILA : BLANCO);
        if (!alto || i == 3) Z_pon(80 * i, 236, 80, 36, A[i], G[i]);
    }
}
static uint32_t k_teclas(void) { return K_(K_(K_(K_(K_(K_(6 + idioma, P[P_SFIJO]), P[P_SPLIT]), (int32_t)X_vista & 4227), (R_onda.high - R_onda.low) * (int32_t)R_hay_onda), P[P_SVEL]), P[P_HOLD]); }

/* ---- dos VFO, a los lados ---- */
static void lados(void)
{
    char b[16];
    L_caja(0, 18, 480, 61, FONDO);
    otro(1, 19);
    hueca(170, 19, 66, modo_b(), 0x606060);
    rit(74, 21);
    L_dcha(234, 37, "A/B", 0, GRIS);
    L_cursiva = 4;
    if (P[P_HZB] > 0) { F_hz(b, (uint32_t)P[P_HZB]); L_dcha(228, 48, b, 4, P[P_SPLIT] > 0 ? LILA : OSCURA); }
    Dib_cifras(262, 48, R_hz, 4 | 16, CIFRA, CIFRA);
    L_cursiva = 0;
    Z_pon(0, 18, 238, 61, A_AB, 0);
    principal(241, 19); rxtx(241, 35);
    hueca(412, 19, 66, R_modo(), BLANCO); Z_pon(400, 18, 80, 17, A_VENT, V_MODO);
    puesto(286, 36); Z_pon(284, 34, 196, 12, A_HOJA, H_RX);
}
static void med_lados(void) { medidor(0, 79, 1); medidor(240, 79, 0); }
static void cajas(void)
{
    L_caja(168, 79, 72, 39, FONDO); L_caja(408, 79, 72, 39, FONDO);
    Pz_barras(170, 80, 68, 37); Z_pon(168, 79, 72, 39, A_VISTA, 2);
    Pz_filtro(410, 80, 69, 37, BLANCO, BLANCO); Z_pon(408, 79, 72, 39, A_VENT, V_DSP);
}

/* ---- uno solo: el medidor arriba, la frecuencia grande y la fila de ajustes ---- */
static void solo(void)
{
    L_caja(168, 18, 312, 61, FONDO); L_caja(0, 57, 168, 22, FONDO);
    principal(172, 19); rxtx(246, 19);
    hueca(412, 19, 66, R_modo(), BLANCO); Z_pon(400, 18, 80, 24, A_VENT, V_MODO);
    L_txt(6, 62, "A/B", 0, GRIS); rit(42, 62); Z_pon(0, 57, 190, 22, A_AB, 0);
    L_cursiva = 4;
    Dib_cifras(203, 40, R_hz, 3 | 16, CIFRA, CIFRA);
    L_cursiva = 0;
}
static void med_solo(void) { medidor(0, 18, 0); }
static void cel_solo(void) { L_caja(0, 79, 278, 39, FONDO); celdas(0, 80, 46, 37, 0); }
static void fil_solo(void) { L_caja(278, 79, 202, 39, FONDO); Pz_filtro(280, 80, 199, 37, BLANCO, BLANCO); Z_pon(278, 79, 202, 39, A_VENT, V_DSP); }

/* ---- dos en alto, sin espectro: cada uno con su medidor y su fila ---- */
static void alto_a(void)
{
    L_caja(168, 18, 312, 62, FONDO); L_caja(0, 18, 168, 17, FONDO); L_caja(0, 74, 168, 6, FONDO);
    principal(1, 19); rxtx(438, 36);
    rit(78, 21);
    hueca(412, 19, 66, R_modo(), BLANCO); Z_pon(400, 18, 80, 17, A_VENT, V_MODO);
    L_cursiva = 4;
    Dib_cifras(176, 36, R_hz, 3 | 16 | 32, CIFRA, CIFRA);
    L_cursiva = 0;
}
static void med_alto(void) { medidor(0, 35, 0); }
static void cel_alto(void) { celdas(0, 80, 46, 37, 0); L_caja(0, 117, 480, 1, 0x606060); }
static void fil_alto(void) { L_caja(276, 80, 204, 37, FONDO); Pz_filtro(280, 80, 199, 36, BLANCO, BLANCO); Z_pon(278, 79, 202, 38, A_VENT, V_DSP); }
static void alto_b(void)
{
    char b[24];
    L_caja(0, 118, 480, 118, FONDO);
    otro(1, 120);
    hueca(412, 120, 66, modo_b(), 0x606060);
    if (P[P_MODOB] >= 0) { memcpy(b, "FIL", 3); b[3] = (char)('0' + (P[P_MODOB] >> 16) % 10); b[4] = 0; L_dcha(404, 122, b, 0, GRIS); }
    L_cursiva = 4;
    if (P[P_HZB] > 0) { F_hz(b, (uint32_t)P[P_HZB]); L_dcha(462, 142, b, 4, P[P_SPLIT] > 0 ? CIFRA : OSCURA); }
    L_cursiva = 0;
    Z_pon(168, 118, 312, 72, A_AB, 0);
    medidor(0, 151, 1);
    celdas(0, 196, 46, 38, 1);
    L_marco(280, 196, 199, 38, 0x404840);
    L_txt(286, 200, T("RECIBE", "RECEIVE"), 0, GRIS); F_hz(b, (uint32_t)((int32_t)R_hz + (P[P_RIT] > 0 ? P[P_RITHZ] : 0))); L_dcha(472, 200, b, 0, BLANCO);
    L_txt(286, 217, T("TRANSMITE", "TRANSMIT"), 0, GRIS); F_hz(b, (uint32_t)((P[P_SPLIT] > 0 && P[P_HZB] > 0 ? P[P_HZB] : (int32_t)R_hz) + (P[P_DTX] > 0 ? P[P_RITHZ] : 0))); L_dcha(472, 217, b, 0, 0xF07060);
    Z_pon(278, 196, 202, 38, A_HOJA, H_SPLIT);
}
static uint32_t k_alto_b(void) { char b[16]; const int d = Pz_val(2, b); return K_(K_(K_(k_frente(), P[P_DTX]), P[P_PWR]), d != Pz_va(1) ? (int32_t)R_ms : d); }

static void onda(void) { Pz_onda(OY, 170, 236, 1); }
static void sonido(void) { Pz_sonido(170); }
#define ABAJO { 0, OY, 480, 118, onda, Pz_k_onda, 60 }, { 0, 170, 480, 66, sonido, Pz_k_sonido, 80 }, { 0, 236, 480, 36, teclas, k_teclas, 0 }
static const Zona_p Z[] = { { 0, 0, 480, 18, franja, k_franja, 0 }, { 0, 18, 480, 61, lados, k_frente, 0 }, { 0, 79, 480, 39, med_lados, k_medidores, 40 }, { 0, 79, 480, 39, cajas, Pz_k_filtro, 100 }, ABAJO };
static const Zona_p Z1[] = { { 0, 0, 480, 18, franja, k_franja, 0 }, { 0, 18, 480, 61, solo, k_frente, 0 }, { 0, 18, 168, 39, med_solo, k_medidores, 40 }, { 0, 79, 278, 39, cel_solo, k_celdas, 0 }, { 278, 79, 202, 39, fil_solo, Pz_k_filtro, 100 }, ABAJO };
static const Zona_p Z2[] = { { 0, 0, 480, 18, franja, k_franja, 0 }, { 0, 18, 480, 62, alto_a, k_frente, 0 }, { 0, 35, 168, 39, med_alto, k_medidores, 40 }, { 0, 80, 276, 38, cel_alto, k_celdas, 0 }, { 276, 80, 204, 37, fil_alto, Pz_k_filtro, 100 },
    { 0, 118, 480, 118, alto_b, k_alto_b, 40 }, { 0, 236, 480, 36, teclas, k_teclas, 0 } };
#define COLORES FONDO, 0xF0F0F0, LILA, 0x303232, 0x101214, 0x585C60
const Estilo ESTILO_Y = { "Y", Z, 7, OY, COLORES };
const Estilo ESTILO_Y1 = { "Y", Z1, 8, OY, COLORES };
const Estilo ESTILO_Y2 = { "Y", Z2, 7, OY, COLORES };
