/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: APRS a 300 baudios en HF y a 1200 en FM. Lo de los mensajes, las posiciones y las tramas es de JJ1BBY (MIT) */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/red.h"
#include "../../comun/oir.h"
#include "../../comun/geo.h"
#include "../../comun/dial.h"
#include "../../comun/medtx.h"
#include "../../comun/voz.h"
#include "aprs_ax25.h"
#include "aprs_parse.h"
#include "aprs_msg.h"
#include "aprs_tx.h"
#include "modem.h"
#include "ayuda_txt.h"
const char App_marca[] = "aprs.listo";
static const char SET[] = "C:\\IC-705\\APRS.SET", LOG[] = "C:\\IC-705\\LOG\\APRS.TXT";
enum { A_TAB = 1, A_FREC, A_TX, A_MENU, A_LISTA, A_ESCRIBE, A_YA };
enum { M_FREC = 1, M_MENU, M_BAL, M_SIM, M_SSID, M_RUTA, TE_LOC, TE_COM, TE_A, TE_TXT, D_EST, D_MSG, D_TX };
static struct { uint32_t ver, num; uint8_t baud3, ssid, sim, cada, ruta, ack, x[2]; char loc[8], com[44]; } cfg;      /* baud3: 1 a 300 */
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }
static const uint8_t CADA[6] = { 0, 10, 15, 20, 30, 60 };
static const char *const RUTA[4] = { "", "WIDE1-1", "WIDE1-1,WIDE2-1", "WIDE2-2" };
typedef struct { char t, c; const char *es, *en; } Sim;
static const Sim SI[] = { { '/', '-', "Casa", "House" }, { '/', '>', "Coche", "Car" }, { '/', '[', "A pie", "On foot" }, { '/', 'v', "Furgoneta", "Van" }, { '/', 'k', "Camión", "Truck" }, { '/', 'Y', "Velero", "Yacht" }, { '/', ';', "Portable", "Portable" }, { '/', 'b', "Bici", "Bike" } };
#define N_SI 8u
static const char *simbolo(char t, char c)
{
    static const Sim O[] = { { '/', '#', "Digi", "Digi" }, { '/', '_', "Meteo", "Weather" }, { '/', '&', "Pasarela", "Gateway" }, { '/', 'r', "Repetidor", "Repeater" }, { '/', 'O', "Globo", "Balloon" }, { '/', '<', "Moto", "Motorcycle" }, { '/', 's', "Barco", "Ship" }, { '/', 'j', "Jeep", "Jeep" }, { '/', 'R', "Caravana", "RV" }, { '/', '\'', "Avión", "Aircraft" }, { '/', '^', "Avión", "Aircraft" }, { '/', 'y', "Casa", "House" }, { '/', 'l', "PC", "Laptop" }, { '/', 'n', "Nodo", "Node" } };
    for (uint32_t i = 0; i < N_SI; i++) if (c == SI[i].c && t == '/') return idioma ? SI[i].en : SI[i].es;
    for (uint32_t i = 0; i < sizeof O / sizeof *O; i++) if (c == O[i].c && (t == '/' || c == '#' || c == '_' || c == '&')) return idioma ? O[i].en : O[i].es;
    return "";
}

/* ---- el audio ---- */
#define NR 16384u
static int16_t ring[NR];
static volatile uint32_t rw; static uint32_t rr;
void App_Audio(const int16_t *x) { int16_t y[6]; uint32_t w = rw; Oir_8k(x, y); for (uint32_t i = 0; i < 6u; i++) ring[w++ % NR] = y[i]; rw = w; }

/* ---- lo oido ---- */
#define N_ES 60u
typedef struct { char call[10], t, c, txt[70]; uint8_t pos, directo; int16_t curso, kmh; int32_t alt; Geo p; uint32_t s, n; } Est;
static Est *es;                                          /* la ultima oida, delante */
static uint32_t n_es, tramas;
static struct aprs_msg ms_;
static int yo_hay; static Geo yo;
static uint32_t seg(void) { return ahora / 1000u + 100u; }
static uint8_t hh, mm; static uint32_t mes_dia;
static char mio[10];
static char lin[640]; static uint32_t n_lin;             /* para el archivo */
static uint32_t eco_t;                                   /* un digi ha repetido lo nuestro */
static void pon_mio(void) { char *p = P_s(mio, mi_call); if (cfg.ssid) { *p++ = '-'; P_n(p, cfg.ssid); } }
static void oida(const char *de, const char *dest6, const uint8_t *info, uint32_t n_info, int dire)      /* dire: 0 por repetidor, 1 directa, 2 por Internet */
{
    static struct aprs_info in;
    aprs_parse(dest6, info, n_info, &in);
    Est e;
    uint32_t i = 0;
    memset(&e, 0, sizeof e);
    while (i < n_es && strcmp(es[i].call, de)) i++;
    if (i < n_es) e = es[i];
    else { if (n_es < N_ES) n_es++; i = n_es - 1u; strcpy(e.call, de); e.curso = e.kmh = -1; e.alt = APRS_NO_ALT; }
    for (; i; i--) es[i] = es[i - 1u];
    e.s = seg(); e.n++;
    if (dire != 2 || e.n == 1u) e.directo = (uint8_t)dire;       /* lo oido por radio manda */
    if (in.has_pos && in.kind != APRS_K_OBJECT && in.kind != APRS_K_ITEM) { e.pos = 1; e.p.la = (float)in.lat_e7 / 1e7f; e.p.lo = (float)in.lon_e7 / 1e7f; e.t = in.sym_table; e.c = in.sym_code; if (in.course != APRS_UNKNOWN) { e.curso = in.course; e.kmh = (int16_t)(in.speed_kn * 1852 / 1000); } if (in.alt_m != APRS_NO_ALT) e.alt = in.alt_m; }
    if (in.text_len) { uint32_t k = 0; for (; k < in.text_len && k < sizeof e.txt - 1u; k++) { const uint8_t c = info[in.text_at + k]; e.txt[k] = (char)(c < 32u || c > 126u ? ' ' : c); } e.txt[k] = 0; for (char *q = e.txt; *q; q++) if (q[0] == '/' && q[1] == 'A' && q[2] == '=' && strlen(q) >= 9u) { memmove(q, q + 9, strlen(q + 9) + 1u); break; } }
    if (in.has_wx) { char *q = e.txt; if (in.wx_temp != APRS_UNKNOWN) { int c = (in.wx_temp - 32) * 5 / 9; if (c < 0) { *q++ = '-'; c = -c; } q = P_s(P_n(q, (uint32_t)c), " C  "); } if (in.wx_wind != APRS_UNKNOWN) q = P_s(P_n(q, (uint32_t)in.wx_wind * 1609u / 1000u), " km/h  "); if (in.wx_hum != APRS_UNKNOWN) q = P_s(P_n(q, (uint32_t)in.wx_hum), "%  "); if (in.wx_press > 0) q = P_s(P_n(q, (uint32_t)in.wx_press / 10u), " hPa"); }
    es[0] = e;
    if (in.kind == APRS_K_MESSAGE && dire != 2) {
        const int r = aprs_msg_heard(&ms_, de, in.name, (const char *)info + in.text_at, in.text_len, in.msg_id, in.msg_ack, seg(), hh, mm);
        if (r == MSG_H_NEW) { static char av[40]; P_s(P_s(av, T("MENSAJE DE ", "MESSAGE FROM ")), de); To_Pon(av); }
        ic_log_u32("aprs.mensaje", (uint32_t)r);
    }
}
static void trama(const uint8_t *b, uint32_t n, int corr)
{
    static struct aprs_ax25 x;
    char de[10];
    (void)corr;
    if (aprs_ax25_parse(b, n, &x)) return;
    tramas++; mr_cambio = 1;
    ic_log_u32("aprs.trama", tramas);
    char *p = P_n2(lin, hh); *p++ = ':'; p = P_n2(p, mm); *p++ = ' ';
    n_lin = (uint32_t)(p - lin) + aprs_tnc2(&x, p, 600);
    { char bus[116]; strncpy(bus, p, 115); bus[115] = 0; for (char *q = bus; *q; q++) if (*q == '\r' || *q == '\n') *q = 0; ic_bus_say(bus); }
    aprs_call_text(&x.a[1], de);
    if (!strcmp(de, mio)) { eco_t = ahora | 1u; return; }
    int dire = 1;
    for (uint32_t k = 2; k < x.naddr; k++) if (x.a[k].h) dire = 0;
    oida(de, x.dest6, x.info, x.info_len, dire);
}
/* ---- por Internet: las de alrededor, de la red APRS-IS. Solo se lee ---- */
static char is_l[400]; static uint32_t is_n, is_ms, is_dicho;
static void is_linea(char *l)                            /* EA4RCR-10>APE32L,TCPIP*,qAC,APRSTH:!4019.51NL... */
{
    char de[10], d6[7]; uint32_t i = 0, j = 0;
    if (*l == '#') { if (!is_dicho) is_dicho = 1; return; }
    while (l[i] && l[i] != '>') i++;
    if (!l[i] || i > 9u || i < 3u) return;
    memcpy(de, l, i); de[i] = 0; i++;
    while (j < 6u) d6[j++] = l[i] && l[i] != ',' && l[i] != ':' && l[i] != '-' ? l[i++] : ' ';
    d6[6] = 0;
    while (l[i] && l[i] != ':') i++;
    if (!l[i] || !l[i + 1u] || !strcmp(de, mio)) return;
    oida(de, d6, (const uint8_t *)l + i + 1u, (uint32_t)strlen(l + i + 1u), 2);
    mr_cambio = 1; ic_log("aprs.internet");
}
static void is_llega(int s, const uint8_t *d, uint32_t n) { (void)s; for (uint32_t k = 0; k < n; k++) { const char c = (char)d[k]; if (c == '\n' || is_n >= sizeof is_l - 1u) { is_l[is_n] = 0; is_n = 0; is_linea(is_l); } else if (c != '\r') is_l[is_n++] = c; } }
static char *grado(char *p, float v) { if (v < 0.f) { *p++ = '-'; v = -v; } const uint32_t c = (uint32_t)(v * 100.f + .5f); p = P_n(p, c / 100u); *p++ = '.'; return P_n2(p, c % 100u); }
static void is_paso(void)
{
    Red_Paso();
    const int e = Red_Estado(0), si = cfg.x[0] && yo_hay && red_hay == RED_BIEN;
    if (!si) { if (e) Red_Cierra(0); return; }
    if (e == RT_NADA && (!is_ms || (int32_t)(ahora - is_ms) > 30000)) { is_ms = ahora | 1u; is_n = is_dicho = 0; red_llega = is_llega; Red_Abre(0, "rotate.aprs2.net", 14580); }
    if (e == RT_MAL && (int32_t)(ahora - is_ms) > 5000) Red_Cierra(0);
    if (e == RT_BIEN && is_dicho == 1u) {                /* clave -1: la red solo deja leer */
        char b[96], *p = P_s(P_s(b, "user "), mi_call[0] ? mi_call : "N0CALL");
        p = grado(P_s(p, " pass -1 vers LINCE-7300 0.9 filter r/"), yo.la); *p++ = '/'; p = grado(p, yo.lo); P_s(p, "/100\r\n");
        if (Red_Manda(0, b)) { is_dicho = 2; To_Pon(T("APRS POR INTERNET: CONECTADO", "APRS OVER INTERNET: CONNECTED")); }
    }
}

/* ---- transmitir ---- */
static int tx_si;                                        /* 1: la app puede transmitir. Se apaga al abrir */
static struct aprs_mod mod;
static volatile uint32_t tx_quiere, tx_era;
static uint32_t tx_que, tx_tok, tx_muestras, tx_t, bal_t, bal_ya, azar = 12345, cal_t;      /* tx_que: 1 baliza, 2 mensaje o acuse */
static int16_t fuente(int *fin) { int16_t s = 0; if (!aprs_mod_samples(&mod, &s, 1)) *fin = 1; return s; }
static int prepara(const char *info, uint32_t n)
{
    static uint8_t f[APRS_TX_MAX];
    struct aprs_tx_station s = { mio, RUTA[cfg.ruta], SI[cfg.sim].t, SI[cfg.sim].c, 0, cfg.com };
    const uint32_t k = aprs_tx_frame(&s, info, n, f, sizeof f);
    if (!k) return 0;
    aprs_mod_start(&mod, f, k, 400, 22000, 0, cfg.baud3 ? 300u : 1200u);
    tx_muestras = aprs_mod_length(&mod);
    return 1;
}
static void tx_paso(void)
{
    char b[128];
    if (tx_era && voz_estado != VOZ_EMITE) {
        tx_era = 0; cal_t = ahora; mr_cambio = 1;
        const char *const t = Voz_Texto();
        ic_log_u32("aprs.tx", tx_que);
        if (t[0]) { To_Pon(t); tx_si = 0; }              /* algo va mal: no insistir solos */
        else { if (tx_que == 1u) { bal_t = ahora; bal_ya = 0; } else aprs_msg_sent(&ms_, tx_tok, seg()); }
        tx_que = 0;
        return;
    }
    if (tx_quiere && ((voz_fin == 1000 && voz_estado == VOZ_NADA) || ahora - tx_t > 20000u)) { tx_quiere = 0; tx_que = 0; tx_si = 0; To_Pon(T("LA RADIO NO TRANSMITE", "THE RADIO DOES NOT TRANSMIT")); return; }
    if (!tx_si || tx_que || voz_estado == VOZ_EMITE || mt_tx || Mr_Encima()) return;
    if (Pk_Ocupado()) { azar = azar * 1103515245u + 12345u; cal_t = ahora - 1500u + (azar >> 16) % 2000u; return; }      /* no pisar a nadie: esperar un rato al azar */
    if ((int32_t)(ahora - cal_t) < 2000) return;
    uint32_t n = 0;
    if (bal_ya || (cfg.cada && ahora - bal_t >= CADA[cfg.cada] * 60000u)) {
        const struct aprs_tx_station s = { mio, RUTA[cfg.ruta], SI[cfg.sim].t, SI[cfg.sim].c, 0, cfg.com };
        if (yo_hay) n = aprs_tx_position_text((int32_t)(yo.la * 1e7f), (int32_t)(yo.lo * 1e7f), &s, b, sizeof b);
        if (!n) { bal_ya = 0; bal_t = ahora; To_Pon(T("FALTA TU LOCATOR", "YOUR GRID IS MISSING")); return; }
        tx_que = 1;
    } else { if (!cfg.ack) aprs_msg_drop_acks(&ms_); n = aprs_msg_next(&ms_, seg(), b, &tx_tok); if (!n) return; tx_que = 2; }
    if (!prepara(b, n)) { tx_que = 0; tx_si = 0; To_Pon(T("REVISA TU INDICATIVO", "CHECK YOUR CALLSIGN")); return; }
    tx_t = ahora; Voz_Pide(12); tx_quiere = 1; mr_cambio = 1;
}

/* ---- la radio ---- */
static const struct { uint32_t hz; uint8_t modo, b3; const char *n; } FR[] = { { 10147600, 1, 1, "10.1476 USB  300" }, { 14103000, 1, 1, "14.103 USB  300" }, { 29250000, 5, 0, "29.250 FM  1200" }, { 50620000, 5, 0, "50.620 FM  1200" } };
static volatile int pon_f = -1;
void App_Tick(uint32_t t, int abierta)
{
    Dl_Tick(t); Mt_Tick(t); Voz_Tick();
    if (!abierta) return;
    if (pon_f >= 0) { ic_radio_mode(FR[pon_f].modo, 0); if (!ic_radio_tune(FR[pon_f].hz)) pon_f = -1; else { static uint32_t v; if (++v > 100u) { v = 0; pon_f = -1; } } }
    if (tx_quiere && voz_estado == VOZ_LISTA) { tx_quiere = 0; Voz_Empieza(fuente, tx_muestras / 8000u + 2u); tx_era = 1; }
}
static void empieza(void) { rr = rw; Pk_Empieza(cfg.baud3 ? 300u : 1200u, trama); mr_cambio = 1; }

/* ---- pintar ---- */
static uint32_t tab;
static Lista li = { .alto = 208 };
static char *edad(char *p, uint32_t s) { s = seg() - s; if (s < 60u) return P_s(P_n(p, s), " s"); if (s < 3600u) return P_s(P_n(p, s / 60u), " min"); return P_s(P_n(p, s / 3600u), " h"); }
static const char *est_msg(const struct aprs_msg_item *m, uint32_t *c)
{
    *c = CG;
    switch (m->state) {
    case MSG_IN: *c = CC; return T("RECIBIDO", "RECEIVED");
    case MSG_QUEUED: *c = CAM; return T("EN ESPERA", "WAITING");
    case MSG_SENT: *c = CAM; return T("ENVIADO", "SENT");
    case MSG_ACKED: *c = CV; return T("ENTREGADO", "DELIVERED");
    case MSG_REJECTED: *c = CRO; return T("RECHAZADO", "REJECTED");
    case MSG_GAVE_UP: *c = CRO; return T("SIN ACUSE", "NO ACK");
    default: return T("ANULADO", "CANCELLED");
    }
}
void App_Pinta(void)
{
    char b[96], *p;
    L_caja(0, 0, LW, LH, CF);
    if (!tab) {
        li.total = (int)n_es * 26;
        for (uint32_t i = 0; i < n_es; i++) {
            const Est *const e = &es[i];
            const int y = 28 + (int)i * 26 - li.pos / 16;
            int km, az;
            if (y < 3 || y > 236) continue;
            if (i & 1u) L_caja(0, y, 474, 26, CP);
            L_txt(6, y + 5, e->call, 1, e->directo == 2u ? 0x9CB8FFu : e->directo ? CV : CT);
            L_txt(104, y + 7, e->pos ? simbolo(e->t, e->c) : "", 0, CC);
            if (e->pos && yo_hay) { geo_ruta(yo, e->p, &km, &az); P_s(P_n(b, (uint32_t)km), " km"); L_dcha(222, y + 7, b, 0, CT); P_n(b, (uint32_t)az); L_dcha(254, y + 7, b, 0, CAM); }
            edad(b, e->s); L_dcha(306, y + 7, b, 0, CG);
            U_corta(b, e->txt, 156, 0); L_txt(314, y + 7, b, 0, CG);
        }
        if (!n_es) { L_centro(0, LW, 90, T("Escuchando...", "Listening..."), 1, CT); L_centro(0, LW, 116, T("Aquí salen las estaciones que se oyen: indicativo,", "The stations heard show here: callsign,"), 0, CG); L_centro(0, LW, 132, T("qué es, distancia, rumbo y su texto.", "what it is, distance, bearing and text."), 0, CG); }
        Li_Barra(&li, 476, 28, 208);
        Z_pon(0, 28, LW, 208, A_LISTA, 0);
    } else {
        for (uint32_t i = 0; i < ms_.n && i < 6u; i++) {
            const struct aprs_msg_item *const m = &ms_.item[ms_.n - 1u - i];
            const int y = 28 + 28 * (int)i;
            uint32_t c;
            if (i & 1u) L_caja(0, y, LW, 28, CP);
            const char *const t = est_msg(m, &c);
            p = P_n2(b, m->hh); *p++ = ':'; P_n2(p, m->mm); L_txt(6, y + 8, b, 0, CG);
            L_txt(46, y + 8, m->state == MSG_IN ? T("DE", "FM") : T("A", "TO"), 0, CG); L_txt(69, y + 6, m->peer, 1, m->unread ? CV : CT);
            U_corta(b, m->text, 226, 0); L_txt(164, y + 8, b, 0, CT); L_dcha(474, y + 8, t, 0, c);
        }
        if (!ms_.n) L_centro(0, LW, 90, T("No hay mensajes", "No messages"), 1, CG);
        Z_pon(0, 28, LW, 168, A_LISTA, 1);
        U_fuerte(2, 202, 234, 32, T("ESCRIBIR MENSAJE", "WRITE A MESSAGE"), CC, A_ESCRIBE, 0);
        U_boton(240, 202, 238, 32, T("BALIZA AHORA", "BEACON NOW"), CT, A_YA, 0);
    }
    L_caja(0, 0, LW, 28, CF); L_caja(0, 236, LW, 36, CF);
    if (voz_estado == VOZ_EMITE) { L_redonda(2, 194, 476, 40, CP2, CP, CRO); Mt_Pinta(12, 201, 456); }
    const uint32_t hz = dl_hz;
    p = P_n(b, hz / 1000000u); *p++ = '.'; for (uint32_t d = 100000u; d >= 100u; d /= 10u) p = P_n(p, hz / d % 10u); *p++ = ' '; p = P_s(p, Dl_Nombre()); P_s(p, cfg.baud3 ? "  300 bd" : "  1200 bd");
    L_txt(6, 6, b, 1, CC);
    if (voz_estado == VOZ_EMITE) { L_redonda(250, 3, 40, 20, CRO, CRO, CRO); L_centro(250, 40, 6, "TX", 1, CT); }
    else if (Pk_Ocupado()) { L_redonda(250, 3, 40, 20, CV, CV, CV); L_centro(250, 40, 6, "RX", 1, 0x101010); }
    p = P_s(b, T("Tramas ", "Frames ")); p = P_n(p, tramas); if (eco_t && ahora - eco_t < 30000u) p = P_s(p, T("  ¡Te repiten!", "  You are repeated!")); else if (cfg.cada && tx_si) { const uint32_t e = (ahora - bal_t) / 1000u, q = CADA[cfg.cada] * 60u; p = P_s(p, T("  Baliza en ", "  Beacon in ")); P_s(P_n(p, e >= q ? 0 : (q - e + 59u) / 60u), " min"); }
    L_dcha(474, 8, b, 0, CG);
    const char *const N[2] = { T("OÍDAS", "HEARD"), T("MENSAJES", "MESSAGES") };
    for (int i = 0; i < 2; i++) { const int x = i ? 90 : 2, w = i ? 122 : 84; if (tab == (uint32_t)i) U_fuerte(x, 240, w, 30, N[i], CAZ, A_TAB, i); else U_boton(x, 240, w, 30, N[i], i && ms_.unread ? CV : CT, A_TAB, i); }
    U_boton(216, 240, 92, 30, T("FRECUENC.", "FREQ."), CC, A_FREC, 0);
    if (tx_si) U_fuerte(312, 240, 80, 30, T("TX SÍ", "TX ON"), CRO, A_TX, 0); else U_boton(312, 240, 80, 30, T("TX NO", "TX OFF"), CG, A_TX, 0);
    U_boton(396, 240, 82, 30, "MENU", CT, A_MENU, 0);
}

/* ---- lo que se toca ---- */
static char texto[70], para[10], di[260];
static int cual;
static void pon_yo(void) { yo_hay = geo_loc(cfg.loc[0] ? cfg.loc : mi_grid, &yo); }
static int puede(void) { if (!mi_call[0]) { To_Pon(T("PON TU INDICATIVO EN LA APP FT8", "SET YOUR CALLSIGN IN THE FT8 APP")); return 0; } return 1; }
static void enciende(void) { tx_si = 1; cal_t = ahora; mr_cambio = 1; }
static void accion(int a, int g, int y)
{
    static char m[300];
    char *p = m;
    switch (a) {
    case A_TAB: tab = (uint32_t)g; if (g) for (uint32_t i = 0; i < ms_.n; i++) aprs_msg_read(&ms_, i); break;
    case A_FREC: for (uint32_t i = 0; i < 4u; i++) p = P_s(P_s(p, FR[i].n), "|"); P_s(P_s(p, T("Aquí mismo, a 300|", "Here, at 300|")), T("Aquí mismo, a 1200|", "Here, at 1200|")); p += strlen(p); if (mi_sola) *p++ = '*'; P_s(p, T("Al abrir, ir sola", "Tune when it opens")); Me_Abre(M_FREC, 200, 20, m); break;
    case A_TX: if (tx_si) { tx_si = 0; Voz_Para(); break; } if (puede()) Di_Abre(D_TX, T("DEJAR QUE TRANSMITA", "ALLOW TRANSMISSION"), T("La app transmitirá sola: tus mensajes, los acuses de lo que recibas y la baliza, si la pones. Mira que la frecuencia y la potencia sean las tuyas.", "The app will transmit on its own: your messages, the acknowledgements and the beacon, if you set it. Check the frequency and the power."), T("VOLVER", "BACK"), "TX", 0, 1); break;
    case A_ESCRIBE: if (puede()) { para[0] = 0; Te_Abre(TE_A, T("PARA (INDICATIVO)", "TO (CALLSIGN)"), para, 9); } break;
    case A_YA: if (!puede()) break; if (!tx_si) { To_Pon(T("PRIMERO TOCA TX NO", "FIRST TOUCH TX OFF")); break; } bal_ya = 1; To_Pon(T("BALIZA EN COLA", "BEACON WAITING")); break;
    case A_LISTA:
        if (g) { const int k = (y - 28) / 28; if (k < 0 || (uint32_t)k >= ms_.n || k > 5) break; cual = (int)ms_.n - 1 - k; const struct aprs_msg_item *const i = &ms_.item[cual]; strcpy(para, i->peer); strcpy(di, i->text); Di_Abre(D_MSG, para, di, T("VOLVER", "BACK"), i->state == MSG_QUEUED || i->state == MSG_SENT ? T("ANULAR", "CANCEL") : T("RESPONDER", "REPLY"), 0, 0); }
        else {
            const int k = (y - 28 + li.pos / 16) / 26;
            if (k < 0 || (uint32_t)k >= n_es) break;
            const Est *const e = &es[k];
            char l[8];
            int km, az;
            strcpy(para, e->call);
            p = P_s(di, e->txt); p = P_s(p, "\n");
            if (e->pos) { geo_a_loc(e->p, l); p = P_s(p, l); if (yo_hay) { geo_ruta(yo, e->p, &km, &az); p = P_s(P_n(P_s(p, "   "), (uint32_t)km), T(" km, rumbo ", " km, bearing ")); p = P_n(p, (uint32_t)az); } p = P_s(p, "\n"); }
            if (e->kmh >= 0 && e->curso >= 0) { p = P_s(P_n(p, (uint32_t)e->kmh), T(" km/h, hacia ", " km/h, course ")); p = P_n(p, (uint32_t)e->curso); p = P_s(p, "   "); }
            if (e->alt != APRS_NO_ALT && e->alt >= 0) p = P_s(P_n(P_s(p, T("Altura ", "Height ")), (uint32_t)e->alt), " m   ");
            p = P_s(P_n(P_s(p, T("Oída ", "Heard ")), e->n), T(" veces, ", " times, ")); P_s(p, e->directo == 2u ? T("por Internet", "from the Internet") : e->directo ? T("directa", "direct") : T("por repetidor", "through a repeater"));
            Di_Abre(D_EST, para, di, T("VOLVER", "BACK"), T("MENSAJE", "MESSAGE"), 0, 0);
        }
        break;
    case A_MENU:
        p = P_s(p, T("Baliza: ", "Beacon: ")); if (cfg.cada) p = P_s(P_n(p, CADA[cfg.cada]), " min"); else p = P_s(p, "NO");
        p = P_s(p, T("|Locator: ", "|Grid: ")); p = P_s(p, cfg.loc[0] ? cfg.loc : mi_grid[0] ? mi_grid : "-");
        p = P_s(p, T("|Número (SSID): ", "|SSID: ")); p = P_n(p, cfg.ssid); p = P_s(p, T("|Símbolo: ", "|Symbol: ")); p = P_s(p, idioma ? SI[cfg.sim].en : SI[cfg.sim].es);
        p = P_s(p, T("|Texto de la baliza|Ruta: ", "|Beacon text|Path: ")); p = P_s(p, cfg.ruta ? RUTA[cfg.ruta] : T("directa", "direct"));
        p = P_s(p, cfg.ack ? T("|Acuse automático: SÍ|", "|Automatic ACK: YES|") : T("|Acuse automático: NO|", "|Automatic ACK: NO|")); p = P_s(p, cfg.x[0] ? T("Ver también Internet: SÍ|", "Internet stations too: YES|") : T("Ver también Internet: NO|", "Internet stations too: NO|")); p = P_s(p, idioma ? "Español" : "English"); P_s(p, T("|Ayuda", "|Help"));
        Me_Abre(M_MENU, 190, 4, m); break;
    default: return;
    }
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0, en_li;
    int g;
    if (ev == EV_BAJA) { a0 = Z_busca(x, y, &g0); if (voz_estado == VOZ_EMITE) { Voz_Para(); tx_si = 0; a0 = 0; } en_li = a0 == A_LISTA && !g0; if (en_li) Li_Toque(&li, y, ev); return; }
    if (en_li && Li_Toque(&li, y, ev)) { a0 = 0; return; }
    if (ev != EV_SUBE) return;
    if (a0 && Z_busca(x, y, &g) == a0 && g == g0) accion(a0, g0, y);
    a0 = 0;
}
int App_Quiere(uint32_t k) { if (voz_estado == VOZ_EMITE && k != IC_KEY_EXIT) { Voz_Para(); tx_si = 0; return 0; } return k == IC_KEY_MENU; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_EXIT && voz_estado == VOZ_EMITE) { Voz_Para(); tx_si = 0; return 1; }
    if (k == IC_KEY_MENU) { accion(A_MENU, 0, 0); return 1; }
    return 0;
}
void App_Mando(int c, int d) { (void)c; (void)d; }
const char *App_Pista(int id, const char *t, uint32_t *c)
{
    static char b[8];
    if (id == TE_TXT) { const uint32_t n = strlen(t); P_s(P_n(b, n > 67u ? 0 : 67u - n), ""); *c = CG; return b; }
    return 0;
}
static void mayus(char *p) { for (; *p; p++) if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32); }
void App_Texto(int id, int ok)
{
    Geo g;
    if (!ok) return;
    if (id == TE_LOC) { mayus(texto); if (texto[0] && !geo_loc(texto, &g)) { To_Pon(T("ESE LOCATOR NO VALE", "THAT GRID IS NOT VALID")); return; } strcpy(cfg.loc, texto); salva(); pon_yo(); }
    if (id == TE_COM) { strcpy(cfg.com, texto); salva(); }
    if (id == TE_A) { mayus(para); if (!aprs_msg_call_ok(para)) { To_Pon(T("ESE INDICATIVO NO VALE", "THAT CALLSIGN IS NOT VALID")); return; } texto[0] = 0; Te_Abre(TE_TXT, T("MENSAJE", "MESSAGE"), texto, 67); }
    if (id == TE_TXT) {
        pon_mio(); strcpy(ms_.my, mio);
        if (aprs_msg_new(&ms_, para, texto, seg(), hh, mm) < 0) { To_Pon(T("ESE TEXTO NO VALE", "THAT TEXT IS NOT VALID")); return; }
        cfg.num = ms_.next_no; salva(); tab = 1;
        if (!tx_si) To_Pon(T("SALDRÁ AL PONER TX SÍ", "IT WILL GO WHEN TX IS ON"));
    }
}
void App_Dialogo(int id, int b)
{
    if (b != 1) return;
    if (id == D_TX) enciende();
    if (id == D_EST || (id == D_MSG && ms_.item[cual].state != MSG_QUEUED && ms_.item[cual].state != MSG_SENT)) { if (puede()) { texto[0] = 0; Te_Abre(TE_TXT, T("MENSAJE", "MESSAGE"), texto, 67); } }
    else if (id == D_MSG) aprs_msg_cancel(&ms_, (uint32_t)cual);
}
void App_Menu(int id, int i)
{
    static char m[200];
    char *p = m;
    if (i < 0) return;
    if (id == M_FREC && i == 6) { mi_sola = !mi_sola; Dat_Guarda(); }
    else if (id == M_FREC) { cfg.baud3 = i < 4 ? FR[i].b3 : i == 4; if (i < 4) pon_f = i; salva(); empieza(); }
    if (id == M_BAL) { cfg.cada = (uint8_t)i; bal_t = ahora; salva(); }
    if (id == M_SIM) { cfg.sim = (uint8_t)i; salva(); }
    if (id == M_SSID) { static const uint8_t SS[8] = { 0, 1, 5, 7, 9, 10, 13, 15 }; cfg.ssid = SS[i]; salva(); pon_mio(); strcpy(ms_.my, mio); }
    if (id == M_RUTA) { cfg.ruta = (uint8_t)i; salva(); }
    if (id == M_MENU) switch (i) {
        case 0: for (int k = 0; k < 6; k++) { if (k) *p++ = '|'; if (cfg.cada == k) *p++ = '*'; if (CADA[k]) p = P_s(P_n(P_s(p, T("Cada ", "Every ")), CADA[k]), " min"); else p = P_s(p, T("Sin baliza", "No beacon")); } Me_Abre(M_BAL, 200, 30, m); break;
        case 1: strcpy(texto, cfg.loc); Te_Abre(TE_LOC, T("LOCATOR: 6 LETRAS", "GRID: 6 CHARACTERS"), texto, 6); break;
        case 2: Me_Abre(M_SSID, 200, 6, T("0: casa|1: digi|5: móvil|7: portátil|9: coche|10: internet|13: meteo|15: otra", "0: home|1: digi|5: phone|7: handheld|9: car|10: internet|13: weather|15: other")); break;
        case 3: for (uint32_t k = 0; k < N_SI; k++) { if (k) *p++ = '|'; if (cfg.sim == k) *p++ = '*'; p = P_s(p, idioma ? SI[k].en : SI[k].es); } Me_Abre(M_SIM, 200, 6, m); break;
        case 4: strcpy(texto, cfg.com); Te_Abre(TE_COM, T("TEXTO DE LA BALIZA", "BEACON TEXT"), texto, 43); break;
        case 5: for (int k = 0; k < 4; k++) { if (k) *p++ = '|'; if (cfg.ruta == k) *p++ = '*'; p = P_s(p, k ? RUTA[k] : T("Directa", "Direct")); } Me_Abre(M_RUTA, 200, 60, m); break;
        case 6: cfg.ack ^= 1u; salva(); break;
        case 7: cfg.x[0] = !cfg.x[0]; is_ms = 0; salva(); if (cfg.x[0]) To_Pon(!yo_hay ? T("PON ANTES EL LOCATOR", "SET THE GRID FIRST") : red_hay != RED_BIEN ? T("SE VERÁN AL HABER INTERNET (LINCE WEB)", "THEY WILL SHOW WITH INTERNET (LINCE WEB)") : T("CONECTANDO...", "CONNECTING...")); break;
        case 8: idioma = !idioma; Dat_Guarda(); break;
        case 9: Ma_Ayuda(99); break;
    }
    mr_cambio = 1;
}
int App_Empieza(void) { es = ic_alloc(N_ES * sizeof *es); return es != 0; }
static void reloj(void) { struct ic_clock c; ic_clock(&c); hh = c.hour < 24u ? c.hour : 0; mm = c.min < 60u ? c.min : 0; mes_dia = c.month * 100u + c.day; }
void App_Abre(void)
{
    int ok = 0;
    const int f = ic_file_open(SET, 0);
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u && cfg.sim < N_SI && cfg.cada < 6u && cfg.ruta < 4u && cfg.ssid < 16u && cfg.baud3 < 2u; ic_file_close(f); }
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; cfg.num = 1; cfg.baud3 = 1; cfg.ruta = 1; cfg.ack = 1; strcpy(cfg.com, "IC-7300 LINCE"); }
    cfg.loc[7] = 0; cfg.com[43] = 0;
    pon_mio(); reloj(); pon_yo();
    aprs_msg_init(&ms_, mio, cfg.num ? cfg.num : 1u);
    tx_si = 0; tx_que = tx_quiere = tx_era = 0; bal_ya = 0; n_es = 0; tramas = 0; n_lin = 0; li.pos = li.vel = 0; tab = 0;
    is_ms = 0; Red_Empieza(); empieza();
    static int ya;                                       /* la primera vez que se abre: a la frecuencia de APRS mas cercana de la misma velocidad */
    if (!ya) {
        const uint32_t d = ic_frequency_hz(); uint32_t m = ~0u; int k = 0;
        for (int i = 0; i < 4; i++) { const uint32_t l = Fr_Lejos(d, FR[i].hz); if (FR[i].b3 == cfg.baud3 && l < m) { m = l; k = i; } }
        ya = 1; if (mi_sola && d && m != ~0u && m > 100u) pon_f = k;
    }
}
void App_Cierra(void) { Red_Fuera(); tx_si = 0; tx_quiere = 0; Voz_Cierra(); }
void App_Para(void) { Voz_Cierra(); }
void App_Paso(void)
{
    static uint32_t u;
    Voz_Hilo();
    if (rw - rr > NR) rr = rw - NR / 2u;
    for (uint32_t k = 0; k < 10u && rw - rr >= 160u; k++) { int16_t x[160]; for (uint32_t i = 0; i < 160u; i++) x[i] = ring[rr++ % NR]; Pk_Mete(x, 160); if (n_lin) break; }
    if (n_lin) {
        int f = ic_file_open(LOG, 2);
        if (f < 0) { ic_dir_make("C:\\IC-705\\LOG"); f = ic_file_open(LOG, 1); }
        if (f >= 0) { char d[8]; char *p = P_n2(d, mes_dia / 100u); *p++ = '-'; p = P_n2(p, mes_dia % 100u); *p++ = ' '; ic_file_write(f, d, 6); lin[n_lin++] = '\r'; lin[n_lin++] = '\n'; ic_file_write(f, lin, n_lin); ic_file_close(f); }
        n_lin = 0;
    }
    is_paso(); tx_paso(); Li_Paso(&li);
    if (ahora - u > 500u) { u = ahora; reloj(); aprs_msg_tick(&ms_, seg()); mr_cambio = 1; }
}
