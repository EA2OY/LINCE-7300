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
    static const Arco S = { 2, 14, 152, 27 }, W = { 2, 30, 142, 46 };
    char b[16];
    const int tx = P[P_TX] > 0, v = Pz_cae(0, Pz_uno());
    L_caja(0, 0, 161, 58 - DY, FONDO);
    if (tx) strcpy(F_num(b, M_w(P[P_PO])), " W"); else M_s(P[P_S], b);
    cabeza(1, 158, tx ? T("MEDIDOR PO", "PO METER") : T("MEDIDOR S", "S METER"), b);
    if (DY) {                                            /* EXPAND: una sola escala, la que toca */
        Pz_escala(0, &S, tx ? E_PO : E_S, BLANCO, LILA);
        Pz_aguja(0, &S, &S, v, 26);
    } else {
        Pz_escala(0, &S, E_S, tx ? 0x686868 : BLANCO, tx ? 0x383890 : LILA);
        Pz_escala(0, &W, E_PO, tx ? BLANCO : 0x686868, ROJO);
        Pz_aguja(0, &S, &W, v, 24);
    }
    Z_pon(0, 0, 161, 58 - DY, A_HOJA, H_MED);
}
static uint32_t k_medidor1(void) { return K_(K_(K_(1 + idioma, P[P_TX] > 0), Pz_uno()), Pz_uno() != Pz_va(0) ? (int32_t)R_ms : 0); }
static void medidor2(void)                               /* la escala elegida, con aguja; debajo, los numeros de las demas */
{
    static const Arco M = { 2, 28, 150, 27 };
    const uint32_t q = 2u + (X_vista >> 5 & 3u);
    char b[16], t[20];
    const int v = Pz_cae(1, Pz_dos(b)), vivo = P[P_TX] > 0 || q == E_VDD;
    L_caja(161, 0, 161, 58 - DY, FONDO);
    if (idioma) strcat(strcpy(t, Pz_nom(q)), " METER"); else strcat(strcpy(t, "MEDIDOR "), Pz_nom(q));
    cabeza(162, 158, t, b);
    Pz_escala(162, &M, q, vivo ? BLANCO : 0x787878, vivo ? 0xF05040 : 0x702820);
    if (vivo) Pz_aguja(162, &M, &M, v, 26);
    if (!DY)
        for (uint32_t k = 2, x = 166; k < 6u; k++) {
            if (k == q) continue;
            Pz_val(k, b);
            L_txt((int)x, 37, Pz_nom(k), 5, LILA); L_txt((int)x, 47, b, 5, b[0] == '-' ? 0x787878 : BLANCO);
            x += 52u;
        }
    Z_pon(161, 0, 161, 58 - DY, A_VENT, V_MED);
}
static uint32_t k_medidor2(void) { char b[16]; const int v = Pz_dos(b); uint32_t h = K_(K_(K_(K_(K_(K_(2 + idioma, (int32_t)X_vista & 96), P[P_TX] > 0 ? P[P_ID] : 0), P[P_TX] > 0 ? P[P_SWR] : 0), P[P_TX] > 0 ? P[P_ALC] : 0), M_vd(P[P_VD])), v != Pz_va(1) ? (int32_t)R_ms : v); for (const char *s = b; *s; s++) h = K_(h, *s); return h; }

/* ---- el filtro ---- */
static void paso(void)
{
    char b[16], f[12];
    F_ancho(f, R_hz_ancho());
    b[0] = (char)('0' + R_hora.hour / 10); b[1] = (char)('0' + R_hora.hour % 10); b[2] = ':'; b[3] = (char)('0' + R_hora.min / 10); b[4] = (char)('0' + R_hora.min % 10); b[5] = 0;
    L_caja(322, 0, 158, 96 - DY, FONDO);
    cabeza(323, 156, P[P_OVF] > 0 ? "OVF" : P[P_LOCK] > 0 ? "LOCK" : T("FILTRO", "FILTER"), b);
    if (P[P_OVF] > 0 || P[P_LOCK] > 0) { L_caja(323, 0, 60, 12, BARRA); L_txt(327, 1, P[P_OVF] > 0 ? "OVF" : "LOCK", 0, 0xF8A010); }
    const int dy = DY;
    if (P[P_RIT] > 0) { strcpy(b, "RIT "); F_num(b + 4, P[P_RITHZ]); L_dcha(476, (UNO ? 82 : 64) - dy, b, 0, 0xF8A010); }
    if (UNO) {                                           /* sin el VFO B, el filtro ocupa su sitio */
        Pz_filtro(326, 14, 150, 64 - dy, ROJO, LILA);
        Z_pon(322, 0, 158, 78 - dy, A_VENT, V_DSP);
        L_txt(328, 82 - dy, "A/B", 0, GRIS); Z_pon(322, 78 - dy, 158, 16, A_AB, 0);
        return;
    }
    Pz_filtro(326, 14, 150, 46 - dy, ROJO, LILA);
    Z_pon(322, 0, 158, 60 - dy, A_VENT, V_DSP);
    L_caja(326, 63 - dy, 1, 28, 0x303030);
    L_cursiva = 3; L_txt(332, 64 - dy, P[P_SPLIT] > 0 ? "SPLIT B" : "VFO B", 0, P[P_SPLIT] > 0 ? ROJO : GRIS); L_cursiva = 0;
    if (P[P_HZB] > 0) { F_hz(b, (uint32_t)P[P_HZB]); L_cursiva = 4; L_dcha(472, 78 - dy, b, 2, P[P_SPLIT] > 0 ? BLANCO : 0xA0A0A0); L_cursiva = 0; }
    Z_pon(326, 62 - dy, 154, 34, A_AB, 0);
}
static uint32_t k_paso(void) { return K_(K_(K_(K_(K_(K_(K_(K_(Pz_k_filtro(), (int32_t)X_vista & 128), P[P_HZB]), P[P_SPLIT]), P[P_RIT]), P[P_RITHZ]), R_hora.hour * 60 + R_hora.min), P[P_LOCK]), P[P_OVF]); }

/* ---- las frecuencias ---- */
static void caja_modo(int x, int w, int y, const char *t, uint32_t c) { L_redonda(x, y, w, 14, c, c, c); L_centro(x, w, y + 2, t, 0, 0x000000); }
static void vfo(void)                                    /* 38 filas: la cifra grande mide 36 */
{
    const int tx = P[P_TX] > 0, y = 58 - DY;
    L_caja(0, y, 322, 38, FONDO);
    if (tx) { L_redonda(1, y + 3, 50, 15, ROJO, 0xB01000, ROJO); L_centro(1, 50, y + 5, "TX", 0, BLANCO); }
    else { L_redonda(1, y + 3, 50, 15, 0x101010, 0x101010, 0x707070); L_centro(1, 50, y + 5, "VFO A", 5, BLANCO); }
    Z_pon(0, y, 54, 19, A_HOJA, H_BANDA);
    caja_modo(1, 50, y + 21, R_modo(), 0xF84010);
    Z_pon(0, y + 19, 54, 19, A_VENT, V_MODO);
    L_cursiva = 4;
    Dib_cifras(52, y + 1, R_hz, 3 | 16, BLANCO, BLANCO);
    L_cursiva = 0;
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
    const int y = 96 - DY;
    L_deg(0, y, 480, 22, 0x282828, 0x101010);
    for (int i = 0; i < 7; i++) {
        const int x = 480 * i / 7, w = 480 * (i + 1) / 7 - x;
        if (i) L_caja(x, y + 1, 1, 20, 0x000000);
        L_centro(x, w, y + 1, M[i].t, 5, 0xF85038);
        L_centro(x, w, y + 11, M[i].v, 0, BLANCO);
        Z_pon(x, y, w, 22, M[i].a, M[i].g);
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
static void onda(void) { Pz_onda(OY - DY, 186, 244, 0); }
static void sonido(void) { Pz_sonido(186); }

static void teclas(void)
{
    const char *const N[7] = { Pz_centro(), "SPAN", "3D", "MULTI", "EXPAND", "HOLD", "FUNC" };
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

static const Zona_p Z[] = { { 0, 0, 161, 58, medidor1, k_medidor1, 40 }, { 161, 0, 161, 58, medidor2, k_medidor2, 40 }, { 322, 0, 158, 96, paso, k_paso, 100 }, { 0, 58, 322, 38, vfo, k_vfo, 0 }, { 0, 96, 480, 22, fila, k_fila, 0 },
    { 0, OY, 480, 126, onda, Pz_k_onda, 33 }, { 0, 186, 480, 58, sonido, Pz_k_sonido, 80 }, { 0, 244, 480, 28, teclas, k_teclas, 0 } };
static const Zona_p ZG[] = { { 0, 0, 161, 32, medidor1, k_medidor1, 40 }, { 161, 0, 161, 32, medidor2, k_medidor2, 40 }, { 322, 0, 158, 70, paso, k_paso, 100 }, { 0, 32, 322, 38, vfo, k_vfo, 0 }, { 0, 70, 480, 22, fila, k_fila, 0 },
    { 0, OY - 26, 480, 152, onda, Pz_k_onda, 33 }, { 0, 186, 480, 58, sonido, Pz_k_sonido, 80 }, { 0, 244, 480, 28, teclas, k_teclas, 0 } };
const Estilo ESTILO_X = { "X", Z, 8, OY, FONDO, BLANCO, LILA, 0x303030, 0x101010, 0x606060 };
const Estilo ESTILO_XG = { "X", ZG, 8, OY - 26, FONDO, BLANCO, LILA, 0x303030, 0x101010, 0x606060 };
