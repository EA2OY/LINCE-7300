/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - las tramas de JS8Call (varicode.cpp y jsc.cpp, GPL-3, (C) 2018 Jordan Sherer KN4CRD), rehechas en C sin Qt.
 * 72 bits: 3 de clase y el resto segun ella. Clases: 0 baliza o CQ, 1 indicativo compuesto, 2 orden a un compuesto,
 * 3 mensaje dirigido, 1xx texto (en los modos que no son el normal, el texto usa los 72 bits y lo dice el bit JS8_DATOS). */
#include <string.h>
#include "texto.h"
#include "dic.h"

#define NCALL 262177560u                             /* 37 * 36 * 10 * 27^3 */
#define NGRID 32400u
#define NUSER (NGRID + 10u)
#define NMAX  32767u
static const char AN[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ /@", A41[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-./?";
static const char *const grupo[54] = { "<....>", "@ALLCALL", "@JS8NET", "@DX/NA", "@DX/SA", "@DX/EU", "@DX/AS", "@DX/AF", "@DX/OC", "@DX/AN",
    "@REGION/1", "@REGION/2", "@REGION/3", "@GROUP/0", "@GROUP/1", "@GROUP/2", "@GROUP/3", "@GROUP/4", "@GROUP/5", "@GROUP/6", "@GROUP/7",
    "@GROUP/8", "@GROUP/9", "@COMMAND", "@CONTROL", "@NET", "@NTS", "@RESERVE/0", "@RESERVE/1", "@RESERVE/2", "@RESERVE/3", "@RESERVE/4",
    "@APRSIS", "@RAGCHEW", "@JS8", "@EMCOMM", "@ARES", "@MARS", "@AMRRON", "@RACES", "@RAYNET", "@RADAR", "@SKYWARN", "@CQ", "@HB", "@QSO",
    "@QSOPARTY", "@CONTEST", "@FIELDDAY", "@SOTA", "@IOTA", "@POTA", "@QRP", "@QRO" };
static const char *const orden[32] = { " SNR?", " DIT DIT", " NACK", " HEARING?", " GRID?", ">", " STATUS?", " STATUS", " HEARING", " MSG", " MSG TO:",
    " QUERY", " QUERY MSGS", " QUERY CALL", " ACK", " GRID", " INFO?", " INFO", " FB", " HW CPY?", " SK", " RR", " QSL?", " QSL", " CMD", " SNR",
    " NO", " YES", " 73", " HEARTBEAT SNR", " AGN?", " " };
static const char *const cq[8] = { "CQ CQ CQ", "CQ DX", "CQ QRP", "CQ CONTEST", "CQ FIELD", "CQ FD", "CQ CQ", "CQ" };
#define CON_SUMA (1u << 5 | 1u << 9 | 1u << 10 | 1u << 11 | 1u << 12 | 1u << 13 | 1u << 24)
#define SNR 25u
#define SNRHB 29u

/* ---- bits ---- */
static uint32_t saca(const uint8_t *b, uint32_t de, uint32_t n)
{
    uint32_t v = 0;
    for (uint32_t i = de; i < de + n; i++)
        v = v << 1 | (uint32_t)(b[i >> 3] >> (7u - (i & 7u)) & 1u);
    return v;
}

static void mete(uint8_t *b, uint32_t de, uint32_t n, uint32_t v)
{
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t p = de + i, m = 0x80u >> (p & 7u);
        b[p >> 3] = (uint8_t)((b[p >> 3] & ~m) | (v >> (n - 1u - i) & 1u ? m : 0u));
    }
}

static int en(const char *t, char c)                 /* puesto de c en t, o -1 */
{
    const char *const p = c ? strchr(t, c) : 0;
    return p ? (int)(p - t) : -1;
}
static int cifra(char c) { return c >= '0' && c <= '9'; }
static int letra(char c) { return c >= 'A' && c <= 'Z'; }
static int hay(const char *s, const char *q) { return !strncmp(s, q, strlen(q)); }
static int dentro(const char *s, const char *q)       /* q esta en s */
{
    for (; *s; s++)
        if (hay(s, q))
            return 1;
    return 0;
}
static char *pon(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }

static char *pon_num(char *p, int v, int snr)        /* -5: "-05" si es un SNR */
{
    const int a = v < 0 ? -v : v;
    if (v < 0 || snr)
        *p++ = v < 0 ? '-' : '+';
    if (a >= 10 || snr)
        *p++ = (char)('0' + a / 10);
    *p++ = (char)('0' + a % 10);
    *p = 0;
    return p;
}

/* ---- indicativos ---- */
static int numero_grupo(const char *s, uint32_t n)
{
    for (int i = 0; i < 54; i++)
        if (strlen(grupo[i]) == n && !strncmp(s, grupo[i], n))
            return i;
    return -1;
}

/* EA2OY, EA2OY/P: los que caben en 28 bits */
static int sencillo(const char *s, uint32_t n)
{
    if (n > 2u && s[n - 1u] == 'P' && s[n - 2u] == '/')
        n -= 2u;
    for (uint32_t d = 1; d <= 2u; d++) {             /* donde cae la cifra */
        uint32_t i = 0, ok = n > d && n <= d + 4u;
        for (; ok && i < n; i++)
            ok = i < d ? (uint32_t)(cifra(s[i]) || letra(s[i])) : i == d ? (uint32_t)cifra(s[i]) : (uint32_t)letra(s[i]);
        if (ok)
            return 1;
    }
    return 0;
}

static int cifra_y_letra(const char *s, uint32_t n)
{
    for (uint32_t i = 0; i + 1u < n; i++)
        if ((cifra(s[i]) && letra(s[i + 1u])) || (letra(s[i]) && cifra(s[i + 1u])))
            return 1;
    return 0;
}

int Txt_Indicativo(const char *s, uint32_t n, int *comp)
{
    uint32_t barras = 0;
    *comp = 0;
    if (numero_grupo(s, n) >= 0)
        return 1;
    if (sencillo(s, n))
        return n > 2u && cifra_y_letra(s, n);
    const uint32_t a = n && s[0] == '@';
    for (uint32_t i = a; i < n; i++) {
        if (!cifra(s[i]) && !letra(s[i]) && s[i] != '/')
            return 0;
        barras += s[i] == '/';
    }
    if (n < 1u + a || s[n - 1u] == '/' || n - barras > 9u || n > 11u || (n == 10u && s[3] != '/' && s[6] != '/') || (n == 11u && (s[3] != '/' || s[7] != '/')))
        return 0;
    if (barras) {
        const char *const b = strchr(s, '/');
        if (numero_grupo(s, (uint32_t)(b - s)) >= 0)
            return 0;
    }
    return *comp = barras || a || (n > 2u && cifra_y_letra(s, n));
}

static uint32_t mete_call(const char *s, uint32_t n, uint32_t *port)          /* 28 bits; 0 no cabe */
{
    char c[8];
    const int g = numero_grupo(s, n);
    if (g >= 0)
        return NCALL + 1u + (uint32_t)g;
    if (n > 2u && s[n - 1u] == 'P' && s[n - 2u] == '/') {
        n -= 2u;
        *port = 1;
    }
    if (n < 2u || n > 7u)
        return 0;
    memcpy(c, s, n);
    if (n > 4u && !memcmp(c, "3DA0", 4)) {           /* Suazilandia y Guinea, a su manera */
        memmove(c + 2, c + 3, n - 3u);
        n--;
    } else if (n > 2u && c[0] == '3' && c[1] == 'X' && letra(c[2])) {
        c[0] = 'Q';
        memmove(c + 1, c + 2, n - 2u);
        n--;
    }
    if (n > 6u)
        return 0;
    for (int delante = 0; delante < 2; delante++) {  /* la cifra, siempre la tercera */
        char w[7] = "      ";
        if ((uint32_t)delante + n > 6u)
            continue;
        memcpy(w + delante, c, n);
        if ((!cifra(w[1]) && !letra(w[1])) || !cifra(w[2]))
            continue;
        uint32_t v = (uint32_t)en(AN, w[0]);
        int ok = v <= 36u;
        v = (v * 36u + (uint32_t)en(AN, w[1])) * 10u + (uint32_t)(w[2] - '0');
        for (int i = 3; i < 6; i++) {
            ok = ok && (letra(w[i]) || w[i] == ' ');
            v = v * 27u + (uint32_t)en(AN, w[i]) - 10u;
        }
        if (ok)
            return v;
    }
    return 0;
}

static void saca_call(uint32_t v, uint32_t port, char *o)
{
    char w[7], *p = o;
    if (v > NCALL && v <= NCALL + 54u) {
        strcpy(o, grupo[v - NCALL - 1u]);
        return;
    }
    for (int i = 5; i > 2; i--, v /= 27u)
        w[i] = AN[v % 27u + 10u];
    w[2] = AN[v % 10u]; v /= 10u;
    w[1] = AN[v % 36u]; v /= 36u;
    w[0] = v < 39u ? AN[v] : '?';
    w[6] = 0;
    const char *s = w;
    if (hay(w, "3D0")) {
        p = pon(p, "3DA");
        s = w + 2;
    } else if (w[0] == 'Q' && letra(w[1])) {
        p = pon(p, "3X");
        s = w + 1;
    }
    for (; *s; s++)
        if (*s != ' ')
            *p++ = *s;
    pon(p, port ? "/P" : "");
}

/* 50 bits: hasta 9 letras y dos barras */
static uint64_t mete50(const char *s, uint32_t n)
{
    static const uint8_t base[11] = { 39, 38, 38, 2, 38, 38, 38, 2, 38, 38, 38 };
    uint64_t v = 0;
    uint32_t k = 0;
    for (uint32_t i = 0; i < 11u; i++) {
        uint32_t d = 0;
        if (base[i] == 2u)
            d = k < n && s[k] == '/' ? (k++, 1u) : 0u;
        else
            d = k < n ? (uint32_t)en(AN, s[k++]) : 36u;
        v = v * base[i] + d;
    }
    return v;
}

static void saca50(uint64_t v, char *o)
{
    char w[11];
    for (int i = 10; i >= 0; i--) {
        const uint32_t b = i == 3 || i == 7 ? 2u : i ? 38u : 39u, d = (uint32_t)(v % b);
        v /= b;
        w[i] = b == 2u ? (d ? '/' : ' ') : AN[d];
    }
    for (int i = 0; i < 11; i++)
        if (w[i] != ' ')
            *o++ = w[i];
    *o = 0;
}

/* ---- locator ---- */
static int es_loc(const char *s) { return s[0] >= 'A' && s[0] <= 'R' && s[1] >= 'A' && s[1] <= 'R' && cifra(s[2]) && cifra(s[3]); }

static uint32_t mete_loc(const char *s)
{
    return (179u - (uint32_t)((s[0] - 'A') * 10 + s[2] - '0')) * 180u + (uint32_t)((s[1] - 'A') * 10 + s[3] - '0');
}

static void saca_loc(uint32_t v, char *o)
{
    *o = 0;
    if (v > NGRID)
        return;
    const uint32_t x = v / 180u >= 180u ? 179u : 179u - v / 180u, y = v % 180u;
    o[0] = (char)('A' + x / 10u); o[1] = (char)('A' + y / 10u); o[2] = (char)('0' + x % 10u); o[3] = (char)('0' + y % 10u); o[4] = 0;
}

/* ---- texto: codigo de letras y diccionario ---- */
static const char HL[] = " ETAOINSHRDLCUMWFGYPB.VK-+?!\"X0J1Q2Z3549867/";
static const char *const HB[44] = { "01", "100", "1101", "0011", "11111", "11100", "10111", "10100", "00011", "00000", "111011", "110011", "110001", "101101",
    "101011", "001011", "001001", "000101", "000011", "1111011", "1111001", "1110100", "1100101", "1100100", "1100001", "1100000", "1011001", "1011000",
    "1010101", "1010100", "0010101", "0010100", "0010001", "0010000", "0001001", "0001000", "0000101", "0000100", "11110101", "11110100", "11110001",
    "11110000", "11101011", "11101010" };

static void lee_letras(const uint8_t *b, uint32_t i, uint32_t fin, char *o)
{
    while (i < fin) {
        uint32_t k = 0, n = 0;
        for (; k < 44u; k++) {
            for (n = 0; HB[k][n] && i + n < fin && saca(b, i + n, 1) == (uint32_t)(HB[k][n] - '0'); n++) { }
            if (!HB[k][n])
                break;
        }
        if (k == 44u)
            break;
        *o++ = HL[k];
        i += n;
    }
    *o = 0;
}

static void lee_palabras(const uint8_t *b, uint32_t i, uint32_t fin, char *o)
{
    static const uint32_t base[7] = { 0, 7, 70, 637, 5740, 51667, 465010 };
    char *const tope = o + TXT_TRAMA - DIC_MAX - 3;
    *o = 0;
    while (i + 4u <= fin && o < tope) {
        uint32_t j = 0, k = 0, d;
        while (i + 4u <= fin && (d = saca(b, i, 4)) >= 7u && k < 7u) {
            j = j * 9u + d - 7u;
            k++;
            i += 4u;
        }
        if (i + 4u > fin || k >= 7u)
            break;
        j = j * 7u + saca(b, i, 4) + base[k];
        i += 4u;
        const uint32_t esp = i < fin && saca(b, i, 1);
        i++;
        if (j >= 262144u)
            break;
        const int n = Dic_Palabra(j, o);
        if (!n)
            o = pon(o, "[...]");                     /* sin diccionario, o archivo danado */
        else
            o += n;
        if (esp)
            o = pon(o, " ");
    }
}

static uint32_t mete_letras(const char *s, uint8_t *b, uint32_t i, uint32_t *bits)     /* letras que han cabido */
{
    uint32_t n = 0;
    for (const char *p = s; *p; p++)
        if (en(HL, *p) < 0)
            return 0;
    for (; s[n]; n++) {
        const char *const h = HB[en(HL, s[n])];
        const uint32_t l = (uint32_t)strlen(h);
        if (i + l >= 72u)
            break;
        for (uint32_t k = 0; k < l; k++)
            mete(b, i + k, 1, (uint32_t)(h[k] - '0'));
        i += l;
    }
    *bits = i;
    return n;
}

static uint32_t mete_palabras(const char *s, uint8_t *b, uint32_t i, uint32_t *bits)
{
    uint32_t hechas = 0;
    const char *p = s;
    for (;;) {                                       /* palabra a palabra; dos espacios seguidos son una palabra " " */
        const char *const sp = strchr(p, ' ');
        const uint32_t ultima = !sp, solo = sp == p;
        uint32_t n = ultima ? (uint32_t)strlen(p) : (uint32_t)(sp - p);
        const char *w = p;
        if (solo) {
            w = " ";
            n = 1;
        }
        while (n) {
            uint32_t num, nib[8], k = 0;
            const int l = Dic_Busca(w, n, &num);
            if (!l)
                goto fin;
            const uint32_t esp = (uint32_t)l == n && !solo && !ultima;
            const uint32_t cola = (num % 7u) << 1 | esp;
            for (uint32_t x = num / 7u; x; x /= 9u) {
                x--;
                nib[k++] = x % 9u + 7u;
            }
            if (i + 4u * k + 5u >= 72u)
                goto fin;
            while (k) {
                mete(b, i, 4, nib[--k]);
                i += 4u;
            }
            mete(b, i, 5, cola);
            i += 5u;
            w += l;
            n -= (uint32_t)l;
            hechas += (uint32_t)l + esp;
        }
        if (ultima)
            break;
        p = sp + 1;
    }
fin:
    *bits = i;
    return hechas;
}

static void relleno(uint8_t *b, uint32_t i)          /* un 0 y luego unos */
{
    for (uint32_t k = i; k < 72u; k++)
        mete(b, k, 1, k != i);
}

static uint32_t mete_datos(const char *s, uint32_t modo, Js8_Trama *t)
{
    uint32_t i = 0, n;
    memset(t, 0, sizeof *t);
    if (modo != JS8_NORMAL) {
        t->tipo = JS8_DATOS;
        n = mete_palabras(s, t->b, 0, &i);
        relleno(t->b, i);
        return n;
    }
    Js8_Trama h = { { 0x80 }, 0 };
    uint32_t j = 0;
    const uint32_t m = mete_letras(s, h.b, 2, &j);
    t->b[0] = 0xC0;
    n = mete_palabras(s, t->b, 2, &i);
    if (m > n) {
        *t = h;
        i = j;
        n = m;
    }
    relleno(t->b, i);
    return n;
}

/* ---- leer una trama ---- */
static void trozo_call(const Js8_Trama *t, char *o)
{
    saca50((uint64_t)saca(t->b, 3, 25) << 25 | saca(t->b, 28, 25), o);
}

int Txt_Lee(const Js8_Trama *t, Txt_Leida *o)
{
    const uint8_t *b = t->b;
    char *p = o->txt;
    uint32_t fin = 72;
    memset(o, 0, sizeof *o);
    if (t->tipo & JS8_DATOS || b[0] & 0x80) {
        while (fin && saca(b, fin - 1u, 1))
            fin--;
        if (!fin)
            return 0;
        fin--;
        if (t->tipo & JS8_DATOS)
            lee_palabras(b, 0, fin, p);
        else if (fin < 2u)
            return 0;
        else if (b[0] & 0x40)
            lee_palabras(b, 2, fin, p);
        else
            lee_letras(b, 2, fin, p);
        return o->txt[0] != 0;
    }
    const uint32_t clase = b[0] >> 5;
    if (clase == 3u) {
        const uint32_t de = saca(b, 3, 28), a = saca(b, 31, 28), c = saca(b, 59, 5), x = b[8] & 63u;
        char q[12];
        saca_call(de, b[8] >> 7, o->de);
        saca_call(a, b[8] >> 6 & 1u, q);
        if (de > NCALL + 54u || a > NCALL + 54u || !o->de[0] || !q[0])
            return 0;
        p = pon(pon(pon(p, o->de), ": "), q);
        p = pon(p, orden[c]);
        if (x) {
            *p++ = ' ';
            p = pon_num(p, (int)x - 31, c == SNR || c == SNRHB);
        }
        pon(p, " ");
        o->suma = (uint8_t)(CON_SUMA >> c & 1u);
        return 1;
    }
    char call[12], loc[5];
    const uint32_t v = saca(b, 53, 16), b3 = b[8] & 7u;
    trozo_call(t, call);
    if (!call[0])
        return 0;
    if (clase == 0) {
        strcpy(o->de, call);
        p = pon(pon(p, call), ": ");
        p = v >> 15 ? pon(pon(p, "@ALLCALL "), cq[b3]) : pon(p, "@HB HEARTBEAT");
        saca_loc(v & NMAX, loc);
        p = pon(p, " ");
        pon(pon(p, loc), loc[0] ? " " : "");
        return 1;
    }
    p = pon(p, call);
    if (clase == 1u) {
        strcpy(o->de, call);
        pon(p, ": ");
        return 1;
    }
    if (v <= NGRID) {
        saca_loc(v, loc);
        p = pon(pon(p, " "), loc);
    } else if (v >= NUSER && v < NMAX) {
        const uint32_t w = (v - NUSER) & 255u, c = w & 128u ? (w & 64u ? SNRHB : SNR) : w & 127u;
        if (c > 31u)
            return 0;
        p = pon(p, orden[c]);
        if (w & 128u) {
            *p++ = ' ';
            p = pon_num(p, (int)(w & 63u) - 31, 1);
        }
        o->suma = (uint8_t)(CON_SUMA >> c & 1u);
    }
    pon(p, " ");
    return 1;
}

/* ---- escribir ---- */
void Txt_Suma(const char *s, uint32_t n, char o[4])
{
    uint32_t c = 0;                                  /* CRC-16 KERMIT */
    while (n--) {
        c ^= (uint8_t)*s++;
        for (int i = 0; i < 8; i++)
            c = c & 1u ? c >> 1 ^ 0x8408u : c >> 1;
    }
    o[0] = A41[c / 1681u];
    o[1] = A41[c % 1681u / 41u];
    o[2] = A41[c % 41u];
    o[3] = 0;
}

static void compuesta(const char *s, uint32_t n, uint32_t clase, uint32_t v, uint32_t b3, Js8_Trama *t)
{
    const uint64_t c = mete50(s, n);
    memset(t, 0, sizeof *t);
    mete(t->b, 0, 3, clase);
    mete(t->b, 3, 25, (uint32_t)(c >> 25));
    mete(t->b, 28, 25, (uint32_t)c & 0x1FFFFFFu);
    mete(t->b, 53, 16, v);
    mete(t->b, 69, 3, b3);
}

static int corta(char c) { return !cifra(c) && !letra(c); }       /* fin de palabra */

/* "CQ CQ CQ IN91", "HB IN91" y parecidos. Letras gastadas, o 0 */
static uint32_t baliza(const char *s, const char *yo, Js8_Trama *t)
{
    static const char *const tipos[10] = { "CQ CQ CQ", "CQ DX", "CQ QRP", "CQ CONTEST", "CQ FIELD", "CQ FD", "CQ CQ", "CQ", "HB", "HEARTBEAT" };
    const char *p = s;
    while (*p == ' ')
        p++;
    if (hay(p, "@ALLCALL ") || hay(p, "@HB "))
        for (p += p[1] == 'A' ? 8 : 3; *p == ' '; p++) { }
    for (uint32_t i = 0; i < 10u; i++) {
        const char *q = p + strlen(tipos[i]);
        if (!hay(p, tipos[i]) || !corta(*q) || (i == 9u && hay(q, " SNR")))
            continue;
        uint32_t v = NMAX;
        if (*q == ' ' && strlen(q) >= 5u && es_loc(q + 1) && corta(q[5])) {
            v = mete_loc(q + 1);
            q += 5;
        }
        compuesta(yo, (uint32_t)strlen(yo), 0, v | (i < 8u ? 0x8000u : 0u), i < 8u ? i : 0u, t);
        return (uint32_t)(q - s);
    }
    return 0;
}

/* "EA1ABC SNR -12", "EA1ABC HOLA", "@ALLCALL ..." */
struct dir { uint32_t n, a, c, num, suelta; int comp; };     /* n letras gastadas, a letras del destino, orden, numero + 31 o 0; suelta: "?" */
static int dirigido(const char *s, const char *yo, struct dir *d)
{
    /* en el orden de JS8Call: la primera que encaja */
    static const uint8_t mira[] = { 30, 22, 19, 10, 0, 16, 4, 6, 12, 3, 7, 8, 13, 12, 11, 24, 9, 2, 14, 28, 27, 26, 29, 25, 23, 21, 20, 18, 17, 15, 1 };
    uint32_t i = s[0] == '@', k;
    while (cifra(s[i]) || letra(s[i]) || s[i] == '/')
        i++;
    memset(d, 0, sizeof *d);
    d->a = i;
    if (!Txt_Indicativo(s, i, &d->comp) || (strlen(yo) == i && !strncmp(s, yo, i)))
        return 0;
    if (s[i] == '?' || s[i] == '>') {
        d->c = s[i] == '?' ? 0u : 5u;
        d->suelta = !d->c;
        d->n = i + 1u;
        return 1;
    }
    if (s[i] != ' ')
        return 0;
    for (k = 0; k < sizeof mira; k++) {
        const char *const o = orden[mira[k]];
        const uint32_t l = (uint32_t)strlen(o);
        if (!hay(s + i, o))
            continue;
        if (k == 8u) {                               /* " QUERY MSGS?" */
            if (s[i + l] != '?')
                continue;
            d->n = i + l + 1u;
        } else if (o[l - 1u] != '?' && o[l - 1u] != ':' && s[i + l] && s[i + l] != ' ') {
            continue;
        } else {
            d->n = i + l;
        }
        d->c = mira[k];
        break;
    }
    if (k == sizeof mira) {
        if (s[i + 1u] == '?' || s[i + 1u] == '>') {  /* " ?" */
            d->c = s[i + 1u] == '?' ? 0u : 5u;
            d->suelta = !d->c;
            d->n = i + 2u;
        } else {
            d->c = 31;
            d->n = i + 1u + (s[i + 1u] == ' ');
        }
        return 1;
    }
    if (d->c == SNR || d->c == SNRHB) {
        const char *p = s + d->n;
        int neg = 0, v;
        p += *p == ' ';
        if (*p == '-' || *p == '+')
            neg = *p++ == '-';
        if (!cifra(*p))
            return 1;
        v = *p++ - '0';
        if (cifra(*p) && v * 10 + *p - '0' <= 31)
            v = v * 10 + *p++ - '0';
        if (neg)
            v = -v;
        d->num = (uint32_t)((v < -30 ? -30 : v) + 31);
        d->n = (uint32_t)(p - s);
    }
    return 1;
}

uint32_t Txt_Tramas(const char *yo, const char *loc, const char *texto, uint32_t modo, Js8_Trama *o, uint32_t max)
{
    static char l[400];
    const uint32_t ny = (uint32_t)strlen(yo);
    uint32_t n = 0, datos = 0;
    int yo_comp;
    if (!Txt_Indicativo(yo, ny, &yo_comp))
        return 0;
    while (*texto == ' ')
        texto++;
    strncpy(l, texto, sizeof l - 20u);
    l[sizeof l - 20u] = 0;
    if (!strncmp(l, yo, ny) && (l[ny] == ':' || l[ny] == ' '))    /* el indicativo propio lo pone la trama */
        memmove(l, l + ny + 1u, strlen(l + ny + 1u) + 1u);
    for (uint32_t k = (uint32_t)strlen(l); k && l[k - 1u] == ' '; k--)
        l[k - 1u] = 0;
    char *p = l;
    while (*p == ' ')
        p++;
    while (*p) {
        struct dir d;
        uint32_t g;
        if (n + 2u > max)
            return 0;
        if (!datos && (g = baliza(p, yo, &o[n]))) {
            n++;
            p += g;
            continue;
        }
        if (!datos && dirigido(p, yo, &d)) {
            uint32_t py = 0, pa = 0;
            const uint32_t a = yo_comp || d.comp ? 0u : mete_call(p, d.a, &pa), y = a ? mete_call(yo, ny, &py) : 0u;
            if (a && y) {
                memset(&o[n], 0, sizeof *o);
                mete(o[n].b, 0, 3, 3);
                mete(o[n].b, 3, 28, y);
                mete(o[n].b, 31, 28, a);
                mete(o[n].b, 59, 5, d.c);
                o[n].b[8] = (uint8_t)(py << 7 | pa << 6 | d.num);
                n++;
            } else {                                 /* con un compuesto por medio: quien llama, y despues a quien y que */
                compuesta(yo, ny, 1, es_loc(loc) ? mete_loc(loc) : NMAX, 0, &o[n++]);
                compuesta(p, d.a, 2, NUSER + (d.c == SNR || d.c == SNRHB ? 128u | (d.c == SNRHB) << 6 | d.num : d.c), 0, &o[n++]);
            }
            p += d.n;
            datos = 1;
            if (!*p)
                break;
            if (!d.suelta)
                while (*p == ' ')
                    p++;
            if (*p && CON_SUMA >> d.c & 1u) {
                char c[4];
                Txt_Suma(p, (uint32_t)strlen(p), c);
                strcat(strcat(p, " "), c);
            }
            continue;
        }
        if (!n && !dentro(p, yo)) {                  /* texto suelto: con el indicativo delante */
            memmove(l + ny + 2u, p, strlen(p) + 1u);
            memcpy(l, yo, ny);
            memcpy(l + ny, ": ", 2);
            p = l;
        }
        datos = 1;
        g = mete_datos(p, modo, &o[n]);
        if (!g)
            return 0;
        n++;
        p += g;
    }
    if (n) {
        o[0].tipo |= JS8_PRIMERA;
        o[n - 1u].tipo |= JS8_ULTIMA;
    }
    return n;
}
