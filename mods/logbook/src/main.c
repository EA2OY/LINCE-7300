/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: LOGBOOK, el cuaderno: contactos de fonia y CW, y activaciones (POTA, SOTA, WWFF...) */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/paises.h"
#include "../../comun/dial.h"
#include "../../comun/red.h"
#include "linea.h"
#include "ayuda_txt.h"
const char App_marca[] = "logbook.listo";
static const char RUTA[2][24] = { "C:\\IC-705\\FT8LOG.ADI", "C:\\IC-705\\LINCELOG.ADI" }, TMP[2][24] = { "C:\\IC-705\\FT8LOG.TMP", "C:\\IC-705\\LINCELOG.TMP" }, SET[] = "C:\\IC-705\\LOGBOOK.SET";
static const char CAB[] = "LINCE 7300\r\n<ADIF_VER:5>3.1.4 <PROGRAMID:10>LINCE-7300 <EOH>\r\n";
enum { A_CAMPO = 1, A_ACT, A_FILA, A_ESCRIBE, A_LIMPIA, A_APUNTA, A_MODO, A_ATRAS, A_PRO, A_REF, A_YO, A_LOC, A_OTROS, A_EXPORTA, A_AYUDA, A_IDIOMA, A_CIERRA, A_DEJA, A_RED, A_SERV, A_USU, A_CLA, A_SUBE };
enum { F_CALL, F_ENV, F_REC, F_REF, F_LOC, F_NOTA, F_HORA, F_FREC, F_N };
enum { TE_LINEA = 1, TE_CAMPO, TE_REF = 40, TE_YO, TE_LOC, TE_USU, TE_CLA };
enum { DI_BORRA = 1, DI_OTRA, DI_SUBE };
enum { ME_MODO = 1, ME_FILA, ME_PRO };
enum { P_LOG, P_ACT, P_RED };

/* ---- lo que se guarda: la activacion ---- */
static struct { uint32_t ver; uint8_t pro, otros, dig, x; char ref[36], yo[16], loc[9], fecha[9]; } act;
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); int ok = f >= 0; if (ok) { ok = ic_file_write(f, &act, sizeof act) == (int)sizeof act; ok = ic_file_close(f) == 0 && ok; } if (!ok) To_Pon(T("LA SD NO GUARDA", "SD CARD NOT SAVING")); }
static const struct { const char *n, *m, *s; } MO[] = { { "AUTO", "", "" }, { "SSB", "SSB", "" }, { "CW", "CW", "" }, { "FM", "FM", "" }, { "AM", "AM", "" }, { "RTTY", "RTTY", "" }, { "FT8", "FT8", "" }, { "FT4", "MFSK", "FT4" }, { "PSK31", "PSK", "PSK31" } };
#define N_MO 9u

/* ---- los contactos: los de la activacion (o los ultimos), enteros; de todos, lo justo para saber si ya se ha hablado con el ---- */
#define N_QS 600u
#define N_PAS 8192u
typedef struct { Adi a; uint8_t arch; } Qs;
static Qs *qs;
static uint16_t *orden;
static uint32_t n_qs, n_pas, total, perdidos;
static struct Pas { uint32_t h; uint16_t dia; uint8_t ban, gru; } *pas;
static uint32_t carga, c_arch, c_n;                      /* carga: 0 hecha, 1 empezar, 2 leyendo */
static uint32_t huella(const char *s) { uint32_t h = 2166136261u; for (; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u; return h; }
static uint32_t dia_de(const char *f) { uint32_t v = 0; for (int i = 0; i < 8; i++) { if (f[i] < '0' || f[i] > '9') return 0; v = v * 10u + (uint32_t)(f[i] - '0'); } return (v / 10000u - 2000u) % 128u << 9 | v / 100u % 100u << 5 | v % 100u; }
static const char *modo_de(const Adi *a) { return a->sub[0] ? a->sub : a->modo; }

static struct ic_clock utc;
static char hoy[9];
static void hora(void)
{
    static const uint8_t D[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    struct ic_clock c;
    ic_clock(&c);
    if (c.month < 1 || c.month > 12 || c.day < 1) { c.month = 1; c.day = 1; }
    int h = (int)c.hour - (int)mi_utc;
    const uint32_t dm = D[c.month - 1u] + (c.month == 2 && c.year % 4u == 0);
    if (h < 0) { h += 24; if (c.day > 1) c.day--; else { if (c.month > 1) c.month--; else { c.month = 12; c.year--; } c.day = (uint8_t)(D[c.month - 1u] + (c.month == 2 && c.year % 4u == 0)); } }
    else if (h > 23) { h -= 24; if (++c.day > dm) { c.day = 1; if (++c.month > 12) { c.month = 1; c.year++; } } }
    c.hour = (uint8_t)h;
    utc = c;
    char *p = P_n(hoy, 2000u + c.year % 100u);
    P_n2(P_n2(p, c.month), c.day);
}
static int mio(const Adi *a)                             /* si es de esta activacion */
{
    if (!act.pro) return 1;
    if (strcmp(a->fecha, act.fecha)) return 0;
    if (a->mi_ref[0]) return !strcmp(a->mi_sig, PRO[act.pro].n) && !strcmp(a->mi_ref, act.ref);
    return act.otros;
}
static int cmp(const Adi *a, const Adi *b) { const int r = strcmp(a->fecha, b->fecha); return r ? r : strcmp(a->hora, b->hora); }
static void ordena(void)
{
    for (uint32_t i = 0; i < n_qs; i++) {
        uint32_t k = i;
        while (k && cmp(&qs[orden[k - 1u]].a, &qs[i].a) > 0) { orden[k] = orden[k - 1u]; k--; }
        orden[k] = (uint16_t)i;
    }
}
static void recuerda(const Adi *a)
{
    struct Pas *const p = &pas[n_pas++ % N_PAS];
    p->h = huella(a->call); p->dia = (uint16_t)dia_de(a->fecha); p->ban = (uint8_t)Adi_Banda(a->hz); p->gru = (uint8_t)Adi_Grupo(a->modo);
}
static void mete(const Adi *a, uint32_t arch)
{
    uint32_t i = n_qs;
    if (i >= N_QS) {                                     /* sin activacion se quedan los ultimos; en una, no cabe */
        if (act.pro) { perdidos++; return; }
        i = c_n % N_QS;
    } else n_qs++;
    c_n++;
    qs[i].a = *a; qs[i].arch = (uint8_t)arch;
}
static void carga_paso(void)
{
    static Adi a;
    const uint32_t t = ahora;
    if (carga == 1u) { n_qs = n_pas = total = perdidos = c_n = c_arch = 0; carga = 2; if (!Adi_Abre(RUTA[0])) c_arch = 1; else return; if (!Adi_Abre(RUTA[1])) { carga = 0; } mr_cambio = 1; return; }
    for (int n = 0; ahora - t < 40u && n < 60; n++) {
        if (Adi_Lee(&a)) {
            Li_Mayus(a.call);
            if (!a.call[0]) continue;
            total++; recuerda(&a);
            if (mio(&a)) mete(&a, c_arch);
            continue;
        }
        Adi_Cierra();
        if (!c_arch++ && Adi_Abre(RUTA[1])) return;
        ordena(); carga = 0; mr_cambio = 1;
        ic_log_u32("logbook.cargados", total);
        return;
    }
}

/* ---- el contacto que se escribe ---- */
static Adi fo;
static int ed = -1, h_fija, f_fija;                      /* ed: el que se cambia; fijas: puestas a mano */
static uint32_t mo;                                      /* MO */
static Pa_Quien quien;
static int hay_q, km, az, rep;                           /* rep: 1 repetido, 2 hablado otro dia, 0 nuevo */
static struct Pas antes;
static uint32_t modo_ahora(void)
{
    if (mo) return mo;
    switch (dl_modo) { case 3: case 7: return 2; case 4: case 8: return 5; case 5: return dl_data > 0 ? act.dig : 3u; case 2: return dl_data > 0 ? act.dig : 4u; default: return dl_data > 0 ? act.dig : 1u; }
}
static const char *rst_de(uint32_t m) { return m == 2u || m == 5u || m == 8u ? "599" : m == 6u || m == 7u ? "" : "59"; }
static void pone_modo(void) { const uint32_t m = modo_ahora(); if (ed < 0 || mo) { strcpy(fo.modo, MO[m].m); strcpy(fo.sub, MO[m].s); } if (ed < 0 && !f_fija) fo.hz = dl_hz; }
static int ya(const char *call, const char *ref, uint32_t hz, const char *modo)      /* repetido en esta activacion (o hoy): misma banda, misma clase de modo y, si viene de una referencia, la misma */
{
    for (uint32_t i = 0; i < n_qs; i++) {
        const Adi *const q = &qs[i].a;
        if ((int)i != ed && !strcmp(q->call, call) && !strcmp(q->fecha, act.pro ? act.fecha : hoy) && Adi_Banda(q->hz) == Adi_Banda(hz) && Adi_Grupo(q->modo) == Adi_Grupo(modo) && (!ref[0] || !strcmp(q->ref, ref))) return 1;
    }
    return 0;
}
static int hablado(const char *call)                     /* la ultima vez */
{
    const uint32_t h = huella(call), n = n_pas < N_PAS ? n_pas : N_PAS;
    int hay = 0;
    for (uint32_t i = 0; i < n; i++) if (pas[i].h == h && (!hay || pas[i].dia >= antes.dia)) { antes = pas[i]; hay = 1; }
    return hay;
}
static Geo yo_p;
static int yo_hay;
static void mira(void)                                   /* quien es, donde esta y si ya se ha hablado */
{
    Geo p;
    const char *const l = act.loc[0] ? act.loc : mi_grid;
    yo_hay = geo_loc(l, &yo_p);
    hay_q = fo.call[0] && Pa_Busca(fo.call, &quien);
    Pa_Cierra();
    int hay = geo_loc(fo.grid, &p);
    if (!hay && hay_q && quien.sitio) { p = quien.p; hay = 1; }
    km = -1;
    if (hay && yo_hay) geo_ruta(yo_p, p, &km, &az);
    pone_modo();
    rep = !fo.call[0] ? 0 : ya(fo.call, fo.ref, fo.hz, fo.modo) ? 1 : ed < 0 && hablado(fo.call) ? 2 : 0;
    mr_cambio = 1;
}
#include "red_log.inc"
static void limpia(void)
{
    memset(&fo, 0, sizeof fo);
    ed = -1; h_fija = f_fija = 0; mo = 0; hay_q = 0; km = -1; rep = 0;
    pone_modo();
    strcpy(fo.rst_s, rst_de(modo_ahora())); strcpy(fo.rst_r, fo.rst_s);
    mr_cambio = 1;
}
static uint32_t cuenta(void)                             /* los que valen: sin repetidos; en SOTA, estaciones distintas */
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < n_qs; i++) {
        const Adi *const a = &qs[i].a;
        uint32_t k = 0;
        for (; k < i; k++) {
            const Adi *const b = &qs[k].a;
            if (!strcmp(a->call, b->call) && (act.pro == 2u || (Adi_Banda(a->hz) == Adi_Banda(b->hz) && Adi_Grupo(a->modo) == Adi_Grupo(b->modo) && !strcmp(a->ref, b->ref)))) break;
        }
        n += k == i;
    }
    return n;
}
static uint32_t van;
static int anade(const char *ruta, const char *b, uint32_t n)
{
    int f = ic_file_open(ruta, 2), ok = 1;
    if (f < 0) { f = ic_file_open(ruta, 1); ok = f >= 0 && ic_file_write(f, CAB, sizeof CAB - 1u) == (int)(sizeof CAB - 1u); }
    ok = ok && f >= 0 && ic_file_write(f, b, n) == (int)n;
    if (f >= 0) ok = ic_file_close(f) == 0 && ok;
    return ok;
}
static void apunta(void)
{
    static char b[1400];
    if (carga) { To_Pon(T("LEYENDO EL LOG, ESPERA", "READING THE LOG, WAIT")); return; }
    if (!Dat_Indicativo(fo.call)) { To_Pon(T("FALTA EL INDICATIVO", "CALLSIGN MISSING")); return; }
    if (ed < 0 && act.pro && !act.ref[0]) { To_Pon(T("PON TU REFERENCIA", "SET YOUR REFERENCE")); return; }
    pone_modo();
    hora();
    if (ed < 0) {
        strcpy(fo.fecha, act.pro ? act.fecha : hoy);
        if (!h_fija) { char *p = P_n2(P_n2(fo.hora, utc.hour), utc.min); P_n2(p, utc.sec); }
        strcpy(fo.mi_call, act.yo[0] ? act.yo : mi_call);
        strcpy(fo.mi_grid, act.loc[0] ? act.loc : mi_grid);
        if (act.pro) { strcpy(fo.mi_sig, PRO[act.pro].n); strcpy(fo.mi_ref, act.ref); }
    }
    uint32_t n = Adi_Escribe(b, sizeof b - 500u, &fo);
    int ok = n != 0;
    if (ok && ed >= 0) {
        const Qs *const q = &qs[ed];
        const uint32_t r = Adi_Resto(RUTA[q->arch], q->a.ini, q->a.fin, b + n - 7u, 480);      /* lo que otra app hubiera puesto de mas */
        strcpy(b + n - 7u + r, "<EOR>\r\n");
        ok = Adi_Cambia(RUTA[q->arch], TMP[q->arch], q->a.ini, q->a.fin, b);
    } else if (ok) ok = anade(RUTA[1], b, n);
    ic_log_u32("logbook.apuntado", (uint32_t)ok);
    if (!ok) { To_Pon(T("LA SD NO GUARDA. NO SE HA APUNTADO", "SD CARD NOT SAVING. NOT LOGGED")); return; }
    char t[64], *p = P_s(t, ed >= 0 ? T("CAMBIADO ", "CHANGED ") : T("APUNTADO ", "LOGGED "));
    P_s(p, fo.call);
    To_Pon(t);
    limpia();
    carga = 1;                                           /* se vuelve a leer: asi lo que se ve es lo que hay en la tarjeta */
}

/* ---- pintar ---- */
static int pag, marca = -1;
static Lista li = { .alto = 96 };
static char *f_hz(char *b, uint32_t hz) { b = P_n(b, hz / 1000000u); *b++ = '.'; for (uint32_t d = 100000u; d >= 1000u; d /= 10u) *b++ = (char)('0' + hz / d % 10u); *b = 0; return b; }
static void campo(int x, int y, int w, int h, const char *t, const char *v, uint32_t c, int f)
{
    L_redonda(x, y, w, h, CP2, CP, f == F_CALL ? CC : 0x46566A);
    L_txt(x + 6, y + 3, t, 0, CG);
    char b[44];
    U_corta(b, v, w - 10, 1);
    L_txt(x + 6, y + h - 18, b, 1, c);
    Z_pon(x, y, w, h, A_CAMPO, f);
}
static void pinta_log(void)
{
    char b[96], *p;
    /* arriba: la activacion, cuanto falta, la radio */
    L_caja(0, 0, LW, 34, CP);
    const uint32_t meta = PRO[act.pro].meta, bien = meta && van >= meta;
    L_redonda(3, 3, 196, 28, CRA, CP2, act.pro ? CC : 0x46566A);
    p = P_s(b, act.pro ? PRO[act.pro].n : T("CUADERNO", "LOGBOOK"));
    if (act.pro) { *p++ = ' '; P_s(p, act.ref[0] ? act.ref : T("SIN REFERENCIA", "NO REFERENCE")); }
    char c[48];
    U_corta(c, b, 184, 1);
    L_centro(3, 196, 9, c, 1, act.pro ? CT : CG);
    Z_pon(0, 0, 204, 36, A_ACT, 0);
    if (act.pro) {                                       /* la barra */
        L_redonda(206, 6, 118, 22, CF, CF, 0x46566A);
        const int w = meta ? (int)(van >= meta ? 114u : van * 114u / meta) : 0;
        if (w > 3) L_redonda(208, 8, w, 18, bien ? 0x2A9A58 : 0x2A6A9A, bien ? 0x1C6A3C : 0x1C486A, bien ? CV : CAZ);
        p = P_n(b, van);
        if (meta) { *p++ = '/'; P_n(p, meta); }
        L_centro(206, 118, 10, b, 1, CT);
    } else { p = P_n(b, total); P_s(p, T(" contactos", " contacts")); L_centro(206, 118, 11, carga ? T("Leyendo...", "Reading...") : b, 0, CG); }
    f_hz(b, dl_hz); p = b + strlen(b); *p++ = ' '; P_s(p, Dl_Nombre());
    L_dcha(474, 3, b, 1, CC);
    p = P_n2(b, utc.hour); *p++ = ':'; p = P_n2(p, utc.min); P_s(p, " UTC");
    L_dcha(474, 19, b, 0, CG);
    /* los campos */
    const int nuevo = ed < 0;
    campo(4, 38, 132, 38, nuevo ? T("INDICATIVO", "CALLSIGN") : T("CAMBIAR", "EDIT"), fo.call[0] ? fo.call : "-", rep == 1 ? CRO : CT, F_CALL);
    campo(140, 38, 56, 38, T("DOY", "SENT"), fo.rst_s, CT, F_ENV);
    campo(200, 38, 56, 38, T("ME DA", "RCVD"), fo.rst_r, CT, F_REC);
    campo(260, 38, 132, 38, fo.sig[0] ? fo.sig : T("SU REFERENCIA", "THEIR REF"), fo.ref, CAM, F_REF);
    campo(396, 38, 80, 38, "LOCATOR", fo.grid, CT, F_LOC);
    campo(4, 80, 192, 34, T("NOTA", "NOTE"), fo.nota, CT, F_NOTA);
    char h[8];
    if (nuevo && !h_fija) { p = P_n2(h, utc.hour); *p++ = ':'; P_n2(p, utc.min); } else { h[0] = fo.hora[0]; h[1] = fo.hora[1]; h[2] = ':'; h[3] = fo.hora[2]; h[4] = fo.hora[3]; h[5] = 0; }
    campo(200, 80, 56, 34, T("HORA", "TIME"), h, h_fija ? CAM : CT, F_HORA);
    f_hz(b, fo.hz); p = b + strlen(b); *p++ = ' '; P_s(p, Adi_NBanda(fo.hz));
    campo(260, 80, 132, 34, "MHz", b, f_fija ? CAM : CT, F_FREC);
    L_redonda(396, 80, 80, 34, CP2, CP, 0x46566A);
    L_txt(402, 83, T("MODO", "MODE"), 0, CG);
    L_txt(402, 96, modo_de(&fo), 1, mo ? CAM : CT);
    Z_pon(396, 80, 80, 34, A_MODO, 0);
    /* quien es */
    if (rep == 1) { L_redonda(4, 117, 472, 18, 0xB02828, 0x801818, CRO); L_centro(4, 472, 119, T("REPETIDO: YA APUNTADO EN ESTA BANDA Y MODO", "DUPE: ALREADY LOGGED ON THIS BAND AND MODE"), 0, 0xFFFFFF); }
    else {
        b[0] = 0; p = b;
        if (hay_q) p = P_s(b, quien.nombre);
        if (km >= 0) { p = P_s(p, "  "); p = P_n(p, (uint32_t)km); p = P_s(p, T(" km  rumbo ", " km  bearing ")); p = P_n(p, (uint32_t)az); }
        if (r_quien[0] && !strcmp(fo.call, r_call)) { char c2[72]; p = P_s(p, "   "); U_corta(c2, r_quien, (rep == 2 ? 350 : 466) - L_ancho(b, 0), 0); if (L_ancho(b, 0) < 300) P_s(p, c2); }
        L_txt(6, 119, fo.call[0] ? b : T("Toca ESCRIBIR. Vale todo en una línea: EA5TEST 59 57 ES-0123", "Touch WRITE. All on one line: EA5TEST 59 57 ES-0123"), 0, fo.call[0] ? CC : CG);
        if (rep == 2) {
            p = P_s(b, T("Hablado el ", "Worked ")); p = P_n2(p, antes.dia & 31u); *p++ = '-'; p = P_n2(p, antes.dia >> 5 & 15u); *p++ = '-'; P_n2(p, antes.dia >> 9);
            L_dcha(474, 119, b, 0, CV);
        }
    }
    /* la lista, el ultimo arriba */
    L_caja(0, 137, LW, 97, CF);
    ly0 = 138; ly1 = 234;
    li.total = (int)n_qs * 24;
    for (uint32_t k = 0; k < n_qs; k++) {
        const int y = 138 + (int)k * 24 - li.pos / 16;
        if (y < 114 || y > 234) continue;
        const uint32_t i = orden[n_qs - 1u - k];
        const Adi *const a = &qs[i].a;
        if ((int)i == ed || (int)i == marca) L_caja(0, y, 474, 23, 0x1C3A4C); else if (k & 1u) L_caja(0, y, 474, 23, CP);
        if (act.pro) { b[0] = a->hora[0]; b[1] = a->hora[1]; b[2] = ':'; b[3] = a->hora[2]; b[4] = a->hora[3]; b[5] = 0; } else { b[0] = a->fecha[6]; b[1] = a->fecha[7]; b[2] = '-'; b[3] = a->fecha[4]; b[4] = a->fecha[5]; b[5] = 0; }
        L_txt(6, y + 5, b, 0, CG);
        L_txt(46, y + 3, a->call, 1, CT);
        L_txt(176, y + 5, Adi_NBanda(a->hz), 0, CG);
        L_txt(216, y + 5, modo_de(a), 0, CG);
        L_txt(262, y + 5, a->rst_s, 0, CG); L_txt(294, y + 5, a->rst_r, 0, CG);
        U_corta(b, a->ref[0] ? a->ref : a->nota[0] ? a->nota : a->grid, 142, 0);
        L_txt(328, y + 5, b, 0, a->ref[0] ? CAM : CG);
        const int za = y < 138 ? 138 : y, zb = y + 24 > 234 ? 234 : y + 24;
        if (zb > za) Z_pon(0, za, 474, zb - za, A_FILA, (int)i);
    }
    if (!n_qs) L_centro(0, LW, 176, carga ? T("Leyendo el log...", "Reading the log...") : act.pro ? T("Aún no hay contactos en esta activación", "No contacts in this activation yet") : T("Aún no hay contactos", "No contacts yet"), 0, CG);
    Li_Barra(&li, 476, 138, 96);
    ly0 = 0; ly1 = LH;
    L_caja(0, 234, LW, 38, CP);
    U_boton(4, 236, 128, 34, T("ESCRIBIR", "WRITE"), CC, A_ESCRIBE, 0);
    U_boton(136, 236, 100, 34, nuevo ? T("LIMPIAR", "CLEAR") : T("DEJARLO", "CANCEL"), CT, A_LIMPIA, 0);
    U_boton(240, 236, 100, 34, "MENU", CT, A_ACT, 0);
    U_fuerte(344, 236, 132, 34, nuevo ? T("APUNTAR", "LOG IT") : T("GUARDAR", "SAVE"), fo.call[0] ? rep == 1 ? 0xA06018 : 0x2A8A50 : 0x34424E, A_APUNTA, 0);
}
static void pinta_act(void)
{
    char b[64];
    L_caja(0, 0, LW, 34, CP);
    L_linea(26 * 16, 10 * 16, 18 * 16, 17 * 16, 36, CT); L_linea(18 * 16, 17 * 16, 26 * 16, 24 * 16, 36, CT);
    L_txt(48, 9, T("ACTIVACIÓN", "ACTIVATION"), 1, CT);
    Z_pon(0, 0, 160, 36, A_ATRAS, 0); U_boton(354, 3, 122, 28, "INTERNET", red_hay == RED_BIEN ? CV : CT, A_RED, 0);
    const uint32_t meta = PRO[act.pro].meta;
    U_dato(6, 40, 152, 48, T("PROGRAMA", "PROGRAM"), act.pro ? PRO[act.pro].n : T("NINGUNO", "NONE"), act.pro ? CC : CT, A_PRO, 0);
    U_corta(b, act.ref[0] ? act.ref : "-", 300, 1);
    U_dato(164, 40, 310, 48, T("MI REFERENCIA (VARIAS, CON COMAS)", "MY REFERENCE (SEVERAL, WITH COMMAS)"), b, act.pro ? CAM : CG, act.pro ? A_REF : 0, 0);
    U_dato(6, 92, 152, 48, T("MI INDICATIVO", "MY CALLSIGN"), act.yo[0] ? act.yo : mi_call[0] ? mi_call : "-", CT, A_YO, 0);
    U_dato(164, 92, 152, 48, T("MI LOCATOR", "MY GRID"), act.loc[0] ? act.loc : mi_grid[0] ? mi_grid : "-", CT, A_LOC, 0);
    U_dato(322, 92, 152, 48, T("CONTAR FT8 Y OTRAS", "COUNT FT8, OTHERS"), act.otros ? T("SI", "YES") : "NO", act.otros ? CV : CT, A_OTROS, 0);
    char *p = P_n(b, n_qs);
    p = P_s(p, act.pro ? T(" contactos hoy, ", " contacts today, ") : T(" contactos", " contacts"));
    if (act.pro) { p = P_n(p, van); p = P_s(p, T(" válidos", " valid")); if (meta) { p = P_s(p, T(". Hacen falta ", ". Needed: ")); P_n(p, meta); } }
    L_txt(8, 152, b, 1, meta && van >= meta ? CV : CT);
    if (perdidos) L_txt(8, 172, T("Son más de 600: los demás no se ven ni se exportan", "More than 600: the rest are not shown or exported"), 0, CAM);
    U_fuerte(6, 186, 230, 38, T("SACAR EL ARCHIVO ADIF", "MAKE THE ADIF FILE"), n_qs ? 0x2A7A9A : 0x34424E, A_EXPORTA, 0);
    U_boton(242, 186, 232, 38, T("OTRA ACTIVACIÓN", "NEW ACTIVATION"), CT, A_DEJA, 0);
    U_boton(6, 230, 152, 38, T("AYUDA", "HELP"), CT, A_AYUDA, 0);
    U_boton(164, 230, 152, 38, idioma ? "ESPAÑOL" : "ENGLISH", CT, A_IDIOMA, 0);
    U_boton(322, 230, 152, 38, T("CERRAR APP", "CLOSE APP"), CT, A_CIERRA, 0);
}
void App_Pinta(void) { L_caja(0, 0, LW, LH, CF); if (pag == P_LOG) pinta_log(); else if (pag == P_RED) pinta_red(); else pinta_act(); }

/* ---- el archivo de la activacion: uno por referencia, con el nombre que piden ---- */
static uint32_t exporta(void)
{
    static char b[1400];
    char ruta[96], nom[64], uno[24];
    uint32_t hechos = 0;
    ic_dir_make("C:\\IC-705\\LOG");
    const char *r = act.pro ? act.ref : "LOG";
    while (*r) {
        uint32_t k = 0;
        while (*r == ' ') r++;
        while (*r && *r != ',') { if (k < 23u && *r != ' ') uno[k++] = *r; r++; }
        uno[k] = 0;
        if (*r) r++;
        if (!k) continue;
        char *p = P_s(nom, act.yo[0] ? act.yo : mi_call[0] ? mi_call : "NOCALL");
        *p++ = '@'; p = P_s(p, uno); *p++ = '-'; p = P_s(p, act.pro ? act.fecha : hoy); P_s(p, ".ADI");
        for (p = nom; *p; p++) if (*p == '/') *p = '-';
        P_s(P_s(ruta, "C:\\IC-705\\LOG\\"), nom);
        ic_file_delete(ruta);
        const int f = ic_file_open(ruta, 1);
        int ok = f >= 0 && ic_file_write(f, CAB, sizeof CAB - 1u) == (int)(sizeof CAB - 1u);
        for (uint32_t i = 0; ok && i < n_qs; i++) {
            Adi a = qs[orden[i]].a;
            strcpy(a.mi_call, act.yo[0] ? act.yo : a.mi_call[0] ? a.mi_call : mi_call);
            if (act.pro) { strcpy(a.mi_sig, PRO[act.pro].n); strcpy(a.mi_ref, uno); if (act.loc[0]) strcpy(a.mi_grid, act.loc); }
            const uint32_t n = Adi_Escribe(b, sizeof b, &a);
            ok = n && ic_file_write(f, b, n) == (int)n;
        }
        if (f >= 0) ok = ic_file_close(f) == 0 && ok;
        if (!ok) return 0;
        hechos++;
    }
    ic_log_u32("logbook.exportado", hechos);
    return hechos;
}

/* ---- lo que se toca ---- */
static char linea[80], valor[48];
static int campo_n;
static void abre_linea(void)
{
    linea[0] = 0;
    if (fo.call[0] && ed < 0) { char *p = P_s(linea, fo.call); *p++ = ' '; *p = 0; }
    Te_Abre(TE_LINEA, T("INDICATIVO, RST, REFERENCIA, NOTA", "CALLSIGN, RST, REFERENCE, NOTE"), linea, 70);
}
static char *donde(int f, uint32_t *max, const char **t)
{
    static const uint8_t M[F_N] = { 11, 4, 4, 19, 6, 38, 5, 10 };
    char *const V[F_N] = { fo.call, fo.rst_s, fo.rst_r, fo.ref, fo.grid, fo.nota, 0, 0 };
    const char *const N[F_N] = { T("INDICATIVO", "CALLSIGN"), T("INFORME QUE DOY", "REPORT SENT"), T("INFORME QUE ME DA", "REPORT RECEIVED"), T("SU REFERENCIA", "THEIR REFERENCE"), "LOCATOR", T("NOTA", "NOTE"), T("HORA UTC, 1032", "UTC TIME, 1032"), "MHz" };
    *max = M[f]; *t = N[f];
    return V[f];
}
static void accion(int a, int g)
{
    static char ro[160];
    char *p = ro;
    switch (a) {
    case A_ESCRIBE: abre_linea(); break;
    case A_CAMPO: {
        uint32_t m; const char *t;
        const char *const v = donde(g, &m, &t);
        if (g == F_CALL && ed < 0) { abre_linea(); break; }
        campo_n = g;
        if (g == F_HORA) { strcpy(valor, ed >= 0 || h_fija ? fo.hora : ""); valor[4] = 0; } else if (g == F_FREC) f_hz(valor, fo.hz); else strcpy(valor, v);
        Te_Abre(TE_CAMPO, t, valor, m);
        break;
    }
    case A_LIMPIA: limpia(); break;
    case A_APUNTA: apunta(); break;
    case A_ACT: pag = P_ACT; break;
    case A_ATRAS: if (pag == P_RED) { pag = P_ACT; break; } pag = P_LOG; mira(); break;
    case A_RED: pag = P_RED; break;
    case A_SERV: rl.serv = (rl.serv + 1u) % N_S; r_ses[0] = r_call[0] = r_pide[0] = r_quien[0] = 0; rl_salva(); break;
    case A_USU: campo_n = g; strcpy(valor, rl.usu[g]); Te_Abre(TE_USU, g ? T("USUARIO DE eQSL", "eQSL USER") : T("USUARIO", "USER"), valor, 23); break;
    case A_CLA: campo_n = g; valor[0] = 0; Te_Abre(TE_CLA, T("CLAVE", "PASSWORD"), valor, 31); break;
    case A_SUBE: {
        static char t[160];
        if (r_paso > 2u) { r_acaba(T("PARADO. SUBIDOS: ", "STOPPED. SENT: ")); break; }
        if (!rl.usu[1][0] || !rl.cla[1][0]) { To_Pon(T("PON TU USUARIO Y TU CLAVE DE eQSL", "SET YOUR eQSL USER AND PASSWORD")); break; }
        if (!n_qs || carga) { To_Pon(T("NO HAY CONTACTOS", "NO CONTACTS")); break; }
        if (red_hay != RED_BIEN) { To_Pon(T("NO HAY INTERNET", "NO INTERNET")); break; }
        p = P_n(P_s(t, T("Nuevos: ", "New: ")), r_cuantos()); p = P_n(P_s(p, T(". En la lista: ", ". In the list: ")), n_qs); P_s(p, T(".\nVan a la cuenta de eQSL que has puesto. Los repetidos no se duplican.", ".\nThey go to the eQSL account you set. Repeated ones are not duplicated."));
        Di_Abre(DI_SUBE, T("¿SUBIR A eQSL?", "SEND TO eQSL?"), t, "NO", T("TODOS", "ALL"), T("NUEVOS", "NEW ONES"), 0);
        break;
    }
    case A_MODO: for (uint32_t i = 0; i < N_MO; i++) { if (i) *p++ = '|'; if (i == mo) *p++ = '*'; p = P_s(p, MO[i].n); } Me_Abre(ME_MODO, 380, 20, ro); break;
    case A_FILA: marca = g; Me_Abre(ME_FILA, 180, 130, T("Cambiar|!Borrar", "Edit|!Delete")); break;
    case A_PRO: for (uint32_t i = 0; i < N_PRO - 1u; i++) { if (i) *p++ = '|'; if (i == act.pro) *p++ = '*'; p = P_s(p, i ? PRO[i].n : T("NINGUNO", "NONE")); } Me_Abre(ME_PRO, 20, 0, ro); break;
    case A_REF: strcpy(valor, act.ref); Te_Abre(TE_REF, T("MI REFERENCIA. VARIAS: ES-0123,ES-0456", "MY REFERENCE. SEVERAL: ES-0123,ES-0456"), valor, 35); break;
    case A_YO: strcpy(valor, act.yo[0] ? act.yo : mi_call); Te_Abre(TE_YO, T("MI INDICATIVO AQUI: EA1AAA/P", "MY CALLSIGN HERE: EA1AAA/P"), valor, 11); break;
    case A_LOC: strcpy(valor, act.loc[0] ? act.loc : mi_grid); Te_Abre(TE_LOC, T("MI LOCATOR AQUI: 4 O 6 LETRAS", "MY GRID HERE: 4 OR 6 CHARACTERS"), valor, 6); break;
    case A_OTROS: act.otros = !act.otros; salva(); carga = 1; break;
    case A_DEJA: Di_Abre(DI_OTRA, T("OTRA ACTIVACIÓN", "NEW ACTIVATION"), T("Se quita la referencia y el contador empieza de cero. Los contactos siguen en LINCELOG.ADI. Saca antes el archivo ADIF.", "The reference is removed and the counter starts from zero. The contacts stay in LINCELOG.ADI. Make the ADIF file first."), T("VOLVER", "BACK"), T("EMPEZAR", "START"), 0, 0); break;
    case A_EXPORTA:
        if (!n_qs || carga) { To_Pon(T("NO HAY CONTACTOS", "NO CONTACTS")); break; }
        if (act.pro && !act.ref[0]) { To_Pon(T("PON TU REFERENCIA", "SET YOUR REFERENCE")); break; }
        To_Pon(exporta() ? T("HECHO. CARPETA IC-7300\\LOG DE LA SD", "DONE. FOLDER IC-7300\\LOG ON THE SD") : T("LA SD NO GUARDA", "SD CARD NOT SAVING"));
        break;
    case A_AYUDA: Ma_Ayuda(99); break;
    case A_IDIOMA: idioma = !idioma; Dat_Guarda(); break;
    case A_CIERRA: Mr_Cierra(); break;
    default: return;
    }
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0;
    static uint32_t en_lista;
    if (ev == EV_BAJA) { a0 = Z_busca(x, y, &g0); en_lista = pag == P_LOG && y >= 138 && y < 234; if (en_lista) Li_Toque(&li, y, ev); return; }
    if (en_lista && Li_Toque(&li, y, ev)) { a0 = 0; return; }
    if (ev == EV_SUBE && a0) { int g; const int a = Z_busca(x, y, &g); if (a == a0 && g == g0) accion(a, g); a0 = 0; }
}
int App_Quiere(uint32_t k) { return k == IC_KEY_MULTI || k == IC_KEY_MENU; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_MULTI) { pag = P_LOG; abre_linea(); return 1; }
    if (k == IC_KEY_MENU) { pag = pag == P_LOG ? P_ACT : P_LOG; mr_cambio = 1; return 1; }
    if (k == IC_KEY_EXIT && pag != P_LOG) { accion(A_ATRAS, 0); return 1; }
    if (k == IC_KEY_EXIT && ed >= 0) { limpia(); return 1; }
    return 0;
}
int App_Letra(int k)                                     /* con un teclado USB: escribir abre la linea; con ella cerrada, ENTER apunta el contacto */
{
    if (!k) return 1;
    if (k == IC_BUS_ENTER) { if (pag == P_LOG && fo.call[0]) accion(A_APUNTA, 0); }
    else if (k > ' ' && k < 127) { pag = P_LOG; abre_linea(); }
    return 1;
}
void App_Mando(int c, int d) { (void)c; (void)d; }
const char *App_Pista(int id, const char *t, uint32_t *c)      /* al escribir: si esta repetido, si ya se ha hablado y de donde es */
{
    static char u[80], r[64];
    if (id != TE_LINEA) return 0;
    if (strcmp(u, t)) {
        static Adi a;
        static Pa_Quien q;
        int h;
        strcpy(u, t);
        memset(&a, 0, sizeof a);
        r[0] = 0;
        if (Li_Rapida(t, &a, &h) && Dat_Indicativo(a.call)) {
            const int y = ya(a.call, a.ref, fo.hz, fo.modo);
            char *p = r;
            if (y) p = P_s(p, T("!REPETIDO", "!DUPE"));
            else if (hablado(a.call)) p = P_s(p, T("YA HABLADO", "WORKED"));
            if (!y && Pa_Busca(a.call, &q)) { if (p != r) p = P_s(p, " - "); P_s(p, q.nombre); }
            Pa_Cierra();
        }
    }
    *c = r[0] == '!' ? CRO : CC;
    return r[0] ? r + (r[0] == '!') : 0;
}
void App_Texto(int id, int ok)
{
    int h;
    if (!ok) return;
    if (id == TE_LINEA) {
        if (!linea[0]) return;
        Adi a = fo;
        if (!Li_Rapida(linea, &a, &h)) { To_Pon(T("FALTA EL INDICATIVO", "CALLSIGN MISSING")); return; }
        fo = a;
        if (h) h_fija = 1;
        mira();
        return;
    }
    if (id == TE_USU || id == TE_CLA) { const int g = campo_n & 1; if (id == TE_USU) { if (strcmp(rl.usu[g], valor)) rl.hasta[0] = g ? 0 : rl.hasta[0]; strcpy(rl.usu[g], valor); } else { strcpy(rl.cla[g], valor); memset(valor, 0, 32); } r_ses[0] = r_call[0] = 0; rl_salva(); mr_cambio = 1; return; }
    if (id != TE_CAMPO || campo_n != F_NOTA) Li_Mayus(valor);
    if (id == TE_REF) {
        char *d = act.ref;
        for (const char *s = valor; *s; s++) if (*s != ' ') *d++ = *s;
        *d = 0;
        char uno[36];
        strcpy(uno, act.ref);
        d = strchr(uno, ',');
        if (d) *d = 0;
        const uint32_t p = Li_Programa(uno);
        if (p && p != act.pro) act.pro = (uint8_t)p;
        else if (!p && act.ref[0]) To_Pon(T("ESA REFERENCIA NO TIENE LA FORMA DE SIEMPRE", "THAT REFERENCE HAS AN UNUSUAL FORM"));
        salva(); carga = 1;
    } else if (id == TE_YO) {
        if (valor[0] && !Dat_Indicativo(valor)) { To_Pon(T("ESE INDICATIVO NO VALE", "THAT CALLSIGN IS NOT VALID")); return; }
        strcpy(act.yo, strcmp(valor, mi_call) ? valor : "");
        if (!mi_call[0] && valor[0] && !strchr(valor, '/')) { strcpy(mi_call, valor); act.yo[0] = 0; Dat_Guarda(); }
        salva();
    } else if (id == TE_LOC) {
        Geo p;
        if (valor[0] && !geo_loc(valor, &p)) { To_Pon(T("ESE LOCATOR NO VALE", "THAT GRID IS NOT VALID")); return; }
        strcpy(act.loc, valor);
        salva();
    } else if (id == TE_CAMPO) {
        uint32_t m; const char *t;
        char *const v = donde(campo_n, &m, &t);
        Geo p;
        if (campo_n == F_HORA) {
            if (!valor[0]) { h_fija = 0; return; }
            if (strlen(valor) != 4u || valor[0] > '2' || valor[2] > '5' || (valor[0] == '2' && valor[1] > '3')) { To_Pon(T("ESCRIBE CUATRO CIFRAS: 1032", "TYPE FOUR DIGITS: 1032")); return; }
            strcpy(fo.hora, valor); strcat(fo.hora, "00"); h_fija = 1;
        } else if (campo_n == F_FREC) {
            uint32_t e = 0, d = 0, k = 100000u;
            const char *q = valor;
            for (; *q >= '0' && *q <= '9'; q++) e = e * 10u + (uint32_t)(*q - '0');
            if (*q == '.' || *q == ',') for (q++; *q >= '0' && *q <= '9'; q++, k /= 10u) d += (uint32_t)(*q - '0') * k;
            if (!valor[0]) f_fija = 0; else if (e > 0u && e < 500u) { fo.hz = e * 1000000u + d; f_fija = 1; } else To_Pon(T("EN MHz: 14.245", "IN MHz: 14.245"));
        } else {
            if (campo_n == F_CALL && !Dat_Indicativo(valor)) { To_Pon(T("ESE INDICATIVO NO VALE", "THAT CALLSIGN IS NOT VALID")); return; }
            if (campo_n == F_LOC && valor[0] && !geo_loc(valor, &p)) { To_Pon(T("ESE LOCATOR NO VALE", "THAT GRID IS NOT VALID")); return; }
            strcpy(v, valor);
            if (campo_n == F_REF) strcpy(fo.sig, PRO[Li_Programa(valor)].n);
        }
        mira();
    }
}
void App_Dialogo(int id, int b)
{
    if (id == DI_BORRA && b == 1 && marca >= 0) {
        const Qs *const q = &qs[marca];
        const int ok = Adi_Cambia(RUTA[q->arch], TMP[q->arch], q->a.ini, q->a.fin, 0);
        ic_log_u32("logbook.borrado", (uint32_t)ok);
        To_Pon(ok ? T("BORRADO", "DELETED") : T("LA SD NO GUARDA", "SD CARD NOT SAVING"));
        limpia();
        carga = 1;
    }
    if (id == DI_SUBE && b > 0) { r_todos = b == 1; r_i = r_bien = r_mal = 0; r_paso = 3; mr_cambio = 1; }
    if (id == DI_OTRA && b == 1) { act.pro = 0; act.ref[0] = act.loc[0] = 0; hora(); strcpy(act.fecha, hoy); salva(); limpia(); carga = 1; }
    marca = -1;
}
void App_Menu(int id, int i)
{
    if (i < 0) { marca = -1; return; }
    if (id == ME_MODO) {
        const char *const a = rst_de(modo_ahora());
        const int d1 = !strcmp(fo.rst_s, a), d2 = !strcmp(fo.rst_r, a);   /* los de costumbre: cambian con el modo */
        mo = (uint32_t)i;
        if (mo >= 6u) { act.dig = (uint8_t)mo; salva(); }
        if (d1) strcpy(fo.rst_s, rst_de(modo_ahora()));
        if (d2) strcpy(fo.rst_r, rst_de(modo_ahora()));
        mira();
    } else if (id == ME_PRO) {
        if ((uint8_t)i != act.pro) { act.pro = (uint8_t)i; act.ref[0] = 0; hora(); strcpy(act.fecha, hoy); salva(); carga = 1; }
        if (i) accion(A_REF, 0);
    } else if (id == ME_FILA && marca >= 0) {
        if (i == 0) { fo = qs[marca].a; ed = marca; h_fija = f_fija = 1; mo = 0; marca = -1; mira(); }
        else {
            static char t[64];
            P_s(P_s(t, T("BORRAR ", "DELETE ")), qs[marca].a.call);
            Di_Abre(DI_BORRA, t, T("El contacto se quita del archivo de la SD. No se puede recuperar.", "The contact is removed from the file on the SD card. It cannot be recovered."), T("VOLVER", "BACK"), T("BORRAR", "DELETE"), 0, 1);
        }
    }
}

/* ---- */
int App_Empieza(void)
{
    qs = ic_alloc(N_QS * sizeof *qs); orden = ic_alloc(N_QS * 2u); pas = ic_alloc(N_PAS * sizeof *pas);
    return qs && orden && pas;
}
void App_Abre(void)
{
    int ok = 0;
    const int f = ic_file_open(SET, 0);
    if (f >= 0) { ok = ic_file_read(f, &act, sizeof act) == (int)sizeof act && act.ver == 1u && act.pro < N_PRO && act.dig < N_MO; ic_file_close(f); }
    if (!ok) { memset(&act, 0, sizeof act); act.ver = 1; act.otros = 1; act.dig = 6; }
    for (int i = 0; i < 2; i++) {                        /* si se apago a mitad de cambiar uno: el bueno es el de al lado */
        const int a = ic_file_open(RUTA[i], 0);
        if (a >= 0) ic_file_close(a); else (void)ic_file_rename(TMP[i], RUTA[i]);
    }
    hora();
    if (strcmp(act.fecha, hoy)) { strcpy(act.fecha, hoy); salva(); }
    pag = P_LOG; li.pos = li.vel = 0; rl_lee(); Red_Empieza();
    limpia();
    carga = 1;
}
void App_Cierra(void) { Adi_Cierra(); Pa_Cierra(); carga = 0; r_paso = 0; Red_Fuera(); }
void App_Para(void) {}
void App_Tick(uint32_t ms, int abierta) { if (abierta) Dl_Tick(ms); }
void App_Paso(void)
{
    static uint32_t min = 99, uhz, umo, uda, uc = 1;
    Li_Paso(&li);
    if (carga) carga_paso();
    r_vuelta();
    if (uc && !carga) { van = cuenta(); if (fo.call[0]) mira(); mr_cambio = 1; }
    uc = carga;
    hora();
    if (utc.min != min) {
        min = utc.min; mr_cambio = 1;
        if (strcmp(act.fecha, hoy) && !carga) { strcpy(act.fecha, hoy); salva(); carga = 1; if (act.pro) To_Pon(T("DÍA NUEVO EN UTC: SE CUENTA DE CERO", "NEW UTC DAY: COUNTING FROM ZERO")); }
    }
    if (dl_hz != uhz || (uint32_t)dl_modo != umo || (uint32_t)dl_data != uda) {
        const char *const a = rst_de(modo_ahora());
        static const char *prev = "59";
        uhz = dl_hz; umo = (uint32_t)dl_modo; uda = (uint32_t)dl_data;
        if (ed < 0) {                                    /* al cambiar de modo, el informe de costumbre tambien */
            if (strcmp(a, prev)) { if (!strcmp(fo.rst_s, prev)) strcpy(fo.rst_s, a); if (!strcmp(fo.rst_r, prev)) strcpy(fo.rst_r, a); }
            prev = a;
            pone_modo();
            if (fo.call[0] && !Mr_Encima()) { rep = ya(fo.call, fo.ref, fo.hz, fo.modo) ? 1 : hablado(fo.call) ? 2 : 0; }
        }
        mr_cambio = 1;
    }
}
