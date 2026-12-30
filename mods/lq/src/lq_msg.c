/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver lq_msg.h. El reparto de los bits es el de lq_lib (MIT, Luis Quesada, HB9IPH) */
#include "lq_msg.h"
#include "varicode.inc"
#include <string.h>
static uint8_t *P; static uint32_t pb;                   /* donde se lee o escribe */
static void mete(uint32_t v, uint32_t n) { while (n--) { if (pb < 77u && (v >> n & 1u)) P[pb >> 3] |= (uint8_t)(0x80u >> (pb & 7u)); pb++; } }
static uint32_t saca(uint32_t n) { uint32_t v = 0; while (n--) { v = v << 1 | (pb < 77u ? P[pb >> 3] >> (7u - (pb & 7u)) & 1u : 0); pb++; } return v; }
static int cifra(char c) { return c >= '0' && c <= '9'; }
static int letra(char c) { return c >= 'A' && c <= 'Z'; }

/* ---- numeros de los indicativos ---- */
uint32_t Lq_Num24(const char *s)
{
    uint32_t c = 0;
    for (; *s; s++) { c ^= (uint32_t)(uint8_t)*s << 16; for (int b = 0; b < 8; b++) c = c & 0x800000u ? ((c << 1) ^ 0x864CFBu) & 0xFFFFFFu : c << 1; }
    return c;
}
uint32_t Lq_Num16(const char *s)
{
    static const char A[] = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/@";
    uint64_t x = 0;
    for (uint32_t i = 0; i < 11u; i++) { const char *const q = *s ? strchr(A, *s) : A; if (!q) return 0; x = x * 38u + (uint64_t)(q - A); if (*s) s++; }
    return (uint32_t)(x * 47055833459ull >> 48);
}
#define N_AG 160u
static struct { char c[14]; uint16_t u, h16; uint32_t h24; } ag[N_AG];      /* los oidos; u: cuando se uso, 0 libre */
static uint16_t reloj; static char mio[14]; static uint32_t mio24, mio16;
void Lq_Mio(const char *c) { strncpy(mio, c, 13); mio24 = Lq_Num24(mio); mio16 = Lq_Num16(mio); }
void Lq_Apunta(const char *c)
{
    uint32_t v = 0;
    const uint32_t n = (uint32_t)strlen(c);
    if (n < 3u || n > 13u || *c == '<' || !strcmp(c, mio)) return;
    if (++reloj == 0) { for (uint32_t i = 0; i < N_AG; i++) if (ag[i].u) ag[i].u = 1; reloj = 2; }
    for (uint32_t i = 0; i < N_AG; i++) { if (ag[i].u && !strcmp(ag[i].c, c)) { ag[i].u = reloj; return; } if (ag[i].u < ag[v].u) v = i; }
    strcpy(ag[v].c, c); ag[v].u = reloj; ag[v].h24 = Lq_Num24(c); ag[v].h16 = (uint16_t)Lq_Num16(c);
}
static const char *quien(uint32_t h, uint32_t bits)      /* 24, 20 (los altos) o 16 (el otro numero) */
{
    uint32_t m = N_AG;
    if (*mio && (bits == 16u ? mio16 : mio24 >> (24u - bits)) == h) return mio;
    for (uint32_t i = 0; i < N_AG; i++) if (ag[i].u && (bits == 16u ? ag[i].h16 : ag[i].h24 >> (24u - bits)) == h && (m == N_AG || ag[i].u > ag[m].u)) m = i;
    return m < N_AG ? ag[m].c : "<...>";
}

/* ---- indicativos corrientes: 28 bits ---- */
static int normal(const char *s, uint32_t n, uint32_t *v)
{
    uint32_t d = 0;
    if (n < 3u || n > 6u) return 0;
    for (uint32_t i = 1; i <= 2u && i < n - 1u && !d; i++) if (cifra(s[i]) && n - 1u - i <= 3u) { uint32_t k = i + 1u; while (k < n && letra(s[k])) k++; if (k == n) d = i; }
    if (!d) return 0;
    for (uint32_t i = 0; i < d; i++) if (!cifra(s[i]) && !letra(s[i])) return 0;
    #define C36(c) (cifra(c) ? (uint32_t)((c) - '0') : 10u + (uint32_t)((c) - 'A'))
    uint32_t x = d == 2u ? C36(s[0]) + 1u : 0;
    x = x * 36u + C36(s[d - 1u]); x = x * 10u + (uint32_t)(s[d] - '0');
    for (uint32_t i = 1; i <= 3u; i++) x = x * 27u + (d + i < n ? (uint32_t)(s[d + i] - 'A') + 1u : 0);
    *v = x;
    return 1;
}
static char *de28(char *o, uint32_t v)
{
    static const char *const E[3] = { "DE", "QRZ", "CQ" };
    char t[6];
    if (v >= 262177560u) { if (v > 262177562u) return 0; const char *e = E[v - 262177560u]; while (*e) *o++ = *e++; return o; }
    for (int i = 5; i > 2; i--) { t[i] = (char)(v % 27u); v /= 27u; }
    if (!t[3]) return 0;
    *t = 0; t[2] = (char)('0' + v % 10u); v /= 10u; t[1] = (char)(v % 36u); v /= 36u;
    if (v) { v--; *o++ = (char)(v < 10u ? '0' + v : 'A' + v - 10u); }
    *o++ = (char)(t[1] < 10 ? '0' + t[1] : 'A' + t[1] - 10); *o++ = t[2];
    for (int i = 3; i < 6; i++) if (t[i]) *o++ = (char)('A' + t[i] - 1);
    return o;
}
static uint32_t sin_p(const char *s, uint32_t *p) { uint32_t n = (uint32_t)strlen(s); *p = n > 2u && s[n - 2u] == '/' && s[n - 1u] == 'P'; return *p ? n - 2u : n; }
int Lq_Normal(const char *s) { uint32_t p, v; const uint32_t n = sin_p(s, &p); return normal(s, n, &v); }

/* ---- los demas: base 38, 9 letras (48 bits) o 13 (69) ---- */
static int raro(const char *s, uint32_t n, uint32_t max)
{
    uint32_t a[3] = { 0, 0, 0 };
    if (!n || n > max) return 0;
    for (uint32_t i = 0; i < max; i++) {
        uint32_t k = 0;
        if (i < n) { if (letra(s[i])) k = 1u + (uint32_t)(s[i] - 'A'); else if (s[i] == '/') k = 27; else if (cifra(s[i])) k = 28u + (uint32_t)(s[i] - '0'); else return 0; }
        for (uint32_t j = 0; j < 3u; j++) { const uint64_t x = (uint64_t)a[j] * 38u + k; a[j] = (uint32_t)x; k = (uint32_t)(x >> 32); }
    }
    if (max == 13u) { mete(a[2], 5); mete(a[1], 32); } else mete(a[1], 16);
    mete(a[0], 32);
    return 1;
}
static char *de_raro(char *o, uint32_t max)
{
    static const char A[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ/0123456789";
    uint32_t a[3] = { 0, 0, 0 }, n = max;
    char t[13];
    if (max == 13u) { a[2] = saca(5); a[1] = saca(32); } else a[1] = saca(16);
    a[0] = saca(32);
    for (uint32_t i = max; i--;) { uint64_t r = 0; for (int j = 2; j >= 0; j--) { r = r << 32 | a[j]; a[j] = (uint32_t)(r / 38u); r %= 38u; } t[i] = A[r]; }
    if (a[0] || a[1] || a[2]) return 0;
    while (n && t[n - 1u] == ' ') n--;
    if (n < 3u) return 0;
    for (uint32_t i = 0; i < n; i++) { if (t[i] == ' ') return 0; *o++ = t[i]; }
    return o;
}
/* ---- locator, informe y apellido del CQ ---- */
static int es_loc(const char *s) { return strlen(s) == 4u && s[0] >= 'A' && s[0] <= 'R' && s[1] >= 'A' && s[1] <= 'R' && cifra(s[2]) && cifra(s[3]); }
static uint32_t loc(const char *s) { return *s ? (uint32_t)(s[0] - 'A') * 1800u + (uint32_t)(s[1] - 'A') * 100u + (uint32_t)(s[2] - '0') * 10u + (uint32_t)(s[3] - '0') : 32400u; }
static char *de_loc(char *o, uint32_t v) { if (v == 32400u) return o; if (v > 32400u) return 0; *o++ = ' '; *o++ = (char)('A' + v / 1800u); v %= 1800u; *o++ = (char)('A' + v / 100u); *o++ = (char)('0' + v / 10u % 10u); *o++ = (char)('0' + v % 10u); return o; }
static int inf(const char *s, int *v) { int g = 1; if (*s == '+' || *s == '-') g = *s++ == '-' ? -1 : 1; if (!cifra(s[0]) || !cifra(s[1]) || s[2]) return 0; *v = g * ((s[0] - '0') * 10 + s[1] - '0'); return 1; }
static uint32_t inf5(int v) { return (uint32_t)(v < -26 ? 0 : v > 5 ? 31 : v + 26); }
static char *de_inf(char *o, uint32_t v) { int x = (int)v - 26; *o++ = x < 0 ? '-' : '+'; if (x < 0) x = -x; *o++ = (char)('0' + x / 10); *o++ = (char)('0' + x % 10); return o; }
static int apel(const char *s, uint32_t *v)
{
    uint32_t x = 0;
    const uint32_t n = (uint32_t)strlen(s);
    if (!n) { *v = 0; return 1; }
    if (n == 3u && cifra(s[0]) && cifra(s[1]) && cifra(s[2])) { *v = (uint32_t)(s[0] - '0') * 100u + (uint32_t)(s[1] - '0') * 10u + (uint32_t)(s[2] - '0') + 1u; return 1; }
    if (n > 4u) return 0;
    for (uint32_t i = 0; i < 4u; i++) { uint32_t k = 0; if (i < n) { if (letra(s[i])) k = 1u + (uint32_t)(s[i] - 'A'); else if (s[i] >= '0' && s[i] <= '4') k = 27u + (uint32_t)(s[i] - '0'); else return 0; } x = x << 5 | k; }
    *v = 1000u + x;
    return *v < 1u << 20;
}
static char *de_apel(char *o, uint32_t v)
{
    if (!v) return o;
    *o++ = ' ';
    if (v <= 1000u) { v--; *o++ = (char)('0' + v / 100u); *o++ = (char)('0' + v / 10u % 10u); *o++ = (char)('0' + v % 10u); return o; }
    v -= 1000u;
    for (int i = 15; i >= 0; i -= 5) { const uint32_t k = v >> i & 31u; if (k) *o++ = (char)(k < 27u ? 'A' + k - 1u : '0' + k - 27u); }
    return o;
}
/* ---- texto libre ---- */
static int libre(const char *s)
{
    mete(5, 4);
    while (*s) {
        uint8_t c = (uint8_t)*s++;
        uint32_t i = 0;
        if ((c == 0xC2u || c == 0xC3u) && ((uint8_t)*s & 0xC0u) == 0x80u) c = (uint8_t)((uint8_t)*s++ + (c == 0xC3u ? 0x40u : 0));
        if ((c >= 'a' && c <= 'z') || (c >= 0xE0u && c != 0xF7u && c != 0xFFu)) c = (uint8_t)(c - 32u);
        while (i < 104u && VARI[i].c != c) i++;
        if (i == 104u) i = 0;
        if (pb + VARI[i].n > 77u) return 0;
        mete(VARI[i].v, VARI[i].n);
    }
    if (pb <= 69u) mete(7, 8);                           /* la marca de fin, si cabe */
    return 1;
}
static int de_libre(char *o)
{
    char *const z = o + LQ_TXT - 3u, *const o0 = o;
    while (pb < 77u && o < z) {
        uint32_t v = 0, n = 0, i = 104;
        while (n < 18u && pb < 77u && i == 104u) { v = v << 1 | saca(1); n++; for (i = 0; i < 104u && !(VARI[i].n == n && VARI[i].v == v); i++) ; }
        if (i == 104u || VARI[i].c == 4u || VARI[i].c == 1u) break;
        const uint8_t c = VARI[i].c;
        if (c == '\n') *o++ = ' '; else if (c < 128u) *o++ = (char)c; else { *o++ = (char)(c < 0xC0u ? 0xC2u : 0xC3u); *o++ = (char)(c < 0xC0u ? c : c - 0x40u); }
    }
    while (o > o0 && o[-1] == ' ') o--;
    *o = 0;
    return o > o0;
}
/* ---- todo ---- */
int Lq_Cifra(const char *texto, uint8_t p[10])
{
    char t[5][14];
    uint32_t n = 0, s1, s2, a = 0, b = 0, m;
    int v;
    P = p; pb = 0; memset(p, 0, 10); memset(t, 0, sizeof t);
    for (const char *s = texto; *s;) {
        uint32_t k = 0;
        while (*s == ' ') s++;
        if (!*s) break;
        if (n == 5u) return libre(texto);
        for (; *s && *s != ' '; s++) if (*s != '<' && *s != '>') { if (k == 13u) return libre(texto); t[n][k++] = (char)(*s >= 'a' && *s <= 'z' ? *s - 32 : *s); }
        n++;
    }
    if (n >= 2u && !strcmp(t[0], "CQ")) {
        const char *const lo = n > 2u && es_loc(t[n - 1u]) ? t[n - 1u] : "";
        const uint32_t q = n - 1u - (*lo != 0);
        const char *const ap = q == 2u ? t[1] : "";
        if (q > 2u || !apel(ap, &m)) return libre(texto);
        const uint32_t k = sin_p(t[q], &s1);
        if (normal(t[q], k, &a)) { mete(0, 10); mete(a, 28); mete(s1, 1); mete(m, 20); mete(loc(lo), 15); return 1; }
        if (*ap && k <= 9u) { mete(1, 8); if (!raro(t[q], k, 9)) return 0; mete(s1, 1); mete(m, 20); return 1; }
        if (*ap) return 0;
        if (k <= 9u) { mete(1, 10); if (!raro(t[q], k, 9)) return 0; mete(s1, 1); mete(loc(lo), 15); return 1; }
        mete(1, 7); if (!raro(t[q], k, 13)) return 0; mete(s1, 1);
        return 1;
    }
    if (n < 3u || strlen(t[0]) < 3u || strlen(t[1]) < 3u) return libre(texto);
    const uint32_t k1 = sin_p(t[0], &s1), k2 = sin_p(t[1], &s2);
    const int n1 = normal(t[0], k1, &a), n2 = normal(t[1], k2, &b);
    const char *const z = t[n - 1u], *const lo = n == 4u && es_loc(t[2]) ? t[2] : "";
    if (n == 3u && !strcmp(z, "73")) {
        if (n1 && n2) { mete(3, 10); mete(a, 28); mete(s1, 1); mete(b, 28); mete(s2, 1); return 1; }
        mete(1, 4); mete(Lq_Num24(t[0]), 24); if (!raro(t[1], k2, 9)) return 0; mete(s2, 1);
        return 1;
    }
    if (n == 3u && *z == 'R' && inf(z + 1, &v)) {
        if (n1 && n2) { mete(2, 10); mete(a, 28); mete(s1, 1); mete(b, 28); mete(s2, 1); mete(inf5(v), 5); return 1; }
        mete(3, 3); mete(Lq_Num16(t[1]), 16); for (int i = 0; i < 2; i++) { mete(Lq_Num24(t[0]), 24); mete(inf5(v), 5); }
        return 1;
    }
    if ((n == 3u || *lo) && inf(z, &v)) {
        if (n1 && n2 && !s1 && !s2) { mete(1, 1); mete(a, 28); mete(b, 28); mete(loc(lo), 15); mete(inf5(v), 5); return 1; }
        if (n2) { mete(4, 4); mete(Lq_Num24(t[0]), 24); mete(b, 28); mete(s2, 1); mete(loc(lo), 15); mete(inf5(v), 5); return 1; }
        mete(1, 3); mete(Lq_Num24(t[0]) >> 4, 20); if (!raro(t[1], k2, 9)) return 0; mete(s2, 1); mete(inf5(v), 5);
        return 1;
    }
    return libre(texto);
}
static char *pega(char *o, const char *s) { while (*s) *o++ = *s++; return o; }
static char *con_p(char *o, const char *ini, uint32_t p) { if (!o) return 0; if (p) { *o++ = '/'; *o++ = 'P'; } *o = 0; Lq_Apunta(ini); return o; }
int Lq_Lee(const uint8_t p[10], char o[LQ_TXT])
{
    char c1[16], c2[16], *q, *e = o;
    uint32_t a, b, r, h;
    P = (uint8_t *)p; pb = 0; *o = 0;
    #define VA(x) do { if (!(x)) return 0; } while (0)
    if (saca(1)) {                                       /* 1: llamada corriente */
        a = saca(28); b = saca(28); h = saca(15); r = saca(5);
        VA(con_p(de28(c1, a), c1, 0)); VA(con_p(de28(c2, b), c2, 0));
        e = pega(pega(pega(o, c1), " "), c2); VA(e = de_loc(e, h)); *e++ = ' '; e = de_inf(e, r);
    } else if (saca(1)) {
        if (saca(1)) {                                   /* 011: informe y 73 a dos a la vez */
            const char *const dx = quien(saca(16), 16);
            a = saca(24); r = saca(5); b = saca(24); h = saca(5);
            e = pega(o, quien(a, 24));
            if (a == b || !b) { *e++ = ' '; e = pega(pega(e, dx), " R"); e = de_inf(e, r); }
            else {
                char t[48];                              /* puede no caber entero: indicativos largos */
                q = de_inf(pega(pega(t, quien(a, 24)), " R"), r); q = de_inf(pega(pega(pega(q, " "), quien(b, 24)), " R"), h); q = pega(pega(q, " "), dx); *q = 0;
                strncpy(o, t, LQ_TXT - 1u); o[LQ_TXT - 1u] = 0; return 1;
            }
        } else if (saca(1)) return de_libre(o);          /* 0101 */
        else {                                           /* 0100: llamada con /P o a un indicativo raro */
            h = saca(24); b = saca(28); a = saca(1); VA(con_p(de28(c2, b), c2, a)); if (a) Lq_Apunta(c2);
            e = pega(pega(pega(o, quien(h, 24)), " "), c2); VA(e = de_loc(e, saca(15))); *e++ = ' '; e = de_inf(e, saca(5));
        }
    } else if (saca(1)) {                                /* 001: llama un indicativo raro */
        h = saca(20); VA(q = de_raro(c2, 9)); VA(con_p(q, c2, saca(1)));
        e = pega(pega(pega(o, quien(h, 20)), " "), c2); *e++ = ' '; e = de_inf(e, saca(5));
    } else if (saca(1)) {                                /* 0001 */
        h = saca(24); VA(q = de_raro(c2, 9)); VA(con_p(q, c2, saca(1)));
        e = pega(pega(pega(pega(o, quien(h, 24)), " "), c2), " 73");
    } else if (saca(1)) return 0;                        /* 00001: reservado */
    else if (saca(1)) {
        if (saca(1)) { if (!saca(1)) return 0;           /* 00000111: 73 a dos */
            const char *const dx = quien(saca(16), 16); char t[48];
            a = saca(24); b = saca(24); q = pega(t, quien(a, 24)); if (a != b && b) q = pega(pega(q, " "), quien(b, 24)); q = pega(pega(pega(q, " "), dx), " 73"); *q = 0; strncpy(o, t, LQ_TXT - 1u); o[LQ_TXT - 1u] = 0; return 1; }
        return 0;
    } else if (saca(1)) { VA(q = de_raro(c1, 13)); VA(con_p(q, c1, saca(1))); e = pega(pega(o, "CQ "), c1); }      /* 0000001 */
    else if (saca(1)) { VA(q = de_raro(c1, 9)); VA(con_p(q, c1, saca(1))); e = de_apel(pega(o, "CQ"), saca(20)); e = pega(pega(e, " "), c1); }
    else if (saca(1)) {                                  /* 000000001x */
        const uint32_t s73 = saca(1);
        a = saca(28); r = saca(1); VA(con_p(de28(c1, a), c1, r)); b = saca(28); r = saca(1); VA(con_p(de28(c2, b), c2, r));
        e = pega(pega(pega(o, c1), " "), c2); if (s73) e = pega(e, " 73"); else e = de_inf(pega(e, " R"), saca(5));
    } else if (saca(1)) { VA(q = de_raro(c1, 9)); VA(con_p(q, c1, saca(1))); e = pega(pega(o, "CQ "), c1); VA(e = de_loc(e, saca(15))); }
    else {
        a = saca(28); r = saca(1); VA(con_p(de28(c1, a), c1, r)); e = de_apel(pega(o, "CQ"), saca(20)); e = pega(pega(e, " "), c1); VA(e = de_loc(e, saca(15)));
    }
    *e = 0;
    return 1;
}
