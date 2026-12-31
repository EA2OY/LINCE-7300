/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: DX CLUSTER. Spots de varios clusters y webs a la vez, por Internet (LINCE-BUS). Tocar uno pone la radio alli. No transmite */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/paises.h"
#include "../../comun/adif.h"
#include "../../comun/red.h"
#include "spots.h"
#include "ayuda_txt.h"
const char App_marca[] = "cluster.listo";
extern uint32_t sol_hay;
void Sol_Paso(void);
char *Sol_Texto(char *p);
static const char SET[] = "C:\\IC-705\\CLUSTER.SET", *const RUTA[2] = { "C:\\IC-705\\FT8LOG.ADI", "C:\\IC-705\\LINCELOG.ADI" };
enum { A_FU = 1, A_FIL, A_NUE, A_SPOT, A_MENU, A_LISTA, A_BA, A_MO, A_CO, A_SOLO, A_TODO, A_VUELVE };
enum { TE_CALL = 1, TE_HOST, TE_SPOT };
enum { DI_VER = 1, DI_SPOT };

/* ---- las fuentes ---- */
#define N_FU 11
#define N_TEL 6
static const struct { char n[5]; const char *host; uint16_t puerto; } FU[N_FU] = {
    { "DXFN", "dxfun.com", 8000 }, { "URE", "ea4ure.com", 7300 }, { "VE7C", "dxc.ve7cc.net", 23 }, { "RBN", "telnet.reversebeacon.net", 7000 }, { "NC7J", "dxc.nc7j.com", 7373 }, { "OTRO", 0, 0 },
    { "POTA", "https://api.pota.app/spot/activator", J_POTA }, { "SOTA", "https://spothole.app/api/v1/spots?limit=25&source=SOTA", J_HOLE }, { "WWFF", "https://spots.wwff.co/static/spots.json", J_WWFF },
    { "DXSU", "http://www.dxsummit.fi/api/v1/spots?limit=40", J_DXSUM }, { "HOLE", "https://spothole.app/api/v1/spots?limit=25&source=DXCluster", J_HOLE } };
static struct { uint32_t ver, fu, ba, mo, co, solo, nuevos; char host[40]; } cfg;      /* mapas de bits: fuentes, bandas, modos, continentes */
static uint8_t es_fu[N_FU];                              /* 0 quieta, 1 en ello, 2 bien, 3 mal */
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }

/* ---- la hora ---- */
static int u_min;
static void hora(void) { struct ic_clock c; ic_clock(&c); u_min = (((int)c.hour - (int)mi_utc + 48) % 24) * 60 + (c.min < 60 ? c.min : 0); }

/* ---- los spots, el mas nuevo delante ---- */
#define N_SP 300u
typedef struct { Spot s; char pais[15]; uint32_t vio; int32_t km; int16_t az; uint8_t con, hecho, sabe; } Fila;      /* vio: ms; hecho: 1 trabajado en otra banda, 2 en esta */
static Fila *sp; static uint32_t n_sp, n_tot;
static uint16_t vis[N_SP]; static uint32_t n_vis; static uint32_t rehaz = 1;
static Lista li = { .alto = 220 };
static uint32_t sel_hz; static char sel_c[14];
static uint32_t fuente;                                  /* de quien es lo que se esta leyendo */
static int edad(int m) { return m < 0 ? 0 : (u_min - m + 2 + 1440) % 1440 - 2; }      /* hasta dos minutos por delante: los relojes */
/* ---- lo trabajado: un numero por indicativo y sus bandas ---- */
#define N_TR 16384u
static struct { uint32_t k, b; } *tr;
static uint32_t cuantos_tr; static int leyendo, l_arch;
static uint32_t clave(const char *c) { uint32_t h = 2166136261u; for (; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u; return h ? h : 1u; }
static uint32_t busca_tr(uint32_t k) { uint32_t i = k % N_TR; while (tr[i].k && tr[i].k != k) i = (i + 1u) % N_TR; return i; }
static void mira_hecho(Fila *f) { const uint32_t i = busca_tr(clave(f->s.call)); f->hecho = (uint8_t)(!tr[i].k ? 0 : tr[i].b >> Sp_Banda(f->s.hz) & 1u ? 2 : 1); }
static void log_paso(void)
{
    if (leyendo == 1) { memset(tr, 0, N_TR * sizeof *tr); cuantos_tr = 0; l_arch = -1; leyendo = 2; }
    if (l_arch < 0) { l_arch = 0; if (Adi_Abre(RUTA[0])) return; l_arch = 1; if (!Adi_Abre(RUTA[1])) leyendo = 0; return; }
    for (int k = 0; k < 12; k++) {
        static Adi a;
        if (Adi_Lee(&a)) { if (cuantos_tr < N_TR * 3u / 4u) { const uint32_t c = clave(a.call), i = busca_tr(c); if (!tr[i].k) { tr[i].k = c; cuantos_tr++; } tr[i].b |= 1u << Sp_Banda(a.hz); } continue; }
        Adi_Cierra();
        if (l_arch++ || !Adi_Abre(RUTA[1])) { leyendo = 0; for (uint32_t i = 0; i < n_sp; i++) mira_hecho(&sp[i]); rehaz = 1; ic_log_u32("cluster.trabajados", cuantos_tr); }
        return;
    }
}
static void mete(Spot *s)
{
    s->fu = (uint8_t)fuente;
    if (s->min < 0) s->min = (int16_t)u_min;
    const int e = edad(s->min);
    if (e > 60) return;
    for (uint32_t i = 0; i < n_sp; i++) if (!strcmp(sp[i].s.call, s->call) && sp[i].s.hz < s->hz + 1000u && s->hz < sp[i].s.hz + 1000u) {
        if (edad(sp[i].s.min) <= e) { if (!sp[i].s.ref[0] && s->ref[0]) { strcpy(sp[i].s.ref, s->ref); rehaz = 1; } return; }      /* ya esta, y mas nuevo */
        if (!s->ref[0]) strcpy(s->ref, sp[i].s.ref);
        memmove(sp + i, sp + i + 1, (n_sp - i - 1u) * sizeof *sp); n_sp--;
        break;
    }
    uint32_t i = 0;
    while (i < n_sp && edad(sp[i].s.min) < e) i++;
    if (i >= N_SP) return;
    if (n_sp == N_SP) n_sp--;
    memmove(sp + i + 1, sp + i, (n_sp - i) * sizeof *sp);
    memset(sp + i, 0, sizeof *sp);
    sp[i].s = *s; sp[i].vio = ahora; mira_hecho(&sp[i]);
    n_sp++; n_tot++; rehaz = 1;
    ic_log_u32("cluster.spot", s->hz);
}
static Geo yo; static int yo_hay;
static void pais_paso(void)                              /* de donde es, uno en cada vuelta: hay que leer la tarjeta */
{
    static uint32_t u;
    for (uint32_t i = 0; i < n_sp; i++) if (!sp[i].sabe) {
        Pa_Quien q;
        sp[i].sabe = 1; sp[i].con = 255; u = ahora;
        if (Pa_Busca(sp[i].s.call, &q)) { strncpy(sp[i].pais, q.nombre, sizeof sp[i].pais - 1u); sp[i].con = q.con; if (q.sitio && yo_hay) { int km, az; geo_ruta(yo, q.p, &km, &az); sp[i].km = km; sp[i].az = (int16_t)az; } }
        rehaz = 1;
        return;
    }
    if (u && ahora - u > 500u) { u = 0; Pa_Cierra(); }
}
static int pasa(const Fila *f)
{
    const int b = Sp_Banda(f->s.hz);
    if (!(cfg.fu >> f->s.fu & 1u) || (cfg.ba && !(cfg.ba >> b & 1u)) || (cfg.mo && !(cfg.mo >> f->s.gr & 1u)) || (cfg.co && (f->con > 6u || !(cfg.co >> f->con & 1u)))) return 0;
    if ((cfg.solo && !f->s.ref[0]) || (cfg.nuevos && f->hecho == 2u)) return 0;
    return 1;
}
static void filtra(void)
{
    while (n_sp && edad(sp[n_sp - 1u].s.min) > 60) n_sp--;
    n_vis = 0;
    for (uint32_t i = 0; i < n_sp; i++) if (pasa(&sp[i])) vis[n_vis++] = (uint16_t)i;
    li.total = (int)n_vis * 22; Li_Lim(&li); mr_cambio = 1;
}

/* ---- las conexiones ---- */
static struct { int fu; uint32_t desde, dicho; char l[180]; uint32_t n; } tel[2] = { { .fu = -1 }, { .fu = -1 } };
static uint32_t pag_ms[N_FU]; static int pag = -1; static uint8_t *pb;
#define PBN 65000u
static void entra(int i)
{
    char t[16], *p = P_s(t, mi_call);
    P_s(p, "\r\n");
    if (Red_Manda(i, t)) { tel[i].dicho = 1; es_fu[tel[i].fu] = 2; ic_log("cluster.entra"); mr_cambio = 1; }
}
static void llega(int i, const uint8_t *d, uint32_t n)
{
    for (uint32_t k = 0; k < n; k++) {
        const char c = (char)d[k];
        if (c == '\n' || tel[i].n >= sizeof tel[i].l - 1u) {
            Spot s;
            tel[i].l[tel[i].n] = 0; tel[i].n = 0; fuente = (uint32_t)tel[i].fu;
            if (tel[i].fu >= 0 && Sp_Linea(tel[i].l, &s)) mete(&s);
        } else if (c != '\r' && c != 7) tel[i].l[tel[i].n++] = c;
    }
    if (!tel[i].dicho) { tel[i].l[tel[i].n] = 0; if (Red_Halla(tel[i].l, "call:") || Red_Halla(tel[i].l, "ogin:") || Red_Halla(tel[i].l, "callsign")) entra(i); }
}
static void da(Spot *s) { mete(s); }
static void baja(int e, uint32_t n)
{
    if (pag < 0) return;
    es_fu[pag] = e == 200 ? 2 : 3; mr_cambio = 1;
    if (e == 200) { fuente = (uint32_t)pag; Sp_Json((const char *)pb, n, FU[pag].puerto, da); }
    ic_log_u32("cluster.pagina", n);
    pag = -1;
}
static void otro(char *h, uint32_t *pto)                 /* cfg.host: sitio:puerto */
{
    uint32_t i = 0;
    while (cfg.host[i] && cfg.host[i] != ':') { h[i] = cfg.host[i]; i++; }
    h[i] = 0; *pto = 0;
    if (cfg.host[i]) for (i++; cfg.host[i] >= '0' && cfg.host[i] <= '9'; i++) *pto = *pto * 10u + (uint32_t)(cfg.host[i] - '0');
    if (!*pto) *pto = 23;
}
static void red_paso(void)
{
    static uint32_t hay;
    Red_Paso();
    if (hay != red_hay) { hay = red_hay; mr_cambio = 1; if (hay != RED_BIEN) for (int i = 0; i < 2; i++) if (tel[i].fu >= 0) { es_fu[tel[i].fu] = 3; Red_Cierra(i); tel[i].fu = -1; } }
    for (int i = 0; i < 2; i++) if (tel[i].fu >= 0) {
        const int e = Red_Estado(i);
        if (!(cfg.fu >> tel[i].fu & 1u)) { es_fu[tel[i].fu] = 0; Red_Cierra(i); tel[i].fu = -1; mr_cambio = 1; }
        else if (e == RT_MAL) { es_fu[tel[i].fu] = 3; if (ahora - tel[i].desde > 30000u) { Red_Cierra(i); tel[i].fu = -1; } mr_cambio = 1; }      /* otra vez, al medio minuto */
        else if (e == RT_BIEN && !tel[i].dicho && ahora - tel[i].desde > 3500u) entra(i);
        else if (e == RT_ABRE) tel[i].desde = ahora;
    }
    if (red_hay != RED_BIEN) return;
    for (int f = 0; f < N_TEL; f++) if (cfg.fu >> f & 1u && tel[0].fu != f && tel[1].fu != f && mi_call[0]) {
        const int i = tel[0].fu < 0 && !Red_Estado(0) ? 0 : tel[1].fu < 0 && !Red_Estado(1) ? 1 : -1;
        char h[40]; uint32_t p = FU[f].puerto;
        if (i < 0) break;
        if (f == N_TEL - 1) otro(h, &p); else strcpy(h, FU[f].host);
        if (!h[0]) { es_fu[f] = 3; continue; }
        memset(&tel[i], 0, sizeof tel[i]); tel[i].fu = f; tel[i].desde = ahora; es_fu[f] = 1; Red_Abre(i, h, p); mr_cambio = 1;
    }
    if (pag < 0) for (int k = 0, f; k < N_FU - N_TEL; k++) {      /* las webs, una cada vez; cada una, cada minuto y medio */
        static int va;
        va = (va + 1) % (N_FU - N_TEL); f = N_TEL + va;
        if (!(cfg.fu >> f & 1u) || (pag_ms[f] && (int32_t)(ahora - pag_ms[f]) < 90000)) continue;
        if (Red_Pide(FU[f].host, 0, pb, PBN, baja)) { pag = f; pag_ms[f] = ahora | 1u; if (es_fu[f] != 2u) es_fu[f] = 1; mr_cambio = 1; }
        break;
    }
    if (pag < 0) Sol_Paso();
}

/* ---- la radio: frecuencia y modo ---- */
static volatile uint32_t pon_hz; static volatile int pon_m, pon_d;
void App_Tick(uint32_t t, int abierta)
{
    static uint32_t v, paso;
    (void)t;
    if (!pon_hz || !abierta) { v = paso = 0; return; }
    if (paso == 0) { if (!ic_radio_tune(pon_hz)) paso = 1; }      /* primero la banda: cada una recuerda su modo */
    else if (paso == 1) { if (!ic_radio_mode(pon_m, 0)) paso = 2; }
    else if (paso == 2) { const uint8_t c[4] = { 0x1A, 0x06, (uint8_t)(pon_d != 0), (uint8_t)(pon_d != 0) }; if (pon_m > 1 || ic_civ(c, 4, 0, 0) >= 0) paso = 3; }
    else { if (ic_radio_tune(pon_hz) == 0) { ic_log_u32("cluster.sintoniza", pon_hz); pon_hz = 0; } }
    if (++v > 200u) { pon_hz = 0; To_Pon(T("LA RADIO NO LO ADMITE", "THE RADIO REFUSED IT")); }
}
static void sintoniza(const Fila *f)
{
    char t[64], *p; int m, d;
    const uint32_t hz = Sp_Dial(&f->s, &m, &d);
    pon_m = m; pon_d = d; pon_hz = hz;
    sel_hz = f->s.hz; strcpy(sel_c, f->s.call);
    p = P_s(t, f->s.call); p = P_s(p, "  "); p = P_n(p, hz / 1000u); *p++ = '.'; p = P_n(p, hz / 100u % 10u); P_s(P_s(p, "  "), f->s.modo);
    To_Pon(t);
}

/* ---- pintar ---- */
static int pag_fil;                                      /* 1: la pagina de los filtros */
static const char *const CON[7] = { "EU", "NA", "SA", "AF", "AS", "OC", "AN" };
static uint32_t bit_con(int i) { for (uint32_t k = 0; k < 7u; k++) if (!strcmp(PA_CON[k], CON[i])) return 1u << k; return 0; }
static void tecla(int x, int y, int w, const char *t, int si, int a, int g) { if (si) U_fuerte(x, y, w, 34, t, CAZ, a, g); else U_boton(x, y, w, 34, t, CG, a, g); }
static void pinta_fil(void)
{
    static const char *const M[3] = { "CW", "SSB / FM", "DIGI" };
    L_txt(8, 8, T("BANDAS (ninguna marcada: todas)", "BANDS (none marked: all)"), 0, CG);
    for (int i = 0; i < 12; i++) tecla(4 + i % 6 * 79, 24 + i / 6 * 37, 76, SP_BANDA[i], cfg.ba >> i & 1u, A_BA, i);
    L_txt(8, 102, T("MODOS", "MODES"), 0, CG); L_txt(248, 102, T("SOLO", "ONLY"), 0, CG);
    for (int i = 0; i < 3; i++) tecla(4 + i * 79, 118, 76, M[i], cfg.mo >> i & 1u, A_MO, i);
    tecla(244, 118, 113, T("ACTIVACIONES", "ACTIVATIONS"), cfg.solo != 0, A_SOLO, 0); tecla(360, 118, 115, T("NO HECHOS", "NOT WORKED"), cfg.nuevos != 0, A_NUE, 0);
    L_txt(8, 158, T("CONTINENTE DEL DX", "CONTINENT OF THE DX"), 0, CG);
    for (int i = 0; i < 7; i++) tecla(4 + i * 68, 174, 65, CON[i], (cfg.co & bit_con(i)) != 0, A_CO, i);
    U_boton(4, 226, 232, 42, T("QUITAR FILTROS", "CLEAR FILTERS"), CT, A_TODO, 0); U_fuerte(244, 226, 232, 42, T("VER SPOTS", "SHOW SPOTS"), 0x2A8A50, A_VUELVE, 0);
}
static void pinta_fila(int y, const Fila *f)
{
    char b[48], *p;
    const uint32_t c = f->hecho == 2u ? 0x7C8894u : f->hecho ? CT : CV;
    if (sel_hz == f->s.hz && !strcmp(sel_c, f->s.call)) L_caja(0, y, 474, 22, 0x1C4458);
    p = P_n2(b, (uint32_t)f->s.min / 60u); P_n2(p, (uint32_t)f->s.min % 60u); L_txt(3, y + 5, b, 0, CG);
    p = P_n(b, f->s.hz / 1000u); *p++ = '.'; P_n(p, f->s.hz / 100u % 10u); L_dcha(104, y + 2, b, 1, 0xFFE08Au);
    U_corta(b, f->s.call, 100, 1); L_txt(112, y + 2, b, 1, c);
    L_txt(215, y + 5, f->s.modo, 0, f->s.gr == MO_CW ? CAM : f->s.gr == MO_FONIA ? 0xE8A0FFu : CC);
    U_corta(b, f->pais, 82, 0); L_txt(252, y + 5, b, 0, CG);
    if (f->s.ref[0]) { U_corta(b, f->s.ref, 72, 0); const int x = L_txt(338, y + 5, b, 0, CAM); if (x < 410) { U_corta(b, f->s.nota, 470 - x - 6, 0); L_txt(x + 6, y + 5, b, 0, CG); } }
    else { U_corta(b, f->s.nota, 132, 0); L_txt(338, y + 5, b, 0, CT); }
}
void App_Pinta(void)
{
    char b[64], *p;
    L_caja(0, 0, LW, LH, CF);
    if (pag_fil) { pinta_fil(); return; }
    ly0 = 52;
    for (int k = li.pos / 16 / 22, y; k < (int)n_vis && (y = 52 + k * 22 - li.pos / 16) < LH; k++) { if (k & 1) L_caja(0, y, 474, 22, 0x10161D); pinta_fila(y, &sp[vis[k]]); }
    Li_Barra(&li, 476, 52, 220); Z_pon(0, 52, 480, 220, A_LISTA, 0);
    if (!n_vis) {
        const char *t = red_hay == RED_NO ? T("No encuentro el ESP32 (LINCE Web)", "ESP32 (LINCE Web) not found") : red_hay == RED_SIN ? T("El ESP32 no tiene Internet", "The ESP32 has no Internet")
            : !(cfg.fu & ((1u << N_FU) - 1u)) ? T("Toca arriba las fuentes que quieras", "Touch the sources you want above") : n_sp ? T("Ningún spot pasa los filtros", "No spot passes the filters") : T("Esperando spots...", "Waiting for spots...");
        L_centro(0, 480, 128, t, 1, CT);
        L_centro(0, 480, 154, red_hay == RED_NO ? T("Mira el cable, y en ARCHIVOS: Puertos LINCE-BUS", "Check the cable, and in FILES: LINCE-BUS ports") : red_hay == RED_SIN ? T("Ponle una red WiFi en la app LINCE WEB", "Set a WiFi network in the LINCE WEB app") : "", 0, CG);
    }
    ly0 = 0;
    L_caja(0, 0, LW, 52, CP);
    for (int i = 0; i < N_FU; i++) {
        static const uint32_t K[4] = { CAZ, 0xA07820, 0x1F7A48, 0x9A3030 };
        const int x = 2 + i * 43 + (i >= N_TEL) * 5, on = cfg.fu >> i & 1u;
        if (on) L_redonda(x, 2, 42, 23, K[es_fu[i]], K[es_fu[i]], 0x6A7C90); else L_redonda(x, 2, 42, 23, CRA, CP2, 0x46566A);
        L_centro(x, 42, 7, FU[i].n, 0, on ? 0xFFFFFF : CG); Z_pon(x, 0, 43, 26, A_FU, i);
    }
    const uint32_t hayf = cfg.ba || cfg.mo || cfg.co || cfg.solo || cfg.nuevos;
    if (hayf) U_fuerte(2, 27, 76, 23, T("FILTROS", "FILTERS"), CAZ, A_FIL, 0); else U_boton(2, 27, 76, 23, T("FILTROS", "FILTERS"), CT, A_FIL, 0);
    U_boton(80, 27, 58, 23, "SPOT", CT, A_SPOT, 0); U_boton(420, 27, 58, 23, "MENU", CT, A_MENU, 0);
    p = P_n(b, n_vis); if (hayf) p = P_n(P_s(p, T(" de ", " of ")), n_sp); P_s(p, " spots"); L_txt(148, 32, b, 0, CG);
    if (sol_hay) { Sol_Texto(b); L_dcha(412, 32, b, 0, CC); }
}

/* ---- lo que se toca ---- */
static char texto[64]; static uint32_t di_i;
static char di_t[240];
static void detalle(uint32_t i)
{
    static char ti[40];
    const Fila *const f = &sp[i];
    char *p = P_s(ti, f->s.call);
    P_s(P_s(p, "   "), f->pais);
    p = P_n(di_t, f->s.hz / 1000u); *p++ = '.'; p = P_n(p, f->s.hz / 100u % 10u); p = P_s(P_s(p, " kHz  "), f->s.modo);
    if (f->km) { p = P_n(P_s(p, "   "), (uint32_t)f->km); p = P_n(P_s(p, " km  "), (uint32_t)f->az); p = P_s(p, "°"); }
    if (f->s.ref[0]) p = P_s(P_s(p, "\n"), f->s.ref);
    p = P_s(P_s(p, "\n"), f->s.nota);
    p = P_s(P_s(p, T("\nAnunciado por ", "\nSpotted by ")), f->s.de); p = P_s(P_s(p, " ("), FU[f->s.fu].n); p = P_s(p, ")");
    P_s(p, f->hecho == 2u ? T("\nYa lo tienes en esta banda", "\nAlready worked on this band") : f->hecho ? T("\nLo tienes en otra banda", "\nWorked on another band") : T("\nNo lo tienes en el log", "\nNot in your log"));
    di_i = i; Di_Abre(DI_VER, ti, di_t, T("CERRAR", "CLOSE"), T("SINTONIZAR", "TUNE"), 0, 0);
    sel_hz = f->s.hz; strcpy(sel_c, f->s.call);
}
static void menu(void)
{
    static char m[160];
    char *p = P_s(m, T("Mi indicativo: ", "My callsign: "));
    p = P_s(p, mi_call[0] ? mi_call : "--"); p = P_s(p, T("|Otro cluster: ", "|Other cluster: ")); p = P_s(p, cfg.host[0] ? cfg.host : "--");
    p = P_s(p, T("|Pedir ya las webs", "|Refresh the web sources")); p = P_s(P_s(p, "|"), idioma ? "Español" : "English"); P_s(p, T("|Ayuda|Cerrar app", "|Help|Close app"));
    Me_Abre(1, 200, 50, m);
}
static void alterna(int i)
{
    const uint32_t b = 1u << i;
    if (cfg.fu & b) { cfg.fu &= ~b; es_fu[i] = 0; }
    else {
        if (i < N_TEL) {
            uint32_t n = 0;
            if (!mi_call[0]) { To_Pon(T("Pon antes tu indicativo en MENU", "Set your callsign in MENU first")); return; }
            for (int k = 0; k < N_TEL; k++) n += cfg.fu >> k & 1u;
            if (n >= 2u) { To_Pon(T("Dos clusters a la vez. Quita uno antes", "Two clusters at a time. Remove one first")); return; }
            if (i == N_TEL - 1 && !cfg.host[0]) { strcpy(texto, cfg.host); Te_Abre(TE_HOST, T("OTRO CLUSTER: sitio:puerto", "OTHER CLUSTER: host:port"), texto, 38); return; }
        }
        cfg.fu |= b; es_fu[i] = 1; pag_ms[i] = 0;
    }
    rehaz = 1; salva();
}
static int conectado(void) { for (int i = 0; i < 2; i++) if (tel[i].fu >= 0 && tel[i].fu != 3 && Red_Estado(i) == RT_BIEN && tel[i].dicho) return i; return -1; }      /* el RBN no admite spots */
static void accion(int a, int g)
{
    mr_cambio = 1;
    switch (a) {
    case A_FU: alterna(g); return;
    case A_FIL: pag_fil = 1; return;
    case A_VUELVE: pag_fil = 0; salva(); break;
    case A_NUE: cfg.nuevos = !cfg.nuevos; break;
    case A_SOLO: cfg.solo = !cfg.solo; break;
    case A_BA: cfg.ba ^= 1u << g; break;
    case A_MO: cfg.mo ^= 1u << g; break;
    case A_CO: cfg.co ^= bit_con(g); break;
    case A_TODO: cfg.ba = cfg.mo = cfg.co = cfg.solo = cfg.nuevos = 0; break;
    case A_MENU: menu(); return;
    case A_SPOT:
        if (conectado() < 0) { To_Pon(T("Conecta antes un cluster (no el RBN)", "Connect a cluster first (not the RBN)")); return; }
        texto[0] = 0; Te_Abre(TE_SPOT, T("SPOT: INDICATIVO Y COMENTARIO", "SPOT: CALLSIGN AND COMMENT"), texto, 40); return;
    default: return;
    }
    rehaz = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0;
    int g;
    if (ev == EV_BAJA) { a0 = Z_busca(x, y, &g0); }
    if (a0 == A_LISTA) {
        const int m = Li_Toque(&li, y, ev), k = (y - 52 + li.pos / 16) / 22;
        if (m || k < 0 || k >= (int)n_vis) { if (ev == EV_SUBE) a0 = 0; return; }
        if (ev == EV_LARGA) { a0 = 0; detalle(vis[k]); }
        if (ev == EV_SUBE) { a0 = 0; sintoniza(&sp[vis[k]]); mr_cambio = 1; }
        return;
    }
    if (ev == EV_SUBE) { if (a0 && Z_busca(x, y, &g) == a0 && g == g0) accion(a0, g0); a0 = 0; }
}
int App_Quiere(uint32_t k) { return k == IC_KEY_MENU; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_MENU) { menu(); return 1; }
    if (k == IC_KEY_EXIT && pag_fil) { accion(A_VUELVE, 0); return 1; }
    if (k == IC_KEY_MULTI && !pag_fil) { for (uint32_t i = 0; i < n_vis; i++) if (sp[vis[i]].s.hz == sel_hz && !strcmp(sp[vis[i]].s.call, sel_c)) sintoniza(&sp[vis[i]]); return 1; }
    return 0;
}
void App_Mando(int c, int d)                             /* un mando USB: arriba y abajo por la lista, y A sintoniza */
{
    if (c != MA_MULTI || pag_fil || !n_vis) return;
    int k = -1;
    for (uint32_t i = 0; i < n_vis; i++) if (sp[vis[i]].s.hz == sel_hz && !strcmp(sp[vis[i]].s.call, sel_c)) k = (int)i;
    k += d; if (k < 0) k = 0;
    if (k >= (int)n_vis) k = (int)n_vis - 1;
    sel_hz = sp[vis[k]].s.hz; strcpy(sel_c, sp[vis[k]].s.call); Li_Ver(&li, k * 22, 22);
}
const char *App_Pista(int id, const char *t, uint32_t *c)
{
    static char b[40];
    (void)t; *c = CC;
    if (id != TE_SPOT) return 0;
    const uint32_t f = ic_frequency_hz(); char *p = P_n(b, f / 1000u); *p++ = '.'; P_s(P_n(p, f / 100u % 10u), " kHz");
    return b;
}
static char orden[72];
void App_Texto(int id, int ok)
{
    if (!ok) return;
    if (id != TE_HOST) for (char *p = texto; *p; p++) if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32);
    if (id == TE_CALL) { if (!Dat_Indicativo(texto)) { To_Pon(T("ESE INDICATIVO NO VALE", "THAT CALLSIGN IS NOT VALID")); return; } strcpy(mi_call, texto); Dat_Guarda(); }
    if (id == TE_HOST) { strcpy(cfg.host, texto); cfg.fu &= ~(1u << (N_TEL - 1)); es_fu[N_TEL - 1] = 0; if (texto[0]) alterna(N_TEL - 1); salva(); }
    if (id == TE_SPOT) {
        char c[14]; uint32_t i = 0;
        while (texto[i] && texto[i] != ' ' && i < 12u) { c[i] = texto[i]; i++; }
        c[i] = 0;
        if (!Dat_Indicativo(c)) { To_Pon(T("EMPIEZA POR EL INDICATIVO", "START WITH THE CALLSIGN")); return; }
        const uint32_t f = ic_frequency_hz(); char *p = P_n(P_s(orden, "DX "), f / 1000u); *p++ = '.'; p = P_n(p, f / 100u % 10u); P_s(P_s(p, " "), texto);
        p = P_s(di_t, orden); P_s(p, T("\nLo verá todo el mundo, con tu indicativo.", "\nEverybody will see it, with your callsign."));
        Di_Abre(DI_SPOT, T("¿MANDAR ESTE SPOT?", "SEND THIS SPOT?"), di_t, T("NO", "NO"), T("MANDAR", "SEND"), 0, 0);
    }
}
void App_Dialogo(int id, int b)
{
    if (id == DI_VER && b == 1 && di_i < n_sp) for (uint32_t i = 0; i < n_sp; i++) if (sp[i].s.hz == sel_hz && !strcmp(sp[i].s.call, sel_c)) { sintoniza(&sp[i]); break; }
    if (id == DI_SPOT && b == 1) { const int i = conectado(); strcat(orden, "\r\n"); if (i >= 0 && Red_Manda(i, orden)) { To_Pon(T("Spot mandado", "Spot sent")); ic_log("cluster.manda"); } else To_Pon(T("No ha salido: prueba otra vez", "Not sent: try again")); }
}
void App_Menu(int id, int i)
{
    (void)id;
    if (i == 0) { strcpy(texto, mi_call); Te_Abre(TE_CALL, T("MI INDICATIVO", "MY CALLSIGN"), texto, 11); }
    if (i == 1) { strcpy(texto, cfg.host); Te_Abre(TE_HOST, T("OTRO CLUSTER: sitio:puerto", "OTHER CLUSTER: host:port"), texto, 38); }
    if (i == 2) memset(pag_ms, 0, sizeof pag_ms);
    if (i == 3) { idioma = !idioma; Dat_Guarda(); }
    if (i == 4) Ma_Ayuda(99);
    if (i == 5) Mr_Cierra();
}
int App_Empieza(void)
{
    sp = ic_alloc(N_SP * sizeof *sp); tr = ic_alloc(N_TR * sizeof *tr); pb = ic_alloc(PBN);
    return sp && tr && pb;
}
void App_Abre(void)
{
    int ok = 0;
    const int f = ic_file_open(SET, 0);
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u; ic_file_close(f); }
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; cfg.fu = 1u << 1 | 1u << 6 | 1u << 9; }      /* URE, POTA y DX Summit */
    cfg.host[sizeof cfg.host - 1u] = 0;
    if (!mi_call[0]) { char c[12]; Dat_Propone(c); strcpy(mi_call, c); }
    n_sp = n_vis = 0; pag = -1; pag_fil = 0; memset(pag_ms, 0, sizeof pag_ms); memset(es_fu, 0, sizeof es_fu); tel[0].fu = tel[1].fu = -1;
    hora(); yo_hay = geo_loc(mi_grid, &yo); leyendo = 1; red_llega = llega; Red_Empieza();
}
void App_Cierra(void) { Adi_Cierra(); Pa_Cierra(); leyendo = 0; Red_Fuera(); }
void App_Para(void) { }
void App_Paso(void)
{
    static uint32_t u;
    static int m;
    hora();
    red_paso();
    if (leyendo) log_paso(); else pais_paso();
    Li_Paso(&li);
    if (u_min != m) { m = u_min; rehaz = 1; }
    if (rehaz && ahora - u > 250u) { u = ahora; rehaz = 0; filtra(); }
}
