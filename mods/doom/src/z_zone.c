/* SPDX-License-Identifier: GPL-2.0-or-later - EA2OY: la memoria del juego (z_zone.h) */
#include "z_zone.h"
#include "lprintf.h"
typedef struct bloque { uint32_t n, marca; void **user; struct bloque *sig, *ant; uint32_t tag; } Bloque;      /* n: con la cabecera; tag 0: libre */
#define CAB ((sizeof(Bloque) + 7u) & ~7u)
static Bloque *base, *fin;                               /* fin: un bloque de cierre */
uint32_t z_marca = 1;
void Z_Init(void *sitio, uint32_t bytes)
{
    base = sitio;
    bytes &= ~7u;
    fin = (Bloque *)((char *)sitio + bytes - CAB);
    *base = (Bloque){ bytes - CAB, 0, 0, fin, 0, 0 };
    *fin = (Bloque){ CAB, 0, 0, 0, base, PU_STATIC };
}
static Bloque *de(void *p) { return (Bloque *)((char *)p - CAB); }
static Bloque *suelta(Bloque *b)                         /* y se junta con los libres de al lado */
{
    if (b->tag && b->user) *b->user = 0;
    b->tag = 0; b->user = 0;
    Bloque *o = b->sig;
    if (!o->tag) { b->n += o->n; b->sig = o->sig; b->sig->ant = b; }
    o = b->ant;
    if (o && !o->tag) { o->n += b->n; o->sig = b->sig; o->sig->ant = o; b = o; }
    return b;
}
static bool puede(const Bloque *b) { return !b->tag || (b->tag == PU_CACHE && b->marca != z_marca); }
static void *corta(Bloque *b, uint32_t n, int tag, void **user, bool arriba)
{
    const uint32_t s = b->n - n;
    if (s >= CAB + 16u) {
        Bloque *r = (Bloque *)((char *)b + (arriba ? s : n));
        r->n = arriba ? n : s; r->sig = b->sig; r->ant = b; r->sig->ant = r; r->tag = 0; r->user = 0;
        b->sig = r; b->n = arriba ? s : n;
        if (arriba) b = r;
    }
    b->tag = (uint32_t)tag; b->user = user; b->marca = z_marca;
    void *const p = (char *)b + CAB;
    if (user) *user = p;
    return p;
}
static Bloque *despeja(Bloque *a, uint32_t n)            /* a y los siguientes, hasta n */
{
    if (a->tag) a = suelta(a);
    while (a->n < n) a = suelta(a->sig);
    return a;
}
static void *busca(int size, int tag, void **user)
{
    const uint32_t n = (((uint32_t)size + 7u) & ~7u) + CAB;
    for (Bloque *a = base; a != fin; a = a->sig) {
        if (!puede(a)) continue;
        uint32_t s = 0;
        Bloque *b = a;
        for (; b != fin && puede(b); b = b->sig) if ((s += b->n) >= n) return corta(despeja(a, n), n, tag, user, false);
        if (b == fin) break;
        a = b;
    }
    return 0;
}
void *Z_Si(int size, int tag) { void *const p = busca(size, tag, 0); if (p) memset(p, 0, (size_t)size); return p; }
void *Z_Malloc(int size, int tag, void **user)
{
    void *const p = busca(size, tag, user);
    if (p) return p;
    I_Error("MEM");
}
void *Z_Calloc(size_t c, size_t s, int tag, void **user) { void *const p = Z_Malloc((int)(c * s), tag, user); memset(p, 0, c * s); return p; }
void *Z_Realloc(void *p, size_t n, int tag, void **user)
{
    void *const q = Z_Malloc((int)n, tag, user);
    if (p) { const uint32_t v = de(p)->n - CAB; memcpy(q, p, v < n ? v : n); Z_Free(p); if (user) *user = q; }
    return q;
}
void Z_Free(void *p) { if (p) suelta(de(p)); }
void Z_FreeTags(int a, int z)
{
    for (Bloque *b = base; b != fin; b = b->sig) if (b->tag && (int)b->tag >= a && (int)b->tag <= z) b = suelta(b);
}
void *Z_Cache(int size, void **user, bool quita)
{
    const uint32_t n = (((uint32_t)size + 7u) & ~7u) + CAB;
    for (Bloque *b = fin->ant; b; b = b->ant) if (!b->tag && b->n >= n) return corta(b, n, PU_CACHE, user, true);
    if (!quita) return 0;
    /* los bloques seguidos que hagan sitio, y que el mas nuevo de ellos sea lo mas viejo posible */
    Bloque *mejor = 0;
    uint32_t vm = 0xFFFFFFFFu;
    for (Bloque *a = base; a != fin; a = a->sig) {
        if (!puede(a)) continue;
        uint32_t s = 0, v = 0;
        Bloque *b = a;
        for (; b != fin && puede(b); b = b->sig) {
            if (b->tag && b->marca > v) v = b->marca;
            if (v >= vm) break;
            if ((s += b->n) >= n) { mejor = a; vm = v; break; }
        }
    }
    return mejor ? corta(despeja(mejor, n), n, PU_CACHE, user, true) : 0;
}
void Z_Usa(void *p) { de(p)->marca = z_marca; }
uint32_t Z_Libre(void) { uint32_t m = 0; for (const Bloque *b = base; b != fin; b = b->sig) if (!b->tag && b->n > m) m = b->n; return m; }
int Z_Recorre(int (*f)(void *, uint32_t, int, void **))
{
    for (Bloque *b = base; b != fin; b = b->sig) if (b->tag && b->tag != PU_CACHE && !f((char *)b + CAB, b->n - CAB, (int)b->tag, b->user)) return 0;
    return 1;
}
void Z_Vacia(void)
{
    for (Bloque *b = base; b != fin; b = b->sig) if (b->tag == PU_CACHE && b->user) *b->user = 0;
    Z_Init(base, (uint32_t)((char *)fin - (char *)base) + CAB);
}
void *Z_Pon(void *p, uint32_t n, int tag, void **user)
{
    Bloque *b = base, *const d = de(p);
    n += CAB;
    if (d < base || d >= fin) return 0;
    while (b->sig && b->sig <= d) b = b->sig;            /* el hueco donde cae */
    if (b->tag || (d > b && (char *)d < (char *)b + CAB) || (char *)d + n > (char *)b + b->n) return 0;
    if (d > b) { const uint32_t s = (uint32_t)((char *)d - (char *)b); *d = (Bloque){ b->n - s, 0, 0, b->sig, b, 0 }; b->sig->ant = d; b->n = s; b->sig = d; }
    if (d->n > n && d->n - n < CAB + 16u) n = d->n;
    corta(d, n, tag, 0, false);
    d->user = user;
    return p;
}
#ifdef REVISA
int printf(const char *, ...);
void Z_Lista(void) { for (const Bloque *b = base; b != fin; b = b->sig) if (b->n > 3000u) printf("  %7u %6u tag %u %s\n", (uint32_t)((const char *)b - (const char *)base), b->n, b->tag, b->tag == PU_CACHE && b->marca == z_marca ? "FIJO" : ""); }
#endif
