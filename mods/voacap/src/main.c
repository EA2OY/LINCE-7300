/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: VOACAP, mapa dia/noche y prediccion de propagacion HF por pais (ohb.hamclock.app) */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/red.h"
extern uint32_t sol_hay, sol_sfi;
void Sol_Paso(void);
#include "../../comun/paises.h"
#define MUNDO_TIERRA
#include "../../comun/mundo.h"
#include "../../ft8/src/cty.h"
#include "voa_proto.h"
#include "ayuda_txt.h"

const char App_marca[] = "voacap.listo";
static const char SET[] = "C:\\IC-705\\VOACAP.SET";
enum { A_BUSCA = 1, A_EST, A_24H, A_ZOOM, A_CAMINO, A_MENU, A_MAPA, A_BANDA, A_HORA };
enum { TE_BUSCA = 1, TE_GRID };
enum { ME_MAIN = 1, ME_EST, ME_POT, ME_ANT, ME_MODO };
enum { VOA_NADA = 0, VOA_PIDE, VOA_BIEN, VOA_SIN_RED, VOA_FALLO };
#define MH 176                                           /* filas del mapa plano */
#define VOA_BUF_N 2048u

static struct {
    uint32_t ver;
    char grid[8];
    uint8_t pot, ant, modo, largo, zoom, pad[3];
} cfg;

static void salva(void)
{
    ic_file_delete(SET);
    const int f = ic_file_open(SET, 1);
    if (f >= 0) {
        ic_file_write(f, &cfg, sizeof cfg);
        ic_file_close(f);
    }
}

/* ---- la hora UTC ---- */
static int u_ano = 2026, u_mes = 1, u_min, u_dia = 1, u_h;
static void hora(void)
{
    static const uint8_t DM[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    struct ic_clock c;
    ic_clock(&c);
    int y = c.year >= 2000u ? (int)c.year : 2026;
    int mo = (c.month >= 1u && c.month <= 12u) ? (int)c.month : 1;
    int da = (c.day >= 1u && c.day <= 31u) ? (int)c.day : 1;
    int h = (int)c.hour - (int)mi_utc;
    if (h < 0) {
        h += 24;
        if (--da < 1) {
            if (--mo < 1) { mo = 12; y--; }
            da = DM[mo - 1] + (mo == 2 && y % 4 == 0);
        }
    } else if (h > 23) {
        h -= 24;
        const int dm = DM[mo - 1] + (mo == 2 && y % 4 == 0);
        if (++da > dm) {
            da = 1;
            if (++mo > 12) { mo = 1; y++; }
        }
    }
    u_ano = y; u_mes = mo; u_h = h;
    u_dia = geo_dia(y, mo, da);
    u_min = h * 60 + (c.min < 60u ? (int)c.min : 0);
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

/* ---- entidades DXCC (cruce CTY.BIN + PAISES) ---- */
typedef struct { Geo p; char nombre[CTY_NAME]; int8_t utc; uint8_t con, cq, itu; } Ent;
static Ent *ent;
static uint32_t n_ent;
static int ent_f = -1;
static int ent_lee(void *c, uint32_t en, void *b, uint32_t n)
{
    (void)c;
    return !(ent_f >= 0 && ic_file_seek(ent_f, en) >= 0 && ic_file_read(ent_f, b, n) == (int)n);
}
static void carga_entidades(void)
{
    static struct cty ct;
    if (n_ent) return;
    ent_f = ic_file_open("C:\\IC-705\\FT8\\CTY.BIN", 0);
    if (ent_f >= 0) {
        if (cty_open(&ct, ent_lee, 0)) {
            for (uint32_t e = 0; e < ct.n_ent && n_ent < N_PAIS; e++) {
                char nom[CTY_NAME];
                if (!cty_name(&ct, e, nom)) continue;
                uint32_t h = 2166136261u, a = 0, b = N_PAIS;
                for (const char *s = nom; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
                while (a < b) { const uint32_t m = (a + b) / 2u; if (PAISES[m].h < h) a = m + 1u; else b = m; }
                if (a < N_PAIS && PAISES[a].h == h) {
                    Ent *const d = &ent[n_ent++];
                    d->p.la = (float)PAISES[a].la / 100.f;
                    d->p.lo = (float)PAISES[a].lo / 100.f;
                    strcpy(d->nombre, nom);
                    d->utc = PAISES[a].utc; d->con = PAISES[a].con; d->cq = PAISES[a].cq; d->itu = PAISES[a].itu;
                }
            }
        }
        ic_file_close(ent_f);
        ent_f = -1;
    }
    if (!n_ent) {
        for (uint32_t i = 0; i < N_PAIS; i++) {
            Ent *const d = &ent[n_ent++];
            d->p.la = (float)PAISES[i].la / 100.f;
            d->p.lo = (float)PAISES[i].lo / 100.f;
            geo_a_loc(d->p, d->nombre);
            d->utc = PAISES[i].utc; d->con = PAISES[i].con; d->cq = PAISES[i].cq; d->itu = PAISES[i].itu;
        }
    }
    ic_log_u32("voacap.ent", n_ent);
}

/* ---- mapa plano dia/noche ---- */
static uint8_t *mapa, *obra;
static int o_y = -1, rehaz, hay_mapa;
static Geo yo, sol, cen;
static int yo_hay;
static const float ESC[3] = { .75f, .375f, .1875f };
static int luz(float s) { return s > .1045f ? 0 : s > -.0145f ? 1 : s > -.1045f ? 2 : s > -.2079f ? 3 : 4; }
static void lim_cen(void)
{
    const float m = 90.f - ESC[cfg.zoom] * (float)(MH / 2);
    const float n = m > 12.f ? m : 12.f;
    if (cen.la > n) cen.la = n;
    if (cen.la < -n) cen.la = -n;
    cen.lo = gira(cen.lo);
}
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
static void obra_paso(void)
{
    if (rehaz) { rehaz = 0; o_y = 0; sol = geo_sol(u_dia, (float)u_min / 60.f); lim_cen(); }
    if (o_y < 0) return;
    for (int n = 0; n < 40 && o_y < MH; n++, o_y++) fila_plana(o_y);
    if (o_y < MH) return;
    o_y = -1;
    uint8_t *const m = mapa; mapa = obra; obra = m;
    hay_mapa = 1;
    mr_cambio = 1;
}
static int a_xy(Geo g, int *x, int *y)
{
    *x = 240 + (int)lroundf(gira(g.lo - cen.lo) / ESC[cfg.zoom]);
    *y = MH / 2 + (int)lroundf((cen.la - g.la) / ESC[cfg.zoom]);
    return *x >= 0 && *x < LW && *y >= 0 && *y < MH;
}
static int de_xy(int x, int y, Geo *g)
{
    g->la = cen.la - (float)(y - MH / 2) * ESC[cfg.zoom];
    g->lo = gira(cen.lo + (float)(x - 240) * ESC[cfg.zoom]);
    return y >= 0 && y < MH && g->la <= 90.f && g->la >= -90.f;
}

/* ---- destino y consulta VOACAP ---- */
static struct { int hay; Geo p; char t[28], loc[8]; int8_t utc; uint8_t zonas, con, cq, itu; } ob;
static uint8_t voa_rel[24][VOA_N_BAN];
static int voa_est, voa_ssn, vista_24h, voa_sel_h;
static uint32_t voa_gen, voa_gen_req, voa_quiero, voa_en_vuelo, voa_t0;
static uint8_t *voa_buf;

static void pide_voacap(void)
{
    voa_gen++;
    if (voa_en_vuelo) { Red_Para(); voa_en_vuelo = 0; }
    if (!ob.hay || !yo_hay) { voa_est = VOA_NADA; voa_quiero = 0; mr_cambio = 1; return; }
    voa_quiero = 1; voa_est = VOA_PIDE; voa_t0 = ahora | 1u; voa_sel_h = u_h;
    mr_cambio = 1;
}
static void quita_marca(void)
{
    ob.hay = 0;
    voa_gen++;
    if (voa_en_vuelo) { Red_Para(); voa_en_vuelo = 0; }
    voa_quiero = 0; voa_est = VOA_NADA; voa_ssn = 0;
    memset(voa_rel, 0, sizeof voa_rel);
    vista_24h = 0;
    mr_cambio = 1;
}
static void voa_fin(int e, uint32_t n)
{
    voa_en_vuelo = 0;
    if (voa_gen_req != voa_gen) return;
    voa_buf[n < VOA_BUF_N ? n : VOA_BUF_N - 1u] = 0;
    if (e != 200) {
        voa_est = red_hay == RED_BIEN ? VOA_FALLO : VOA_SIN_RED;
        ic_log_u32("voacap.http", (uint32_t)(e < 0 ? 0 : e));
    } else if (voa_parse((const char *)voa_buf, n, voa_rel, &voa_ssn)) {
        voa_est = VOA_BIEN;
        ic_log_u32("voacap.ok", (uint32_t)voa_ssn);
    } else {
        voa_est = VOA_FALLO;
        ic_log("voacap.mal");
    }
    mr_cambio = 1;
}
static void voa_paso(void)
{
    Red_Paso();
    if (red_hay != RED_BIEN) {
        if (voa_quiero || voa_en_vuelo) {
            if (red_hay == RED_SIN || !ic_red_state() || (int32_t)(ahora - voa_t0) > 2500) {
                if (voa_en_vuelo) { Red_Para(); voa_en_vuelo = 0; }
                voa_quiero = 0; voa_est = VOA_SIN_RED; mr_cambio = 1;
            }
        }
        return;
    }
    if (voa_quiero && !Red_Va()) {
        char u[RED_URL];
        int km = 0, az = 0;
        geo_ruta(yo, ob.p, &km, &az);
        const int az_ant = cfg.largo ? (az + 180) % 360 : az;
        if (voa_url(u, sizeof u, u_ano, u_mes, yo.la, yo.lo, ob.p.la, ob.p.lo, u_h, cfg.largo,
                VOA_POT_W[cfg.pot], VOA_MODO_ID[cfg.modo], VOA_ANT_ID[cfg.ant], az_ant)
            && Red_Pide(u, 0, voa_buf, VOA_BUF_N - 1u, voa_fin)) {
            voa_quiero = 0; voa_en_vuelo = 1; voa_gen_req = voa_gen; voa_est = VOA_PIDE;
            mr_cambio = 1;
        }
        return;
    }
    if (!voa_quiero && !voa_en_vuelo) Sol_Paso();
}

static void apunta(Geo p, const char *t, int zonas, int8_t utc, uint8_t con, uint8_t cq, uint8_t itu)
{
    memset(&ob, 0, sizeof ob);
    ob.hay = 1; ob.p = p;
    strncpy(ob.t, t, sizeof ob.t - 1u);
    geo_a_loc(p, ob.loc);
    if (zonas) { ob.utc = utc; ob.con = con; ob.cq = cq; ob.itu = itu; ob.zonas = 1; }
    if (cfg.zoom) { int x, y; if (!a_xy(p, &x, &y)) { cen = p; rehaz = 1; } }
    pide_voacap();
}

/* ---- colores y pintado ---- */
static uint32_t cl[11];
static const char *ant_nom(uint8_t a) { return idioma ? VOA_ANT_EN[a] : VOA_ANT_ES[a]; }
static uint32_t rel_color(uint8_t pct) { return pct >= 60u ? 0x28B858u : pct >= 30u ? 0xD8A820u : pct >= 10u ? 0xC86020u : 0x222C36u; }
static char *hm(char *p, int m) { m = (m % 1440 + 1440) % 1440; p = P_n2(p, (uint32_t)m / 60u); *p++ = ':'; return P_n2(p, (uint32_t)m % 60u); }
static void bola(int x, int y, int r, uint32_t c)
{
    for (int j = -r; j <= r; j++) {
        int w = 0;
        while ((w + 1) * (w + 1) + j * j <= r * r + r / 2) w++;
        L_caja(x - w, y + j, 2 * w + 1, 1, c);
    }
}
static void camino(int largo, int activo)
{
    int km, az, x, y, px = -1, py = 0;
    geo_ruta(yo, ob.p, &km, &az);
    const int k = largo ? 40030 - km : km;
    const float z = (float)(largo ? (az + 180) % 360 : az);
    const uint32_t col = largo ? 0xD88838u : 0xFFF080u;
    for (int d = 0, i = 0;; d += 150, i++) {
        if (d > k) d = k;
        const Geo g = geo_lejos(yo, z, (float)d);
        if (a_xy(g, &x, &y)) {
            const int dx = x - px;
            if (px >= 0 && dx < 200 && dx > -200 && (activo || i % 4 < 2))
                L_linea(px * 16, py * 16, x * 16, y * 16, activo ? 28 : 16, col);
            px = x; py = y;
        } else px = -1;
        if (d >= k) break;
    }
}
static void pinta_estado(char *b, uint32_t *col)
{
    *col = CG; b[0] = 0;
    if (!ob.hay) {
        if (red_hay != RED_BIEN) P_s(b, T("Sin Internet", "No Internet"));
        return;
    }
    if (voa_est == VOA_PIDE) { P_s(b, "VOACAP..."); *col = CAM; return; }
    if (voa_est == VOA_SIN_RED) { P_s(b, T("Sin Internet", "No Internet")); *col = CRO; return; }
    if (voa_est == VOA_FALLO) { P_s(b, T("Sin respuesta", "No answer")); *col = CRO; return; }
    if (voa_est != VOA_BIEN) return;
    int ba, pa, hm_b, bm, pm;
    voa_mejor(voa_rel, u_h, &ba, &pa, &hm_b, &bm, &pm);
    char *p = b;
    if (pa >= 10) {
        p = P_s(p, VOA_BANDAS[ba]); *p++ = ' ';
        p = P_n(p, (uint32_t)pa); p = P_s(p, "% ");
        P_s(p, pa >= 60 ? T("ALTA", "HIGH") : pa >= 30 ? T("MEDIA", "MED") : T("BAJA", "LOW"));
        *col = rel_color((uint8_t)pa);
    } else if (pm >= 10) {
        p = P_s(p, T("Ahora <10% - ", "Now <10% - "));
        p = P_n2(p, (uint32_t)hm_b); p = P_s(p, "Z ");
        p = P_s(p, VOA_BANDAS[bm]); *p++ = ' ';
        p = P_n(p, (uint32_t)pm); P_s(p, "%");
        *col = CAM;
    } else {
        P_s(b, T("Ahora <10% - Cerrada", "Now <10% - Closed"));
        *col = CG;
    }
}
static void pinta_mapa(void)
{
    int x, y;
    uint8_t lu[11];
    char b[96], c2[96], *p;
    for (int i = 0; i < 11; i++) lu[i] = L_color(0xFF000000u | cl[i]);
    if (hay_mapa) {
        for (int j = 0; j < MH; j++) {
            const uint8_t *const m = mapa + j * LW;
            uint8_t *const d = lz + j * LW;
            for (int i = 0; i < LW; i++) d[i] = lu[m[i]];
        }
        ly1 = MH;
        if (a_xy(sol, &x, &y)) { bola(x, y, 5, 0xFFD020); bola(x, y, 3, 0xFFF8C0); }
        for (uint32_t i = 0; i < n_ent; i++)
            if (a_xy(ent[i].p, &x, &y)) L_caja(x, y, 2, 2, 0x7A9AB8);
        if (yo_hay && ob.hay) {
            camino(!cfg.largo, 0);
            camino(cfg.largo, 1);
        }
        if (yo_hay && a_xy(yo, &x, &y)) { bola(x, y, 5, 0x101010); bola(x, y, 3, 0x40FF80); }
        if (ob.hay && a_xy(ob.p, &x, &y)) { bola(x, y, 6, 0x101010); bola(x, y, 4, 0xFF4040); bola(x, y, 2, 0xFFFFFF); }
        ly1 = LH;
    }
    Z_pon(0, 0, LW, MH, A_MAPA, 0);

    /* pastilla superior izquierda (clicable -> ESTACION) */
    if (yo_hay) {
        p = P_s(b, cfg.grid); p = P_s(p, " - ");
        p = P_n(p, VOA_POT_W[cfg.pot]); p = P_s(p, "W - ");
        p = P_s(p, ant_nom(cfg.ant)); p = P_s(p, " - ");
        p = P_s(p, VOA_MODO_NOM[cfg.modo]);
        if (cfg.largo) P_s(p, " LP");
    } else {
        P_s(b, T("Pon tu grilla", "Set your grid"));
    }
    U_corta(c2, b, 286, 0);
    const int wl = L_ancho(c2, 0) + 12;
    L_caja(3, 3, wl, 18, 0x101820);
    L_marco(3, 3, wl, 18, yo_hay ? 0x3A5068 : CAM);
    L_txt(9, 6, c2, 0, yo_hay ? CT : CAM);
    Z_pon(2, 2, wl + 4, 22, A_EST, 0);

    /* pastilla superior derecha: UTC + SFI o SSN */
    p = hm(b, u_min); p = P_s(p, " UTC");
    if (sol_hay) { p = P_s(p, " - SFI "); P_n(p, sol_sfi); }
    else if (voa_est == VOA_BIEN && voa_ssn > 0) { p = P_s(p, " - S="); P_n(p, (uint32_t)voa_ssn); }
    const int wr = L_ancho(b, 0) + 12;
    L_caja(477 - wr, 3, wr, 18, 0x101820);
    L_marco(477 - wr, 3, wr, 18, 0x3A5068);
    L_txt(483 - wr, 6, b, 0, CC);

    /* franja intermedia y = 176..193 */
    L_caja(0, MH, LW, 18, CP);
    uint32_t col_est = CG;
    pinta_estado(c2, &col_est);
    const int w_est = c2[0] ? L_ancho(c2, 0) + 14 : 0;
    if (c2[0]) L_dcha(474, MH + 3, c2, 0, col_est);

    if (!yo_hay) {
        L_txt(6, MH + 3, T("Falta tu grilla: toca ESTACIÓN", "Your grid is missing: touch STATION"), 0, CAM);
    } else if (!ob.hay) {
        L_txt(6, MH + 3, T("Toca un país en el mapa o BUSCAR", "Touch a country on the map or FIND"), 0, CG);
    } else {
        int km = 0, az = 0;
        geo_ruta(yo, ob.p, &km, &az);
        const int dk = cfg.largo ? 40030 - km : km;
        const int dz = cfg.largo ? (az + 180) % 360 : az;
        p = P_s(b, ob.t); p = P_s(p, " "); p = P_s(p, ob.loc);
        p = P_s(p, " - "); p = P_n(p, (uint32_t)dk); p = P_s(p, " km ");
        p = P_n(p, (uint32_t)dz);
        if (cfg.largo) P_s(p, " LP");
        const int max_l = 466 - w_est;
        U_corta(c2, b, max_l > 120 ? max_l : 120, 0);
        L_txt(6, MH + 3, c2, 0, CT);
    }

    /* 9 tarjetas de banda y = 194..239 */
    L_caja(0, 194, LW, 46, CF);
    for (int i = 0; i < (int)VOA_N_BAN; i++) {
        const int bx = 2 + i * 53, by = 196, bw = 51, bh = 42;
        const int hay = voa_est == VOA_BIEN;
        const uint8_t pct = hay ? voa_rel[u_h][i] : 0u;
        const uint32_t col = hay ? rel_color(pct) : 0x222C36u;
        const uint32_t bg = (hay && pct >= 10u) ? L_mezcla(CP, col, 6) : 0x222C36u;
        const uint32_t br = (hay && pct >= 10u) ? col : 0x303E4Cu;
        L_caja(bx, by, bw, bh, bg);
        L_marco(bx, by, bw, bh, br);
        L_centro(bx, bw, by + 3, VOA_BANDAS[i], 0, (hay && pct >= 10u) ? CT : CG);
        if (hay) {
            P_s(P_n(b, pct), "%");
            L_centro(bx, bw, by + 16, b, 1, pct >= 10u ? CT : CG);
            const int fw = (bw - 6) * (int)pct / 100;
            L_caja(bx + 3, by + 34, bw - 6, 5, 0x10161C);
            if (fw > 0) L_caja(bx + 3, by + 34, fw, 5, col);
        } else {
            L_centro(bx, bw, by + 16, "--", 1, CG);
            L_caja(bx + 3, by + 34, bw - 6, 5, 0x161E26);
        }
        Z_pon(bx, by, bw, bh, A_BANDA, i);
    }
}

static void pinta_24h(void)
{
    char b[96], c2[96], *p;
    L_caja(0, 0, LW, 240, CF);
    L_caja(0, 0, LW, 45, CP);
    L_caja(0, 45, LW, 1, CRA);

    /* cabecera linea 1: ruta y hora */
    p = hm(b, u_min); P_s(p, " UTC");
    L_dcha(474, 4, b, 1, CC);
    if (yo_hay && ob.hay) {
        int km = 0, az = 0;
        geo_ruta(yo, ob.p, &km, &az);
        const int dk = cfg.largo ? 40030 - km : km;
        const int dz = cfg.largo ? (az + 180) % 360 : az;
        p = P_s(b, cfg.grid); p = P_s(p, " -> "); p = P_s(p, ob.t);
        p = P_s(p, "  "); p = P_n(p, (uint32_t)dk); p = P_s(p, " km  ");
        p = P_n(p, (uint32_t)dz); p = P_s(p, "  ");
        P_s(p, cfg.largo ? T("Largo", "Long") : T("Corto", "Short"));
        U_corta(c2, b, 370, 1);
        L_txt(6, 4, c2, 1, CT);
    } else {
        L_txt(6, 4, T("Elige tu grilla y un país en el mapa", "Set your grid and pick a country on the map"), 1, CAM);
    }

    /* cabecera linea 2: equipo y mejor banda/hora */
    p = P_n(b, VOA_POT_W[cfg.pot]); p = P_s(p, "W - ");
    p = P_s(p, ant_nom(cfg.ant)); p = P_s(p, " - ");
    p = P_s(p, VOA_MODO_NOM[cfg.modo]);
    if (voa_est == VOA_BIEN && voa_ssn > 0) { p = P_s(p, " - S="); P_n(p, (uint32_t)voa_ssn); }
    L_txt(6, 26, b, 0, CG);

    if (voa_est == VOA_BIEN) {
        int ba, pa, hm_b, bm, pm;
        voa_mejor(voa_rel, u_h, &ba, &pa, &hm_b, &bm, &pm);
        p = P_s(b, T("Ahora: ", "Now: "));
        p = P_s(p, VOA_BANDAS[ba]); *p++ = ' '; p = P_n(p, (uint32_t)pa);
        p = P_s(p, T("%  Mejor: ", "%  Best: "));
        p = P_n2(p, (uint32_t)hm_b); p = P_s(p, "Z ");
        p = P_s(p, VOA_BANDAS[bm]); *p++ = ' '; p = P_n(p, (uint32_t)pm); P_s(p, "%");
        L_dcha(474, 26, b, 0, pm >= 60 ? CV : pm >= 30 ? CAM : CT);
    } else {
        uint32_t ce = CG;
        pinta_estado(c2, &ce);
        if (c2[0]) L_dcha(474, 26, c2, 0, ce);
    }

    /* matriz 9 x 24 */
    const int X0 = 36, CW = 17, Y0 = 62, RH = 17;
    const int sel = ((voa_sel_h % 24) + 24) % 24;
    for (int h = 0; h < 24; h++) {
        const int cx = X0 + h * CW;
        if (h == u_h) L_caja(cx + 2, 47, CW - 4, 2, CC);
        if ((h & 1) == 0) {
            P_n2(b, (uint32_t)h);
            L_centro(cx, CW, 49, b, 0, h == sel ? CT : h == u_h ? CC : CG);
        }
        Z_pon(cx, 46, CW, 170, A_HORA, h);
    }
    if (sel & 1) {                                       /* si la seleccionada es impar, dibuja su numero encima */
        const int cx = X0 + sel * CW;
        P_n2(b, (uint32_t)sel);
        L_caja(cx - 1, 48, CW + 2, 13, 0x223446);
        L_centro(cx, CW, 49, b, 0, CT);
    }
    for (int bi = 0; bi < (int)VOA_N_BAN; bi++) {
        const int ry = Y0 + bi * RH;
        L_dcha(32, ry + 2, VOA_BANDAS[bi], 0, CT);
        for (int h = 0; h < 24; h++) {
            const int cx = X0 + h * CW;
            const uint32_t col = voa_est == VOA_BIEN ? rel_color(voa_rel[h][bi]) : 0x161E26u;
            L_caja(cx + 1, ry + 1, CW - 2, RH - 2, col);
        }
        if (voa_est == VOA_BIEN) {
            const uint8_t pct = voa_rel[sel][bi];
            P_s(P_n(b, pct), "%");
            L_dcha(477, ry + 2, b, 0, pct >= 10u ? rel_color(pct) : CG);
        } else {
            L_dcha(477, ry + 2, "--", 0, CG);
        }
    }
    L_marco(X0 + sel * CW, Y0, CW, 9 * RH, 0xFFFFFF);

    /* pie de la matriz y = 218..239 */
    L_caja(0, 218, LW, 22, CP);
    p = P_s(b, T("Hora ", "Hour ")); p = P_n2(p, (uint32_t)sel); p = P_s(p, " UTC");
    if (sel == u_h) p = P_s(p, T(" (ahora)", " (now)"));
    if (voa_est == VOA_BIEN) {
        int ba, pa;
        voa_mejor(voa_rel, sel, &ba, &pa, 0, 0, 0);
        p = P_s(p, T(" - Mejor: ", " - Best: "));
        p = P_s(p, VOA_BANDAS[ba]); *p++ = ' '; p = P_n(p, (uint32_t)pa); P_s(p, "%");
    }
    L_txt(6, 223, b, 0, CT);

    /* leyenda de colores a la derecha */
    static const uint32_t LC[4] = { 0x28B858u, 0xD8A820u, 0xC86020u, 0x222C36u };
    static const char *const LT[4] = { "60+", "30+", "10+", "<10" };
    int lx = 310;
    for (int i = 0; i < 4; i++) {
        L_caja(lx, 225, 8, 8, LC[i]);
        L_marco(lx, 225, 8, 8, CRA);
        lx = L_txt(lx + 11, 223, LT[i], 0, CG) + 8;
    }
}

void App_Pinta(void)
{
    char b[16];
    L_caja(0, 0, LW, LH, CF);
    if (vista_24h) pinta_24h(); else pinta_mapa();

    /* barra inferior de 5 botones y = 240..271 */
    L_caja(0, 240, LW, 32, CF);
    U_boton(2, 242, 92, 28, T("BUSCAR", "FIND"), CC, A_BUSCA, 0);
    U_boton(98, 242, 104, 28, T("ESTACIÓN", "STATION"), yo_hay ? CT : CAM, A_EST, 0);
    U_boton(206, 242, 102, 28, vista_24h ? T("MAPA", "MAP") : T("24 HORAS", "24 HOURS"),
        vista_24h ? CC : (voa_est == VOA_BIEN ? CV : CT), A_24H, 0);
    if (vista_24h) {
        U_boton(312, 242, 88, 28, cfg.largo ? T("LARGO", "LONG") : T("CORTO", "SHORT"), cfg.largo ? CAM : CT, A_CAMINO, 0);
    } else {
        P_n(P_s(b, "ZOOM "), 1u << cfg.zoom);
        U_boton(312, 242, 88, 28, b, cfg.zoom ? CAM : CT, A_ZOOM, 0);
    }
    U_boton(404, 242, 74, 28, "MENU", CT, A_MENU, 0);
}
static void colores(void) { Mr_Reserva(); }

/* ---- interaccion ---- */
static char texto[16];
static void pon_yo(void)
{
    yo_hay = cfg.grid[0] ? geo_loc(cfg.grid, &yo) : 0;
    if (!yo_hay && mi_grid[0]) {
        yo_hay = geo_loc(mi_grid, &yo);
        if (yo_hay) strncpy(cfg.grid, mi_grid, sizeof cfg.grid - 1u);
    }
    if (!yo_hay) { yo.la = 40.5f; yo.lo = -3.f; }
}
static void toca_mapa(int x, int y)
{
    Geo g;
    if (!de_xy(x, y, &g)) return;
    int mejor_d = 99999, mejor_i = -1;
    for (uint32_t i = 0; i < n_ent; i++) {
        int km, az;
        geo_ruta(g, ent[i].p, &km, &az);
        if (km < mejor_d) { mejor_d = km; mejor_i = (int)i; }
    }
    const int lim = tierra(g.la, g.lo) ? 2500 : 1500;
    if (mejor_i >= 0 && mejor_d <= lim) {
        const Ent *const e = &ent[mejor_i];
        apunta(e->p, e->nombre, 1, e->utc, e->con, e->cq, e->itu);
    } else {
        apunta(g, T("Mar", "Sea"), 0, 0, 0, 0, 0);
    }
}
static void abre_menu_est(void)
{
    static char ro[220];
    char *p = ro;
    p = P_s(p, T("Grilla: ", "Grid: ")); p = P_s(p, cfg.grid[0] ? cfg.grid : "--"); *p++ = '|';
    p = P_s(p, T("Potencia: ", "Power: ")); p = P_n(p, VOA_POT_W[cfg.pot]); p = P_s(p, " W|");
    p = P_s(p, T("Antena: ", "Antenna: ")); p = P_s(p, ant_nom(cfg.ant)); *p++ = '|';
    p = P_s(p, T("Modo: ", "Mode: ")); p = P_s(p, VOA_MODO_NOM[cfg.modo]); *p++ = '|';
    p = P_s(p, T("Camino: ", "Path: ")); P_s(p, cfg.largo ? T("Largo", "Long") : T("Corto", "Short"));
    Me_Abre(ME_EST, 80, 60, ro);
}
static void accion(int a)
{
    static char ro[180];
    char *p = ro;
    switch (a) {
    case A_BUSCA:
        texto[0] = 0;
        Te_Abre(TE_BUSCA, T("INDICATIVO, PREFIJO O LOCATOR", "CALLSIGN, PREFIX OR GRID"), texto, 12);
        break;
    case A_EST:
        abre_menu_est();
        break;
    case A_24H:
        vista_24h ^= 1;
        if (vista_24h) voa_sel_h = u_h;
        break;
    case A_ZOOM:
        cfg.zoom = (uint8_t)((cfg.zoom + 1u) % 3u);
        if (cfg.zoom == 1u) cen = ob.hay ? ob.p : yo;
        else if (!cfg.zoom) { cen.lo = 0; cen.la = 12.f; }
        rehaz = 1;
        salva();
        break;
    case A_CAMINO:
        cfg.largo ^= 1u;
        salva();
        if (ob.hay) pide_voacap();
        break;
    case A_MENU:
        p = P_s(p, T("Repetir consulta|", "Retry forecast|"));
        if (cfg.largo) *p++ = '*';
        p = P_s(p, T("Camino largo|", "Long path|"));
        p = P_s(p, T("Quitar marca|", "Remove mark|"));
        p = P_s(p, idioma ? "Español|" : "English|");
        P_s(p, T("Ayuda|Cerrar app", "Help|Close app"));
        Me_Abre(ME_MAIN, 270, 30, ro);
        break;
    default: return;
    }
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0, x0, y0, mov;
    static Geo c0;
    static uint32_t u;
    int g = 0;
    if (ev == EV_BAJA) { a0 = Z_busca(x, y, &g0); x0 = x; y0 = y; c0 = cen; mov = 0; return; }
    if (!a0) return;
    if (a0 == A_MAPA && !vista_24h) {
        const int dx = x - x0, dy = y - y0;
        if (dx * dx + dy * dy > 100) mov = 1;
        if (mov && (ev == EV_SUBE || (o_y < 0 && ahora - u > 60u))) {
            u = ahora;
            cen.lo = gira(c0.lo - (float)dx * ESC[cfg.zoom]);
            cen.la = c0.la + (float)dy * ESC[cfg.zoom];
            lim_cen(); rehaz = 1;
        }
    }
    if (ev != EV_SUBE) return;
    if (a0 == A_MAPA) {
        if (!mov) toca_mapa(x, y);
    } else if (Z_busca(x, y, &g) == a0) {
        if (a0 == A_HORA) { voa_sel_h = g0; mr_cambio = 1; }
        else if (a0 == A_BANDA) { vista_24h = 1; voa_sel_h = u_h; mr_cambio = 1; }
        else accion(a0);
    }
    a0 = 0;
}
int App_Quiere(uint32_t k) { return k == IC_KEY_MULTI || k == IC_KEY_MENU || k == IC_KEY_MSCOPE; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_MULTI) { accion(A_BUSCA); return 1; }
    if (k == IC_KEY_MENU) { accion(A_MENU); return 1; }
    if (k == IC_KEY_MSCOPE) { accion(A_24H); return 1; }
    if (k == IC_KEY_EXIT) {
        if (vista_24h) { vista_24h = 0; mr_cambio = 1; return 1; }
        if (ob.hay) { quita_marca(); return 1; }
    }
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
        for (; t[i] && i + 1u < sizeof m; i++) m[i] = (char)(t[i] >= 'a' && t[i] <= 'z' ? t[i] - 32 : t[i]);
        m[i] = 0;
        if (geo_loc(m, &g)) P_s(r, "Locator");
        else if (m[0] && Pa_Busca(m, &q)) P_s(r, q.nombre);
        Pa_Cierra();
    }
    *c = CC;
    return r[0] ? r : 0;
}
void App_Texto(int id, int ok)
{
    Geo g; Pa_Quien q;
    if (!ok) return;
    for (char *p = texto; *p; p++) if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32);
    if (id == TE_GRID) {
        if (!geo_loc(texto, &g)) { To_Pon(T("ESA GRILLA NO VALE", "THAT GRID IS NOT VALID")); return; }
        strncpy(cfg.grid, texto, sizeof cfg.grid - 1u);
        cfg.grid[sizeof cfg.grid - 1u] = 0;
        salva();
        if (!mi_grid[0]) { memcpy(mi_grid, cfg.grid, 4); mi_grid[4] = 0; Dat_Guarda(); }
        pon_yo();
        rehaz = 1;
        if (ob.hay) pide_voacap();
        mr_cambio = 1;
        return;
    }
    if (!texto[0]) return;
    if (geo_loc(texto, &g)) { apunta(g, texto, 0, 0, 0, 0, 0); return; }
    const int k = Pa_Busca(texto, &q);
    Pa_Cierra();
    if (!k || !q.sitio) { To_Pon(T("NO SÉ DE DÓNDE ES", "UNKNOWN PLACE")); return; }
    apunta(q.p, q.nombre, 1, q.utc, q.con, q.cq, q.itu);
}
void App_Dialogo(int id, int b) { (void)id; (void)b; }
void App_Menu(int id, int i)
{
    static char ro[160];
    char *p = ro;
    if (i < 0) return;
    if (id == ME_MAIN) {
        if (i == 0) { if (ob.hay) pide_voacap(); else To_Pon(T("ELIGE UN PAÍS EN EL MAPA", "PICK A COUNTRY ON THE MAP")); }
        else if (i == 1) { cfg.largo ^= 1u; salva(); if (ob.hay) pide_voacap(); }
        else if (i == 2) quita_marca();
        else if (i == 3) { idioma = !idioma; Dat_Guarda(); }
        else if (i == 4) Ma_Ayuda(99);
        else if (i == 5) Mr_Cierra();
    } else if (id == ME_EST) {
        if (i == 0) {
            strcpy(texto, cfg.grid);
            Te_Abre(TE_GRID, T("MI GRILLA (4 O 6 CARACTERES)", "MY GRID (4 OR 6 CHARS)"), texto, 6);
        } else if (i == 1) {
            for (uint32_t k = 0; k < VOA_N_POT; k++) {
                if (k) *p++ = '|';
                if (k == cfg.pot) *p++ = '*';
                p = P_n(p, VOA_POT_W[k]); p = P_s(p, " W");
            }
            Me_Abre(ME_POT, 120, 12, ro);
        } else if (i == 2) {
            for (uint32_t k = 0; k < VOA_N_ANT; k++) {
                if (k) *p++ = '|';
                if (k == cfg.ant) *p++ = '*';
                p = P_s(p, ant_nom((uint8_t)k));
            }
            Me_Abre(ME_ANT, 120, 30, ro);
        } else if (i == 3) {
            for (uint32_t k = 0; k < VOA_N_MODO; k++) {
                if (k) *p++ = '|';
                if (k == cfg.modo) *p++ = '*';
                p = P_s(p, VOA_MODO_NOM[k]);
            }
            Me_Abre(ME_MODO, 120, 12, ro);
        } else if (i == 4) {
            cfg.largo ^= 1u;
            salva();
            if (ob.hay) pide_voacap();
        }
    } else if (id == ME_POT && i < (int)VOA_N_POT) {
        cfg.pot = (uint8_t)i; salva(); if (ob.hay) pide_voacap();
    } else if (id == ME_ANT && i < (int)VOA_N_ANT) {
        cfg.ant = (uint8_t)i; salva(); if (ob.hay) pide_voacap();
    } else if (id == ME_MODO && i < (int)VOA_N_MODO) {
        cfg.modo = (uint8_t)i; salva(); if (ob.hay) pide_voacap();
    }
    mr_cambio = 1;
}

int App_Empieza(void)
{
    static const uint32_t MA[5] = { 0x2C6C9C, 0x3A6284, 0x2A4460, 0x182C44, 0x0E1C2E };
    static const uint32_t TI[5] = { 0x6CA050, 0x9A8C50, 0x5C5C3C, 0x34402C, 0x202C20 };
    ti = ic_alloc(32400);
    mapa = ic_alloc(LW * MH);
    obra = ic_alloc(LW * MH);
    ent = ic_alloc(N_PAIS * sizeof *ent);
    voa_buf = ic_alloc(VOA_BUF_N);
    if (!ti || !mapa || !obra || !ent || !voa_buf) return 0;
    memset(ti, 0, 32400);
    memset(mapa, 0, LW * MH);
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
    if (f >= 0) {
        ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg
            && cfg.ver == 1u && cfg.pot < VOA_N_POT && cfg.ant < VOA_N_ANT
            && cfg.modo < VOA_N_MODO && cfg.largo < 2u && cfg.zoom < 3u;
        ic_file_close(f);
    }
    if (!ok) {
        memset(&cfg, 0, sizeof cfg);
        cfg.ver = 1u;
        cfg.pot = 4u;                                    /* 100 W por defecto */
    }
    cfg.grid[sizeof cfg.grid - 1u] = 0;
    cfg.zoom = 0; cen.lo = 0; cen.la = 12.f;
    hora();
    pon_yo();
    carga_entidades();
    Red_Empieza();
    quita_marca();
    hay_mapa = 0; o_y = -1; rehaz = 1;
}
void App_Cierra(void)
{
    Pa_Cierra();
    voa_en_vuelo = 0; voa_quiero = 0;
    Red_Fuera();
}
void App_Para(void) {}
void App_Tick(uint32_t ms, int abierta) { (void)ms; (void)abierta; }
void App_Paso(void)
{
    static int m = -1;
    hora();
    if (u_min != m) { m = u_min; rehaz = 1; mr_cambio = 1; }
    obra_paso();
    voa_paso();
}
