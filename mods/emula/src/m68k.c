/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - EMULA: el 68000, entero, con sus tiempos aproximados. Escrito de cero a partir del manual de Motorola. Se compara con otro en tests/. */
#pragma GCC optimize("O2")
#include "emu.h"
#include "m68k.h"
M68 *K;
uint8_t *k_ram;
#ifdef K_PRUEBA
extern int k_impar;                                      /* solo en tests/: ha pedido una palabra en direccion impar */
#define IMPAR(a) (k_impar |= (int)((a) & 1u))
#else
#define IMPAR(a) ((void)0)
#endif
#define D K->d
#define A K->a
static uint32_t k_sucio;                                 /* ha escrito, o ha leido algo que puede cambiar solo */
static inline uint32_t be16(const uint8_t *p) { return __builtin_bswap16(*(const uint16_t *)(const void *)p); }
#ifdef NEO                                               /* mods/neogeo: el cartucho viene con los octetos cambiados de dos en dos, y tiene un banco en 200000 */
extern uint32_t neo_pag[4], neo_esp;                      /* neo_esp: desde ahi hasta 300000 no hay cartucho, sino su chip */
static inline uint32_t r16(uint32_t a)
{
    IMPAR(a);
    a &= 0xFFFFFEu;
    const uint32_t t = a >> 20;
    if (t == 1u) return be16(k_ram + (a & 0xFFFEu));
    if (a < neo_esp) { const uint32_t n = neo_pag[t] + (a >> 13 & 127u); const uint8_t *p = rom_tabla[n]; if (!p) p = Pg(n); return *(const uint16_t *)(const void *)(p + (a & 0x1FFEu)); }
    k_sucio = 1;
    return k_lee16(a);
}
static inline uint32_t r8(uint32_t a)
{
    a &= 0xFFFFFFu;
    const uint32_t t = a >> 20;
    if (t == 1u) return k_ram[a & 0xFFFFu];
    if (a < neo_esp) { const uint32_t n = neo_pag[t] + (a >> 13 & 127u); const uint8_t *p = rom_tabla[n]; if (!p) p = Pg(n); return p[(a & 0x1FFFu) ^ 1u]; }
    k_sucio = 1;
    return k_lee8(a);
}
#define ES_RAM(a) ((a) >> 20 == 1u)
#else
#define ES_RAM(a) ((a) >= 0xE00000u)
static inline uint32_t r16(uint32_t a)
{
    IMPAR(a);
    a &= 0xFFFFFEu;
    if (a >= 0xE00000u) return be16(k_ram + (a & 0xFFFEu));
    if (a < rom_tam) { const uint8_t *p = rom_tabla[a >> 13]; if (!p) p = Pg(a >> 13); return be16(p + (a & 0x1FFEu)); }
    k_sucio = 1;
    return k_lee16(a);
}
static inline uint32_t r8(uint32_t a)
{
    a &= 0xFFFFFFu;
    if (a >= 0xE00000u) return k_ram[a & 0xFFFFu];
    if (a < rom_tam) { const uint8_t *p = rom_tabla[a >> 13]; if (!p) p = Pg(a >> 13); return p[a & 0x1FFFu]; }
    k_sucio = 1;
    return k_lee8(a);
}
#endif
static inline uint32_t r32(uint32_t a) { const uint32_t h = r16(a); return h << 16 | r16(a + 2u); }
static inline void w16(uint32_t a, uint32_t v) { IMPAR(a); k_sucio = 1; a &= 0xFFFFFEu; if (ES_RAM(a)) *(uint16_t *)(void *)(k_ram + (a & 0xFFFEu)) = __builtin_bswap16((uint16_t)v); else k_esc16(a, v & 0xFFFFu); }
static inline void w8(uint32_t a, uint32_t v) { k_sucio = 1; a &= 0xFFFFFFu; if (ES_RAM(a)) k_ram[a & 0xFFFFu] = (uint8_t)v; else k_esc8(a, v & 255u); }
static inline void w32(uint32_t a, uint32_t v) { w16(a, v >> 16); w16(a + 2u, v); }
uint32_t M68_Lee16(uint32_t a) { return r16(a); }
static inline uint32_t im16(void) { const uint32_t v = r16(K->pc); K->pc += 2u; return v; }
static inline uint32_t im32(void) { const uint32_t v = im16(); return v << 16 | im16(); }
#define S16(v) ((uint32_t)(int32_t)(int16_t)(v))
#define S8(v) ((uint32_t)(int32_t)(int8_t)(v))
static const uint32_t MA[3] = { 0xFFu, 0xFFFFu, 0xFFFFFFFFu };
static const uint8_t SH[3] = { 24, 16, 0 };
#define CY(n) (K->cic -= (n))

/* ---- donde esta el dato ---- */
static uint32_t indice(uint32_t base)
{
    const uint32_t e = im16(), r = e >> 12 & 7u, v = e & 0x8000u ? A[r] : D[r];
    return base + S8(e) + (e & 0x800u ? v : S16(v));
}
static uint32_t ea(uint32_t m, uint32_t r, uint32_t sz)  /* solo los que estan en memoria */
{
    static const uint8_t T[12][2] = { { 0, 0 }, { 0, 0 }, { 4, 8 }, { 4, 8 }, { 6, 10 }, { 8, 12 }, { 10, 14 }, { 8, 12 }, { 12, 16 }, { 8, 12 }, { 10, 14 }, { 4, 8 } };
    const uint32_t k = m < 7u ? m : 7u + r, paso = sz == 2u ? 4u : sz == 1u ? 2u : r == 7u ? 2u : 1u;
    uint32_t a;
    CY(T[k > 11u ? 11u : k][sz == 2u]);
    switch (k) {
    case 2: return A[r];
    case 3: a = A[r]; A[r] += paso; return a;
    case 4: return A[r] -= paso;
    case 5: a = A[r]; return a + S16(im16());
    case 6: return indice(A[r]);
    case 7: return S16(im16());
    case 8: return im32();
    case 9: a = K->pc; return a + S16(im16());
    case 10: return indice(K->pc);
    default: a = K->pc; K->pc += sz == 2u ? 4u : 2u; return sz ? a : a + 1u;
    }
}
static inline uint32_t rs(uint32_t a, uint32_t sz) { return sz == 1u ? r16(a) : sz ? r32(a) : r8(a); }
static inline void ws(uint32_t a, uint32_t v, uint32_t sz) { if (sz == 1u) w16(a, v); else if (sz) w32(a, v); else w8(a, v); }
static inline uint32_t lee(uint32_t m, uint32_t r, uint32_t sz)
{
    if (m == 0u) return D[r] & MA[sz];
    if (m == 1u) return A[r] & MA[sz];
    return rs(ea(m, r, sz), sz);
}
static inline void pon_d(uint32_t r, uint32_t v, uint32_t sz) { D[r] = (D[r] & ~MA[sz]) | (v & MA[sz]); }

/* ---- cuentas ---- */
static inline void nz(uint32_t v, uint32_t sz) { K->n = v << SH[sz]; K->z = v & MA[sz]; }
static inline void logica(uint32_t v, uint32_t sz) { nz(v, sz); K->v = K->c = 0; }
static uint32_t suma(uint32_t d, uint32_t s, uint32_t sz)
{
    const uint32_t a = d << SH[sz], b = s << SH[sz], r = a + b;
    K->c = K->x = r < a; K->v = (~(a ^ b) & (a ^ r)) >> 31; K->n = r; K->z = r;
    return r >> SH[sz];
}
static uint32_t resta(uint32_t d, uint32_t s, uint32_t sz, int cmp)
{
    const uint32_t a = d << SH[sz], b = s << SH[sz], r = a - b;
    K->c = b > a; if (!cmp) K->x = K->c; K->v = ((a ^ b) & (a ^ r)) >> 31; K->n = r; K->z = r;
    return r >> SH[sz];
}
static uint32_t sumax(uint32_t d, uint32_t s, uint32_t sz)
{
    const uint64_t t = (uint64_t)(d & MA[sz]) + (s & MA[sz]) + K->x;
    const uint32_t r = (uint32_t)t & MA[sz], h = 31u - SH[sz];
    K->c = K->x = (uint32_t)(t >> (h + 1u)) & 1u; K->v = (~(d ^ s) & (d ^ r)) >> h & 1u; K->n = r << SH[sz]; if (r) K->z = r;
    return r;
}
static uint32_t restax(uint32_t d, uint32_t s, uint32_t sz)
{
    const uint64_t t = (uint64_t)(d & MA[sz]) - (s & MA[sz]) - K->x;
    const uint32_t r = (uint32_t)t & MA[sz], h = 31u - SH[sz];
    K->c = K->x = (uint32_t)(t >> 63); K->v = ((d ^ s) & (d ^ r)) >> h & 1u; K->n = r << SH[sz]; if (r) K->z = r;
    return r;
}
static uint32_t abcd(uint32_t d, uint32_t s)
{
    uint32_t r = (d & 15u) + (s & 15u) + K->x, c = 0;
    const uint32_t b = d + s + K->x;
    if (r > 9u) r += 6u;
    r += (d & 0xF0u) + (s & 0xF0u);
    if (r > 0x9Fu) { r += 0x60u; c = 1; }
    K->c = K->x = c; r &= 255u; K->v = (~b & r) >> 7 & 1u; K->n = r << 24; if (r) K->z = r;
    return r;
}
static uint32_t sbcd(uint32_t d, uint32_t s)
{
    const uint32_t b = d - s - K->x;
    uint32_t r = b, c = 0;
    if ((int32_t)((d & 15u) - (s & 15u) - K->x) < 0) r -= 6u;
    if ((int32_t)b < 0) { r -= 0x60u; }
    if ((int32_t)r < 0) c = 1;
    K->c = K->x = c; r &= 255u; K->v = (b & ~r) >> 7 & 1u; K->n = r << 24; if (r) K->z = r;
    return r;
}
static int cond(uint32_t c)
{
    const uint32_t n = K->n >> 31, z = !K->z;
    switch (c) {
    case 0: return 1; case 1: return 0; case 2: return !K->c && !z; case 3: return K->c || z; case 4: return !K->c; case 5: return (int)K->c; case 6: return !z; case 7: return (int)z;
    case 8: return !K->v; case 9: return (int)K->v; case 10: return !n; case 11: return (int)n; case 12: return n == K->v; case 13: return n != K->v; case 14: return !z && n == K->v; default: return z || n != K->v;
    }
}

/* ---- estado y excepciones ---- */
static uint32_t ccr(void) { return K->x << 4 | (K->n >> 31) << 3 | (K->z ? 0u : 4u) | K->v << 1 | K->c; }
static void pon_ccr(uint32_t v) { K->x = v >> 4 & 1u; K->n = v << 28; K->z = !(v & 4u); K->v = v >> 1 & 1u; K->c = v & 1u; }
uint32_t M68_SR(void) { return ccr() | (uint32_t)K->im << 8 | (uint32_t)K->s << 13 | (uint32_t)K->t << 15; }
void M68_PonSR(uint32_t v)
{
    pon_ccr(v);
    const uint8_t s = v >> 13 & 1u;
    if (s != K->s) { const uint32_t t = A[7]; A[7] = K->otra; K->otra = t; K->s = s; }
    K->im = v >> 8 & 7u; K->t = v >> 15 & 1u;
}
static void excepcion(uint32_t v, uint32_t pc)
{
    const uint32_t sr = M68_SR();
    if (!K->s) { const uint32_t t = A[7]; A[7] = K->otra; K->otra = t; K->s = 1; }
    K->t = 0;
    A[7] -= 4u; w32(A[7], pc); A[7] -= 2u; w16(A[7], sr);
    K->pc = r32(v * 4u);
    CY(34);
}
static uint32_t desplaza(uint32_t op, uint32_t v, uint32_t n, uint32_t sz)      /* op: 0 ASR 1 ASL 2 LSR 3 LSL 4 ROXR 5 ROXL 6 ROR 7 ROL */
{
    const uint32_t w = 32u - SH[sz], m = MA[sz];
    v &= m;
    K->v = 0;
    if (!n) { K->c = op == 4u || op == 5u ? K->x : 0u; nz(v, sz); return v; }
    switch (op) {
    case 0: { const int32_t s = (int32_t)(v << SH[sz]) >> SH[sz]; K->c = K->x = (uint32_t)(s >> (n > 31u ? 31u : n - 1u)) & 1u; if (n > w) K->c = K->x = (uint32_t)(s >> 31) & 1u; v = (uint32_t)(s >> (n > 31u ? 31u : n)); break; }
    case 1: {
        const uint32_t s = v << SH[sz];                  /* cambia el signo por el camino? */
        if (n >= w) K->v = v != 0; else { const uint32_t t = s >> (31u - n); K->v = t != 0 && t != (2u << n) - 1u; }
        if (n > 31u && w == 32u) K->v = v != 0;
        K->c = K->x = n > w ? 0u : v >> (w - n) & 1u; v = n > 31u ? 0u : v << n;
        break;
    }
    case 2: K->c = K->x = n > w ? 0u : v >> (n - 1u) & 1u; v = n > 31u ? 0u : v >> n; break;
    case 3: K->c = K->x = n > w ? 0u : v >> (w - n) & 1u; v = n > 31u ? 0u : v << n; break;
    case 4: for (n %= w + 1u; n; n--) { const uint32_t c = v & 1u; v = v >> 1 | K->x << (w - 1u); K->x = c; } K->c = K->x; break;
    case 5: for (n %= w + 1u; n; n--) { const uint32_t c = v >> (w - 1u) & 1u; v = (v << 1 | K->x) & m; K->x = c; } K->c = K->x; break;
    case 6: n %= w; if (n) v = v >> n | v << (w - n); K->c = v >> (w - 1u) & 1u; break;
    default: n %= w; if (n) v = v << n | v >> (w - n); K->c = v & 1u; break;
    }
    v &= m;
    nz(v, sz);
    return v;
}
static void ilegal(void) { excepcion(4, K->pc - 2u); }

/* ---- por el primer digito ---- */
static void g0(uint32_t op)
{
    const uint32_t m = op >> 3 & 7u, r = op & 7u, k = op >> 9 & 7u;
    if ((op & 0x138u) == 0x108u) {                       /* MOVEP */
        uint32_t a = A[r] + S16(im16());
        CY(op & 0x40u ? 24 : 16);
        switch (op >> 6 & 3u) {
        case 0: pon_d(k, r8(a) << 8 | r8(a + 2u), 1); break;
        case 1: D[k] = r8(a) << 24 | r8(a + 2u) << 16 | r8(a + 4u) << 8 | r8(a + 6u); break;
        case 2: w8(a, D[k] >> 8); w8(a + 2u, D[k]); break;
        default: w8(a, D[k] >> 24); w8(a + 2u, D[k] >> 16); w8(a + 4u, D[k] >> 8); w8(a + 6u, D[k]); break;
        }
        return;
    }
    if ((op & 0x100u) || k == 4u) {                      /* bits */
        const uint32_t b = op & 0x100u ? D[k] : im16(), t = op >> 6 & 3u;
        CY(op & 0x100u ? 4 : 8);
        if (!m) {
            const uint32_t q = 1u << (b & 31u);
            K->z = D[r] & q;
            if (t == 1u) D[r] ^= q; else if (t == 2u) D[r] &= ~q; else if (t) D[r] |= q;
            CY(t ? 4 : 2);
            return;
        }
        const uint32_t a = ea(m, r, 0), v = r8(a), q = 1u << (b & 7u);
        K->z = v & q;
        if (t) { w8(a, t == 1u ? v ^ q : t == 2u ? v & ~q : v | q); CY(4); }
        return;
    }
    const uint32_t sz = op >> 6 & 3u;
    if (sz == 3u || k == 7u) { ilegal(); return; }
    const uint32_t s = sz == 2u ? im32() : im16() & MA[sz];
    CY(sz == 2u ? 16 : 8);
    if (m == 7u && r == 4u) {                            /* al registro de estado */
        const uint32_t t = sz ? M68_SR() : ccr(), v = k == 0u ? t | s : k == 1u ? t & s : t ^ s;
        CY(12);
        if (!sz) pon_ccr(v); else if (K->s) M68_PonSR(v); else excepcion(8, K->pc - 4u);
        return;
    }
    const uint32_t a = m ? ea(m, r, sz) : 0u, d = m ? rs(a, sz) : D[r];
    uint32_t v;
    switch (k) {
    case 0: v = d | s; logica(v, sz); break;
    case 1: v = d & s; logica(v, sz); break;
    case 2: v = resta(d, s, sz, 0); break;
    case 3: v = suma(d, s, sz); break;
    case 5: v = d ^ s; logica(v, sz); break;
    default: resta(d, s, sz, 1); return;
    }
    if (m) { ws(a, v, sz); CY(sz == 2u ? 4 : 4); } else pon_d(r, v, sz);
}
static void mueve(uint32_t op, uint32_t sz)
{
    const uint32_t v = lee(op >> 3 & 7u, op & 7u, sz), r = op >> 9 & 7u, m = op >> 6 & 7u;
    CY(4);
    if (m == 1u) { A[r] = sz == 1u ? S16(v) : v; return; }
    logica(v, sz);
    if (!m) { pon_d(r, v, sz); return; }
    const uint32_t a = ea(m, r, sz);
    if (m == 4u) CY(-2);
    ws(a, v, sz);
}
static void g4(uint32_t op)
{
    const uint32_t m = op >> 3 & 7u, r = op & 7u, sz = op >> 6 & 3u;
    if ((op & 0x1C0u) == 0x1C0u) { A[op >> 9 & 7u] = ea(m, r, 1); CY(m == 6u || (m == 7u && r == 3u) ? 2 : m < 5u ? 0 : 0); return; }      /* LEA */
    if ((op & 0x1C0u) == 0x180u) { const uint32_t v = lee(m, r, 1), d = D[op >> 9 & 7u] & 0xFFFFu; CY(10); if (d & 0x8000u) { K->n = 0x80000000u; excepcion(6, K->pc); } else if ((int16_t)d > (int16_t)v) { K->n = 0; excepcion(6, K->pc); } return; }
    if (op & 0x100u) { ilegal(); return; }
    uint32_t a, v;
    switch (op >> 9 & 7u) {
    case 0:
        if (sz == 3u) { CY(m ? 8 : 6); if (m) w16(ea(m, r, 1), M68_SR()); else pon_d(r, M68_SR(), 1); return; }
        a = m ? ea(m, r, sz) : 0u; v = restax(0, m ? rs(a, sz) : D[r], sz); goto escribe;
    case 1:
        if (sz == 3u) { ilegal(); return; }
        a = m ? ea(m, r, sz) : 0u; v = 0; logica(0, sz); goto escribe;
    case 2:
        if (sz == 3u) { CY(12); pon_ccr(lee(m, r, 1)); return; }
        a = m ? ea(m, r, sz) : 0u; v = resta(0, m ? rs(a, sz) : D[r], sz, 0); goto escribe;
    case 3:
        if (sz == 3u) { CY(12); v = lee(m, r, 1); if (K->s) M68_PonSR(v); else excepcion(8, K->pc - 2u); return; }
        a = m ? ea(m, r, sz) : 0u; v = ~(m ? rs(a, sz) : D[r]); logica(v, sz);
    escribe:
        if (m) { ws(a, v, sz); CY(sz == 2u ? 12 : 8); } else { pon_d(r, v, sz); CY(sz == 2u ? 6 : 4); }
        return;
    case 4:
        if (sz == 0u) { a = m ? ea(m, r, 0) : 0u; v = sbcd(0, (m ? r8(a) : D[r]) & 255u); if (m) w8(a, v); else pon_d(r, v, 0); CY(m ? 8 : 6); return; }
        if (sz == 1u) { if (!m) { D[r] = D[r] >> 16 | D[r] << 16; logica(D[r], 2); CY(4); } else { a = ea(m, r, 1); A[7] -= 4u; w32(A[7], a); CY(8); } return; }
        if (!m) { if (sz == 2u) { pon_d(r, S8(D[r]), 1); logica(D[r], 1); } else { D[r] = S16(D[r]); logica(D[r], 2); } CY(4); return; }
        {                                                /* MOVEM a memoria */
            uint32_t l = im16();
            const uint32_t w = sz == 3u ? 4u : 2u;
            CY(4);
            if (m == 4u) { a = A[r]; for (int i = 15; i >= 0; i--, l >>= 1) if (l & 1u) { a -= w; const uint32_t q = i > 7 ? A[i - 8] : D[i]; if (w == 4u) w32(a, q); else w16(a, q); CY(2 * (int)w); } A[r] = a; CY(4); }
            else { a = ea(m, r, 1); for (int i = 0; i < 16; i++, l >>= 1) if (l & 1u) { const uint32_t q = i > 7 ? A[i - 8] : D[i]; if (w == 4u) w32(a, q); else w16(a, q); a += w; CY(2 * (int)w); } }
        }
        return;
    case 5:
        if (sz == 3u) { if (op == 0x4AFCu) { ilegal(); return; } a = m ? ea(m, r, 0) : 0u; v = m ? r8(a) : D[r]; logica(v, 0); if (m) CY(10); else { D[r] |= 0x80u; CY(4); } return; }      /* TAS: en la Mega Drive no llega a escribir en memoria */
        logica(lee(m, r, sz), sz); CY(4);
        return;
    case 6: {                                            /* MOVEM de memoria */
        uint32_t l = im16();
        const uint32_t w = sz == 3u ? 4u : 2u;
        if (sz < 2u) { ilegal(); return; }
        a = m == 3u ? A[r] : ea(m, r, 1);
        CY(8);
        for (int i = 0; i < 16; i++, l >>= 1) if (l & 1u) { const uint32_t q = w == 4u ? r32(a) : S16(r16(a)); if (i > 7) A[i - 8] = q; else D[i] = q; a += w; CY(2 * (int)w); }
        if (m == 3u) { A[r] = a; CY(4); }
        return;
    }
    default: break;
    }
    if (sz == 2u) { a = ea(m, r, 1); A[7] -= 4u; w32(A[7], K->pc); K->pc = a; CY(12); return; }      /* JSR */
    if (sz == 3u) { K->pc = ea(m, r, 1); CY(4); return; }      /* JMP */
    if (sz == 0u) { ilegal(); return; }
    switch (m) {
    case 0: case 1: excepcion(32u + (op & 15u), K->pc); return;
    case 2: A[7] -= 4u; w32(A[7], r == 7u ? A[7] : A[r]); A[r] = A[7]; A[7] += S16(im16()); CY(16); return;
    case 3: { const uint32_t t = r32(A[r]); A[7] = A[r] + 4u; A[r] = t; CY(12); return; }
    case 4: case 5: if (!K->s) { excepcion(8, K->pc - 2u); return; } if (m == 4u) K->otra = A[r]; else A[r] = K->otra; CY(4); return;
    case 6: break;
    default: ilegal(); return;
    }
    switch (r) {
    case 0: CY(132); return;
    case 1: CY(4); return;
    case 2: if (!K->s) { excepcion(8, K->pc - 2u); return; } M68_PonSR(im16()); K->para = 1; CY(4); return;
    case 3: if (!K->s) { excepcion(8, K->pc - 2u); return; } v = r16(A[7]); K->pc = r32(A[7] + 2u); A[7] += 6u; M68_PonSR(v); CY(20); return;
    case 5: K->pc = r32(A[7]); A[7] += 4u; CY(16); return;
    case 6: CY(4); if (K->v) excepcion(7, K->pc); return;
    case 7: pon_ccr(r16(A[7])); K->pc = r32(A[7] + 2u); A[7] += 6u; CY(20); return;
    default: ilegal(); return;
    }
}
static void g5(uint32_t op)
{
    const uint32_t m = op >> 3 & 7u, r = op & 7u, sz = op >> 6 & 3u, c = op >> 8 & 15u;
    if (sz == 3u) {
        if (m == 1u) {                                   /* DBcc */
            const uint32_t b = K->pc, d = S16(im16());
            if (cond(c)) { CY(12); return; }
            const uint32_t v = (D[r] - 1u) & 0xFFFFu;
            pon_d(r, v, 1);
            if (v != 0xFFFFu) { K->pc = b + d; CY(10); } else CY(14);
            return;
        }
        const uint32_t v = cond(c) ? 0xFFu : 0u;
        if (m) { w8(ea(m, r, 0), v); CY(8); } else { pon_d(r, v, 0); CY(v ? 6 : 4); }
        return;
    }
    const uint32_t q = op >> 9 & 7u, s = q ? q : 8u;
    if (m == 1u) { if (op & 0x100u) A[r] -= s; else A[r] += s; CY(8); return; }
    if (!m) { pon_d(r, op & 0x100u ? resta(D[r], s, sz, 0) : suma(D[r], s, sz), sz); CY(sz == 2u ? 8 : 4); return; }
    const uint32_t a = ea(m, r, sz), d = rs(a, sz);
    ws(a, op & 0x100u ? resta(d, s, sz, 0) : suma(d, s, sz), sz);
    CY(sz == 2u ? 12 : 8);
}
static void gx(uint32_t op, uint32_t g)                  /* 8 OR, 9 SUB, B CMP y EOR, C AND, D ADD */
{
    const uint32_t m = op >> 3 & 7u, r = op & 7u, sz = op >> 6 & 3u, k = op >> 9 & 7u;
    uint32_t v;
    if (sz == 3u) {
        if (g == 8u || g == 12u) {
            const uint32_t s = lee(m, r, 1);
            if (g == 12u) { v = op & 0x100u ? (uint32_t)((int32_t)(int16_t)s * (int16_t)D[k]) : s * (D[k] & 0xFFFFu); D[k] = v; logica(v, 2); CY(54); return; }
            if (!s) { CY(4); excepcion(5, K->pc); return; }
            if (op & 0x100u) {
                const int32_t n = (int32_t)D[k], e = (int16_t)s;
                CY(150);
                if (n == INT32_MIN && e == -1) { K->v = 1; K->c = 0; return; }
                const int32_t q = n / e;
                K->c = 0;
                if (q != (int16_t)q) { K->v = 1; return; }
                D[k] = (uint32_t)(q & 0xFFFF) | (uint32_t)(n % e) << 16; K->v = 0; nz((uint32_t)q, 1);
            } else {
                const uint32_t n = D[k], q = n / s;
                CY(130);
                K->c = 0;
                if (q > 0xFFFFu) { K->v = 1; return; }
                D[k] = q | (n % s) << 16; K->v = 0; nz(q, 1);
            }
            return;
        }
        const uint32_t l = op & 0x100u ? 2u : 1u;
        v = lee(m, r, l);
        if (l == 1u) v = S16(v);
        if (g == 9u) A[k] -= v; else if (g == 13u) A[k] += v; else resta(A[k], v, 2, 1);
        CY(g == 11u ? 6 : l == 2u && m > 1u ? 6 : 8);
        return;
    }
    if (op & 0x100u) {
        if (g == 11u) {
            if (m == 1u) { const uint32_t a = ea(3, r, sz), s = rs(a, sz), b = ea(3, k, sz); resta(rs(b, sz), s, sz, 1); CY(4); return; }      /* CMPM */
            if (!m) { v = D[r] ^ D[k]; logica(v, sz); pon_d(r, v, sz); CY(sz == 2u ? 8 : 4); return; }
        } else if (m < 2u) {
            if (g == 12u && sz) {                        /* EXG */
                uint32_t *const x = op & 0x80u ? &D[k] : m ? &A[k] : &D[k], *const y = m ? &A[r] : &D[r], t = *x;
                *x = *y; *y = t; CY(6);
                return;
            }
            if (g == 8u && sz) { ilegal(); return; }
            const uint32_t a = m ? ea(4, r, sz) : 0u, s = m ? rs(a, sz) : D[r], b = m ? ea(4, k, sz) : 0u, d = m ? rs(b, sz) : D[k];
            v = g == 9u ? restax(d, s, sz) : g == 13u ? sumax(d, s, sz) : g == 8u ? sbcd(d & 255u, s & 255u) : abcd(d & 255u, s & 255u);
            if (m) { ws(b, v, sz); CY(6); } else { pon_d(k, v, sz); CY(sz == 2u ? 8 : g == 8u || g == 12u ? 6 : 4); }
            return;
        }
        const uint32_t a = ea(m, r, sz), d = rs(a, sz), s = D[k];
        switch (g) { case 8: v = d | s; logica(v, sz); break; case 9: v = resta(d, s, sz, 0); break; case 11: v = d ^ s; logica(v, sz); break; case 12: v = d & s; logica(v, sz); break; default: v = suma(d, s, sz); break; }
        ws(a, v, sz);
        CY(sz == 2u ? 12 : 8);
        return;
    }
    const uint32_t s = lee(m, r, sz);
    CY(sz == 2u ? m < 2u || (m == 7u && r == 4u) ? 8 : 6 : 4);
    switch (g) {
    case 8: v = D[k] | s; logica(v, sz); break;
    case 9: v = resta(D[k], s, sz, 0); break;
    case 11: resta(D[k], s, sz, 1); return;
    case 12: v = D[k] & s; logica(v, sz); break;
    default: v = suma(D[k], s, sz); break;
    }
    pon_d(k, v, sz);
}
/* Muchos juegos esperan dando vueltas a dos o tres instrucciones hasta que llega la interrupcion. Si una vuelta no ha escrito nada
 * y deja todo como estaba, las que faltan hasta el final de esta tanda seran iguales: se descuentan de golpe, y el resultado es el mismo. */
static uint32_t oc_pc, oc_n, oc_r[21];
static int32_t oc_c;
static void vueltas(void)
{
    if (oc_pc != K->pc) { oc_pc = K->pc; oc_n = 0; return; }
#ifdef NEO                                               /* sus esperas llevan una cuenta en memoria: vale con que en tres vueltas no cambien los registros */
    if (oc_n && (!k_sucio || oc_n > 2u) && K->cic > 0) {
#else
    if (oc_n && !k_sucio && K->cic > 0) {
#endif
        const uint32_t *const r = (const uint32_t *)(const void *)K;
        uint32_t i = 0;
        while (i < 21u && (oc_r[i] == r[i] || i == 16u || i == 17u)) i++;
        if (i == 21u && K->n == oc_r[16] && K->x == oc_r[17]) { const int32_t l = oc_c - K->cic; if (l > 0) K->cic -= (K->cic - 1) / l * l; return; }
    }
    if (oc_n++ & 7u) return;                             /* no es una espera: se vuelve a mirar mas adelante */
    memcpy(oc_r, K, sizeof oc_r); oc_r[16] = K->n; oc_r[17] = K->x;
    oc_c = K->cic; k_sucio = 0;
}
void M68_Corre(int32_t n)
{
    oc_pc = 1;
    K->cic += n;
    while (K->cic > 0) {
        if (K->irq > K->im || K->irq == 7u) {
            const uint32_t l = K->irq;
            K->para = 0;
            k_atiende(l);
            excepcion(24u + l, K->pc);
            K->im = (uint8_t)l;
            CY(10);
        }
        if (K->para) { K->cic = 0; return; }
        const uint32_t op = im16();
        switch (op >> 12) {
        case 0: g0(op); break;
        case 1: mueve(op, 0); break;
        case 2: mueve(op, 2); break;
        case 3: mueve(op, 1); break;
        case 4: g4(op); break;
        case 5: g5(op); break;
        case 6: {
            const uint32_t b = K->pc, c = op >> 8 & 15u;
            uint32_t d = S8(op);
            if (!(op & 255u)) d = S16(im16());
            if (c == 1u) { A[7] -= 4u; w32(A[7], K->pc); K->pc = b + d; CY(18); }
            else if (!c || cond(c)) { K->pc = b + d; CY(10); if (b - K->pc <= 64u) vueltas(); }
            else CY(op & 255u ? 8 : 12);
            break;
        }
        case 7: { const uint32_t v = S8(op); if (op & 0x100u) { ilegal(); break; } D[op >> 9 & 7u] = v; logica(v, 2); CY(4); break; }
        case 14: {
            const uint32_t r = op & 7u, sz = op >> 6 & 3u, k = op >> 9 & 7u;
            if (sz == 3u) { if (op & 0x800u) { ilegal(); break; } const uint32_t a = ea(op >> 3 & 7u, r, 1); w16(a, desplaza((op >> 9 & 3u) << 1 | (op >> 8 & 1u), r16(a), 1, 1)); CY(8); break; }
            const uint32_t q = op & 0x20u ? D[k] & 63u : k ? k : 8u;
            pon_d(r, desplaza((op >> 3 & 3u) << 1 | (op >> 8 & 1u), D[r], q, sz), sz);
            CY((sz == 2u ? 8 : 6) + 2 * (int32_t)q);
            break;
        }
        case 10: excepcion(10, K->pc - 2u); break;
        case 15: excepcion(11, K->pc - 2u); break;
        default: gx(op, op >> 12); break;
        }
    }
}
void M68_Reinicia(void)
{
    memset(K, 0, sizeof *K);
    K->s = 1; K->im = 7; K->z = 1;
    A[7] = r32(0); K->pc = r32(4);
}
