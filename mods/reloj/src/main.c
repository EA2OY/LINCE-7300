/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: RELOJ PATRON. Compara el reloj de la radio con CHU y WWV, y lo pone en hora con Internet si se pide (ponhora.c). No transmite */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/red.h"
extern uint32_t sol_hay;
void Sol_Paso(void);
char *Sol_Texto(char *p);
#include "../../comun/oir.h"
#include "../../comun/geo.h"
#include "../../comun/dial.h"
#include "horaria.h"
#include "ponhora.h"
#include "ayuda_txt.h"
const char App_marca[] = "reloj.listo";
enum { A_EST = 1, A_BORRA, A_MENU, A_PON };
enum { M_MENU = 1 };
static const struct { uint32_t hz; const char *n; } ES[7] = { { 3330000, "3330" }, { 7850000, "7850" }, { 14670000, "14670" }, { 5000000, "5000" }, { 10000000, "10000" }, { 15000000, "15000" }, { 20000000, "20000" } };

/* ---- el audio ---- */
#define NR 16384u
static int16_t ring[NR];
static volatile uint32_t rw; static uint32_t rr;
void App_Audio(const int16_t *x) { int16_t y[6]; uint32_t w = rw; Oir_8k(x, y); for (uint32_t i = 0; i < 6u; i++) ring[w++ % NR] = y[i]; rw = w; }

/* ---- el reloj de la radio, en muestras: la que habia al cambiar el segundo. Verlo tarde solo puede sumar: vale el menor ---- */
static uint32_t base_n, base_s; static int hay_base;     /* la muestra base_n es el segundo base_s del dia, por el reloj de la radio */
static struct ic_clock ck;
static uint32_t sdia(const struct ic_clock *c) { return c->hour * 3600u + c->min * 60u + c->sec; }
static void mira_reloj(void)
{
    static uint32_t v0, n0, m0, k0;
    const uint32_t w = rw;
    ic_clock(&ck);
    const uint32_t v = sdia(&ck);
    if (v >= 86400u) return;
    if (v != v0) {
        const int seguido = v == (v0 + 1u) % 86400u && w - n0 < 9600u;
        v0 = v; n0 = w;
        if (!seguido) { k0 = 0; hay_base = 0; return; }
        const uint32_t e = w - k0 * 8000u;               /* llevado al primero de la tanda */
        if (!k0 || (int32_t)(e - m0) < 0) m0 = e;
        base_n = m0 + k0 * 8000u; base_s = v; hay_base = 1;
        if (++k0 > 15u) k0 = 0;
    }
}

/* ---- lo que dicen las estaciones ---- */
typedef struct { int32_t ms; uint32_t cuando, tot; uint8_t est, s; } Medida;       /* tot: segundos UTC del dia; ms: lo que adelanta el reloj, sin los husos */
static Medida md[32]; static uint32_t n_md;              /* la ultima, delante */
static int32_t dif; static uint32_t seguro, tramas, v_est; static int32_t huso;   /* huso: medias horas */
static int hay_dif;
static uint16_t v_dia, v_ano; static uint32_t v_s, v_n;   /* la hora patron: la muestra v_n es el segundo v_s */
static uint32_t rw0;                                     /* la muestra 0 del decodificador */
static Geo yo; static int yo_hay;
static int viaje(uint32_t e)                             /* ms que tarda la onda en llegar */
{
    static const Geo P[4] = { { 0, 0 }, { 45.295f, -75.753f }, { 40.679f, -105.04f }, { 21.988f, -159.76f } };
    int km, az;
    if (!yo_hay) return 25;
    geo_ruta(yo, P[e], &km, &az);
    return km * 7 / 2000;                                /* con los saltos, un 5 % mas largo */
}
static void cuentas(void)
{
    /* vale una tanda: medidas de los ultimos 20 minutos que dicen lo mismo que la mas nueva, a menos de 60 ms */
    uint32_t n = 0, est = 0, mi = 0;
    int32_t s = 0;
    for (uint32_t i = 0; i < n_md; i++) {
        const int32_t d = md[i].ms - md[0].ms;
        if (ahora - md[i].cuando > 1200000u || d > 60 || d < -60) continue;
        n++; s += md[i].ms; est |= 1u << md[i].est;
        if (md[i].tot / 60u != md[0].tot / 60u) mi = 1;
    }
    hay_dif = n >= 1u;                                   /* cada medida sale ya de dos tramas que cuadran: con una sola no se dice nada */
    if (n) dif = s / (int32_t)n;
    seguro = !n ? 0 : n == 1u ? 45u : 50u + (n > 4u ? 10u : 0) + (mi ? 15u : 0);
    if (est & (est - 1u)) seguro += 25;
}
static void trama(const Trama_H *t)
{
    static uint32_t p_tot; static double p_n; static uint8_t p_est;
    const uint32_t tot = t->h * 3600u + t->m * 60u + t->s;
    tramas++; mr_cambio = 1;
    ic_log_u32("reloj.trama", tot);
    /* solo si sigue a otra de la misma estacion: los segundos que dice y las muestras tienen que cuadrar */
    const uint32_t ds = (tot + 86400u - p_tot) % 86400u;
    const double dn = t->n0 - p_n - (double)ds * 8000.;
    const int cuadra = p_est == t->est && ds && ds < 1200u && dn < 200. + ds * 2. && dn > -200. - ds * 2.;
    p_tot = tot; p_n = t->n0; p_est = t->est;
    if (!cuadra || !hay_base) return;
    const double n = t->n0 - (double)viaje(t->est) * 8.;
    const uint32_t nr = rw0 + (uint32_t)(int32_t)n;
    v_dia = t->dia; v_ano = t->ano; v_est = t->est; v_s = tot; v_n = nr;
    /* que hora era en la radio en esa muestra */
    int64_t d = (int64_t)base_s * 1000 + (int32_t)(nr - base_n) / 8 - (int64_t)tot * 1000;
    d = ((d % 86400000) + 86400000) % 86400000;
    const int32_t h = (int32_t)((d + 900000) / 1800000);
    huso = h > 24 ? h - 48 : h;
    const int32_t ms = (int32_t)(d - (int64_t)h * 1800000);
    if (n_md < 32u) n_md++;
    memmove(md + 1, md, (n_md - 1u) * sizeof *md);
    md[0] = (Medida){ ms, ahora, tot, t->est, t->s };
    cuentas();
    ic_log_u32("reloj.dif", (uint32_t)ms);
}
static void empieza(void) { rr = rw0 = rw; Ho_Empieza(trama); mr_cambio = 1; }
static void borra(void) { n_md = 0; hay_dif = 0; seguro = 0; v_est = 0; tramas = 0; empieza(); }

/* ---- la radio ---- */
static volatile int pon = -1;
void App_Tick(uint32_t t, int abierta)
{
    static uint32_t v;
    Dl_Tick(t);
    if (abierta) Ph_Tick(t);
    if (!abierta || pon < 0) return;
    ic_radio_mode(pon < 3 ? 1 : 2, 0);                   /* CHU en USB; WWV en AM, que en USB no pasan los 100 Hz */
    if (!ic_radio_tune(ES[pon].hz) || ++v > 100u) { pon = -1; v = 0; }
}

/* ---- pintar ---- */
static char *mil(char *p, int32_t ms)                    /* +0,42 s */
{
    const uint32_t a = (uint32_t)(ms < 0 ? -ms : ms);
    *p++ = ms < 0 ? '-' : '+'; *p = 0;
    if (a >= 60000u) { p = P_s(P_n(p, a / 60000u), " min "); return P_s(P_n(p, a / 1000u % 60u), " s"); }
    p = P_n(p, a / 1000u); *p++ = '.'; p = P_n2(p, a % 1000u / 10u); return P_s(p, " s");
}
static void hora_g(int x, int w, int y, uint32_t s, uint32_t c)      /* las cifras grandes no traen los dos puntos */
{
    char b[4];
    const int a = L_ancho("00", 2);
    x += (w - 3 * a - 32) / 2;
    for (int i = 0; i < 3; i++) { P_n2(b, i == 0 ? s / 3600u % 24u : i == 1 ? s / 60u % 60u : s % 60u); L_txt(x + i * (a + 16), y, b, 2, c); if (i) { L_caja(x + i * (a + 16) - 10, y + 7, 4, 4, c); L_caja(x + i * (a + 16) - 10, y + 15, 4, 4, c); } }
}
static const char *const NOM[4] = { "", "CHU", "WWV", "WWVH" };
void App_Pinta(void)
{
    char b[80], *p;
    int es = -1;
    L_caja(0, 0, LW, LH, CF);
    if (ph_ve) { Ph_Pinta(); return; }
    for (int i = 0; i < 7; i++) if (dl_hz + 1500u > ES[i].hz && dl_hz < ES[i].hz + 1500u) es = i;
    L_txt(6, 10, "CHU", 1, es >= 0 && es < 3 ? CV : CG); L_txt(222, 10, "WWV", 1, es > 2 ? CV : CG);
    for (int i = 0; i < 7; i++) { const int x = i < 3 ? 44 + i * 58 : 266 + (i - 3) * 53; if (i == es) U_fuerte(x, 3, i < 3 ? 55 : 51, 28, ES[i].n, CAZ, A_EST, i); else U_boton(x, 3, i < 3 ? 55 : 51, 28, ES[i].n, CT, A_EST, i); }
    /* las dos horas */
    L_redonda(2, 36, 236, 74, CP2, CP, CRA); L_redonda(242, 36, 236, 74, CP2, CP, CRA);
    L_txt(12, 42, T("HORA PATRÓN, UTC", "STANDARD TIME, UTC"), 0, CG); L_txt(252, 42, ic_red_clock(-1) == 3 ? T("HORA DE LAS APPS, DE INTERNET", "TIME OF THE APPS, INTERNET") : T("RELOJ DE LA RADIO", "RADIO CLOCK"), 0, CG);
    if (v_est) { hora_g(2, 236, 58, (v_s + (rw - v_n) / 8000u) % 86400u, CV); p = P_s(P_s(b, NOM[v_est]), T("   día ", "   day ")); p = P_n(p, v_dia); if (v_ano) p = P_n(P_s(p, T(" de ", " of ")), v_ano); L_centro(2, 236, 93, b, 0, CG); }
    else { L_centro(2, 236, 62, "-- : -- : --", 1, CG); L_centro(2, 236, 93, tramas ? T("falta otra trama igual", "one more frame needed") : T("sin señal todavía", "no signal yet"), 0, CG); }
    hora_g(242, 236, 58, sdia(&ck), CT);
    if (hay_dif) { p = P_s(b, "UTC "); *p++ = huso < 0 ? '-' : '+'; const uint32_t a = (uint32_t)(huso < 0 ? -huso : huso); p = P_n(p, a / 2u); if (a & 1u) p = P_s(p, ":30"); P_s(p, " h"); L_centro(242, 236, 93, b, 0, CG); }
    /* cuanto se va */
    L_redonda(2, 114, 476, 62, CP2, CP, CRA);
    if (hay_dif) {
        const int32_t a = dif < 0 ? -dif : dif;
        const uint32_t c = a <= 300 ? CV : a <= 1000 ? CAM : CRO;
        mil(b, dif); L_txt(12, 122, b, 1, c);
        L_txt(120, 122, a <= 100 ? T("El reloj va en hora", "The clock is right") : dif > 0 ? T("El reloj de la radio adelanta", "The radio clock is fast") : T("El reloj de la radio atrasa", "The radio clock is slow"), 1, c);
        L_txt(12, 142, a <= 300 ? T("Vale para FT8, FT4 y FT2.", "Good for FT8, FT4 and FT2.") : a <= 1000 ? T("Vale para FT8. Para FT4 y FT2, mejor ajustarlo.", "Good for FT8. For FT4 and FT2, set it better.") : T("Con Internet, toca PONER EN HORA. Si no, en los ajustes de la radio.", "With the Internet, touch SET CLOCK. If not, in the radio settings."), 0, CT);
    } else { L_txt(12, 122, T("Escuchando...", "Listening..."), 1, CT); L_txt(12, 142, es >= 0 && es < 3 ? T("CHU da la hora del segundo 31 al 39 de cada minuto.", "CHU sends the time from second 31 to 39 of every minute.") : es > 2 ? T("WWV tarda uno o dos minutos enteros.", "WWV takes one or two full minutes.") : T("Elige arriba una frecuencia. De noche, las bajas.", "Choose a frequency above. At night, the low ones."), 0, CG); }
    L_txt(12, 159, T("CONFIANZA", "CONFIDENCE"), 0, CG); L_caja(98, 160, 200, 9, CRA); L_caja(98, 160, (int)seguro * 2, 9, seguro >= 90u ? CV : seguro >= 50u ? CAM : CRO);
    L_txt(308, 159, seguro >= 75u ? seguro >= 90u ? T("dos estaciones de acuerdo", "two stations agree") : T("compárala con otra", "check with another one") : hay_dif ? T("deja que siga", "let it continue") : "", 0, CG);
    /* lo que se oye */
    L_txt(6, 184, T("Golpes", "Ticks"), 0, CG); { int g = (int)(ho_golpe * 8.f); if (g > 160) g = 160; L_caja(60, 186, 160, 8, CP2); L_caja(60, 186, g, 8, ho_fase >= 0 ? CV : CG); }
    p = P_s(b, T("Octetos CHU ", "CHU bytes ")); P_n(p, ho_chu_octetos); L_txt(240, 184, b, 0, CG);
    p = P_s(b, T("Tramas ", "Frames ")); P_n(p, tramas); L_dcha(474, 184, b, 0, tramas ? CV : CG);
    L_txt(6, 202, T("Código WWV", "WWV code"), 0, CG);
    for (uint32_t i = 0; i < 60u; i++) { const int v = ho_nb > i ? ho_bits[(ho_nb - 1u - i) % 60u] : -1, x = 474 - (int)i * 6; L_caja(x - 5, 200 + (v == 2 ? 0 : v == 1 ? 5 : 10), 4, v == 2 ? 15 : v == 1 ? 10 : 5, v < 0 ? CRA : v == 2 ? CAM : CC); }
    U_boton(2, 226, 104, 40, T("REINICIAR", "RESTART"), CT, A_BORRA, 0); U_boton(110, 226, 134, 40, T("PONER EN HORA", "SET CLOCK"), CV, A_PON, 0);
    p = P_n(b, dl_hz / 1000u); *p++ = '.'; p = P_n(p, dl_hz / 100u % 10u); P_s(P_s(p, "  "), Dl_Nombre()); L_centro(246, 132, sol_hay ? 228 : 238, b, 1, CC);
    if (sol_hay) { Sol_Texto(b); L_centro(246, 132, 250, b, 0, CAM); }
    U_boton(380, 226, 98, 40, "MENU", CT, A_MENU, 0);
}
static void menu(void) { static char m[80]; P_s(P_s(m, idioma ? "Español" : "English"), ic_red_clock(-1) & 1 ? T("|*Hora de Internet|Ayuda|Cerrar app", "|*Internet time|Help|Close app") : T("|Hora de Internet|Ayuda|Cerrar app", "|Internet time|Help|Close app")); Me_Abre(M_MENU, 300, 110, m); }
static void accion(int a, int g) { if (a >= PH_HUSO) { Ph_Toca(a, g); if (!ph_ve) { hay_base = 0; borra(); } return; } if (a == A_PON) Ph_Abre(); if (a == A_EST) { pon = g; empieza(); } if (a == A_BORRA) borra(); if (a == A_MENU) menu(); mr_cambio = 1; }
void App_Toque(int x, int y, int ev)
{
    static int a0, g0;
    int g;
    if (ev == EV_BAJA) a0 = Z_busca(x, y, &g0);
    if (ev == EV_SUBE) { if (a0 && Z_busca(x, y, &g) == a0 && g == g0) accion(a0, g0); a0 = 0; }
}
int App_Quiere(uint32_t k) { return k == IC_KEY_MENU; }
int App_Tecla(uint32_t k) { if (k == IC_KEY_MENU && !ph_ve) { menu(); return 1; } if (k == IC_KEY_EXIT && ph_ve) { accion(PH_VUELVE, 0); return 1; } return k == IC_KEY_MENU; }
void App_Mando(int c, int d) { (void)c; (void)d; }
const char *App_Pista(int id, const char *t, uint32_t *c) { (void)id; (void)t; (void)c; return 0; }
void App_Texto(int id, int ok) { (void)id; (void)ok; }
void App_Dialogo(int id, int b) { (void)id; (void)b; }
void App_Menu(int id, int i) { (void)id; if (i == 0) { idioma = !idioma; Dat_Guarda(); } if (i == 1) Red_Hora(!(ic_red_clock(-1) & 1)); if (i == 2) Ma_Ayuda(99); if (i == 3) Mr_Cierra(); mr_cambio = 1; }
int App_Empieza(void) { return 1; }
void App_Abre(void) { hay_base = 0; yo_hay = geo_loc(mi_grid, &yo); Ph_Cierra(); borra(); Red_Empieza(); }
void App_Cierra(void) { Red_Fuera(); }
void App_Para(void) { }
void App_Paso(void)
{
    static uint32_t u, f;
    mira_reloj();
    Red_Paso(); Sol_Paso(); Ph_Paso();
    if (dl_hz && (f > dl_hz + 1000u || dl_hz > f + 1000u)) { f = dl_hz; empieza(); }
    if (rw - rr > NR) empieza();                         /* se ha perdido audio: las muestras ya no cuadran */
    for (uint32_t k = 0; k < 10u && rw - rr >= 160u; k++) { int16_t x[160]; for (uint32_t i = 0; i < 160u; i++) x[i] = ring[rr++ % NR]; Ho_Mete(x, 160); }
    if (ahora - u > 250u) { u = ahora; mr_cambio = 1; }
}
