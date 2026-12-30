/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: AUDIO LAB, el audio recibido por dentro, notch con el dedo, tonos de prueba, comparar antenas y registro del S */
#include <string.h>
#include <math.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/oir.h"
#include "../../comun/fft.h"
#include "../../comun/dial.h"
#include "../../comun/medtx.h"
#include "../../comun/senal.h"
#include "../../comun/voz.h"
#include "ayuda_txt.h"
const char App_marca[] = "audiolab.listo";
enum { A_TAB = 1, A_MENU, A_FFT, A_PICO, A_NOTCH, A_MENOS, A_MAS, A_QUITA, A_ANCHO, A_TONO, A_NIV, A_DUR, A_TX, A_MIDE, A_SEG, A_BORRA, A_CADA, A_GRABA };
enum { M_MENU = 1, M_TONO, M_NIV, M_DUR, D_TX };
static uint32_t tab;

/* ---- el audio ---- */
#define NR 4096u
static int16_t ring[NR];
static volatile uint32_t rw, m_pk, m_n, v_pk, v_n, v_ya;
static volatile uint64_t m_s, v_s;
void App_Audio(const int16_t *x)
{
    int16_t y[6];
    uint32_t p = m_pk, w = rw;
    uint64_t s = m_s;
    for (uint32_t i = 0; i < 36u; i++) { const int32_t v = x[i]; const uint32_t a = (uint32_t)(v < 0 ? -v : v); if (a > p) p = a; s += (uint32_t)(v * v); }
    m_pk = p; m_s = s;
    if ((m_n += 36u) >= 4800u) { v_pk = p; v_s = s; v_n = m_n; v_ya++; m_pk = m_n = 0; m_s = 0; }      /* cada decima de segundo */
    Oir_8k(x, y);
    for (uint32_t i = 0; i < 6u; i++) ring[w++ % NR] = y[i];
    rw = w;
}
static float pk_db = -96.f, rms_db = -96.f, tope_db = -96.f;
static uint32_t clip_t, fft_w;
static float esp[512], maxi[512];                        /* dB de cada casilla de 7,8 Hz: media corta y lo mas alto que se ha visto */
static float db10(float v) { return v > 1e-12f ? 10.f * log10f(v) : -120.f; }
static void audio_paso(void)
{
    static uint32_t u;
    static float re[1024], im[1024];
    if (v_ya != u) {
        u = v_ya;
        const float r = db10((float)v_s / (float)(v_n ? v_n : 1u) / 1073741824.f), p = db10((float)v_pk * (float)v_pk / 1073741824.f);
        rms_db += (r - rms_db) * .4f; pk_db = p > pk_db ? p : pk_db - 1.5f > p ? pk_db - 1.5f : p;
        if (p > tope_db) tope_db = p;
        if (v_pk >= 32000u) clip_t = ahora | 1u;
        mr_cambio = 1;
    }
    if (rw - fft_w < 512u) return;
    fft_w = rw;
    for (uint32_t i = 0; i < 1024u; i++) { re[i] = (float)ring[(rw - 1024u + i) % NR] * (.5f - .5f * cosf(6.2831853f * (float)i / 1024.f)) / 32768.f; im[i] = 0; }
    Fft(re, im, 1024);
    for (uint32_t i = 0; i < 512u; i++) {
        const float v = db10((re[i] * re[i] + im[i] * im[i]) / 65536.f);
        esp[i] += (v - esp[i]) * .35f;
        maxi[i] = esp[i] > maxi[i] ? esp[i] : maxi[i] - .15f;
    }
}

/* ---- ordenes a la radio, desde ui.tick ---- */
static struct { uint8_t c[6], n; } cv[8];
static volatile uint32_t cw_, cr_;
static void manda(const uint8_t *c, uint32_t n) { if (cw_ - cr_ >= 8u) return; memcpy(cv[cw_ % 8u].c, c, n); cv[cw_ % 8u].n = (uint8_t)n; cw_++; }
static volatile int32_t pitch = 600, no_on = -1, no_pos, no_an = 1;
static void pide(uint32_t ms)
{
    static uint32_t u, k;
    static const uint8_t C[4][2] = { { 0x16, 0x48 }, { 0x14, 0x0D }, { 0x16, 0x57 }, { 0x14, 0x09 } };
    uint8_t a[8];
    if (cr_ != cw_) { const int r = ic_civ(cv[cr_ % 8u].c, cv[cr_ % 8u].n, 0, 0); if (r != IC_CIV_E_BUSY) cr_++; return; }
    if (ms - u < 250u || tab) return;
    u = ms; k = (k + 1u) % 4u;
    const int n = ic_civ(C[k], 2, a, sizeof a);
    if (n < 3) return;
    const int32_t v = n >= 4 ? (a[2] & 15) * 100 + (a[3] >> 4) * 10 + (a[3] & 15) : 0;
    if (k == 0) no_on = a[2] & 1; else if (k == 1u) no_pos = v; else if (k == 2u) no_an = a[2] & 3; else pitch = 300 + v * 600 / 255;
}
/* la posicion del notch manual, 0..255: SSB de -1040 a 4040 Hz; CW, 2540 a cada lado del tono; AM, 5060 a cada lado */
static int no_base(int *ancho)
{
    if (dl_modo == 3 || dl_modo == 7) { *ancho = 5080; return pitch - 2540; }
    if (dl_modo == 2) { *ancho = 10160; return -5060; }
    if (dl_modo == 5 || dl_modo < 0) return 99999;
    *ancho = 5080; return -1040;
}
static int no_hz(void) { int w; const int b = no_base(&w); return b == 99999 ? 0 : b + (no_pos * w + 127) / 255; }
static void pon_pos(int32_t p) { p = p < 0 ? 0 : p > 255 ? 255 : p; const uint8_t c[4] = { 0x14, 0x0D, (uint8_t)(p / 100), (uint8_t)(p / 10 % 10 << 4 | p % 10) }; manda(c, 4); no_pos = p; }
static void pon_not(int si) { const uint8_t a[3] = { 0x16, 0x41, 0 }, c[3] = { 0x16, 0x48, (uint8_t)si }; if (si) manda(a, 3); manda(c, 3); no_on = si; }

static int marca = 1000;                                 /* Hz */
static float an_db, m_db;                                /* el tono antes de poner el notch */
static uint32_t no_t; static int no_f;                   /* no_t: cuando mirar si ha bajado; 0 nada */
static char no_txt[64];
static float nivel_de(int hz) { float m = -120.f; const int k = hz * 128 / 1000; for (int i = k - 2; i <= k + 2; i++) if (i >= 0 && i < 512 && esp[i] > m) m = esp[i]; return m; }
static void al_pico(void) { int k = 0; float m = -200.f; for (int i = 20; i < 440; i++) if (esp[i] > m) { m = esp[i]; k = i; } marca = k * 1000 / 128; }
static void notch_aqui(void)
{
    int w;
    const int b = no_base(&w);
    if (b == 99999) { To_Pon(T("EN FM NO HAY NOTCH", "NO NOTCH IN FM")); return; }
    if (!no_on || !no_t) an_db = nivel_de(marca);
    pon_pos(((marca - b) * 255 + w / 2) / w); pon_not(1);
    no_f = marca; no_t = ahora | 1u; no_txt[0] = 0;
}

/* ---- tonos ---- */
static int t_dos = 1, t_hz = 1000, t_niv = 80, t_dur = 20, avisado;
static volatile uint32_t tx_quiere, tx_era;
static volatile int tx_on;
static uint32_t t_pide;
static int16_t onda[1025];                               /* un cuarto de onda fino, hecho al empezar: limpio, sin armonicos de tabla corta */
static int32_t seno(uint32_t f)
{
    const uint32_t q = f >> 30, i = f >> 20 & 1023u, r = f >> 12 & 255u;
    const int32_t a = q & 1u ? onda[1024u - i] : onda[i], b = q & 1u ? onda[1023u - i] : onda[i + 1u], v = a + (b - a) * (int32_t)r / 256;
    return q & 2u ? -v : v;
}
static int16_t fuente(int *fin)
{
    static uint32_t k, f1, f2;
    if (voz_n <= VOZ_PRE) k = f1 = f2 = 0;
    const uint32_t n = (uint32_t)t_dur * 8000u;
    if (k >= n) { *fin = 1; return 0; }
    const uint32_t e = k < 80u ? k : n - k < 80u ? n - k : 80u;       /* sin chasquidos: 10 ms de subida y bajada */
    k++;
    f1 += (uint32_t)(t_dos ? 700 : t_hz) * 536871u; f2 += 1900u * 536871u;
    const int32_t v = t_dos ? (seno(f1) + seno(f2)) / 2 : seno(f1);
    return (int16_t)(v * t_niv / 100 * (int32_t)e / 80);
}
static void corta(void) { tx_quiere = 0; tx_on = 0; Voz_Para(); mr_cambio = 1; }
static void transmite(void)
{
    if (!mi_call[0]) { To_Pon(T("PON TU INDICATIVO EN LA APP FT8", "SET YOUR CALLSIGN IN THE FT8 APP")); return; }
    if (!avisado) { Di_Abre(D_TX, T("TRANSMITIR TONOS", "TRANSMIT TONES"), T("La radio va a transmitir donde está el dial. Mejor con una carga artificial.", "The radio will transmit on the dial frequency. A dummy load is better."), T("VOLVER", "BACK"), T("TRANSMITIR", "TRANSMIT"), 0, 1); return; }
    tx_on = 1; tx_quiere = 1; t_pide = ahora; Voz_Pide((uint32_t)t_dur + 2u); mr_cambio = 1;
}

/* ---- comparar antenas y registro ---- */
static struct { float s, s2; uint32_t n; } ab[2];
static int mide = -1, seg = 10;
static uint32_t mide_t, se_u;
static const uint16_t CADA[4] = { 1, 5, 10, 60 };
static uint32_t cada, graba, lote_t, g_n, g_w, lineas;
static float ls; static int lmin, lmax; static uint32_t ln;
static int8_t graf[3][236];                              /* minimo, media y maximo en dBm */
static char buf[1600], g_ruta[56];
static uint32_t bn;
static void vuelca(void)
{
    if (!bn) return;
    int f = ic_file_open(g_ruta, 2);
    if (f < 0) f = ic_file_open(g_ruta, 1);
    int ok = f >= 0 && ic_file_write(f, buf, bn) == (int)bn;
    if (f >= 0) ok = ic_file_close(f) == 0 && ok;
    bn = 0;
    if (!ok) { graba = 0; To_Pon(T("LA SD NO DEJA", "SD CARD ERROR")); }
}
static char *sg(char *p, int v) { if (v < 0) { *p++ = '-'; v = -v; } return P_n(p, (uint32_t)v); }
static char *dec(char *p, float v) { int d = (int)lroundf(v * 10.f); if (d < 0) { *p++ = '-'; d = -d; } p = P_n(p, (uint32_t)d / 10u); *p++ = '.'; return P_n(p, (uint32_t)d % 10u); }
static void nombre(void)
{
    struct ic_clock c;
    ic_clock(&c);
    char *p = P_s(g_ruta, "C:\\IC-705\\LOG\\S-");
    p = P_n(p, c.year < 100u ? c.year + 2000u : c.year); p = P_n2(p, c.month); p = P_n2(p, c.day); *p++ = '-'; p = P_n2(p, c.hour); p = P_n2(p, c.min); p = P_n2(p, c.sec); P_s(p, ".CSV");
    ic_dir_make("C:\\IC-705\\LOG");
    bn = (uint32_t)(P_s(buf, "date,time,hz,mode,min_dbm,avg_dbm,max_dbm\r\n") - buf);
    lineas = 0;
}
static void senal_paso(void)
{
    if (se_n == se_u) return;
    se_u = se_n;
    if (mt_tx) return;
    const int d = (int)Se_dBm(se_s);
    if (mide >= 0) {
        ab[mide].s += (float)d; ab[mide].s2 += (float)(d * d); ab[mide].n++;
        if (ahora - mide_t >= (uint32_t)seg * 1000u) { ic_log_u32("audiolab.medida", ab[mide].n); mide = -1; }
        mr_cambio = 1;
    }
    if (!ln) { lmin = lmax = d; ls = 0; }
    if (d < lmin) lmin = d;
    if (d > lmax) lmax = d;
    ls += (float)d; ln++;
    if (ahora - lote_t < CADA[cada] * 1000u) return;
    lote_t = ahora;
    const int m = (int)lroundf(ls / (float)ln);
    graf[0][g_w] = (int8_t)lmin; graf[1][g_w] = (int8_t)m; graf[2][g_w] = (int8_t)lmax;
    g_w = (g_w + 1u) % 236u; if (g_n < 236u) g_n++;
    if (graba) {
        struct ic_clock c;
        ic_clock(&c);
        char *p = buf + bn;
        p = P_n(p, c.year < 100u ? c.year + 2000u : c.year); *p++ = '-'; p = P_n2(p, c.month); *p++ = '-'; p = P_n2(p, c.day); *p++ = ','; p = P_n2(p, c.hour); *p++ = ':'; p = P_n2(p, c.min); *p++ = ':'; p = P_n2(p, c.sec); *p++ = ',';
        p = P_n(p, dl_hz); *p++ = ','; p = P_s(p, Dl_Nombre()); *p++ = ','; p = sg(p, lmin); *p++ = ','; p = dec(p, ls / (float)ln); *p++ = ','; p = sg(p, lmax); p = P_s(p, "\r\n");
        bn = (uint32_t)(p - buf); lineas++;
        if (bn > 1400u || lineas % 10u == 1u || CADA[cada] >= 10u) vuelca();
    }
    ln = 0;
    if (tab == 3u) mr_cambio = 1;
}

/* ---- ui.tick ---- */
void App_Tick(uint32_t ms, int abierta)
{
    static uint32_t u;
    Dl_Tick(ms); Mt_Tick(ms); Voz_Tick();
    if (!abierta) return;
    if (tab >= 2u && !mt_tx && ms - u >= 50u) { u = ms; Se_Lee(); } else pide(ms);
    if (tx_quiere && voz_estado == VOZ_LISTA) { tx_quiere = 0; Voz_Empieza(fuente, (uint32_t)t_dur + 2u); tx_era = 1; }
}

/* ---- pintar ---- */
static int yy(float db, int y, int h) { const int v = (int)((-db - 10.f) * (float)h / 100.f); return y + (v < 0 ? 0 : v > h ? h : v); }      /* de -10 a -110 dB */
static void barra_db(int x, int y, int w, const char *t, float v, uint32_t c)
{
    char b[16];
    L_txt(x, y, t, 0, CG);
    P_s(dec(b, v < -96.f ? -96.f : v), " dB"); L_dcha(x + w, y, b, 0, CT);
    L_redonda(x + 40, y + 2, w - 112, 10, CP2, CP, CRA);
    const int n = (int)((v + 90.f) / 90.f * (float)(w - 116));
    if (n > 0) L_caja(x + 42, y + 4, n > w - 116 ? w - 116 : n, 6, c);
}
static void pinta_audio(void)
{
    char b[64], *p;
    const int Y = 32, H = 112;
    L_redonda(2, Y - 2, 476, H + 18, CP, CF, CRA);
    for (int d = -30; d >= -90; d -= 20) { const int y = yy((float)d, Y, H); L_caja(4, y, 472, 1, 0x1C2630); sg(b, d); L_txt(6, y + 1, b, 0, 0x55636F); }
    for (int f = 500; f < 4000; f += 500) { const int x = 4 + f * 59 / 500; L_caja(x, Y, 1, H, 0x1C2630); P_n(b, (uint32_t)f); L_centro(x - 30, 60, Y + H + 1, b, 0, CG); }
    if (no_on == 1) { const int f = no_hz(), a = no_an == 0 ? 150 : no_an == 1 ? 100 : 60, x = 4 + (f - a) * 59 / 500; if (f > 0 && f < 4000) L_caja(x < 4 ? 4 : x, Y, 2 * a * 59 / 500, H, 0x4A2A10); }
    for (int x = 0, m0 = 0, m1 = 0; x < 472; x++) {
        const int k = x * 512 / 472, y = yy(esp[k], Y, H), z = yy(maxi[k], Y, H);
        L_caja(4 + x, y, 1, Y + H - y, 0x2F9FB0);
        if (x) { L_linea((3 + x) * 16, m0 * 16, (4 + x) * 16, z * 16, 14, CAM); L_linea((3 + x) * 16, m1 * 16, (4 + x) * 16, y * 16, 18, CC); }
        m0 = z; m1 = y;
    }
    const int x = 4 + marca * 59 / 500;
    L_caja(x, Y, 1, H, CT); L_caja(x - 3, Y, 7, 4, CT);
    p = P_n(b, (uint32_t)marca); p = P_s(p, " Hz  "); p = dec(p, m_db); P_s(p, " dB");
    if (x < 300) L_txt(x + 8, Y + 4, b, 1, CT); else L_dcha(x - 8, Y + 4, b, 1, CT);
    Z_pon(2, Y - 2, 476, H + 18, A_FFT, 0);
    barra_db(6, 166, 226, "RMS", rms_db, CV); barra_db(6, 182, 226, T("PICO", "PEAK"), pk_db, pk_db > -3.f ? CRO : pk_db > -10.f ? CAM : CV);
    if (clip_t && ahora - clip_t < 2500u) { L_redonda(240, 166, 70, 28, CRO, CRO, CRO); L_centro(240, 70, 172, "CLIP", 1, CT); }
    if (no_txt[0]) L_txt(240, 180, clip_t && ahora - clip_t < 2500u ? "" : no_txt, 0, CAM);
    if (no_on == 1) { p = P_s(b, "NOTCH "); p = P_n(p, (uint32_t)(no_hz() < 0 ? 0 : no_hz())); P_s(p, " Hz"); L_dcha(474, 165, b, 0, CAM); }
    U_boton(2, 204, 116, 30, T("AL PICO", "TO PEAK"), CT, A_PICO, 0);
    U_fuerte(122, 204, 164, 30, T("NOTCH AQUÍ", "NOTCH HERE"), CC, A_NOTCH, 0);
    U_boton(290, 204, 44, 30, "-20", CT, A_MENOS, 0); U_boton(338, 204, 44, 30, "+20", CT, A_MAS, 0);
    U_boton(386, 204, 92, 30, T("QUITAR", "OFF"), no_on == 1 ? CAM : CG, A_QUITA, 0);
}
static void pinta_tono(void)
{
    char b[96], *p;
    p = P_n(b, dl_hz / 1000000u); *p++ = '.'; p = P_n(p, dl_hz / 100000u % 10u); p = P_n(p, dl_hz / 10000u % 10u); p = P_n(p, dl_hz / 1000u % 10u); *p++ = ' '; P_s(p, Dl_Nombre());
    if (tx_on) {
        const int e = voz_estado == VOZ_EMITE;
        const uint32_t s = voz_n / 8000u;
        L_redonda(2, 36, 476, 196, CP, CF, e ? CRO : CAM);
        L_txt(14, 46, e ? T("TRANSMITIENDO", "TRANSMITTING") : T("PREPARANDO...", "GETTING READY..."), 1, e ? CRO : CAM); L_dcha(330, 46, b, 1, CC);
        P_s(P_n(P_s(P_n(b, s > (uint32_t)t_dur ? (uint32_t)t_dur : s), " / "), (uint32_t)t_dur), " s");
        L_redonda(14, 74, 316, 14, CP2, CP, CRA); if (e) L_caja(16, 76, (int)((voz_n > (uint32_t)t_dur * 8000u ? (uint32_t)t_dur * 8000u : voz_n) / 80u * 312u / ((uint32_t)t_dur * 100u)), 10, CRO);
        L_txt(14, 92, b, 0, CG);
        Mt_Pinta(14, 120, 316);
        L_txt(14, 160, t_dos ? T("Tonos: 700 y 1900 Hz. Salen a la vez.", "Tones: 700 and 1900 Hz, together.") : T("Un solo tono.", "Only one tone."), 0, CG);
        if (t_dos) { L_txt(14, 176, T("Míralo en otro receptor o en un SDR:", "Look at it on another receiver or SDR:"), 0, CG); L_txt(14, 192, T("lo que salga a 3100 Hz es distorsión (IMD3).", "what you see at 3100 Hz is distortion (IMD3)."), 0, CG); }
        U_fuerte(344, 48, 122, 172, T("PARAR", "STOP"), CRO, A_TX, 0);
        return;
    }
    L_txt(8, 38, T("Tonos limpios para probar el transmisor o un amplificador.", "Clean tones to test the transmitter or an amplifier."), 0, CG);
    U_dato(2, 58, 234, 50, T("SEÑAL", "SIGNAL"), t_dos ? T("2 TONOS 700+1900", "2 TONES 700+1900") : (P_s(P_n(P_s(b + 60, T("1 TONO ", "1 TONE ")), (uint32_t)t_hz), " Hz"), b + 60), CC, A_TONO, 0);
    char c[12];
    P_s(P_n(c, (uint32_t)t_niv), " %"); U_dato(240, 58, 117, 50, T("NIVEL", "LEVEL"), c, CT, A_NIV, 0);
    char d[12];
    P_s(P_n(d, (uint32_t)t_dur), " s"); U_dato(361, 58, 117, 50, T("DURACIÓN", "TIME"), d, CT, A_DUR, 0);
    U_fuerte(2, 120, 476, 54, T("TRANSMITIR", "TRANSMIT"), CRO, A_TX, 0);
    L_txt(8, 184, T("La potencia es la de la radio. Usa USB o LSB, sin DATA.", "The power is the one set on the radio. Use USB or LSB, without DATA."), 0, CG);
    L_txt(8, 200, T("Mira que el ALC no pase a ALTO: baja NIVEL si pasa.", "Do not let the ALC go to HIGH: decrease LEVEL if it does."), 0, CG);
    L_dcha(474, 218, b, 1, CC);
}
static float media(int i) { return ab[i].n ? ab[i].s / (float)ab[i].n : 0; }
static float vari(int i) { const float m = media(i); return ab[i].n > 1u ? ab[i].s2 / (float)ab[i].n - m * m : 0; }
static void pinta_ab(void)
{
    char b[64], *p;
    for (int i = 0; i < 2; i++) {
        const int x = 2 + 240 * i;
        L_redonda(x, 34, 236, 92, CP, CF, mide == i ? CAM : CRA);
        L_txt(x + 10, 40, i ? "B" : "A", 1, i ? CAM : CC);
        if (ab[i].n) { P_s(dec(b, media(i)), " dBm"); L_centro(x, 236, 62, b, 1, CT); p = P_n(b, ab[i].n); p = P_s(p, T(" lecturas, baila ", " readings, varies ")); P_s(dec(p, sqrtf(vari(i) > 0 ? vari(i) : 0)), " dB"); L_centro(x, 236, 92, b, 0, CG); }
        else L_centro(x, 236, 72, T("Sin medir", "Not measured"), 0, CG);
        if (mide == i) { const uint32_t e = ahora - mide_t; L_caja(x + 8, 114, (int)(220u * (e > (uint32_t)seg * 1000u ? (uint32_t)seg * 1000u : e) / ((uint32_t)seg * 1000u)), 5, CAM); }
        U_fuerte(x, 130, 236, 36, i ? T("MEDIR ANTENA B", "MEASURE ANTENNA B") : T("MEDIR ANTENA A", "MEASURE ANTENNA A"), i ? CAM : CC, A_MIDE, i);
    }
    L_redonda(2, 172, 476, 28, CP2, CP, CRA);
    if (ab[0].n && ab[1].n) {
        const float d = media(1) - media(0), e = 2.f * sqrtf(vari(0) / (1.f + (float)ab[0].n / 20.f) + vari(1) / (1.f + (float)ab[1].n / 20.f)) + .3f, q = d < 0 ? -d : d;     /* 20 lecturas por segundo: una independiente por segundo */
        if (q <= e) { p = P_s(b, T("SIN DIFERENCIA CLARA: ", "NO CLEAR DIFFERENCE: ")); p = dec(p, d); P_s(p, " dB"); L_centro(2, 476, 178, b, 1, CG); }
        else { p = P_s(b, d > 0 ? "B" : "A"); p = P_s(p, T(" oye mejor: +", " hears better: +")); p = dec(p, q); p = P_s(p, " dB  (± "); P_s(dec(p, e), ")"); L_centro(2, 476, 178, b, 1, d > 0 ? CAM : CC); }
    } else L_centro(2, 476, 180, T("Con la misma estación: mide A, cambia de antena y mide B.", "With the same station: measure A, change the antenna, measure B."), 0, CG);
    P_s(P_n(P_s(b, T("TIEMPO: ", "TIME: ")), (uint32_t)seg), " s"); U_boton(2, 204, 150, 30, b, CT, A_SEG, 0);
    U_boton(156, 204, 110, 30, T("BORRAR", "CLEAR"), CT, A_BORRA, 0);
    if (se_s >= 0) { p = sg(b, (int)Se_dBm(se_s)); P_s(p, " dBm"); L_dcha(474, 211, b, 1, CV); }
}
static void pinta_senal(void)
{
    char b[64], *p;
    const int Y = 34, H = 146;
    L_redonda(2, Y - 2, 476, H + 6, CP, CF, CRA);
    #define YS(d) (Y + (int)((-33 - (d)) * H / 100 < 0 ? 0 : (-33 - (d)) * H / 100 > H ? H : (-33 - (d)) * H / 100))
    for (int d = -53; d > -133; d -= 20) { L_caja(4, YS(d), 472, 1, 0x1C2630); p = sg(b, d); if (d == -73) P_s(p, " S9"); L_txt(6, YS(d) + 1, b, 0, 0x65737F); }
    for (uint32_t i = 0; i < g_n; i++) {
        const uint32_t k = (g_w + 236u - 1u - i) % 236u;
        const int x = 474 - 2 * (int)i, a = YS(graf[2][k]), z = YS(graf[0][k]), m = YS(graf[1][k]);
        L_caja(x, a, 2, z - a + 1, 0x24606C); L_caja(x, m, 2, 2, CC);
    }
    if (!g_n) L_centro(0, LW, 96, T("Midiendo...", "Measuring..."), 1, CG);
    p = P_s(b, T("CADA ", "EVERY ")); P_s(P_n(p, CADA[cada]), " s"); U_boton(2, 188, 130, 46, b, CT, A_CADA, 0);
    if (graba) U_fuerte(136, 188, 180, 46, T("PARAR", "STOP"), CRO, A_GRABA, 0); else U_boton(136, 188, 180, 46, T("GRABAR EN LA SD", "SAVE TO SD CARD"), CV, A_GRABA, 0);
    if (se_s >= 0) { p = sg(b, (int)Se_dBm(se_s)); P_s(p, " dBm"); L_dcha(474, 190, b, 1, CV); }
    if (graba) { P_s(P_n(b, lineas), T(" líneas", " lines")); L_dcha(474, 212, b, 0, CAM); } else if (lineas) L_dcha(474, 212, T("Guardado en IC-7300\\LOG", "Saved in IC-7300\\LOG"), 0, CG);
}
void App_Pinta(void)
{
    static const char *const N[2][4] = { { "AUDIO", "TONOS", "ANTENAS", "SEÑAL" }, { "AUDIO", "TONES", "AERIALS", "SIGNAL" } };
    L_caja(0, 0, LW, LH, CF);
    if (tab == 0) pinta_audio(); else if (tab == 1u) pinta_tono(); else if (tab == 2u) pinta_ab(); else pinta_senal();
    for (int i = 0; i < 4; i++) if (tab == (uint32_t)i) U_fuerte(2 + 96 * i, 240, 92, 30, N[idioma ? 1 : 0][i], CAZ, A_TAB, i); else U_boton(2 + 96 * i, 240, 92, 30, N[idioma ? 1 : 0][i], CT, A_TAB, i);
    U_boton(386, 240, 92, 30, "MENU", CT, A_MENU, 0);
    if (tab != 1u || !tx_on) L_txt(8, 8, tab == 0 ? T("Lo que se recibe, de 0 a 4 kHz", "The reception, 0 to 4 kHz") : tab == 1u ? T("Tonos de prueba", "Test tones") : tab == 2u ? T("Comparar dos antenas", "Compare two antennas") : T("La señal en el tiempo", "The signal in time"), 1, CT);
}

/* ---- lo que se toca ---- */
static const uint16_t THZ[4] = { 700, 1000, 1500, 1900 };
static const uint8_t NIV[6] = { 10, 25, 50, 65, 80, 100 }, DUR[4] = { 5, 10, 20, 30 };
static void para_todo(void) { if (graba) { vuelca(); graba = 0; } mide = -1; }
static void accion(int a, int g)
{
    static char m[120];
    char *p = m;
    switch (a) {
    case A_TAB: if (tab != (uint32_t)g) { para_todo(); tab = (uint32_t)g; ln = 0; lote_t = ahora; } break;
    case A_PICO: al_pico(); break;
    case A_NOTCH: notch_aqui(); break;
    case A_MENOS: case A_MAS: if (no_base(&g) == 99999) break; pon_pos(no_pos + (a == A_MAS ? 1 : -1)); if (no_on != 1) pon_not(1); if (no_f) no_t = ahora | 1u; no_txt[0] = 0; break;
    case A_QUITA: pon_not(0); no_t = 0; no_txt[0] = 0; no_f = 0; break;
    case A_TONO: P_s(m, T("2 tonos: 700 y 1900|1 tono: 700 Hz|1 tono: 1000 Hz|1 tono: 1500 Hz|1 tono: 1900 Hz", "2 tones: 700 and 1900|1 tone: 700 Hz|1 tone: 1000 Hz|1 tone: 1500 Hz|1 tone: 1900 Hz")); Me_Abre(M_TONO, 10, 50, m); break;
    case A_NIV: for (int i = 0; i < 6; i++) { if (i) *p++ = '|'; if (NIV[i] == t_niv) *p++ = '*'; p = P_s(P_n(p, NIV[i]), " %"); } *p = 0; Me_Abre(M_NIV, 240, 40, m); break;
    case A_DUR: for (int i = 0; i < 4; i++) { if (i) *p++ = '|'; if (DUR[i] == t_dur) *p++ = '*'; p = P_s(P_n(p, DUR[i]), " s"); } *p = 0; Me_Abre(M_DUR, 360, 60, m); break;
    case A_TX: if (!tx_on) transmite(); break;
    case A_MIDE: if (mide == g) mide = -1; else { mide = g; mide_t = ahora; } break;
    case A_SEG: seg = seg == 5 ? 10 : seg == 10 ? 20 : 5; break;
    case A_BORRA: memset(ab, 0, sizeof ab); mide = -1; break;
    case A_CADA: if (graba) break; cada = (cada + 1u) % 4u; g_n = g_w = 0; ln = 0; lote_t = ahora; break;
    case A_GRABA: if (graba) { vuelca(); graba = 0; } else { nombre(); graba = 1; } break;
    case A_MENU: P_s(P_s(m, idioma ? "Español" : "English"), T("|Ayuda|Cerrar app", "|Help|Close app")); Me_Abre(M_MENU, 300, 120, m); break;
    default: return;
    }
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0;
    int g;
    if (ev == EV_BAJA) { a0 = Z_busca(x, y, &g0); if (tx_on) { corta(); a0 = 0; } }
    if (a0 == A_FFT) { marca = (x - 4) * 500 / 59; if (marca < 50) marca = 50; if (marca > 3950) marca = 3950; mr_cambio = 1; if (ev == EV_SUBE) a0 = 0; return; }
    if (ev != EV_SUBE) return;
    if (a0 && Z_busca(x, y, &g) == a0 && g == g0) accion(a0, g0);
    a0 = 0;
}
int App_Quiere(uint32_t k) { if (tx_on && k != IC_KEY_EXIT) { corta(); return 0; } return k == IC_KEY_MULTI || k == IC_KEY_MENU; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_EXIT && tx_on) { corta(); return 1; }
    if (k == IC_KEY_MENU) { accion(A_MENU, 0); return 1; }
    if (k == IC_KEY_MULTI) { if (!tab) al_pico(); return 1; }
    return 0;
}
void App_Mando(int c, int d) { (void)c; (void)d; }
const char *App_Pista(int id, const char *t, uint32_t *c) { (void)id; (void)t; (void)c; return 0; }
void App_Texto(int id, int ok) { (void)id; (void)ok; }
void App_Dialogo(int id, int b) { if (id == D_TX && b == 1) { avisado = 1; transmite(); } }
void App_Menu(int id, int i)
{
    if (i < 0) return;
    if (id == M_TONO) { t_dos = !i; if (i) t_hz = THZ[i - 1]; }
    if (id == M_NIV) t_niv = NIV[i];
    if (id == M_DUR) t_dur = DUR[i];
    if (id == M_MENU) { if (i == 0) { idioma = !idioma; Dat_Guarda(); } if (i == 1) Ma_Ayuda(tab); if (i == 2) Mr_Cierra(); }
    mr_cambio = 1;
}
int App_Empieza(void)
{

    Fft_Tabla();
    for (int i = 0; i <= 1024; i++) onda[i] = (int16_t)lroundf(32000.f * sinf(1.5707963f * (float)i / 1024.f));
    for (int i = 0; i < 512; i++) esp[i] = maxi[i] = -110.f;
    return 1;
}
void App_Abre(void) { tx_on = 0; tx_quiere = 0; mide = -1; graba = 0; ln = 0; g_n = 0; lote_t = ahora; no_t = 0; no_f = 0; no_txt[0] = 0; avisado = 0; }
void App_Cierra(void) { corta(); para_todo(); Voz_Cierra(); }
void App_Para(void) { Voz_Cierra(); }
void App_Paso(void)
{
    Voz_Hilo();
    audio_paso(); senal_paso();
    m_db = nivel_de(marca);
    if (no_t && ahora - no_t > 1200u) {
        const float d = an_db - nivel_de(no_f);
        no_t = 0;
        if (d > 6.f) P_s(dec(P_s(no_txt, T("Ha bajado ", "It is down ")), d), " dB"); else P_s(no_txt, T("No baja: prueba -20 o +20", "Not down: try -20 or +20"));
        mr_cambio = 1;
    }
    if (tx_era && voz_estado != VOZ_EMITE) { tx_era = 0; const char *const t = Voz_Texto(); if (t[0] && tx_on) To_Pon(t); tx_on = 0; mr_cambio = 1; }
    if (tx_quiere && ((voz_fin == 1000 && voz_estado == VOZ_NADA) || ahora - t_pide > 20000u)) { To_Pon(T("LA RADIO NO TRANSMITE", "THE RADIO DOES NOT TRANSMIT")); corta(); }
}
