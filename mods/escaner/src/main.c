/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ESCANER PRO. Umbral sobre el ruido de cada pasada, exclusiones, registro y grabacion. No transmite */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/oir.h"
#include "../../comun/anillo.h"
#include "../../comun/dial.h"
#include "../../comun/senal.h"
#define SON_RICO
#include "../../comun/sonido.h"
#include "ayuda_txt.h"
const char App_marca[] = "escaner.listo";
static const char SET[] = "C:\\IC-705\\ESCANER.SET", LISTA[] = "C:\\IC-705\\SCAN.TXT", DIR[] = "C:\\IC-705\\SCAN", CSV[] = "C:\\IC-705\\LOG\\ESCANER.CSV";
enum { A_RANGO = 1, A_VA, A_SALTA, A_FUERA, A_MENU, A_UMB, A_ESP, A_TOPE, A_GRABA, A_LOG, A_BARRA };
enum { M_RANGO = 1, M_MENU, TE_DE, TE_A, TE_PASO };
#define N_CH 400u
#define N_EX 64u
static struct { uint32_t ver, de, a, paso; uint8_t rango, umb, esp, tope, graba, n_ex, modo, x; uint32_t ex[N_EX]; } cfg;      /* de, a, paso: en Hz */
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }
void App_Audio(const int16_t *x) { int16_t y[6]; Oir_8k(x, y); An_Mete(y, 6); }
int32_t Son_Grabado(void) { return 0; }

/* ---- los rangos ---- */
enum { LSB, USB, AM, CW, RTTY, FM, IGUAL = 255 };
typedef struct { const char *es, *en; uint8_t modo; uint32_t de, a, paso; } Rango;
static const uint16_t AIRE[] = { 3413, 3455, 5450, 5505, 5598, 5616, 5649, 6622, 6532, 8864, 8879, 8891, 8906, 8957, 11253, 11279, 11309, 11336, 13264, 13270, 13291, 13306, 17946 };
static const Rango RA[] = {
    { "CB, 40 canales, FM", "CB, 40 channels, FM", FM, 0, 1, 0 }, { "CB, 40 canales, AM", "CB, 40 channels, AM", AM, 0, 1, 0 }, { "CB, 40 canales, USB", "CB, 40 channels, USB", USB, 0, 1, 0 },
    { "10 m FM", "10 m FM", FM, 29510000, 29700000, 10000 }, { "10 m USB", "10 m USB", USB, 28300000, 28600000, 2500 }, { "6 m FM", "6 m FM", FM, 51410000, 51990000, 20000 },
    { "Aviación HF", "HF aviation", USB, 0, 2, 0 }, { "Mi lista (SCAN.TXT)", "My list (SCAN.TXT)", IGUAL, 0, 3, 0 }, { "Mi rango...", "My range...", IGUAL, 0, 4, 0 } };
#define N_RA 9u
typedef struct { uint32_t hz; int16_t db; uint8_t modo, n, fuera; char nom[10]; } Canal;       /* n: veces que ha habido algo */
static Canal *ch;
static uint32_t n_ch;
static int excl(uint32_t hz) { for (uint32_t i = 0; i < cfg.n_ex; i++) if (cfg.ex[i] == hz) return 1; return 0; }
static void mete(uint32_t hz, uint32_t modo, const char *nom)
{
    if (n_ch >= N_CH || hz < 30000u || hz > 74800000u) return;
    Canal *const c = &ch[n_ch++];
    memset(c, 0, sizeof *c);
    c->hz = hz; c->modo = (uint8_t)modo; c->db = -127; c->fuera = excl(hz) ? 2 : 0;
    strncpy(c->nom, nom, 9);
}
/* "7074", "7074,5" en kHz; "14.100" o "7.1", con coma o punto y menos de 75, en MHz */
static uint32_t num(char **q)
{
    uint32_t v = 0, f = 0, d = 0, pto = 0;
    char *p = *q;
    for (; (*p >= '0' && *p <= '9') || *p == '.' || *p == ','; p++) { if (*p == '.' || *p == ',') pto = 1; else if (!pto) v = v * 10u + (uint32_t)(*p - '0'); else if (d < 6u) { f = f * 10u + (uint32_t)(*p - '0'); d++; } }
    for (; d < 6u; d++) f *= 10u;
    *q = p;
    return v > 4000000u ? 0 : pto && v < 75u && v ? v * 1000000u + f : v * 1000u + f / 1000u;
}
static void lee_lista(void)                              /* una por linea: kHz, modo y nombre. "27185 AM CANAL 19" */
{
    static char b[8192];
    static const char *const MO[6] = { "LSB", "USB", "AM", "CW", "RTTY", "FM" };
    const int f = ic_file_open(LISTA, 0);
    int n = 0;
    if (f < 0) return;
    for (int r; n < (int)sizeof b - 1 && (r = ic_file_read(f, b + n, sizeof b - 1u - (uint32_t)n)) > 0;) n += r;
    ic_file_close(f);
    b[n] = 0;
    for (char *p = b; *p;) {
        uint32_t hz, modo = IGUAL, k = 0;
        char pal[8], nom[10];
        while (*p == ' ' || *p == '\t') p++;
        hz = num(&p);
        while (*p == ' ' || *p == '\t' || *p == ';') p++;
        char *q = p;
        while (*q > ' ' && *q != ';' && k < 7u) pal[k++] = (char)(*q >= 'a' && *q <= 'z' ? *q++ - 32 : *q++);
        pal[k] = 0;
        for (uint32_t i = 0; i < 6u; i++) if (!strcmp(pal, MO[i])) { modo = i; p = q; }
        while (*p == ' ' || *p == '\t' || *p == ';') p++;
        for (k = 0; *p && *p != '\n' && *p != '\r'; p++) if (k < 9u) nom[k++] = *p;
        nom[k] = 0;
        while (*p == '\n' || *p == '\r') p++;
        if (hz) mete(hz, modo, nom);
    }
}
static void llena(void)
{
    const Rango *const r = &RA[cfg.rango];
    char b[12];
    n_ch = 0;
    if (r->de) { for (uint32_t h = r->de; h <= r->a; h += r->paso) mete(h, r->modo, ""); return; }
    if (r->a == 1u) {                                    /* CB: los 40 canales, con sus saltos y el 23 al 25 cambiados */
        static const uint8_t K[40] = { 0, 1, 2, 4, 5, 6, 7, 9, 10, 11, 12, 14, 15, 16, 17, 19, 20, 21, 22, 24, 25, 26, 29, 27, 28, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44 };
        for (uint32_t i = 0; i < 40u; i++) { P_n(P_s(b, T("Canal ", "Chan. ")), i + 1u); mete(26965000u + 10000u * K[i], r->modo, b); }
    } else if (r->a == 2u) for (uint32_t i = 0; i < sizeof AIRE / 2u; i++) mete(AIRE[i] * 1000u, USB, AIRE[i] == 8957 || AIRE[i] == 5505 || AIRE[i] == 3413 || AIRE[i] == 13264 || AIRE[i] == 11253 || AIRE[i] == 5450 ? "VOLMET" : "");
    else if (r->a == 3u) lee_lista();
    else if (cfg.paso && cfg.a > cfg.de) for (uint32_t h = cfg.de; h <= cfg.a && n_ch < N_CH; h += cfg.paso) mete(h, cfg.modo, "");
}

/* ---- la busqueda: toda en ui.tick, que es donde la radio deja sintonizar ---- */
enum { S_PARADO, S_PONE, S_MIDE, S_CONFIRMA, S_OYE, S_PAUSA };
static volatile uint32_t estado, idx, o_ini, o_ult, o_an, vuelta;
static volatile int32_t o_max, ruido = -127, s_ahora = -127, umbral = 200;
static uint32_t t_s, falla;
static int16_t rn[64]; static uint32_t rn_n;             /* las ultimas lecturas sin senal */
static uint32_t puesta;                                  /* la frecuencia que ha puesto la app */
static int modo_puesto;
static struct { uint32_t hz; int m, f, d; } era;         /* como estaba la radio */
/* lo oido, del tick al hilo */
typedef struct { uint32_t hz, ini, fin, s; int16_t db; uint8_t modo, h, m, seg, dia, mes; uint16_t ano; char nom[10]; uint8_t wav; } Oido;
static Oido cola[8];
static volatile uint32_t qw_, qr_;
static Oido lg[40]; static uint32_t n_lg;                /* el registro de la pantalla: el ultimo, delante */
static void mediana(void)                                /* el ruido: el cuarto mas bajo de las ultimas lecturas, que una banda llena no lo suba */
{
    int16_t v[64];
    const uint32_t n = rn_n < 64u ? rn_n : 64u;
    if (n < 4u) { umbral = 200; return; }
    for (uint32_t i = 0; i < n; i++) { uint32_t k = i; for (; k && v[k - 1u] > rn[i]; k--) v[k] = v[k - 1u]; v[k] = rn[i]; }
    ruido = v[n / 4u];
    umbral = rn_n < (n_ch < 10u ? n_ch : 10u) ? 200 : ruido + cfg.umb;
}
static int pon_modo(uint32_t m) { if (m == IGUAL || (int)m == modo_puesto) return 1; if (ic_radio_mode((int)m, 0)) return 0; modo_puesto = (int)m; return 1; }
static uint32_t otro(uint32_t i) { for (uint32_t k = 0; k < n_ch; k++) { if (++i >= n_ch) { i = 0; vuelta++; } if (!ch[i].fuera) return i; } return n_ch; }
static void acaba_oido(uint32_t ms)
{
    Oido *const o = &cola[qw_ % 8u];
    struct ic_clock c;
    const Canal *const k = &ch[idx];
    ic_clock(&c);
    if (qw_ - qr_ >= 8u) return;
    memset(o, 0, sizeof *o);
    o->hz = k->hz; o->db = (int16_t)o_max; o->modo = k->modo == IGUAL ? (uint8_t)dl_modo : k->modo; o->ini = o_an; o->fin = an_n; o->s = (ms - o_ini + 500u) / 1000u;
    o->h = c.hour; o->m = c.min; o->seg = c.sec; o->dia = c.day; o->mes = c.month; o->ano = (uint16_t)(c.year < 100u ? c.year + 2000u : c.year); strcpy(o->nom, k->nom); o->wav = cfg.graba;
    qw_++;
}
static void sigue(void) { idx = otro(idx); estado = idx < n_ch ? S_PONE : S_PARADO; mr_cambio = 1; }
static volatile uint32_t pide_para, pide_va, pide_salta, vuelve;
static int medido(void) { const uint32_t n = se_n; Se_Lee(); if (se_n == n) return 0; s_ahora = Se_dBm(se_s); return 1; }
void App_Tick(uint32_t ms, int abierta)
{
    static uint32_t u, tx_u;
    static const uint8_t TX[2] = { 0x1C, 0 };
    uint8_t a[8];
    Dl_Tick(ms); Son_Tick(ms);
    if (!abierta && !vuelve) return;
    if (pide_para) { if (estado == S_OYE) acaba_oido(ms); estado = S_PARADO; pide_para = 0; mr_cambio = 1; }
    if (vuelve) {                                        /* al cerrar: la frecuencia y el modo de antes */
        if (!era.hz) { vuelve = 0; return; }
        const uint8_t c[5] = { 0x26, 0, (uint8_t)era.m, (uint8_t)era.d, (uint8_t)era.f };
        if (!ic_radio_tune(era.hz) && ic_civ(c, 5, 0, 0) != IC_CIV_E_BUSY) { era.hz = 0; vuelve = 0; }
        return;
    }
    if (pide_va) {
        static const uint8_t C[2] = { 0x26, 0 };
        if (!era.hz) { if (ic_civ(C, 2, a, sizeof a) < 5) return; era.m = a[2]; era.d = a[3]; era.f = a[4]; era.hz = ic_frequency_hz(); }
        pide_va = 0; falla = 0; modo_puesto = -1; idx = idx < n_ch && !ch[idx].fuera ? idx : otro(n_ch - 1u); vuelta = 0;
        estado = idx < n_ch ? S_PONE : S_PARADO; mr_cambio = 1;
    }
    if (estado == S_PARADO || estado == S_PAUSA) { if (ms - u > 100u) { u = ms; medido(); } return; }
    if (ms - tx_u > 200u) { tx_u = ms; if (ic_civ(TX, 2, a, sizeof a) >= 3 && a[2]) { if (estado == S_OYE) acaba_oido(ms); estado = S_PAUSA; mr_cambio = 1; return; } }      /* el operador transmite */
    if (estado != S_PONE && puesta && ic_frequency_hz() != puesta) {                      /* o mueve el dial: se queda ahi */
        if (++falla > 3u) { if (estado == S_OYE) acaba_oido(ms); estado = S_PAUSA; mr_cambio = 1; }
        return;
    }
    falla = 0;
    if (pide_salta) { pide_salta = 0; if (estado == S_OYE) acaba_oido(ms); sigue(); return; }
    Canal *const c = &ch[idx];
    switch (estado) {
    case S_PONE:
        if (!pon_modo(c->modo)) return;
        { const int r = ic_radio_tune(c->hz); if (r == -2) return; if (r) { c->fuera = 1; sigue(); return; } }
        puesta = c->hz; t_s = ms; estado = S_MIDE; mr_cambio = 1;
        return;
    case S_MIDE:
        if (ms - t_s < 90u || !medido()) return;
        c->db = (int16_t)s_ahora;
        if (s_ahora < umbral) { rn[rn_n++ % 64u] = (int16_t)s_ahora; mediana(); sigue(); return; }
        if (umbral == 200) { rn[rn_n++ % 64u] = (int16_t)s_ahora; mediana(); sigue(); return; }
        t_s = ms; estado = S_CONFIRMA;
        return;
    case S_CONFIRMA:
        if (ms - t_s < 60u || !medido()) return;
        if (s_ahora < umbral) { rn[rn_n++ % 64u] = (int16_t)s_ahora; sigue(); return; }
        c->db = (int16_t)s_ahora; if (c->n < 255u) c->n++;
        o_max = s_ahora; o_ini = o_ult = ms; o_an = an_n; estado = S_OYE; mr_cambio = 1;
        return;
    case S_OYE:
        if (ms - u < 60u) return;
        u = ms;
        if (!medido()) return;
        c->db = (int16_t)s_ahora;
        if (s_ahora > o_max) o_max = s_ahora;
        if (s_ahora >= umbral - 3) o_ult = ms;
        if (ms - o_ult >= cfg.esp * 1000u || (cfg.tope && ms - o_ini >= cfg.tope * 1000u)) { acaba_oido(ms); sigue(); }
        return;
    default: return;
    }
}

/* ---- lo oido, en el hilo: al registro y, si se quiere, a un WAV ---- */
static const char *const MOD[9] = { "LSB", "USB", "AM", "CW", "RTTY", "FM", "--", "CW", "RTTY" };
static char ult_wav[64];
static void apunta(void)
{
    if (qr_ == qw_) return;
    const Oido o = cola[qr_ % 8u];
    static char b[200];
    char *p, w[64] = "";
    qr_++;
    const char *const mo = o.modo < 9u ? MOD[o.modo] : "--";
    if (o.wav && o.fin - o.ini > 8000u) {
        uint32_t d = o.ini > 8000u ? o.ini - 8000u : 0;  /* un segundo de antes */
        const uint32_t m = An_Primera() + 2u * AN_TR;
        if (d < m && m > 2u * AN_TR) d = m;
        d = d / AN_TR * AN_TR;
        ic_dir_make(DIR);
        p = P_s(w, DIR); *p++ = '\\'; p = P_n(p, o.ano); p = P_n2(p, o.mes); p = P_n2(p, o.dia); *p++ = '-'; p = P_n2(p, o.h); p = P_n2(p, o.m); p = P_n2(p, o.seg); *p++ = '_'; p = P_n(p, o.hz / 1000u); *p++ = '_'; p = P_s(p, mo); P_s(p, ".WAV");
        if (!An_Guarda(w, d, o.fin)) { w[0] = 0; To_Pon(T("LA SD NO DEJA GRABAR", "CANNOT RECORD TO THE CARD")); }
        strcpy(ult_wav, w);
    }
    for (uint32_t i = n_lg < 40u ? n_lg : 39u; i; i--) lg[i] = lg[i - 1u];
    lg[0] = o; lg[0].wav = w[0] != 0; if (n_lg < 40u) n_lg++;
    p = b;
    int f = ic_file_open(CSV, 2);
    if (f < 0) { ic_dir_make("C:\\IC-705\\LOG"); f = ic_file_open(CSV, 1); p = P_s(p, "date,time,khz,mode,name,max_dbm,seconds,file\r\n"); }
    p = P_n(p, o.ano); *p++ = '-'; p = P_n2(p, o.mes); *p++ = '-'; p = P_n2(p, o.dia); *p++ = ','; p = P_n2(p, o.h); *p++ = ':'; p = P_n2(p, o.m); *p++ = ':'; p = P_n2(p, o.seg); *p++ = ',';
    p = P_n(p, o.hz / 1000u); if (o.hz % 1000u) { *p++ = '.'; p = P_n(p, o.hz % 1000u / 100u); } *p++ = ','; p = P_s(p, mo); *p++ = ','; for (const char *q = o.nom; *q; q++) *p++ = *q == ',' ? ' ' : *q;
    *p++ = ','; if (o.db < 0) { *p++ = '-'; } p = P_n(p, (uint32_t)(o.db < 0 ? -o.db : o.db)); *p++ = ','; p = P_n(p, o.s); *p++ = ','; p = P_s(p, w[0] ? w + sizeof DIR : ""); p = P_s(p, "\r\n");
    if (f >= 0) { ic_file_write(f, b, (uint32_t)(p - b)); ic_file_close(f); }
    ic_log_u32("escaner.oido", o.hz / 1000u);
    mr_cambio = 1;
}

/* ---- pintar ---- */
static char *khz(char *p, uint32_t hz) { p = P_n(p, hz / 1000000u); *p++ = '.'; hz %= 1000000u; p = P_n(p, hz / 100000u); p = P_n2(p, hz / 1000u % 100u); if (hz % 1000u) { *p++ = '.'; p = P_n(p, hz % 1000u / 100u); } return p; }
static char *sg(char *p, int v) { if (v < 0) { *p++ = '-'; v = -v; } return P_n(p, (uint32_t)v); }
#define BY 66
#define BH 62
static uint32_t lpag;
void App_Pinta(void)
{
    char b[64], *p;
    static const char *const ES[2][6] = { { "PARADO", "BUSCANDO", "BUSCANDO", "BUSCANDO", "OYENDO", "EN PAUSA" }, { "STOPPED", "SCANNING", "SCANNING", "SCANNING", "ON SIGNAL", "PAUSED" } };
    const uint32_t e = estado, v = e >= S_PONE && e <= S_CONFIRMA;
    const Canal *const c = idx < n_ch ? &ch[idx] : 0;
    const uint32_t hz = e == S_PARADO || e == S_PAUSA || !c ? dl_hz : c->hz;
    L_caja(0, 0, LW, LH, CF);
    L_redonda(2, 2, 476, 58, CP, CF, e == S_OYE ? CV : CRA);
    khz(b, hz); L_txt(10, 10, b, 4, e == S_OYE ? CV : v ? CG : CT);
    L_txt(178, 9, ES[idioma ? 1 : 0][e], 1, e == S_OYE ? CV : v ? CC : CAM);
    p = P_s(b, e == S_PARADO || e == S_PAUSA || !c || c->modo == IGUAL ? Dl_Nombre() : MOD[c->modo]); if (c && c->nom[0] && e != S_PARADO && e != S_PAUSA) { p = P_s(p, "  "); P_s(p, c->nom); }
    L_txt(178, 30, b, 0, CT);
    P_s(sg(b, (int)s_ahora), " dBm"); L_dcha(470, 9, b, 1, s_ahora >= umbral ? CV : CT);
    if (umbral < 200) { p = P_s(b, T("ruido ", "noise ")); p = sg(p, (int)ruido); p = P_s(p, T("  salta a ", "  opens at ")); sg(p, (int)umbral); L_dcha(470, 30, b, 0, CG); }
    if (n_ch) { p = P_n(b, idx < n_ch ? idx + 1u : 0); *p++ = '/'; p = P_n(p, n_ch); L_dcha(470, 44, b, 0, CG); }
    U_corta(b, idioma ? RA[cfg.rango].en : RA[cfg.rango].es, 200, 0); L_txt(178, 44, b, 0, CG);
    L_redonda(2, BY - 2, 476, BH + 6, CP, CF, CRA);      /* un canal, una barra */
    if (n_ch) {
        const int w = 470 / (int)n_ch ? 470 / (int)n_ch : 1;
        for (uint32_t i = 0; i < n_ch; i++) {
            const int x = 5 + (int)(i * 470u / n_ch), h = (ch[i].db + 127) * BH / 100, g = w > 2 ? w - 1 : w;
            const uint32_t co = ch[i].fuera ? 0x40302C : ch[i].n ? CV : ch[i].db >= umbral ? CAM : 0x2F9FB0;
            L_caja(x, BY + BH - (h < 2 ? 2 : h > BH ? BH : h), g, h < 2 ? 2 : h > BH ? BH : h, co);
            if (ch[i].fuera) L_caja(x, BY + BH - 6, g, 6, 0x703028);
            if (i == idx && e != S_PARADO) L_caja(x, BY, g < 2 ? 2 : g, 4, CT);
        }
        if (umbral < 200) { const int y = BY + BH - (umbral + 127) * BH / 100; for (int x = 5; x < 475; x += 6) if (y > BY && y < BY + BH) L_caja(x, y, 3, 1, CRO); }
        Z_pon(2, BY - 2, 476, BH + 6, A_BARRA, 0);
    } else L_centro(0, LW, BY + 18, cfg.rango == 7u ? T("Pon tu lista en IC-7300\\SCAN.TXT de la SD", "Put your list in IC-7300\\SCAN.TXT on the card") : T("Elige un rango", "Choose a range"), 1, CG);
    for (uint32_t i = 0; i < 3u; i++) {                  /* lo ultimo oido */
        const uint32_t k = lpag * 3u + i;
        const int y = 136 + 22 * (int)i;
        if (k >= n_lg) { if (!i) L_txt(8, y + 3, T("Aquí sale lo que se oiga. Se guarda en LOG\\ESCANER.CSV", "What is heard shows here. Saved in LOG\\ESCANER.CSV"), 0, CG); break; }
        const Oido *const o = &lg[k];
        if (i & 1u) L_caja(2, y, 476, 22, CP);
        p = P_n2(b, o->h); *p++ = ':'; P_n2(p, o->m); L_txt(8, y + 4, b, 0, CG);
        khz(b, o->hz); L_txt(50, y + 2, b, 1, CT);
        L_txt(140, y + 4, o->modo < 9u ? MOD[o->modo] : "", 0, CG); L_txt(180, y + 4, o->nom, 0, CC);
        P_s(sg(b, o->db), " dBm"); L_dcha(340, y + 4, b, 0, CV); P_s(P_n(b, o->s), " s"); L_dcha(400, y + 4, b, 0, CG); if (o->wav) L_dcha(470, y + 4, "WAV", 0, CAM);
        Z_pon(2, y, 476, 22, A_LOG, (int)k);
    }
    P_s(P_n(P_s(b, T("SOBRE RUIDO +", "OVER NOISE +")), cfg.umb), " dB"); U_boton(2, 204, 170, 30, b, CT, A_UMB, 0);
    P_s(P_n(P_s(b, T("ESPERA ", "WAIT ")), cfg.esp), " s"); U_boton(176, 204, 98, 30, b, CT, A_ESP, 0);
    p = P_s(b, T("TOPE ", "MAX ")); if (cfg.tope) P_s(P_n(p, cfg.tope), " s"); else P_s(p, "NO"); U_boton(278, 204, 98, 30, b, CT, A_TOPE, 0);
    U_boton(380, 204, 98, 30, cfg.graba ? T("GRABA: SÍ", "REC: YES") : T("GRABA: NO", "REC: NO"), cfg.graba ? CRO : CG, A_GRABA, 0);
    U_boton(2, 238, 92, 32, T("RANGO", "RANGE"), CC, A_RANGO, 0);
    if (e == S_PARADO || e == S_PAUSA) U_fuerte(98, 238, 120, 32, e == S_PAUSA ? T("SEGUIR", "RESUME") : T("BUSCAR", "SCAN"), CV, A_VA, 0); else U_fuerte(98, 238, 120, 32, T("PARAR", "STOP"), CRO, A_VA, 0);
    U_boton(222, 238, 82, 32, T("SALTAR", "SKIP"), e == S_OYE ? CT : CG, A_SALTA, 0);
    U_boton(308, 238, 82, 32, T("EXCLUIR", "LOCK OUT"), e == S_OYE ? CAM : CG, A_FUERA, 0);
    U_boton(394, 238, 84, 32, "MENU", CT, A_MENU, 0);
}

/* ---- lo que se toca ---- */
static char texto[12];
static void nuevo_rango(void) { pide_para = 1; for (int i = 0; i < 50 && pide_para; i++) ic_sleep_ms(10); llena(); idx = 0; rn_n = 0; umbral = 200; ruido = -127; vuelta = 0; salva(); mr_cambio = 1; }
static void ve_a(uint32_t i) { if (i >= n_ch) return; idx = i; pide_va = 1; }
static void accion(int a, int g)
{
    static char m[260];
    char *p = m;
    switch (a) {
    case A_RANGO: for (uint32_t i = 0; i < N_RA; i++) { if (i) *p++ = '|'; if (i == cfg.rango) *p++ = '*'; p = P_s(p, idioma ? RA[i].en : RA[i].es); } Me_Abre(M_RANGO, 4, 6, m); break;
    case A_VA: if (estado == S_PARADO || estado == S_PAUSA) { if (!n_ch) { To_Pon(T("NO HAY FRECUENCIAS", "NO FREQUENCIES")); break; } if (otro(n_ch - 1u) >= n_ch) { To_Pon(T("ESTÁN TODAS EXCLUIDAS", "ALL ARE LOCKED OUT")); break; } pide_va = 1; } else pide_para = 1; break;
    case A_SALTA: if (estado == S_OYE) { ch[idx].fuera = 1; pide_salta = 1; To_Pon(T("FUERA HASTA CERRAR LA APP", "OUT UNTIL YOU CLOSE THE APP")); } break;
    case A_FUERA: if (estado == S_OYE) { ch[idx].fuera = 2; if (cfg.n_ex < N_EX) cfg.ex[cfg.n_ex++] = ch[idx].hz; salva(); pide_salta = 1; To_Pon(T("EXCLUIDA PARA SIEMPRE", "LOCKED OUT")); } break;
    case A_UMB: cfg.umb = cfg.umb == 6u ? 10 : cfg.umb == 10u ? 15 : cfg.umb == 15u ? 20 : cfg.umb == 20u ? 30 : 6; mediana(); salva(); break;
    case A_ESP: cfg.esp = cfg.esp == 2u ? 3 : cfg.esp == 3u ? 5 : cfg.esp == 5u ? 10 : 2; salva(); break;
    case A_TOPE: cfg.tope = cfg.tope == 0u ? 15 : cfg.tope == 15u ? 30 : cfg.tope == 30u ? 60 : 0; salva(); break;
    case A_GRABA: cfg.graba ^= 1u; salva(); break;
    case A_LOG: for (uint32_t i = 0; i < n_ch; i++) if (ch[i].hz == lg[g].hz) { ch[i].fuera = 0; ve_a(i); break; } break;
    case A_MENU: P_s(P_s(P_s(m, T("Volver a todas las saltadas|Borrar las excluidas|Antes en la lista|Después en la lista|", "Use the skipped ones again|Clear the lock-outs|Newer in the list|Older in the list|")), idioma ? "Español" : "English"), T("|Ayuda|Cerrar app", "|Help|Close app")); Me_Abre(M_MENU, 230, 4, m); break;
    default: return;
    }
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0;
    int g;
    if (ev == EV_BAJA) { a0 = Z_busca(x, y, &g0); return; }
    if (ev != EV_SUBE) return;
    if (a0 == A_BARRA) { if (n_ch) { const uint32_t i = (uint32_t)(x < 5 ? 0 : x - 5) * n_ch / 470u; if (i < n_ch) { ch[i].fuera = 0; ve_a(i); } } }
    else if (a0 && Z_busca(x, y, &g) == a0 && g == g0) accion(a0, g0);
    a0 = 0;
}
int App_Quiere(uint32_t k) { return k == IC_KEY_MULTI || k == IC_KEY_MENU; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_MULTI) { if (estado == S_OYE) pide_salta = 1; else accion(A_VA, 0); return 1; }
    if (k == IC_KEY_MENU) { accion(A_MENU, 0); return 1; }
    if (k == IC_KEY_EXIT && estado != S_PARADO) { pide_para = 1; return 1; }
    return 0;
}
void App_Mando(int c, int d) { (void)c; (void)d; }
const char *App_Pista(int id, const char *t, uint32_t *c) { (void)id; (void)t; *c = CG; return "kHz"; }
static uint32_t lee_khz(void) { char *p = texto; return num(&p); }
void App_Texto(int id, int ok)
{
    static uint32_t de, a;
    if (!ok) return;
    const uint32_t v = lee_khz();
    if (id == TE_DE) { de = v; texto[0] = 0; Te_Abre(TE_A, T("HASTA (kHz)", "TO (kHz)"), texto, 9); return; }
    if (id == TE_A) { a = v; strcpy(texto, "10"); Te_Abre(TE_PASO, T("PASO (kHz)", "STEP (kHz)"), texto, 6); return; }
    if (de < 30000u || a > 74800000u || a <= de || v < 100u || (a - de) / v >= N_CH) { To_Pon(T("NO VALE. HASTA 400 PASOS, DE 30 A 74800 kHz", "NOT VALID. UP TO 400 STEPS, 30 TO 74800 kHz")); return; }
    cfg.de = de; cfg.a = a; cfg.paso = v; cfg.modo = IGUAL; cfg.rango = 8; nuevo_rango();
}
void App_Dialogo(int id, int b) { (void)id; (void)b; }
void App_Menu(int id, int i)
{
    if (i < 0) return;
    if (id == M_RANGO) { if (i == 8) { texto[0] = 0; Te_Abre(TE_DE, T("DESDE (kHz)", "FROM (kHz)"), texto, 9); return; } cfg.rango = (uint8_t)i; nuevo_rango(); }
    if (id == M_MENU) {
        if (i == 0) for (uint32_t k = 0; k < n_ch; k++) if (ch[k].fuera == 1u) ch[k].fuera = 0;
        if (i == 1) { cfg.n_ex = 0; for (uint32_t k = 0; k < n_ch; k++) ch[k].fuera = 0; salva(); }
        if (i == 2 && lpag) lpag--;
        if (i == 3 && (lpag + 1u) * 3u < n_lg) lpag++;
        if (i == 4) { idioma = !idioma; Dat_Guarda(); }
        if (i == 5) Ma_Ayuda(99);
        if (i == 6) Mr_Cierra();
    }
    mr_cambio = 1;
}
int App_Empieza(void) { ch = ic_alloc(N_CH * sizeof *ch); return ch && An_Empieza(); }
void App_Abre(void)
{
    int ok = 0;
    const int f = ic_file_open(SET, 0);
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u && cfg.rango < N_RA && cfg.n_ex <= N_EX && cfg.umb >= 6u && cfg.umb <= 30u && cfg.esp >= 2u && cfg.esp <= 10u && cfg.tope <= 60u && cfg.graba < 2u; ic_file_close(f); }
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; cfg.umb = 10; cfg.esp = 3; cfg.tope = 30; cfg.de = 26565000; cfg.a = 27855000; cfg.paso = 10000; cfg.modo = IGUAL; }
    estado = S_PARADO; pide_para = pide_va = pide_salta = 0; n_lg = 0; lpag = 0;
    llena(); idx = 0; rn_n = 0; umbral = 200;
}
void App_Cierra(void)
{
    pide_para = 1;
    for (int i = 0; i < 50 && pide_para; i++) ic_sleep_ms(10);
    vuelve = 1;                                          /* lo hace ui.tick */
    for (int i = 0; i < 100 && vuelve; i++) ic_sleep_ms(20);
    while (qr_ != qw_) apunta();
}
void App_Para(void) {}
void App_Paso(void)
{
    static uint32_t u;
    apunta();
    if (ahora - u > 200u) { u = ahora; mr_cambio = 1; }
}
