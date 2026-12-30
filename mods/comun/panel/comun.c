/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: PANELES, lo que comparten los estilos, y las hojas de bandas, modos, niveles, espectro y menu */
#include <string.h>
#include "panel.h"
volatile uint32_t hoja;
static int chica;                                        /* letra pequena para toda la fila, si alguna no cabe en grande */
int Dib_cabe(int w, const char *t) { return L_ancho(t, 1) < w - 8; }
void Dib_chica(int si) { chica = si; }
uint32_t K_(uint32_t h, int32_t v) { return (h ^ (uint32_t)v) * 16777619u ^ h >> 15; }

void Dib_tecla(int x, int y, int w, int h, const char *t, const char *v, int on, const Estilo *e)
{
    const uint32_t a = on ? L_mezcla(e->tecla_a, e->vivo, 9) : e->tecla_a, b = on ? L_mezcla(e->tecla_b, e->vivo, 6) : e->tecla_b;
    L_redonda(x, y, w, h, a, b, on ? e->vivo : e->borde);
#ifdef REVISA
    if (L_ancho(t, 0) > w - 6) Rev_no("no cabe en su tecla", t);
    if (v && L_ancho(v, 0) > w - 6) Rev_no("no cabe en su tecla", v);
#endif
    if (v) {
        L_centro(x, w, y + h / 2 - 12, t, 0, on ? 0xFFFFFF : e->tinta);
        L_centro(x, w, y + h / 2, v, 0, on ? 0xFFFFFF : e->vivo);
    } else {
        const int k = !chica && Dib_cabe(w, t);
        L_centro(x, w, y + h / 2 - L_alto(k) / 2, t, k, on ? 0xFFFFFF : e->tinta);
    }
}

void Dib_cifras(int x, int y, uint32_t hz, int le, uint32_t color, uint32_t ultima)
{
    char b[16];
    F_hz(b, hz);
    const int hz_tec = le & 16, chicas = le & 32;        /* 16: tocar los Hz abre el teclado; 32: los Hz, mas pequenos */
    le &= 15;
    const int n = (int)strlen(b), wp = L_ancho(".", le);
    int wd = L_ancho("0", le), h = L_alto(le);
    if (n < 10) x += wd;                                 /* por debajo de 10 MHz, las cifras no se mueven de sitio */
    int32_t peso = 1;
    for (int i = n - 1; i > 0; i--) if (b[i] != '.') peso *= 10;
    for (int i = 0; i < n; i++) {
        const char c[2] = { b[i], 0 };
        if (chicas && i == n - 3) { y += h; le = 2; wd = L_ancho("0", le); h = L_alto(le); y -= h + 5; x += 4; }
        if (b[i] == '.') { L_txt(x, y, c, le, L_mezcla(0, color, 11)); x += wp; continue; }
        L_txt(x + (wd - L_ancho(c, le)) / 2, y, c, le, i == n - 1 ? ultima : color);
        if (hz_tec && i >= n - 3) { Z_pon(x, y - 6, wd, h + 12, A_HOJA, H_TEC); x += wd; peso /= 10; continue; }
        Z_pon(x, y - 6, wd, h / 2 + 6, A_CIFRA, peso);   /* la mitad de arriba suma; la de abajo resta */
        Z_pon(x, y + h / 2, wd, h / 2 + 6, A_CIFRA, -peso);
        x += wd;
        peso /= 10;
    }
}

static const char *const BAN[11] = { "1.8", "3.5", "7", "10", "14", "18", "21", "24", "28", "50", "70" };
static const struct { const char *n; int8_t m; } MOD[8] = { { "LSB", 0 }, { "USB", 1 }, { "CW", 3 }, { "CW-R", 7 }, { "RTTY", 4 }, { "RTTY-R", 8 }, { "AM", 2 }, { "FM", 5 } };
static int banda_de(uint32_t hz)
{
    static const uint32_t L[11][2] = { { 1800, 2000 }, { 3400, 4000 }, { 6900, 7500 }, { 9900, 10500 }, { 13900, 14500 }, { 17900, 18500 }, { 20900, 21500 }, { 24400, 25100 }, { 28000, 30000 }, { 50000, 54000 }, { 70000, 70500 } };
    for (int i = 0; i < 11; i++) if (hz / 1000u >= L[i][0] && hz / 1000u <= L[i][1]) return i;
    return -1;
}
const char *Dib_banda(void) { const int b = banda_de(R_hz); return b < 0 ? "--" : BAN[b]; }
static void titulo(const Estilo *e, const char *t)
{
    const int y = e->hoja_y;
    L_deg(0, y, 480, LH - y, L_mezcla(e->fondo, e->tecla_b, 8), e->fondo);
    L_caja(0, y, 480, 2, e->vivo);
    L_txt(8, y + 8, t, 1, e->vivo);
    chica = 1;                                           /* la cabecera, toda igual */
    Dib_tecla(396, y + 5, 78, 24, T("CERRAR", "CLOSE"), 0, 0, e);
    chica = 0;
    Z_pon(380, y, 100, 32, A_HOJA, H_NO);
}
/* un boton de la cabecera, a la izquierda de CERRAR */
static void cab(const Estilo *e, int x, int w, const char *t, int on, int a, int g)
{
    chica = 1;
    Dib_tecla(x, e->hoja_y + 5, w, 24, t, 0, on, e);
    chica = 0;
    Z_pon(x - 1, e->hoja_y, w + 3, 32, a, g);
}
uint32_t Hoja_clave(void)
{
    uint32_t h = K_(K_(K_(7u + hoja + idioma * 64u, (int32_t)V_pag), (int32_t)V_niv), (int32_t)(X_vista >> 13));
    for (int i = P_MODO; i < P_N; i++) if (i != P_HZB || hoja == H_SPLIT) h = K_(h, P[i]);
    if (hoja == H_BANDA) h = K_(h, banda_de(R_hz));
    if (hoja == H_SPLIT || hoja == H_TEC) h = K_(h, (int32_t)R_hz);
    if (hoja == H_TEC) for (const char *s = R_tec; *s; s++) h = K_(h, *s);
    if (hoja == H_SCAN) h = K_(K_(h, (int32_t)R_barre), (int32_t)R_hz);
    if (hoja == H_MED) for (int i = P_S; i <= P_TX; i++) h = K_(h, P[i]);
    if (hoja == H_MEM) {
        h = K_(K_(K_(K_(h, R_mpag), R_melige), R_mconf), (int32_t)R_mguarda);
        for (int i = 0; i < 8; i++) h = K_(K_(h, R_mem[i].estado), (int32_t)R_mem[i].hz);
    }
    return h;
}

typedef struct { const char *t, *v; int on, a, g; } Tecla;
/* n teclas en filas de nx, desde y, cada una de h */
static void rejilla(const Estilo *e, const Tecla *t, int n, int nx, int y, int h)
{
    for (int i = 0; i < n; i++) if (t[i].t && !t[i].v && !Dib_cabe(470 / nx - 4, t[i].t)) chica = 1;
    for (int i = 0; i < n; i++) {
        const int x = 6 + 470 * (i % nx) / nx, w = 6 + 470 * (i % nx + 1) / nx - x, yy = y + h * (i / nx);
        if (!t[i].t) continue;
        Dib_tecla(x, yy, w - 4, h - 4, t[i].t, t[i].v, t[i].on, e);
        Z_pon(x, yy, w, h, t[i].a, t[i].g);
    }
    chica = 0;
}
static const char *por(char *b, int32_t v) { if (v < 0) return "--"; strcpy(F_num(b, (v * 100 + 127) / 255), " %"); return b; }
static const char *signo(char *b, int32_t v) { char *p = b; if (v > 0) *p++ = '+'; F_num(p, v); return b; }
/* una barra que se arrastra: p, un nivel de 0 a tope; centro: la barra sale del medio */
static void desliza(const Estilo *e, int x, int y, int w, int h, const char *t, const char *v, int p, int tope, int centro, int a)
{
    const int32_t n = P[p];
    L_txt(x, y, t, 0, e->tinta);
    L_dcha(x + w, y, v, 0, e->vivo);
    L_redonda(x, y + 13, w, h - 17, L_mezcla(0, e->tecla_b, 8), L_mezcla(0, e->tecla_b, 8), e->borde);
    if (n >= 0) {
        const int m = (w - 6) * (n > tope ? tope : n) / tope, c = centro ? (w - 6) / 2 : 0, x0 = m < c ? m : c, x1 = m < c ? c : m;
        L_deg(x + 2 + x0, y + 15, x1 - x0 + 2, h - 21, e->vivo, L_mezcla(0, e->vivo, 9));
        if (centro) L_caja(x + 2 + c, y + 13, 2, h - 17, e->tinta);
    }
    Z_pon(x - 6, y, w + 12, h, a, p << 8);
}
/* un dato con - y + a los lados */
static void ajuste(const Estilo *e, int x, int y, int w, int h, const char *t, const char *v, int a, int g)
{
    Dib_tecla(x, y, 36, h, "-", 0, 0, e); Z_pon(x - 3, y, 44, h + 4, a, -g);
    Dib_tecla(x + w - 36, y, 36, h, "+", 0, 0, e); Z_pon(x + w - 41, y, 44, h + 4, a, g);
    L_centro(x + 36, w - 72, y + h / 2 - 13, t, 0, e->tinta);
    L_centro(x + 36, w - 72, y + h / 2 + 1, v, 0, e->vivo);
}
#define SN(p) (P[p] < 0 ? "--" : P[p] ? si : no)
#define DE(p, l, n) (P[p] < 0 || P[p] >= (n) ? "--" : l[P[p]])

/* lo que deja pasar el filtro, con PBT y notch: un dibujo, no una medida */
static void Dib_filtro(const Estilo *e, int x, int y, int w, int h)
{
    L_redonda(x, y, w, h, L_mezcla(0, e->tecla_b, 6), 0x000000, e->borde);
    const int32_t a = R_hz_ancho();
    if (!a) return;
    int m = (w - 30) / 2 * (a > 3000 ? 3000 : a) / 3600 + 8;
    const int c = x + w / 2, d1 = P[P_PBT1] < 0 ? 0 : (P[P_PBT1] - 128) * m / 128, d2 = P[P_PBT2] < 0 ? 0 : (P[P_PBT2] - 128) * m / 128, ya = y + 7, yb = y + h - 5;
    const int l1 = c - m + d1, l2 = c - m + d2, r1 = c + m + d1, r2 = c + m + d2, l = l1 > l2 ? l1 : l2, r = r1 < r2 ? r1 : r2;
    const uint32_t g = L_mezcla(0, e->tinta, 8);
#define TRAP(a, b, k, co) do { L_linea((a) * 16, ya * 16, (b) * 16, ya * 16, k, co); L_linea((a) * 16, ya * 16, ((a) - 5) * 16, yb * 16, k, co); L_linea((b) * 16, ya * 16, ((b) + 5) * 16, yb * 16, k, co); } while (0)
    if (d1 || d2) { TRAP(l1, r1, 12, g); TRAP(l2, r2, 12, g); }
    if (r > l) {
        L_deg(l, ya + 1, r - l, yb - ya, L_mezcla(0, e->vivo, 8), L_mezcla(0, e->vivo, 3));
        TRAP(l, r, 24, e->vivo);
    }
    if (P[P_MN] > 0 && P[P_NPOS] >= 0) {                 /* el hueco del notch */
        const int k = c - m + 2 * m * P[P_NPOS] / 255, q = P[P_NANCHO] == 0 ? 3 : P[P_NANCHO] == 1 ? 2 : 1;
        L_linea((k - q * 2) * 16, ya * 16, k * 16, yb * 16, 20, 0xF04030); L_linea((k + q * 2) * 16, ya * 16, k * 16, yb * 16, 20, 0xF04030);
    }
}

static void h_banda(const Estilo *e, int y0, int alto)
{
    char b[16];
    titulo(e, T("BANDA (MHz)", "BAND (MHz)"));
    Tecla t[12] = { { 0 } };
    for (int i = 0; i < 11; i++) t[i] = (Tecla){ BAN[i], 0, banda_de(R_hz) == i, A_BANDA, i + 1 };
    (void)b;
    t[11] = (Tecla){ T("TECLEAR", "KEYPAD"), 0, 0, A_HOJA, H_TEC };
    rejilla(e, t, 12, 6, y0, alto / 2);
}
static void h_modo(const Estilo *e, int y0, int alto)
{
    char b[12];
    titulo(e, T("MODO Y FILTRO", "MODE AND FILTER"));
    const int h = alto / 3, y = y0 + 2 * h;
    Tecla t[8];
    for (int i = 0; i < 8; i++) t[i] = (Tecla){ MOD[i].n, 0, P[P_MODO] == MOD[i].m, A_MODO, MOD[i].m };
    rejilla(e, t, 8, 4, y0, h);
    const Tecla f[4] = { { "DATA", 0, P[P_DATA] > 0, A_DATA, 0 }, { "FIL1", 0, P[P_FIL] == 1, A_FIL, 1 }, { "FIL2", 0, P[P_FIL] == 2, A_FIL, 2 }, { "FIL3", 0, P[P_FIL] == 3, A_FIL, 3 } };
    rejilla(e, f, 4, 6, y, h);
    F_ancho(b, R_hz_ancho());
    if (P[P_MODO] == 5) { L_centro(322, 150, y + h / 2 - 13, T("ANCHO", "WIDTH"), 0, e->tinta); L_centro(322, 150, y + h / 2 + 1, b, 0, e->vivo); }      /* en FM es fijo */
    else ajuste(e, 322, y, 150, h - 4, T("ANCHO", "WIDTH"), b, A_ANCHO, 1);
}
static void h_nivel(const Estilo *e, int y0, int alto)
{
    static const uint8_t NP[8] = { P_AF, P_RF, P_SQL, P_PWR, P_MIC, P_NBN, P_NRN, P_KEY };
    const char *const N[8] = { T("VOLUMEN", "VOLUME"), T("GANANCIA RF", "RF GAIN"), "SQUELCH", T("POTENCIA", "RF POWER"), T("MICRO", "MIC GAIN"), T("NIVEL NB", "NB LEVEL"), T("NIVEL NR", "NR LEVEL"), T("VELOCIDAD CW", "KEY SPEED") };
    char b[16];
    titulo(e, T("NIVELES", "LEVELS"));
    for (int i = 0; i < 8; i++) {
        const int32_t v = P[NP[i]];
        if (i == 7 && v >= 0) strcpy(F_num(b, 6 + (v * 42 + 127) / 255), T(" ppm", " wpm"));
        desliza(e, i < 4 ? 8 : 246, y0 + alto / 4 * (i & 3), 226, alto / 4, N[i], i == 7 && v >= 0 ? b : por(b, v), NP[i], 255, 0, A_NIVEL);
    }
}
static void h_rx(const Estilo *e, int y0, int alto)
{
    static const char *const AG[4] = { "--", "FAST", "MID", "SLOW" }, *const PR[3] = { "OFF", "1", "2" }, *const AN[3] = { "ANCHO", "MEDIO", "ESTR." }, *const ANI[3] = { "WIDE", "MID", "NAR" };
    static const char *const TA[14] = { "OFF", "0.1 s", "0.2 s", "0.3 s", "0.5 s", "0.8 s", "1.2 s", "1.6 s", "2.0 s", "2.5 s", "3.0 s", "4.0 s", "5.0 s", "6.0 s" };
    static const char *const TM[14] = { "OFF", "0.3 s", "0.5 s", "0.8 s", "1.2 s", "1.6 s", "2.0 s", "2.5 s", "3.0 s", "4.0 s", "5.0 s", "6.0 s", "7.0 s", "8.0 s" };
    const char *const si = T("SI", "ON"), *const no = T("NO", "OFF");
    const int fm = P[P_MODO] == 5, h = alto * 30 / 115, hs = (alto - 2 * h) / 2, ys = y0 + 2 * h;
    char b[16], c[16], d[16];
    titulo(e, T("RECEPCION", "RECEIVE"));
    cab(e, 300, 88, T("PBT A 0", "CLEAR PBT"), 0, A_PBT0, 0);
    const Tecla t[12] = { { "ATT", P[P_ATT] < 0 ? "--" : P[P_ATT] ? "20 dB" : no, P[P_ATT] > 0, A_ATT, 0 }, { "PREAMP", DE(P_PRE, PR, 3), P[P_PRE] > 0, A_PRE, 0 }, { "IP+", SN(P_IPP), P[P_IPP] > 0, A_IPP, 0 },
        { "AGC", DE(P_AGC, AG, 4), 0, A_AGC, 0 }, { T("T. AGC", "AGC TIME"), fm ? "FAST" : P[P_MODO] == 2 ? DE(P_AGCT, TM, 14) : DE(P_AGCT, TA, 14), 0, fm ? A_NADA : A_AGCT, 0 }, { T("FILTRO", "FILTER"), P[P_FORMA] < 0 ? "--" : P[P_FORMA] ? "SOFT" : "SHARP", 0, A_FORMA, 0 },
        { "NB", SN(P_NB), P[P_NB] > 0, A_NB, 0 }, { "NR", SN(P_NR), P[P_NR] > 0, A_NR, 0 }, { "NOTCH", P[P_ANF] > 0 ? "AUTO" : P[P_MN] > 0 ? "MANUAL" : no, P[P_ANF] > 0 || P[P_MN] > 0, A_NOTCH, 0 },
        { T("ANCHO N.", "NOTCH W."), idioma ? DE(P_NANCHO, ANI, 3) : DE(P_NANCHO, AN, 3), 0, A_NANCHO, 0 }, { "TWIN PK", SN(P_PICO), P[P_PICO] > 0, A_PICO, 0 }, { "MONITOR", SN(P_MON), P[P_MON] > 0, A_MON, 0 } };
    rejilla(e, t, 12, 6, y0, h);
#define PB_(b, p) (P[p] < 0 ? "--" : signo(b, (P[p] - 128) * 100 / 128))
    desliza(e, 8, ys, 160, hs, T("PBT INTERIOR", "PBT INNER"), PB_(b, P_PBT1), P_PBT1, 255, 1, A_NIVEL);
    desliza(e, 8, ys + hs, 160, hs, T("PBT EXTERIOR", "PBT OUTER"), PB_(c, P_PBT2), P_PBT2, 255, 1, A_NIVEL);
    desliza(e, 184, ys, 160, hs, "NOTCH", PB_(d, P_NPOS), P_NPOS, 255, 1, A_NIVEL);
    desliza(e, 184, ys + hs, 160, hs, T("GANANCIA RF", "RF GAIN"), por(b, P[P_RF]), P_RF, 255, 0, A_NIVEL);
    Dib_filtro(e, 358, ys, 114, 2 * hs - 4);
}
static void h_tx(const Estilo *e, int y0, int alto)
{
    static const char *const TB[3] = { "WIDE", "MID", "NAR" };
    const char *const si = T("SI", "ON"), *const no = T("NO", "OFF");
    const char *const N[6] = { T("POTENCIA", "RF POWER"), T("MICRO", "MIC GAIN"), T("COMPRESOR", "COMP LEVEL"), "MONITOR", T("GANANCIA VOX", "VOX GAIN"), "ANTI-VOX" };
    static const uint8_t NP[6] = { P_PWR, P_MIC, P_COMPN, P_MONN, P_VOXN, P_AVOX };
    const int h = alto * 30 / 115, hs = (alto - h) / 3;
    char b[16];
    titulo(e, T("TRANSMISION", "TRANSMIT"));
    cab(e, 300, 88, T("SONIDO", "AUDIO"), 0, A_HOJA, H_AUD);
    const Tecla t[5] = { { "COMP", SN(P_COMP), P[P_COMP] > 0, A_COMP, 0 }, { T("ANCHO TX", "TBW"), DE(P_TBW, TB, 3), 0, A_TBW, 0 }, { "MONITOR", SN(P_MON), P[P_MON] > 0, A_MON, 0 }, { "VOX", SN(P_VOX), P[P_VOX] > 0, A_VOX, 0 },
        { T("ACOPLADOR", "TUNER"), SN(P_TUNER), P[P_TUNER] > 0, A_TUNER, 0 } };
    rejilla(e, t, 5, 5, y0, h);
    for (int i = 0; i < 6; i++) {
        const int32_t v = P[NP[i]];
        if (i == 2 && v >= 0) F_num(b, (v * 10 + 127) / 255);
        desliza(e, i < 3 ? 8 : 246, y0 + h + hs * (i % 3), 226, hs, N[i], i == 2 && v >= 0 ? b : por(b, v), NP[i], 255, 0, A_NIVEL);
    }
}
/* como sale la voz: el ancho, los cortes, los tonos, el compresor y lo que se oye de uno mismo */
static void h_aud(const Estilo *e, int y0, int alto)
{
    static const char *const LO[4] = { "100 Hz", "200 Hz", "300 Hz", "500 Hz" }, *const HI[4] = { "2500 Hz", "2700 Hz", "2800 Hz", "2900 Hz" };
    const int h = alto / 4, ssb = P[P_MODO] == 0 || P[P_MODO] == 1;
    const int32_t c = ssb ? P[P_TBC] : -1;
    char b[16];
    titulo(e, T("SONIDO AL HABLAR", "TRANSMIT AUDIO"));
    cab(e, 300, 88, "ESSB", c == 30 && P[P_TBW] == 0 && P[P_COMP] == 0, ssb ? A_ESSB : A_NADA, 0);
#define TB_(n, v) { n, 0, ssb && P[P_TBW] == (v), ssb ? A_PON : A_NADA, P_TBW << 8 | (v) }
    const Tecla t[5] = { TB_("WIDE", 0), TB_("MID", 1), TB_("NAR", 2), { P[P_COMP] < 0 ? "COMP --" : P[P_COMP] ? T("COMP SI", "COMP ON") : T("COMP NO", "COMP OFF"), 0, P[P_COMP] > 0, A_COMP, 0 }, { P[P_MON] < 0 ? "MONI --" : P[P_MON] ? T("MONI SI", "MONI ON") : T("MONI NO", "MONI OFF"), 0, P[P_MON] > 0, A_MON, 0 } };
    rejilla(e, t, 5, 5, y0, h);
    ajuste(e, 8, y0 + h, 226, h - 4, T("CORTA BAJO", "CUT BELOW"), c < 0 || c % 10 > 3 ? ssb ? "--" : T("SOLO SSB", "SSB ONLY") : LO[c % 10], A_TBL, 1);
    ajuste(e, 246, y0 + h, 226, h - 4, T("CORTA SOBRE", "CUT ABOVE"), c < 0 || c / 10 > 3 ? ssb ? "--" : T("SOLO SSB", "SSB ONLY") : HI[c / 10], A_TBH, 1);
    desliza(e, 8, y0 + 2 * h, 144, h, T("GRAVES", "BASS"), P[P_EQTB] < 0 ? "--" : signo(b, P[P_EQTB] - 5), P_EQTB, 10, 1, A_EQ);
    desliza(e, 168, y0 + 2 * h, 144, h, T("AGUDOS", "TREBLE"), P[P_EQTT] < 0 ? "--" : signo(b, P[P_EQTT] - 5), P_EQTT, 10, 1, A_EQ);
    desliza(e, 328, y0 + 2 * h, 144, h, T("MICRO", "MIC GAIN"), por(b, P[P_MIC]), P_MIC, 255, 0, A_NIVEL);
    if (P[P_COMPN] < 0) strcpy(b, "--"); else F_num(b, (P[P_COMPN] * 10 + 127) / 255);
    desliza(e, 8, y0 + 3 * h, 226, h, T("COMPRESOR", "COMP LEVEL"), b, P_COMPN, 255, 0, A_NIVEL);
    desliza(e, 246, y0 + 3 * h, 226, h, "MONITOR", por(b, P[P_MONN]), P_MONN, 255, 0, A_NIVEL);
}
static void h_cw(const Estilo *e, int y0, int alto)
{
    static const char *const BK[3] = { "NO", "SEMI", "FULL" }, *const BKI[3] = { "OFF", "SEMI", "FULL" };
    const int cw = P[P_MODO] == 3 || P[P_MODO] == 7, h = alto * 45 / 115, hs = (alto - h) / 2;
    char a[16], b[16], c[16], d[16], f[12];
    titulo(e, "CW");
    F_ancho(f, R_hz_ancho());
    const Tecla t[5] = { { "BK-IN", idioma ? DE(P_BK, BKI, 3) : DE(P_BK, BK, 3), P[P_BK] > 0, A_BK, 0 }, { "CW", 0, P[P_MODO] == 3, A_MODO, 3 }, { "CW-R", 0, P[P_MODO] == 7, A_MODO, 7 },
        { P[P_FIL] == 1 ? "FIL1" : P[P_FIL] == 2 ? "FIL2" : "FIL3", f, 0, A_FIL, 0 }, { "NOTCH", P[P_ANF] > 0 ? "AUTO" : P[P_MN] > 0 ? "MANUAL" : T("NO", "OFF"), P[P_MN] > 0, A_NOTCH, 0 } };
    rejilla(e, t, 5, 5, y0, h);
    (void)cw;
    if (P[P_KEY] < 0) strcpy(a, "--"); else strcpy(F_num(a, 6 + (P[P_KEY] * 42 + 127) / 255), T(" ppm", " wpm"));
    if (P[P_PITCH] < 0) strcpy(b, "--"); else strcpy(F_num(b, 300 + (P[P_PITCH] * 120 + 127) / 255 * 5), " Hz");
    if (P[P_BKD] < 0) strcpy(c, "--"); else { const int v = 20 + (P[P_BKD] * 110 + 127) / 255; char *p = F_num(c, v / 10); *p++ = '.'; *p++ = (char)('0' + v % 10); strcpy(p, " d"); }
    desliza(e, 8, y0 + h, 226, hs, T("VELOCIDAD", "KEY SPEED"), a, P_KEY, 255, 0, A_NIVEL);
    desliza(e, 8, y0 + h + hs, 226, hs, T("TONO", "CW PITCH"), b, P_PITCH, 255, 0, A_NIVEL);
    desliza(e, 246, y0 + h, 226, hs, T("RETARDO BK-IN", "BK-IN DELAY"), c, P_BKD, 255, 0, A_NIVEL);
    desliza(e, 246, y0 + h + hs, 226, hs, T("POTENCIA", "RF POWER"), por(d, P[P_PWR]), P_PWR, 255, 0, A_NIVEL);
}
static void hz1(char *b, int32_t v) { if (v < 0) { strcpy(b, "--"); return; } b = F_num(b, v / 10); *b++ = '.'; *b++ = (char)('0' + v % 10); strcpy(b, " Hz"); }
static void h_fm(const Estilo *e, int y0, int alto)
{
    const char *const si = T("SI", "ON"), *const no = T("NO", "OFF");
    const int h = alto / 3;
    char a[16], b[16], c[16];
    titulo(e, T("FM Y TONOS", "FM AND TONES"));
    hz1(a, P[P_TONF]); hz1(b, P[P_TSQF]);
    const Tecla t[3] = { { "FM", 0, P[P_MODO] == 5, A_MODO, 5 }, { T("TONO TX", "TX TONE"), SN(P_TONO), P[P_TONO] > 0, A_TONO, 0 }, { 0 } }, u[3] = { { "SPLIT", SN(P_SPLIT), P[P_SPLIT] > 0, A_SPLIT, 0 }, { "TSQL", SN(P_TSQL), P[P_TSQL] > 0, A_TSQL, 0 }, { 0 } };
    rejilla(e, t, 2, 4, y0, h); rejilla(e, u, 2, 4, y0 + h, h);
    ajuste(e, 246, y0, 226, h - 4, T("TONO AL TRANSMITIR", "TONE ON TRANSMIT"), a, A_TONF, 1);
    ajuste(e, 246, y0 + h, 226, h - 4, T("TONO QUE ABRE", "TONE TO OPEN"), b, A_TSQF, 1);
    desliza(e, 8, y0 + 2 * h, 464, h, "SQUELCH", por(c, P[P_SQL]), P_SQL, 255, 0, A_NIVEL);
}
static void h_split(const Estilo *e, int y0, int alto)
{
    const char *const si = T("SI", "ON"), *const no = T("NO", "OFF");
    const int h = alto / 3;
    char b[16], c[32];
    titulo(e, T("SPLIT Y RIT", "SPLIT AND RIT"));
    signo(b, P[P_RITHZ]);
    strcat(b, " Hz");
    const Tecla t[12] = { { "SPLIT", SN(P_SPLIT), P[P_SPLIT] > 0, A_SPLIT, 0 }, { "A/B", 0, 0, A_AB, 0 }, { "A=B", 0, 0, A_IGUAL, 0 }, { "SPLIT", "+1 kHz", 0, A_SPLITQ, 1000 }, { "SPLIT", "+5 kHz", 0, A_SPLITQ, 5000 }, { "SPLIT", "-5 kHz", 0, A_SPLITQ, -5000 },
        { "RIT", SN(P_RIT), P[P_RIT] > 0, A_RIT, 0 }, { "XIT", SN(P_DTX), P[P_DTX] > 0, A_DTX, 0 }, { T("A CERO", "CLEAR"), 0, 0, A_RIT0, 0 }, { 0 }, { 0 }, { 0 } };
    rejilla(e, t, 12, 6, y0, h);
    ajuste(e, 246, y0 + h, 226, h - 4, "RIT / XIT", b, A_RITD, 10);
    const int y = y0 + 2 * h;
    L_redonda(6, y, 466, h - 4, L_mezcla(0, e->tecla_b, 6), 0x000000, e->borde);
    L_txt(14, y + h / 2 - 8, T("RECIBE", "RECEIVE"), 0, e->tinta);
    F_hz(c, (uint32_t)((int32_t)R_hz + (P[P_RIT] > 0 ? P[P_RITHZ] : 0))); L_dcha(222, y + h / 2 - 10, c, 1, e->vivo);
    L_txt(246, y + h / 2 - 8, T("TRANSMITE", "TRANSMIT"), 0, e->tinta);
    F_hz(c, (uint32_t)((P[P_SPLIT] > 0 && P[P_HZB] > 0 ? P[P_HZB] : (int32_t)R_hz) + (P[P_DTX] > 0 ? P[P_RITHZ] : 0))); L_dcha(464, y + h / 2 - 10, c, 1, 0xF07060);
}
static void h_mem(const Estilo *e, int y0, int alto)
{
    const int h = alto / 4;
    char b[24];
    titulo(e, R_mguarda ? T("ELIGE UNA", "CHOOSE") : T("MEMORIAS", "MEMORIES"));
    cab(e, 112, 34, "<", 0, A_MPAG, -1);
    cab(e, 150, 34, ">", 0, A_MPAG, 1);
    cab(e, 190, 50, "VFO", 0, A_VFO, 0);
    cab(e, 244, 66, "M > VFO", 0, A_MVFO, 0);
    cab(e, 314, 78, T("GUARDAR", "SAVE"), R_mguarda != 0, A_MGUARDA, 0);
    for (int i = 0; i < 8; i++) {
        const int n = R_mpag * 8 + i + 1, x = i < 4 ? 6 : 242, y = y0 + h * (i & 3), on = R_melige == n;
        const Memo *m = &R_mem[i];
        if (n > N_CAN) continue;
        L_redonda(x, y, 232, h - 3, on ? L_mezcla(e->tecla_a, e->vivo, 7) : L_mezcla(0, e->tecla_a, 10), L_mezcla(0, e->tecla_b, 10), R_mconf == n ? 0xF04030 : on ? e->vivo : e->borde);
        if (n > 99) { b[0] = 'P'; b[1] = (char)('0' + n - 99); b[2] = 0; } else F_num(b, n);
        const int yt = y + (h - 3) / 2 - 6;
        L_dcha(x + 24, yt, b, 0, e->vivo);
        if (R_mconf == n) L_txt(x + 32, yt, T("LLENA. TOCA OTRA VEZ", "IN USE. TOUCH AGAIN"), 0, 0xFFFFFF);
        else if (m->estado == 1u) L_txt(x + 32, yt, T("VACIA", "EMPTY"), 0, L_mezcla(0, e->tinta, 9));
        else if (!m->estado) L_txt(x + 32, yt, "...", 0, L_mezcla(0, e->tinta, 9));
        else {
            static const char *const MD[9] = { "LSB", "USB", "AM", "CW", "RTTY", "FM", "WFM", "CW-R", "RTTY-R" };
            F_hz(b, m->hz); L_dcha(x + 104, yt, b, 0, e->tinta);
            L_txt(x + 110, yt, m->modo < 9u ? MD[m->modo] : "?", 0, e->vivo);
            strcpy(b, m->nombre);
            for (uint32_t q = (uint32_t)strlen(b); q && L_ancho(b, 0) > 66; b[--q] = 0) {}
            L_txt(x + 164, yt, b, 0, e->tinta);
        }
        Z_pon(x, y, 235, h, A_MEM, i);
    }
}
static void h_scan(const Estilo *e, int y0, int alto)
{
    const int h = alto / 3;
    char b[16];
    titulo(e, T("BARRIDO", "SCAN"));
    F_hz(b, R_hz);
    if (R_barre) { L_txt(190, e->hoja_y + 11, T("BUSCANDO", "SCANNING"), 0, 0xF07060); L_dcha(388, e->hoja_y + 8, b, 1, e->tinta); }
#define BA(n) (R_barre == 1u + (n))
    const Tecla t[6] = { { T("P1 A P2", "P1 TO P2"), T("NORMAL", "NORMAL"), BA(2), A_SCAN, 2 }, { T("P1 A P2", "P1 TO P2"), T("FINO", "FINE"), BA(0x12), A_SCAN, 0x12 }, { T("CERCA", "AROUND"), T("NORMAL", "NORMAL"), BA(3), A_SCAN, 3 }, { T("CERCA", "AROUND"), T("FINO", "FINE"), BA(0x13), A_SCAN, 0x13 },
        { T("MEMORIAS", "MEMORIES"), 0, BA(0x22), A_SCAN, 0x22 }, { T("PARAR", "STOP"), 0, 0, A_SCAN, 0 } };
    rejilla(e, t, 6, 6, y0, h);
    const Tecla d[7] = { { "5k", 0, 0, A_SCAN, 0xA1 }, { "10k", 0, 0, A_SCAN, 0xA2 }, { "20k", 0, 0, A_SCAN, 0xA3 }, { "50k", 0, 0, A_SCAN, 0xA4 }, { "100k", 0, 0, A_SCAN, 0xA5 }, { "500k", 0, 0, A_SCAN, 0xA6 }, { "1M", 0, 0, A_SCAN, 0xA7 } };
    L_txt(8, y0 + h, T("CERCA: CUANTO A CADA LADO", "AROUND: SPAN TO EACH SIDE"), 0, e->tinta);
    rejilla(e, d, 7, 7, y0 + h + 13, h - 6);
    desliza(e, 8, y0 + 2 * h + 8, 270, h - 8, "SQUELCH", por(b, P[P_SQL]), P_SQL, 255, 0, A_NIVEL);
    chica = 1;
    Dib_tecla(290, y0 + 2 * h + 9, 88, h - 13, T("SEGUIR", "RESUME"), 0, 0, e); Z_pon(288, y0 + 2 * h + 8, 92, h - 8, A_SCAN, 0xD3);
    Dib_tecla(384, y0 + 2 * h + 9, 88, h - 13, T("QUEDARSE", "STAY"), 0, 0, e); Z_pon(382, y0 + 2 * h + 8, 92, h - 8, A_SCAN, 0xD0);
    chica = 0;
}
static void h_onda(const Estilo *e, int y0, int alto)
{
    static const char *const S[8] = { "2.5k", "5k", "10k", "25k", "50k", "100k", "250k", "500k" };
    static const int32_t V[8] = { 2500, 5000, 10000, 25000, 50000, 100000, 250000, 500000 };
    const int h = alto / 2, y = y0 + h;
    char b[16];
    titulo(e, T("ESPECTRO: ANCHO A CADA LADO", "SCOPE: SPAN TO EACH SIDE"));
    cab(e, 326, 64, T("MAS", "MORE"), 0, A_HOJA, H_ONDA2);
    Tecla t[8];
    for (int i = 0; i < 8; i++) t[i] = (Tecla){ S[i], 0, P[P_SPAN] == V[i] && P[P_SFIJO] <= 0, A_SPAN, i };
    rejilla(e, t, 8, 8, y0, h);
    const Tecla u[2] = { { P[P_SFIJO] > 0 ? T("FIJO", "FIXED") : T("CENTRADO", "CENTER"), 0, 0, A_SFIJO, 0 }, { T("CONGELAR", "HOLD"), 0, P[P_HOLD] > 0, A_HOLD, 0 } };
    rejilla(e, u, 2, 4, y, h);
    F_num(b, P[P_REF] / 100);
    if (P[P_REF] < 0 && P[P_REF] > -100) strcpy(b, "-0");
    strcat(b, P[P_REF] % 100 ? ".5 dB" : ".0 dB");
    ajuste(e, 246, y, 226, h - 4, T("NIVEL DE REFERENCIA", "REFERENCE LEVEL"), b, A_REF, 1);
}
static void h_onda2(const Estilo *e, int y0, int alto)
{
    static const char *const VE[3] = { "RAPIDO", "MEDIO", "LENTO" }, *const VI[3] = { "FAST", "MID", "SLOW" }, *const CE[3] = { "FILTRO", "PORTADORA", "PORT. ABS." }, *const CI[3] = { "FILTER", "CARRIER", "CARR. ABS." };
    const char *const si = T("SI", "ON"), *const no = T("NO", "OFF");
    char b[4] = { P[P_SBORDE] < 1 ? '-' : (char)('0' + P[P_SBORDE]), 0 };
    titulo(e, T("ESPECTRO: MAS AJUSTES", "SCOPE: MORE SETTINGS"));
    cab(e, 326, 64, T("ANCHO", "SPAN"), 0, A_HOJA, H_ONDA);
    static const char *const GA[4] = { "x1", "x2", "x4", "x1" };
    const Tecla t[8] = { { T("VELOCIDAD", "SWEEP SPEED"), idioma ? DE(P_SVEL, VI, 3) : DE(P_SVEL, VE, 3), 0, A_SVEL, 0 }, { T("DETALLE (VBW)", "VIDEO BW"), P[P_SVBW] < 0 ? "--" : P[P_SVBW] ? T("ANCHO", "WIDE") : T("ESTRECHO", "NARROW"), 0, A_SVBW, 0 },
        { T("CENTRO EN", "CENTER ON"), idioma ? DE(P_SCEN, CI, 3) : DE(P_SCEN, CE, 3), 0, A_SCEN, 0 }, { T("BORDES FIJOS", "FIXED EDGES"), b, 0, A_SBORDE, 0 }, { T("VER EN TX", "SHOW ON TX"), SN(P_STX), P[P_STX] > 0, A_STX, 0 },
        { T("MODO", "MODE"), P[P_SFIJO] > 0 ? T("FIJO", "FIXED") : T("CENTRADO", "CENTER"), 0, A_SFIJO, 0 },
        { T("SEÑALES", "SIGNALS"), GA[X_vista >> 14 & 3u], (X_vista >> 14 & 3u) != 0, A_VISTA, 16384 }, { T("MEDIDOR S", "S METER"), X_vista & 8192u ? "dBm" : "S", 0, A_VISTA, 8192 } };
    rejilla(e, t, 8, 4, y0, alto / 2);
}
static void bar(const Estilo *e, int x, int y, const char *t, const char *v, int por1000, int rojo)
{
    L_txt(x, y, t, 0, e->tinta);
    L_dcha(x + 226, y, v, 0, por1000 > rojo ? 0xF07060 : e->vivo);
    for (int i = 0; i < 45; i++) {
        const int on = i * 1000 < por1000 * 45, r = i * 1000 >= rojo * 45;
        L_caja(x + 5 * i, y + 13, 4, 9, on ? (r ? 0xF04030 : e->vivo) : (r ? 0x301010 : L_mezcla(0, e->tecla_b, 12)));
    }
}
static void h_med(const Estilo *e, int y0, int alto)
{
    const char *const N[6] = { T("POTENCIA", "POWER"), T("COMPRESION", "COMPRESSION"), "ALC", T("TENSION (VD)", "VOLTAGE (VD)"), T("CORRIENTE (ID)", "CURRENT (ID)"), "SWR" };
    static const int16_t RO[6] = { 850, 667, 600, 1001, 920, 474 };
    static const uint8_t O[7] = { 9, 0, 5, 2, 1, 4, 3 };
    char b[16];
    const int h = alto / 4, tx = P[P_TX] > 0;
    titulo(e, T("MEDIDORES", "METERS"));
    for (int i = 0; i < 7; i++) {
        const int x = i < 4 ? 8 : 246, y = y0 + h * (i & 3), q = O[i];
        if (q == 9) { const int s = M_s(P[P_S], b); bar(e, x, y, "S", tx ? "--" : b, tx ? 0 : s, 498); }
        else { const int v = Pz_val((uint32_t)q, b); bar(e, x, y, N[q], b, v, RO[q]); }
    }
    L_txt(246, y0 + 3 * h, T("ENTRADA SATURADA (OVF)", "INPUT OVERLOAD (OVF)"), 0, e->tinta);
    L_dcha(472, y0 + 3 * h, P[P_OVF] > 0 ? T("SI", "YES") : "NO", 0, P[P_OVF] > 0 ? 0xF04030 : e->vivo);
}
static void h_eq(const Estilo *e, int y0, int alto)
{
    static const uint8_t NP[4] = { P_EQB, P_EQT, P_EQTB, P_EQTT };
    const char *const N[4] = { T("GRAVES AL OIR", "RX BASS"), T("AGUDOS AL OIR", "RX TREBLE"), T("GRAVES AL HABLAR", "TX BASS"), T("AGUDOS AL HABLAR", "TX TREBLE") };
    const int h = alto / 3;
    char b[16];
    titulo(e, T("ECUALIZADOR", "EQUALIZER"));
    strcpy(b, R_modo()); L_dcha(388, e->hoja_y + 8, b, 1, e->tinta);
    for (int i = 0; i < 4; i++) {
        const int32_t v = P[NP[i]];
        desliza(e, i < 2 ? 8 : 246, y0 + h * (i & 1), 226, h, N[i], v < 0 ? "--" : signo(b, v - 5), NP[i], 10, 1, A_EQ);
    }
    if (P[P_EQH] < 0) strcpy(b, "--"); else if (!P[P_EQH]) strcpy(b, T("NO", "OFF")); else strcpy(F_num(b, P[P_EQH] * 100), " Hz");
    ajuste(e, 8, y0 + 2 * h, 226, h - 4, T("CORTA BAJO", "CUT BELOW"), b, A_EQH, 1);
    if (P[P_EQL] < 0) strcpy(b, "--"); else if (P[P_EQL] >= 25) strcpy(b, T("NO", "OFF")); else strcpy(F_num(b, P[P_EQL] * 100), " Hz");
    ajuste(e, 246, y0 + 2 * h, 226, h - 4, T("CORTA SOBRE", "CUT ABOVE"), b, A_EQL, 1);
}
static const char *const PA[9] = { "10 Hz", "100 Hz", "1 kHz", "5 kHz", "9 kHz", "10 kHz", "12.5 kHz", "20 kHz", "25 kHz" };
static void h_tec(const Estilo *e, int y0, int alto)
{
    static const char *const DI[10] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" };
    titulo(e, T("TECLEAR", "KEYPAD"));
    L_redonda(110, e->hoja_y + 5, 130, 24, 0x000000, 0x000000, e->borde);
    if (R_tec[0]) L_dcha(234, e->hoja_y + 9, R_tec, 2, e->tinta);
    L_txt(248, e->hoja_y + 11, T("7.074 o 7074", "7.074 or 7074"), 0, L_mezcla(0, e->tinta, 10));
    Tecla t[14];
    for (int i = 0; i < 10; i++) t[i < 5 ? i : i + 2] = (Tecla){ DI[(i + 1) % 10], 0, 0, A_TEC, (i + 1) % 10 };
    t[5] = (Tecla){ ".", 0, 0, A_TEC, 10 };
    t[6] = (Tecla){ T("BORRA", "DEL"), 0, 0, A_TEC, 11 };
    t[12] = (Tecla){ T("PASO", "STEP"), DE(P_PASO, PA, 9), 0, A_PASO, 0 };
    t[13] = (Tecla){ T("IR", "GO"), 0, R_tec[0] != 0, A_TEC, 12 };
    rejilla(e, t, 14, 7, y0, alto / 2);
}
static void h_aju(const Estilo *e, int y0, int alto)
{
    const char *const si = T("SI", "ON"), *const no = T("NO", "OFF");
    char b[16];
    const int h = alto * 4 / 11;
    titulo(e, T("AJUSTES", "SETTINGS"));
    const Tecla t[6] = {
        { T("IDIOMA", "LANGUAGE"), T("ESPAÑOL", "ENGLISH"), 0, A_IDIOMA, 0 }, { T("BLOQUEO", "DIAL LOCK"), SN(P_LOCK), P[P_LOCK] > 0, A_LOCK, 0 },
        { T("PASO DEL DIAL", "DIAL STEP"), DE(P_PASO, PA, 9), 0, A_PASO, 0 }, { T("DECIR FREC.", "SPEAK FREQ."), 0, 0, A_HABLA, 0 }, { T("VFO A LA VEZ", "VFOS SHOWN"), X_vista & 128u ? "1" : "2", 0, A_VISTA, 128 }, { T("VER LA RADIO", "SEE RADIO"), 0, 0, A_RADIO, 0 } };
    rejilla(e, t, 6, 3, y0, h);
    desliza(e, 8, y0 + 2 * h, 464, alto - 2 * h, T("BRILLO DE LA PANTALLA", "SCREEN BRIGHTNESS"), por(b, P[P_BRILLO]), P_BRILLO, 255, 0, A_NIVEL);
}
static void h_menu(const Estilo *e, int y0, int alto)
{
    if (e->n[0] != 'K') { V_funciones(e); return; }
    titulo(e, "MENU");
    const Tecla t[16] = { { T("RECEPCION", "RECEIVE"), 0, 0, A_HOJA, H_RX }, { T("TRANSMISION", "TRANSMIT"), 0, 0, A_HOJA, H_TX }, { "CW", 0, 0, A_HOJA, H_CW }, { T("FM Y TONOS", "FM, TONES"), 0, 0, A_HOJA, H_FM },
        { T("SPLIT Y RIT", "SPLIT, RIT"), 0, 0, A_HOJA, H_SPLIT }, { T("MEMORIAS", "MEMORIES"), 0, 0, A_HOJA, H_MEM }, { T("BARRIDO", "SCAN"), 0, 0, A_HOJA, H_SCAN }, { T("TECLEAR", "KEYPAD"), 0, 0, A_HOJA, H_TEC },
        { T("ESPECTRO", "SCOPE"), 0, 0, A_HOJA, H_ONDA }, { T("MEDIDORES", "METERS"), 0, 0, A_HOJA, H_MED }, { T("ECUALIZADOR", "EQUALIZER"), 0, 0, A_HOJA, H_EQ }, { T("NIVELES", "LEVELS"), 0, 0, A_HOJA, H_NIVEL },
        { T("AJUSTES", "SETTINGS"), 0, 0, A_HOJA, H_AJU }, { T("VER LA RADIO", "SEE RADIO"), 0, 0, A_RADIO, 0 }, { T("AYUDA", "HELP"), 0, 0, A_AYUDA, 0 }, { T("CERRAR APP", "CLOSE APP"), 0, 0, A_CIERRA, 0 } };
    rejilla(e, t, 16, 4, y0, alto / 4);
}
void Hoja_pinta(const Estilo *e)
{
    static void (*const F[H_N])(const Estilo *, int, int) = { 0, h_banda, h_modo, h_nivel, h_onda, h_menu, h_rx, h_tx, h_cw, h_fm, h_split, h_mem, h_scan, h_med, h_eq, h_tec, h_aju, h_onda2, h_aud };
    const int y0 = e->hoja_y + 36;
    if (hoja && hoja < H_N) F[hoja](e, y0, LH - y0 - 2);
}
