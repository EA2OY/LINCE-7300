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
    L_deg(0, 0, 480, 22, 0x404242, 0x202222);
    b[0] = (char)('0' + R_hora.hour / 10); b[1] = (char)('0' + R_hora.hour % 10); b[2] = ':'; b[3] = (char)('0' + R_hora.min / 10); b[4] = (char)('0' + R_hora.min % 10); b[5] = 0;
    L_txt(6, 5, b, 0, BLANCO);
    if (P[P_VD] >= 0) { Pz_dec1(b, M_vd(P[P_VD]), " V"); L_txt(44, 5, b, 0, 0x60D870); }
    const struct { const char *t; int on; uint32_t c; } F[7] = { { "OVF", P[P_OVF] > 0, 0xF84030 }, { "LOCK", P[P_LOCK] > 0, NARANJA }, { "VOX", P[P_VOX] > 0, BLANCO }, { "PROC", P[P_COMP] > 0, BLANCO }, { "MONI", P[P_MON] > 0, BLANCO }, { "TUNE", P[P_TUNER] > 0, BLANCO },
        { "BK-IN", P[P_BK] > 0 && (P[P_MODO] == 3 || P[P_MODO] == 7), BLANCO } };
    for (int i = 0, x = 92; i < 7; i++) if (F[i].on && x + L_ancho(F[i].t, 0) < 286) x = L_txt(x, 5, F[i].t, 0, F[i].c) + 6;
    /* los botones ocupan toda la franja, y el dedo tiene tres filas mas por debajo */
    L_redonda(290, 1, 54, 20, 0x303436, 0x101214, 0x909090); L_centro(290, 54, 5, T("BANDA", "BAND"), 0, BLANCO); Z_pon(284, 0, 62, 25, A_HOJA, H_BANDA);
    L_redonda(347, 1, 48, 20, 0x303436, 0x101214, 0x909090); L_centro(347, 48, 5, "FUNC", 0, BLANCO); Z_pon(346, 0, 51, 25, A_HOJA, H_MENU);
    L_redonda(398, 1, 81, 20, 0x181818, 0x101010, 0xC0C0C0); L_centro(398, 81, 5, V_nombre(), 0, NARANJA); Z_pon(397, 0, 83, 25, A_NIV, (int)V_niv);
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
static void principal(int x, int y) { chapa(x, y, 38, "MAIN", LILA); }
static void otro(int x, int y)
{
    chapa(x, y, 32, "SUB", 0x404880);
    if (P[P_SPLIT] > 0) chapa(x + 35, y, 34, "TX", P[P_TX] > 0 ? ROJO : 0x902028);
}
static const char *modo_b(void) { const int32_t m = P[P_MODOB]; return m < 0 ? "---" : R_modo_de(m & 255, m >> 8 & 1); }
static void rit(int x, int y) { char b[16]; if (P[P_RIT] > 0) { strcpy(b, "RIT "); F_num(b + 4, P[P_RITHZ]); L_txt(x, y, b, 0, NARANJA); } }
static void puesto(int x, int y, int fin)                /* solo lo que esta puesto */
{
    const int32_t pre = P[P_PRE];
    const char *const F[5] = { P[P_ATT] > 0 ? "ATT" : 0, pre == 2 ? "AMP2" : pre == 1 ? "AMP1" : 0, P[P_NB] > 0 ? "NB" : 0, P[P_NR] > 0 ? "NR" : 0, P[P_ANF] > 0 || P[P_MN] > 0 ? "NCH" : 0 };
    for (int i = 0; i < 5; i++) if (F[i] && x + L_ancho(F[i], 5) <= fin) x = L_txt(x, y, F[i], 5, 0xD0D4D8) + 4;
}
static uint32_t k_frente(void)
{
    static const uint8_t K[] = { P_MODO, P_DATA, P_ATT, P_PRE, P_AGC, P_NB, P_NR, P_ANF, P_MN, P_TX, P_SPLIT, P_RIT, P_RITHZ, P_HZB, P_MODOB };
    uint32_t h = K_(1 + idioma, (int32_t)R_hz);
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}

/* ---- el medidor: la S y, debajo, la escala que se elija. 46 filas desde y ---- */
static void barra(int x, int y, const char *t, int32_t v)
{
    if (v > 255) v = 255;
    L_txt(x, y - 5, t, 5, 0xC0C4C8);
    L_caja(x + 28, y - 1, 136, 3, 0x401014);
    if (v > 0) L_caja(x + 28, y - 1, (int)v * 136 / 255, 3, ROJO);
}
#define M_ALTO 46
static void medidor(int ox, int y, int sub)
{
    const uint32_t q = sub ? 2u : (X_vista >> 8 & 7u) % 6u;
    const int tx = P[P_TX] > 0, vivo = tx || q == 3u;
    const Arco A = { 2, 15, 159, (int16_t)(y + 14) }, W = { 2, 30, 150, (int16_t)(y + 32) };
    char b[16];
    const int s = Pz_cae(sub ? 1 : 0, sub ? Pz_val(2, b) : tx ? Pz_val(q, b) : Pz_uno());
    const uint32_t c = sub || tx ? 0x686868 : BLANCO, w = (sub ? tx : vivo) ? BLANCO : 0x686868;
    L_caja(ox, y, 168, M_ALTO, FONDO);
    Pz_escala(ox, &A, E_S, c, sub || tx ? 0x383E70 : LILA);
    if (!sub && !tx && X_vista & 8192u && q != 3u) { M_s(P[P_S], b); L_centro(ox, 168, y + 24, b, 1, BLANCO); }
    else Pz_escala(ox, &W, q, w, (sub ? tx : vivo) ? 0xF05040 : 0x602820);
    if (!sub || tx) Pz_aguja(ox, &A, !sub && !tx && X_vista & 8192u && q != 3u ? &A : &W, s, 24);
    barra(ox + 2, y + 43, sub ? "PWR" : "VOL", P[sub ? P_PWR : P_AF]);
    if (sub) Z_pon(ox, y, 168, M_ALTO, A_HOJA, H_MED); else Z_pon(ox, y, 168, M_ALTO, A_VENT, V_MED);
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
    const int alto = Est_de() == &ESTILO_Y2;            /* sin espectro, sus teclas se apagan */
    const char *const N[6] = { "D-MODE", "3D", "MULTI", T("PANTALLA", "DISP"), "SPAN", "SPEED" }, *const V[6] = { Pz_centro(), 0, 0, alto ? T("EN ALTO", "UP/DOWN") : X_vista & 128u ? "1 VFO" : "2 VFO", R_hay_onda ? s : "--", v };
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
static void ajeno(int x)                                 /* la frecuencia del otro, acabada en x */
{
    char b[16];
    if (P[P_HZB] <= 0) return;
    F_hz(b, (uint32_t)P[P_HZB]);
    L_cursiva = 4; L_dcha(x, 42, b, 4, P[P_SPLIT] > 0 ? LILA : OSCURA); L_cursiva = 0;
}
static void lados(void)
{
    L_caja(0, 22, 480, 50, FONDO);
    L_caja(238, 26, 1, 44, 0x303438);
    otro(1, 25);
    hueca(170, 25, 64, modo_b(), 0x606060);
    rit(P[P_SPLIT] > 0 ? 76 : 40, 27);
    if (P[P_RIT] <= 0) L_txt(P[P_SPLIT] > 0 ? 76 : 40, 27, "A/B", 0, GRIS);
    ajeno(226);
    L_cursiva = 4;
    Dib_cifras(260, 42, R_hz, 4 | 16, CIFRA, CIFRA);
    L_cursiva = 0;
    Z_pon(0, 25, 238, 47, A_AB, 0);
    principal(242, 25); rxtx(282, 25);
    puesto(326, 27, 411);
    hueca(414, 25, 64, R_modo(), BLANCO);
    Z_pon(242, 25, 170, 15, A_HOJA, H_RX); Z_pon(412, 25, 68, 17, A_VENT, V_MODO);
}
static void med_lados(void) { medidor(0, 72, 1); medidor(240, 72, 0); }
static void cajas(void)
{
    L_caja(168, 72, 72, 46, FONDO); L_caja(408, 72, 72, 46, FONDO);
    Pz_barras(170, 74, 66, 42); Z_pon(168, 72, 72, 46, A_VISTA, 2);
    Pz_filtro(410, 74, 69, 42, BLANCO, BLANCO); Z_pon(408, 72, 72, 46, A_VENT, V_DSP);
}

/* ---- uno solo: el medidor a la izquierda, la frecuencia grande y la fila de ajustes ---- */
static void solo(void)
{
    L_caja(168, 22, 312, 58, FONDO); L_caja(0, 22, 168, 3, FONDO); L_caja(0, 71, 168, 9, FONDO);
    principal(174, 25); rxtx(215, 25);
    hueca(260, 25, 34, "A/B", 0x606060); Z_pon(256, 25, 42, 17, A_AB, 0);
    if (P[P_RIT] > 0) rit(302, 27); else puesto(302, 27, 411);
    hueca(414, 25, 64, R_modo(), BLANCO); Z_pon(400, 25, 80, 17, A_VENT, V_MODO);
    L_cursiva = 4;
    Dib_cifras(203, 42, R_hz, 3 | 16, CIFRA, CIFRA);
    L_cursiva = 0;
}
static void med_solo(void) { medidor(0, 25, 0); }
static void cel_solo(void) { L_caja(0, 80, 278, 38, FONDO); celdas(0, 80, 46, 37, 0); }
static void fil_solo(void) { L_caja(278, 80, 202, 38, FONDO); Pz_filtro(280, 80, 199, 37, BLANCO, BLANCO); Z_pon(278, 80, 202, 38, A_VENT, V_DSP); }

/* ---- dos en alto, sin espectro: cada uno con su medidor y su fila ---- */
static void med_alto(void) { medidor(0, 25, 0); }
static void cel_alto(void) { celdas(0, 80, 46, 37, 0); L_caja(0, 117, 480, 1, 0x606060); }
static void fil_alto(void) { L_caja(276, 80, 204, 37, FONDO); Pz_filtro(280, 80, 199, 36, BLANCO, BLANCO); Z_pon(278, 80, 202, 38, A_VENT, V_DSP); }
static void alto_b(void)
{
    char b[24];
    L_caja(0, 118, 480, 118, FONDO);
    otro(174, 122);
    hueca(414, 122, 64, modo_b(), 0x606060);
    if (P[P_MODOB] >= 0) { memcpy(b, "FIL", 3); b[3] = (char)('0' + (P[P_MODOB] >> 16) % 10); b[4] = 0; L_dcha(406, 124, b, 0, GRIS); }
    L_cursiva = 4;
    if (P[P_HZB] > 0) { F_hz(b, (uint32_t)P[P_HZB]); L_dcha(462, 146, b, 3, P[P_SPLIT] > 0 ? CIFRA : OSCURA); }
    L_cursiva = 0;
    Z_pon(168, 118, 312, 72, A_AB, 0);
    medidor(0, 134, 1);
    celdas(0, 196, 46, 38, 1);
    L_marco(280, 196, 199, 38, 0x404840);
    L_txt(286, 200, T("RECIBE", "RECEIVE"), 0, GRIS); F_hz(b, (uint32_t)((int32_t)R_hz + (P[P_RIT] > 0 ? P[P_RITHZ] : 0))); L_dcha(472, 200, b, 0, BLANCO);
    L_txt(286, 217, T("TRANSMITE", "TRANSMIT"), 0, GRIS); F_hz(b, (uint32_t)((P[P_SPLIT] > 0 && P[P_HZB] > 0 ? P[P_HZB] : (int32_t)R_hz) + (P[P_DTX] > 0 ? P[P_RITHZ] : 0))); L_dcha(472, 217, b, 0, 0xF07060);
    Z_pon(278, 196, 202, 38, A_HOJA, H_SPLIT);
}
static uint32_t k_alto_b(void) { char b[16]; const int d = Pz_val(2, b); return K_(K_(K_(k_frente(), P[P_DTX]), P[P_PWR]), d != Pz_va(1) ? (int32_t)R_ms : d); }

#define MU 178                                          /* donde empieza el sonido, con MULTI */
static void onda(void) { Pz_onda(OY, MU, 236, 1); }
static void sonido(void) { Pz_sonido(MU); }
#define ABAJO { 0, OY, 480, 118, onda, Pz_k_onda, 33 }, { 0, MU, 480, 58, sonido, Pz_k_sonido, 80 }, { 0, 236, 480, 36, teclas, k_teclas, 0 }
static const Zona_p Z[] = { { 0, 0, 480, 22, franja, k_franja, 0 }, { 0, 22, 480, 50, lados, k_frente, 0 }, { 0, 72, 480, 46, med_lados, k_medidores, 40 }, { 0, 72, 480, 46, cajas, Pz_k_filtro, 100 }, ABAJO };
static const Zona_p Z1[] = { { 0, 0, 480, 22, franja, k_franja, 0 }, { 0, 22, 480, 58, solo, k_frente, 0 }, { 0, 25, 168, 46, med_solo, k_medidores, 40 }, { 0, 80, 278, 38, cel_solo, k_celdas, 0 }, { 278, 80, 202, 38, fil_solo, Pz_k_filtro, 100 }, ABAJO };
static const Zona_p Z2[] = { { 0, 0, 480, 22, franja, k_franja, 0 }, { 0, 22, 480, 58, solo, k_frente, 0 }, { 0, 25, 168, 46, med_alto, k_medidores, 40 }, { 0, 80, 276, 38, cel_alto, k_celdas, 0 }, { 276, 80, 204, 37, fil_alto, Pz_k_filtro, 100 },
    { 0, 118, 480, 118, alto_b, k_alto_b, 40 }, { 0, 236, 480, 36, teclas, k_teclas, 0 } };
#define COLORES FONDO, 0xF0F0F0, LILA, 0x303232, 0x101214, 0x585C60
const Estilo ESTILO_Y = { "Y", Z, 7, OY, COLORES };
const Estilo ESTILO_Y1 = { "Y", Z1, 8, OY, COLORES };
const Estilo ESTILO_Y2 = { "Y", Z2, 7, OY, COLORES };
