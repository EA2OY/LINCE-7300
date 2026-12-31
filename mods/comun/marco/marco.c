/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver marco.h */
#include "../../comun/datos.h"
#include <string.h>
#include "marco.h"
volatile uint32_t ahora, mr_cambio = 1, mr_prisa;
uint8_t *mr_fb;
void (*mr_colores)(void);
static volatile uint32_t m_on, listo, bloques, ms_hilo, olvida, pintado, pintando, pal_pide, pal_hecha, abrir, dormido;
uint8_t L_color(uint32_t c) { return (uint8_t)ic_gfx_color(c); }
#ifdef MARCO_AUDIO                                       /* la app oye: 36 muestras a 48 kHz, desde una interrupcion */
void App_Audio(const int16_t *x);
void on_audio(const int16_t *x) { bloques++; App_Audio(x); }
#else
void on_audio(const int16_t *x) { (void)x; bloques++; }
#endif

/* ---- textos ---- */
char *P_s(char *b, const char *s) { while (*s) *b++ = *s++; *b = 0; return b; }
char *P_n(char *b, uint32_t v) { char t[12]; uint32_t k = 0; do { t[k++] = (char)('0' + v % 10u); v /= 10u; } while (v); while (k) *b++ = t[--k]; *b = 0; return b; }
char *P_n2(char *b, uint32_t v) { *b++ = (char)('0' + v / 10u % 10u); *b++ = (char)('0' + v % 10u); *b = 0; return b; }
void U_corta(char *b, const char *s, int w, int letra)
{
    strcpy(b, s);
    if (L_ancho(b, letra) <= w) return;
    uint32_t n = (uint32_t)strlen(b);
    const int p = L_ancho("...", letra);
    while (n && L_ancho(b, letra) + p > w) { n--; while (n && ((uint8_t)b[n] & 0xC0u) == 0x80u) n--; b[n] = 0; }
    strcpy(b + n, "...");
}

/* ---- zonas ---- */
#define N_ZON 72u
static struct { int16_t x, y, w, h; int32_t a, g; } zo[N_ZON];
static uint32_t zn;
void Z_borra(void) { zn = 0; }
void Z_pon(int x, int y, int w, int h, int a, int g) { if (zn < N_ZON) { zo[zn].x = (int16_t)x; zo[zn].y = (int16_t)y; zo[zn].w = (int16_t)w; zo[zn].h = (int16_t)h; zo[zn].a = a; zo[zn++].g = g; } }
int Z_busca(int x, int y, int *g)
{
    for (uint32_t i = zn; i--;) if (x >= zo[i].x && x < zo[i].x + zo[i].w && y >= zo[i].y && y < zo[i].y + zo[i].h) { if (g) *g = zo[i].g; return zo[i].a; }
    return 0;
}

/* ---- piezas ---- */
void U_boton(int x, int y, int w, int h, const char *t, uint32_t c, int a, int g)
{
    L_redonda(x, y, w, h, CRA, CP2, 0x46566A);
    const int k = L_ancho(t, 1) > w - 4 ? 0 : 1;
    L_centro(x, w, y + (h - L_alto(k)) / 2, t, k, c);
    if (a) Z_pon(x, y, w, h, a, g);
}
void U_dato(int x, int y, int w, int h, const char *t, const char *v, uint32_t cv, int a, int g)
{
    L_redonda(x, y, w, h, CRA, CP2, 0x46566A);
    L_centro(x, w, y + 4, t, 0, CG);
    const int k = L_ancho(v, 1) > w - 4 ? 0 : 1;
    L_centro(x, w, y + h - L_alto(1) - 3 + (k ? 0 : 2), v, k, cv);
    if (a) Z_pon(x, y, w, h, a, g);
}
void U_fuerte(int x, int y, int w, int h, const char *t, uint32_t c, int a, int g)
{
    L_redonda(x, y, w, h, c, L_mezcla(c, 0, 5), L_mezcla(c, 0xFFFFFF, 6));
    const int k = L_ancho(t, 1) > w - 4 ? 0 : 1;
    L_centro(x, w, y + (h - L_alto(k)) / 2, t, k, 0xFFFFFF);
    if (a) Z_pon(x, y, w, h, a, g);
}
static void sombra(int x, int y, int w, int h)           /* lo de detras, mas oscuro */
{
    for (int j = y < ly0 ? ly0 : y; j < y + h && j < ly1; j++) for (int i = x + (j & 1); i < x + w && i < LW; i += 2) L_punto(i, j, 0, 16);
}

/* ---- listas ---- */
void Li_Lim(Lista *l) { const int m = (l->total - l->alto) * 16; if (l->pos > m) l->pos = m; if (l->pos < 0) l->pos = 0; }
int Li_Toque(Lista *l, int y, int ev)
{
    if (ev == EV_BAJA) { l->cogida = 1; l->mov = l->vel > 40 || l->vel < -40; l->y0 = l->yu = y; l->tu = (int)ahora; l->vel = 0; return l->mov; }
    if (!l->cogida) return 0;
    if (ev == EV_MUEVE) {
        if (!l->mov && (y - l->y0 > 7 || l->y0 - y > 7)) { l->mov = 1; l->yu = y; l->tu = (int)ahora; return 1; }
        if (l->mov && y != l->yu) {
            const int dt = (int)ahora - l->tu, d = (l->yu - y) * 16;
            l->pos += d;
            l->vel = (l->vel + d * 16 / (dt > 0 ? dt : 1)) / 2;      /* puntos/16 por cada 16 ms */
            l->yu = y; l->tu = (int)ahora;
            Li_Lim(l);
            mr_cambio = 1;
        }
        return l->mov;
    }
    if (ev == EV_SUBE) { const int m = l->mov; l->cogida = l->mov = 0; if ((int)ahora - l->tu > 90) l->vel = 0; return m; }
    return l->mov;
}
void Li_Paso(Lista *l)
{
    static uint32_t u;
    if (ahora - u < 16u) return;
    u = ahora;
    if (l->cogida || !l->vel) return;
    const int a = l->pos;
    l->pos += l->vel;
    l->vel = l->vel * 15 / 16;
    if (l->vel < 12 && l->vel > -12) l->vel = 0;
    Li_Lim(l);
    if (a == l->pos) l->vel = 0; else mr_cambio = 1;
}
void Li_Barra(const Lista *l, int x, int y, int h)
{
    if (l->total <= l->alto) return;
    int t = h * l->alto / l->total;
    if (t < 16) t = 16;
    L_caja(x, y, 3, h, CP);
    L_caja(x, y + (h - t) * (l->pos / 16) / (l->total - l->alto), 3, t, 0x5A6C80);
}
void Li_Ver(Lista *l, int y, int h) { if (y * 16 < l->pos) l->pos = y * 16; if ((y + h - l->alto) * 16 > l->pos) l->pos = (y + h - l->alto) * 16; Li_Lim(l); l->vel = 0; mr_cambio = 1; }

/* ---- aviso corto ---- */
static char to_t[64];
static uint32_t to_ms;
void To_Pon(const char *s) { strncpy(to_t, s, sizeof to_t - 1u); to_ms = ahora | 1u; mr_cambio = 1; }
static void to_pinta(void)
{
    if (!to_ms) return;
    const int w = L_ancho(to_t, 0) + 28;
    L_redonda(240 - w / 2, 190, w, 28, 0x3A4654, 0x2C3846, 0x5A6C80);
    L_centro(240 - w / 2, w, 197, to_t, 0, CT);
}

/* ---- la radio sigue mandando: con MARCO_RADIO, el dial y las teclas que la app no pide son de la radio. La pantalla, solo mientras se toca ---- */
#ifdef MARCO_RADIO
volatile uint32_t mr_todo;                               /* 1: la app se queda tambien con el dial y las teclas */
static volatile uint32_t mio, tk;                        /* un dedo o una tecla nuestra */
#define COGE() (mio || tk || mr_todo || Mr_Encima())
#else
#define COGE() 1
#endif
/* ---- encima de la app: nada, teclado, aviso, menu, ayuda ---- */
enum { EN_NADA, EN_TEC, EN_DIA, EN_MENU, EN_AYU };
static uint32_t en;
int Mr_Encima(void) { return en != EN_NADA; }

/* teclado */
static struct { int id; char *t; const char *tit; uint32_t max, n, cur, may, num, rep; char ini[128]; int rk; } te;
void Te_Abre(int id, const char *titulo, char *texto, uint32_t max)
{
    te.id = id; te.t = texto; te.tit = titulo; te.max = max > 127u ? 127u : max; te.n = te.cur = (uint32_t)strlen(texto); te.may = !te.n; te.num = 0; te.rk = 0;
    strncpy(te.ini, texto, sizeof te.ini - 1u);
    en = EN_TEC; mr_cambio = 1;
}
static const char *const FI[2][4] = { { "1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm_. " }, { "1234567890", "()[]{}+=&%", "#@!$~^',;-", "\x01\x01/:?*_. " } };
enum { TK_MAY = 200, TK_BOR, TK_ESP, TK_NUM, TK_OK, TK_VOL, TK_IZQ, TK_DER, TK_LIM };
static char te_c(int f, int c)
{
    char k = FI[te.num][f][c];
    if (k == ' ' || k == 1) return 0;
    if (te.may && k >= 'a' && k <= 'z') k = (char)(k - 32);
    return k;
}
static void te_pinta(void)
{
    char b[2] = { 0, 0 };
    L_caja(0, 0, LW, LH, CF);
    L_txt(10, 5, te.tit, 0, CG);
#ifdef MARCO_RADIO
    { uint32_t c = CG; const char *const p = App_Pista(te.id, te.t, &c); if (p) L_dcha(470, 5, p, 0, c); }
#endif
    L_redonda(8, 22, 464, 32, CP2, CP, CC);
    int x = 16, ini = 0;
    char v[130];
    strcpy(v, te.t);
    v[te.cur] = 0;
    while (L_ancho(v + ini, 1) > 420) ini++;             /* que se vea el cursor */
    x = L_txt(16, 30, v + ini, 1, CT);
    if (te.t[te.cur]) { char r[130]; U_corta(r, te.t + te.cur, 454 - x, 1); L_txt(x, 30, r, 1, CT); }
    L_caja(x, 27, 2, 22, ahora / 500u & 1u ? CC : CP);
    for (int f = 0; f < 4; f++)
        for (int c = 0; c < 10; c++) {
            b[0] = te_c(f, c);
            if (!b[0]) continue;
            const int bx = 4 + 47 * c, by = 60 + 42 * f;
            L_redonda(bx, by, 45, 39, CRA, CP2, 0x3A4858);
            L_centro(bx, 45, by + 11, b, 1, CT);
            Z_pon(bx - 1, by - 1, 47, 42, b[0], 0);
        }
    const int bx = 4 + 47 * 9, by = 60 + 42 * 3;
    L_redonda(bx, by, 45, 39, 0x4A3038, 0x32222A, 0x6A4850); L_linea((bx + 14) * 16, (by + 19) * 16, (bx + 32) * 16, (by + 19) * 16, 32, CT); L_linea((bx + 14) * 16, (by + 19) * 16, (bx + 21) * 16, (by + 12) * 16, 32, CT); L_linea((bx + 14) * 16, (by + 19) * 16, (bx + 21) * 16, (by + 26) * 16, 32, CT);
    Z_pon(bx, by, 48, 42, TK_BOR, 0);
    static const int16_t X[8] = { 4, 72, 126, 180, 292, 338, 0, 0 };
    U_boton(X[0], 230, 64, 38, T("VOLVER", "BACK"), CT, TK_VOL, 0);
    U_boton(X[1], 230, 50, 38, te.may ? "ABC" : "abc", te.may ? CC : CT, TK_MAY, 0);
    U_boton(X[2], 230, 50, 38, te.num ? "abc" : "#+=", CT, TK_NUM, 0);
    U_boton(X[3], 230, 108, 38, T("ESPACIO", "SPACE"), CT, TK_ESP, 0);
    U_boton(X[4], 230, 42, 38, "<", CT, TK_IZQ, 0);
    U_boton(X[5], 230, 42, 38, ">", CT, TK_DER, 0);
    U_fuerte(386, 230, 90, 38, "OK", 0x2A8A50, TK_OK, 0);
}
static void te_cierra(int ok) { en = EN_NADA; mr_cambio = 1; if (!ok) strcpy(te.t, te.ini); App_Texto(te.id, ok); }
static void te_da(int k)
{
    mr_cambio = 1;
    switch (k) {
    case TK_MAY: te.may = !te.may; return;
    case TK_NUM: te.num = !te.num; return;
    case TK_VOL: te_cierra(0); return;
    case TK_OK: te_cierra(1); return;
    case TK_IZQ: if (te.cur) te.cur--; return;
    case TK_DER: if (te.cur < te.n) te.cur++; return;
    case TK_BOR: if (te.cur) { memmove(te.t + te.cur - 1u, te.t + te.cur, te.n - te.cur + 1u); te.cur--; te.n--; if (!te.n) te.may = 1; } return;
    default: break;
    }
    if (te.n >= te.max) return;
    memmove(te.t + te.cur + 1u, te.t + te.cur, te.n - te.cur + 1u);
    te.t[te.cur++] = k == TK_ESP ? ' ' : (char)k;
    te.n++;
    te.may = 0;
}

/* aviso */
static struct { int id, malo, n, sel; const char *tit, *b[3]; char txt[240]; } di;
void Di_Abre(int id, const char *titulo, const char *texto, const char *b0, const char *b1, const char *b2, int malo)
{
    di.id = id; di.tit = titulo; di.b[0] = b0; di.b[1] = b1; di.b[2] = b2; di.malo = malo;
    di.n = b2 ? 3 : b1 ? 2 : 1; di.sel = -1;
    strncpy(di.txt, texto, sizeof di.txt - 1u);
    en = EN_DIA; mr_cambio = 1;
}
/* texto con vueltas de linea: devuelve la y de despues */
static int parrafo(int x, int y, int w, const char *s, int k, uint32_t c, int pinta)
{
    char b[100];
    while (*s) {
        uint32_t n = 0, corte = 0;
        while (s[n] && s[n] != '\n' && n < 98u) { b[n] = s[n]; b[n + 1u] = 0; if (L_ancho(b, k) > w) break; n++; if (s[n] == ' ' || !s[n] || s[n] == '\n') corte = n; }
        if (!corte) corte = n ? n : 1u;
        memcpy(b, s, corte); b[corte] = 0;
        if (pinta) L_txt(x, y, b, k, c);
        y += L_alto(k) + 4;
        s += corte;
        if (*s == ' ' || *s == '\n') s++;
    }
    return y;
}
static void di_pinta(void)
{
    const int h = parrafo(0, 0, 368, di.txt, 0, 0, 0) + 92, y = (LH - h) / 2;
    char t[96];
    sombra(0, 0, LW, LH);
    Z_borra();
    L_redonda(44, y, 392, h, CP2, CP, 0x46566A);
    U_corta(t, di.tit, 368, 1);
    L_txt(56, y + 10, t, 1, di.malo ? CAM : CT);
    parrafo(56, y + 34, 368, di.txt, 0, 0xC4CED8, 1);
    const int w = (368 - 8 * (di.n - 1)) / di.n;
    for (int i = 0; i < di.n; i++) {
        const int x = 56 + i * (w + 8);
        if (i == di.n - 1 && di.n > 1) U_fuerte(x, y + h - 48, w, 38, di.b[i], di.malo ? 0xB03030 : 0x2A7A9A, 1 + i, 0);
        else U_boton(x, y + h - 48, w, 38, di.b[i], CT, 1 + i, 0);
        if (di.sel == i) L_marco(x - 2, y + h - 50, w + 4, 42, CC);
    }
}
static void di_da(int b) { en = EN_NADA; mr_cambio = 1; App_Dialogo(di.id, b); }

/* menu */
static struct { int id, x, y, w, h, n, sel; const char *r; } me;
void Me_Abre(int id, int x, int y, const char *r)
{
    char b[64];
    int w = 120, n = 0;
    me.id = id; me.r = r; me.sel = -1;
    for (const char *p = r;; n++) { uint32_t k = 0; while (*p && *p != '|') { if (k < 62u) b[k++] = *p; p++; } b[k] = 0; const int a = L_ancho(b, 1) + 40; if (a > w) w = a; if (!*p++) { n++; break; } }
    me.n = n; me.w = w; me.h = n > 9 ? 26 : n > 7 ? 28 : 34;
    if (x + w > 476) x = 476 - w;
    if (y + n * me.h + 8 > 268) y = 268 - n * me.h - 8;
    me.x = x < 4 ? 4 : x; me.y = y < 2 ? 2 : y;
    en = EN_MENU; mr_cambio = 1;
}
static void me_pinta(void)
{
    char b[64];
    const char *p = me.r;
    Z_borra();
    L_redonda(me.x, me.y, me.w, me.n * me.h + 8, 0x2A3644, 0x222C38, 0x5A6C80);
    for (int i = 0; i < me.n; i++) {
        uint32_t k = 0;
        while (*p && *p != '|') { if (k < 62u) b[k++] = *p; p++; }
        if (*p) p++;
        b[k] = 0;
        const int y = me.y + 4 + i * me.h, si = b[0] == '*', ro = b[0] == '!';
        if (me.sel == i) L_caja(me.x + 3, y, me.w - 6, me.h, 0x2E5468);
        if (si) L_caja(me.x + 6, y + 8, 3, me.h - 16, CC);
        L_txt(me.x + 16, y + (me.h - L_alto(1)) / 2, b + (si || ro), 1, si ? CC : ro ? 0xF08080 : CT);
        Z_pon(me.x, y, me.w, me.h, 1, i);
    }
}
static void me_da(int i) { en = EN_NADA; mr_cambio = 1; App_Menu(me.id, i); }

/* ayuda: los temas de ayuda_txt.h, con la letra del lienzo y arrastrando */
static uint32_t ay_t;
static Lista ay_l = { .alto = 236 };
void Ma_Ayuda(uint32_t t) { ay_t = t; en = EN_AYU; ay_l.pos = ay_l.vel = 0; mr_cambio = 1; }
static int ay_texto(int y)                               /* pinta desde y; devuelve la y de despues */
{
    const char *s = ay_temas[ay_t].x[idioma ? 1 : 0];
    char pal[64];
    while (*s) {
        const int tit = *s == '#';
        if (tit) s++;
        int x = 14, c = 0;
        if (tit) y += 6;
        while (*s && *s != '\n') {                       /* palabra a palabra; las comillas cambian de color */
            uint32_t n = 0;
            while (*s == ' ') s++;
            const char *q = s;
            while (*q && *q != ' ' && *q != '\n' && n < 60u) { if (*q != '`') pal[n++] = *q; q++; }
            pal[n] = 0;
            const int w = L_ancho(pal, 1);
            if (x > 14 && x + w > 462) { x = 14; y += 22; }
            n = 0;
            for (; s < q; s++) {
                if (*s == '`') { pal[n] = 0; if (y > -24 && y < LH) x = L_txt(x, y, pal, 1, tit ? CC : c ? CAM : CT); else x += L_ancho(pal, 1); n = 0; c ^= 1; }
                else pal[n++] = *s;
            }
            pal[n] = 0;
            if (y > -24 && y < LH) x = L_txt(x, y, pal, 1, tit ? CC : c ? CAM : CT); else x += L_ancho(pal, 1);
            x += 6;
        }
        y += tit ? 26 : 27;
        if (*s) s++;
    }
    return y;
}
static void ay_pinta(void)
{
    L_caja(0, 0, LW, LH, CF);
    if (ay_t == 99u) {
        for (int i = 0; ay_temas[i].t[0]; i++) {
            const int x = 8 + 234 * (i & 1), y = 42 + 45 * (i / 2);
            L_redonda(x, y, 230, 41, CRA, CP2, 0x3A4858);
            L_txt(x + 14, y + 12, ay_temas[i].t[idioma ? 1 : 0], 1, CT);
            Z_pon(x, y, 230, 43, 1, i);
        }
    } else {
        const int y = 44 - ay_l.pos / 16;
        ay_l.total = ay_texto(y) - y + 16;
        Li_Barra(&ay_l, 474, 38, 230);
    }
    L_caja(0, 0, LW, 34, CP);
    L_caja(0, 33, LW, 1, CRA);
    L_linea(26 * 16, 10 * 16, 18 * 16, 17 * 16, 36, CT); L_linea(18 * 16, 17 * 16, 26 * 16, 24 * 16, 36, CT);
    L_txt(48, 9, ay_t == 99u ? T("AYUDA", "HELP") : ay_temas[ay_t].t[idioma ? 1 : 0], 1, CT);
    Z_pon(0, 0, 120, 36, 2, 0);
}
static void ay_atras(void) { if (ay_t == 99u) en = EN_NADA; else { ay_t = 99u; ay_l.pos = 0; } mr_cambio = 1; }

/* ---- lo que se toca, a la app o a lo que tenga encima ---- */
static void toque(int x, int y, int ev)
{
    static int de;                                       /* lo que habia encima al bajar el dedo */
    int g = 0;
    if (ev == EV_BAJA) de = (int)en;
    else if (de != (int)en) return;
    if (en == EN_NADA) { App_Toque(x, y, ev); return; }
    if (en == EN_AYU && ay_t != 99u && y > 36) { Li_Toque(&ay_l, y, ev); return; }
    if (en == EN_TEC) {
        const int k = ev == EV_BAJA ? Z_busca(x, y, 0) : 0;
        if (ev == EV_BAJA) { te.rk = k == TK_BOR || k == TK_IZQ || k == TK_DER ? k : 0; te.rep = ahora + 400u; if (k) te_da(k); }
        if (ev == EV_SUBE) { te.rk = 0; de = -1; }
        return;
    }
    if (ev != EV_BAJA) return;
    de = -1;                                             /* que el resto del toque no llegue a nada */
    const int a = Z_busca(x, y, &g);
    if (en == EN_DIA) { if (a) di_da(a - 1); }
    else if (en == EN_MENU) me_da(a ? g : -1);
    else if (en == EN_AYU) { if (a == 2) ay_atras(); else if (a == 1) { ay_t = (uint32_t)g; ay_l.pos = 0; mr_cambio = 1; } }
}
static int tecla_en(uint32_t k)                          /* con algo encima: EXIT lo quita, y el resto elige */
{
    const int ok = k == IC_KEY_MULTI || k == IC_KEY_MSCOPE || k == IC_KEY_PBT;
    if (en == EN_NADA) return 0;
    if (en == EN_TEC) { if (k == IC_KEY_EXIT) te_cierra(0); else if (ok) te_cierra(1); }
    else if (en == EN_DIA) { if (k == IC_KEY_EXIT) di_da(-1); else if (ok && di.sel >= 0) di_da(di.sel); }
    else if (en == EN_MENU) { if (k == IC_KEY_EXIT) me_da(-1); else if (ok && me.sel >= 0) me_da(me.sel); }
    else if (k == IC_KEY_EXIT) ay_atras();
    return 1;
}
static void te_usb(int k)                                /* el teclado USB (LINCE-BUS) */
{
    if (en == EN_NADA && App_Letra(0)) { App_Letra(k); if (k <= ' ' || k >= 127) return; }      /* la app abre su teclado, y la letra entra */
    if (en != EN_TEC) return;
    if (k == IC_BUS_ENTER) te_cierra(1);
    else if (k == IC_BUS_BKSP) te_da(TK_BOR);
    else if (k == IC_BUS_LEFT) te_da(TK_IZQ);
    else if (k == IC_BUS_RIGHT) te_da(TK_DER);
    else if (k > ' ' && k < 127) te_da(k);
    else if (k == ' ') te_da(TK_ESP);
}
static void mando(int cual, int d)
{
    static int ac;
    if (cual == MA_DIAL) { ac += d; d = ac / 8; ac %= 8; if (!d) return; }
    if (en == EN_NADA) { App_Mando(cual, d); return; }
    if (cual == MA_AF) return;
    mr_cambio = 1;
    const int s = d > 0 ? 1 : -1;
    if (en == EN_DIA) di.sel = di.sel < 0 ? 0 : (di.sel + s + di.n) % di.n;
    else if (en == EN_MENU) me.sel = me.sel < 0 ? 0 : (me.sel + s + me.n) % me.n;
    else if (en == EN_TEC) te_da(s > 0 ? TK_DER : TK_IZQ);
    else if (ay_t != 99u) { ay_l.pos += d * 22 * 16; Li_Lim(&ay_l); }
}

/* ---- de los ganchos al hilo ---- */
static struct { int16_t x, y; uint8_t ev; } q[32];       /* ev: 0-2 el dedo, 3 una tecla */
static volatile uint32_t qw, qr;
static volatile int32_t gi[4];
static uint32_t dedo;
int Mr_Pide(void) { return qr != qw; }
static int nuestro(void) { return m_on && pintado && !ic_launcher_open(); }
static void mete(int x, int y, uint32_t ev) { if (qw - qr >= 30u) return; q[qw % 32u].x = (int16_t)x; q[qw % 32u].y = (int16_t)y; q[qw % 32u].ev = (uint8_t)ev; __asm__ volatile ("" ::: "memory"); qw++; }
void on_touch(void)
{
    static int ux, uy;
    static uint32_t bajo;                                /* el toque empezo aqui: el que abre la app en la lista no cuenta */
    uint32_t x = 0, y = 0;
    const uint32_t t = (uint32_t)ic_touch(&x, &y);
    if (!nuestro()) { dedo = t; bajo = 0; return; }
    if (t && !dedo) bajo = 1;
#ifdef MARCO_RADIO
    if (t && !dedo) { mio = 1; ic_input_grab(1); }
    if (!t) mio = 0;
#endif
    if (!bajo) { dedo = t; return; }
    if (t) { if (!dedo || (int)x != ux || (int)y != uy) { if (!dedo || qw - qr < 20u) mete((int)x, (int)y, dedo ? EV_MUEVE : EV_BAJA); ux = (int)x; uy = (int)y; } }
    else if (dedo) { mete(ux, uy, EV_SUBE); bajo = 0; }
    dedo = t;
}
uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    if (!m_on) return k;
#ifdef MARCO_RADIO
    if (!k) tk = 0;
    if (k && k != prev && nuestro() && !mr_todo && !Mr_Encima()) { if (k != IC_KEY_EXIT && !App_Quiere(k)) { prev = k; return k; } tk = 1; ic_input_grab(1); }
    else if (k && k == prev && !COGE()) return k;
#endif
    if (k && k != prev && nuestro()) mete((int)k, 0, 3);
    prev = k;
    return 0;
}
int Mr_Apretada(uint32_t p) { uint8_t b[32]; return ic_front(b) && b[13u + p / 8u] >> (p & 7u) & 1u; }
void Mr_Cierra(void) { m_on = 0; }
__attribute__((weak)) int App_Jugando(void) { return 0; }
__attribute__((weak)) int App_Letra(int k) { (void)k; return 0; }
static void usb(void)                                    /* mandos y teclado USB: con el teclado abierto, letras; si no, arriba, abajo, elegir y salir */
{
    static uint32_t antes, luego;
    const int k = ic_bus_key(), tec = en == EN_TEC;
    const int le = !tec && en == EN_NADA && App_Letra(0);
    const uint32_t r = ic_bus_pad(2, 0, 0), p = tec ? 0u : le ? (ic_bus_pad(0, 0, 0) & 0x400Fu) | r : ic_bus_pad(0, 0, 0), n = p & ~antes;
    static char pc[64]; static uint32_t pi;
    if (!nuestro()) { antes = p; return; }
    Dat_Bus();
    if (k && (tec || le)) mete(k, 0, 4);
    if (tec) { if (!pc[pi]) { pi = 0; pc[0] = 0; ic_bus_told(pc, sizeof pc); } if (pc[pi]) mete(pc[pi++], 0, 4); }      /* lo que manda el ordenador, letra a letra */
    if (n & 0x4000u) mete(IC_KEY_EXIT, 0, 3);
    if (!App_Jugando() && !tec) {
        if (n) luego = ahora + 400u;
        const uint32_t q = p && (int32_t)(ahora - luego) >= 0 ? (luego = ahora + 90u, p & 15u) : n;
        if (q & 3u) gi[MA_MULTI] += q & 1u ? -1 : 1;
        if (q & 12u) gi[MA_PBT] += q & 4u ? -1 : 1;
        if ((n & 0x1010u) && k != ' ' && !(k > ' ' && k < 127)) mete(IC_KEY_MULTI, 0, 3);
        if (n & r & 32u) mete(IC_KEY_EXIT, 0, 3);
    }
    antes = p;
}
void Mr_Reserva(void)
{
    static const uint32_t F[8] = { CF, CP, CP2, 0x1C3A4C, 0x1C4458, 0x222C38, 0x2E5468, 0x24303E }, L[4] = { CT, CG, CC, CAM };
    lz = mr_fb; ly0 = 0; ly1 = LH;
    L_redonda(0, 0, 60, 38, CRA, CP2, 0x46566A); L_redonda(0, 0, 60, 200, CP2, CP, 0x46566A); L_redonda(0, 0, 60, 100, 0x2A3644, 0x222C38, 0x5A6C80); L_redonda(0, 0, 60, 28, 0x3A4654, 0x2C3846, CC);
    U_fuerte(0, 0, 80, 38, "OK", 0x2A8A50, 0, 0); U_fuerte(0, 0, 80, 38, "OK", 0xB03030, 0, 0); U_fuerte(0, 0, 80, 38, "OK", 0x2A7A9A, 0, 0);
    for (int i = 0; i < 8; i++) for (int k = 0; k < 4; k++) { L_caja(0, 0, 90, 24, F[i]); L_txt(2, 2, "aeSm", k & 1 ? 0 : 1, L[k]); }
}
void Mr_Paleta(void) { pal_pide = 1; }
int Mr_Ahora(int a, int b) { return ic_gfx_copy(0, (uint32_t)a, LW, (uint32_t)(b - a), mr_fb + a * LW, 1); }

static void hilo(void *a)
{
    (void)a;
    static uint32_t abierta, dx, dy, t_baja, quieto;
    static int32_t gu[4];
    Dat_Carga();
    mr_fb = ic_alloc(LW * LH);
    if (!mr_fb || !App_Empieza()) { ic_log("marco.sin_memoria"); return; }
    listo = 1;
    ic_log(App_marca);
    for (;;) {
        if (ic_module_stopping()) { if (abierta) App_Cierra(); return; }
        const uint32_t on = m_on && !ic_launcher_open();
        if (m_on && !abierta) { abierta = 1; en = EN_NADA; for (int i = 0; i < 4; i++) gu[i] = gi[i]; qr = qw; App_Abre(); mr_cambio = 1; }
        if (!m_on && abierta) { abierta = 0; App_Cierra(); }
        while (qr != qw && on) {
            const uint32_t i = qr % 32u;
            const int x = q[i].x, y = q[i].y, ev = q[i].ev;
            qr++;
            if (ev == 4) { te_usb(x); continue; }
            if (ev == 3) { if (!tecla_en((uint32_t)x) && !App_Tecla((uint32_t)x) && x == IC_KEY_EXIT) Mr_Cierra(); continue; }
            if (ev == EV_BAJA) { dx = (uint32_t)x; dy = (uint32_t)y; t_baja = ahora | 1u; quieto = 1; }
            if (ev == EV_MUEVE && quieto) { const int p = x - (int)dx, r = y - (int)dy; if (p * p + r * r > 80) quieto = 0; }
            if (ev == EV_SUBE) t_baja = 0;
            toque(x, y, ev);
        }
        if (on && t_baja && quieto && (int32_t)(ahora - t_baja) > 500) { t_baja = 0; toque((int)dx, (int)dy, EV_LARGA); }
        for (int i = 0; i < 4; i++) { const int32_t d = gi[i] - gu[i]; gu[i] += d; if (d && on) mando(i, (int)d); }
        if (en == EN_TEC) {
            static uint32_t pa;
            if (te.rk && (int32_t)(ahora - te.rep) >= 0) { te.rep = ahora + 70u; te_da(te.rk); }
            if (ahora / 500u != pa) { pa = ahora / 500u; mr_cambio = 1; }
        }
        if (en == EN_AYU) Li_Paso(&ay_l);
        if (to_ms && (int32_t)(ahora - to_ms) > 2500) { to_ms = 0; mr_cambio = 1; }
        if (abierta) App_Paso();
        if (abierta && pal_pide && !pal_hecha) { pal_pide = 0; pintado = 0; pal_hecha = 1; }
        if (on && !pal_hecha && (mr_cambio || olvida)) {
            pintando = 1;
            if (olvida) { olvida = 0; L_olvida(); if (mr_colores) mr_colores(); }
            mr_cambio = 0;
            lz = mr_fb; ly0 = 0; ly1 = LH;
            Z_borra();
            if (en == EN_TEC) te_pinta();
            else if (en == EN_AYU) ay_pinta();
            else { App_Pinta(); if (en == EN_DIA) di_pinta(); else if (en == EN_MENU) me_pinta(); to_pinta(); }
            if (!pal_hecha && ic_gfx_copy(0, 0, LW, LH, mr_fb, 1)) pintado = 1; else mr_cambio = 1;
            pintando = 0;
            ms_hilo += 5u;
        } else {
            const uint32_t p = abierta ? mr_prisa : 0u;
            mr_prisa = 0;
            if (p < 2u) ic_sleep_ms(dormido ? 40 : p ? 1 : 5);
            ms_hilo += p ? 1u : 5u;
        }
    }
}
static volatile uint32_t b0;                             /* los bloques de sonido ya sumados a `ahora` */
uint32_t Mr_Fino(void)
{
    uint32_t a, b;
    do { a = ahora; b = b0; __asm__ volatile ("" ::: "memory"); } while (a != ahora || b != b0);
    const uint32_t d = (bloques - b) * 3u / 4u;
    return a + (d < 60u ? d : 60u);
}
void on_tick(void)
{
    static uint32_t empezado, ui_ok, epoch, h0, resto, seco, shown, abierta;
    if (!empezado) {
        empezado = 1;
        ic_thread_start(hilo, 0, 16384);
    }
    if (!ui_ok)                               /* con la lista de apps aun en pantalla dice que no: se pide otra vez */
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
    const uint32_t db = bloques - b0, dh = ms_hilo - h0;
    b0 += db; h0 += dh;
    seco = db ? 0u : seco + dh;
    resto += db * 3u;
    uint32_t dt = resto / 4u;
    resto &= 3u;
    if (seco > 200u) dt = dh;
    ahora += dt;
    if (!listo || !ui_ok) return;
    App_Tick(ahora, (int)m_on);
    usb();
    if (ic_launcher_open()) return;
    if (ic_launcher_epoch() != epoch) { epoch = ic_launcher_epoch(); shown = 0; if (m_on) abrir = 1; }
    if (!m_on) {
        if (abierta) { abierta = 0; ic_input_grab(0); ic_overlay_show(0); shown = 0; pintado = 0; ic_log("marco.off"); }
        return;
    }
    if (!abierta) { abierta = 1; abrir = 1; ic_input_grab(1); ic_log("marco.on"); }
    static uint32_t pulso, pulso_ms;
    if (pulso != ms_hilo) { pulso = ms_hilo; pulso_ms = ahora; }
#ifdef MARCO_RADIO
    static uint32_t cogia;                               /* al cogerlo todo, el dial empieza a contar; al soltarlo, es de la radio */
    const uint32_t coge = COGE() != 0;
    if (shown && coge != cogia) { cogia = coge; ic_input_grab((int)coge); }
    if (shown && !coge && ahora - pulso_ms > 3000u) { m_on = 0; return; }
    if (shown && coge && !ic_input_grabbed()) {
#else
    if (shown && !ic_input_grabbed()) {
#endif                  /* EXIT dos veces: el cargador suelta la pantalla. Aqui EXIT es volver atras: solo se cierra si la app se ha quedado parada */
        if (ahora - pulso_ms > 3000u) { m_on = 0; return; }
        ic_input_grab(1);
    }
    if (abrir || pal_hecha) {                            /* la capa, de nuevo: los colores se olvidan */
        if (pintando) return;
        ic_overlay_show(0);
        ic_overlay_open(0, 272);
        ic_overlay_window(0, 272);
        ic_input_grab(1);
        for (int i = 0; i < 4; i++) (void)ic_dial_delta((int[]){ IC_DIAL_MAIN, IC_DIAL_MULTI, IC_DIAL_PBT, IC_DIAL_AF }[i]);
        shown = pintado = 0;
        olvida = 1;
        abrir = pal_hecha = 0;
#ifdef MARCO_RADIO
        cogia = 2;                                       /* en cuanto se vea, el dial vuelve a la radio: sin esto, hasta el primer toque no */
#endif
        return;
    }
    static const int G[4] = { IC_DIAL_MAIN, IC_DIAL_MULTI, IC_DIAL_PBT, IC_DIAL_AF };
    for (int i = 0; i < 4; i++) { const int d = ic_dial_delta(G[i]); if (d && COGE()) gi[i] += d; }
    if (pintado && !shown) { ic_overlay_show(1); shown = 1; }
}
void on_launch(void) { m_on = !m_on; }
void on_stop(void) { m_on = 0; App_Para(); ic_sound_stop(); ic_input_grab(0); ic_log("marco.stop"); }
