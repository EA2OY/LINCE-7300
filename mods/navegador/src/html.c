/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver html.h. Lee HTML5 sin montar el arbol: etiquetas, atributos, entidades y espacios como manda la norma, en una pasada */
#include <string.h>
#include "html.h"
const uint8_t M_LARGO[32] = { [M_ESTILO] = 1, [M_ENLACE] = 2, [M_FOTO] = 2, [M_CAMPO] = 1, [M_PUNTO] = 1 };
static const uint8_t *h; static uint32_t N;
static Pagina *P;
static int utf8;
static struct { uint8_t rompe, blanco, hay, fija, cruda, ne, sup, titulo_n; int neg, suave, th, form; uint32_t en; } e;      /* rompe: 1 linea, 2 parrafo, pendientes */
static uint8_t estilo_puesto;
static struct { uint8_t num; uint16_t n; } lis[8]; static uint32_t nl;
static char min(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }
static int bl(int c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t' || c == '\f'; }
static int igual(const char *a, uint32_t n, const char *b) { uint32_t i = 0; for (; i < n && b[i]; i++) if (min(a[i]) != b[i]) return 0; return i == n && !b[i]; }
static void oct(uint32_t c) { if (P->n < P->cabe) P->d[P->n++] = (uint8_t)c; }
static void marca(uint32_t m, uint32_t a, uint32_t b)
{
    const uint32_t l = M_LARGO[m];
    if (P->n + 1u + l > P->cabe) return;
    oct(m); if (l) oct(a); if (l > 1u) oct(b);
}
static uint8_t estilo(void) { return (uint8_t)(0x80u | (e.neg > 0 ? ES_NEGRITA : 0) | (e.fija ? ES_FIJA : 0) | (e.suave > 0 ? ES_SUAVE : 0) | e.titulo_n << 3); }
static void rompe(int k) { if (e.hay && e.rompe < k) e.rompe = (uint8_t)k; e.blanco = 1; }
static void suelta(void)                                 /* antes de poner algo: el salto y el estilo que faltan */
{
    if (e.rompe) { marca(e.rompe == 2 ? M_PARRAFO : M_LINEA, 0, 0); e.rompe = 0; }
    const uint8_t s = estilo();
    if (s != estilo_puesto) { marca(M_ESTILO, s, 0); estilo_puesto = s; }
    e.hay = 1;
}
static void letra(uint32_t c)
{
    if (c == ' ' && !e.fija) { if (!e.blanco) { suelta(); oct(' '); e.blanco = 1; } return; }
    suelta(); oct(c); e.blanco = 0;
}
static void letras(const char *s) { for (; *s; s++) letra((uint8_t)*s); }
static const char EXT[] = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiJjJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
static const struct { uint16_t c; char t[5]; } RARO[] = { { 0xA9, "(c)" }, { 0xAB, "\"" }, { 0xBB, "\"" }, { 0xAE, "(R)" }, { 0xB1, "+/-" }, { 0xB5, "u" }, { 0xBC, "1/4" }, { 0xBD, "1/2" }, { 0xBE, "3/4" }, { 0xC6, "AE" }, { 0xE6, "ae" }, { 0xDF, "ss" }, { 0xD7, "x" }, { 0xF7, "/" },
    { 0xD0, "D" }, { 0xF0, "d" }, { 0xDE, "Th" }, { 0xFE, "th" }, { 0xD8, "O" }, { 0xF8, "o" }, { 0xA3, "GBP" }, { 0xA7, "S." }, { 0xB6, "" }, { 0xAC, "-" }, { 0xA6, "|" }, { 0x2018, "'" }, { 0x2019, "'" }, { 0x201A, "," }, { 0x201C, "\"" }, { 0x201D, "\"" }, { 0x201E, "\"" }, { 0x2039, "<" }, { 0x203A, ">" },
    { 0x2010, "-" }, { 0x2011, "-" }, { 0x2012, "-" }, { 0x2013, "-" }, { 0x2014, "-" }, { 0x2015, "-" }, { 0x2212, "-" }, { 0x2026, "..." }, { 0x2122, "(TM)" }, { 0x2190, "<-" }, { 0x2192, "->" }, { 0x2191, "^" }, { 0x2193, "v" }, { 0x21D2, "=>" }, { 0x2264, "<=" }, { 0x2265, ">=" }, { 0x2260, "!=" }, { 0x2032, "'" }, { 0x2033, "\"" }, { 0x3A9, "ohm" }, { 0x3BC, "u" }, { 0x2126, "ohm" } };
static void punto(uint32_t c)                            /* un caracter Unicode, con las letras que hay */
{
    if (c < 0x80u) { if (c >= 32u) letra(c); return; }
    if (c >= 0x80u && c < 0xA0u) { static const uint16_t W[32] = { 0x20AC, 0, 0x201A, 0x192, 0x201E, 0x2026, 0, 0, 0, 0, 0x160, 0x2039, 0x152, 0, 0x17D, 0, 0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0, 0x2122, 0x161, 0x203A, 0x153, 0, 0x17E, 0x178 }; if (W[c - 0x80u]) punto(W[c - 0x80u]); return; }
    if (c == 0xA0u || (c >= 0x2000u && c <= 0x200Au) || c == 0x202Fu || c == 0x3000u) { suelta(); if (P->n && P->d[P->n - 1u] != ' ') oct(' '); return; }
    if (c == 0xADu || (c >= 0x200Bu && c <= 0x200Fu) || c == 0x2060u || (c >= 0xFE00u && c <= 0xFE0Fu) || c == 0xFEFFu) return;
    for (uint32_t i = 0; i < sizeof RARO / sizeof *RARO; i++) if (RARO[i].c == c) { letras(RARO[i].t); return; }
    if (c < 0x100u) { letra(c); return; }
    if (c == 0x20ACu) { letra(0x80); return; }
    if (c == 0x152u || c == 0x153u) { letras(c & 1u ? "oe" : "OE"); return; }
    if (c < 0x180u) { letra((uint8_t)EXT[c - 0x100u]); return; }
    if (c == 0x2022u || c == 0x25CFu || c == 0x25AAu || c == 0x2219u || c == 0x22C5u) { letra(0xB7); return; }
    if (c >= 0x2000u && c < 0x3000u) return;             /* dibujitos */
    if (c >= 0xE000u) return;
    if (P->n && P->d[P->n - 1u] == 0xB7u && !e.blanco) return;      /* de un alfabeto que no se tiene: un punto por palabra */
    letra(0xB7);
}
static const struct { char n[8]; uint16_t c; } ENT[] = { { "amp", '&' }, { "lt", '<' }, { "gt", '>' }, { "quot", '"' }, { "apos", '\'' }, { "nbsp", 0xA0 }, { "iexcl", 0xA1 }, { "cent", 0xA2 }, { "pound", 0xA3 }, { "copy", 0xA9 }, { "ordf", 0xAA }, { "laquo", 0xAB }, { "reg", 0xAE }, { "deg", 0xB0 }, { "plusmn", 0xB1 }, { "sup2", 0xB2 }, { "sup3", 0xB3 },
    { "acute", 0xB4 }, { "micro", 0xB5 }, { "middot", 0xB7 }, { "ordm", 0xBA }, { "raquo", 0xBB }, { "frac12", 0xBD }, { "iquest", 0xBF }, { "times", 0xD7 }, { "divide", 0xF7 }, { "szlig", 0xDF }, { "euro", 0x20AC }, { "ndash", 0x2013 }, { "mdash", 0x2014 }, { "lsquo", 0x2018 }, { "rsquo", 0x2019 }, { "ldquo", 0x201C }, { "rdquo", 0x201D }, { "bull", 0x2022 },
    { "hellip", 0x2026 }, { "trade", 0x2122 }, { "larr", 0x2190 }, { "uarr", 0x2191 }, { "rarr", 0x2192 }, { "darr", 0x2193 }, { "minus", 0x2212 }, { "le", 0x2264 }, { "ge", 0x2265 }, { "ne", 0x2260 }, { "shy", 0xAD }, { "zwnj", 0x200C }, { "omega", 0x3A9 }, { "ohm", 0x3A9 }, { "ccedil", 0xE7 }, { "Ccedil", 0xC7 }, { "aelig", 0xE6 }, { "oslash", 0xF8 }, { "aring", 0xE5 }, { "Aring", 0xC5 },
    { "thinsp", 0x2009 }, { "emsp", 0x2003 }, { "ensp", 0x2002 }, { "check", 0x2713 }, { "lsaquo", 0x2039 }, { "rsaquo", 0x203A }, { "sect", 0xA7 } };
static uint32_t entidad(const uint8_t *a, uint32_t n, uint32_t *c)      /* detras de &: cuantos octetos ocupa, o 0 */
{
    uint32_t i = 0, v = 0;
    if (!n) return 0;
    if (a[0] == '#') {
        const int hex = n > 1u && (a[1] | 32) == 'x'; const uint32_t de = hex ? 2u : 1u;
        for (i = de; i < n && i < 10u; i++) { const int k = a[i] >= '0' && a[i] <= '9' ? a[i] - '0' : hex && (a[i] | 32) >= 'a' && (a[i] | 32) <= 'f' ? (a[i] | 32) - 'a' + 10 : -1; if (k < 0) break; v = v * (hex ? 16u : 10u) + (uint32_t)k; }
        if (i == de) return 0;
        *c = v; return i < n && a[i] == ';' ? i + 1u : i;
    }
    while (i < n && i < 9u && ((a[i] | 32) >= 'a' && (a[i] | 32) <= 'z' ? 1 : a[i] >= '0' && a[i] <= '9')) i++;
    if (!i || i >= n || a[i] != ';') { if (n >= 3u && !memcmp(a, "amp", 3)) { *c = '&'; return 3; } return 0; }
    for (uint32_t k = 0; k < sizeof ENT / sizeof *ENT; k++) if (strlen(ENT[k].n) == i && !memcmp(ENT[k].n, a, i)) { *c = ENT[k].c; return i + 1u; }
    static const struct { char n[7]; char l[7]; uint8_t d[6]; } AC[] = { { "grave", "aeiou", { 0, 0, 0, 0, 0 } }, { "acute", "aeiouy", { 1, 1, 1, 1, 1, 1 } }, { "circ", "aeiou", { 2, 2, 2, 2, 2 } }, { "uml", "aeiouy", { 4, 3, 3, 4, 3, 3 } }, { "tilde", "ano", { 3, 1, 3 } } };
    static const uint8_t BA[] = { ['a' - 'a'] = 0xE0, ['e' - 'a'] = 0xE8, ['i' - 'a'] = 0xEC, ['n' - 'a'] = 0xF0, ['o' - 'a'] = 0xF2, ['u' - 'a'] = 0xF9, ['y' - 'a'] = 0xFC };
    for (uint32_t k = 0; k < 5u; k++) if (strlen(AC[k].n) == i - 1u && !memcmp(AC[k].n, a + 1, i - 1u)) for (uint32_t j = 0; AC[k].l[j]; j++) if (AC[k].l[j] == (a[0] | 32)) { *c = (uint32_t)(BA[AC[k].l[j] - 'a'] + AC[k].d[j]) - (a[0] & 32 ? 0u : 32u); return i + 1u; }
    return 0;
}
static uint32_t uno(const uint8_t *a, uint32_t n, uint32_t *c)      /* un caracter del texto */
{
    if (a[0] < 0x80u || !utf8) { *c = a[0]; return 1; }
    const uint32_t l = a[0] >= 0xF0u ? 4u : a[0] >= 0xE0u ? 3u : a[0] >= 0xC2u ? 2u : 1u;
    if (l == 1u || l > n) { *c = 0; return 1; }
    uint32_t v = a[0] & (0xFFu >> (l + 1u));
    for (uint32_t i = 1; i < l; i++) { if ((a[i] & 0xC0u) != 0x80u) { *c = 0; return 1; } v = v << 6 | (a[i] & 63u); }
    *c = v;
    return l;
}
static void texto(uint32_t a, uint32_t b)
{
    while (a < b) {
        uint32_t c, l;
        if (h[a] == '&' && (l = entidad(h + a + 1, b - a - 1u, &c)) != 0) { punto(c); a += 1u + l; continue; }
        if (bl(h[a])) { if (e.fija && h[a] != '\r') { if (h[a] == '\n') { suelta(); marca(M_LINEA, 0, 0); } else if (h[a] == '\t') letras("    "); else letra(' '); } else if (!e.fija) letra(' '); a++; continue; }
        a += uno(h + a, b - a, &c); punto(c);
    }
}
/* ---- etiquetas ---- */
typedef struct { uint32_t n, na, fin; int cierra, sola; } Etq;           /* n: donde esta el nombre; fin: detras de > */
static int etiqueta(uint32_t i, Etq *t)                  /* h[i] es <. 0: no es una etiqueta */
{
    uint32_t k = i + 1u; char q = 0;
    if (k >= N) return 0;
    t->cierra = h[k] == '/'; k += (uint32_t)t->cierra;
    if (k >= N || (h[k] | 32) < 'a' || (h[k] | 32) > 'z') return 0;
    t->n = k; while (k < N && !bl(h[k]) && h[k] != '>' && h[k] != '/') k++;
    t->na = k - t->n;
    for (; k < N; k++) { if (q) { if (h[k] == q) q = 0; } else if ((h[k] == '"' || h[k] == '\'') && h[k - 1u] == '=') q = (char)h[k]; else if (h[k] == '>') break; }
    if (k >= N) { t->fin = N; return 1; }
    t->sola = h[k - 1u] == '/'; t->fin = k + 1u;
    return 1;
}
static int atr(const Etq *t, const char *n, Trozo *v)    /* 1: esta (v puede quedar vacio) */
{
    uint32_t k = t->n + t->na;
    while (k < t->fin) {
        while (k < t->fin && (bl(h[k]) || h[k] == '/')) k++;
        if (k >= t->fin || h[k] == '>') break;
        const uint32_t a = k;
        while (k < t->fin && !bl(h[k]) && h[k] != '=' && h[k] != '>' && (h[k] != '/' || k == a)) k++;
        const uint32_t l = k - a;
        uint32_t s = k, d = k, f = k;
        while (s < t->fin && bl(h[s])) s++;
        if (s < t->fin && h[s] == '=') {
            s++; while (s < t->fin && bl(h[s])) s++;
            if (s < t->fin && (h[s] == '"' || h[s] == '\'')) { const uint8_t q = h[s++]; d = s; while (s < t->fin && h[s] != q) s++; f = s; if (s < t->fin) s++; }
            else { d = s; while (s < t->fin && !bl(h[s]) && h[s] != '>') s++; f = s; }
            k = s;
        }
        if (igual((const char *)h + a, l, n)) { v->de = d; v->n = (uint16_t)(f - d > 4000u ? 0u : f - d); return 1; }
        if (k == a) k++;
    }
    return 0;
}
static int es(const Etq *t, const char *n) { return igual((const char *)h + t->n, t->na, n); }
static int uno_de(const Etq *t, const char *lista)       /* " p div h1 " */
{
    char b[14]; if (t->na > 11u) return 0;
    b[0] = ' '; for (uint32_t i = 0; i < t->na; i++) b[1u + i] = min((char)h[t->n + i]);
    b[1u + t->na] = ' '; b[2u + t->na] = 0;
    for (const char *q = lista; *q; q++) { uint32_t i = 0; while (b[i] && q[i] == b[i]) i++; if (!b[i]) return 1; }
    return 0;
}
static int tiene(Trozo v, const char *s) { const uint32_t l = (uint32_t)strlen(s); for (uint32_t i = 0; i + l <= v.n; i++) if (igual((const char *)h + v.de + i, l, s)) return 1; return 0; }
static uint32_t pasa(uint32_t i, const Etq *t)           /* todo lo de dentro, fuera: hasta su cierre */
{
    const char *const n = (const char *)h + t->n; const uint32_t l = t->na; int d = 1;
    const int cruda = uno_de(t, " script style textarea title ");
    for (; i < N; i++) {
        Etq q;
        if (h[i] != '<') continue;
        if (i + 3u < N && h[i + 1u] == '!' && h[i + 2u] == '-' && h[i + 3u] == '-' && !cruda) { for (i += 4u; i + 2u < N && (h[i] != '-' || h[i + 1u] != '-' || h[i + 2u] != '>'); i++) { } continue; }
        if (cruda && (i + 1u >= N || h[i + 1u] != '/')) continue;
        if (!etiqueta(i, &q)) continue;
        int si = q.na == l; for (uint32_t k = 0; si && k < l; k++) si = min((char)h[q.n + k]) == min(n[k]);
        if (si) { if (q.cierra) { if (!--d) return q.fin; } else if (!q.sola) d++; }
        if (!cruda) i = q.fin - 1u;
    }
    return N;
}
static uint32_t enlace(Trozo v) { if (P->n_enl >= N_ENL) return N_ENL; P->enl[P->n_enl] = v; return P->n_enl++; }
static void valor(Trozo v, char *o, uint32_t cabe) { Ht_Texto(h, v, o, cabe); }
static void campo(const Etq *t, uint32_t cie)            /* input, button, select, textarea */
{
    Trozo v; char ty[12] = "";
    if (P->n_cam >= N_CAM || !e.form) return;
    Campo *const c = &P->cam[P->n_cam];
    memset(c, 0, sizeof *c); c->form = (uint8_t)(P->n_fo - 1u);
    if (atr(t, "name", &v)) valor(v, c->nombre, sizeof c->nombre);
    if (atr(t, "value", &v)) valor(v, c->valor, sizeof c->valor);
    if (atr(t, "type", &v)) { valor(v, ty, sizeof ty); for (char *q = ty; *q; q++) *q = min(*q); }
    if (es(t, "select")) { c->tipo = C_LISTA; c->opc.de = t->fin; c->opc.n = (uint16_t)(cie - t->fin > 60000u ? 60000u : cie - t->fin); char r[24]; c->valor[0] = 0; for (uint32_t i = 0; i < 200u; i++) { char w[64]; const int k = Ht_Opcion(h, c->opc, i, r, sizeof r, w, sizeof w); if (!k) break; if (k == 2 || !i) { strcpy(c->valor, w); strcpy(c->rot, r); } } }
    else if (es(t, "button")) { if (ty[0] && strcmp(ty, "submit")) return; c->tipo = C_ENVIA; if (!c->valor[0]) { Trozo x = { t->fin, 0 }; while (x.de + x.n < N && h[x.de + x.n] != '<' && x.n < 60u) x.n++; valor(x, c->valor, sizeof c->valor); } }
    else if (es(t, "textarea")) c->tipo = C_TEXTO;
    else if (!strcmp(ty, "hidden")) c->tipo = C_OCULTO;
    else if (!strcmp(ty, "submit") || !strcmp(ty, "image")) c->tipo = C_ENVIA;
    else if (!strcmp(ty, "checkbox") || !strcmp(ty, "radio")) { c->tipo = ty[0] == 'c' ? C_MARCA : C_RADIO; c->si = (uint8_t)atr(t, "checked", &v); if (!c->valor[0]) strcpy(c->valor, "on"); }
    else if (!strcmp(ty, "button") || !strcmp(ty, "reset") || !strcmp(ty, "file") || !strcmp(ty, "password")) return;      /* las claves, no: no hay sesiones */
    else c->tipo = C_TEXTO;
    if (c->tipo == C_ENVIA && !c->valor[0]) strcpy(c->valor, "OK");
    P->n_cam++;
    if (c->tipo != C_OCULTO) { suelta(); marca(M_CAMPO, P->n_cam - 1u, 0); e.blanco = 0; }
}
static uint32_t prin(const char *s) { return (uint32_t)strlen(s); }
static uint32_t abre(const Etq *t, uint32_t i, const char *ancla)       /* devuelve por donde seguir */
{
    Trozo v, w;
    if (ancla && ancla[0] && P->ancla == ~0u && (atr(t, "id", &v) || (es(t, "a") && atr(t, "name", &v))) && v.n == prin(ancla) && !memcmp(h + v.de, ancla, v.n)) P->ancla = P->n;
    if (uno_de(t, " script style template svg object canvas math dialog ")) return t->sola && !uno_de(t, " script style ") ? i : pasa(i, t);
    if (es(t, "title")) { const uint32_t f = pasa(i, t); if (!P->titulo[0]) { v.de = i; v.n = (uint16_t)(f - i > 300u ? 300u : f - i); for (uint32_t k = 0; k < v.n; k++) if (h[i + k] == '<') { v.n = (uint16_t)k; break; } valor(v, P->titulo, sizeof P->titulo); } return f; }
    const int inline_o_caja = !uno_de(t, " p li td th tr dt dd option html body br hr img input meta link base source wbr area col embed track param ");
    if (inline_o_caja && !t->sola && (atr(t, "hidden", &v) || (atr(t, "aria-hidden", &v) && tiene(v, "true") && !uno_de(t, " a div section main ")) || (atr(t, "style", &v) && (tiene(v, "display:none") || tiene(v, "display: none"))))) return pasa(i, t);
    if (es(t, "base")) { if (atr(t, "href", &v)) P->base = v; return i; }
    if (es(t, "meta")) { if (atr(t, "http-equiv", &v) && tiene(v, "refresh") && atr(t, "content", &w)) for (uint32_t k = 0; k + 4u < w.n; k++) if (igual((const char *)h + w.de + k, 4, "url=")) { P->salta.de = w.de + k + 4u; P->salta.n = (uint16_t)(w.n - k - 4u); break; } return i; }
    if (uno_de(t, " main article ")) { rompe(2); if (P->contenido == ~0u || !e.ne) { P->contenido = P->n; e.ne = 1; } return i; }
    if (t->na == 2u && min((char)h[t->n]) == 'h' && h[t->n + 1u] >= '1' && h[t->n + 1u] <= '6') { rompe(2); e.titulo_n = (uint8_t)(h[t->n + 1u] - '0'); if (e.titulo_n == 1 && P->contenido == ~0u) P->contenido = P->n; return i; }
    if (es(t, "br")) { if (e.hay) { if (e.rompe) { suelta(); } marca(M_LINEA, 0, 0); e.blanco = 1; } return i; }
    if (es(t, "hr")) { rompe(1); suelta(); marca(M_RAYA, 0, 0); e.blanco = 1; return i; }
    if (uno_de(t, " p blockquote pre table figure form details fieldset dl ")) {
        rompe(2);
        if (es(t, "pre")) { e.fija = 1; if (i < N && h[i] == '\n') i++; }
        if (es(t, "blockquote")) { suelta(); marca(M_MAS, 0, 0); }
        if (es(t, "form") && P->n_fo < 12u) { Form *f = &P->fo[P->n_fo++]; e.form = 1; f->a.de = f->a.n = 0; f->post = 0; if (atr(t, "action", &v)) f->a = v; if (atr(t, "method", &v)) f->post = (uint8_t)tiene(v, "post"); }
        return i;
    }
    if (uno_de(t, " div section header footer nav aside address center figcaption summary legend caption option hgroup search menu ")) { rompe(1); if (es(t, "summary")) e.neg++; return i; }
    if (uno_de(t, " ul ol ")) { rompe(nl ? 1 : 2); suelta(); marca(M_MAS, 0, 0); e.hay = 0; if (nl < 8u) { lis[nl].num = (uint8_t)es(t, "ol"); lis[nl].n = 0; if (lis[nl].num && atr(t, "start", &v)) { uint32_t k = 0; for (uint32_t j = 0; j < v.n && h[v.de + j] >= '0' && h[v.de + j] <= '9'; j++) k = k * 10u + h[v.de + j] - '0'; lis[nl].n = (uint16_t)(k ? k - 1u : 0u); } } nl++; return i; }
    if (es(t, "li")) { rompe(1); suelta(); const uint32_t k = nl && nl <= 8u && lis[nl - 1u].num ? ++lis[nl - 1u].n : 0u; marca(M_PUNTO, k > 255u ? 255u : k, 0); e.blanco = 1; return i; }
    if (es(t, "dd")) { rompe(1); suelta(); marca(M_MAS, 0, 0); return i; }
    if (es(t, "dt")) { rompe(1); e.neg++; return i; }
    if (es(t, "tr")) { rompe(1); e.sup = 0; e.neg -= e.th; e.th = 0; return i; }
    if (uno_de(t, " td th ")) { e.neg -= e.th; e.th = 0; if (e.sup++) { if (e.rompe) e.rompe = 0; suelta(); marca(M_CELDA, 0, 0); } if (es(t, "th")) { e.neg++; e.th = 1; } e.blanco = 1; return i; }
    if (uno_de(t, " b strong ")) { e.neg++; return i; }
    if (uno_de(t, " small sub sup ")) { e.suave++; return i; }
    if (uno_de(t, " code kbd samp tt ")) return i;
    if (es(t, "q")) { letra('"'); return i; }
    if (es(t, "a")) { if (atr(t, "href", &v) && v.n) { const uint32_t k = enlace(v); if (k < N_ENL) { suelta(); marca(M_ENLACE, k & 255u, k >> 8); e.en = k + 1u; } } return i; }
    if (es(t, "img")) {
        Trozo s = { 0, 0 };
        if (!(atr(t, "data-src", &s) && s.n) && !(atr(t, "src", &s) && s.n)) return i;
        if (igual((const char *)h + s.de, s.n < 5u ? s.n : 5u, "data:")) return i;
        if ((atr(t, "width", &v) && v.n == 1u) || (atr(t, "height", &v) && v.n == 1u)) return i;      /* las de un punto, para contar visitas */
        char al[60] = ""; if (atr(t, "alt", &v)) { if (!v.n) return i; valor(v, al, sizeof al); }
        const uint32_t k = enlace(s); if (k >= N_ENL) return i;
        suelta(); marca(M_FOTO, k & 255u, k >> 8); if (e.en) { marca(M_FIN_E, 0, 0); marca(M_ENLACE, (e.en - 1u) & 255u, (e.en - 1u) >> 8); }      /* foto con enlace: el dibujito abre la foto, y su texto el enlace */
        for (const char *q = al[0] ? al : e.en ? "[...]" : ""; *q; q++) oct((uint8_t)*q);
        if (!e.en) marca(M_FIN_E, 0, 0);
        e.blanco = 0;
        return i;
    }
    if (uno_de(t, " iframe video audio ")) { if (atr(t, "src", &v) && v.n) { const uint32_t k = enlace(v); if (k < N_ENL) { rompe(1); suelta(); marca(M_ENLACE, k & 255u, k >> 8); letras(es(t, "iframe") ? "[+]" : "[>]"); marca(M_FIN_E, 0, 0); rompe(1); } } return i; }
    if (es(t, "input")) { campo(t, i); return i; }
    if (uno_de(t, " select button textarea ")) { const uint32_t f = pasa(i, t); campo(t, f); return f; }
    return i;
}
static void cierra(const Etq *t)
{
    if (es(t, "a")) { if (P->n) marca(M_FIN_E, 0, 0); e.en = 0; return; }
    if (uno_de(t, " th table ")) { e.neg -= e.th; e.th = 0; if (es(t, "table")) rompe(2); return; }
    if (es(t, "form")) e.form = 0;
    if (uno_de(t, " b strong ") || es(t, "dt")) { if (e.neg > 0) e.neg--; if (es(t, "dt")) rompe(1); return; }
    if (uno_de(t, " small sub sup ")) { if (e.suave > 0) e.suave--; return; }
    if (es(t, "q")) { letra('"'); return; }
    if (t->na == 2u && min((char)h[t->n]) == 'h' && h[t->n + 1u] >= '1' && h[t->n + 1u] <= '6') { e.titulo_n = 0; rompe(2); return; }
    if (es(t, "summary")) { if (e.neg > 0) e.neg--; rompe(1); return; }
    if (es(t, "pre")) { e.fija = 0; rompe(2); return; }
    if (uno_de(t, " ul ol ")) { if (nl) { nl--; marca(M_MENOS, 0, 0); } rompe(nl ? 1 : 2); return; }
    if (es(t, "blockquote")) { marca(M_MENOS, 0, 0); rompe(2); return; }
    if (es(t, "dd")) { marca(M_MENOS, 0, 0); rompe(1); return; }
    if (uno_de(t, " p table figure form details fieldset dl main article ")) { rompe(2); return; }
    if (uno_de(t, " div section header footer nav aside address center figcaption legend caption li tr hgroup search menu ")) rompe(1);
}
void Ht_Lee(Pagina *p, const uint8_t *src, uint32_t n, const char *ancla)
{
    h = src; N = n; P = p;
    p->n = p->n_enl = p->n_cam = p->n_fo = 0; p->titulo[0] = 0; p->base.n = p->salta.n = 0; p->contenido = p->ancla = ~0u;
    memset(&e, 0, sizeof e); e.blanco = 1; estilo_puesto = 0x80; nl = 0;
    utf8 = 1;                                            /* si hay algo que no es UTF-8, es Latin-1 */
    for (uint32_t i = 0, c; i + 4u < n;) { if (src[i] >= 0x80u) { const uint32_t l = uno(src + i, n - i, &c); if (l == 1u) { utf8 = 0; break; } i += l; } else i++; }
    uint32_t html = 0; for (uint32_t i = 0; i < n && i < 1500u; i++) if (src[i] == '<') { Etq t; if ((i + 1u < n && src[i + 1u] == '!') || (etiqueta(i, &t) && uno_de(&t, " html head body p div h1 title meta table a "))) html = 1; }
    if (!html) { e.fija = 1; texto(0, n); return; }      /* un texto sin mas */
    for (uint32_t i = 0; i < n;) {
        uint32_t k = i;
        while (k < n && h[k] != '<') k++;
        if (k > i) texto(i, k);
        if (k >= n) break;
        i = k;
        if (i + 1u < n && (h[i + 1u] == '!' || h[i + 1u] == '?')) {      /* comentarios y <!doctype> */
            if (i + 3u < n && h[i + 2u] == '-' && h[i + 3u] == '-') { for (i += 4u; i + 2u < n && (h[i] != '-' || h[i + 1u] != '-' || h[i + 2u] != '>'); i++) { } i += 3u; }
            else { while (i < n && h[i] != '>') i++; i++; }
            continue;
        }
        Etq t = { 0 };
        if (!etiqueta(i, &t)) { letra('<'); i++; continue; }
        if (t.fin >= n && h[n - 1u] != '>') break;       /* a medias: la pagina esta cortada */
        i = t.fin;
        if (t.cierra) cierra(&t); else i = abre(&t, i, ancla);
    }
    marca(M_FIN_E, 0, 0);
}
uint32_t Ht_Texto(const uint8_t *s, Trozo t, char *o, uint32_t cabe)
{
    uint32_t k = 0;
    for (uint32_t i = 0; i < t.n && k + 2u < cabe;) {
        const uint8_t *const a = s + t.de + i; uint32_t c, l;
        if (*a == '&' && (l = entidad(a + 1, t.n - i - 1u, &c)) != 0) i += 1u + l; else { i += uno(a, t.n - i, &c); }
        if (bl((int)c)) { if (k && o[k - 1u] != ' ') o[k++] = ' '; continue; }
        if (c < 32u) continue;
        if (c < 0x80u) o[k++] = (char)c;
        else if (c >= 0x100u) { const char *q = c == 0x2019u || c == 0x2018u ? "'" : c >= 0x2010u && c <= 0x2015u ? "-" : c < 0x180u ? 0 : ""; if (!q) o[k++] = EXT[c - 0x100u]; else if (*q) o[k++] = *q; }
        else if (c >= 0xA1u) o[k++] = (char)c;           /* Latin-1, como la tira */
    }
    while (k && o[k - 1u] == ' ') k--;
    o[k] = 0;
    return k;
}
int Ht_Opcion(const uint8_t *s, Trozo t, uint32_t n, char *ro, uint32_t r, char *va, uint32_t v)
{
    const uint8_t *const h0 = h; const uint32_t N0 = N;
    int res = 0;
    h = s; N = t.de + t.n;
    for (uint32_t i = t.de; i < N; i++) {
        Etq q = { 0 }; Trozo x, y;
        if (h[i] != '<' || !etiqueta(i, &q) || q.cierra || !es(&q, "option")) continue;
        if (n--) continue;
        x.de = q.fin; x.n = 0; while (x.de + x.n < N && h[x.de + x.n] != '<' && x.n < 200u) x.n++;
        Ht_Texto(h, x, ro, r);
        if (atr(&q, "value", &y)) Ht_Texto(h, y, va, v); else Ht_Texto(h, x, va, v);
        res = atr(&q, "selected", &y) ? 2 : 1;
        break;
    }
    h = h0; N = N0;
    return res;
}
int Ht_Junta(const char *b, const char *r, char *o, uint32_t cabe)
{
    uint32_t k = 0, host = 0, cam, i = 0;
    while (*r == ' ') r++;
    while ((r[i] >= 'a' && r[i] <= 'z') || (r[i] >= 'A' && r[i] <= 'Z')) i++;
    if (i && r[i] == ':') { if (!igual(r, i, "http") && !igual(r, i, "https")) return 0; if (strlen(r) + 1u > cabe) return 0; strcpy(o, r); goto fin; }
    while (b[k] && b[k] != ':') k++;
    if (!b[k] || b[k + 1u] != '/' || b[k + 2u] != '/') return 0;
    if (r[0] == '/' && r[1] == '/') { if (k + 1u + strlen(r) + 1u > cabe) return 0; memcpy(o, b, k + 1u); strcpy(o + k + 1u, r); goto fin; }
    host = k + 3u; while (b[host] && b[host] != '/' && b[host] != '?' && b[host] != '#') host++;
    cam = host; while (b[cam] && b[cam] != '?' && b[cam] != '#') cam++;
    if (r[0] == '#' || !r[0]) { cam = 0; while (b[cam] && b[cam] != '#') cam++; }
    else if (r[0] == '/') cam = host;
    else if (r[0] != '?') { while (cam > host && b[cam - 1u] != '/') cam--; }
    if (cam + strlen(r) + 2u > cabe) return 0;
    memcpy(o, b, cam);
    if (r[0] != '/' && r[0] != '#' && r[0] != '?' && r[0] && (!cam || o[cam - 1u] != '/')) o[cam++] = '/';
    strcpy(o + cam, r);
    /* ./ y ../ del camino */
    for (uint32_t s = host; o[s] && o[s] != '?' && o[s] != '#';) {
        if (o[s] == '/' && o[s + 1u] == '.' && (o[s + 2u] == '/' || !o[s + 2u])) { memmove(o + s, o + s + 2u, strlen(o + s + 2u) + 1u); if (!o[s]) { o[s] = '/'; o[s + 1u] = 0; } continue; }
        if (o[s] == '/' && o[s + 1u] == '.' && o[s + 2u] == '.' && (o[s + 3u] == '/' || !o[s + 3u])) { uint32_t a = s; while (a > host && o[--a] != '/') { } const uint32_t l = (uint32_t)strlen(o + s + 3u); memmove(o + a, o + s + 3u, l + 1u); if (!o[a]) { o[a] = '/'; o[a + 1u] = 0; } s = a; continue; }
        s++;
    }
fin:
    for (uint32_t s = 0; o[s]; s++) if (o[s] == ' ') { if (strlen(o) + 3u > cabe) return 0; memmove(o + s + 3u, o + s + 1u, strlen(o + s + 1u) + 1u); memcpy(o + s, "%20", 3); }
    for (uint32_t s = 0; o[s]; s++) if ((uint8_t)o[s] >= 0x80u) {      /* Latin-1 a UTF-8 en %XX */
        static const char H[] = "0123456789ABCDEF"; const uint8_t c = (uint8_t)o[s], u[2] = { (uint8_t)(0xC0u | c >> 6), (uint8_t)(0x80u | (c & 63u)) };
        if (strlen(o) + 6u > cabe) return 0;
        memmove(o + s + 6u, o + s + 1u, strlen(o + s + 1u) + 1u);
        for (int j = 0; j < 2; j++) { o[s + 3u * (uint32_t)j] = '%'; o[s + 3u * (uint32_t)j + 1u] = H[u[j] >> 4]; o[s + 3u * (uint32_t)j + 2u] = H[u[j] & 15u]; }
    }
    return 1;
}
