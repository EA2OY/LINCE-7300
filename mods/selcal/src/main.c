/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: SELCAL. Las llamadas selectivas de la aviacion en HF. No transmite */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/oir.h"
#include "../../comun/dial.h"
#include "../../comun/sonido.h"
#include "selcal.h"
#include "ayuda_txt.h"
const char App_marca[] = "selcal.listo";
static const char SET[] = "C:\\IC-705\\SELCAL.SET", TXT[] = "C:\\IC-705\\SELCAL.TXT", LOG[] = "C:\\IC-705\\LOG\\SELCAL.CSV";
enum { A_FREC = 1, A_SON, A_MENU, A_LISTA, A_BORRA };
enum { M_ZONA = 1, M_FREC, M_MENU, D_COD };
static struct { uint32_t ver; uint8_t son, x[3]; } cfg;
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }
#define NR 8192u
static int16_t ring[NR];
static volatile uint32_t rw; static uint32_t rr;
void App_Audio(const int16_t *x) { int16_t y[6]; uint32_t w = rw; Oir_8k(x, y); for (uint32_t i = 0; i < 6u; i++) ring[w++ % NR] = y[i]; rw = w; }

/* ---- las frecuencias ---- */
typedef struct { const char *es, *en; uint16_t f[8]; } Zona;
static const Zona ZO[] = {
    { "Atlántico Norte, A y C", "North Atlantic, A and C", { 3016, 5598, 8906, 13306, 2872, 5649, 8879, 11336 } },
    { "Atlántico Norte, B", "North Atlantic, B", { 2899, 5616, 8864, 13291 } },
    { "Atlántico Norte, D y F", "North Atlantic, D and F", { 2971, 4675, 8891, 11279, 3476, 6622, 8831 } },
    { "Atlántico Sur", "South Atlantic", { 3452, 6535, 8861, 13357, 5565, 11291, 13315, 17955 } },
    { "África", "Africa", { 3419, 5652, 8894, 13273, 3467, 5658, 8903, 13294 } },
    { "Caribe", "Caribbean", { 5550, 6577, 8846, 11396, 5520, 6586, 8918, 13297 } },
    { "Pacífico", "Pacific", { 3413, 5574, 6673, 8843, 10057, 13300 } },
    { "VOLMET (el tiempo)", "VOLMET (weather)", { 3413, 5505, 8957, 13264, 5450, 11253, 6604, 10051 } } };
static uint32_t zona;
static volatile uint32_t pon;

/* ---- lo oido ---- */
#define N_LG 60u
typedef struct { char c[5], nom[24]; uint8_t h, m, s, nuevo; uint16_t n; int8_t corr; uint32_t hz; } Llam;
static Llam lg[N_LG]; static uint32_t n_lg;              /* la ultima, delante */
static uint32_t aviso_t, apunta;
static void busca(const char *c, char nom[24])           /* SELCAL.TXT: "ABCD Nombre" o "AB-CD;Nombre", una por linea */
{
    static char b[2048];
    const int f = ic_file_open(TXT, 0);
    uint32_t k = 0, col = 0, igual = 1;
    int n;
    nom[0] = 0;
    if (f < 0) return;
    char cod[5] = "";
    while ((n = ic_file_read(f, b, sizeof b)) > 0) for (int i = 0; i < n; i++) {
        char q = b[i];
        if (q == '\n' || q == '\r') { if (igual && col == 5u && !strcmp(cod, c)) goto ya; col = 0; k = 0; igual = 1; continue; }
        if (col < 4u) { if (q == '-') continue; if (q >= 'a' && q <= 'z') q = (char)(q - 32); cod[col++] = q; cod[col] = 0; continue; }
        if (col == 4u) { if (q == ' ' || q == ';' || q == ',' || q == '\t') continue; col = 5; igual = !strcmp(cod, c); }
        if (igual && k < 23u) { nom[k++] = q; nom[k] = 0; }
    }
    if (!(igual && col == 5u && !strcmp(cod, c))) nom[0] = 0;
ya: ic_file_close(f);
}
static void codigo(const char *c, int corr)
{
    struct ic_clock t;
    Llam l;
    uint32_t i = 0;
    memset(&l, 0, sizeof l);
    while (i < n_lg && (strcmp(lg[i].c, c) || lg[i].hz / 1000u != dl_hz / 1000u)) i++;
    if (i < n_lg) l = lg[i]; else { if (n_lg < N_LG) n_lg++; i = n_lg - 1u; strcpy(l.c, c); busca(c, l.nom); }
    for (; i; i--) lg[i] = lg[i - 1u];
    ic_clock(&t);
    l.h = t.hour; l.m = t.min; l.s = t.sec; l.n++; l.corr = (int8_t)corr; l.hz = dl_hz;
    for (uint32_t k = 0; k < 4u; k++) if (strchr("TUVWXYZ123456789", c[k])) l.nuevo = 1;
    ic_bus_say(c);
    lg[0] = l; aviso_t = ahora | 1u; apunta = 1; mr_cambio = 1;
    static const Son_Nota N[] = { { 880, 110 }, { 0, 40 }, { 1320, 160 }, { 0, 0 } };
    if (cfg.son) { son_on = 1; Son_Notas(N, SON_SENO); }
    ic_log_u32("selcal.codigo", n_lg);
}
static void apuntalo(void)
{
    struct ic_clock t;
    char b[120], *p;
    int f = ic_file_open(LOG, 2);
    apunta = 0;
    if (f < 0) { ic_dir_make("C:\\IC-705\\LOG"); f = ic_file_open(LOG, 1); if (f >= 0) ic_file_write(f, "fecha,hora,kHz,codigo,nombre\r\n", 30); }
    if (f < 0) return;
    ic_clock(&t);
    p = P_n(b, t.year); *p++ = '-'; p = P_n2(p, t.month); *p++ = '-'; p = P_n2(p, t.day); *p++ = ',';
    p = P_n2(p, lg[0].h); *p++ = ':'; p = P_n2(p, lg[0].m); *p++ = ':'; p = P_n2(p, lg[0].s); *p++ = ',';
    p = P_n(p, lg[0].hz / 1000u); *p++ = ','; p = P_s(p, lg[0].c); *p++ = ','; p = P_s(p, lg[0].nom); p = P_s(p, "\r\n");
    ic_file_write(f, b, (uint32_t)(p - b)); ic_file_close(f);
}
void App_Tick(uint32_t t, int abierta)
{
    static uint32_t v;
    Dl_Tick(t); Son_Tick(t);
    if (!abierta || !pon) return;
    ic_radio_mode(1, 0);
    if (!ic_radio_tune(pon) || ++v > 100u) { pon = 0; v = 0; }
}

/* ---- pintar ---- */
static Lista li = { .alto = 156 };
static char *guion(char *p, const char *c) { *p++ = c[0]; *p++ = c[1]; *p++ = '-'; *p++ = c[2]; *p++ = c[3]; *p = 0; return p; }
void App_Pinta(void)
{
    char b[80], *p;
    const int av = aviso_t && ahora - aviso_t < 6000u;
    L_caja(0, 0, LW, LH, CF);
    li.total = (int)n_lg * 26;
    for (uint32_t i = 0; i < n_lg; i++) {
        const Llam *const l = &lg[i];
        const int y = 78 + (int)i * 26 - li.pos / 16;
        if (y < 53 || y > 234) continue;
        if (i & 1u) L_caja(0, y, 474, 26, CP);
        p = P_n2(b, l->h); *p++ = ':'; p = P_n2(p, l->m); *p++ = ':'; P_n2(p, l->s); L_txt(6, y + 7, b, 0, CG);
        guion(b, l->c); L_txt(70, y + 5, b, 1, i == 0 && av ? CV : CT);
        if (l->nuevo) L_txt(130, y + 7, "32", 0, CC);
        P_n(b, l->hz / 1000u); L_dcha(200, y + 7, b, 0, CAM);
        U_corta(b, l->nom, 210, 0); L_txt(216, y + 7, b, 0, CT);
        if (l->n > 1u) { *b = 'x'; P_n(b + 1, l->n); L_dcha(470, y + 7, b, 0, CG); }
    }
    if (!n_lg) { L_centro(0, LW, 122, T("Escuchando...", "Listening..."), 1, CT); L_centro(0, LW, 148, T("Aquí salen los aviones que llaman desde tierra.", "The aircraft called from the ground show here."), 0, CG); L_centro(0, LW, 164, T("Son dos pares de tonos, de un segundo cada uno.", "They are two pairs of tones, one second each."), 0, CG); }
    Li_Barra(&li, 476, 78, 156); Z_pon(0, 78, LW, 156, A_LISTA, 0);
    L_caja(0, 0, LW, 78, CF); L_caja(0, 234, LW, 38, CF);
    p = P_n(b, dl_hz / 1000u); *p++ = '.'; p = P_n(p, dl_hz / 100u % 10u); P_s(P_s(p, " kHz  "), Dl_Nombre()); L_txt(6, 6, b, 1, CC);
    if (dl_modo >= 0 && dl_modo != 1 && dl_modo != 2) L_dcha(474, 8, T("Ponla en USB", "Set it to USB"), 0, CAM);
    else { p = P_s(b, T("Códigos ", "Codes ")); P_n(p, n_lg); L_dcha(474, 8, b, 0, CG); }
    /* los 32 tonos */
    for (uint32_t i = 0; i < SC_N; i++) { const int x = 4 + (int)i * 15; int h = (int)(sc_niv[i] * 32.f); const char t[2] = { SC_L[i], 0 }; if (h > 32) h = 32; L_caja(x, 28, 12, 32, CP); L_caja(x, 60 - h, 12, h, h > 14 ? CV : CAZ); L_centro(x, 12, 62, t, 0, i & 1u ? CRA + 0x202020u : CG); }
    if (av) { L_redonda(120, 24, 240, 50, 0x1C5A38, 0x123C26, CV); p = guion(b, lg[0].c); L_centro(120, 240, lg[0].nom[0] ? 30 : 40, b, 1, CT); if (lg[0].nom[0]) { U_corta(b, lg[0].nom, 230, 0); L_centro(120, 240, 52, b, 0, CV); } }
    U_boton(2, 238, 130, 32, T("FRECUENCIA", "FREQUENCY"), CC, A_FREC, 0);
    U_boton(136, 238, 120, 32, cfg.son ? T("AVISO: SÍ", "BEEP: ON") : T("AVISO: NO", "BEEP: OFF"), cfg.son ? CV : CG, A_SON, 0);
    U_boton(260, 238, 104, 32, T("BORRAR", "CLEAR"), CT, A_BORRA, 0);
    U_boton(368, 238, 110, 32, "MENU", CT, A_MENU, 0);
}
static void menu(void) { static char m[80]; P_s(P_s(m, idioma ? "Español" : "English"), T("|Ayuda|Cerrar app", "|Help|Close app")); Me_Abre(M_MENU, 300, 120, m); }
static void accion(int a, int y)
{
    static char m[260], d[200];
    char *p = m;
    if (a == A_FREC) { for (uint32_t i = 0; i < 8u; i++) { if (i) *p++ = '|'; p = P_s(p, idioma ? ZO[i].en : ZO[i].es); } Me_Abre(M_ZONA, 60, 4, m); }
    if (a == A_SON) { cfg.son ^= 1u; if (!cfg.son) son_on = 0; salva(); }
    if (a == A_BORRA) { n_lg = 0; li.pos = 0; aviso_t = 0; }
    if (a == A_MENU) menu();
    if (a == A_LISTA) {
        const int k = (y - 78 + li.pos / 16) / 26;
        if (k < 0 || (uint32_t)k >= n_lg) return;
        const Llam *const l = &lg[k];
        static char t[8]; guion(t, l->c);
        p = P_s(d, l->nom[0] ? l->nom : T("Sin nombre: se pone en SELCAL.TXT", "No name: write it in SELCAL.TXT")); p = P_s(p, "\n");
        p = P_s(P_n(P_s(p, T("Oído ", "Heard ")), l->n), T(" veces en ", " times on ")); p = P_s(P_n(p, l->hz / 1000u), " kHz.\n");
        p = P_s(p, T("Dial corrido ", "Dial off ")); if (l->corr < 0) *p++ = '-'; p = P_s(P_n(p, (uint32_t)(l->corr < 0 ? -l->corr : l->corr)), " Hz. ");
        P_s(p, l->nuevo ? T("Tonos nuevos (SELCAL 32).", "New tones (SELCAL 32).") : T("Tonos de siempre.", "Original tones."));
        Di_Abre(D_COD, t, d, T("VOLVER", "BACK"), 0, 0, 0);
    }
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0;
    int g;
    if (ev == EV_BAJA) { a0 = Z_busca(x, y, &g0); if (a0 == A_LISTA) Li_Toque(&li, y, ev); return; }
    if (a0 == A_LISTA && Li_Toque(&li, y, ev)) { a0 = 0; return; }
    if (ev != EV_SUBE) return;
    if (a0 && Z_busca(x, y, &g) == a0) accion(a0, y);
    a0 = 0;
}
int App_Quiere(uint32_t k) { return k == IC_KEY_MENU; }
int App_Tecla(uint32_t k) { if (k == IC_KEY_MENU) { menu(); return 1; } return 0; }
void App_Mando(int c, int d) { (void)c; (void)d; }
const char *App_Pista(int id, const char *t, uint32_t *c) { (void)id; (void)t; (void)c; return 0; }
void App_Texto(int id, int ok) { (void)id; (void)ok; }
void App_Dialogo(int id, int b) { (void)id; (void)b; }
void App_Menu(int id, int i)
{
    static char m[120];
    char *p = m;
    if (i < 0) return;
    if (id == M_ZONA) { zona = (uint32_t)i; for (uint32_t k = 0; k < 8u && ZO[i].f[k]; k++) { if (k) *p++ = '|'; p = P_s(P_n(p, ZO[i].f[k]), " kHz"); } Me_Abre(M_FREC, 170, 4, m); }
    if (id == M_FREC) pon = ZO[zona].f[i] * 1000u;
    if (id == M_MENU) { if (i == 0) { idioma = !idioma; Dat_Guarda(); } if (i == 1) Ma_Ayuda(99); if (i == 2) Mr_Cierra(); }
    mr_cambio = 1;
}
int App_Empieza(void) { return 1; }
void App_Abre(void)
{
    const int f = ic_file_open(SET, 0);
    int ok = 0;
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u && cfg.son < 2u; ic_file_close(f); }
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; cfg.son = 1; }
    son_vol = 2; son_on = 0; n_lg = 0; li.pos = li.vel = 0; aviso_t = 0; rr = rw; Sc_Empieza(codigo);
}
void App_Cierra(void) { son_on = 0; Son_Calla(); }
void App_Para(void) { son_on = 0; }
void App_Paso(void)
{
    static uint32_t u;
    Son_Hilo();
    if (rw - rr > NR) rr = rw - NR / 2u;
    for (uint32_t k = 0; k < 10u && rw - rr >= 160u; k++) { int16_t x[160]; for (uint32_t i = 0; i < 160u; i++) x[i] = ring[rr++ % NR]; Sc_Mete(x, 160); }
    if (apunta) apuntalo();
    if (son_on && ahora - aviso_t > 1500u) son_on = 0;   /* que la radio vuelva a oirse */
    Li_Paso(&li);
    if (ahora - u > 100u) { u = ahora; mr_cambio = 1; }
}
