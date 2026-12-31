/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: FELD-HELL. El texto llega dibujado y lo lee el ojo */
#include <string.h>
#define MARCO_RADIO
#define FFT_N 512u
#include "../../comun/marco/marco.h"
#include "../../comun/oir.h"
#include "../../comun/fft.h"
#include "../../comun/dial.h"
#include "../../comun/medtx.h"
#include "../../comun/voz.h"
#include "../../comun/adif.h"
#include "hell.h"
#include "ayuda_txt.h"
const char App_marca[] = "hell.listo";
static const char SET[] = "C:\\IC-705\\HELL.SET", ADI[] = "C:\\IC-705\\LINCELOG.ADI";
enum { A_ESPECTRO = 1, A_MAS, A_LETRA, A_TEXTOS, A_FREC, A_MENU, A_TIRA };
enum { M_FREC = 1, M_MENU, M_TEXTOS, TE_LIBRE, TE_CALL, TE_RST, D_LOG };
static struct { uint32_t ver; int16_t incl; uint16_t tono; uint8_t letra, x[3]; } cfg;       /* incl: diezmilesimas */
static int guarda;
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }
#define NR 8192u
static int16_t ring[NR];
static volatile uint32_t rw; static uint32_t rr;
void App_Audio(const int16_t *x) { int16_t y[6]; uint32_t w = rw; Oir_8k(x, y); for (uint32_t i = 0; i < 6u; i++) ring[w++ % NR] = y[i]; rw = w; }

/* ---- transmitir ---- */
static char tx_t[200], su[12], rst[5] = "599", libre[64];
static volatile uint32_t tx_quiere, tx_era;
static uint32_t tx_ms;
static void manda(const char *t)
{
    if (!mi_call[0]) { To_Pon(T("PON TU INDICATIVO EN LA APP FT8", "SET YOUR CALLSIGN IN THE FT8 APP")); return; }
    if (voz_estado != VOZ_NADA && voz_estado != VOZ_LISTA) return;
    P_s(P_s(P_s(tx_t, "..."), t), " ");
    He_Tx(tx_t, cfg.tono);
    Voz_Pide(He_Dura(tx_t) / 8000u + 3u); tx_quiere = 1; tx_ms = ahora; mr_cambio = 1;
}
static int hay_su(void) { if (su[0]) return 1; To_Pon(T("FALTA SU INDICATIVO", "THEIR CALLSIGN IS MISSING")); return 0; }
static void prepara(int i)
{
    char b[200], *p = b;
    if (i && !hay_su()) return;
    if (i) p = P_s(P_s(p, su), " DE "); else p = P_s(p, "CQ CQ CQ DE ");
    p = P_s(p, mi_call);
    if (i == 0) P_s(P_s(P_s(P_s(p, " "), mi_call), " "), "PSE K");
    if (i == 1) P_s(P_s(P_s(p, " "), mi_call), " K");
    if (i == 2) { p = P_s(P_s(P_s(P_s(p, " RST "), rst), " "), rst); if (mi_nombre[0]) p = P_s(P_s(p, " NAME "), mi_nombre); if (mi_qth[0]) p = P_s(P_s(p, " QTH "), mi_qth); P_s(p, " HW? K"); }
    if (i == 3) P_s(p, " TNX FER QSO 73 SK");
    manda(b);
}

/* ---- la radio ---- */
static const uint32_t FR[7] = { 3580000, 7040000, 10137000, 14063000, 18104000, 21063000, 28063000 };
static volatile uint32_t pon_f;
static void sola(void)                                   /* al abrir: a la frecuencia de Hell mas cercana. Si ya se esta por alli, nada */
{
    const uint32_t d = ic_frequency_hz(); uint32_t m = ~0u, k = 0;
    for (uint32_t i = 0; i < 7u; i++) { const uint32_t l = Fr_Lejos(d, FR[i]); if (l < m) { m = l; k = i; } }
    if (mi_sola && d && m != ~0u && m > 3000u) pon_f = FR[k];
}
void App_Tick(uint32_t t, int abierta)
{
    static uint32_t v;
    Dl_Tick(t); Mt_Tick(t); Voz_Tick();
    if (!abierta) return;
    if (pon_f) { ic_radio_mode(1, 0); if (!ic_radio_tune(pon_f) || ++v > 100u) { pon_f = 0; v = 0; } }
    if (tx_quiere && voz_estado == VOZ_LISTA) { tx_quiere = 0; Voz_Empieza(He_Muestra, He_Dura(tx_t) / 8000u + 2u); tx_era = 1; }
}

/* ---- el espectro, para poner el tono ---- */
static float esp[480]; static int16_t eb[512]; static uint32_t en;       /* un punto, 5 Hz desde 300 */
static void espectro(const int16_t *x, uint32_t n)
{
    static float re[512], im[512];
    for (; n; n--) {
        eb[en++] = *x++;
        if (en < 512u) continue;
        en = 0;
        for (uint32_t i = 0; i < 512u; i++) { re[i] = (float)eb[i] / 32768.f * (.5f - .5f * cosf(6.2831853f * (float)i / 512.f)); im[i] = 0; }
        Fft(re, im, 512);
        for (uint32_t i = 0; i < 480u; i++) { const float b = (300.f + 5.f * (float)i) / 15.625f; const uint32_t k = (uint32_t)b; const float f = b - (float)k, p = (re[k] * re[k] + im[k] * im[k]) * (1.f - f) + (re[k + 1u] * re[k + 1u] + im[k + 1u] * im[k + 1u]) * f; esp[i] += (log10f(p + 1e-9f) - esp[i]) * .25f; }
    }
}
static void pon_tono(int x)                              /* la cima mas cercana al dedo */
{
    int m = x;
    for (int i = x - 16; i <= x + 16; i++) if (i >= 0 && i < 480 && esp[i] > esp[m]) m = i;
    float s = 0;
    for (int i = x - 40; i <= x + 40; i++) s += esp[i < 0 ? 0 : i > 479 ? 479 : i] / 81.f;
    if (esp[m] < s + .5f) m = x;                         /* no hay cima: donde se ha tocado */
    cfg.tono = (uint16_t)(300 + 5 * m); He_Tono(cfg.tono); guarda = 1;
}

/* ---- pintar ---- */
#define Y0 66
#define ALTO 168
static uint32_t desde;                                   /* donde empieza la primera linea */
static uint32_t columnas(void) { return cfg.letra ? 240u : 120u; }
static void tira(void)
{
    static uint32_t gris[16];
    uint8_t c[16];
    const uint32_t col = columnas(), pc = 480u / col, pf = pc / 2u, h = 28u * pf, nl = ALTO / h * 1u;      /* cada linea, dos veces: 28 medios puntos de alto */
    const double per = (double)HE_COL * (1. + cfg.incl / 10000.);
    const uint32_t w = he_w;
    const uint32_t hechas = (uint32_t)((double)(w - desde) / per / (double)col);
    const uint32_t pri = hechas + 1u > nl ? hechas + 1u - nl : 0;
    for (uint32_t i = 0; i < 16u; i++) { if (!gris[i]) gris[i] = L_mezcla(0x10161D, 0xF4F8FC, (int)i * 16 / 15); c[i] = C(gris[i]); }
    for (uint32_t l = 0; l < nl; l++) {
        const int y0 = Y0 + (int)(l * h);
        for (uint32_t k = 0; k < col; k++) {
            const uint32_t t0 = desde + (uint32_t)((double)((pri + l) * col + k) * per);
            const int hay = (int32_t)(w - t0) > (int32_t)HE_COL && w - t0 < HE_N;
            for (uint32_t f = 0; f < 28u; f++) {         /* de abajo arriba; la copia de arriba es la misma columna */
                const uint8_t v = hay ? c[he_b[(t0 + (f % 14u) * 2u) % HE_N] & 15u] : c[0];
                for (uint32_t j = 0; j < pf; j++) { const int y = y0 + (int)(h - 1u - f * pf - j); if (y >= ly0 && y < ly1) memset(lz + y * LW + (int)(k * pc), v, pc); }
            }
        }
        if (l) L_caja(0, y0, LW, 1, CRA);
    }
}
void App_Pinta(void)
{
    char b[80], *p;
    L_caja(0, 0, LW, LH, CF);
    const uint32_t hz = dl_hz;
    p = P_n(b, hz / 1000u); *p++ = '.'; p = P_n(p, hz / 100u % 10u); P_s(P_s(p, " kHz  "), Dl_Nombre()); L_txt(6, 5, b, 1, CC);
    p = P_s(b, T("Tono ", "Tone ")); P_s(P_n(p, cfg.tono), " Hz"); L_txt(200, 7, b, 0, CAM);
    if (voz_estado == VOZ_EMITE) { L_redonda(300, 3, 40, 20, CRO, CRO, CRO); L_centro(300, 40, 6, "TX", 1, CT); }
    if (dl_modo >= 0 && dl_modo != 1) L_dcha(474, 7, T("Ponla en USB", "Set it to USB"), 0, CAM);
    else if (su[0]) { p = P_s(b, T("Con ", "With ")); P_s(p, su); L_dcha(474, 7, b, 0, CV); }
    L_caja(0, 26, LW, 36, CP);
    float m = 0; for (uint32_t i = 0; i < 480u; i += 4u) m += esp[i] / 120.f;
    for (int i = 0; i < 480; i++) { int h = (int)((esp[i] - m + .5f) * 11.f); if (h > 34) h = 34; if (h > 0) L_caja(i, 62 - h, 1, h, CAZ); }
    { const int x = (cfg.tono - 300) / 5; L_caja(x - 24, 26, 1, 36, CAM); L_caja(x + 24, 26, 1, 36, CAM); L_caja(x, 26, 1, 5, CAM); }
    Z_pon(0, 24, LW, 40, A_ESPECTRO, 0);
    tira();
    Z_pon(0, Y0, LW, ALTO, A_TIRA, 0);
    L_caja(0, Y0 + ALTO, LW, LH - Y0 - ALTO, CF);
    if (voz_estado == VOZ_EMITE) { L_redonda(2, 236, 476, 34, CP2, CP, CRO); Mt_Pinta(12, 240, 456); return; }
    U_boton(2, 238, 38, 32, "-", CT, A_MAS, -1);
    { const int a = cfg.incl < 0 ? -cfg.incl : cfg.incl; p = b; *p++ = cfg.incl < 0 ? '-' : '+'; p = P_n(p, (uint32_t)a / 100u); *p++ = '.'; p = P_n(p, (uint32_t)a / 10u % 10u); P_n(p, (uint32_t)a % 10u); L_centro(40, 60, 241, T("INCLINA", "SLANT"), 0, CG); L_centro(40, 60, 255, b, 0, CT); }
    U_boton(100, 238, 38, 32, "+", CT, A_MAS, 1);
    U_boton(142, 238, 76, 32, cfg.letra ? T("GRANDE", "LARGE") : T("PEQUEÑA", "SMALL"), CT, A_LETRA, 0);
    U_boton(222, 238, 76, 32, T("FREC.", "FREQ."), CC, A_FREC, 0);
    U_fuerte(302, 238, 96, 32, T("TEXTOS", "TEXTS"), CRO, A_TEXTOS, 0);
    U_boton(402, 238, 76, 32, "MENU", CT, A_MENU, 0);
}

/* ---- lo que se toca ---- */
static void menu(void) { static char m[120]; char *p = P_s(m, T("Borrar la tira|Inclinación a cero|", "Clear the strip|Slant to zero|")); P_s(P_s(p, idioma ? "Español" : "English"), T("|Ayuda|Cerrar app", "|Help|Close app")); Me_Abre(M_MENU, 260, 60, m); }
static void textos(void)
{
    static char m[260];
    char *p = P_s(m, T("CQ|Contestar|Informe y nombre|73, despedida|Escribir...|Su indicativo: ", "CQ|Answer|Report and name|73, goodbye|Write...|Their callsign: "));
    p = P_s(p, su[0] ? su : "-"); p = P_s(P_s(p, T("|Su informe: ", "|Their report: ")), rst); P_s(p, T("|Apuntar el contacto", "|Log the contact"));
    Me_Abre(M_TEXTOS, 200, 6, m);
}
static void incl(int d) { int v = cfg.incl + d; if (v > 500) v = 500; if (v < -500) v = -500; cfg.incl = (int16_t)v; guarda = 1; }
static void accion(int a, int g, int x)
{
    static char m[200];
    char *p = m;
    if (a == A_ESPECTRO) pon_tono(x);
    if (a == A_MAS) incl(g);
    if (a == A_LETRA) { cfg.letra ^= 1u; guarda = 1; }
    if (a == A_TEXTOS) textos();
    if (a == A_MENU) menu();
    if (a == A_FREC) { for (uint32_t i = 0; i < 7u; i++) { if (i) *p++ = '|'; p = P_s(P_n(p, FR[i] / 1000u), " kHz"); } *p++ = '|'; if (mi_sola) *p++ = '*'; P_s(p, T("Al abrir, ir sola", "Tune when it opens")); Me_Abre(M_FREC, 180, 6, m); }
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0, x0, i0, giro;
    int g;
    if (ev == EV_BAJA) { a0 = Z_busca(x, y, &g0); x0 = x; i0 = cfg.incl; giro = 0; if (voz_estado == VOZ_EMITE) { Voz_Para(); a0 = 0; } return; }
    if (a0 == A_TIRA) { if (x - x0 > 12 || x0 - x > 12) giro = 1; if (giro) { cfg.incl = (int16_t)i0; incl((x - x0) / 6); mr_cambio = 1; } }      /* arrastrar endereza */
    if (ev != EV_SUBE) return;
    if (a0 && !giro && Z_busca(x, y, &g) == a0 && g == g0) accion(a0, g0, x);
    a0 = 0;
}
int App_Quiere(uint32_t k) { if (voz_estado == VOZ_EMITE && k != IC_KEY_EXIT) { Voz_Para(); return 0; } return k == IC_KEY_MENU; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_EXIT && (voz_estado == VOZ_EMITE || tx_quiere)) { tx_quiere = 0; Voz_Para(); return 1; }
    if (k == IC_KEY_MENU) { menu(); return 1; }
    return 0;
}
void App_Mando(int c, int d) { (void)c; (void)d; }
const char *App_Pista(int id, const char *t, uint32_t *c)
{
    static char b[16];
    if (id != TE_LIBRE) return 0;
    P_s(P_n(b, (uint32_t)strlen(t) * 2u / 5u + 2u), " s"); *c = CG; return b;
}
static void mayus(char *p) { for (; *p; p++) if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32); }
void App_Texto(int id, int ok)
{
    if (!ok) return;
    if (id == TE_LIBRE && libre[0]) manda(libre);
    if (id == TE_CALL) { mayus(su); mr_cambio = 1; }
    if (id == TE_RST && !rst[0]) strcpy(rst, "599");
}
static void apunta(void)
{
    static const char CAB[] = "LINCE 7300\r\n<ADIF_VER:5>3.1.4 <PROGRAMID:10>LINCE-7300 <EOH>\r\n";
    static char b[500];
    static Adi a;
    struct ic_clock c;
    ic_clock(&c);
    memset(&a, 0, sizeof a);
    strcpy(a.call, su); strcpy(a.modo, "HELL"); strcpy(a.rst_s, rst); strcpy(a.rst_r, "599"); strcpy(a.mi_call, mi_call); strcpy(a.mi_grid, mi_grid); a.hz = dl_hz + cfg.tono;
    /* a UTC, con los dias */
    static const uint8_t DM[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int h = c.hour - mi_utc, d = c.day, m = c.month, y = c.year;
    if (h < 0) { h += 24; if (!--d) { if (!--m) { m = 12; y--; } d = DM[m - 1] + (m == 2 && !(y & 3)); } }
    if (h > 23) { h -= 24; if (++d > DM[m - 1] + (m == 2 && !(y & 3))) { d = 1; if (++m > 12) { m = 1; y++; } } }
    P_n2(P_n2(P_n(a.fecha, (uint32_t)y), (uint32_t)m), (uint32_t)d); P_n2(P_n2(P_n2(a.hora, (uint32_t)h), c.min), c.sec);
    const uint32_t n = Adi_Escribe(b, sizeof b, &a);
    int f = ic_file_open(ADI, 2), ok = n != 0;
    if (f < 0) { f = ic_file_open(ADI, 1); ok = ok && f >= 0 && ic_file_write(f, CAB, sizeof CAB - 1u) == (int)(sizeof CAB - 1u); }
    ok = ok && f >= 0 && ic_file_write(f, b, n) == (int)n;
    if (f >= 0) ok = ic_file_close(f) == 0 && ok;
    ic_log_u32("hell.apuntado", (uint32_t)ok);
    To_Pon(ok ? T("APUNTADO", "LOGGED") : T("NO SE HA PODIDO GUARDAR", "COULD NOT SAVE"));
    if (ok) su[0] = 0;
}
void App_Dialogo(int id, int b) { if (id == D_LOG && b == 1) apunta(); }
void App_Menu(int id, int i)
{
    static char d[120];
    if (i < 0) return;
    if (id == M_FREC) { if (i == 7) { mi_sola = !mi_sola; Dat_Guarda(); } else pon_f = FR[i]; }
    if (id == M_TEXTOS) {
        if (i < 4) prepara(i);
        if (i == 4) Te_Abre(TE_LIBRE, T("TEXTO PARA TRANSMITIR", "TEXT TO TRANSMIT"), libre, 60);
        if (i == 5) Te_Abre(TE_CALL, T("SU INDICATIVO", "THEIR CALLSIGN"), su, 11);
        if (i == 6) Te_Abre(TE_RST, T("SU INFORME", "THEIR REPORT"), rst, 3);
        if (i == 7 && hay_su()) { char *p = P_s(P_s(d, su), "  HELL  "); p = P_s(P_n(p, dl_hz / 1000u), " kHz  RST "); P_s(p, rst); Di_Abre(D_LOG, T("APUNTAR EL CONTACTO", "LOG THE CONTACT"), d, T("VOLVER", "BACK"), T("APUNTAR", "LOG IT"), 0, 0); }
    }
    if (id == M_MENU) switch (i) { case 0: desde = he_w; break; case 1: cfg.incl = 0; guarda = 1; break; case 2: idioma = !idioma; Dat_Guarda(); break; case 3: Ma_Ayuda(99); break; case 4: Mr_Cierra(); break; }
    mr_cambio = 1;
}
int App_Empieza(void) { he_b = ic_alloc(HE_N); if (he_b) memset(he_b, 0, HE_N); Fft_Tabla(); return he_b != 0; }
void App_Abre(void)
{
    const int f = ic_file_open(SET, 0);
    int ok = 0;
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u && cfg.tono >= 300u && cfg.tono <= 2700u && cfg.incl >= -500 && cfg.incl <= 500 && cfg.letra < 2u; ic_file_close(f); }
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; cfg.tono = 1000; }
    guarda = 0; tx_quiere = tx_era = 0; rr = rw; He_Empieza(cfg.tono); desde = he_w; for (uint32_t i = 0; i < 480u; i++) esp[i] = -6.f;
    { static int ya; if (!ya) { ya = 1; sola(); } }
}
void App_Cierra(void) { tx_quiere = 0; Voz_Cierra(); if (guarda) { salva(); guarda = 0; } }
void App_Para(void) { Voz_Cierra(); }
void App_Paso(void)
{
    static uint32_t u;
    Voz_Hilo();
    if (tx_era && voz_estado != VOZ_EMITE) { tx_era = 0; const char *const t = Voz_Texto(); if (t[0]) To_Pon(t); ic_log_u32("hell.tx", voz_n); rr = rw; mr_cambio = 1; }
    if (tx_quiere && ((voz_fin == 1000 && voz_estado == VOZ_NADA) || ahora - tx_ms > 20000u)) { tx_quiere = 0; To_Pon(T("LA RADIO NO TRANSMITE", "THE RADIO DOES NOT TRANSMIT")); }
    if (voz_estado == VOZ_EMITE) rr = rw;                /* mientras transmite, la tira ensena lo que sale */
    if (rw - rr > NR) rr = rw - NR / 2u;
    for (uint32_t k = 0; k < 8u && rw - rr >= 160u; k++) { int16_t x[160]; for (uint32_t i = 0; i < 160u; i++) x[i] = ring[rr++ % NR]; He_Mete(x, 160); espectro(x, 160); }
    if (he_w - desde > HE_N * 2u) {                      /* que la cuenta no crezca sin fin: adelantar paginas enteras */
        const double per = (double)HE_COL * (1. + cfg.incl / 10000.) * (double)columnas();
        desde += (uint32_t)((double)(uint32_t)((double)HE_N / per) * per);
    }
    if (ahora - u > 200u) { u = ahora; mr_cambio = 1; }
}
