/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: NAVEGADOR. Paginas web en la pantalla de la radio: la red la pone el ESP32 con LINCE Web; leer el HTML y dibujarlo, aqui */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/red.h"
#include "pag.h"
#include "ayuda_txt.h"
const char App_marca[] = "navegador.listo";
int  Img_Carga(const char *ruta, uint16_t *d, uint32_t max, uint32_t mw, uint32_t mh, int rapido, int *w, int *h, int *w0, int *h0);
static const char SET[] = "C:\\IC-705\\NAVEGA.SET", FAV[] = "C:\\IC-705\\WEBFAV.TXT", FOTO[] = "C:\\IC-705\\WEBFOTO.TMP";
enum { A_ATRAS = 1, A_ADEL, A_DIR, A_RECARGA, A_MENOS, A_MAS, A_MENU, A_PAGINA, A_FAV, A_SIMPLE, A_FOTO };
enum { TE_DIR = 1, TE_CAMPO, TE_FAV };
enum { ME_MENU = 1, ME_ENL, ME_LISTA };
#define N_URL 361u
#define N_SRC 200000u
#define N_DOC 160000u
#define BARRA 32
static const uint8_t LETRA[7] = { 12, 15, 18, 21, 25, 30, 36 };
static struct { uint32_t ver; uint8_t zoom, directo, x[2]; } cfg;
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }
static Pagina *P; static uint8_t *src, *fot; static uint16_t *img; static uint32_t n_src;
static char url[N_URL], base[N_URL], ancla[48];
static struct { char u[N_URL]; uint32_t pos; } *his; static uint32_t h_n, h_i;      /* h_i: la de ahora */
#define N_HIS 16u
static int vista;                                           /* 0 portada, 1 pagina, 2 foto */
static int carga, cod, cortada, saltos, vuelve; static uint32_t c_visto, c_ms;       /* carga: 1 pagina, 2 foto */
static int fw, fh;
static Lista li = { .alto = 240 }, lf = { .alto = 150 };
static int barra_v = BARRA;                                /* lo que se ve de la barra_v: se esconde al bajar */
static char fav[2048], texto[N_URL];

/* ---- los favoritos, los mismos de siempre: Nombre|direccion ---- */
static char *fav_i(uint32_t i, uint32_t *n) { char *p = fav; while (i && *p) if (*p++ == '\n') i--; *n = 0; while (p[*n] && p[*n] != '\n') (*n)++; return *n ? p : 0; }
static void fav_lee(void)
{
    const int f = ic_file_open(FAV, 0); int n = 0; uint32_t k = 0;
    if (f >= 0) { n = ic_file_read(f, fav, sizeof fav - 1u); ic_file_close(f); }
    for (int i = 0; i < n; i++) if (fav[i] != '\r') fav[k++] = fav[i];
    fav[k] = 0;
    if (!k) P_s(P_s(fav, T("Propagación, NOAA|https://services.swpc.noaa.gov/text/wwv.txt\nPrevisión solar, 3 días|https://services.swpc.noaa.gov/text/3-day-forecast.txt\n", "Propagation, NOAA|https://services.swpc.noaa.gov/text/wwv.txt\nSolar forecast, 3 days|https://services.swpc.noaa.gov/text/3-day-forecast.txt\n")),
        "DX World|https://www.dx-world.net/\nARRL News|https://www.arrl.org/news\nWikipedia|https://es.wikipedia.org/wiki/Radioafici%C3%B3n\nFrogFind|http://frogfind.com/\n");
}
static void fav_salva(void) { ic_file_delete(FAV); const int f = ic_file_open(FAV, 1); if (f >= 0) { ic_file_write(f, fav, (uint32_t)strlen(fav)); ic_file_close(f); } }

/* ---- cargar y repartir ---- */
static int alto(void) { return LH - barra_v; }
static void limita(void) { li.alto = alto(); li.total = (int)pg_alto; Li_Lim(&li); }
static void reparte(int y)                               /* con otra letra o mas pagina: lo que habia a la altura y de la pantalla se queda alli */
{
    const uint32_t v = pg_n ? Pg_Donde((uint32_t)(li.pos / 16 + y)) : 0, o = pg_n ? pg_l[v].ini : 0; const int d = pg_n ? (int)pg_l[v].y - li.pos / 16 : 0;
    Pg_Parte(P, LETRA[cfg.zoom], LW - 20);
    li.pos = ((int)pg_l[Pg_Linea(o)].y - (o ? d : 0)) * 16; if (!o) li.pos = 0;
    limita(); mr_cambio = 1;
}
static void a_la(uint32_t o) { li.pos = (int)pg_l[Pg_Linea(o)].y * 16 - 64; li.vel = 0; limita(); }
static void lee(int final)
{
    n_src = red_n < N_SRC ? red_n : N_SRC;
    Ht_Lee(P, src, n_src, ancla);
    strcpy(base, url);
    if (P->base.n) { char b[N_URL], o[N_URL]; Ht_Texto(src, P->base, b, sizeof b); if (Ht_Junta(url, b, o, sizeof o)) strcpy(base, o); }
    if (!final && P->n < 60u) return;                    /* todavia no hay nada que ensenar */
    if (vista != 1) { vista = 1; pg_n = 0; li.pos = li.vel = 0; }
    reparte(0);
}
static void ve(const char *u, int modo);
static void llega(int e, uint32_t n)
{
    carga = 0; cod = e; mr_cambio = 1;
    if (!e && !n) { if (vista != 1 || !P->n) { P->n = 0; vista = 1; pg_n = 0; Pg_Parte(P, 15, 400); } To_Pon(T("NO CONTESTA", "NO ANSWER")); return; }
    red_n = n; cortada = n >= 65000u;
    lee(1);
    ic_log_u32("navegador.pagina", P->n);
    if (P->salta.n && saltos < 3 && P->n < 1500u) { char b[N_URL], o[N_URL]; Ht_Texto(src, P->salta, b, sizeof b); if (Ht_Junta(base, b, o, sizeof o) && strcmp(o, url)) { saltos++; ve(o, 2); return; } }
    if (vuelve >= 0) { a_la((uint32_t)vuelve); vuelve = -1; }
    else if (ancla[0] && P->ancla != ~0u) a_la(P->ancla);
    else if (cfg.directo && P->contenido != ~0u && li.pos < 16 * 16 && pg_l[Pg_Linea(P->contenido)].y > 200u) { a_la(P->contenido); To_Pon(T("Arriba está el menú de la página", "The page menu is above")); }
    if (e >= 400) { char t[32]; P_n(P_s(t, T("CÓDIGO ", "CODE ")), (uint32_t)e); To_Pon(t); }
}
static void apunta_pos(void) { if (vista == 1 && pg_n && h_n) his[h_i].pos = pg_l[Pg_Donde((uint32_t)(li.pos / 16))].ini; }
static void ve(const char *u, int modo)                  /* modo: 0 nueva, 1 del historial, 2 en el sitio de la de ahora */
{
    if (red_hay != RED_BIEN) { To_Pon(red_hay == RED_NO ? T("NO ENCUENTRO EL ESP32 (LINCE WEB)", "ESP32 NOT FOUND (LINCE WEB)") : T("EL ESP32 NO TIENE INTERNET", "THE ESP32 HAS NO INTERNET")); return; }
    if (Red_Va()) { To_Pon(T("ESPERA A QUE ACABE", "WAIT UNTIL IT ENDS")); return; }
    char nu[N_URL]; if (strlen(u) >= N_URL) { To_Pon(T("DIRECCIÓN DEMASIADO LARGA", "ADDRESS TOO LONG")); return; }
    strcpy(nu, u); ancla[0] = 0;
    for (char *p = nu; *p; p++) if (*p == '#') { strncpy(ancla, p + 1, sizeof ancla - 1u); ancla[sizeof ancla - 1u] = 0; *p = 0; break; }
    if (vista == 1 && !modo && ancla[0] && !strcmp(nu, url)) { Ht_Lee(P, src, n_src, ancla); if (P->ancla != ~0u) a_la(P->ancla); mr_cambio = 1; return; }      /* dentro de la misma */
    if (!Red_Pide(nu, 0, src, N_SRC, llega)) return;
    if (!modo) {
        apunta_pos(); saltos = 0;
        if (h_n && h_i + 1u < h_n) h_n = h_i + 1u;
        if (h_n == N_HIS) { memmove(his, his + 1, (N_HIS - 1u) * sizeof *his); h_n--; }
        h_i = h_n++; strcpy(his[h_i].u, nu); his[h_i].pos = 0;
    }
    if (modo == 2) strcpy(his[h_i].u, nu);
    if (modo != 1) vuelve = -1;
    strcpy(url, nu); carga = 1; c_visto = 0; c_ms = ahora; cortada = 0; pg_sel = 0; barra_v = BARRA; P->n = P->n_cam = P->n_enl = 0; P->titulo[0] = 0; n_src = 0; vista = 1; pg_n = 0; pg_alto = 0; li.pos = li.vel = 0; mr_cambio = 1;
}
static void hist(int d)
{
    if (vista == 2) { vista = 1; Mr_Paleta(); mr_cambio = 1; return; }
    if (carga) { To_Pon(T("ESPERA A QUE ACABE", "WAIT UNTIL IT ENDS")); return; }
    if (d < 0 && vista == 1 && !h_i) { apunta_pos(); vista = 0; mr_cambio = 1; return; }
    if (d > 0 && vista == 0 && h_n) d = 0; else if (d < 0 && vista == 0) return;
    if ((d > 0 && h_i + 1u >= h_n) || !h_n) return;
    apunta_pos(); h_i = (uint32_t)((int)h_i + d);
    if (d == 0 && P->n && !strcmp(url, his[h_i].u)) { vista = 1; mr_cambio = 1; return; }
    vuelve = (int)his[h_i].pos; ve(his[h_i].u, 1);
}
static char *enc(char *p, const char *s, const char *fin) /* de Latin-1 a %XX en UTF-8 */
{
    for (; *s && p + 8 < fin; s++) { const uint8_t c = (uint8_t)*s; char b[3] = { 0 }; if (c < 0x80u) b[0] = (char)c; else { b[0] = (char)(0xC0u | c >> 6); b[1] = (char)(0x80u | (c & 63u)); } if (c == ' ') *p++ = '+'; else p = Red_Url(p, b); }
    *p = 0; return p;
}
static void busca(const char *t) { char u[N_URL]; enc(P_s(u, "http://frogfind.com/?q="), t, u + sizeof u); ve(u, 0); }
static void escrita(const char *t)                       /* lo que se escribe arriba: direccion, o que buscar */
{
    char u[N_URL]; int punto = 0, hueco = 0; uint32_t k = 0;
    while (*t == ' ') t++;
    for (; t[k]; k++) { if (t[k] == '.' && k && t[k + 1u] && t[k + 1u] != ' ') punto = 1; if (t[k] == ' ') hueco = 1; }
    if (!k) return;
    if (Red_Halla(t, "://")) ve(t, 0);
    else if (punto && !hueco) { if (k + 9u < sizeof u) { P_s(P_s(u, "https://"), t); ve(u, 0); } }
    else busca(t);
}
static void simple(void) { char u[N_URL]; if (strlen(url) > 200u) { To_Pon(T("DIRECCIÓN DEMASIADO LARGA", "ADDRESS TOO LONG")); return; } Red_Url(P_s(u, "http://frogfind.com/read.php?a="), url); ve(u, 0); }

/* ---- fotos ---- */
static void foto_llega(int e, uint32_t n)
{
    int a, b; carga = 0; mr_cambio = 1;
    if (e != 200 || n < 32u) { To_Pon(T("LA FOTO NO LLEGA", "THE PICTURE DOES NOT COME")); return; }
    if (n >= 65000u) { To_Pon(T("LA FOTO ES DEMASIADO GRANDE", "THE PICTURE IS TOO BIG")); return; }
    ic_file_delete(FOTO); const int f = ic_file_open(FOTO, 1);
    if (f < 0) { To_Pon(T("HACE FALTA LA SD", "SD CARD NEEDED")); return; }
    ic_file_write(f, fot, n); ic_file_close(f);
    const int r = Img_Carga(FOTO, img, LW * LH, LW, LH, 0, &fw, &fh, &a, &b);
    ic_file_delete(FOTO);
    ic_log_u32("navegador.foto", (uint32_t)r);
    if (r && r != 4) { To_Pon(T("NO SÉ ABRIR ESA FOTO (VALEN JPEG, PNG Y BMP)", "CANNOT OPEN THAT PICTURE (JPEG, PNG AND BMP)")); return; }
    vista = 2; Mr_Paleta();
}
static void pinta_foto(void)                             /* 5 x 6 x 5 colores y el dibujo de puntos que disimula el salto */
{
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    static uint8_t t[150]; const int x0 = (LW - fw) / 2, y0 = (LH - fh) / 2;
    for (int i = 0; i < 150; i++) t[i] = L_color(0xFF000000u | (uint32_t)(i / 30 * 255 / 4) << 16 | (uint32_t)(i / 5 % 6 * 255 / 5) << 8 | (uint32_t)(i % 5 * 255 / 4));
    L_caja(0, 0, LW, LH, 0);
    for (int y = 0; y < fh; y++) for (int x = 0; x < fw; x++) {
        const uint32_t c = img[y * fw + x], b = B[(y & 3) * 4 + (x & 3)];
        const uint32_t r = ((c >> 11) * 64u + b * 31u) / 496u, g = ((c >> 5 & 63u) * 80u + b * 63u) / 1008u, a = ((c & 31u) * 64u + b * 31u) / 496u;
        lz[(y0 + y) * LW + x0 + x] = t[(r > 4u ? 4u : r) * 30u + (g > 5u ? 5u : g) * 5u + (a > 4u ? 4u : a)];
    }
    Z_pon(0, 0, LW, LH, A_FOTO, 0);
}

/* ---- formularios ---- */
static uint32_t cam_i, lis_de;
static void manda(uint32_t fo, int con)
{
    char a[N_URL], o[N_URL], *p, *const fin = o + sizeof o; int n = 0;
    if (P->fo[fo].post) { To_Pon(T("ESE FORMULARIO NO SE PUEDE MANDAR (POST)", "THAT FORM CANNOT BE SENT (POST)")); return; }
    Ht_Texto(src, P->fo[fo].a, a, sizeof a);
    if (!Ht_Junta(base, a, o, sizeof o)) return;
    for (p = o; *p && *p != '?' && *p != '#'; p++) { }
    *p = 0;
    for (uint32_t i = 0; i < P->n_cam; i++) {
        const Campo *const c = &P->cam[i];
        if (c->form != fo || !c->nombre[0] || (c->tipo == C_ENVIA && (int)i != con) || ((c->tipo == C_MARCA || c->tipo == C_RADIO) && !c->si)) continue;
        if (p + 12 > fin) { To_Pon(T("DEMASIADO LARGO", "TOO LONG")); return; }
        *p++ = n++ ? '&' : '?'; p = enc(p, c->nombre, fin); *p++ = '='; p = enc(p, c->valor, fin);
        if (p + 9 > fin) { To_Pon(T("DEMASIADO LARGO", "TOO LONG")); return; }
    }
    *p = 0; ve(o, 0);
}
static void lista(void)                                  /* las opciones, de ocho en ocho */
{
    static char m[420]; char *p = m, r[40], v[64]; uint32_t i = 0;
    for (; i < 7u; i++) { if (!Ht_Opcion(src, P->cam[cam_i].opc, lis_de + i, r, sizeof r, v, sizeof v)) break; if (i) *p++ = '|'; if (!strcmp(v, P->cam[cam_i].valor)) *p++ = '*'; for (char *q = r; *q; q++) { const uint8_t c = (uint8_t)*q; if (c >= 0x80u) { *p++ = (char)(0xC0u | c >> 6); *p++ = (char)(0x80u | (c & 63u)); } else *p++ = c == '|' ? '/' : (char)c; } if (!r[0]) *p++ = '-'; *p = 0; }
    if (!i) return;
    if (i == 7u && Ht_Opcion(src, P->cam[cam_i].opc, lis_de + 7u, r, sizeof r, v, sizeof v)) P_s(p, T("|Más...", "|More..."));
    Me_Abre(ME_LISTA, 120, 6, m);
}
static void campo(uint32_t i)
{
    Campo *const c = &P->cam[i]; cam_i = i;
    if (c->tipo == C_ENVIA) manda(c->form, (int)i);
    if (c->tipo == C_MARCA) c->si = !c->si;
    if (c->tipo == C_RADIO) for (uint32_t k = 0; k < P->n_cam; k++) if (P->cam[k].tipo == C_RADIO && P->cam[k].form == c->form && !strcmp(P->cam[k].nombre, c->nombre)) P->cam[k].si = k == i;
    if (c->tipo == C_LISTA) { lis_de = 0; lista(); }
    if (c->tipo == C_TEXTO) { uint32_t k = 0; for (const char *q = c->valor; *q; q++) if ((uint8_t)*q < 0x80u) texto[k++] = *q; texto[k] = 0; Te_Abre(TE_CAMPO, T("ESCRIBE", "TYPE"), texto, sizeof c->valor - 1u); }
    mr_cambio = 1;
}

/* ---- pintar ---- */
static char *utf(char *o, const char *s, uint32_t cabe) { char *p = o; for (; *s && p + 3 < o + cabe; s++) { const uint8_t c = (uint8_t)*s; if (c == 0x80u) *p++ = 'E'; else if (c > 0x80u) { *p++ = (char)(0xC0u | c >> 6); *p++ = (char)(0x80u | (c & 63u)); } else *p++ = (char)c; } *p = 0; return p; }
static const char *sin_http(const char *u) { const char *p = Red_Halla(u, "://"); p = p ? p + 3 : u; return !strncmp(p, "www.", 4) ? p + 4 : p; }
static void flecha(int x, int d, int si, int a)
{
    const uint32_t c = si ? CT : 0x4A5663u;
    U_boton(x, 2, 34, 28, "", CT, si ? a : 0, 0);
    L_linea((x + 17 + 4 * d) * 16, 16 * 16, (x + 17 - 4 * d) * 16, 9 * 16, 36, c); L_linea((x + 17 + 4 * d) * 16, 16 * 16, (x + 17 - 4 * d) * 16, 23 * 16, 36, c);
}
static void pinta_barra(void)
{
    char b[120], c[120];
    L_caja(0, 0, LW, BARRA, CP);
    flecha(2, -1, vista == 1 || h_i > 0, A_ATRAS); flecha(38, 1, vista == 0 ? h_n > 0 : h_i + 1u < h_n, A_ADEL);
    L_redonda(75, 2, 224, 28, 0x0C1218, 0x111922, 0x46566A); Z_pon(75, 0, 224, 32, A_DIR, 0);
    if (carga == 1) { const uint32_t t = red_tot > red_n ? red_tot : red_n; if (t) L_caja(77, 27, (int)(220u * (red_n / 16u) / (t / 16u + 1u)), 2, CC); }
    if (carga == 1 && !P->titulo[0]) P_s(P_s(b, T("Bajando ", "Loading ")), "..."); else if (P->titulo[0]) { utf(c, P->titulo, sizeof c); P_s(b, c); } else { strncpy(b, sin_http(url), 100); b[100] = 0; }
    U_corta(c, b, 212, 0); L_txt(81, 5, c, 0, CT);
    { char d[64]; strncpy(b, sin_http(url), 100); b[100] = 0; U_corta(d, b, 212, 0); L_txt(81, 16, d, 0, !strncmp(url, "https", 5) ? CV : CG); }
    U_boton(303, 2, 34, 28, "", CT, A_RECARGA, 0);
    if (carga) { L_linea(314 * 16, 10 * 16, 326 * 16, 22 * 16, 34, CRO); L_linea(326 * 16, 10 * 16, 314 * 16, 22 * 16, 34, CRO); }
    else {                                               /* la flecha redonda */
        static const int8_t V[8][2] = { { 5, -5 }, { 0, -7 }, { -5, -5 }, { -7, 0 }, { -5, 5 }, { 0, 7 }, { 5, 5 }, { 7, 0 } };
        for (int i = 0; i < 7; i++) L_linea((320 + V[i][0]) * 16, (16 + V[i][1]) * 16, (320 + V[i + 1][0]) * 16, (16 + V[i + 1][1]) * 16, 30, CT);
        L_linea(326 * 16, 11 * 16, 326 * 16, 5 * 16, 30, CT); L_linea(326 * 16, 11 * 16, 320 * 16, 11 * 16, 30, CT);
    }
    U_boton(340, 2, 36, 28, "A-", cfg.zoom ? CT : CG, A_MENOS, 0); U_boton(379, 2, 36, 28, "A+", cfg.zoom < 6u ? CT : CG, A_MAS, 0); U_boton(418, 2, 60, 28, "MENU", CT, A_MENU, 0);
}
static void pinta_portada(void)
{
    char b[80], c[80]; uint32_t n; int k = 0; const char *f;
    L_deg(0, 0, LW, 90, 0x18324A, CF);
    L_txt(12, 10, T("NAVEGADOR", "BROWSER"), 1, CT);
    L_dcha(400, 12, red_hay == RED_BIEN ? T("con Internet", "Internet is on") : red_hay == RED_SIN ? T("el ESP32 no tiene Internet", "the ESP32 has no Internet") : T("sin ESP32 (LINCE Web)", "no ESP32 (LINCE Web)"), 0, red_hay == RED_BIEN ? CV : CAM);
    U_boton(410, 4, 66, 28, "MENU", CT, A_MENU, 0);
    L_redonda(12, 40, h_n ? 392 : 456, 40, 0xFFFFFF, 0xE8ECF0, CC); L_txt(26, 53, T("Buscar, o escribir una dirección", "Search, or type an address"), 1, 0x5A6470); Z_pon(12, 36, 392, 48, A_DIR, 1);
    if (h_n) U_boton(410, 40, 66, 40, T("SEGUIR", "GO ON"), CC, A_ADEL, 0);
    ly0 = 90;
    for (uint32_t i = 0; (f = fav_i(i, &n)) != 0; i++, k++) {
        const int x = 12 + (int)(i & 1u) * 230, y = 94 + (int)(i / 2u) * 44 - lf.pos / 16;
        uint32_t j = 0; while (j < n && f[j] != '|' && j < 60u) { b[j] = f[j]; j++; }
        b[j] = 0; L_redonda(x, y, 226, 40, CP2, CP, 0x46566A); U_corta(c, b, 206, 1); L_txt(x + 10, y + 5, c, 1, CT);
        uint32_t m = 0; for (j++; j < n && m < 70u; j++) b[m++] = f[j];
        b[m] = 0; { char d[80]; strcpy(d, sin_http(b)); U_corta(c, d, 206, 0); } L_txt(x + 10, y + 23, c, 0, CG);
    }
    ly0 = 0; lf.total = (k + 1) / 2 * 44 + 6; lf.alto = 182; Li_Lim(&lf); Li_Barra(&lf, 475, 90, 182); Z_pon(0, 90, LW, 182, A_FAV, 0);
}
void App_Pinta(void)
{
    if (vista == 2) { pinta_foto(); return; }
    if (vista == 0) { L_caja(0, 0, LW, LH, CF); pinta_portada(); return; }
    Pg_Pinta(P, LETRA[cfg.zoom], LW - 20, li.pos / 16, barra_v, LH);
    Z_pon(0, barra_v, LW, LH - barra_v, A_PAGINA, 0);
    if (!carga && (cortada || !P->n)) {                  /* lo que falta */
        const int vacia = P->n < 40u, y = vacia ? 150 : LH - 34;
        if (vacia) { L_centro(0, LW, 90, !cod ? T("Esa página no contesta", "That page does not answer") : cortada ? T("Esta página es demasiado grande", "This page is too big") : T("Esta página no trae texto", "This page has no text"), 1, 0x1B1F24); L_centro(0, LW, 114, T("Quizá necesita un navegador completo", "It may need a full browser"), 0, 0x5E6670); }
        if (vacia || li.pos / 16 + alto() + 8 >= (int)pg_alto) U_fuerte(90, y, 300, 30, vacia ? T("VERLA SIMPLIFICADA", "SHOW IT SIMPLIFIED") : T("AQUÍ SE CORTA. VERLA SIMPLIFICADA", "CUT HERE. SHOW IT SIMPLIFIED"), CAZ, A_SIMPLE, 0);
    }
    if (carga && !P->n) L_centro(0, LW, 130, carga == 1 ? T("Bajando la página...", "Loading the page...") : "", 1, 0x5E6670);
    if (carga == 2) { L_redonda(140, 120, 200, 34, CP2, CP, CC); L_centro(140, 200, 130, T("Bajando la foto...", "Loading the picture..."), 0, CT); }
    Li_Barra(&li, 475, barra_v, LH - barra_v);
    if (barra_v) pinta_barra();
}

/* ---- lo que se toca ---- */
static void zoom(int z, int y) { if (z < 0) z = 0; if (z > 6) z = 6; if (z == cfg.zoom) return; cfg.zoom = (uint8_t)z; if (vista == 1) reparte(y); mr_cambio = 1; }
static void menu(void)
{
    static char m[260]; char *p = P_s(m, T("Inicio|Guardar en favoritos|Verla simplificada|Buscar en Internet|", "Home|Add to favorites|Show it simplified|Search the Internet|"));
    if (cfg.directo) *p++ = '*';
    p = P_s(p, T("Ir directo al contenido|", "Go straight to the content|")); p = P_s(p, idioma ? "Español" : "English"); P_s(p, T("|Ayuda|Cerrar app", "|Help|Close app"));
    Me_Abre(ME_MENU, 240, 4, m);
}
static uint32_t enl_i; static int enl_t;
static int enlace(uint32_t i, char *o) { char a[N_URL]; if (i >= P->n_enl) return 0; Ht_Texto(src, P->enl[i], a, sizeof a); return Ht_Junta(base, a, o, N_URL); }
static void abre(uint32_t i, int tipo)
{
    char o[N_URL];
    if (tipo == M_CAMPO) { campo(i); return; }
    if (!enlace(i, o)) { To_Pon(T("ESE ENLACE NO SE PUEDE ABRIR AQUÍ", "THAT LINK CANNOT BE OPENED HERE")); return; }
    if (tipo == M_FOTO) { if (carga) { To_Pon(T("ESPERA A QUE ACABE", "WAIT UNTIL IT ENDS")); return; } if (red_hay == RED_BIEN && Red_Pide(o, 0, fot, 66000, foto_llega)) { carga = 2; mr_cambio = 1; } return; }
    ve(o, 0);
}
static void accion(int a, int g)
{
    mr_cambio = 1;
    switch (a) {
    case A_ATRAS: hist(-1); break;
    case A_ADEL: hist(1); break;
    case A_DIR: if (g || strlen(url) > 200u) texto[0] = 0; else strcpy(texto, url); Te_Abre(TE_DIR, T("DIRECCIÓN, O QUÉ BUSCAR", "ADDRESS, OR WHAT TO SEARCH"), texto, 200); break;
    case A_RECARGA: if (carga) { Red_Para(); carga = 0; To_Pon(T("PARADA", "STOPPED")); } else { apunta_pos(); vuelve = (int)his[h_i].pos; ve(his[h_i].u, 1); } break;
    case A_MENOS: zoom(cfg.zoom - 1, 0); salva(); break;
    case A_MAS: zoom(cfg.zoom + 1, 0); salva(); break;
    case A_MENU: menu(); break;
    case A_SIMPLE: simple(); break;
    case A_FOTO: vista = 1; Mr_Paleta(); break;
    default: break;
    }
}
static const Zona *zona(int x, int y)                    /* la mas cercana al dedo, hasta 8 puntos */
{
    const Zona *m = 0; int mejor = 9;
    for (uint32_t i = 0; i < pg_nz; i++) { const Zona *const z = &pg_z[i]; const int dx = x < z->x0 ? z->x0 - x : x > z->x1 ? x - z->x1 : 0, dy = y < z->y0 ? z->y0 - y : y > z->y1 ? y - z->y1 : 0, d = dx > dy ? dx : dy; if (d < mejor) { mejor = d; m = z; } }
    return m;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0, x0, y0, lupa, z0; static uint32_t t_sube; static int xs, ys; static Zona z; static int hay_z;
    int g;
    if (ev == EV_BAJA) {
        a0 = Z_busca(x, y, &g0); x0 = x; y0 = y; lupa = 0; hay_z = 0;
        if (a0 == A_PAGINA) {
            if ((int32_t)(ahora - t_sube) < 350 && (x - xs) * (x - xs) + (y - ys) * (y - ys) < 1600) { lupa = 1; z0 = cfg.zoom; }      /* segundo toque: la lupa. Sin soltar, arriba y abajo cambian la letra */
            else { const Zona *const q = zona(x, y); if (!Li_Toque(&li, y, ev) && q) { z = *q; hay_z = 1; if (q->tipo != M_CAMPO) { pg_sel = q->que + 1u; mr_cambio = 1; } } }
            t_sube = 0;
            return;
        }
    }
    if (a0 == A_PAGINA) {
        if (lupa) {
            const int d = (y - y0) / 24;
            if (ev == EV_MUEVE && d) { lupa = 2; zoom(z0 + d, y0 - barra_v); }
            if (ev == EV_SUBE) { if (lupa == 1) zoom(cfg.zoom < 3u ? 3 : 1, y0 - barra_v); salva(); a0 = 0; }
            return;
        }
        const int m = Li_Toque(&li, y, ev);
        if (m && pg_sel) { pg_sel = 0; mr_cambio = 1; }
        if (ev == EV_MUEVE && m) { const int d = y - y0; if (d < -30 && barra_v && li.pos > 40 * 16) { barra_v = 0; limita(); y0 = y; mr_cambio = 1; } if (d > 30 && !barra_v) { barra_v = BARRA; limita(); y0 = y; mr_cambio = 1; } if ((d > 0) == (barra_v != 0)) y0 = y; }      /* en el otro sentido, se vuelve a contar */
        if (ev == EV_LARGA && !m && hay_z && z.tipo != M_CAMPO) { a0 = 0; enl_i = z.que; enl_t = z.tipo; Me_Abre(ME_ENL, x0 > 260 ? 260 : x0, y0 > 160 ? 160 : y0, T("Abrir|Ver la dirección|Guardar en favoritos", "Open|Show the address|Add to favorites")); return; }
        if (ev == EV_SUBE) {
            a0 = 0;
            if (m) return;
            if (hay_z) { abre(z.que, z.tipo); return; }
            t_sube = ahora; xs = x; ys = y;
            if (!barra_v) { barra_v = BARRA; limita(); mr_cambio = 1; }
        }
        return;
    }
    if (a0 == A_FAV) {
        const int m = Li_Toque(&lf, y, ev); uint32_t n, k = 0; const uint32_t i = (uint32_t)(y - 94 + lf.pos / 16) / 44u * 2u + (x > 240);
        if (m || (ev != EV_SUBE && ev != EV_LARGA)) { if (ev == EV_SUBE) a0 = 0; return; }
        a0 = 0; const char *const f = fav_i(i, &n);
        if (!f) return;
        if (ev == EV_LARGA) { enl_i = i; Di_Abre(1, T("¿QUITAR ESTA PÁGINA?", "REMOVE THIS PAGE?"), T("Solo se quita de los favoritos.", "It is only removed from the favorites."), "NO", T("QUITAR", "REMOVE"), 0, 1); return; }
        while (k < n && f[k] != '|') k++;
        uint32_t j = 0; for (k = k < n ? k + 1u : 0; k < n && j < N_URL - 1u; k++) texto[j++] = f[k];
        texto[j] = 0; escrita(texto);
        return;
    }
    if (ev == EV_SUBE) { if (a0 && Z_busca(x, y, &g) == a0 && g == g0) accion(a0, g0); a0 = 0; }
}
int App_Quiere(uint32_t k) { return k == IC_KEY_MENU || k == IC_KEY_MULTI; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_MENU) { menu(); return 1; }
    if (k == IC_KEY_MULTI) { if (vista == 1 && pg_sel) { for (uint32_t i = 0; i < pg_nz; i++) if (pg_z[i].que + 1u == pg_sel && pg_z[i].tipo != M_CAMPO) { abre(pg_z[i].que, pg_z[i].tipo); break; } } else accion(A_DIR, vista == 0); return 1; }
    if (k == IC_KEY_EXIT && vista) { hist(-1); return 1; }
    return 0;
}
void App_Mando(int c, int d)
{
    if (vista == 0) { if (c == MA_MULTI) { lf.pos += d * 44 * 16; Li_Lim(&lf); mr_cambio = 1; } return; }
    if (vista != 1) return;
    if (c == MA_MULTI) { li.vel = 0; li.pos += d * 40 * 16; Li_Lim(&li); mr_cambio = 1; }
    if (c == MA_PBT) zoom(cfg.zoom + (d > 0 ? 1 : -1), 0);
}
const char *App_Pista(int id, const char *t, uint32_t *c)
{
    (void)c; if (id != TE_DIR || !t[0]) return 0;
    int p = 0, h = 0; for (uint32_t k = 0; t[k]; k++) { if (t[k] == '.' && k && t[k + 1u] && t[k + 1u] != ' ') p = 1; if (t[k] == ' ') h = 1; }
    *c = CC; return (p && !h) || Red_Halla(t, "://") ? T("Abrir esa dirección", "Open that address") : T("Buscar en FrogFind", "Search in FrogFind");
}
static void guarda(const char *n, const char *u)
{
    if (strlen(fav) + strlen(n) + strlen(u) + 3u >= sizeof fav) { To_Pon(T("LA LISTA ESTÁ LLENA", "THE LIST IS FULL")); return; }
    char *p = fav + strlen(fav); if (p > fav && p[-1] != '\n') *p++ = '\n';
    p = P_s(p, n); *p++ = '|'; p = P_s(p, u); P_s(p, "\n"); fav_salva(); To_Pon(T("GUARDADA", "SAVED"));
}
static char gu_u[N_URL];
void App_Texto(int id, int ok)
{
    if (!ok) return;
    if (id == TE_DIR) escrita(texto);
    if (id == TE_CAMPO && cam_i < P->n_cam) { strncpy(P->cam[cam_i].valor, texto, sizeof P->cam[0].valor - 1u); mr_cambio = 1; uint32_t t = 0; for (uint32_t i = 0; i < P->n_cam; i++) t += P->cam[i].form == P->cam[cam_i].form && P->cam[i].tipo == C_TEXTO; if (t == 1u && texto[0]) manda(P->cam[cam_i].form, -1); }      /* un solo cuadro: como dar a INTRO */
    if (id == TE_FAV && texto[0]) { for (char *p = texto; *p; p++) if (*p == '|') *p = '/'; guarda(texto, gu_u); }
}
static void nombre_fav(const char *u, const char *n) { char b[80]; strcpy(gu_u, u); utf(b, n, sizeof b); uint32_t k = 0; for (const char *q = b; *q && k < 30u; q++) if ((uint8_t)*q < 0x80u) texto[k++] = *q; texto[k] = 0; Te_Abre(TE_FAV, T("NOMBRE", "NAME"), texto, 30); }
void App_Dialogo(int id, int b) { if (id == 1 && b == 1) { uint32_t n; char *p = fav_i(enl_i, &n); if (p) { char *q = p + n; if (*q) q++; memmove(p, q, strlen(q) + 1u); fav_salva(); } } }
void App_Menu(int id, int i)
{
    static char o[N_URL];
    mr_cambio = 1;
    if (i < 0) { pg_sel = 0; return; }
    if (id == ME_ENL) {
        if (i == 0) abre(enl_i, enl_t);
        if (i == 1 && enlace(enl_i, o)) Di_Abre(2, T("DIRECCIÓN", "ADDRESS"), o, "OK", 0, 0, 0);
        if (i == 2 && enlace(enl_i, o)) nombre_fav(o, sin_http(o));
    } else if (id == ME_LISTA) {
        if (i == 7) { lis_de += 7u; lista(); return; }
        if (cam_i < P->n_cam) (void)Ht_Opcion(src, P->cam[cam_i].opc, lis_de + (uint32_t)i, P->cam[cam_i].rot, sizeof P->cam[0].rot, P->cam[cam_i].valor, sizeof P->cam[0].valor);
    } else switch (i) {
        case 0: apunta_pos(); if (carga) { Red_Para(); carga = 0; } if (vista == 2) Mr_Paleta(); vista = 0; break;
        case 1: if (vista == 1 && url[0]) nombre_fav(url, P->titulo[0] ? P->titulo : sin_http(url)); break;
        case 2: if (vista == 1 && url[0]) simple(); break;
        case 3: texto[0] = 0; Te_Abre(TE_DIR, T("DIRECCIÓN, O QUÉ BUSCAR", "ADDRESS, OR WHAT TO SEARCH"), texto, 200); break;
        case 4: cfg.directo = !cfg.directo; salva(); break;
        case 5: idioma = !idioma; Dat_Guarda(); break;
        case 6: Ma_Ayuda(99); break;
        case 7: Mr_Cierra(); break;
        default: break;
    }
}
void App_Tick(uint32_t t, int a) { (void)t; (void)a; }
int App_Empieza(void)
{
    P = ic_alloc(sizeof *P); src = ic_alloc(N_SRC + 4u); fot = ic_alloc(66004); img = ic_alloc(LW * LH * 2); his = ic_alloc(N_HIS * sizeof *his); pg_l = ic_alloc((N_LIN + 1u) * sizeof *pg_l);
    if (!P || !src || !fot || !img || !his || !pg_l) return 0;
    memset(P, 0, sizeof *P); P->d = ic_alloc(N_DOC); P->cabe = N_DOC;
    return P->d != 0;
}
void App_Abre(void)
{
    int ok = 0; const int f = ic_file_open(SET, 0);
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u && cfg.zoom < 7u; ic_file_close(f); }
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; cfg.zoom = 1; cfg.directo = 1; }
    vista = carga = 0; barra_v = BARRA; vuelve = -1; fav_lee(); Red_Empieza();
}
void App_Cierra(void) { apunta_pos(); Red_Fuera(); }
void App_Para(void) { }
void App_Paso(void)
{
    static uint32_t hay;
    Red_Paso(); Li_Paso(&li); Li_Paso(&lf);
    if (hay != red_hay) { hay = red_hay; mr_cambio = 1; }
    if (carga == 1 && ahora - c_ms > 1500u) { c_ms = ahora; mr_cambio = 1; if (red_n >= c_visto + 3000u && vuelve < 0) { c_visto = red_n; lee(0); } }      /* se va viendo segun llega */
}
