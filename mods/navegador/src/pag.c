/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver pag.h */
#include <string.h>
#include "pag.h"
#include "../../comun/panel/lienzo.h"
typedef struct { uint8_t alto, primera, n; const uint16_t *p; const uint8_t *a, *b; } Letra;
#define SOLO_TEXTO
#include "../../comun/panel/letra.h"
Lin *pg_l; uint32_t pg_n, pg_alto; Zona pg_z[N_ZO]; uint32_t pg_nz, pg_sel;
#define FONDO 0xF4F1EAu
#define TINTA 0x1B1F24u
#define SUAVE 0x5E6670u
#define ENLA  0x0B57B7u
#define RAYA  0xB9B4A8u
/* ---- letras a cualquier tamano, a partir de la de 12 o la de 15 ---- */
static const char BASE[65] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";      /* 0xC0..0xFF */
static char pieza(uint8_t c, int *ac, int *chica)        /* la letra que se pinta */
{
    *ac = 0; *chica = 0;
    if (c < 0x80u) return (char)c;
    if (c >= 0xC0u) { static const uint8_t A[64] = { 1,2,3,4,5,6,0,7, 1,2,3,5,1,2,3,5, 0,4,1,2,3,4,5,0, 0,1,2,3,5,2,0,0, 1,2,3,4,5,6,0,7, 1,2,3,5,1,2,3,5, 0,4,1,2,3,4,5,0, 0,1,2,3,5,2,0,5 }; *ac = A[c - 0xC0u]; return BASE[c - 0xC0u]; }
    switch (c) { case 0x80: *ac = 8; return 'C'; case 0xA1: *ac = 9; return '!'; case 0xBF: *ac = 9; return '?'; case 0xBA: *chica = 1; return 'o'; case 0xB0: *chica = 1; return 'o'; case 0xAA: *chica = 1; return 'a';
    case 0xB9: *chica = 1; return '1'; case 0xB2: *chica = 1; return '2'; case 0xB3: *chica = 1; return '3'; case 0xB7: *ac = 10; return '.'; case 0xB4: return '\''; default: return ' '; }
}
static const Letra *cual(int alto) { return &LETRAS[alto > 13]; }
static int an(uint8_t c, int alto)
{
    int ac, ch; const Letra *const l = cual(alto); const uint32_t i = (uint8_t)pieza(c, &ac, &ch) - l->primera; const int a = i < l->n ? l->a[i] : 6;
    if (ch) alto = alto * 2 / 3;
    return alto == l->alto ? a : (a * alto + l->alto / 2) / l->alto;
}
static void raya(int x, int y, int w, int g, uint32_t c) { L_caja(x, y, w, g < 1 ? 1 : g, c); }
static int gl(int x, int y, uint8_t c, int alto, uint32_t rgb, int neg)
{
    static const uint8_t T4[4] = { 0, 5, 11, 16 };
    int ac, ch; const Letra *const l = cual(alto); const uint32_t i = (uint8_t)pieza(c, &ac, &ch) - l->primera;
    const int w0 = an(c, alto), tot = alto;
    if (i >= l->n) return x + w0;
    if (ch) alto = alto * 2 / 3;
    const int sw = l->a[i], f = (sw + 3) / 4, sh = l->alto; const uint8_t *const b = l->b + l->p[i];
#define SRC(q, j) ((q) < 0 || (j) < 0 || (q) >= sw || (j) >= sh ? 0 : T4[b[(j) * f + ((q) >> 2)] >> (6 - 2 * ((q) & 3)) & 3])
    const int vuelta = ac == 9, sube = ac == 10 ? -tot / 4 : vuelta ? tot / 6 : 0;
    if (alto == sh) { for (int j = 0; j < sh; j++) for (int q = 0; q < w0 + neg; q++) { const int jj = vuelta ? sh * 3 / 4 + 1 - j : j, a = SRC(q, jj), v = neg && SRC(q - 1, jj) > a ? SRC(q - 1, jj) : a; if (v) L_punto(x + q, y + j + sube, rgb, v); } }
    else {                                               /* entre los cuatro puntos mas cercanos */
        const int paso = (sh << 8) / alto, gr = neg ? alto / 14 + 1 : 0;
        for (int j = 0; j < alto; j++) {
            const int yy = y + j + sube; if (yy < ly0 || yy >= ly1) continue;
            const int sy = (vuelta ? (sh * 3 / 4 + 1) * 256 - j * paso : j * paso) + paso / 2 - 128, jy = sy >> 8, fy = sy & 255;
            for (int q = 0; q < w0 + gr; q++) {
                int m = 0;
                for (int g = 0; g <= gr; g += gr ? gr : 1) { const int sx = (q - g) * paso + paso / 2 - 128, jx = sx >> 8, fx = sx & 255; const int v = ((SRC(jx, jy) * (256 - fx) + SRC(jx + 1, jy) * fx) * (256 - fy) + (SRC(jx, jy + 1) * (256 - fx) + SRC(jx + 1, jy + 1) * fx) * fy) >> 16; if (v > m) m = v; }
                if (m > 0) L_punto(x + q, yy, rgb, m > 16 ? 16 : m);
            }
        }
    }
    if (ac && ac < 9) {                                  /* la tilde, encima o debajo */
        const int g = tot >= 28 ? 3 : tot >= 20 ? 2 : 1, may = c < 0xE0u && c >= 0xC0u, m = x + w0 / 2, ty = may ? y + (tot >= 15 ? 0 : -1) : y + tot * 3 / 15;
        if (ac == 1 || ac == 2) for (int k = 0; k < 2 + g; k++) raya(m - g + (ac == 1 ? k : 1 + g - k), ty - 1 - g + k, g + 1, 1, rgb);
        else if (ac == 3) for (int k = 0; k < 2 + g; k++) { raya(m - k - 1, ty - 1 - g + k, g, 1, rgb); raya(m + k, ty - 1 - g + k, g, 1, rgb); }
        else if (ac == 4) { raya(m - 2 * g - 1, ty - 1, 2 * g, g, rgb); raya(m - g, ty - 1 - g, 2 * g, g, rgb); raya(m + g, ty - 1, g + 1, g, rgb); }
        else if (ac == 5) { raya(m - 2 * g, ty - 1 - g, g + 1, g + 1, rgb); raya(m + g, ty - 1 - g, g + 1, g + 1, rgb); }
        else if (ac == 6) { raya(m - g, ty - 2 - g, 2 * g, 1, rgb); raya(m - g, ty - 1, 2 * g, 1, rgb); raya(m - g - 1, ty - 1 - g, 1, g, rgb); raya(m + g, ty - 1 - g, 1, g, rgb); }
        else if (ac == 7) { raya(m, y + tot * 12 / 15, g, g + 1, rgb); raya(m - g, y + tot * 13 / 15 + 1, g + 1, g, rgb); }
        else { raya(x - 1, y + tot * 6 / 15, w0 * 3 / 4, g, rgb); raya(x - 1, y + tot * 9 / 15, w0 * 3 / 4, g, rgb); }
    }
    return x + w0;
}
int Lt_Ancho(const char *s, int alto) { int w = 0; for (; *s; s++) w += an((uint8_t)*s, alto); return w; }
int Lt_Txt(int x, int y, const char *s, int alto, uint32_t rgb, int neg) { for (; *s; s++) x = gl(x, y, (uint8_t)*s, alto, rgb, neg); return x; }

/* ---- repartir en lineas ---- */
static int tam(uint8_t est, int letra) { static const uint8_t T[8] = { 16, 26, 22, 19, 17, 16, 16, 16 }; const int t = letra * T[est >> 3 & 7] / 16; return est & ES_SUAVE ? t * 13 / 16 < 12 ? 12 : t * 13 / 16 : t; }
static int c_ancho(const Campo *c, int letra, int max)
{
    int w = letra * 12;
    if (c->tipo == C_MARCA || c->tipo == C_RADIO) return letra + 6;
    if (c->tipo == C_ENVIA) w = Lt_Ancho(c->valor, letra) + letra + 6; else if (c->tipo == C_LISTA) w = letra * 10;
    return w > max ? max : w;
}
#define SAN(s) ((s) * letra * 5 / 4 > ancho / 2 ? ancho / 2 : (s) * letra * 5 / 4)
void Pg_Parte(const Pagina *p, int letra, int ancho)
{
    uint8_t est = 0x80, san = 0; uint16_t enl = 0;
    uint32_t i = 0, y = 6;
    pg_n = 0;
    while (i < p->n && pg_n < N_LIN - 1u) {
        Lin *const l = &pg_l[pg_n];
        l->ini = i; l->y = y; l->est = est; l->enl = enl; l->san = san;
        int x = SAN(san), h = tam(est, letra), fin = 0;
        uint32_t cor = 0; uint8_t c_est = est, c_san = san; uint16_t c_enl = enl;        /* donde se puede cortar */
        while (i < p->n && !fin) {
            const uint8_t c = p->d[i]; const uint32_t a = i; int w = 0;
            i++;
            if (c >= 32u) { w = an(c, tam(est, letra)) ; if (tam(est, letra) > h) h = tam(est, letra); }
            else {
                const uint8_t *const d = p->d + i; i += M_LARGO[c];
                switch (c) {
                case M_ESTILO: est = d[0]; break;
                case M_ENLACE: enl = (uint16_t)((d[0] | d[1] << 8) + 1); break;
                case M_FOTO: enl = (uint16_t)((d[0] | d[1] << 8) + 1); w = letra * 2; break;
                case M_FIN_E: enl = 0; break;
                case M_LINEA: fin = 1; break;
                case M_PARRAFO: fin = 2; break;
                case M_RAYA: fin = 1; break;
                case M_MAS: san++; if (x < SAN(san) && a == l->ini) x = SAN(san); break;
                case M_MENOS: if (san) san--; break;
                case M_PUNTO: x = SAN(san); break;
                case M_CELDA: w = letra; break;
                case M_CAMPO: w = c_ancho(&p->cam[d[0]], letra, ancho - 8) + 4; if (h < letra + 10) h = letra + 10; break;
                default: break;
                }
            }
            if (x + w > ancho && x > SAN(l->san)) {     /* no cabe: a la linea siguiente, desde el ultimo hueco */
                if (c == ' ') { fin = 1; break; }
                if (cor) { i = cor; est = c_est; enl = c_enl; san = c_san; } else { i = a; if (c == M_FOTO) enl = c_enl; }
                fin = 1; break;
            }
            x += w;
            if (c == ' ' || c == '-' || c == M_CELDA || c == M_CAMPO) { cor = i; c_est = est; c_enl = enl; c_san = san; }
        }
        l->h = (uint16_t)(h * 21 / 16 + (fin == 2 ? letra * 5 / 8 : 0));
        y += l->h; pg_n++;
        if (i == l->ini) i++;                            /* por si acaso: siempre adelante */
    }
    pg_l[pg_n].ini = p->n; pg_l[pg_n].y = y; pg_l[pg_n].h = 0;
    pg_alto = y + 10u;
}
uint32_t Pg_Donde(uint32_t y) { uint32_t a = 0, b = pg_n; while (a + 1u < b) { const uint32_t m = (a + b) / 2u; if (pg_l[m].y <= y) a = m; else b = m; } return a; }
uint32_t Pg_Linea(uint32_t o) { uint32_t a = 0, b = pg_n; while (a + 1u < b) { const uint32_t m = (a + b) / 2u; if (pg_l[m].ini <= o) a = m; else b = m; } return a; }

/* ---- pintar ---- */
static void zona(int x0, int y0, int x1, int y1, uint32_t que, int tipo) { if (x1 > x0 && pg_nz < N_ZO) pg_z[pg_nz++] = (Zona){ (int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1, (uint16_t)que, (uint8_t)tipo }; }
static void caja_campo(const Campo *c, int x, int y, int w, int letra)
{
    const int h = letra + 8; char t[64]; const char *s = c->tipo == C_LISTA ? c->rot : c->valor;
    if (c->tipo == C_MARCA || c->tipo == C_RADIO) { L_marco(x, y + 4, letra, letra, TINTA); if (c->si) L_caja(x + 3, y + 7, letra - 6, letra - 6, ENLA); return; }
    if (c->tipo == C_ENVIA) L_redonda(x, y, w, h, 0x3A78C4, 0x2A5E9E, 0x1D4470); else { L_caja(x, y, w, h, 0xFFFFFF); L_marco(x, y, w, h, 0x7C8590); }
    uint32_t k = 0; int an_t = 0;
    for (; s[k] && k < 63u; k++) { an_t += an((uint8_t)s[k], letra); if (an_t > w - 8 - (c->tipo == C_LISTA ? letra : 0)) break; t[k] = s[k]; }
    t[k] = 0;
    Lt_Txt(x + (c->tipo == C_ENVIA ? (w - Lt_Ancho(t, letra)) / 2 : 5), y + 4, t, letra, c->tipo == C_ENVIA ? 0xFFFFFFu : TINTA, 0);
    if (c->tipo == C_LISTA) for (int j = 0; j < 5; j++) L_caja(x + w - letra + j, y + h / 2 - 2 + j, 10 - 2 * j, 1, TINTA);
}
void Pg_Pinta(const Pagina *p, int letra, int ancho, int desde, int y0, int y1)
{
    const int X = 8, a0 = ly0, a1 = ly1;
    ly0 = y0; ly1 = y1; pg_nz = 0;
    L_caja(0, y0, LW, y1 - y0, FONDO);
    for (uint32_t n = Pg_Donde((uint32_t)(desde < 0 ? 0 : desde)); n < pg_n; n++) {
        const Lin *const l = &pg_l[n];
        const int y = y0 + (int)l->y - desde;
        if (y >= y1) break;
        uint8_t est = l->est; uint32_t enl = l->enl, san = l->san; int x = X + SAN((int)san), x0 = x, foto = 0;
        const int alto = l->h;
#define FINZ() do { if (enl) { zona(x0, y, x, y + alto, enl - 1u, foto ? M_FOTO : M_ENLACE); if (!foto) L_caja(x0, y + tam(est, letra) + 1, x - x0, 1, pg_sel == enl ? 0xC02020u : 0x9DB8DAu); } } while (0)
        for (uint32_t i = l->ini; i < pg_l[n + 1u].ini;) {
            const uint8_t c = p->d[i++];
            if (c >= 32u) {
                const int t = tam(est, letra);
                x = gl(x, y, c, t, enl ? pg_sel == enl ? 0xC02020u : ENLA : est & ES_SUAVE ? SUAVE : TINTA, (est & ES_NEGRITA) && !(est >> 3 & 7)); continue;
            }
            const uint8_t *const d = p->d + i; i += M_LARGO[c];
            switch (c) {
            case M_ESTILO: est = d[0]; break;
            case M_ENLACE: FINZ(); enl = (uint32_t)(d[0] | d[1] << 8) + 1u; foto = 0; x0 = x; break;
            case M_FOTO: FINZ(); enl = (uint32_t)(d[0] | d[1] << 8) + 1u; foto = 1; x0 = x;
                L_marco(x + 1, y + 1, letra * 7 / 4, letra, ENLA); L_caja(x + 4, y + letra - 3, letra * 7 / 4 - 6, 2, 0x5C9A50); L_caja(x + letra, y + 4, letra / 5 + 1, letra / 5 + 1, 0xD8A020); x += letra * 2; break;      /* un cuadrito */
            case M_FIN_E: FINZ(); enl = 0; foto = 0; break;
            case M_RAYA: L_caja(X, y + alto / 2, ancho, 1, RAYA); break;
            case M_MAS: san++; if (x < X + SAN((int)san) && i - 1u == l->ini) x = X + SAN((int)san); break;
            case M_MENOS: if (san) san--; break;
            case M_PUNTO: x = X + SAN((int)san);
                if (!d[0]) { const int g = letra / 5 + 1; L_caja(x - letra * 3 / 4, y + letra / 2, g, g, SUAVE); }
                else { char b[5]; int k = 0; if (d[0] > 99) b[k++] = (char)('0' + d[0] / 100); if (d[0] > 9) b[k++] = (char)('0' + d[0] / 10 % 10); b[k++] = (char)('0' + d[0] % 10); b[k++] = '.'; b[k] = 0; Lt_Txt(x - 4 - Lt_Ancho(b, letra), y, b, letra, SUAVE, 0); }
                break;
            case M_CELDA: L_caja(x + letra / 2, y, 1, letra + 2, RAYA); x += letra; break;
            case M_CAMPO: { const int w = c_ancho(&p->cam[d[0]], letra, ancho - 8); caja_campo(&p->cam[d[0]], x, y, w, letra); zona(x, y, x + w, y + letra + 8, d[0], M_CAMPO); x += w + 4; break; }
            default: break;
            }
        }
        FINZ();
    }
    ly0 = a0; ly1 = a1;
}
