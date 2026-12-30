/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ANTENA, las pantallas. Se pintan en el hilo; aqui no se cambia nada */
#include <string.h>
#include "antena.h"
#define FONDO  0x0A0E14u
#define PANEL  0x141B24u
#define RAYA   0x2A3644u
#define TEXTO  0xF0F4F8u
#define GRIS   0x93A1B0u
#define VERDE  0x34C66Cu
#define AMBAR  0xF0AE2Cu
#define ROJO   0xEC4848u
#define CLARO  0x4FD8E8u
#define VIOLETA 0xB090F0u
/* el hilo dibuja mientras ui.tick mide: se mira una copia, siempre con su numero de puntos */
static Medida vm, vo;
void Foto(void) { vm = med; vo = otra; if (vm.n > N_PUN) vm.n = 0; if (vo.n > N_PUN) vo.n = 0; }
#define med vm
#define otra vo
static uint32_t de_roe(uint32_t r) { return r <= 150u ? VERDE : r <= 300u ? AMBAR : ROJO; }
static char *P(char *b, const char *s) { while (*s) *b++ = *s++; *b = 0; return b; }

static void boton(int x, int y, int w, int h, const char *t, const char *v, uint32_t cv, int a, int g)
{
    L_redonda(x, y, w, h, 0x2A3644, 0x1A222C, 0x46566A);
    if (v) { L_centro(x, w, y + 4, t, 0, GRIS); L_centro(x, w, y + h - L_alto(1) - 3, v, 1, cv); }
    else L_centro(x, w, y + (h - L_alto(1)) / 2, t, 1, cv);
    if (a) Z_pon(x, y, w, h, a, g);
}
static void fuerte(int x, int y, int w, int h, const char *t, uint32_t a, uint32_t b, int ac)
{
    L_redonda(x, y, w, h, a, b, L_mezcla(a, 0xFFFFFF, 6));
    L_centro(x, w, y + (h - L_alto(1)) / 2, t, 1, 0xFFFFFF);
    Z_pon(x, y, w, h, ac, 0);
}
static void pestanas(void)
{
    const char *const N[6] = { T("BANDA", "BAND"), T("TODAS", "ALL"), T("AJUSTE", "ADJUST"), T("DATOS", "DATA"), T("TARJETA", "CARD"), T("OPCIONES", "OPTIONS") };
    const uint32_t v = vista == V_ELIGE ? V_BANDA : vista == V_PLAN ? volver : vista == V_MEDID ? V_OPC : vista;
    L_caja(0, 0, LW, 27, PANEL);
    for (int i = 0; i < 6; i++) {
        const int si = v == (uint32_t)i;
        if (si) { L_caja(80 * i, 0, 80, 27, 0x1E3A4C); L_caja(80 * i, 25, 80, 2, CLARO); }
        L_centro(80 * i, 80, 6, N[i], 0, si ? TEXTO : GRIS);
        Z_pon(80 * i, 0, 80, 35, A_VISTA, i);
    }
}
static const char *por_que(uint32_t f)
{
    switch (f) {
    case FIN_PARADO: return T("Parado.", "Stopped.");
    case FIN_ROE: return T("Parado: la ROE pasa del corte.", "Stopped: SWR above the limit.");
    case FIN_SINPOT: return T("Parado: no sale potencia. Mira el cable.", "Stopped: no power out. Check the cable.");
    case FIN_MUCHA: return T("Parado: sale más potencia de la pedida.", "Stopped: more power than requested.");
    case FIN_TEMP: return T("Parado: la radio está caliente. Espera.", "Stopped: the radio is hot. Wait.");
    case FIN_RADIO: return T("Parado: la radio no contesta.", "Stopped: the radio does not answer.");
    case FIN_SD: return T("No puedo escribir en la SD. No he emitido.", "Cannot write to the SD. No transmission.");
    case FIN_VOZ: return T("No pude preparar la memoria de voz.", "Cannot prepare the voice memory.");
    case FIN_FREC: return T("Parado: la radio no va a esa frecuencia.", "Stopped: cannot tune that frequency.");
    case FIN_TIEMPO: return T("Parado: la emisión duraba demasiado.", "Stopped: transmission too long.");
    case FIN_DEVUELTO: return T("He devuelto los ajustes de un corte de luz.", "Settings restored after a power cut.");
    case FIN_OCUPADO: return T("Todo ocupado, o ruido de más de S9. No he emitido.", "All busy, or noise above S9. No transmission.");
    case FIN_TX: return voz_fin == IC_TX_E_INHIBIT ? T("La radio no deja transmitir ahí.", "The radio does not transmit there.") : T("Parado: se cortó la transmisión.", "Stopped: transmission cut.");
    default: return "";
    }
}
/* lo que hay entre el dibujo y los botones: midiendo, o como acabo */
static void estado(int y)
{
    char b[64], *p;
    if (M_mal) { L_txt(8, y, T("No pude devolver todos los ajustes. Míralos.", "Some settings were not restored. Check."), 0, ROJO); return; }
    const char *s = por_que(M_fin);
    if (*s) { L_txt(8, y, s, 0, M_fin == FIN_PARADO || M_fin == FIN_DEVUELTO ? GRIS : AMBAR); return; }
    if (vista == V_BANDA && med.si) {
        p = P(b, T("Emitió ", "On air ")); p = F_dec(p, (int32_t)(M_aire / 100u)); p = P(p, " s,  "); p = F_num(p, med.w); P(p, " W");
        if (M_fin == FIN_BIEN) L_txt(8, y, b, 0, GRIS);
        uint32_t oc = 0;
        for (uint32_t i = 0; i < med.n; i++) oc += med.p[i].st == P_OCUPADA;
        if (oc) { p = F_num(b, oc); P(p, T(" ocupados, sin medir", " busy, not measured")); L_dcha(342, y, b, 0, AMBAR); }
    }
}
static void barra_emite(void)
{
    char b[48], *p;
    const int en = M_fase == F_EMITE;
    L_redonda(4, 228, 472, 41, en ? 0xC03030 : 0x7A2A2A, en ? 0x801818 : 0x4A1818, 0xF08080);
    const uint32_t n = M_n ? M_n : 1u;
    L_caja(10, 262, (int)(460u * (M_i < n ? M_i : n) / n), 3, 0xFFB0A0);
    p = P(b, M_fase >= F_DEVUELVE ? T("DEVOLVIENDO LOS AJUSTES", "RESTORING THE SETTINGS") : M_fase < F_AFINA ? T("PREPARANDO", "GETTING READY") : en ? T("EMITE  ", "ON AIR  ") : T("ESPERA  ", "WAIT  "));
    if (M_fase >= F_AFINA && M_fase < F_DEVUELVE && M_i < N_PUN) { p = F_mhz(p, M_p[M_i].hz); p = P(p, "   "); p = F_num(p, M_w); P(p, " W"); }
    L_txt(16, 239, b, 1, 0xFFFFFF);
    if (M_fase < F_DEVUELVE) L_dcha(464, 239, T("TOCA PARA PARAR", "TOUCH TO STOP"), 1, 0xFFE0C0);
}

/* ---- la curva ---- */
static int y_de(uint32_t r)                              /* ROE x 100 a filas: 1 abajo, 10 arriba */
{
    static const uint16_t R[7] = { 100, 150, 200, 300, 500, 1000, 1001 }, F[7] = { 0, 28, 52, 88, 124, 164, 164 };
    if (r >= 1000u) return GY + GA - 166;
    uint32_t i = 0;
    while (r > R[i + 1u]) i++;
    return GY + GA - 1 - (int)(F[i] + (r - R[i]) * (uint32_t)(F[i + 1u] - F[i]) / (uint32_t)(R[i + 1u] - R[i]));
}
static int x_de(const Medida *m, uint32_t hz)
{
    const uint32_t a = m->p[0].hz, b = m->p[m->n - 1u].hz;
    return b <= a || hz < a || hz > b ? -1 : GX + (int)((uint64_t)(hz - a) * (GW - 1u) / (b - a));
}
static void curva(const Medida *m, const Medida *eje, uint32_t color, int g)
{
    const uint32_t a = eje->p[0].hz, b = eje->p[eje->n - 1u].hz;
    int ax = -1, ay = 0;
    if (!m->n || b <= a) return;
    for (int i = 0; i < GW; i = i + 3 >= GW && i < GW - 1 ? GW - 1 : i + 3) {
        const uint32_t r = Rho_en(m, a + (uint32_t)((uint64_t)(b - a) * (uint32_t)i / (GW - 1)));
        if (r == SIN_RHO) { ax = -1; continue; }
        const int x = (GX + i) * 16 + 8, y = y_de(roe(r)) * 16 + 8;
        if (ax >= 0) L_linea(ax, ay, x, y, g, color);
        ax = x; ay = y;
    }
}
static void bloque(int y, int h, const char *t, uint32_t c) { L_caja(348, y, 128, h, PANEL); L_caja(348, y, 3, h, c); L_txt(356, y + 3, t, 0, GRIS); }
static void v_banda(void)
{
    static const uint16_t R[6] = { 100, 150, 200, 300, 500, 1000 };
    static const char *const N[6] = { "1", "1.5", "2", "3", "5", "10" };
    char b[40], *p;
    uint32_t h = 0, r = 0;
    L_caja(GX, GY, GW, GA, 0x24161A);                    /* las zonas: mal, regular, bien */
    L_caja(GX, y_de(300), GW, GY + GA - y_de(300), 0x282214);
    L_caja(GX, y_de(150), GW, GY + GA - y_de(150), 0x12281C);
    for (int i = 0; i < 6; i++) { const int y = y_de(R[i]); L_caja(GX, y, GW, 1, i == 2 ? 0x5A6878 : RAYA); L_dcha(GX - 4, y - (i ? 5 : 9), N[i], 0, i == 2 ? TEXTO : GRIS); }
    for (int i = 1; i < 4; i++) L_caja(GX + GW * i / 4, GY, 1, GA, RAYA);
    const Medida *const m = &med;
    if (m->n) {
        const uint32_t a = m->p[0].hz, z = m->p[m->n - 1u].hz;
        F_mhz(b, a); L_txt(GX, 205, b, 0, GRIS);
        F_mhz(b, a / 2u + z / 2u); L_centro(GX, GW, 205, b, 0, GRIS);
        F_mhz(b, z); L_dcha(GX + GW, 205, b, 0, GRIS);
        if (otra.si) curva(&otra, m, 0x8A93A0, 20);
        const int lado = m->n > 21u ? 2 : 3;
        for (uint32_t i = 0; i < m->n; i++) {
            const int x = x_de(m, m->p[i].hz);
            if (m->p[i].st == P_OCUPADA) L_txt(x - 3, GY + 3, "x", 0, AMBAR);
            else if (m->p[i].st != P_BIEN) L_caja(x, GY + GA - 4, 1, 4, 0x6A7888);
        }
        curva(m, m, CLARO, 36);
        for (uint32_t i = 0; i < m->n; i++)
            if (m->p[i].st == P_BIEN) { const int x = x_de(m, m->p[i].hz), y = y_de(roe(m->p[i].rho)); L_caja(x - lado / 2, y - lado / 2, lado, lado, 0xFFFFFF); }
    }
    const int hay = Minimo(m, &h, &r);
    if (hay) {
        const int x = x_de(m, h), y = y_de(roe(r));
        for (int k = 0; k < 6; k++) if (y + 4 + k < GY + GA) L_caja(x - k, y + 4 + k, 2 * k + 1, 1, VERDE);
    }
    for (uint32_t k = 0; k < 2u; k++) {
        const int x = m->n ? x_de(m, marca[k]) : -1;
        const uint32_t c = k ? VIOLETA : AMBAR;
        if (x < 0) continue;
        L_caja(x, GY, 1, GA, c);
        const int xl = x > GX + GW - 13 ? x - 12 : x;
        L_caja(xl, GY + (k ? 14 : 0), 13, 13, c);
        L_centro(xl, 13, GY + (k ? 15 : 1), k ? "B" : "A", 0, 0x101010);
    }
    L_marco(GX, GY, GW, GA, 0x46566A);
    if (m->n) Z_pon(GX - 8, GY, GW + 16, GA + 8, A_CURVA, 0);
    else { L_centro(GX, GW, 100, T("Toca MEDIR para empezar", "Touch MEASURE to start"), 1, TEXTO); L_centro(GX, GW, 122, T("Antes de emitir pregunta", "It asks before it transmits"), 0, GRIS); }
    /* a la derecha */
    bloque(28, 56, T("MÍNIMO", "MINIMUM"), VERDE);
    if (hay) {
        F_roe(b, roe(r)); L_txt(356, 46, b, 2, de_roe(roe(r)));
        F_mhz(b, h); L_dcha(472, 47, b, 1, TEXTO);
        L_txt(356, 69, hay == 2 ? T("está más allá", "it is further out") : "", 0, AMBAR);
        if (hay == 1) { p = F_dec(b, Retorno(r)); P(p, T(" dB retorno", " dB return")); L_txt(356, 69, b, 0, GRIS); }
    } else L_txt(356, 46, "--", 1, GRIS);
    bloque(88, 42, T("POR DEBAJO DE 2", "BELOW 2"), CLARO);
    if (hay) {
        int ab = 0;
        const uint32_t w = Ancho(m, 200, &ab);
        if (!w && !ab) P(b, T("nada", "none"));
        else { p = b; if (ab) p = P(p, "> "); p = F_num(p, w / 1000u); P(p, " kHz"); }
        L_txt(356, 106, b, 1, TEXTO);
    } else L_txt(356, 106, "--", 1, GRIS);
    for (uint32_t k = 0; k < 2u; k++) {
        const int y = 134 + 43 * (int)k;
        const uint32_t c = k ? VIOLETA : AMBAR, rr = m->n ? Rho_en(m, marca[k]) : SIN_RHO;
        bloque(y, 40, "", c);
        if (marca_sel == k) L_marco(348, y, 128, 40, c);
        L_txt(356, y + 4, k ? "B" : "A", 1, c);
        if (m->n && marca[k]) { F_mhz(b, marca[k]); L_dcha(472, y + 4, b, 1, TEXTO); }
        if (rr != SIN_RHO) { p = P(b, T("ROE ", "SWR ")); F_roe(p, roe(rr)); L_txt(356, y + 23, b, 1, de_roe(roe(rr))); }
        else L_txt(356, y + 23, "--", 1, GRIS);
        Z_pon(348, y, 128, 42, A_COL, (int)(100 + k));
    }
    if (M_fase) { barra_emite(); return; }
    estado(216);
    P(P(b, cfg.banda < N_BAN ? BAN[cfg.banda].n : T("DIAL", "DIAL")), cfg.banda < N_BAN ? " m" : "");
    boton(4, 231, 76, 39, T("BANDA", "BAND"), b, TEXTO, A_ELIGE, 0);
    static const uint16_t AN[8] = { 0, 25, 50, 100, 200, 500, 1000, 2000 };
    if (!cfg.ancho) P(b, cfg.banda < N_BAN ? T("TODA", "WHOLE") : "100 k"); else P(F_num(b, AN[cfg.ancho & 7u]), " k");
    boton(83, 231, 76, 39, T("TRAMO", "SPAN"), b, TEXTO, A_ANCHO, 0);
    static const uint8_t NP[4] = { 9, 15, 21, 31 };
    F_num(b, NP[cfg.np & 3u]);
    boton(162, 231, 70, 39, T("PUNTOS", "POINTS"), b, TEXTO, A_PUNTOS, 0);
    P(F_num(b, M_vatios()), " W");
    boton(235, 231, 70, 39, T("POTENCIA", "POWER"), b, M_vatios() > 10u ? AMBAR : TEXTO, A_W, 0);
    if (otra.si) boton(308, 231, 66, 39, T("COMPARA", "COMPARE"), T("QUITAR", "CLEAR"), 0xB0BAC6, A_QUITA, 0);
    fuerte(otra.si ? 378 : 312, 231, otra.si ? 98 : 164, 39, T("MEDIR", "MEASURE"), 0x2C9A5C, 0x1A6A3C, A_MEDIR);
}

/* ---- todas las bandas ---- */
static void v_todas(void)
{
    char b[24];
    const int base = 190;
    static const uint16_t R[4] = { 150, 200, 300, 1000 };
    static const char *const N[4] = { "1.5", "2", "3", "10" };
    const int dice = !eligiendo && !M_fase && (M_mal || *por_que(M_fin));
    if (dice) estado(30);
    else L_txt(8, 30, eligiendo ? T("Toca las bandas que quieres medir", "Touch the bands that you want to measure") : T("Toca una banda para verla entera", "Touch a band to see it whole"), 0, GRIS);
    for (int i = 0; i < 4; i++) { const int y = base - (y_de(100) - y_de(R[i])) * 3 / 4; L_caja(26, y, 450, 1, i == 1 ? 0x5A6878 : RAYA); L_dcha(22, y - 5, N[i], 0, GRIS); }
    for (uint32_t i = 0; i < N_BAN; i++) {
        const int x = 28 + 37 * (int)i;
        const uint32_t si = ((uint32_t)cfg.todas_l | (uint32_t)cfg.todas_h << 8) >> i & 1u;
        const Mejor *t = &tod[i];
        if (eligiendo && si) L_caja(x, 46, 35, base + 34 - 46, 0x1E3A4C);
        if (t->st == P_BIEN) {
            const uint32_t r = roe(t->rho), c = de_roe(r);
            int h = (y_de(100) - y_de(r)) * 3 / 4;
            if (h < 3) h = 3;
            L_deg(x + 4, base - h, 27, h, c, L_mezcla(c, FONDO, 9));
            F_roe(b, r);
            L_centro(x - 1, 37, base - h - 14, b, 0, TEXTO);
        } else L_centro(x, 35, base - 16, t->st == P_OCUPADA ? "x" : t->st == P_NEGADA ? "NO" : "-", 1, t->st == P_OCUPADA ? AMBAR : 0x5A6878);
        L_centro(x, 35, base + 4, BAN[i].n, 1, si ? TEXTO : 0x5A6878);
        if (t->st == P_BIEN) { F_mhz(b, t->hz); b[4] = 0; L_centro(x - 1, 37, base + 21, b, 0, GRIS); }
        Z_pon(x - 1, 46, 37, base + 34 - 46, A_COL, (int)i);
    }
    L_caja(26, base, 450, 1, 0x8090A0);
    if (M_fase) { barra_emite(); return; }
    boton(4, 231, 130, 39, T("BANDAS", "BANDS"), eligiendo ? T("LISTO", "DONE") : T("ELEGIR", "CHOOSE"), eligiendo ? CLARO : TEXTO, A_BANDAS, 0);
    P(F_num(b, M_vatios()), " W");
    boton(138, 231, 130, 39, T("POTENCIA", "POWER"), b, M_vatios() > 10u ? AMBAR : TEXTO, A_W, 0);
    fuerte(312, 231, 164, 39, T("MEDIR", "MEASURE"), 0x2C9A5C, 0x1A6A3C, A_MEDIR);
}

/* ---- ajuste ---- */
static void v_ajuste(void)
{
    char b[64], *p;
    const uint32_t r = his_n ? his[(his_n - 1u) % N_HIS] : SIN_RHO;
    L_caja(4, 28, 232, 104, PANEL);
    L_txt(12, 32, T("ROE", "SWR"), 1, GRIS);
    F_mhz(b, obj_hz); L_dcha(228, 32, b, 1, TEXTO);
    if (r != SIN_RHO) { F_roe(b, roe(r)); L_centro(4, 232, 54, b, 3, de_roe(roe(r))); } else L_centro(4, 232, 70, "--", 1, GRIS);
    const int n = 224;                                   /* la barra: 1, 1,5, 2, 3, 5, 10 */
    for (int i = 0; i < n; i += 4) {
        const uint32_t v = (uint32_t)i * 166u / (uint32_t)n, lim = r == SIN_RHO ? 0u : (uint32_t)(y_de(100) - y_de(roe(r)));
        const uint32_t c = v < 28u ? VERDE : v < 88u ? AMBAR : ROJO;
        L_caja(8 + i, 116, 3, 10, r != SIN_RHO && v <= lim ? c : L_mezcla(c, PANEL, 13));
    }
    /* como ha ido: a la derecha, lo ultimo */
    L_caja(242, 28, 234, 104, PANEL);
    static const uint16_t R[4] = { 150, 200, 300, 1000 };
    static const char *const N[4] = { "1.5", "2", "3", "10" };
#define YH(v) (128 - (y_de(100) - y_de(v)) * 94 / 166)
    for (int i = 0; i < 4; i++) { L_caja(268, YH(R[i]), 204, 1, RAYA); L_dcha(264, YH(R[i]) - 5, N[i], 0, GRIS); }
    int ax = -1, ay = 0;
    uint32_t mejor = SIN_RHO;
    const uint32_t k0 = his_n > N_HIS ? his_n - N_HIS : 0u;
    for (uint32_t k = k0; k < his_n; k++) {
        const uint32_t v = his[k % N_HIS];
        const int x = (270 + (int)(k - k0) * 200 / (int)(N_HIS - 1u)) * 16, y = v == SIN_RHO ? 0 : YH(roe(v)) * 16 + 8;
        if (v == SIN_RHO) { ax = -1; continue; }
        if (v < mejor) mejor = v;
        if (ax >= 0) L_linea(ax, ay, x, y, 32, CLARO); else L_caja(x / 16, y / 16, 2, 2, CLARO);
        ax = x; ay = y;
    }
    /* el consejo, con la ultima curva */
    L_caja(4, 138, 472, 72, PANEL);
    uint32_t h = 0, m = 0;
    const int hay = Minimo(&med, &h, &m);
    const uint32_t cerca = obj_hz / 10u;                 /* la cuenta de los centimetros solo vale cerca de la resonancia */
    const int dentro = hay && h + cerca > obj_hz && h < obj_hz + cerca;
    if (!hay || !dentro) {
        L_txt(12, 144, T("¿ALARGAR O ACORTAR?", "LONGER OR SHORTER?"), 0, GRIS);
        L_txt(12, 162, T("Mide antes esta banda en BANDA.", "First measure this band in BAND."), 1, TEXTO);
        L_txt(12, 184, T("Con la curva te digo cuánto.", "With the curve, the app shows how much."), 0, GRIS);
    } else {
        const int32_t cm = Largo(h, obj_hz, cfg.antena == 1u);
        const uint32_t a = (uint32_t)(cm < 0 ? -cm : cm);
        p = P(b, T("El mínimo está en ", "The minimum is at ")); p = F_mhz(p, h); p = P(p, T(". Lo quieres en ", ". You want it at ")); F_mhz(p, obj_hz);
        L_txt(12, 143, b, 0, GRIS);
        if (hay == 2) p = P(b, h < obj_hz ? T("ACORTA. Mide un tramo más ancho.", "SHORTEN. Measure a wider span.") : h > obj_hz ? T("ALARGA. Mide un tramo más ancho.", "LENGTHEN. Measure a wider span.") : T("Mide un tramo más ancho.", "Measure a wider span."));
        else if (cfg.antena > 1u) {                        /* un hilo de cualquier largo: el tanto por ciento, en decimas */
            const uint32_t d = h > obj_hz ? h - obj_hz : obj_hz - h, m1 = (uint32_t)((uint64_t)d * 1000u / obj_hz);
            if (!m1) p = P(b, T("ESTÁ EN SU SITIO", "IT IS IN PLACE"));
            else { p = P(b, h < obj_hz ? T("ACORTA UN ", "SHORTEN BY ") : T("ALARGA UN ", "LENGTHEN BY ")); p = F_num(p, m1 / 10u); *p++ = T(",", ".")[0]; p = F_num(p, m1 % 10u); P(p, T(" % DEL HILO", " % OF THE WIRE")); }
        } else if (a < 2u) p = P(b, T("ESTÁ EN SU SITIO", "IT IS IN PLACE"));
        else { p = P(b, cm < 0 ? T("ACORTA ", "SHORTEN ") : T("ALARGA ", "LENGTHEN ")); p = F_num(p, a); p = P(p, " cm"); if (!cfg.antena) { p = P(p, T(" en total, ", " in all, ")); p = F_num(p, (a + 1u) / 2u); P(p, T(" por lado", " each side")); } }
        L_txt(12, 162, b, 1, hay == 1 && a < 2u ? VERDE : AMBAR);
        L_txt(12, 187, cfg.antena > 1u ? T("Aproximado, para un hilo de cualquier largo.", "Approximate, for a wire of any length.") : cfg.antena ? T("Aproximado, para una vertical de un cuarto de onda.", "Approximate, for a quarter-wave vertical.") : T("Aproximado, para un dipolo de media onda.", "Approximate, for a half-wave dipole."), 0, GRIS);
    }
    if (M_fase) { barra_emite(); return; }
    estado(214);
    F_mhz(b, obj_hz); boton(4, 231, 100, 39, T("FRECUENCIA", "FREQUENCY"), b, TEXTO, A_FREC, 0);
    boton(108, 231, 100, 39, T("ANTENA", "ANTENNA"), cfg.antena > 1u ? T("HILO LARGO", "LONG WIRE") : cfg.antena ? "VERTICAL" : T("DIPOLO", "DIPOLE"), TEXTO, A_ANTENA, 0);
    P(F_num(b, M_vatios()), " W");
    boton(212, 231, 96, 39, T("POTENCIA", "POWER"), b, M_vatios() > 10u ? AMBAR : TEXTO, A_W, 0);
    fuerte(312, 231, 164, 39, T("MEDIR", "MEASURE"), 0x2C9A5C, 0x1A6A3C, A_MEDIR);
}

/* ---- datos ---- */
static void v_datos(void)
{
    char b[32], *p;
    const char *const F[7] = { T("Frecuencia", "Frequency"), T("ROE", "SWR"), T("Pérdidas de retorno", "Return loss"), T("Coeficiente de reflexión", "Reflection coefficient"), T("Potencia que vuelve", "Reflected power"), T("De 100 W, llegan", "Of 100 W, it takes"), T("Pérdida por la ROE", "Mismatch loss") };
    uint32_t hz[3] = { 0, marca[0], marca[1] }, r[3] = { SIN_RHO, SIN_RHO, SIN_RHO };
    if (!Minimo(&med, &hz[0], &r[0])) hz[0] = 0;
    L_caja(4, 28, 472, 22, PANEL);
    L_centro(196, 92, 32, T("MÍNIMO", "MINIMUM"), 0, VERDE); L_centro(290, 92, 32, "A", 1, AMBAR); L_centro(384, 92, 32, "B", 1, VIOLETA);
    for (int k = 0; k < 7; k++) {
        const int y = 53 + 20 * k;
        if (k & 1) L_caja(4, y - 1, 472, 20, 0x10161E);
        L_txt(12, y + 3, F[k], 0, GRIS);
        for (int c = 0; c < 3; c++) {
            if (c) r[c] = med.n ? Rho_en(&med, hz[c]) : SIN_RHO;
            const uint32_t q = r[c];
            uint32_t col = TEXTO;
            if (!med.n || !hz[c] || (k && q == SIN_RHO)) P(b, "--");
            else if (!k) F_mhz(b, hz[c]);
            else if (k == 1) { F_roe(b, roe(q)); col = de_roe(roe(q)); }
            else if (k == 2) { if (Retorno(q) > 400) p = P(b, "> 40"); else p = F_dec(b, Retorno(q)); P(p, " dB"); }
            else if (k == 3) { const uint32_t v = q * 1000u / 4096u; p = F_num(b, v / 1000u); *p++ = '.'; *p++ = (char)('0' + v / 100u % 10u); *p++ = (char)('0' + v / 10u % 10u); *p++ = (char)('0' + v % 10u); *p = 0; }
            else if (k == 4 || k == 5) { uint32_t v = (q * q / 4096u) * 1000u / 4096u; if (k == 5) v = 1000u - v; P(F_dec(b, (int32_t)v), k == 4 ? " %" : " W"); }
            else { const int32_t v = PerdidaRoe(q); p = F_num(b, (uint32_t)v / 100u); *p++ = '.'; *p++ = (char)('0' + v / 10 % 10); *p++ = (char)('0' + v % 10); P(p, " dB"); }
            L_centro(196 + 94 * c, 92, y + 1, b, 1, col);
        }
    }
    L_caja(4, 198, 472, 70, PANEL);
    L_txt(12, 202, T("LA ÚLTIMA MEDIDA", "THE LAST MEASUREMENT"), 0, GRIS);
    if (!M_aire) { L_txt(12, 222, T("Aún no se ha medido nada.", "Nothing measured yet."), 1, GRIS); return; }
    const char *const G[5] = { T("EMITIÓ", "ON AIR"), T("POTENCIA", "POWER"), T("TENSIÓN", "VOLTAGE"), T("TEMPERAT.", "TEMPERAT."), T("DIRECTA", "FORWARD") };
    for (int i = 0; i < 5; i++) {
        L_centro(8 + 93 * i, 92, 220, G[i], 0, GRIS);
        if (i == 0) P(F_dec(b, (int32_t)(M_aire / 100u)), " s"); else if (i == 1) P(F_num(b, M_w), " W");
        else if (i == 2) P(F_dec(b, M_vd <= 13u ? (int32_t)(M_vd * 100u / 13u) : 100 + (int32_t)((M_vd - 13u) * 60u / 228u)), " V");      /* guia CI-V: 13 son 10 V; 241, 16 V */
        else if (i == 3) P(F_num(b, M_temp * 100u / 255u), " %"); else F_num(b, M_dir);
        L_centro(8 + 93 * i, 92, 238, b, 1, TEXTO);
    }
}

/* ---- la tarjeta ---- */
static void v_sd(void)
{
    char b[48], *p;
    for (uint32_t i = 0; i < N_HUE; i++) {
        const int x = 4 + 238 * (int)(i % 2u), y = 30 + 45 * (int)(i / 2u), w = 234;
        const Hueco *h = &hue[i];
        L_redonda(x, y, w, 42, slot == i ? 0x1E4A5C : 0x1A222C, slot == i ? 0x163444 : 0x141B24, slot == i ? CLARO : 0x34424F);
        F_num(b, i + 1u); L_txt(x + 8, y + 13, b, 1, slot == i ? CLARO : GRIS);
        if (h->si) {
            p = b; if (h->banda < N_BAN) { p = P(p, BAN[h->banda].n); p = P(p, " m   "); } p = F_mhz(p, h->lo); p = P(p, " - "); F_mhz(p, h->hi);
            L_txt(x + 28, y + 6, b, 0, TEXTO);
            p = P(b, T("mín. ", "min. ")); F_roe(p, h->roe); L_txt(x + 28, y + 23, b, 0, de_roe(h->roe));
            p = F_num(b, h->dia); *p++ = '-'; p = F_num(p, h->mes); p = P(p, "  "); *p++ = (char)('0' + h->hora / 10); *p++ = (char)('0' + h->hora % 10); *p++ = ':'; *p++ = (char)('0' + h->min / 10); *p++ = (char)('0' + h->min % 10); *p = 0;
            L_dcha(x + w - 8, y + 23, b, 0, GRIS);
        } else L_txt(x + 28, y + 14, T("libre", "empty"), 0, GRIS);
        Z_pon(x, y, w, 43, A_HUECO, (int)i);
    }
    const int si = hue[slot].si;
    if (seguro == 1u) L_txt(8, 214, T("Ese sitio está ocupado. Toca GUARDAR otra vez.", "That place is in use. Touch SAVE again."), 0, AMBAR);
    else if (seguro == 2u) L_txt(8, 214, T("Toca BORRAR otra vez.", "Touch DELETE again."), 0, AMBAR);
    else if (seguro == 3u) L_txt(8, 214, T("Hecho.", "Done."), 0, VERDE);
    else if (seguro == 4u) L_txt(8, 214, T("La SD no ha podido.", "SD card error."), 0, ROJO);
    else if (seguro == 5u) L_txt(8, 214, T("No hay nada que guardar. Mide antes en BANDA.", "Nothing to save. First measure in BAND."), 0, AMBAR);
    boton(4, 231, 115, 39, T("GUARDAR", "SAVE"), 0, med.si ? TEXTO : 0x6A7888, A_GUARDA, 0);
    boton(123, 231, 115, 39, T("VER", "VIEW"), 0, si ? TEXTO : 0x6A7888, A_VER, 0);
    boton(242, 231, 115, 39, T("COMPARAR", "COMPARE"), 0, si ? TEXTO : 0x6A7888, A_COMPARA, 0);
    boton(361, 231, 115, 39, T("BORRAR", "DELETE"), 0, si ? 0xF0A0A0 : 0x6A7888, A_BORRA, 0);
}

/* ---- opciones ---- */
static void v_opc(void)
{
    char b[24];
    const uint32_t c = CORTES[cfg.corte & 3u];
    const char *const si = T("SÍ", "YES");
    for (int i = 0; i < 12; i++) {
        const int x = 4 + 119 * (i % 4), y = 32 + 60 * (i / 4), w = 115, h = 54;
        switch (i) {
        case 0: P(F_num(b, M_vatios()), " W"); boton(x, y, w, h, T("POTENCIA", "POWER"), b, M_vatios() > 10u ? AMBAR : TEXTO, A_W, 0); break;
        case 1: if (c) F_num(b, c / 100u); else P(b, "NO"); boton(x, y, w, h, T("CORTA CON ROE", "STOP AT SWR"), b, c ? TEXTO : AMBAR, A_CORTE, 0); break;
        case 2: boton(x, y, w, h, T("ESCUCHA ANTES", "LISTEN FIRST"), cfg.escucha ? si : "NO", cfg.escucha ? TEXTO : AMBAR, A_ESCUCHA, 0); break;
        case 3: boton(x, y, w, h, T("ACOPLADOR", "TUNER"), cfg.acop ? T("QUITAR", "BYPASS") : T("DEJAR", "KEEP"), cfg.acop ? TEXTO : AMBAR, A_ACOP, 0); break;
        case 4: boton(x, y, w, h, T("ANTENA", "ANTENNA"), cfg.antena > 1u ? T("HILO LARGO", "LONG WIRE") : cfg.antena ? "VERTICAL" : T("DIPOLO", "DIPOLE"), TEXTO, A_ANTENA, 0); break;
        case 5: boton(x, y, w, h, T("INDICATIVO", "CALLSIGN"), mi_call[0] ? mi_call : T("PONLO", "SET IT"), mi_call[0] ? TEXTO : AMBAR, A_CALL, 0); break;
        case 6: boton(x, y, w, h, T("MEDIDORES", "METERS"), cfg.probada ? T("PROBADOS", "CHECKED") : T("PROBAR", "CHECK"), cfg.probada ? VERDE : AMBAR, A_MEDID, 0); break;
        case 7: boton(x, y, w, h, T("IDIOMA", "LANGUAGE"), T("ESPAÑOL", "ENGLISH"), TEXTO, A_IDIOMA, 0); break;
        case 8: boton(x, y, w, h, T("AYUDA", "HELP"), 0, CLARO, A_AYUDA, 0); break;
        case 11: boton(x, y, w, h, T("CERRAR", "CLOSE"), 0, TEXTO, A_CIERRA, 0); break;
        default: break;
        }
    }
    L_txt(8, 218, T("Durante la medida, toca la pantalla para parar.", "While it measures, touch the screen to stop."), 0, GRIS);
    L_txt(8, 236, T("Quita el amplificador antes de medir.", "Disconnect the amplifier before you measure."), 0, AMBAR);
    if (M_mal || M_fin == FIN_DEVUELTO) estado(254);
}

static void v_elige(void)
{
    char b[12];
    L_txt(8, 32, T("Elige la banda", "Choose the band"), 1, TEXTO);
    for (int i = 0; i <= (int)N_BAN; i++) {
        const int x = 4 + 95 * (i % 5), y = 56 + 56 * (i / 5);
        if (i < (int)N_BAN) P(P(b, BAN[i].n), " m"); else P(b, "DIAL");
        boton(x, y, i == (int)N_BAN ? 282 : 92, 50, i < (int)N_BAN ? b : T("DONDE ESTÁ EL DIAL", "WHERE THE DIAL IS"), 0, (int)cfg.banda == i ? CLARO : TEXTO, A_BANDA, i);
    }
    boton(4, 231, 115, 39, T("VOLVER", "BACK"), 0, TEXTO, A_CANCELA, 0);
}

/* ---- antes de emitir ---- */
static void v_plan(void)
{
    char b[80], *p;
    int y = 104;
    const uint32_t n = M_n, w = M_vatios();
    L_txt(12, 32, T("ESTO TRANSMITE", "THIS TRANSMITS"), 1, ROJO);
    if (plan_que == V_AJUSTE) { p = F_mhz(b, M_p[0].hz); P(p, T(" MHz, un golpe tras otro", " MHz, one burst after another")); }
    else if (plan_que == V_TODAS) { p = F_num(b, n / 3u); P(p, T(" bandas, 3 puntos en cada una", " bands, 3 points in each")); }
    else { p = F_mhz(b, M_p[0].hz); p = P(p, " - "); p = F_mhz(p, M_p[n - 1u].hz); p = P(p, " MHz,  "); p = F_num(p, n); P(p, T(" puntos", " points")); }
    L_txt(12, 54, b, 1, TEXTO);
    p = F_num(b, w); p = P(p, " W,  ");
    if (plan_que == V_AJUSTE) p = P(p, T("hasta ", "up to "));
    p = F_num(p, (n * 3u + 9u) / 10u); p = P(p, T(" s en el aire,  ", " s on air,  ")); p = F_num(p, n * 17u / 10u + 4u); P(p, T(" s en total", " s in all"));
    L_txt(12, 76, b, 1, TEXTO);
    L_caja(4, 98, 472, 1, RAYA);
    L_txt(12, y, T("Quita el amplificador, si tienes.", "Disconnect the amplifier, if you have one."), 1, AMBAR); y += 20;
    uint32_t fuera = 0;
    for (uint32_t i = 0; i < n; i++) fuera |= !En_banda(M_p[i].hz);
    if (!cfg.probada) { L_txt(12, y, T("Prueba antes los medidores, en OPCIONES.", "First check the meters, in OPTIONS."), 1, AMBAR); y += 20; }
    if (fuera) { L_txt(12, y, T("Hay puntos fuera de las bandas de radioaficionado.", "Some points are outside the amateur bands."), 1, AMBAR); y += 20; }
    if (acoplador) { L_txt(12, y, cfg.acop ? T("Quito el acoplador, y luego lo vuelvo a poner.", "The tuner goes off, and on again at the end.") : T("Acoplador puesto: no mides la antena sola.", "Tuner on: not the antenna alone."), 1, cfg.acop ? GRIS : AMBAR); y += 20; }
    if (!cfg.escucha) { L_txt(12, y, T("No escucha antes de emitir.", "It does not listen first."), 1, AMBAR); y += 20; }
    else if (y < 180) { L_txt(12, y, T("Escucha antes. Si hay alguien, salta ese punto.", "It listens first. If someone is there, it skips."), 1, GRIS); y += 20; }
    boton(4, 226, 150, 44, T("VOLVER", "BACK"), 0, TEXTO, A_CANCELA, 0);
    fuerte(250, 226, 226, 44, T("EMITIR Y MEDIR", "TRANSMIT, MEASURE"), 0xC03030, 0x801818, A_EMITIR);
}

/* ---- los medidores, con el operador transmitiendo ---- */
static void v_medid(void)
{
    char b[40], *p;
    const Medidor *const m = &mv;
    L_txt(8, 30, T("Aquí la app NO transmite. Solo lee.", "Here the app does NOT transmit. It only reads."), 1, VERDE);
    L_txt(8, 50, T("Con carga artificial y 10 W, en RTTY, transmite tú unos segundos.", "With a dummy load and 10 W, in RTTY, transmit for a few seconds."), 0, TEXTO);
    const char *const F[8] = { T("DIRECTA", "FORWARD"), T("REFLEJADA", "REFLECTED"), T("ROE, LA APP", "SWR, APP"), T("ROE, LA RADIO", "SWR, RADIO"), T("POTENCIA", "POWER"), T("TEMPERATURA", "TEMPERATURE"), T("TENSIÓN", "VOLTAGE"), T("LECTURAS/S", "READINGS/S") };
    for (int i = 0; i < 8; i++) {
        const int x = 4 + 119 * (i % 4), y = 70 + 54 * (i / 4);
        L_caja(x, y, 115, 50, PANEL);
        L_centro(x, 115, y + 5, F[i], 0, GRIS);
        uint32_t c = TEXTO;
        P(b, "--");
        if (i == 0) F_num(b, m->dir); else if (i == 1) F_num(b, m->ref);
        else if (i == 2 && m->tx && m->rho != SIN_RHO) { F_roe(b, roe(m->rho)); c = de_roe(roe(m->rho)); }
        else if (i == 3 && m->tx && m->sw >= 0) { F_roe(b, Roe_radio(m->sw)); }
        else if (i == 4 && m->tx && m->po >= 0) P(F_num(b, W_radio(m->po)), " W");
        else if (i == 5) P(F_num(b, m->temp * 100u / 255u), " %");
        else if (i == 6 && m->vd >= 0) P(F_dec(b, m->vd <= 13 ? m->vd * 100 / 13 : 100 + (m->vd - 13) * 60 / 228), " V");
        else if (i == 7) F_num(b, m->lecturas);
        L_centro(x, 115, y + 24, b, 1, c);
    }
    L_caja(4, 180, 472, 44, m->tx ? 0x4A1818 : PANEL);
    if (cfg.probada) L_txt(12, 185, T("Coincide con el medidor de la radio.", "It agrees with the radio's meter."), 1, VERDE);
    else L_txt(12, 185, m->tx ? T("Leyendo. Sigue transmitiendo.", "Reading. Keep transmitting.") : T("Esperando a que transmitas.", "Waiting for you to transmit."), 1, m->tx ? TEXTO : GRIS);
    p = P(b, T("Apuntadas: ", "Recorded: ")); p = F_num(p, m->filas); p = P(p, T(".  Directa máxima: ", ".  Highest forward: ")); F_num(p, m->max_dir);
    L_txt(12, 206, b, 0, GRIS);
    boton(4, 231, 115, 39, T("VOLVER", "BACK"), 0, TEXTO, A_CANCELA, 0);
    boton(242, 231, 234, 39, T("GUARDAR EN LA SD", "SAVE TO THE SD"), 0, m->filas ? TEXTO : 0x6A7888, A_APUNTA, 0);
    if (seguro == 3u) L_txt(126, 243, T("Guardado.", "Saved."), 0, VERDE); else if (seguro == 4u) L_txt(126, 243, T("La SD no ha podido.", "SD card error."), 0, ROJO);
}
void Pinta(void)
{
    L_caja(0, 0, LW, LH, FONDO);
    pestanas();
    switch (vista) {
    case V_TODAS: v_todas(); break;
    case V_AJUSTE: v_ajuste(); break;
    case V_DATOS: v_datos(); break;
    case V_SD: v_sd(); break;
    case V_OPC: v_opc(); break;
    case V_ELIGE: v_elige(); break;
    case V_PLAN: v_plan(); break;
    case V_MEDID: v_medid(); break;
    default: v_banda(); break;
    }
    if (M_fase && (vista == V_DATOS || vista == V_SD || vista == V_OPC || vista == V_ELIGE)) barra_emite();
}
