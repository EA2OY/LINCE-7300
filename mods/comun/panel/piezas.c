/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - PANELES, piezas que usan varios estilos: medidores con escalas en arco, el sonido, el filtro y el espectro en relieve. */
#include <string.h>
#include "panel.h"
#define FONDO  0x000000
#define BLANCO 0xF8F8F8
#define GRIS   0x808080
#define ROJO   0xF82008
#define AMBAR  0xF8A010
#define LILA   0x6868F8
volatile uint32_t X_vista;                               /* 1 cascada; 2 sin el sonido; 4 y 8 el tiempo de la onda; 16 el sonido hasta 6 kHz; 32 y 64 el segundo medidor */
void X_toca(int g)
{
    const uint32_t v = X_vista;
    X_vista = g == 16384 ? (v >> 14 & 3u) > 1u ? v & ~49152u : v + 16384u : g == 4 ? (v >> 2 & 3u) > 1u ? v & ~12u : v + 4u : g == 32 ? (v >> 5 & 3u) == 3u ? v & ~96u : v + 32u : v ^ (uint32_t)g;
}

/* ---- el sonido: audio.rx, 48 kHz, a 12 kHz ---- */
#define NF 512
static int16_t ani[2048];
static volatile uint32_t an_w;
void X_audio(const int16_t *x)                           /* en una interrupcion */
{
    uint32_t w = an_w;
    for (int i = 0; i < IC_AUDIO_RX_BLOCK; i += 4) ani[w++ & 2047u] = (int16_t)((x[i] + x[i + 1] + x[i + 2] + x[i + 3]) / 4);
    an_w = w;
}
static const int16_t SQ[129] = {
    0, 402, 804, 1206, 1608, 2009, 2410, 2811, 3212, 3612, 4011, 4410, 4808, 5205, 5602, 5998, 6393, 6786, 7179, 7571,
    7962, 8351, 8739, 9126, 9512, 9896, 10278, 10659, 11039, 11417, 11793, 12167, 12539, 12910, 13279, 13645, 14010, 14372, 14732, 15090,
    15446, 15800, 16151, 16499, 16846, 17189, 17530, 17869, 18204, 18537, 18868, 19195, 19519, 19841, 20159, 20475, 20787, 21096, 21403, 21705,
    22005, 22301, 22594, 22884, 23170, 23452, 23731, 24007, 24279, 24547, 24811, 25072, 25329, 25582, 25832, 26077, 26319, 26556, 26790, 27019,
    27245, 27466, 27683, 27896, 28105, 28310, 28510, 28706, 28898, 29085, 29268, 29447, 29621, 29791, 29956, 30117, 30273, 30424, 30571, 30714,
    30852, 30985, 31113, 31237, 31356, 31470, 31580, 31685, 31785, 31880, 31971, 32057, 32137, 32213, 32285, 32351, 32412, 32469, 32521, 32567,
    32609, 32646, 32678, 32705, 32728, 32745, 32757, 32765, 32767,
};
static int32_t se(uint32_t a)                            /* 512 pasos la vuelta */
{
    a &= 511u;
    const uint32_t b = a & 255u;
    const int32_t v = SQ[b <= 128u ? b : 256u - b];
    return a < 256u ? v : -v;
}
static int32_t re[NF], im[NF];
static uint8_t af[NF / 2];                               /* 0 a 100, con caida lenta */
static int32_t log8(uint32_t v) { int32_t e = 0; if (!v) return 0; while (v >= 512u) { v >>= 1; e++; } while (v < 256u && e > -8) { v <<= 1; e--; } return (e + 8) * 256 + (int32_t)(v & 255u); }      /* 256 por cada doble */
static void espectro(uint32_t fin)
{
    for (uint32_t i = 0; i < NF; i++) {                  /* ventana de Hann */
        uint32_t r = 0;
        for (uint32_t b = 0; b < 9; b++) r |= (i >> b & 1u) << (8u - b);
        re[r] = ani[(fin - NF + i) & 2047u] * ((32767 - se(i + 128u)) / 2) / 4096;
        im[r] = 0;
    }
    for (uint32_t n = 2; n <= NF; n <<= 1)
        for (uint32_t k = 0; k < n / 2; k++) {
            const int32_t c = se(k * (NF / n) + 128u), s = -se(k * (NF / n));
            for (uint32_t i = k; i < NF; i += n) {
                const uint32_t j = i + n / 2;
                const int32_t a = (int32_t)(((int64_t)re[j] * c - (int64_t)im[j] * s) >> 15), b = (int32_t)(((int64_t)re[j] * s + (int64_t)im[j] * c) >> 15);
                re[j] = (re[i] - a) / 2; im[j] = (im[i] - b) / 2;
                re[i] = (re[i] + a) / 2; im[i] = (im[i] + b) / 2;
            }
        }
    for (uint32_t i = 0; i < NF / 2; i++) {
        const uint32_t a = (uint32_t)(re[i] < 0 ? -re[i] : re[i]), b = (uint32_t)(im[i] < 0 ? -im[i] : im[i]);
        int32_t v = (log8(a > b ? a + b / 2 : b + a / 2) - 4 * 256) * 100 / (12 * 256);      /* doce dobles: 72 dB */
        v = v < 0 ? 0 : v > 100 ? 100 : v;
        af[i] = (uint8_t)(v >= af[i] ? v : af[i] - (af[i] - v + 3) / 4);
    }
}

static uint32_t af_w;
static void oye(void) { const uint32_t w = an_w; if (w - af_w > 500u) { af_w = w; espectro(w); } }
uint32_t Pz_oido(void) { return an_w >> 8; }

/* ---- los medidores: las escalas son arcos, y la aguja va del de arriba al de abajo ---- */
/* las marcas estan donde la radio pone su aguja: 0143 son 50 W, 0213 son 100 W, 0120 es ROE 3... y no a distancias iguales */
static const struct { const char *n; int16_t rojo; uint8_t k; int16_t p[8]; const char *t[8]; } ESC[7] = {
    { "PO", 1001, 4, { 195, 368, 561, 835 }, { "10", "25", "50", "100" } }, { "COMP", 667, 3, { 333, 667, 1000 }, { "10", "20", "30" } }, { "ALC", 600, 3, { 0, 300, 600 }, { "0", "50", "100" } },
    { "VDD", 1001, 4, { 0, 333, 667, 1000 }, { "10", "12", "14", "16" } }, { "ID", 920, 5, { 200, 400, 600, 800, 1000 }, { "5", "10", "15", "20", "25" } }, { "SWR", 474, 5, { 0, 188, 316, 474, 763 }, { "1", "1.5", "2", "3", "5" } },
    { "S", 498, 8, { 55, 166, 277, 387, 498, 665, 832, 1000 }, { "1", "3", "5", "7", "9", "+20", "+40", "+60" } } };
const char *Pz_nom(uint32_t q) { return ESC[q].n; }
static int arco_y(const Arco *a, int x) { const int m = (a->xl + a->xr) / 2, d = x - m, h = (a->xr - a->xl) / 2; return a->y * 16 + d * d * 16 * 5 / (h * h); }
static int arco_x(const Arco *a, int v) { return a->xl + (a->xr - a->xl) * v / 1000; }
static void arco(int ox, const Arco *a, int de, int hasta, int g, uint32_t c)
{
    int xa = arco_x(a, de), ya = arco_y(a, xa);
    for (int x = xa + 6;; x += 6) {
        const int f = arco_x(a, hasta), xb = x > f ? f : x, yb = arco_y(a, xb);
        L_linea((ox + xa) * 16 + 8, ya + 8, (ox + xb) * 16 + 8, yb + 8, g, c);
        if (xb == f) break;
        xa = xb; ya = yb;
    }
}
/* una escala entera: el arco, sus marcas, las cifras encima y el nombre a la izquierda. Ocupa de y - 14 a y + 6 */
void Pz_escala(int ox, const Arco *a, uint32_t q, uint32_t c, uint32_t cr)
{
    const int r = ESC[q].rojo > 1000 ? 1000 : ESC[q].rojo;
    arco(ox, a, 0, r, 18, c);
    if (r < 1000) arco(ox, a, r, 1000, 28, cr);
    for (int i = 0; i < ESC[q].k; i++) {
        const int v = ESC[q].p[i], x = arco_x(a, v), y = arco_y(a, x) / 16, w = L_ancho(ESC[q].t[i], 5), en = v > r || (v == r && q != 6u && q != 4u);
        L_caja(ox + x, y - 3, 1, 3, en ? cr : c);
        int tx = ox + x - w / 2;
        if (tx + w > ox + a->xr + 6) tx = ox + a->xr + 6 - w;
        L_txt(tx, y - 13, ESC[q].t[i], 5, en ? cr : c);
    }
    if (q == 6u) for (int i = 1; i < 5; i++) { const int x = arco_x(a, 110 * i + 1); L_caja(ox + x, arco_y(a, x) / 16 - 2, 1, 2, c); }      /* S2, S4, S6, S8 */
    L_txt(ox + a->xn, arco_y(a, a->xl) / 16 - 9, ESC[q].n, 5, c);
}
void Pz_aguja(int ox, const Arco *a, const Arco *b, int v, int g)
{
    const int x0 = arco_x(a, v), x1 = arco_x(b, v), y0 = arco_y(a, x0) - 5 * 16, y1 = arco_y(b, x1) + 3 * 16;
    L_linea((ox + x0) * 16 + 8, y0, (ox + x1) * 16 + 8, y1, g, ROJO);
}
#ifdef PANEL_I
void Pz_segmentos(int x, int y, int w, uint32_t q, int v, int top, int viva)
{
    const int x0 = x + 26, an = w - 32, n = an / 4;
    const uint32_t c = viva ? 0xE0E4E8 : 0x606468, r = viva ? 0xF05040 : 0x703028;
    L_txt(x, y + 8, ESC[q].n, 5, c);
    for (int i = 0; i < ESC[q].k; i++) {                 /* las cifras, y una raya hasta la barra */
        const int p = ESC[q].p[i], xx = x0 + an * p / 1000, a = L_ancho(ESC[q].t[i], 5), rj = p > ESC[q].rojo || (p == ESC[q].rojo && q != E_S && q != E_ID);
        int tx = xx - a / 2;
        if (tx + a > x + w + 4) tx = x + w + 4 - a;
        L_txt(tx, y, ESC[q].t[i], 5, rj ? r : c);
    }
    for (int i = 0; i < n; i++) {
        const int m = i * 1000 / n, rj = m >= ESC[q].rojo, on = m < v;
        L_caja(x0 + 4 * i, y + 10, 3, 8, on ? rj ? 0xF03020 : q == E_S ? 0x48C8F8 : 0x30C050 : rj ? 0x381410 : 0x182028);
    }
    if (top > 0) L_caja(x0 + 4 * (top * (n - 1) / 1000), y + 10, 3, 8, 0xF8F8F8);
}
#endif
void Pz_dec1(char *b, int v, const char *u) { F_num(b, v / 10); const uint32_t k = (uint32_t)strlen(b); b[k] = '.'; b[k + 1u] = (char)('0' + v % 10); strcpy(b + k + 2u, u); }
static int va[3];
int Pz_cae(int i, int v) { va[i] += v > va[i] ? (v - va[i] + 2) / 3 : -((va[i] - v + 6) / 7); return va[i]; }
int Pz_va(int i) { return va[i]; }
int Pz_tope(int v) { static int m; static uint32_t t0; if (v >= m || R_ms - t0 > 1500u) { m = v; t0 = R_ms; } return m; }
static int tope(int v) { return v < 0 ? 0 : v > 1000 ? 1000 : v; }
int Pz_uno(void) { char b[16]; return P[P_TX] > 0 ? Pz_val(0, b) : tope(M_s(P[P_S], b)); }
/* el segundo, a elegir: ALC, tension, corriente o ROE */
int Pz_dos(char *b) { return Pz_val(2u + (X_vista >> 5 & 3u), b); }
/* lo que marca la aguja, de 0 a 1000, y el valor en letra */
int Pz_val(uint32_t q, char *b)
{
    const int tx = P[P_TX] > 0;
    if ((q != 3u && !tx) || (q == 3u && P[P_VD] < 0)) { strcpy(b, "--"); return 0; }
    switch (q) {
    case 0: strcpy(F_num(b, M_w(P[P_PO])), " W"); return tope(P[P_PO] * 1000 / 255);
    case 1: { const int c = M_comp(P[P_COM]); strcpy(F_num(b, c), " dB"); return tope(c * 1000 / 30); }
    case 3: { const int d = M_vd(P[P_VD]); Pz_dec1(b, d, " V"); return tope((d - 100) * 1000 / 60); }
    case 4: { const int d = M_id(P[P_ID]); Pz_dec1(b, d, " A"); return tope(d * 1000 / 250); }
    case 5: { const int s = M_swr(P[P_SWR]); if (s > 100) strcpy(b, "> 10"); else Pz_dec1(b, s, ""); return tope(P[P_SWR] * 1000 / 255); }
    default: { const int a = P[P_ALC] > 0 ? P[P_ALC] : 0; strcpy(F_num(b, a * 100 / 120), " %"); return tope(a * 5); }
    }
}

/* lo que deja pasar el filtro, y dentro el sonido que pasa */
void Pz_filtro(int x0, int y0, int w, int h, uint32_t c, uint32_t suelo)
{
    L_marco(x0, y0, w, h, 0x404840);
    const int32_t a = R_hz_ancho();
    if (a <= 0) return;
    oye();
    const int cx = x0 + w / 2, me = w * 3 / 8, m = me * 3 / 10 + me * 7 / 10 * (int)(a > 3600 ? 3600 : a) / 3600, md = P[P_MODO], pa = y0 + 3, pb = y0 + h - 3;
    const int d1 = P[P_PBT1] < 0 ? 0 : (int)(P[P_PBT1] - 128) * m / 128, d2 = P[P_PBT2] < 0 ? 0 : (int)(P[P_PBT2] - 128) * m / 128;
    const int l = cx - m + (d1 > d2 ? d1 : d2), r = cx + m + (d1 < d2 ? d1 : d2);
    const int32_t tono = md == 3 || md == 7 ? 300 + (P[P_PITCH] < 0 ? 300 : P[P_PITCH] * 600 / 255) : md == 4 || md == 8 ? 2210 : md == 0 || md == 1 ? 1500 : a / 4;
    const int32_t aa = md == 2 || md == 5 ? a / 2 : a;       /* en AM y FM, el sonido es la mitad de ancho */
    if (P[P_TX] <= 0)
        for (int x = x0 + 2; x < x0 + w - 2; x++) {
            const int32_t q = tono + (x - cx) * aa / (2 * m), k = q * 512 / 12000;
            if (k < 1 || k > 255) continue;
            const int v = af[k] * (h - 11) / 100;
            L_caja(x, pb - v, 1, v, x & 1 ? 0x909088 : 0x686860);
        }
    if (r > l) {
        const int g = w > 90 ? 28 : 22;
        L_linea(l * 16, pa * 16, r * 16, pa * 16, g, c);
        L_linea(l * 16, pa * 16, (l - w / 20) * 16, pb * 16, g, c); L_linea(r * 16, pa * 16, (r + w / 20) * 16, pb * 16, g, c);
        if (suelo != c) L_caja(l - w / 20, pb, r - l + w / 10, 2, suelo);
        else { L_caja(x0 + 2, pb, l - w / 20 - x0 - 2, 1, c); L_caja(r + w / 20, pb, x0 + w - 2 - r - w / 20, 1, c); }
    }
    if ((d1 || d2) && w > 90) L_txt(x0 + 3, y0 + 1, "PBT", 0, AMBAR);
    if (P[P_MN] > 0 && P[P_NPOS] >= 0) {
        const int x = cx - m + 2 * m * (int)P[P_NPOS] / 255;
        L_caja(x, y0 + 2, 1, h - 4, AMBAR); L_redonda(x - 5, y0 + 1, 11, 11, AMBAR, AMBAR, AMBAR); L_centro(x - 5, 11, y0 + 1, "N", 0, 0x000000);
    }
}
uint32_t Pz_k_filtro(void)
{
    static const uint8_t K[] = { P_MODO, P_FIL, P_ANCHO, P_PBT1, P_PBT2, P_NPOS, P_MN, P_PITCH, P_TX };
    uint32_t h = K_(3 + idioma, (int32_t)(an_w / 1000u));
    for (uint32_t i = 0; i < sizeof K; i++) h = K_(h, P[K[i]]);
    return h;
}
void Pz_barras(int x0, int y0, int w, int h)             /* el sonido, de 0 a 3 kHz */
{
    L_marco(x0, y0, w, h, 0x404840);
    if (P[P_TX] > 0) return;
    oye();
    for (int i = 0; i < w - 4; i++) { const int k = 1 + i * 127 / (w - 4), v = af[k] * (h - 6) / 100; L_caja(x0 + 2 + i, y0 + h - 3 - v, 1, v, i & 1 ? 0x909088 : 0x686860); }
}

/* ---- el espectro en relieve, o curva y cascada ---- */
#define NB REL_N
#define PB 160
static uint8_t bar[NB][PB];
static int32_t b_low[NB], b_an[NB];                      /* donde empezaba cada barrido, y su ancho: al mover el dial, lo de antes se queda en su frecuencia */
static uint32_t bn, vista;                              /* los ultimos barridos, a 160 puntos */
static void guarda(void)
{
    if (R_onda.seq == vista) return;
    b_low[bn % NB] = R_onda.low;
    b_an[bn % NB] = R_onda.high - R_onda.low;
    uint8_t *q = bar[bn++ % NB];
    vista = R_onda.seq;
    for (int i = 0; i < PB; i++) {
        const int a = i * 475 / PB;
        uint8_t m = R_onda.level[a];
        for (int k = 1; k < 3 && a + k < 475; k++) if (R_onda.level[a + k] > m) m = R_onda.level[a + k];
        q[i] = m > 160 ? 160 : m;
    }
}
static const uint8_t *Rel_fila(uint32_t k) { guarda(); return k < bn && k < NB ? bar[(bn - 1u - k) % NB] : 0; }
const char *Pz_centro(void) { static const char *const N[4] = { "CENTER", "FIX", "SCROLL-C", "SCROLL-F" }; const int32_t v = P[P_SFIJO]; return N[v > 0 && v < 4 ? v : 0]; }
/* lo mas alto de los ultimos segundos, para una raya fina encima de la curva */
static uint8_t pico[475];
static int32_t p_low, p_an;
const uint8_t *Pz_pico(void)
{
    static uint32_t s0, n;
    if (R_onda.low != p_low || R_onda.high - R_onda.low != p_an) { memset(pico, 0, sizeof pico); p_low = R_onda.low; p_an = R_onda.high - R_onda.low; }
    if (R_onda.seq != s0) {
        s0 = R_onda.seq; n++;
        for (int i = 0; i < 475; i++) if (R_onda.level[i] >= pico[i]) pico[i] = R_onda.level[i]; else if (!(n & 3u)) pico[i]--;
    }
    return pico;
}
/* al mover el dial, la cascada se corre: cada senal sigue en su frecuencia */
void Pz_corre(int x, int w, int ya, int yb, uint32_t fondo)
{
    static int32_t low, an;
    const int32_t a = R_onda.high - R_onda.low;
    const uint8_t f = C(fondo);
    if (a <= 0) return;
    if (a != an) { an = a; low = R_onda.low; return; }
    const int32_t d = R_onda.low - low;
    if (!d) return;
    const int64_t p64 = (int64_t)d * w / a;
    const int p = p64 > w ? w : p64 < -w ? -w : (int)p64, m = p < 0 ? -p : p;
    if (!p) return;                                      /* menos de un punto: se junta con lo siguiente */
    low = m == w ? R_onda.low : low + (int32_t)((int64_t)p * a / w);
    for (int y = ya; y < yb; y++) {
        uint8_t *q = lz + y * LW + x;
        if (p > 0) { memmove(q, q + m, (uint32_t)(w - m)); memset(q + w - m, f, (uint32_t)m); }
        else { memmove(q + m, q, (uint32_t)(w - m)); memset(q, f, (uint32_t)m); }
    }
}
static void rotulos(int y1)                              /* debajo: el centro, y lo que hay a cada lado */
{
    const int32_t w = R_onda.high - R_onda.low, m = R_onda.low + w / 2;
    char s[20];
    L_caja(0, y1 + 1, 480, 1, 0xC0C0C0);
    L_caja(0, y1 + 2, 480, 11, FONDO);
    for (int i = 0; i <= 10; i++) L_caja(i * 479 / 10, y1 + 1, 1, i & 1 ? 2 : 4, 0xC0C0C0);
    F_hz(s, (uint32_t)m); L_centro(190, 100, y1 + 2, s, 0, BLANCO);
    for (int i = 1; i < 5; i++) {
        if (i == 0) continue;
        const int k = i < 3 ? i - 3 : i - 2;             /* -2, -1, 1, 2 quintos del ancho */
        const int32_t f = w / 5 * k, a = f < 0 ? -f : f;
        s[0] = f < 0 ? '-' : '+'; F_num(s + 1, a / 1000);
        uint32_t n = (uint32_t)strlen(s);
        if (a % 1000) { s[n++] = '.'; s[n++] = (char)('0' + a / 100 % 10); }
        s[n++] = 'K'; s[n] = 0;
        L_centro(240 + k * 96 - 30, 60, y1 + 2, s, 0, 0xC0C0C0);
    }
}
static uint32_t tinte(int modo, int z, int j, int en)     /* modo 0: de lila, delante, a magenta, al fondo, y lo que se oye de rojo a celeste; 1: de azul a rojo, el ruido oscuro; 2: segun la altura */
{
    static const uint32_t ARCO[6] = { 0x083858, 0x1890B0, 0x30D080, 0xC8E030, 0xF89020, 0xF82818 };
    if (modo == 0) return L_mezcla(en ? L_mezcla(0xD81010, 0x70B0F8, z * 16 / 6) : L_mezcla(0x4040E0, 0xB000A8, z * 16 / 6), en ? 0xFFFFFF : 0xF0E8FF, j * 3) & 0xF8F8F8u;
    if (modo == 2) return ARCO[j];
    const uint32_t c = L_mezcla(0x3860F8, 0xE82028, z * 16 / 6);
    return (j < 3 ? L_mezcla(c, 0x000000, 11 - 5 * j) : L_mezcla(c, 0xFFFFFF, (j - 3) * 3)) & 0xF8F8F8u;
}
static void relieve(int y0, int y1, int nf, int alto, int xa, int xb, int modo)
{
    const int d = 84 / nf, paso_y = nf > 14 ? 3 : 2;
    for (int i = 0; i < 4; i++) {                        /* las paredes, a los lados */
        const int f = nf * paso_y, y = y1 - i * alto / 3;
        L_linea(0, y * 16, 84 * 16, (y - f) * 16, 12, 0x383838); L_linea(479 * 16, y * 16, 395 * 16, (y - f) * 16, 12, 0x383838);
    }
    for (int i = 0; i < 5; i++) { const int x = 84 * i / 4, y = y1 - nf * paso_y * i / 4; L_linea(x * 16, y * 16, x * 16, (y - alto) * 16, 12, 0x383838); L_linea((479 - x) * 16, y * 16, (479 - x) * 16, (y - alto) * 16, 12, 0x383838); }
    for (int k = nf - 1; k >= 0; k--) {
        const uint8_t *q = Rel_fila((uint32_t)k);
        if (!q) continue;
        const uint32_t nb = (bn - 1u - (uint32_t)k) % NB;
        const int32_t anc = R_onda.high - R_onda.low;
        if (anc <= 0 || b_an[nb] != anc) continue;       /* otro ancho: no se puede comparar */
        const int32_t dl = R_onda.low - b_low[nb];
        const int co = dl > anc || dl < -anc ? 100000 : (int)((int64_t)dl * 160 * 16 / anc);
        const int y = y1 - k * paso_y, x0 = k * d, an = 480 - 2 * x0, z = k * 7 / nf;
        uint8_t c[2][6];
        for (int j = 0; j < 6; j++) { c[0][j] = C(tinte(modo, z, j, 0)); c[1][j] = C(tinte(modo, z, j, modo == 0)); }
        for (int i = 0; i < an; i++) {
            const int p = i * 160 * 16 / an + co, fuera = p < 0 || p >= 160 * 16, i0 = fuera ? 0 : p >> 4, i1 = i0 < 159 ? i0 + 1 : i0, v = fuera ? 0 : (q[i0] * (16 - (p & 15)) + q[i1] * (p & 15)) / 16, x = x0 + i, fx = i * 480 / an, en = fx >= xa && fx < xb;
            int t = y - v * alto / 160;
            if (t < y0) t = y0;
            for (int yy = t; yy <= y; yy++) {
                const int s = modo == 2 ? (y - yy) * 160 / alto : yy < t + 2 ? v : v * 2 / 3, j = s > 130 ? 5 : s > 100 ? 4 : s > 70 ? 3 : s > 45 ? 2 : s > 25 ? 1 : 0;
                lz[yy * LW + x] = c[en][j];
            }
        }
    }
}
uint8_t Pz_calor(int v)                                  /* de azul oscuro a rojo, en veinte pasos */
{
    static const uint32_t c[6] = { 0x000048, 0x1838C0, 0x20A8D8, 0x70E080, 0xF0E040, 0xF03018 };
    const int k = v >= 160 ? 24 : v < 0 ? 0 : v * 25 / 160;
    return C(L_mezcla(c[k / 5], c[k / 5 + 1], k % 5 * 16 / 5) & 0xF8F8F8u);
}
static uint32_t visto, limpia = 1;
void Pz_onda(int oy, int fin_m, int fin_s, int modo)      /* fin: la fila de despues, con el sonido debajo y sin el; modo: 0 estilo X, 1 estilo Y */
{
    static const char *const VE[3] = { "FAST", "MID", "SLOW" };
    const int multi = !(X_vista & 2u), fin = multi ? fin_m : fin_s, y1 = fin - 13, y0 = oy + 13;
    const uint8_t antes = lz[(y1 + 1) * LW + 1];
    static int era;
    if (era != fin * 512 + oy) { era = fin * 512 + oy; limpia = 1; }
    char s[40];
    L_caja(0, oy, 480, 12, modo ? FONDO : 0x202820);
    if (!modo) L_txt(6, oy, "MAIN", 0, LILA);
    strcpy(s, Pz_centro());
    if (P[P_SVEL] >= 0 && P[P_SVEL] < 3) strcat(strcat(s, " | "), VE[P[P_SVEL]]);
    strcat(s, " | SPAN ");
    F_num(s + strlen(s), (R_onda.high - R_onda.low) / 1000);
    strcat(s, "kHz");
    if (R_hay_onda) L_dcha(476, oy, s, 0, LILA);
    if (P[P_HOLD] > 0) L_txt(modo ? 6 : 46, oy, "HOLD", 0, 0xF8A010);
    if (!R_hay_onda) {
        L_caja(0, oy + 12, 480, fin - oy - 12, FONDO);
        L_centro(0, 480, (y0 + y1) / 2 - 12, T("SIN DATOS DE ESPECTRO", "NO SCOPE DATA"), 1, GRIS);
        L_centro(0, 480, (y0 + y1) / 2 + 8, T("Toca aqui para encenderlo", "Touch here to turn it on"), 0, LILA);
        Z_pon(0, oy, 480, fin - oy, A_SCOPE, 0);
        limpia = 1;
        return;
    }
    const int32_t w = R_onda.high - R_onda.low;
    int32_t lo, hi;
    R_banda_paso(&lo, &hi);
    int xd = -1, xa = 0, xb = 0;
    if (w > 0) {
        xd = (int)((int64_t)((int32_t)R_hz - R_onda.low) * 479 / w);
        xa = (int)((int64_t)((int32_t)R_hz + lo - R_onda.low) * 479 / w);
        xb = (int)((int64_t)((int32_t)R_hz + hi - R_onda.low) * 479 / w);
        if (xb == xa) xb++;
    }
    if (X_vista & 1u) {                                  /* la curva, y debajo la cascada */
        const int cy = y0 + (y1 - y0) * (multi ? 50 : 40) / 100;
        const uint8_t *const pc = Pz_pico();
        if (limpia || antes != C(0xC0C0C0)) L_caja(0, cy, 480, y1 + 1 - cy, 0x000048);
        else Pz_corre(0, 480, cy, y1 + 1, 0x000048);
        L_caja(0, oy + 12, 480, cy - oy - 12, FONDO);
        for (int i = 1; i < 10; i++) L_caja(48 * i, y0, 1, cy - y0, 0x282828);
        for (int y = y0 + 9; y < cy; y += 10) L_caja(0, y, 480, 1, 0x282828);
        int ya = 0;
        const uint8_t t = C(BLANCO), r = C(0x3838C0), en = C(0xD81010);
        for (int i = 0; i < 480; i++) {
            const int a = i * 475 / 480, n = R_onda.level[a], y = cy - 1 - (n > 160 ? 160 : n) * (cy - y0 - 2) / 160, p = i && ya < y ? ya : y, q = i && ya > y ? ya : y;
            for (int k = q + 1; k < cy; k++) lz[k * LW + i] = i >= xa && i < xb ? en : r;
            const int yp = cy - 1 - (pc[a] > 160 ? 160 : pc[a]) * (cy - y0 - 2) / 160;
            if (yp < p - 1) lz[yp * LW + i] = C(0x787898);
            for (int k = p; k <= q; k++) lz[k * LW + i] = t;
            ya = y;
        }
        if (R_onda.seq != visto) {
            for (int y = y1; y > cy; y--) memcpy(lz + y * LW, lz + (y - 1) * LW, 480);
            for (int i = 0; i < 480; i++) { const int v = R_onda.level[i * 475 / 480]; lz[cy * LW + i] = Pz_calor(v); }
        }
        limpia = 0;
    } else {
        L_caja(0, oy + 12, 480, y1 + 1 - oy - 12, FONDO);
        relieve(y0, y1, multi ? 11 : REL_N, multi ? 20 : fin_s - oy > 140 ? 58 : fin_s - oy > 122 ? 42 : 38, xa, xb, modo ? multi ? 2 : 1 : 0);
        limpia = 1;
    }
    visto = R_onda.seq;
    rotulos(y1);
    if (xd >= 0 && xd < 480) {                           /* el dial: una raya y su triangulo */
        L_caja(xd, y0, 1, y1 - y0, X_vista & 1u ? BLANCO : 0xF83020);
        for (int i = 0; i < 5; i++) L_caja(xd - 4 + i, y0 + i, 9 - 2 * i, 1, ROJO);
    }
    Z_pon(0, oy + 14, 480, fin - oy - 14, A_ONDA, 0);
    Z_pon(0, oy, 480, 14, A_HOJA, H_ONDA2);
}
uint32_t Pz_k_onda(void) { return K_(K_(K_(K_(K_(K_(K_(6, (int32_t)R_onda.seq), (int32_t)R_hay_onda), (int32_t)R_hz), R_onda.low), P[P_ANCHO] + 100 * P[P_MODO] + (int32_t)idioma), (int32_t)X_vista & 3), P[P_HOLD] + 4 * P[P_SVEL] + 16 * P[P_SFIJO]); }

/* ---- el sonido: a la izquierda la onda; a la derecha su espectro, con una cascada debajo ---- */
void Pz_sonido(int y0)                                   /* 58 filas desde y0 */
{
    static const uint8_t PASO[4] = { 1, 2, 6, 1 };       /* muestras por punto; 60 puntos por cuadro */
    static const char *const TI[4] = { "5ms/Div", "10ms/Div", "30ms/Div", "5ms/Div" };
    const int ay = y0 + 38;                              /* donde acaba la curva y empieza su cascada */
    static int32_t gan = 400;
    static uint32_t limpio = 1;
    if (X_vista & 2u) { limpio = 1; return; }
    const uint32_t t = X_vista >> 2 & 3u, ps = PASO[t], fin = an_w, seis = X_vista >> 4 & 1u;
    const int tx = P[P_TX] > 0;
    if (limpio || lz[(y0 + 57) * LW + 242] != C(0x404841)) { L_caja(240, y0, 240, 58, FONDO); L_caja(242, ay, 237, 12, 0x000070); }
    limpio = 0;
    L_caja(0, y0, 239, 58, FONDO);
    L_marco(0, y0, 239, 58, 0x404840);
    L_caja(1, y0 + 1, 237, 12, 0x202820);
    L_txt(6, y0 + 1, T("OSCILOSCOPIO", "OSCILLOSCOPE"), 0, LILA); L_dcha(234, y0 + 1, TI[t], 0, LILA);
    for (int i = 1; i < 4; i++) L_caja(1 + 60 * i, y0 + 13, 1, 44, 0x303030);
    for (int i = 0; i < 3; i++) L_caja(1, y0 + 24 + 11 * i, 237, 1, i == 1 ? 0x484848 : 0x303030);
    Z_pon(0, y0, 240, 58, A_VISTA, 4);
    L_caja(240, y0, 240, ay - y0, FONDO);
    L_caja(241, y0, 239, 1, 0x404840); L_caja(241, y0, 1, 58, 0x404840); L_caja(479, y0, 1, 58, 0x404840);
    L_caja(242, y0 + 1, 237, 12, 0x202820);
    L_txt(247, y0 + 1, "AF-FFT", 0, LILA); L_dcha(475, y0 + 1, seis ? "0-6 kHz" : "0-3 kHz", 0, LILA);
    for (int i = 1; i < 3; i++) L_caja(242 + 79 * i, y0 + 13, 1, ay - y0 - 13, 0x303030);
    L_caja(242, y0 + 47, 237, 10, FONDO);
    L_caja(242, y0 + 57, 237, 1, 0x404841);
    for (int i = 0; i < 4; i++) { char s[2] = { (char)('0' + i * (seis ? 2 : 1)), 0 }; if (!i) L_txt(244, y0 + 46, s, 0, 0xC0C0C0); else if (i == 3) L_dcha(477, y0 + 46, s, 0, 0xC0C0C0); else L_centro(232 + 79 * i, 20, y0 + 46, s, 0, 0xC0C0C0); }
    Z_pon(240, y0, 240, 58, A_VISTA, 16);
    if (tx) { L_centro(0, 239, y0 + 32, "TX", 1, ROJO); return; }
    const uint32_t n = 236u * ps;                        /* arranca donde la onda sube por cero, para que no baile */
    uint32_t a = fin - n - 1u;
    for (uint32_t i = 0; i < 400; i++) { const uint32_t q = a - i; if (ani[(q - 1u) & 2047u] < 0 && ani[q & 2047u] >= 0) { a = q; break; } }
    int32_t pico = 0;
    for (uint32_t i = 0; i < n; i++) { const int32_t v = ani[(a + i) & 2047u]; if (v > pico) pico = v; else if (-v > pico) pico = -v; }
    gan = pico > gan ? pico : gan - (gan - pico) / 12;
    if (gan < 60) gan = 60;                              /* sin senal, que no parezca que hay */
    int ya = y0 + 35;
    const uint8_t c = C(0x18C8F8);
    for (int i = 0; i < 236; i++) {
        int32_t mn = 32767, mx = -32768;
        for (uint32_t k = 0; k < ps; k++) { const int32_t v = ani[(a + (uint32_t)i * ps + k) & 2047u]; if (v < mn) mn = v; if (v > mx) mx = v; }
        const int y = y0 + 35 - (int)(mx * 20 / gan), z = y0 + 35 - (int)(mn * 20 / gan), p = ya < y ? ya : y, q = ya > z ? ya : z;
        for (int k = p; k <= q; k++) lz[k * LW + 2 + i] = c;
        ya = (y + z) / 2;
    }
    oye();
    for (int y = y0 + 45; y > ay; y--) memcpy(lz + y * LW + 242, lz + (y - 1) * LW + 242, 237);
    const uint8_t l = C(0x5050E8), p = C(BLANCO);
    for (int i = 0; i < 237; i++) {                      /* 23,4 Hz por casilla */
        const int k = 1 + i * (seis ? 254 : 127) / 237, v = af[k], y = ay - 1 - v * 23 / 100;
        for (int q = y; q < ay; q++) lz[q * LW + 242 + i] = q == y && v > 2 ? p : l;
        lz[ay * LW + 242 + i] = C(L_mezcla(0x000070, 0xF8F8F8, v * 15 / 100) & 0xF8F8F8u);
    }
}
uint32_t Pz_k_sonido(void) { return X_vista & 2u ? 7u : K_(K_(K_(8, (int32_t)(an_w >> 8)), (int32_t)((X_vista & 31u) + 64u * idioma)), P[P_TX] > 0); }


volatile uint32_t V_equis;
const Estilo *Est_de(void)
{
#ifdef PANEL_X
    V_equis = 1;
    return X_vista & 2048u ? &ESTILO_XG : &ESTILO_X;
#elif defined PANEL_I
    return X_vista & 2048u ? &ESTILO_IG : UNO ? &ESTILO_I1 : &ESTILO_I;
#elif defined PANEL_K
    return X_vista & 2048u ? &ESTILO_KG : &ESTILO_K;
#else
    return UNO ? &ESTILO_Y1 : X_vista & 4096u && !(X_vista & 128u) ? &ESTILO_Y2 : &ESTILO_Y;
#endif
}
