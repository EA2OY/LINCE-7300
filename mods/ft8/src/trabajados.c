/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - a quien se ha trabajado. Antes cabian 64 indicativos, los primeros del log, sin banda ni modo.
 * Cubos de 8 con el indicativo resumido en 32 bits; si no cabe sale uno de los mas antiguos. Solo el hilo de la app. */
#include "trabajados.h"
#include <string.h>
#include <math.h>

static Tr_Uno *tabla;
static uint32_t cuantos, paises[TR_PAISES / 32u];
#define MARCA 0x8000u                                    /* en m[TR_OTRO]: el pais de este ya se ha mirado */

static const struct { uint32_t lo, hi; char n[5]; } bandas[] = {
    { 1800000, 2000000, "160m" }, { 3500000, 4000000, "80m" }, { 5000000, 5500000, "60m" }, { 7000000, 7300000, "40m" },
    { 10100000, 10150000, "30m" }, { 14000000, 14350000, "20m" }, { 18068000, 18168000, "17m" }, { 21000000, 21450000, "15m" },
    { 24890000, 24990000, "12m" }, { 28000000, 29700000, "10m" }, { 50000000, 54000000, "6m" }, { 70000000, 70500000, "4m" },
    { 144000000, 148000000, "2m" }, { 430000000, 440000000, "70cm" } };
#define NBAN (sizeof bandas / sizeof bandas[0])

int Tr_Banda(uint32_t hz)
{
    for (uint32_t i = 0; i < NBAN; i++)
        if (hz >= bandas[i].lo && hz <= bandas[i].hi)
            return (int)i;
    return 15;
}

const char *Tr_NombreBanda(uint32_t hz)
{
    const int b = Tr_Banda(hz);
    return b < 15 ? bandas[b].n : "";
}

void Tr_Memoria(void *p)
{
    tabla = (Tr_Uno *)p;
    cuantos = 0;
    memset(paises, 0, sizeof paises);
    if (p)
        memset(p, 0, TR_BYTES);
}

uint32_t Tr_Cuantos(void) { return cuantos; }

/* EA1ABC/P, /M, /MM, /AM, /QRP y /1 son la misma estacion que EA1ABC; F/EA1ABC no */
static uint32_t resumen(const char *s)
{
    uint32_t n = 0, corte = 0;
    for (; s[n]; n++)
        if (s[n] == '/')
            corte = n;
    if (corte) {
        const char *const q = s + corte + 1u;
        if (!q[1] || !strcmp(q, "MM") || !strcmp(q, "AM") || !strcmp(q, "QRP"))
            n = corte;
    }
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < n; i++) {
        h ^= (uint8_t)(s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]);
        h *= 16777619u;
    }
    h ^= h >> 15; h *= 0x85EBCA6Bu; h ^= h >> 13;
    return h ? h : 1u;
}

/* cada indicativo tiene dos cubos posibles: va al que este mas vacio */
static Tr_Uno *cubo(uint32_t h, uint32_t k) { return tabla + (k ? (h >> 10) * 2654435761u >> 22 : h % TR_CUBOS) * TR_POR; }

static Tr_Uno *busca(uint32_t h)
{
    for (uint32_t k = 0; tabla && k < 2u; k++) {
        Tr_Uno *const c = cubo(h, k);
        for (uint32_t i = 0; i < TR_POR; i++)
            if (c[i].h == h)
                return &c[i];
    }
    return 0;
}

void Tr_Apunta(const char *call, int banda, uint32_t modo)
{
    if (!tabla || !call[0])
        return;
    const uint32_t h = resumen(call);
    Tr_Uno *u = busca(h);
    if (!u) {
        Tr_Uno *c = cubo(h, 0), *const d = cubo(h, 1);
        uint32_t i = 0, j = 0;
        while (i < TR_POR && c[i].h)
            i++;
        while (j < TR_POR && d[j].h)
            j++;
        if (j < i) {
            c = d; i = j;
        }
        if (i == TR_POR) {                               /* llenos los dos: fuera el primero */
            memmove(c, c + 1, (TR_POR - 1u) * sizeof *c);
            i = TR_POR - 1u;
        } else {
            cuantos++;
        }
        u = &c[i];
        memset(u, 0, sizeof *u);
        u->h = h;
    }
    /* 15 bits para las bandas; la 15 (ninguna) no se apunta: queda como trabajado "alguna vez" */
    if (banda >= 0 && banda < 15)
        u->m[modo < TR_OTRO ? modo : TR_OTRO] |= (uint16_t)(1u << banda);
}

uint32_t Tr_Mira(const char *call, int banda, uint32_t modo)
{
    const Tr_Uno *const u = busca(resumen(call));
    if (!u)
        return 0;
    const uint32_t b = banda >= 0 && banda < 15 ? 1u << banda : 0u;
    return TR_ALGUNA | ((u->m[0] | u->m[1] | u->m[2] | u->m[3] | u->m[TR_OTRO]) & b ? TR_BANDA : 0u) | (modo < TR_OTRO && (u->m[modo] & b) ? TR_IGUAL : 0u);
}

void Tr_Pais(uint32_t ent)
{
    if (ent < TR_PAISES)
        paises[ent >> 5] |= 1u << (ent & 31u);
}

int Tr_PaisVisto(uint32_t ent) { return ent < TR_PAISES && (paises[ent >> 5] >> (ent & 31u) & 1u); }

int Tr_PaisPendiente(const char *call)
{
    Tr_Uno *const u = busca(resumen(call));
    if (!u || (u->m[TR_OTRO] & MARCA))
        return 0;
    u->m[TR_OTRO] |= MARCA;
    return 1;
}

/* letras, cifras y barra, de 3 a 11, y una letra justo despues de una cifra */
int Tr_EsCall(const char *s)
{
    int cifra = 0, bien = 0;
    uint32_t n = 0;
    for (; s[n]; n++) {
        const int d = s[n] >= '0' && s[n] <= '9', l = s[n] >= 'A' && s[n] <= 'Z';
        if (n > 10u || (!d && !l && s[n] != '/'))
            return 0;
        bien |= l && cifra;
        cifra = d;
    }
    return n >= 3u && bien;
}

static int es_locator(const char *w)
{
    return strlen(w) == 4u && w[0] >= 'A' && w[0] <= 'R' && w[1] >= 'A' && w[1] <= 'R' && w[2] >= '0' && w[2] <= '9' && w[3] >= '0' && w[3] <= '9'
        && strcmp(w, "RR73");
}

static const char *palabra(const char *t, char *o, uint32_t max)       /* sin <>, ni el ; del final */
{
    uint32_t k = 0;
    while (*t == ' ')
        t++;
    for (; *t && *t != ' '; t++)
        if (*t != '<' && *t != '>' && *t != ';' && k + 1u < max)
            o[k++] = *t;
    o[k] = 0;
    return t;
}

int Tr_Zorro(const char *t, char a[12], char b[12], char zorro[12], char inf[4])
{
    char fin[6];
    if (!strchr(t, ';'))
        return 0;
    t = palabra(t, a, 12);
    t = palabra(t, fin, sizeof fin);
    t = palabra(t, b, 12);
    t = palabra(t, zorro, 12);
    palabra(t, inf, 4);
    return !strcmp(fin, "RR73") && Tr_EsCall(a) && Tr_EsCall(b) && (inf[0] == '-' || inf[0] == '+');
}

int Tr_Emisor(const char *t, char out[12])
{
    char w[4][13];
    uint32_t n = 0;
    out[0] = 0;
    if (strchr(t, ';')) {
        char x[12], y[12], i[4];
        if (Tr_Zorro(t, x, y, out, i) && Tr_EsCall(out))
            return 1;
        out[0] = 0;
        return 0;
    }
    while (*t && n < 4u) {
        uint32_t k = 0;
        while (*t == ' ')
            t++;
        for (; *t && *t != ' '; t++)
            if (*t != '<' && *t != '>' && k < 12u)
                w[n][k++] = *t;
        w[n][k] = 0;
        n += k != 0u;
    }
    if (n < 2u)
        return 0;
    const char *c = w[1];
    if (!strcmp(w[0], "CQ")) {                           /* CQ CALL [LOC], CQ DX CALL [LOC] */
        uint32_t k = n - 1u;
        if (k > 1u && es_locator(w[k]))
            k--;
        c = w[k > 2u ? 2u : k];
#ifdef LQ
    } else if (n == 4u && !strcmp(w[3], "73")) {         /* 73 a dos: A B QUIEN 73 */
        c = w[2];
#endif
    } else if (!Tr_EsCall(w[0]) && strcmp(w[0], "...")) {
        return 0;                                        /* texto libre */
    }
    if (!Tr_EsCall(c))
        return 0;
    strcpy(out, c);
    return 1;
}

static float acos_(float x)                              /* error menor de 0,0001 rad: medio km */
{
    const float a = x < 0 ? -x : x;
    const float r = sqrtf(1.0f - a) * (1.5707288f + a * (-0.2121144f + a * (0.0742610f - a * 0.0187293f)));
    return x < 0 ? 3.1415927f - r : r;
}

int32_t Tr_Distancia(const char *p, const char *q)
{
    if (!es_locator(p) || !es_locator(q))
        return -1;
    const float r = 0.017453293f;
    const float a = ((float)(p[1] - 'A') * 10.0f + (float)(p[3] - '0') - 89.5f) * r, c = ((float)(q[1] - 'A') * 10.0f + (float)(q[3] - '0') - 89.5f) * r;
    const float d = ((float)(p[0] - q[0]) * 20.0f + (float)(p[2] - q[2]) * 2.0f) * r;
    float z = sinf(a) * sinf(c) + cosf(a) * cosf(c) * cosf(d);
    z = z > 1.0f ? 1.0f : z < -1.0f ? -1.0f : z;
    return (int32_t)(6371.0f * acos_(z) + 0.5f);
}

/* ---- ADIF ---- */
enum { FUERA, NOMBRE, LARGO, TIPO, VALOR };

void Adif_Otro(Adif *a)
{
    a->call[0] = a->band[0] = a->mode[0] = a->sub[0] = a->freq[0] = 0;
}

static int igual(const char *a, const char *b)           /* a ya en mayusculas */
{
    return !strcmp(a, b);
}

static void copia(char *d, const char *s, uint32_t max)
{
    if (strlen(s) < max)
        strcpy(d, s);
    else
        d[0] = 0;
}

static int tag(const Adif *a)                            /* fin de una etiqueta sin valor */
{
    return igual(a->nom, "EOR");
}

static void valor(Adif *a)
{
    a->val[a->nv] = 0;
    if (igual(a->nom, "CALL")) copia(a->call, a->val, sizeof a->call);
    else if (igual(a->nom, "BAND")) copia(a->band, a->val, sizeof a->band);
    else if (igual(a->nom, "MODE")) copia(a->mode, a->val, sizeof a->mode);
    else if (igual(a->nom, "SUBMODE")) copia(a->sub, a->val, sizeof a->sub);
    else if (igual(a->nom, "FREQ")) copia(a->freq, a->val, sizeof a->freq);
    a->est = FUERA;
}

int Adif_Byte(Adif *a, char c)
{
    const char m = c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
    if (a->est == VALOR) {
        if (a->nv < sizeof a->val - 1u)
            a->val[a->nv++] = m;
        else
            a->nv = 255;                                 /* no cabe: no es ninguno de los que se miran */
        if (a->nv == 255) {
            a->nv = 0; a->val[0] = 0; a->nom[0] = 0;
        }
        if (!--a->quedan)
            valor(a);
        return 0;
    }
    if (c == '<') {
        a->est = NOMBRE; a->nn = 0; a->quedan = 0;
        return 0;
    }
    switch (a->est) {
    case NOMBRE:
        if (c == '>' || c == ':') {
            a->nom[a->nn < sizeof a->nom ? a->nn : 0] = 0;
            if (c == ':') {
                a->est = LARGO;
                return 0;
            }
            a->est = FUERA;
            return tag(a);
        }
        if (a->nn < sizeof a->nom - 1u)
            a->nom[a->nn++] = m;
        else
            a->nn = 0, a->nom[0] = 0, a->est = TIPO, a->quedan = 0;      /* nombre largo: no interesa, y no tapa lo que siga */
        return 0;
    case LARGO:
        if (c >= '0' && c <= '9' && a->quedan < 1000u) {
            a->quedan = a->quedan * 10u + (uint32_t)(c - '0');
            return 0;
        }
        if (c == ':') {
            a->est = TIPO;
            return 0;
        }
        /* fallthrough */
    case TIPO:
        if (c != '>') {
            if (a->est == LARGO)
                a->est = FUERA;                          /* un largo imposible: no es una etiqueta */
            return 0;
        }
        a->est = a->quedan ? VALOR : FUERA;
        a->nv = 0;
        return 0;
    default:
        return 0;
    }
}

int Adif_Banda(const Adif *a)
{
    for (uint32_t i = 0; i < NBAN && a->band[0]; i++) {
        const char *p = bandas[i].n, *q = a->band;
        while (*p && (*p >= 'a' ? *p - 32 : *p) == *q)
            p++, q++;
        if (!*p && !*q)
            return (int)i;
    }
    uint32_t hz = 0, dec = 0, punto = 0;                 /* MHz con decimales */
    for (const char *q = a->freq; *q && dec < 6u; q++) {
        if (*q == '.') {
            punto = 1;
        } else if (*q >= '0' && *q <= '9' && hz < 100000000u) {
            hz = hz * 10u + (uint32_t)(*q - '0');
            dec += punto;
        }
    }
    if (!hz || hz >= 1000000000u)
        return 15;
    for (; dec < 6u; dec++) {
        if (hz > 400000000u)
            return 15;
        hz *= 10u;
    }
    return Tr_Banda(hz);
}

uint32_t Adif_Modo(const Adif *a)
{
#ifdef LQ
    static const char n[TR_OTRO][5] = { "LQ8", "LQ4", "LQ2", "LQ16" };
#else
    static const char n[TR_OTRO][5] = { "FT8", "FT4", "FT2" };
#endif
    for (uint32_t i = 0; i < TR_OTRO; i++)
        if (!strcmp(a->mode, n[i]) || !strcmp(a->sub, n[i]))
            return i;
    return TR_OTRO;
}
