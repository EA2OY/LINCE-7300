/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: DX MAP, el mundo con la linea gris, o visto desde aqui para apuntar la antena */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/red.h"
extern uint32_t sol_hay;
void Sol_Paso(void);
char *Sol_Texto(char *p);
#include "../../comun/paises.h"
#include "../../comun/adif.h"
#define MUNDO_TIERRA
#include "../../comun/mundo.h"
#include "ayuda_txt.h"
const char App_marca[] = "dxmap.listo";
static const char SET[] = "C:\\IC-705\\DXMAP.SET", *const RUTA[2] = { "C:\\IC-705\\FT8LOG.ADI", "C:\\IC-705\\LINCELOG.ADI" };
enum { A_BUSCA = 1, A_VISTA, A_ZOOM, A_BANDA, A_MENU, A_MAPA };
enum { TE_BUSCA = 1, TE_LOC };
#define MH 198                                           /* filas del mapa plano */
#define RA 116                                           /* radio del redondo */
#define XA 120
#define YA 119
static struct { uint32_t ver; uint8_t vista, zoom, banda, x; } cfg;
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }

/* ---- la hora ---- */
static int u_min, u_dia, u_h;                            /* minuto del dia UTC, dia del ano */
static void hora(void)
{
    struct ic_clock c;
    ic_clock(&c);
    int h = (int)c.hour - (int)mi_utc, d = geo_dia(c.year, c.month, c.day);
    if (h < 0) { h += 24; d--; } else if (h > 23) { h -= 24; d++; }
    if (d < 1) d = 365;
    if (d > 366) d = 1;
    u_h = h; u_dia = d; u_min = h * 60 + (c.min < 60 ? c.min : 0);
}

/* ---- la tierra ---- */
static uint8_t *ti;                                      /* 720 x 360 casillas, un bit */
static void desenrolla(void)
{
    uint32_t n = 0, v = 0;
    for (uint32_t i = 0; i < sizeof TIERRA; i++) {
        for (uint32_t k = TIERRA[i]; k; k--, n++) if (v && n < 259200u) ti[n >> 3] |= (uint8_t)(1u << (n & 7u));
        if (TIERRA[i] != 255u) v ^= 1u;
    }
}
static int tierra(float la, float lo)
{
    int c = (int)((lo + 180.f) * 2.f), f = (int)((90.f - la) * 2.f);
    if (c < 0) c = 0; else if (c > 719) c = 719;
    if (f < 0) f = 0; else if (f > 359) f = 359;
    const uint32_t n = (uint32_t)(f * 720 + c);
    return ti[n >> 3] >> (n & 7u) & 1;
}
static float gira(float lo) { while (lo > 180.f) lo -= 360.f; while (lo < -180.f) lo += 360.f; return lo; }

/* ---- el mapa: se hace a trozos en otra memoria y se cambia de una vez. Cada punto, una clase: 0 fuera; 1 + 2 * luz + tierra ---- */
static uint8_t *mapa, *obra;
static int o_y = -1, rehaz, hay_mapa;                    /* o_y: la fila que toca */
static Geo yo, sol, cen;                                 /* cen: el centro del plano */
static int yo_hay;
static const float ESC[3] = { .75f, .375f, .1875f }, KM[3] = { 20015.f, 10000.f, 5000.f };
static int luz(float s) { return s > .1045f ? 0 : s > -.0145f ? 1 : s > -.1045f ? 2 : s > -.2079f ? 3 : 4; }      /* seno de la altura: 6, -0,8, -6 y -12 grados */
static void lim_cen(void)
{
    const float m = 90.f - ESC[cfg.zoom] * (float)(MH / 2);
    const float n = m > 9.f ? m : 9.f;                   /* con el mundo entero, un poco al norte: la Antartida sobra */
    if (cen.la > n) cen.la = n;
    if (cen.la < -n) cen.la = -n;
    cen.lo = gira(cen.lo);
}
static void v3(Geo g, float v[3]) { const float a = g.la * GEO_R, o = g.lo * GEO_R; v[0] = cosf(a) * cosf(o); v[1] = cosf(a) * sinf(o); v[2] = sinf(a); }
static void fila_plana(int y)
{
    static float co[LW], lon[LW];
    const float e = ESC[cfg.zoom], la = cen.la - ((float)y + .5f - (float)(MH / 2)) * e, a = la * GEO_R, d = sol.la * GEO_R;
    uint8_t *const o = obra + y * LW;
    if (!y) for (int x = 0; x < LW; x++) { lon[x] = gira(cen.lo + ((float)x + .5f - 240.f) * e); co[x] = cosf((lon[x] - sol.lo) * GEO_R); }
    if (la > 90.f || la < -90.f) { memset(o, 0, LW); return; }
    const float p = sinf(a) * sinf(d), q = cosf(a) * cosf(d);
    for (int x = 0; x < LW; x++) o[x] = (uint8_t)(1 + 2 * luz(p + q * co[x]) + tierra(la, lon[x]));
}
static void fila_redonda(int y)
{
    float c[3], n[3], s[3];
    const float a = yo.la * GEO_R, o = yo.lo * GEO_R, km = KM[cfg.zoom] / 6371.f / (float)RA;
    uint8_t *const b = obra + y * LW;
    memset(b, 0, 2 * XA);
    v3(yo, c); v3(sol, s);
    n[0] = -sinf(a) * cosf(o); n[1] = -sinf(a) * sinf(o); n[2] = cosf(a);
    const float e0 = -sinf(o), e1 = cosf(o), dy = (float)(YA - y);
    for (int x = XA - RA; x <= XA + RA; x++) {
        const float dx = (float)(x - XA), r = sqrtf(dx * dx + dy * dy);
        if (r > (float)RA) continue;
        const float d = r * km, sd = r > .5f ? sinf(d) / r : 0.f, cd = cosf(d);      /* seno del rumbo: dx / r */
        const float X = c[0] * cd + (n[0] * dy + e0 * dx) * sd, Y = c[1] * cd + (n[1] * dy + e1 * dx) * sd, Z = c[2] * cd + n[2] * dy * sd;
        b[x] = (uint8_t)(1 + 2 * luz(X * s[0] + Y * s[1] + Z * s[2]) + tierra(asinf(Z > 1.f ? 1.f : Z < -1.f ? -1.f : Z) / GEO_R, atan2f(Y, X) / GEO_R));
    }
}
static void obra_paso(void)
{
    if (rehaz) { rehaz = 0; o_y = 0; sol = geo_sol(u_dia, (float)u_min / 60.f); lim_cen(); }
    if (o_y < 0) return;
    const int H = cfg.vista ? 240 : MH;
    for (int n = 0; n < (cfg.vista ? 12 : 40) && o_y < H; n++, o_y++) if (cfg.vista) fila_redonda(o_y); else fila_plana(o_y);
    if (o_y < H) return;
    o_y = -1;
    uint8_t *const m = mapa; mapa = obra; obra = m;
    hay_mapa = 1 + cfg.vista;
    mr_cambio = 1;
}
static int a_xy(Geo g, int *x, int *y)                   /* donde cae; 0: fuera */
{
    if (cfg.vista) {
        int km, az;
        geo_ruta(yo, g, &km, &az);
        const float r = (float)km / KM[cfg.zoom] * (float)RA;
        if (r > (float)RA + 1.f) return 0;
        *x = XA + (int)lroundf(r * sinf((float)az * GEO_R)); *y = YA - (int)lroundf(r * cosf((float)az * GEO_R));
        return 1;
    }
    *x = 240 + (int)lroundf(gira(g.lo - cen.lo) / ESC[cfg.zoom]); *y = MH / 2 + (int)lroundf((cen.la - g.la) / ESC[cfg.zoom]);
    return *x >= 0 && *x < LW && *y >= 0 && *y < MH;
}
static int de_xy(int x, int y, Geo *g)
{
    if (cfg.vista) {
        const float dx = (float)(x - XA), dy = (float)(YA - y), r = sqrtf(dx * dx + dy * dy);
        if (r > (float)RA) return 0;
        *g = geo_lejos(yo, atan2f(dx, dy) / GEO_R, r / (float)RA * KM[cfg.zoom]);
        return 1;
    }
    g->la = cen.la - (float)(y - MH / 2) * ESC[cfg.zoom]; g->lo = gira(cen.lo + (float)(x - 240) * ESC[cfg.zoom]);
    return y < MH && g->la <= 90.f && g->la >= -90.f;
}

/* ---- tus contactos: los ultimos de los dos logs ---- */
#define N_PT 600u
typedef struct { Geo p; char call[12], grid[7]; uint8_t ban, est; } Pt;      /* est: 0 sin buscar, 1 se sabe donde, 2 no se sabe */
static Pt *pt;
static uint32_t n_pt, c_pt, l_arch, busca_i, resueltos;
static int leyendo;
static const struct { uint8_t b; char n[5]; uint32_t c; } BN[] = { { 0, "", 0 }, { 1, "160m", 0xB06CFF }, { 2, "80m", 0x7C7CFF }, { 3, "60m", 0x50A0FF }, { 4, "40m", 0x40D0F0 }, { 5, "30m", 0x40E0A0 }, { 6, "20m", 0xFFE040 }, { 7, "17m", 0xFFB030 },
    { 8, "15m", 0xFF8040 }, { 9, "12m", 0xFF6060 }, { 10, "11m", 0xFF60A0 }, { 11, "10m", 0xFF70E0 }, { 12, "6m", 0xE0E0E0 } };
#define N_BN 13u
/* ---- quien me oye: PSK Reporter, las dos ultimas horas ---- */
#define PSK_N 62000u
static uint8_t *pk; static int oyen; static uint32_t oyen_ms;           /* oyen: 0 mis contactos, 1 pidiendo, 2 los que me oyen, 3 no se ha podido */
static uint32_t atr(const char *a, const char *fin, const char *k, char *o, uint32_t cabe)
{
    const uint32_t n = (uint32_t)strlen(k); uint32_t j = 0;
    for (; a + n < fin; a++) if (!memcmp(a, k, n)) { for (a += n; a < fin && *a != '"' && j + 1u < cabe; a++) o[j++] = *a; break; }
    o[j] = 0;
    return j;
}
static void psk_fin(int e, uint32_t n)
{
    if (!oyen) return;
    pk[n] = 0; mr_cambio = 1;
    if (e != 200) { oyen = 3; return; }
    n_pt = c_pt = busca_i = resueltos = 0;
    for (const char *p = (const char *)pk; (p = Red_Halla(p, "<receptionReport ")) != 0 && n_pt < N_PT;) {
        const char *const q = Red_Halla(p, "/>"); char f[12]; uint32_t hz = 0, i = 0;
        if (!q) break;
        Pt *const t = &pt[n_pt]; memset(t, 0, sizeof *t);
        atr(p, q, "receiverCallsign=\"", t->call, sizeof t->call); atr(p, q, "receiverLocator=\"", t->grid, sizeof t->grid); atr(p, q, " frequency=\"", f, sizeof f);
        for (char *c = f; *c >= '0' && *c <= '9'; c++) hz = hz * 10u + (uint32_t)(*c - '0');
        const uint32_t b = Adi_Banda(hz); t->ban = (uint8_t)(b < N_BN ? b : 0);
        while (i < n_pt && (strcmp(pt[i].call, t->call) || pt[i].ban != t->ban)) i++;
        if (i == n_pt && t->call[0]) n_pt++;
        p = q;
    }
    c_pt = n_pt; oyen = 2; leyendo = 3; ic_log_u32("dxmap.oyen", n_pt);
}
static void oyen_paso(void)
{
    Red_Paso();
    if (red_hay != RED_BIEN) { if (oyen == 1) { oyen = 3; mr_cambio = 1; } return; }
    if (!oyen || leyendo || (oyen_ms && (int32_t)(ahora - oyen_ms) < 300000)) { Sol_Paso(); return; }      /* piden no preguntar antes de cinco minutos */
    char u[RED_URL], *p = P_s(u, "https://retrieve.pskreporter.info/query?senderCallsign=");
    p = Red_Url(p, mi_call); P_s(p, "&flowStartSeconds=-7200&rronly=1&rptlimit=130");
    if (Red_Pide(u, 0, pk, PSK_N, psk_fin)) { oyen_ms = ahora | 1u; if (oyen == 3) oyen = 1; }
}
static void log_paso(void)
{
    static Adi a;
    const uint32_t t = ahora;
    if (leyendo == 1) { n_pt = c_pt = busca_i = resueltos = 0; l_arch = 0; leyendo = 2; if (!Adi_Abre(RUTA[0])) { l_arch = 1; if (!Adi_Abre(RUTA[1])) leyendo = 0; } return; }
    if (leyendo == 2) {
        for (int n = 0; ahora - t < 30u && n < 50; n++) {
            if (Adi_Lee(&a)) {
                Pt *const p = &pt[c_pt++ % N_PT];
                if (n_pt < N_PT) n_pt++;
                memset(p, 0, sizeof *p);
                strncpy(p->call, a.call, 11); strncpy(p->grid, a.grid, 6);
                const uint32_t b = Adi_Banda(a.hz);
                p->ban = (uint8_t)(b < N_BN ? b : 0);
                continue;
            }
            Adi_Cierra();
            if (!l_arch++ && Adi_Abre(RUTA[1])) return;
            leyendo = 3;
            ic_log_u32("dxmap.leidos", c_pt);
            return;
        }
        return;
    }
    if (leyendo == 3) {                                  /* donde esta cada uno: por su locator o, si no lo hay, por su pais */
        for (int n = 0; n < 6; n++) {
            if (busca_i >= n_pt) { leyendo = 0; Pa_Cierra(); mr_cambio = 1; ic_log_u32("dxmap.situados", resueltos); return; }
            Pt *const p = &pt[busca_i++];
            Pa_Quien q;
            if (geo_loc(p->grid, &p->p)) p->est = 1;
            else if (Pa_Busca(p->call, &q) && q.sitio) { p->p = q.p; p->est = 1; }
            else p->est = 2;
            resueltos += p->est == 1u;
        }
        if (!(busca_i & 63u)) mr_cambio = 1;
    }
}

/* ---- a donde se apunta ---- */
static struct { int hay; Geo p; char t[28], loc[8]; int8_t utc; uint8_t zonas, con, cq, itu; } ob;
static void apunta(Geo p, const char *t, const Pa_Quien *q)
{
    memset(&ob, 0, sizeof ob);
    ob.hay = 1; ob.p = p;
    strncpy(ob.t, t, sizeof ob.t - 1u);
    geo_a_loc(p, ob.loc);
    if (q && q->sitio) { ob.utc = q->utc; ob.con = q->con; ob.cq = q->cq; ob.itu = q->itu; ob.zonas = 1; }
    if (!cfg.vista && cfg.zoom) { int x, y; if (!a_xy(p, &x, &y)) { cen = p; rehaz = 1; } }
    mr_cambio = 1;
}

/* ---- pintar ---- */
static uint32_t cl[11];
static char *hm(char *p, int m) { m = (m % 1440 + 1440) % 1440; p = P_n2(p, (uint32_t)m / 60u); *p++ = ':'; return P_n2(p, (uint32_t)m % 60u); }
static char *gr(char *p, int v) { return P_n(p, (uint32_t)v); }
static void bola(int x, int y, int r, uint32_t c) { for (int j = -r; j <= r; j++) { int w = 0; while ((w + 1) * (w + 1) + j * j <= r * r + r / 2) w++; L_caja(x - w, y + j, 2 * w + 1, 1, c); } }
static void camino(int largo)                            /* el arco, a pasos de 150 km */
{
    int km, az, x, y, px = -1, py = 0;
    geo_ruta(yo, ob.p, &km, &az);
    const int k = largo ? 40030 - km : km;
    const float z = (float)(largo ? (az + 180) % 360 : az);
    for (int d = 0, i = 0;; d += 150, i++) {
        if (d > k) d = k;
        const Geo g = geo_lejos(yo, z, (float)d);
        if (a_xy(g, &x, &y)) {
            const int dx = x - px;
            if (px >= 0 && dx < 200 && dx > -200 && (!largo || i % 4 < 2)) L_linea(px * 16, py * 16, x * 16, y * 16, largo ? 16 : 28, largo ? 0xC08040 : 0xFFF080);
            px = x; py = y;
        } else px = -1;
        if (d >= k) break;
    }
}
static char *dist(char *p, int km, int az) { p = P_n(p, (uint32_t)km); p = P_s(p, " km  "); return gr(p, az); }
static void pinta_info(void)
{
    char b[96], *p;
    int s, o, km = 0, az = 0;
    const int m0 = u_min;
    if (ob.hay && yo_hay) geo_ruta(yo, ob.p, &km, &az);
    const int H = cfg.vista ? 4 : MH + 2;
    if (!cfg.vista) {                                    /* tres renglones debajo del plano */
        L_caja(0, MH, LW, 42, CP);
        p = hm(b, m0); P_s(p, " UTC");
        L_dcha(476, H, b, 0, CC);
        if (!yo_hay) { L_txt(6, H + 13, T("Falta tu locator: MENU, MI LOCATOR", "Your grid is missing: MENU, MY GRID"), 0, CAM); return; }
        if (!ob.hay) {
            L_txt(6, H, T("Toca el mapa o BUSCAR", "Touch the map or FIND"), 0, CG);
            p = P_s(b, T("Aquí ", "Here ")); p = P_s(p, mi_grid);
            if (geo_orto(u_dia, yo, &s, &o)) { p = P_s(p, T(": el sol sale ", ": sunrise ")); p = hm(p, s); p = P_s(p, T(" y se pone ", ", sunset ")); p = hm(p, o); P_s(p, " UTC"); }
            L_txt(6, H + 13, b, 0, CT);
            if (leyendo) L_txt(6, H + 26, T("Leyendo tus contactos...", "Reading your contacts..."), 0, CG);
            else { p = P_n(b, resueltos); P_s(p, T(" contactos en el mapa", " contacts on the map")); L_txt(6, H + 26, b, 0, CG); }
            return;
        }
        p = P_s(b, ob.t); p = P_s(p, "  "); p = P_s(p, ob.loc);
        if (ob.zonas) { p = P_s(p, "  "); p = P_s(p, PA_CON[ob.con]); p = P_s(p, "  CQ "); p = P_n(p, ob.cq); p = P_s(p, "  ITU "); P_n(p, ob.itu); }
        L_txt(6, H, b, 0, CT);
        p = P_s(b, T("Corto: ", "Short: ")); p = dist(p, km, az);
        L_txt(6, H + 13, b, 0, 0xFFF080);
        p = P_s(b, T("Largo: ", "Long: ")); p = dist(p, 40030 - km, (az + 180) % 360);
        L_txt(170, H + 13, b, 0, 0xE0A060);
        b[0] = 0; p = b;
        if (ob.zonas) { p = P_s(p, T("Allí ", "There ")); p = hm(p, m0 + ob.utc * 15); p = P_s(p, "  "); }
        if (geo_orto(u_dia, ob.p, &s, &o)) { p = P_s(p, T("Sol ", "Sun ")); p = hm(p, s); *p++ = '-'; p = hm(p, o); } else p = P_s(p, s ? T("Siempre de día", "Always day") : T("Siempre de noche", "Always night"));
        p = P_s(p, T("    Aquí, sol ", "    Here, sun "));
        if (geo_orto(u_dia, yo, &s, &o)) { p = hm(p, s); *p++ = '-'; hm(p, o); } else P_s(p, "--");
        L_txt(6, H + 26, b, 0, CG);
        return;
    }
    const int X = 248;
    L_caja(241, 0, 239, 240, CP);
    p = hm(b, m0); P_s(p, " UTC");
    L_dcha(474, 6, b, 1, CC);
    if (!yo_hay) { L_txt(X, 60, T("Falta tu locator.", "Your grid is missing."), 1, CAM); L_txt(X, 82, T("Toca MENU, MI LOCATOR", "Touch MENU, MY GRID"), 0, CT); return; }
    P_s(P_s(b, T("Desde ", "From ")), mi_grid);
    L_txt(X, 6, b, 1, CG);
    if (!ob.hay) {
        L_txt(X, 60, T("Toca el mapa o BUSCAR", "Touch the map or FIND"), 1, CT);
        L_txt(X, 84, T("El centro eres tú. Arriba, el norte.", "You are the center. North is up."), 0, CG);
        L_txt(X, 100, T("Apunta la antena hacia el punto.", "Aim the antenna at the point."), 0, CG);
    } else {
        U_corta(b, ob.t, 224, 1);
        L_txt(X, 32, b, 1, CT);
        p = P_s(b, ob.loc);
        if (ob.zonas) { p = P_s(p, "  "); p = P_s(p, PA_CON[ob.con]); p = P_s(p, "  CQ "); p = P_n(p, ob.cq); p = P_s(p, "  ITU "); P_n(p, ob.itu); }
        L_txt(X, 52, b, 0, CG);
        L_redonda(246, 68, 112, 66, CP2, CF, 0x8A7A30); L_redonda(362, 68, 112, 66, CP2, CF, 0x705030);
        L_centro(246, 112, 71, T("CAMINO CORTO", "SHORT PATH"), 0, 0xFFF080); L_centro(362, 112, 71, T("CAMINO LARGO", "LONG PATH"), 0, 0xE0A060);
        P_s(gr(b, az), ""); L_centro(246, 112, 84, b, 4, CT); P_s(gr(b, (az + 180) % 360), ""); L_centro(362, 112, 84, b, 4, CT);
        P_s(P_n(b, (uint32_t)km), " km"); L_centro(246, 112, 118, b, 0, CG); P_s(P_n(b, 40030u - (uint32_t)km), " km"); L_centro(362, 112, 118, b, 0, CG);
        L_txt(X, 140, T("Allí", "There"), 1, CC);
        if (ob.zonas) { hm(b, m0 + ob.utc * 15); L_dcha(470, 140, b, 1, CT); L_dcha(424, 143, T("hora local", "local time"), 0, CG); }
        if (geo_orto(u_dia, ob.p, &s, &o)) { p = P_s(b, T("Sol: sale ", "Sun: rises ")); p = hm(p, s); p = P_s(p, T(", se pone ", ", sets ")); p = hm(p, o); P_s(p, " UTC"); } else P_s(b, s ? T("Siempre de día", "Always day") : T("Siempre de noche", "Always night"));
        L_txt(X, 160, b, 0, CG);
    }
    L_txt(X, 184, T("Aquí", "Here"), 1, CC);
    if (geo_orto(u_dia, yo, &s, &o)) { p = P_s(b, T("Sol: sale ", "Sun: rises ")); p = hm(p, s); p = P_s(p, T(", se pone ", ", sets ")); p = hm(p, o); P_s(p, " UTC"); } else P_s(b, "--");
    L_txt(X, 204, b, 0, CG);
    if (leyendo) P_s(b, T("Leyendo tus contactos...", "Reading your contacts...")); else P_s(P_n(b, resueltos), T(" contactos en el mapa", " contacts on the map"));
    L_txt(X, 222, b, 0, CG);
}
void App_Pinta(void)
{
    int x, y;
    char b[16];
    uint8_t lu[11];
    L_caja(0, 0, LW, LH, CF);
    for (int i = 0; i < 11; i++) lu[i] = L_color(0xFF000000u | cl[i]);
    if (hay_mapa == 1 + cfg.vista) for (int j = 0; j < (cfg.vista ? 240 : MH); j++) { const uint8_t *const m = mapa + j * LW; uint8_t *const d = lz + j * LW; for (int i = 0; i < (cfg.vista ? 240 : LW); i++) d[i] = lu[m[i]]; }
    if (hay_mapa == 1 + cfg.vista) {
        ly1 = cfg.vista ? 240 : MH;
        if (cfg.vista) {                                 /* la rosa y los circulos */
            for (int a = 0; a < 360; a += 30) { const float s = sinf((float)a * GEO_R), c = cosf((float)a * GEO_R); L_linea((int)((float)(XA * 16) + s * 16.f * (float)(RA - 6)), (int)((float)(YA * 16) - c * 16.f * (float)(RA - 6)), (int)((float)(XA * 16) + s * 16.f * (float)RA), (int)((float)(YA * 16) - c * 16.f * (float)RA), 20, 0xC0D0E0); }
            for (int r = 1; r <= 2; r++) for (int a = 0; a < 360; a += 3) L_punto(XA + (int)lroundf((float)(RA * r / 2) * sinf((float)a * GEO_R)), YA - (int)lroundf((float)(RA * r / 2) * cosf((float)a * GEO_R)), 0xC0D0E0, r == 2 ? 12 : 5);
            L_centro(XA - 10, 20, 8, "N", 0, CT); L_centro(XA - 10, 20, 219, "S", 0, CT); L_txt(222, YA - 6, "E", 0, CT); L_txt(9, YA - 6, T("O", "W"), 0, CT);
        }
        if (a_xy(sol, &x, &y)) { bola(x, y, 6, 0xFFD020); bola(x, y, 4, 0xFFF8C0); }
        for (uint32_t i = 0; i < n_pt; i++) if (pt[i].est == 1u && (!cfg.banda || pt[i].ban == cfg.banda) && a_xy(pt[i].p, &x, &y)) { L_caja(x - 2, y - 2, 5, 5, 0x101010); L_caja(x - 1, y - 1, 3, 3, pt[i].ban ? BN[pt[i].ban].c : 0xC0C0C0); }
        if (oyen || (sol_hay && !cfg.vista)) {
            char t[64], *p = t; uint32_t nv = 0; for (uint32_t i = 0; i < n_pt; i++) nv += !cfg.banda || pt[i].ban == cfg.banda;
            if (oyen == 2) p = P_n(P_s(p, T("ME OYEN: ", "HEARD BY: ")), nv); else if (oyen) p = P_s(p, oyen == 1 ? T("PREGUNTANDO...", "ASKING...") : T("SIN RESPUESTA", "NO ANSWER"));
            if (sol_hay && !cfg.vista) { if (oyen) p = P_s(p, "   "); Sol_Texto(p); }
            L_caja(2, 2, L_ancho(t, 0) + 10, 17, 0x101820); L_txt(7, 5, t, 0, oyen ? CAM : CC);
        }
        if (yo_hay && ob.hay) { camino(1); camino(0); }
        if (yo_hay && a_xy(yo, &x, &y)) { bola(x, y, 5, 0x101010); bola(x, y, 3, 0x40FF80); }
        if (ob.hay && a_xy(ob.p, &x, &y)) { bola(x, y, 6, 0x101010); bola(x, y, 4, 0xFF4040); bola(x, y, 2, 0xFFFFFF); }
        ly1 = LH;
    }
    pinta_info();
    Z_pon(0, 0, cfg.vista ? 240 : LW, cfg.vista ? 240 : MH, A_MAPA, 0);
    L_caja(0, 240, LW, 32, CF);
    U_boton(2, 242, 104, 28, T("BUSCAR", "FIND"), CC, A_BUSCA, 0);
    U_boton(110, 242, 104, 28, cfg.vista ? T("PLANO", "FLAT") : T("ANTENA", "AERIAL"), CT, A_VISTA, 0);
    P_s(P_n(P_s(b, "ZOOM "), cfg.vista ? cfg.zoom == 2u ? 4u : cfg.zoom + 1u : 1u << cfg.zoom), "");
    U_boton(218, 242, 84, 28, b, cfg.zoom ? CAM : CT, A_ZOOM, 0);
    U_boton(306, 242, 84, 28, cfg.banda ? BN[cfg.banda].n : T("BANDAS", "BANDS"), cfg.banda ? BN[cfg.banda].c : CT, A_BANDA, 0);
    U_boton(394, 242, 84, 28, "MENU", CT, A_MENU, 0);
}
static void colores(void) { Mr_Reserva(); }

/* ---- lo que se toca ---- */
static char texto[16];
static void toca_mapa(int x, int y)
{
    Geo g;
    int mejor = 150, cual = -1, a, b;
    if (!yo_hay && cfg.vista) return;
    for (uint32_t i = 0; i < n_pt; i++) if (pt[i].est == 1u && (!cfg.banda || pt[i].ban == cfg.banda) && a_xy(pt[i].p, &a, &b)) { const int d = (a - x) * (a - x) + (b - y) * (b - y); if (d < mejor) { mejor = d; cual = (int)i; } }
    if (cual >= 0) { Pa_Quien q; const int k = Pa_Busca(pt[cual].call, &q); if (!leyendo) Pa_Cierra(); apunta(pt[cual].p, pt[cual].call, k ? &q : 0); }
    else if (de_xy(x, y, &g)) apunta(g, tierra(g.la, g.lo) ? T("Tierra", "Land") : T("Mar", "Sea"), 0);
}
static void pon_yo(void) { yo_hay = geo_loc(mi_grid, &yo); if (!yo_hay) { yo.la = 40.5f; yo.lo = -3.f; } }
static void accion(int a)
{
    static char ro[180];
    char *p = ro;
    switch (a) {
    case A_BUSCA: texto[0] = 0; Te_Abre(TE_BUSCA, T("INDICATIVO, PREFIJO O LOCATOR", "CALLSIGN, PREFIX OR GRID"), texto, 12); break;
    case A_VISTA: cfg.vista ^= 1u; cfg.zoom = 0; cen.lo = 0; cen.la = 12.f; rehaz = 1; salva(); break;
    case A_ZOOM: cfg.zoom = (uint8_t)((cfg.zoom + 1u) % 3u); if (!cfg.vista) { if (cfg.zoom == 1u) cen = ob.hay ? ob.p : yo; else if (!cfg.zoom) { cen.lo = 0; cen.la = 12.f; } } rehaz = 1; salva(); break;
    case A_BANDA:                                        /* la siguiente que tenga alguno */
        for (uint32_t k = 0; k < N_BN; k++) { cfg.banda = (uint8_t)((cfg.banda + 1u) % N_BN); uint32_t i = 0; while (cfg.banda && i < n_pt && pt[i].ban != cfg.banda) i++; if (!cfg.banda || i < n_pt) break; }
        salva();
        break;
    case A_MENU: p = P_s(p, T("Quitar la marca|Mi locator|Mis contactos|", "Remove the mark|My grid|My contacts|")); if (oyen) *p++ = '*'; p = P_s(p, T("Quién me oye (Internet)|", "Who hears me (Internet)|")); p = P_s(p, idioma ? "Español|" : "English|"); P_s(p, T("Ayuda|Cerrar app", "Help|Close app")); Me_Abre(1, 270, 6, ro); break;
    default: return;
    }
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, x0, y0, mov;
    static Geo c0;
    static uint32_t u;
    int g;
    if (ev == EV_BAJA) { a0 = Z_busca(x, y, &g); x0 = x; y0 = y; c0 = cen; mov = 0; return; }
    if (!a0) return;
    if (a0 == A_MAPA && !cfg.vista) {                    /* el plano se arrastra */
        const int dx = x - x0, dy = y - y0;
        if (dx * dx + dy * dy > 100) mov = 1;
        if (mov && (ev == EV_SUBE || (o_y < 0 && ahora - u > 60u))) { u = ahora; cen.lo = gira(c0.lo - (float)dx * ESC[cfg.zoom]); cen.la = c0.la + (float)dy * ESC[cfg.zoom]; lim_cen(); rehaz = 1; }
    }
    if (ev != EV_SUBE) return;
    if (a0 == A_MAPA) { if (!mov) toca_mapa(x, y); } else if (Z_busca(x, y, &g) == a0) accion(a0);
    a0 = 0;
}
int App_Quiere(uint32_t k) { return k == IC_KEY_MULTI || k == IC_KEY_MENU || k == IC_KEY_MSCOPE; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_MULTI) { accion(A_BUSCA); return 1; }
    if (k == IC_KEY_MENU) { accion(A_MENU); return 1; }
    if (k == IC_KEY_MSCOPE) { accion(A_VISTA); return 1; }
    if (k == IC_KEY_EXIT && ob.hay) { ob.hay = 0; mr_cambio = 1; return 1; }
    return 0;
}
void App_Mando(int c, int d) { (void)c; (void)d; }
const char *App_Pista(int id, const char *t, uint32_t *c)
{
    static char u[16], r[28];
    if (id != TE_BUSCA) return 0;
    if (strcmp(u, t)) {
        Pa_Quien q; Geo g; char m[16];
        strcpy(u, t); r[0] = 0;
        uint32_t i = 0;
        for (; t[i]; i++) m[i] = (char)(t[i] >= 'a' && t[i] <= 'z' ? t[i] - 32 : t[i]);
        m[i] = 0;
        if (geo_loc(m, &g)) P_s(r, "Locator"); else if (m[0] && Pa_Busca(m, &q)) P_s(r, q.nombre);
        if (!leyendo) Pa_Cierra();
    }
    *c = CC;
    return r[0] ? r : 0;
}
void App_Texto(int id, int ok)
{
    Geo g; Pa_Quien q;
    if (!ok) return;
    for (char *p = texto; *p; p++) if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32);
    if (id == TE_LOC) {
        if (!geo_loc(texto, &g)) { To_Pon(T("ESE LOCATOR NO VALE", "THAT GRID IS NOT VALID")); return; }
        texto[4] = 0; strcpy(mi_grid, texto); Dat_Guarda(); pon_yo(); rehaz = 1;
        return;
    }
    if (!texto[0]) return;
    if (geo_loc(texto, &g)) { apunta(g, "Locator", 0); return; }
    const int k = Pa_Busca(texto, &q);
    if (!leyendo) Pa_Cierra();
    if (!k || !q.sitio) { To_Pon(T("NO SÉ DE DÓNDE ES", "UNKNOWN PLACE")); return; }
    char t[48], *p = P_s(t, texto);
    *p++ = ' '; P_s(p, q.nombre);
    apunta(q.p, t, &q);
}
void App_Dialogo(int id, int b) { (void)id; (void)b; }
void App_Menu(int id, int i)
{
    (void)id;
    if (i == 0) ob.hay = 0;
    if (i == 1) { strcpy(texto, mi_grid); Te_Abre(TE_LOC, T("MI LOCATOR: 4 LETRAS", "MY GRID: 4 CHARACTERS"), texto, 4); }
    if (i == 2) { oyen = 0; leyendo = 1; }
    if (i == 3) {
        if (red_hay != RED_BIEN) To_Pon(T("HACE FALTA INTERNET (LINCE WEB)", "INTERNET NEEDED (LINCE WEB)"));
        else if (!mi_call[0]) To_Pon(T("PON TU INDICATIVO EN OTRA APP: FT8, LOGBOOK...", "SET YOUR CALLSIGN IN ANOTHER APP: FT8, LOGBOOK..."));
        else { if (leyendo) Adi_Cierra(); leyendo = 0; n_pt = 0; oyen = 1; oyen_ms = 0; }
    }
    if (i == 4) { idioma = !idioma; Dat_Guarda(); }
    if (i == 5) Ma_Ayuda(99);
    if (i == 6) Mr_Cierra();
}
int App_Empieza(void)
{
    static const uint32_t MA[5] = { 0x2C6C9C, 0x3A6284, 0x2A4460, 0x182C44, 0x0E1C2E }, TI[5] = { 0x6CA050, 0x9A8C50, 0x5C5C3C, 0x34402C, 0x202C20 };
    ti = ic_alloc(32400); mapa = ic_alloc(LW * 240); obra = ic_alloc(LW * 240); pt = ic_alloc(N_PT * sizeof *pt);
    pk = ic_alloc(PSK_N + 4u);
    if (!ti || !mapa || !obra || !pt || !pk) return 0;
    memset(ti, 0, 32400);
    memset(mapa, 0, LW * 240);
    desenrolla();
    cl[0] = CF;
    for (int i = 0; i < 5; i++) { cl[1 + 2 * i] = MA[i]; cl[2 + 2 * i] = TI[i]; }
    mr_colores = colores;
    return 1;
}
void App_Abre(void)
{
    int ok = 0;
    const int f = ic_file_open(SET, 0);
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u && cfg.vista < 2u && cfg.zoom < 3u && cfg.banda < N_BN; ic_file_close(f); }
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; }
    cfg.zoom = 0; cen.lo = 0; cen.la = 12.f;
    hora(); pon_yo();
    Red_Empieza(); oyen = 0; ob.hay = 0; hay_mapa = 0; o_y = -1; rehaz = 1; leyendo = 1;
}
void App_Cierra(void) { Adi_Cierra(); Pa_Cierra(); leyendo = 0; oyen = 0; Red_Fuera(); }
void App_Para(void) {}
void App_Tick(uint32_t ms, int abierta) { (void)ms; (void)abierta; }
void App_Paso(void)
{
    static int m = -1;
    hora();
    if (u_min != m) { m = u_min; rehaz = 1; mr_cambio = 1; }
    obra_paso(); oyen_paso();
    if (leyendo && o_y < 0 && !Mr_Encima()) log_paso();
}
