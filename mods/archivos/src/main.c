/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - ARCHIVOS: el gestor de la tarjeta. Portada con lo que hay, carpetas, varios a la vez, copiar, mover, borrar, y ver cada cosa (visores.c).
 * Nada se borra ni se pisa sin preguntar. Las copias se escriben con otro nombre y se les pone el suyo al acabar bien. */
#include "archivos.h"
#include "ayuda_txt.h"
const char App_marca[] = "archivos.listo";
uint8_t *grande;
enum { P_INICIO, P_LISTA };
typedef struct { uint32_t size, time, nom; uint8_t tipo, sel, dir, mini; } Ent;
#define N_ENT 1500u
#define N_POOL (72u * 1024u)
static Ent *ent;
static uint16_t *ord;
static char *pool;
static uint32_t ne, np, pag, nsel, lleno;
static char ruta[RUTA];                                  /* la carpeta que se ve, sin barra al final: "S:" es la tarjeta */
static int cat = -1;                                     /* si no es -1, se ve un tipo de toda la tarjeta; 100: una busqueda */
static char busca[32];
static uint32_t orden, alreves, cuadros;                 /* 0 nombre, 1 fecha, 2 tamano, 3 tipo */
static Lista li = { .alto = LH - CAB };
static int foco = -1, sel_on;
static uint32_t kb_total, kb_libre;
static uint32_t abierto;                                 /* el que esta en el visor, su sitio en ord */
static char nombre[128];                                 /* lo que se escribe en el teclado */
static uint32_t cual;                                    /* sobre que archivo es el menu */

/* ---- nombres y numeros ---- */
const char *Base(const char *r) { const char *b = r; for (; *r; r++) if (*r == '\\' && r[1]) b = r + 1; return b; }
char *F_tam(char *b, uint32_t n)
{
    if (n < 1024u) { b = P_n(b, n); return P_s(b, " B"); }
    const char *const U[3] = { " KB", " MB", " GB" };
    uint32_t k = 0, v = n / 103u;                        /* en decimas de KB (103: 1024 / 10, casi) */
    v = (uint32_t)((uint64_t)n * 10u / 1024u);
    while (v >= 10240u && k < 2u) { v /= 1024u; k++; }
    b = P_n(b, v / 10u);
    if (v < 1000u) { *b++ = '.'; b = P_n(b, v % 10u); }
    return P_s(b, U[k]);
}
static char *F_kb(char *b, uint32_t kb) { uint32_t v = kb / 103u; if (kb < 1024u * 1024u) { b = P_n(b, kb / 1024u); return P_s(b, " MB"); } v = (uint32_t)((uint64_t)kb * 10u / 1048576u); b = P_n(b, v / 10u); *b++ = '.'; b = P_n(b, v % 10u); return P_s(b, " GB"); }
char *F_fecha(char *b, uint32_t t)
{
    if (!t || t == 0xFFFFFFFFu) return P_s(b, "--");
    const uint32_t s = t % 86400u;
    int32_t d = (int32_t)(t / 86400u) + 719468;          /* dias desde el 1 de marzo del ano 0 */
    const int32_t e = d / 146097, dd = d - e * 146097, y = (dd - dd / 1460 + dd / 36524 - dd / 146096) / 365, q = dd - (365 * y + y / 4 - y / 100), m = (5 * q + 2) / 153;
    const int32_t dia = q - (153 * m + 2) / 5 + 1, mes = m < 10 ? m + 3 : m - 9, ano = y + e * 400 + (mes <= 2);
    b = P_n2(b, (uint32_t)dia); *b++ = '-'; b = P_n2(b, (uint32_t)mes); *b++ = '-'; b = P_n(b, (uint32_t)ano); *b++ = ' ';
    b = P_n2(b, s / 3600u); *b++ = ':'; return P_n2(b, s / 60u % 60u);
}
static char mayu(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
static int cmp(const char *a, const char *b)             /* sin distinguir mayusculas, y los numeros por su valor */
{
    for (;;) {
        if (*a >= '0' && *a <= '9' && *b >= '0' && *b <= '9') {
            uint32_t x = 0, y = 0;
            while (*a >= '0' && *a <= '9') x = x * 10u + (uint32_t)(*a++ - '0');
            while (*b >= '0' && *b <= '9') y = y * 10u + (uint32_t)(*b++ - '0');
            if (x != y) return x < y ? -1 : 1;
            continue;
        }
        const char x = mayu(*a), y = mayu(*b);
        if (x != y || !x) return (int)(uint8_t)x - (int)(uint8_t)y;
        a++; b++;
    }
}
static int tiene(const char *a, const char *b) { for (; *a; a++) { const char *x = a, *y = b; while (*y && mayu(*x) == mayu(*y)) { x++; y++; } if (!*y) return 1; } return 0; }
int Tipo(const char *n)
{
    static const struct { char e[5]; uint8_t t; } E[] = { { "BMP", T_IMG }, { "PNG", T_IMG }, { "JPG", T_IMG }, { "JPEG", T_IMG }, { "WAV", T_SON }, { "ADI", T_LOG }, { "ADIF", T_LOG }, { "TXT", T_TXT }, { "LOG", T_TXT }, { "MD", T_TXT }, { "INI", T_TXT }, { "CSV", T_CSV },
        { "NES", T_ROM }, { "MD", T_ROM }, { "GEN", T_ROM }, { "SMD", T_ROM }, { "SMS", T_ROM }, { "GG", T_ROM }, { "GB", T_ROM }, { "GBC", T_ROM }, { "WAD", T_ROM }, { "ICM", T_APP }, { "SET", T_CONF }, { "REC", T_CONF }, { "DAT", T_CONF }, { "BIN", T_CONF }, { "SAV", T_CONF } };
    const char *p = 0;
    for (const char *q = n; *q; q++) if (*q == '.') p = q + 1;
    if (!p) return T_OTRO;
    for (uint32_t i = 0; i < sizeof E / sizeof *E; i++) if (!cmp(p, E[i].e)) return E[i].t;
    return T_OTRO;
}
static const char *nom(uint32_t i) { return pool + ent[ord[i]].nom; }      /* en una carpeta, el nombre; en una categoria, la ruta entera */
static int junta(char *b, const char *a, const char *n) { if (strlen(a) + strlen(n) + 2u > RUTA) return 0; strcpy(b, a); strcat(b, "\\"); strcat(b, n); return 1; }
static int camino(char *b, uint32_t i) { if (cat >= 0) { strcpy(b, nom(i)); return 1; } return junta(b, ruta, nom(i)); }
static const char *raiz(const char *r) { static char s[4] = "S:\\"; return r[2] ? r : s; }      /* "S:" a secas es "S:\" para la radio */
void Error_SD(int r)
{
    ic_log_u32("archivos.error", (uint32_t)r);
    To_Pon(r == -5 ? T("Ya hay algo con ese nombre", "That name is already in use") : r == -100 ? T("Ese nombre no vale", "That name is not valid") : r == -6 || r == -4 ? T("No lo encuentro", "Not found") : T("La tarjeta no deja", "The card refuses it"));
}

/* ---- leer ---- */
static void mete(const char *n, const struct ic_dirent *e)
{
    const uint32_t l = (uint32_t)strlen(n) + 1u;
    if (ne >= N_ENT || np + l > N_POOL) { lleno = 1; return; }
    Ent *q = &ent[ne];
    memcpy(pool + np, n, l);
    *q = (Ent){ .size = e->size, .time = e->time, .nom = np, .tipo = (uint8_t)(e->dir ? T_DIR : Tipo(e->name)), .dir = e->dir };
    ord[ne] = (uint16_t)ne;
    np += l; ne++;
}
static int antes(uint32_t a, uint32_t b)
{
    const Ent *x = &ent[a], *y = &ent[b];
    int r = 0;
    if (x->dir != y->dir) return x->dir > y->dir;
    if (orden == 1u) r = x->time > y->time ? -1 : x->time < y->time;
    else if (orden == 2u) r = x->size > y->size ? -1 : x->size < y->size;
    else if (orden == 3u) r = (int)x->tipo - (int)y->tipo;
    if (!r) r = cmp(Base(pool + x->nom), Base(pool + y->nom));
    return alreves ? r > 0 : r < 0;
}
static void ordena(void) { for (uint32_t h = ne / 2u; h; h /= 2u) for (uint32_t i = h; i < ne; i++) { const uint16_t v = ord[i]; uint32_t j = i; for (; j >= h && antes(v, ord[j - h]); j -= h) ord[j] = ord[j - h]; ord[j] = v; } }
static const char *CAT_N(int c)
{
    switch (c) { case 0: return T("Imágenes", "Pictures"); case 1: return T("Sonidos", "Sounds"); case 2: return T("Registros", "Logs"); case 3: return T("Textos", "Texts"); case 4: return T("Tablas", "Tables"); case 5: return T("Juegos", "Games"); default: return T("Búsqueda", "Search"); }
}
static const uint8_t CAT_T[6] = { T_IMG, T_SON, T_LOG, T_TXT, T_CSV, T_ROM };
static void espera_(const char *t) { L_caja(120, 110, 240, 44, CP2); L_marco(120, 110, 240, 44, CRA); L_centro(120, 240, 123, t, 1, CT); Mr_Ahora(0, LH); }
static void vacia_minis(void);
static void lee_(void)
{
    static struct ic_dirent e;
    ne = np = nsel = lleno = 0; sel_on = 0; foco = -1;
    vacia_minis();
    if (cat < 0) {
        const int r = ic_dir_open(raiz(ruta));
        if (r < 0) { Error_SD(r); mr_cambio = 1; return; }
        while (ic_dir_read(&e) > 0) if (!(e.attr & 8u) && strcmp(e.name, "~COPIA.TMP")) mete(e.name, &e);
        ic_dir_close();
    } else {                                             /* toda la tarjeta, carpeta a carpeta; las pendientes, al final del monton de nombres */
        uint32_t cola = N_POOL;
        char r[RUTA], q[RUTA + 130];
        espera_(T("Buscando...", "Searching..."));
        strcpy(r, cat == 100 ? ruta : "S:");
        for (;;) {
            if (ic_dir_open(raiz(r)) >= 0) {
                while (ic_dir_read(&e) > 0) {
                    if (strlen(r) + strlen(e.name) + 2u > RUTA || e.attr & 8u) continue;
                    strcpy(q, r); strcat(q, "\\"); strcat(q, e.name);
                    const uint32_t l = (uint32_t)strlen(q) + 1u;
                    if (cat == 100 ? tiene(e.name, busca) : !e.dir && Tipo(e.name) == CAT_T[cat]) mete(q, &e);
                    if (e.dir) { if (cola - np > l + 2000u) { cola -= l; memcpy(pool + cola, q, l); } else lleno = 1; }
                }
                ic_dir_close();
            }
            if (cola >= N_POOL) break;
            strcpy(r, pool + cola);
            cola += (uint32_t)strlen(pool + cola) + 1u;
        }
    }
    ordena();
    li.pos = li.vel = 0;
    if (lleno) To_Pon(T("Hay demasiados: no salen todos", "Too many: some are not shown"));
    ic_log_u32("archivos.hay", ne);
    mr_cambio = 1;
}
static void abre_carpeta(const char *r) { cat = -1; strcpy(ruta, r); pag = P_LISTA; lee_(); }
static void inicio(void) { pag = P_INICIO; foco = -1; sel_on = 0; nsel = 0; ic_card_space(&kb_total, &kb_libre); mr_cambio = 1; }

/* ---- iconos ---- */
void Icono(int x, int y, int t)
{
    static const uint32_t K[T_N] = { 0xE0A030, 0xB070D8, 0xE07048, 0x48B070, 0x7090B0, 0x40A098, 0xD85070, 0x4890D8, 0x808890, 0x68727C };
    const uint32_t c = K[t], cl = L_mezcla(c, 0xFFFFFF, 5), os = L_mezcla(c, 0, 6), b = 0xFFFFFF;
    if (t == T_DIR) { L_redonda(x, y + 3, 14, 10, cl, c, c); L_redonda(x, y + 7, 30, 20, cl, c, os); return; }
    L_redonda(x + 2, y, 26, 28, c, os, os);
#define LI(a, d, e, f, g) L_linea((x + a) * 16, (y + d) * 16, (x + e) * 16, (y + f) * 16, g, b)
    switch (t) {
    case T_IMG: L_marco(x + 6, y + 7, 18, 14, b); LI(7, 19, 12, 13, 24); LI(12, 13, 16, 17, 24); LI(16, 17, 19, 14, 24); LI(19, 14, 23, 19, 24); L_caja(x + 18, y + 9, 3, 3, b); break;
    case T_SON: LI(13, 7, 13, 20, 28); LI(13, 7, 20, 6, 28); LI(20, 6, 20, 18, 28); L_caja(x + 9, y + 18, 5, 4, b); L_caja(x + 16, y + 16, 5, 4, b); break;
    case T_LOG: for (int i = 0; i < 4; i++) { L_caja(x + 7, y + 7 + 4 * i, 3, 2, b); L_caja(x + 12, y + 7 + 4 * i, 11, 2, b); } break;
    case T_TXT: for (int i = 0; i < 4; i++) L_caja(x + 7, y + 7 + 4 * i, i == 3 ? 9 : 16, 2, b); break;
    case T_CSV: L_marco(x + 7, y + 7, 16, 14, b); L_caja(x + 7, y + 11, 16, 1, b); L_caja(x + 7, y + 16, 16, 1, b); L_caja(x + 14, y + 7, 1, 14, b); break;
    case T_ROM: L_redonda(x + 5, y + 9, 20, 11, b, 0xD8D8D8, b); L_caja(x + 8, y + 14, 5, 1, os); L_caja(x + 10, y + 12, 1, 5, os); L_caja(x + 17, y + 15, 2, 2, os); L_caja(x + 20, y + 12, 2, 2, os); break;
    case T_APP: for (int i = 0; i < 4; i++) L_caja(x + 8 + 8 * (i & 1), y + 7 + 8 * (i >> 1), 6, 6, b); break;
    case T_CONF: for (int i = 0; i < 3; i++) { L_caja(x + 7, y + 8 + 5 * i, 16, 1, b); L_caja(x + 9 + (i * 7) % 11, y + 6 + 5 * i, 3, 5, b); } break;
    default: LI(9, 8, 21, 8, 24); LI(9, 14, 21, 14, 24); break;
    }
}

/* ---- fotos pequenas: se hacen a ratos, y se guardan las ultimas ---- */
#define MW 104
#define MH 66
#define N_MINI 16u
static struct { uint32_t de; uint8_t w, h, *p; } mini[N_MINI];      /* de: archivo + 1; p: colores del cubo, ya con su trama */
static uint32_t mini_i;
static uint8_t cub[5 * 5 * 5];                           /* pocos colores: la pantalla ya tiene los de la app */
static void colores(void)
{
    Mr_Reserva();
    for (int t = 0; t < T_N; t++) Icono(0, 0, t);
    for (int r = 0; r < 5; r++) for (int g = 0; g < 5; g++) for (int b = 0; b < 5; b++) cub[(r * 5 + g) * 5 + b] = L_color(0xFF000000u | (uint32_t)(r * 255 / 4) << 16 | (uint32_t)(g * 255 / 4) << 8 | (uint32_t)(b * 255 / 4));
}
static void vacia_minis(void) { for (uint32_t i = 0; i < N_MINI; i++) mini[i].de = 0; }
static int mini_de(uint32_t e) { for (uint32_t i = 0; i < N_MINI; i++) if (mini[i].de == e + 1u) return (int)i; return -1; }
static int mini_pinta(int x, int y, int w, int h, uint32_t e)      /* centrada en ese hueco */
{
    const int k = mini_de(e);
    if (k < 0 || !mini[k].w) return 0;
    const int a = mini[k].w, b = mini[k].h, x0 = x + (w - a) / 2, y0 = y + (h - b) / 2;
    for (int j = 0; j < b; j++) {
        if (y0 + j < ly0 || y0 + j >= ly1) continue;
        for (int i = 0; i < a; i++) lz[(y0 + j) * LW + x0 + i] = cub[mini[k].p[j * a + i]];
    }
    return 1;
}
static void mini_hace(uint32_t k, const uint16_t *s, int w, int h, int mw, int mh)      /* a esa medida, haciendo la media, y a 125 colores */
{
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    int a = mw, b = h * mw / w;
    if (b > mh) { b = mh; a = w * mh / h; }
    if (a > w || b > h) { a = w; b = h; }
    if (a < 1) a = 1;
    if (b < 1) b = 1;
    for (int y = 0; y < b; y++) for (int x = 0; x < a; x++) {
        uint32_t r = 0, g = 0, bl = 0, n = 0;
        for (int j = y * h / b; j < (y + 1) * h / b || !n; j++) for (int i = x * w / a; i < (x + 1) * w / a || !n; i++) { const uint32_t v = s[j * w + i]; r += v >> 11; g += v >> 6 & 31u; bl += v & 31u; n++; }
        const uint32_t t = B[(y & 3) * 4 + (x & 3)] * 16u + 8u;
        r = (r * 33u / n + t) >> 8; g = (g * 33u / n + t) >> 8; bl = (bl * 33u / n + t) >> 8;
        mini[k].p[y * a + x] = (uint8_t)(((r > 4u ? 4u : r) * 5u + (g > 4u ? 4u : g)) * 5u + (bl > 4u ? 4u : bl));
    }
    mini[k].w = (uint8_t)a; mini[k].h = (uint8_t)b;
}

/* ---- pintar ---- */
void Cabecera(const char *t, const char *sub)
{
    char b[80];
    L_caja(0, 0, LW, CAB, CP); L_caja(0, CAB - 1, LW, 1, CRA);
    L_linea(26 * 16, 10 * 16, 18 * 16, 17 * 16, 36, CT); L_linea(18 * 16, 17 * 16, 26 * 16, 24 * 16, 36, CT);
    U_corta(b, t, 300, 1);
    const int x = L_txt(44, 9, b, 1, CT);
    if (sub && *sub) { U_corta(b, sub, 356 - x, 0); L_txt(x + 10, 11, b, 0, CG); }
    Z_pon(0, 0, 44, CAB + 2, A_ATRAS, 0);
}
static int fy(uint32_t i) { return CAB + (cuadros ? (int)(i / 4u) * 92 : (int)i * 40) - li.pos / 16; }
static int pie_h(void);
static void puntos_v(int x, int y) { for (int i = 0; i < 3; i++) L_caja(x, y - 6 + 5 * i, 3, 3, CG); }
static void casilla(int x, int y, int si) { L_redonda(x, y, 18, 18, si ? 0x2A7A9A : CP2, si ? 0x2A7A9A : CP2, si ? CC : CG); if (si) { L_linea((x + 4) * 16, (y + 9) * 16, (x + 8) * 16, (y + 13) * 16, 32, 0xFFFFFF); L_linea((x + 8) * 16, (y + 13) * 16, (x + 14) * 16, (y + 5) * 16, 32, 0xFFFFFF); } }
static void pinta_fila(uint32_t i, int y)
{
    char b[80], *p;
    const Ent *e = &ent[ord[i]];
    const char *n = Base(nom(i));
    if (e->sel) L_caja(0, y, 474, 39, 0x1C3A4C); else if (foco == (int)i) L_caja(0, y, 474, 39, 0x24303E);
    if (foco == (int)i) L_marco(0, y, 474, 39, CC);
    L_caja(54, y + 39, 420, 1, CP2);
    int x = 10;
    if (sel_on) { casilla(8, y + 10, e->sel); x = 34; }
    if (e->tipo != T_IMG || !mini_pinta(x - 6, y + 3, 48, 33, ord[i])) Icono(x, y + 6, e->tipo);
    x += 44;
    U_corta(b, n, 420 - x, 1); L_txt(x, y + 4, b, 1, CT);
    p = F_fecha(b, e->time);
    if (!e->dir) { p = P_s(p, "   "); p = F_tam(p, e->size); }
    if (cat >= 0) { p = P_s(p, "   "); const char *r = nom(i) + 3; const uint32_t l = (uint32_t)(n - r); for (uint32_t k = 0; k + 1u < l && k < 34u && n > r; k++) *p++ = r[k] == '\\' ? '/' : r[k]; *p = 0; }
    L_txt(x, y + 23, b, 0, CG);
    if (!sel_on) puntos_v(452, y + 20);
}
static void pinta_cuadro(uint32_t i, int y)
{
    char b[80];
    const Ent *e = &ent[ord[i]];
    const int x = 4 + 118 * (int)(i & 3u);
    L_redonda(x, y + 3, 114, 88, e->sel ? 0x1C3A4C : CP2, e->sel ? 0x1C3A4C : CP, foco == (int)i ? CC : CRA);
    if (e->tipo != T_IMG || !mini_pinta(x + 5, y + 6, MW, MH, ord[i])) Icono(x + 42, y + 22, e->tipo);
    U_corta(b, Base(nom(i)), 106, 0);
    L_centro(x, 114, y + 74, b, 0, CT);
    if (sel_on) casilla(x + 92, y + 7, e->sel);
}
/* ---- el portapapeles ---- */
static char *clip;                                       /* rutas, una tras otra */
#define N_CLIP 16384u
static uint32_t clip_n, clip_b, clip_corta;
static int pie_h(void) { return clip_n && !sel_on && cat < 0 ? 40 : 0; }
static void pinta_lista(void)
{
    char b[96], *p;
    const int h = LH - CAB - pie_h();
    li.alto = h;
    li.total = cuadros ? (int)((ne + 3u) / 4u) * 92 + 8 : (int)ne * 40 + 4;
    L_caja(0, 0, LW, LH, CF);
    const uint32_t i0 = cuadros ? (uint32_t)(li.pos / 16 / 92) * 4u : (uint32_t)(li.pos / 16 / 40);
    for (uint32_t i = i0; i < ne; i++) {
        const int y = fy(i);
        if (y >= CAB + h) break;
        if (cuadros) { pinta_cuadro(i, y); Z_pon(4 + 118 * (int)(i & 3u), y < CAB ? CAB : y, 116, 92, A_FILA, (int)i); }
        else { pinta_fila(i, y); Z_pon(0, y < CAB ? CAB : y, 474, 40, A_FILA, (int)i); if (!sel_on) Z_pon(430, y < CAB ? CAB : y, 50, 40, A_PUNTOS, (int)i); }
    }
    if (!ne) L_centro(0, LW, 130, cat >= 0 ? T("No hay ninguno", "There are none") : T("Carpeta vacía", "Empty folder"), 1, CG);
    Li_Barra(&li, 476, CAB + 2, h - 4);
    if (sel_on) {                                        /* con algo elegido, la barra es para hacer cosas con ello */
        L_caja(0, 0, LW, CAB, 0x1C4458); L_caja(0, CAB - 1, LW, 1, CC);
        L_linea(16 * 16, 11 * 16, 28 * 16, 23 * 16, 36, CT); L_linea(28 * 16, 11 * 16, 16 * 16, 23 * 16, 36, CT);
        Z_pon(0, 0, 44, 36, A_ATRAS, 0);
        P_n(b, nsel); L_txt(50, 9, b, 1, CT);
        U_boton(92, 2, 68, 30, T("TODO", "ALL"), CT, A_TODO, 0);
        const uint32_t c = nsel ? CT : 0x6A7886;
        U_boton(164, 2, 76, 30, T("COPIAR", "COPY"), c, nsel ? A_COPIA : A_NADAMAS, 0);
        U_boton(244, 2, 76, 30, T("CORTAR", "CUT"), c, nsel ? A_CORTA : A_NADAMAS, 0);
        U_boton(324, 2, 80, 30, T("BORRAR", "DELETE"), nsel ? 0xF08080 : c, nsel ? A_BORRA : A_NADAMAS, 0);
        U_boton(408, 2, 66, 30, T("MÁS", "MORE"), c, nsel ? A_MAS : A_NADAMAS, 0);
    } else {
        p = P_n(b, ne); P_s(p, ne == 1u ? T(" elemento", " item") : T(" elementos", " items"));
        Cabecera(cat == 100 ? busca : cat >= 0 ? CAT_N(cat) : ruta[2] ? Base(ruta) : T("Tarjeta SD", "SD card"), b);
        /* lupa, orden y mas */
        L_caja(362, 0, 118, CAB - 1, CP);
        for (int a = 0; a < 16; a++) { static const int8_t K[16][2] = { { 6, 0 }, { 5, 2 }, { 4, 4 }, { 2, 5 }, { 0, 6 }, { -2, 5 }, { -4, 4 }, { -5, 2 }, { -6, 0 }, { -5, -2 }, { -4, -4 }, { -2, -5 }, { 0, -6 }, { 2, -5 }, { 4, -4 }, { 5, -2 } }; const int q = (a + 1) & 15; L_linea((378 + K[a][0]) * 16, (14 + K[a][1]) * 16, (378 + K[q][0]) * 16, (14 + K[q][1]) * 16, 26, CT); }
        L_linea(383 * 16, 19 * 16, 389 * 16, 25 * 16, 36, CT);
        for (int k = 0; k < 4; k++) L_caja(412, 9 + 5 * k, 18 - 4 * k, 2, CT);
        puntos_v(458, 17);
        Z_pon(362, 0, 38, 36, A_BUSCA, 0); Z_pon(400, 0, 40, 36, A_ORDEN, 0); Z_pon(440, 0, 40, 36, A_MENU, 0);
    }
    if (pie_h()) {
        L_caja(0, LH - 40, LW, 40, 0x1C4458); L_caja(0, LH - 40, LW, 1, CC);
        p = P_n(b, clip_n);
        P_s(p, clip_corta ? T(" para mover aquí", " to move here") : T(" para copiar aquí", " to copy here"));
        L_txt(12, LH - 29, b, 1, CT);
        U_boton(236, LH - 36, 108, 32, T("CANCELAR", "CANCEL"), CT, A_NOPEGA, 0);
        U_fuerte(352, LH - 36, 120, 32, T("PEGAR", "PASTE"), 0x2A8A50, A_PEGA, 0);
    }
}
static void pinta_inicio(void)
{
    char b[96], *p;
    L_caja(0, 0, LW, LH, CF);
    L_caja(0, 0, LW, CAB, CP); L_caja(0, CAB - 1, LW, 1, CRA);
    L_txt(12, 9, T("ARCHIVOS", "FILES"), 1, CT);
    puntos_v(458, 17);
    Z_pon(430, 0, 50, 36, A_MENU, 0);
    L_redonda(8, 42, 464, 60, CP2, CP, foco == 0 ? CC : CRA);
    Icono(20, 58, T_DIR);
    L_txt(64, 48, T("Tarjeta SD", "SD card"), 1, CT);
    if (kb_total) {
        p = F_kb(b, kb_libre); p = P_s(p, T(" libres de ", " free of ")); F_kb(p, kb_total);
        L_dcha(438, 50, b, 0, CG);
        const uint32_t u = (uint32_t)((uint64_t)(kb_total - kb_libre) * 374u / kb_total);
        L_redonda(64, 74, 374, 14, 0x0E141B, 0x0E141B, CRA);
        L_caja(65, 75, (int)u < 2 ? 2 : (int)u, 12, u > 340u ? CRO : 0x3A9AC0);
    }
    L_linea(450 * 16, 66 * 16, 457 * 16, 73 * 16, 32, CG); L_linea(457 * 16, 73 * 16, 450 * 16, 80 * 16, 32, CG);
    Z_pon(8, 40, 464, 64, A_SD, 0);
    for (int i = 0; i < 8; i++) {
        const int x = 8 + 117 * (i & 3), y = 108 + 80 * (i >> 2);
        L_redonda(x, y, 113, 76, CP2, CP, foco == i + 1 ? CC : CRA);
        Icono(x + 41, y + 12, i < 6 ? CAT_T[i] : i == 6 ? T_IMG : T_SON);
        L_centro(x, 113, y + 50, i < 6 ? CAT_N(i) : i == 6 ? T("Capturas", "Screenshots") : T("Grabaciones", "Recordings"), 0, CT);
        Z_pon(x, y, 116, 79, A_CAT, i);
    }
}

/* ---- trabajos largos: primero la cuenta, luego uno a uno ---- */
enum { J_NADA, J_CUENTA, J_PREGUNTA, J_HACE, J_FIN };
enum { Q_COPIA, Q_MUEVE, Q_BORRA };
typedef struct { uint32_t de, size; uint8_t dir, arriba; } Tar;      /* arriba: de los elegidos, no de dentro */
#define N_TAR 3000u
#define N_TX (96u * 1024u)
static Tar *tar;
static char *tx;
static uint32_t j_est, j_que, nt, ntx, j_i, j_mira, j_choque;      /* j_choque: 0 sin preguntar, 1 dejar, 2 los dos, 3 cambiar */
static uint64_t j_total, j_van;
static uint32_t j_mal, j_bien, j_salta;
static int fo = -1, fd = -1;
static uint32_t f_van;
static char j_dest[RUTA], j_a[RUTA + 8], j_tmp[RUTA + 16], j_raiz_de[RUTA], j_raiz_a[RUTA];
static int tarea(const char *r, uint32_t size, int dir, int arriba)
{
    const uint32_t l = (uint32_t)strlen(r) + 1u;
    if (nt >= N_TAR || ntx + l > N_TX) return 0;
    memcpy(tx + ntx, r, l);
    tar[nt++] = (Tar){ ntx, size, (uint8_t)dir, (uint8_t)arriba };
    ntx += l;
    j_total += size;
    return 1;
}
static int existe(const char *r, uint32_t *size, int *dir)      /* mirando en su carpeta */
{
    static struct ic_dirent e;
    char c[RUTA + 8];
    strcpy(c, r);
    char *b = (char *)(uintptr_t)Base(c);
    const char *n = Base(r);
    if (b > c) b[-1] = 0;
    int hay = 0;
    if (ic_dir_open(raiz(c)) < 0) return 0;
    while (!hay && ic_dir_read(&e) > 0) if (!cmp(e.name, n)) { hay = 1; if (size) *size = e.size; if (dir) *dir = e.dir; }
    ic_dir_close();
    return hay;
}
static void j_empieza(uint32_t que, const char *dest)
{
    nt = ntx = j_i = j_mira = j_choque = 0; j_total = j_van = 0; j_mal = j_bien = j_salta = 0;
    j_que = que; j_raiz_de[0] = 0;
    if (dest) strcpy(j_dest, dest);
    if (que == Q_BORRA) { char r[RUTA]; for (uint32_t i = 0; i < ne; i++) if (ent[ord[i]].sel && camino(r, i)) tarea(r, ent[ord[i]].dir ? 0 : ent[ord[i]].size, ent[ord[i]].dir, 1); }
    else for (uint32_t k = 0; k < clip_b;) { uint32_t s = 0; int d = 0; const char *r = clip + k; if (existe(r, &s, &d)) tarea(r, d ? 0 : s, d, 1); else j_mal++; k += (uint32_t)strlen(r) + 1u; }
    j_est = J_CUENTA;
    mr_cambio = 1;
}
static int dentro(const char *a, const char *b)          /* b es a, o esta dentro de a */
{
    const uint32_t n = (uint32_t)strlen(a);
    for (uint32_t i = 0; i < n; i++) if (mayu(a[i]) != mayu(b[i])) return 0;
    return !b[n] || b[n] == '\\';
}
static void otro_nombre(char *r)                         /* "foto.bmp" -> "foto (2).bmp", el primero que este libre */
{
    char ext[20] = "", *p = 0, base[RUTA + 8];
    strcpy(base, r);
    for (char *q = (char *)(uintptr_t)Base(base); *q; q++) if (*q == '.') p = q;
    if (p && strlen(p) < sizeof ext) { strcpy(ext, p); *p = 0; }
    for (uint32_t n = 2; n < 100u; n++) { char *q = P_s(r, base); q = P_s(q, " ("); q = P_n(q, n); *q++ = ')'; strcpy(q, ext); if (!existe(r, 0, 0)) return; }
}
static void j_acaba(int parado)
{
    char b[80], *p;
    if (fo >= 0) ic_file_close(fo);
    if (fd >= 0) { ic_file_close(fd); ic_file_delete(j_tmp); }
    fo = fd = -1;
    j_est = J_NADA;
    if (j_que == Q_MUEVE && !parado) clip_n = clip_b = 0;
    const int po = li.pos;
    lee_();
    li.pos = po; Li_Lim(&li);
    p = P_s(b, parado ? T("Parado. ", "Stopped. ") : "");
    p = P_n(p, j_bien); p = P_s(p, j_que == Q_BORRA ? j_bien == 1u ? T(" borrado", " deleted") : T(" borrados", " deleted") : j_que == Q_MUEVE ? j_bien == 1u ? T(" movido", " moved") : T(" movidos", " moved") : j_bien == 1u ? T(" copiado", " copied") : T(" copiados", " copied"));
    if (j_salta) { p = P_s(p, ", "); p = P_n(p, j_salta); p = P_s(p, T(" sin tocar", " left alone")); }
    if (j_mal) { p = P_s(p, ", "); p = P_n(p, j_mal); P_s(p, T(" con error", " failed")); }
    To_Pon(b);
    ic_log_u32("archivos.trabajo", j_bien * 1000u + j_mal);
}
static void j_cuenta(void)                               /* una carpeta por vuelta */
{
    static struct ic_dirent e;
    char q[RUTA + 130], r[RUTA];
    if (j_que == Q_MUEVE) j_mira = nt;                   /* mover una carpeta es cambiarle el nombre: no hay que entrar */
    while (j_mira < nt && !tar[j_mira].dir) j_mira++;
    if (j_mira < nt) {
        strcpy(r, tx + tar[j_mira++].de);
        if (ic_dir_open(raiz(r)) >= 0) {
            while (ic_dir_read(&e) > 0) { strcpy(q, r); strcat(q, "\\"); strcat(q, e.name); if (strlen(q) >= RUTA || !tarea(q, e.dir ? 0 : e.size, e.dir, 0)) { ic_dir_close(); j_est = J_NADA; Di_Abre(0, T("Son demasiados", "Too many"), T("Hay demasiados archivos para hacerlo de una vez. Hazlo por partes.", "There are too many files for one go. Do it in parts."), "OK", 0, 0, 1); return; } }
            ic_dir_close();
        }
        mr_cambio = 1;
        return;
    }
    if (j_que == Q_BORRA) { j_i = nt; j_est = J_HACE; return; }
    for (uint32_t i = 0; i < nt; i++) if (tar[i].arriba && tar[i].dir && dentro(tx + tar[i].de, j_dest)) { j_est = J_NADA; Di_Abre(0, T("No se puede", "Not possible"), T("Una carpeta no se puede meter dentro de sí misma.", "A folder cannot go inside itself."), "OK", 0, 0, 1); return; }
    if (j_que == Q_COPIA && !ic_card_space(&kb_total, &kb_libre) && (uint32_t)(j_total >> 10) + nt * 4u > kb_libre) { j_est = J_NADA; Di_Abre(0, T("No cabe", "Not enough space"), T("En la tarjeta no queda sitio para copiarlo.", "The card has no room for the copy."), "OK", 0, 0, 1); return; }
    for (uint32_t i = 0; i < nt && !j_choque; i++) if (tar[i].arriba) {
        junta(q, j_dest, Base(tx + tar[i].de));
        if (existe(q, 0, 0)) {
            if (!cmp(q, tx + tar[i].de)) { if (j_que == Q_MUEVE) continue; j_choque = 2; break; }      /* copiar en su misma carpeta: otro nombre */
            static char t[200];
            char *p = P_s(t, T("Aquí ya está ", "Here there is already ")); U_corta(p, Base(q), 330, 0); P_s(p + strlen(p), T(". La respuesta vale para todos los repetidos.", ". The answer is used for every repeated name."));
            j_est = J_PREGUNTA;
            Di_Abre(3, T("Nombre repetido", "Repeated name"), t, T("DEJAR", "SKIP"), T("GUARDAR LOS DOS", "KEEP BOTH"), T("CAMBIAR", "REPLACE"), 1);
            return;
        }
    }
    j_est = J_HACE;
}
static void j_destino(const Tar *t)                      /* a donde va: dentro de su carpeta elegida, con el nombre que le haya tocado */
{
    const char *r = tx + t->de;
    if (t->arriba) { junta(j_a, j_dest, Base(r)); return; }
    strcpy(j_a, j_raiz_a);
    const uint32_t n = (uint32_t)strlen(j_raiz_de);
    if (strlen(j_a) + strlen(r + n) < sizeof j_a) strcat(j_a, r + n);
}
static void j_hace(void)
{
    static uint8_t *pb;
    if (!pb) pb = grande;                                /* mientras tanto no hay nada abierto en el visor */
    mr_cambio = 1;
    if (j_que == Q_BORRA) {                              /* de atras adelante: las carpetas, ya vacias */
        if (!j_i) { j_acaba(0); return; }
        const Tar *t = &tar[--j_i];
        const int r = t->dir ? ic_dir_delete(tx + t->de) : ic_file_delete(tx + t->de);
        if (r) { if (t->arriba || !t->dir) j_mal++; ic_log_u32("archivos.no_borra", (uint32_t)r); } else if (t->arriba || !t->dir) j_bien++;
        j_van += t->size;
        return;
    }
    if (fd >= 0) {                                       /* un archivo a medias */
        const int n = ic_file_read(fo, pb, 32768);
        if (n > 0 && ic_file_write(fd, pb, (uint32_t)n) == n) { f_van += (uint32_t)n; j_van += (uint32_t)n; return; }
        const Tar *t = &tar[j_i];
        const int bien = !n && f_van == t->size;
        ic_file_close(fo); const int c = ic_file_close(fd);
        fo = fd = -1;
        if (!bien || c) { ic_file_delete(j_tmp); j_mal++; }
        else {
            if (j_choque == 3u) ic_file_delete(j_a);
            const int r = ic_file_rename(j_tmp, j_a);
            if (r) { ic_file_delete(j_tmp); j_mal++; } else j_bien++;
        }
        j_i++;
        return;
    }
    if (j_i >= nt) { j_acaba(0); return; }
    const Tar *t = &tar[j_i];
    const char *r = tx + t->de;
    j_destino(t);
    int hay = 0, d = 0;
    if (t->arriba || j_choque == 3u) hay = existe(j_a, 0, &d);
    if (j_que == Q_MUEVE) {
        j_i++;
        if (!cmp(j_a, r)) { j_salta++; return; }
        if (hay && (j_choque == 1u || (j_choque == 3u && (d || t->dir)))) { j_salta++; return; }      /* las carpetas no se pisan */
        if (hay && j_choque == 2u) otro_nombre(j_a);
        if (hay && j_choque == 3u) ic_file_delete(j_a);
        const int k = ic_file_rename(r, j_a);
        if (k) { j_mal++; ic_log_u32("archivos.no_mueve", (uint32_t)k); } else j_bien++;
        return;
    }
    if (hay && j_choque == 1u) {                         /* se deja, con todo lo que lleve dentro */
        j_salta++;
        const uint32_t i0 = j_i++;
        while (t->dir && j_i < nt) { if (!tar[j_i].arriba && dentro(tx + tar[i0].de, tx + tar[j_i].de)) { tar[j_i].dir = 2; } j_i++; }
        if (t->dir) j_i = i0 + 1u;
        return;
    }
    if (t->dir == 2) { j_i++; return; }
    if (hay && j_choque == 2u) otro_nombre(j_a);
    if (t->dir) {
        if (t->arriba) { strcpy(j_raiz_de, r); strcpy(j_raiz_a, j_a); }
        if (!hay || j_choque == 2u) { const int k = ic_dir_make(j_a); if (k && k != -5) j_mal++; else if (t->arriba) j_bien++; }
        j_i++;
        return;
    }
    fo = ic_file_open(r, 0);
    if (fo < 0) { fo = -1; j_mal++; j_i++; return; }
    strcpy(j_tmp, j_a);
    strcpy((char *)(uintptr_t)Base(j_tmp), "~COPIA.TMP");
    ic_file_delete(j_tmp);
    fd = ic_file_open(j_tmp, 1);
    f_van = 0;
    if (fd < 0) { fd = -1; ic_file_close(fo); fo = -1; j_mal++; j_i++; }
}
static void j_pinta(void)
{
    char b[80], *p;
    for (int y = 0; y < LH; y++) for (int x = y & 1; x < LW; x += 2) L_punto(x, y, 0, 16);
    Z_borra();
    L_redonda(50, 66, 380, 140, CP2, CP, 0x46566A);
    L_txt(64, 76, j_est == J_CUENTA ? T("Contando...", "Counting...") : j_que == Q_BORRA ? T("Borrando", "Deleting") : j_que == Q_MUEVE ? T("Moviendo", "Moving") : T("Copiando", "Copying"), 1, CT);
    if (j_est == J_HACE) {
        const uint32_t i = j_que == Q_BORRA ? nt - j_i : j_i, k = j_total && j_que == Q_COPIA ? (uint32_t)(j_van * 350u / j_total) : nt ? i * 350u / nt : 0;
        if (j_i < nt) { U_corta(b, Base(tx + tar[j_i].de), 350, 0); L_txt(64, 102, b, 0, CG); }
        L_redonda(64, 124, 352, 14, 0x0E141B, 0x0E141B, CRA);
        L_caja(65, 125, k > 350u ? 350 : (int)k, 12, 0x3A9AC0);
        p = P_n(b, i); p = P_s(p, " / "); P_n(p, nt); L_txt(64, 146, b, 0, CG);
        if (j_que == Q_COPIA) { p = F_kb(b, (uint32_t)(j_van >> 10)); p = P_s(p, " / "); F_kb(p, (uint32_t)(j_total >> 10)); L_dcha(416, 146, b, 0, CG); }
    }
    U_boton(170, 166, 140, 34, T("PARAR", "STOP"), CT, A_PARA, 0);
}

/* ---- acciones ---- */
static void quita_sel(void) { for (uint32_t i = 0; i < ne; i++) ent[i].sel = 0; nsel = 0; sel_on = 0; mr_cambio = 1; }
static void marca(uint32_t i) { Ent *e = &ent[ord[i]]; e->sel ^= 1u; if (e->sel) nsel++; else nsel--; if (!nsel) sel_on = 0; mr_cambio = 1; }
static void a_clip(uint32_t corta)
{
    char r[RUTA];
    clip_n = clip_b = 0; clip_corta = corta;
    for (uint32_t i = 0; i < ne; i++) if (ent[ord[i]].sel && camino(r, i)) { const uint32_t l = (uint32_t)strlen(r) + 1u; if (clip_b + l > N_CLIP) { To_Pon(T("Son demasiados: elige menos", "Too many: choose fewer")); clip_n = clip_b = 0; return; } memcpy(clip + clip_b, r, l); clip_b += l; clip_n++; }
    quita_sel();
    To_Pon(cat >= 0 ? T("Ahora abre la carpeta de destino", "Now open the target folder") : T("Ve a la carpeta de destino y toca PEGAR", "Go to the target folder and touch PASTE"));
}
static int de_la_radio(void)                             /* si entre lo elegido hay algo sin lo que la radio o LINCE no van */
{
    char r[RUTA];
    for (uint32_t i = 0; i < ne; i++) if (ent[ord[i]].sel && camino(r, i) && (!cmp(r, "S:\\IC-7300") || dentro("S:\\IC-7300\\MODS", r) || (ent[ord[i]].dir && dentro(r, "S:\\IC-7300\\MODS")))) return 1;
    return 0;
}
static void borra_pregunta(void)
{
    static char t[220];
    char *p = t;
    uint32_t dirs = 0, uno = 0;
    for (uint32_t i = 0; i < ne; i++) if (ent[ord[i]].sel) { uno = i; dirs += ent[ord[i]].dir; }
    if (nsel == 1u) { U_corta(p, Base(nom(uno)), 330, 0); p += strlen(p); p = P_s(p, ". "); }
    else { p = P_n(p, nsel); p = P_s(p, T(" elementos. ", " items. ")); }
    if (dirs) p = P_s(p, T("También lo que hay dentro. ", "Also all that is inside. "));
    if (de_la_radio()) p = P_s(p, T("¡OJO! Aquí están las apps de LINCE: dejarán de salir. ", "WARNING! The LINCE apps are here: they will no longer be listed. "));
    P_s(p, T("No se puede deshacer.", "This cannot be undone."));
    Di_Abre(1, T("¿Borrar?", "Delete?"), t, T("CANCELAR", "CANCEL"), T("BORRAR", "DELETE"), 0, 1);
}
static void detalles(uint32_t i)
{
    static char t[238];
    char b[RUTA], *p = t;
    const Ent *e = &ent[ord[i]];
    camino(b, i);
    b[120] = 0;
    for (const char *q = b + 2; *q; q++) *p++ = *q == '\\' ? '/' : *q;
    *p++ = '\n';
    if (!e->dir) { p = F_tam(p, e->size); p = P_s(p, " ("); p = P_n(p, e->size); p = P_s(p, " bytes)\n"); }
    F_fecha(p, e->time);
    static char n[64];
    U_corta(n, Base(nom(i)), 340, 1);
    Di_Abre(0, n, t, "OK", 0, 0, 0);
}
static void abre(uint32_t i)
{
    char r[RUTA];
    if (i >= ne || !camino(r, i)) return;
    const Ent *e = &ent[ord[i]];
    if (e->dir) { abre_carpeta(r); return; }
    abierto = i;
    const int t = e->tipo;
    if (t == T_ROM) { To_Pon(T("Se abre desde la app de juegos", "Open it from the games app")); return; }
    V_Abre(r, e->size, t == T_CONF || t == T_APP ? T_OTRO : t);
}
int Otro_Archivo(int d)                                  /* 2: el siguiente, sin dar la vuelta */
{
    if (!ne) return 0;
    const int t = ent[ord[abierto]].tipo, s = d < 0 ? -1 : 1;
    for (uint32_t k = 1; k < ne; k++) {
        const int i = (int)abierto + s * (int)k;
        if (d == 2 && i >= (int)ne) return 0;
        const uint32_t j = (uint32_t)((i % (int)ne + (int)ne) % (int)ne);
        if (ent[ord[j]].tipo != t || ent[ord[j]].dir) continue;
        abre(j);
        if (d == 2) V_Tecla(IC_KEY_MSCOPE);
        return 1;
    }
    return 0;
}
static void atras(void)
{
    if (sel_on) { quita_sel(); return; }
    if (pag == P_INICIO) return;
    if (cat == 100) { cat = -1; lee_(); return; }
    if (cat >= 0 || !ruta[2]) { cat = -1; inicio(); return; }
    char de[128];
    strcpy(de, Base(ruta));
    char *b = (char *)(uintptr_t)Base(ruta);
    b[-1] = 0;
    lee_();
    for (uint32_t i = 0; i < ne; i++) if (!cmp(nom(i), de)) { Li_Ver(&li, cuadros ? (int)(i / 4u) * 92 : (int)i * 40, 92); if (foco >= 0) foco = (int)i; }      /* donde se estaba */
}
static void sube_a(int c) { static const char *const D[2] = { "S:\\IC-7300\\Capture", "S:\\IC-7300\\Voice" }; if (c < 6) { cat = c; cuadros = c == 0; orden = c == 0 || c == 1 || c == 2 ? 1 : 0; alreves = 0; pag = P_LISTA; lee_(); } else { cuadros = c == 6; orden = 1; alreves = 0; abre_carpeta(D[c - 6]); } }
static void accion(int a, int g)
{
    mr_cambio = 1;
    switch (a) {
    case A_ATRAS: atras(); break;
    case A_SD: cuadros = 0; orden = 0; alreves = 0; abre_carpeta("S:"); break;
    case A_CAT: sube_a(g); break;
    case A_FILA: foco = -1; if (sel_on) marca((uint32_t)g); else abre((uint32_t)g); break;
    case A_PUNTOS: cual = (uint32_t)g; Me_Abre(M_FILA, 300, fy(cual) + 10, ent[ord[cual]].dir ? T("Abrir|Elegir|Copiar|Cortar|Cambiar nombre|Detalles|!Borrar", "Open|Select|Copy|Cut|Rename|Details|!Delete") : T("Abrir|Elegir|Copiar|Cortar|Cambiar nombre|Detalles|Ver los bytes|!Borrar", "Open|Select|Copy|Cut|Rename|Details|See the bytes|!Delete")); break;
    case A_MENU:
        if (pag == P_INICIO) Me_Abre(M_INICIO, 300, 32, T("Buscar en la tarjeta|Idioma / Language|Puertos LINCE-BUS|Ayuda|Cerrar la app", "Search the card|Language / Idioma|LINCE-BUS ports|Help|Close the app"));
        else Me_Abre(M_LISTA, 300, 32, cuadros ? T("Elegir|Carpeta nueva|Ver como lista|Leer otra vez|Ayuda", "Select|New folder|View as list|Read again|Help") : T("Elegir|Carpeta nueva|Ver en cuadrícula|Leer otra vez|Ayuda", "Select|New folder|View as grid|Read again|Help"));
        break;
    case A_BUSCA: busca[0] = 0; Te_Abre(TE_BUSCA, T("Buscar por el nombre, desde esta carpeta", "Search by name, from this folder"), busca, 30); break;
    case A_ORDEN: {
        static char m[120];
        const char *const N[5] = { T("Por nombre", "By name"), T("Por fecha", "By date"), T("Por tamaño", "By size"), T("Por tipo", "By type"), T("Al revés", "Reversed") };
        char *p = m;
        for (uint32_t i = 0; i < 5u; i++) { if (i) *p++ = '|'; if (i < 4u ? orden == i : alreves) *p++ = '*'; p = P_s(p, N[i]); }
        Me_Abre(M_ORDEN, 290, 32, m);
        break;
    }
    case A_TODO: { const uint32_t t = nsel == ne; for (uint32_t i = 0; i < ne; i++) ent[i].sel = !t; nsel = t ? 0 : ne; break; }
    case A_COPIA: a_clip(0); break;
    case A_CORTA: if (de_la_radio()) { Di_Abre(2, T("¡OJO!", "WARNING!"), T("Aquí están las apps de LINCE. Si las mueves, dejan de salir en la lista.", "The LINCE apps are here. If you move them, they are no longer listed."), T("CANCELAR", "CANCEL"), T("CORTAR", "CUT"), 0, 1); break; } a_clip(1); break;
    case A_BORRA: borra_pregunta(); break;
    case A_MAS: Me_Abre(M_SEL, 330, 32, nsel == 1u ? T("Cambiar nombre|Detalles", "Rename|Details") : T("Cuánto ocupan", "Total size")); break;
    case A_PEGA: j_empieza(clip_corta ? Q_MUEVE : Q_COPIA, ruta); break;
    case A_NOPEGA: clip_n = clip_b = 0; break;
    case A_PARA: if (j_est) j_acaba(1); break;
    default: break;
    }
}
static void solo(uint32_t i) { quita_sel(); ent[ord[i]].sel = 1; nsel = 1; }
static void renombra(uint32_t i) { cual = i; strncpy(nombre, Base(nom(i)), sizeof nombre - 1u); Te_Abre(TE_NOMBRE, T("Nombre nuevo", "New name"), nombre, 100); }
void App_Menu(int id, int i)
{
    if (i < 0) return;
    if (v_que) { V_Menu(id, i); return; }
    if (id == M_INICIO) {
        if (i == 0) { strcpy(ruta, "S:"); accion(A_BUSCA, 0); }
        else if (i == 1) { idioma = !idioma; Dat_Guarda(); }
        else if (i == 2) {
            static const char *const E[4] = { "Apagado", "REMOTE", "USB", "REMOTE y USB" }, *const I[4] = { "Off", "REMOTE", "USB", "REMOTE and USB" };
            static char m[64]; char *p = m;
            for (int k = 0; k < 4; k++) { if (k) *p++ = '|'; if (k == ic_bus_ports(-1)) p = P_s(p, "> "); p = P_s(p, idioma ? I[k] : E[k]); }
            *p = 0; Me_Abre(M_BUS, 300, 32, m);
        }
        else if (i == 3) Ma_Ayuda(99);
        else Mr_Cierra();
    } else if (id == M_BUS) {
        char c[2] = { (char)('0' + i), ic_red_clock(-1) & 1 ? 's' : 'n' }; ic_file_delete("S:\\IC-7300\\MODS\\BUS.TXT"); const int f = ic_file_open("S:\\IC-7300\\MODS\\BUS.TXT", 1), ok = f >= 0 && ic_file_write(f, c, 2) == 2;
        if (f >= 0) ic_file_close(f);
        ic_bus_ports(i); To_Pon(ok ? T("Puesto y guardado", "Set and saved") : T("Puesto, pero la tarjeta no deja guardarlo", "Set, but the card refuses to save it"));
    } else if (id == M_LISTA) {
        if (i == 0) { sel_on = 1; nsel = 0; }
        else if (i == 1) { if (cat >= 0) { To_Pon(T("Aquí no: abre una carpeta", "Not here: open a folder")); return; } nombre[0] = 0; Te_Abre(TE_CARPETA, T("Nombre de la carpeta nueva", "Name of the new folder"), nombre, 60); }
        else if (i == 2) { cuadros = !cuadros; li.pos = 0; vacia_minis(); }
        else if (i == 3) lee_();
        else Ma_Ayuda(99);
    } else if (id == M_ORDEN) { if (i < 4) orden = (uint32_t)i; else alreves = !alreves; ordena(); li.pos = 0; }
    else if (id == M_FILA) {
        const uint32_t c = cual;
        const int bytes = !ent[ord[c]].dir;
        if (i == 0) abre(c);
        else if (i == 1) { sel_on = 1; marca(c); }
        else if (i == 2) { solo(c); a_clip(0); }
        else if (i == 3) { solo(c); accion(A_CORTA, 0); }
        else if (i == 4) renombra(c);
        else if (i == 5) detalles(c);
        else if (i == 6 && bytes) { char r[RUTA]; if (camino(r, c)) { abierto = c; V_Abre(r, ent[ord[c]].size, T_TXT); V_Menu(M_VISOR, 4); } }
        else { solo(c); borra_pregunta(); }
    } else if (id == M_SEL) {
        uint32_t c = 0;
        while (c < ne && !ent[ord[c]].sel) c++;
        if (c >= ne) return;
        if (nsel == 1u) { if (i == 0) renombra(c); else detalles(c); return; }
        static char t[80];
        char *p = t;
        uint64_t s = 0;
        uint32_t d = 0;
        for (uint32_t k = 0; k < ne; k++) if (ent[k].sel) { if (ent[k].dir) d++; else s += ent[k].size; }
        p = P_n(p, nsel - d); p = P_s(p, T(" archivos, ", " files, ")); p = F_kb(p, (uint32_t)((s + 1023u) >> 10));
        if (d) { *p++ = '\n'; p = P_n(p, d); P_s(p, T(" carpetas, sin contar lo de dentro", " folders, contents not counted")); }
        Di_Abre(0, T("Lo elegido", "The selection"), t, "OK", 0, 0, 0);
    }
}
void App_Dialogo(int id, int b)
{
    if (id == 1) { if (b == 1) { if (!nsel) return; j_empieza(Q_BORRA, 0); } else if (!sel_on) quita_sel(); }
    else if (id == 2) { if (b == 1) a_clip(1); else if (!sel_on) quita_sel(); }
    else if (id == 3) { if (b < 0) { j_acaba(1); return; } j_choque = (uint32_t)b + 1u; j_est = J_HACE; }
    mr_cambio = 1;
}
void App_Texto(int id, int ok)
{
    char a[RUTA], b[RUTA];
    if (v_que) { V_Texto(id, ok); return; }
    if (!ok) { if (id == TE_BUSCA) busca[0] = 0; return; }
    if (id == TE_BUSCA) { if (busca[0]) { if (cat != 100 && cat >= 0) strcpy(ruta, "S:"); cat = 100; pag = P_LISTA; lee_(); } return; }
    uint32_t n = (uint32_t)strlen(nombre);
    while (n && (nombre[n - 1u] == ' ' || nombre[n - 1u] == '.')) nombre[--n] = 0;      /* la tarjeta no los admite al final */
    for (uint32_t i = 0; i < n; i++) if (strchr("\\/:*?\"<>|", nombre[i])) { Error_SD(-100); return; }
    if (!n || tiene(nombre, "..")) { Error_SD(-100); return; }
    int r;
    if (id == TE_CARPETA) { if (!junta(a, ruta, nombre)) { Error_SD(-100); return; } r = existe(a, 0, 0) ? -5 : ic_dir_make(a); }
    else {
        if (!camino(a, cual)) return;
        if (!strcmp(Base(a), nombre)) return;
        strcpy(b, a);
        *(char *)(uintptr_t)Base(b) = 0;
        if (strlen(b) + n + 1u > RUTA) { Error_SD(-100); return; }
        strcat(b, nombre);
        if (!cmp(a, b)) {                                /* solo cambian las mayusculas: en dos pasos */
            char t[RUTA];
            strcpy(t, b);
            strcpy((char *)(uintptr_t)Base(t), "~COPIA.TMP");
            r = ic_file_rename(a, t);
            if (!r) r = ic_file_rename(t, b);
        } else r = existe(b, 0, 0) ? -5 : ic_file_rename(a, b);
    }
    if (r) { Error_SD(r); return; }
    const int po = li.pos;
    lee_();
    li.pos = po;
    for (uint32_t i = 0; i < ne; i++) if (!cmp(Base(nom(i)), nombre)) Li_Ver(&li, cuadros ? (int)(i / 4u) * 92 : (int)i * 40, 92);
    To_Pon(id == TE_CARPETA ? T("Carpeta hecha", "Folder made") : T("Nombre cambiado", "Renamed"));
}

/* ---- el armazon ---- */
int App_Empieza(void)
{
    grande = ic_alloc(GRANDE);
    ent = ic_alloc(N_ENT * sizeof *ent); ord = ic_alloc(N_ENT * 2u); pool = ic_alloc(N_POOL);
    tar = ic_alloc(N_TAR * sizeof *tar); tx = ic_alloc(N_TX); clip = ic_alloc(N_CLIP);
    for (uint32_t i = 0; i < N_MINI; i++) if (!(mini[i].p = ic_alloc(MW * MH))) return 0;
    ic_log_u32("archivos.memoria", ic_alloc_left());
    mr_colores = colores;
    strcpy(ruta, "S:");
    return grande && ent && ord && pool && tar && tx && clip;
}
void App_Abre(void) { mr_colores = v_que ? mr_colores : colores; if (pag == P_INICIO) inicio(); else lee_(); }
void App_Cierra(void) { if (v_que) V_Cierra(); mr_colores = colores; if (j_est) j_acaba(1); }
void App_Tick(uint32_t ms, int ab);
void App_Pinta(void)
{
    if (v_que) { V_Pinta(); return; }
    if (pag == P_INICIO) pinta_inicio(); else pinta_lista();
    if (j_est == J_CUENTA || j_est == J_HACE) j_pinta();
}
void App_Toque(int x, int y, int ev)
{
    static int arr;
    int g = 0;
    if (v_que) { V_Toque(x, y, ev); return; }
    if (j_est) { if (ev == EV_BAJA && Z_busca(x, y, &g) == A_PARA) accion(A_PARA, 0); return; }
    if (ev == EV_BAJA) arr = pag == P_INICIO || y < CAB || y >= LH - pie_h();
    if (arr) { if (ev == EV_BAJA) { const int a = Z_busca(x, y, &g); if (a) accion(a, g); } return; }
    const int m = Li_Toque(&li, y, ev), a = Z_busca(x, y, &g);
    if (ev == EV_LARGA && !m && (a == A_FILA || a == A_PUNTOS)) { li.cogida = 0; li.mov = 0; if (!sel_on) sel_on = 1; marca((uint32_t)g); arr = 1; return; }
    if (ev == EV_SUBE && !m && a) accion(a, g);
}
int App_Tecla(uint32_t k)
{
    if (v_que) return V_Tecla(k);
    if (j_est) { if (k == IC_KEY_EXIT) accion(A_PARA, 0); return 1; }
    if (k == IC_KEY_EXIT) { if (pag == P_INICIO && !sel_on) return 0; atras(); return 1; }
    if (k == IC_KEY_MULTI || k == IC_KEY_MSCOPE) { if (foco < 0) return 1; if (pag == P_INICIO) { if (!foco) accion(A_SD, 0); else accion(A_CAT, foco - 1); } else { const int f = foco; if (sel_on) marca((uint32_t)f); else { abre((uint32_t)f); if (!v_que) foco = 0; } } mr_cambio = 1; return 1; }
    if (k == IC_KEY_MENU) { accion(A_MENU, 0); return 1; }
    if (k == IC_KEY_FUNCTION && pag == P_LISTA && foco >= 0) { sel_on = 1; marca((uint32_t)foco); return 1; }
    return 1;
}
void App_Mando(int c, int d)
{
    if (v_que) { V_Mando(c, d); return; }
    if (j_est || c == MA_AF) return;
    const int n = pag == P_INICIO ? 9 : (int)ne;
    if (!n) return;
    if (c == MA_PBT) d *= cuadros ? 8 : 5;
    if (foco < 0) foco = pag == P_INICIO ? 0 : li.pos / 16 / (cuadros ? 92 : 40) * (cuadros ? 4 : 1); else foco += d;
    if (foco < 0) foco = 0;
    if (foco >= n) foco = n - 1;
    if (pag == P_LISTA) Li_Ver(&li, cuadros ? foco / 4 * 92 : foco * 40, cuadros ? 92 : 40);
    mr_cambio = 1;
}
void App_Paso(void)
{
    if (v_que) { V_Paso(); return; }
    if (j_est == J_CUENTA) { j_cuenta(); return; }
    if (j_est == J_HACE) { const uint32_t t = ahora; do j_hace(); while (j_est == J_HACE && fd < 0 && ahora - t < 60u); return; }
    if (pag != P_LISTA) return;
    Li_Paso(&li);
    if (li.cogida || li.vel || Mr_Encima()) return;
    const uint32_t i0 = (uint32_t)(li.pos / 16) / (cuadros ? 92u : 40u) * (cuadros ? 4u : 1u);
    for (uint32_t i = i0; i < ne && i < i0 + (cuadros ? 12u : 7u); i++) {      /* una foto pequena por vuelta */
        Ent *e = &ent[ord[i]];
        if (e->tipo != T_IMG || mini_de(ord[i]) >= 0) continue;
        const uint32_t k = mini_i++ % N_MINI;
        char r[RUTA];
        int w = 0, h = 0, a, b;
        static uint16_t *t;
        t = (uint16_t *)(void *)grande;
        mini[k].de = ord[i] + 1u; mini[k].w = 0;
        if (e->size > 6u * 1048576u || !camino(r, i)) return;
        im_para = Mr_Pide;                               /* si se toca algo, luego sera */
        const int c = Img_Carga(r, t, GRANDE / 2u, cuadros ? 208 : 104, cuadros ? 136 : 100, 1, &w, &h, &a, &b), d = c == IM_GRANDE ? Img_Carga(r, t, GRANDE / 2u, 600, 600, 1, &w, &h, &a, &b) : c;
        if (d == IM_PARADA) { mini[k].de = 0; return; }
        if (d != IM_BIEN) return;
        mini_hace(k, t, w, h, cuadros ? MW : 46, cuadros ? MH : 33);
        mr_cambio = 1;
        return;
    }
}
