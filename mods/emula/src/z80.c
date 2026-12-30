/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: EMULA, el Z80, con las instrucciones que no salen en el manual. Escrito de cero. */
#pragma GCC optimize("O2")
#include "z80.h"
Z80 *Z;
uint8_t *z_lee[64];
uint32_t z_sucio;
uint8_t (*z80_lee)(uint32_t);
void (*z80_escribe)(uint32_t, uint8_t);
uint8_t (*z80_entra)(uint32_t);
void (*z80_sale)(uint32_t, uint8_t);
#define SF 0x80u
#define ZF 0x40u
#define YF 0x20u
#define HF 0x10u
#define XF 0x08u
#define PF 0x04u
#define NF 0x02u
#define CF 0x01u
static inline uint32_t rd(uint32_t a) { a &= 0xFFFFu; const uint8_t *const p = z_lee[a >> 10]; return p ? p[a & 1023u] : z80_lee(a); }
#ifdef NEO                                               /* mods/neogeo: quien atiende dice si algo ha cambiado de verdad; entre dos llamadas nada mas puede cambiar */
#define SUCIO 0
#define LEJOS 600u
#else
#define SUCIO (z_sucio = 1)
#define LEJOS 48u
#endif
static inline void wr(uint32_t a, uint32_t v) { (void)SUCIO; z80_escribe(a & 0xFFFFu, (uint8_t)v); }
static inline uint32_t im(void) { return rd(Z->pc++); }
static inline uint32_t im2(void) { const uint32_t v = im(); return v | im() << 8; }
static uint32_t rd2(uint32_t a) { return rd(a) | rd(a + 1u) << 8; }
static void wr2(uint32_t a, uint32_t v) { wr(a, v & 255u); wr(a + 1u, v >> 8 & 255u); }
static void mete(uint32_t v) { Z->sp = (uint16_t)(Z->sp - 2u); wr2(Z->sp, v); }
static uint32_t saca(void) { const uint32_t v = rd2(Z->sp); Z->sp = (uint16_t)(Z->sp + 2u); return v; }
static uint32_t par(uint32_t v) { v ^= v >> 4; return 0x9669u >> (v & 15u) & 1u ? PF : 0u; }      /* par: 1 */
static uint32_t szxy(uint32_t v) { return (v & (SF | YF | XF)) | (v ? 0u : ZF); }
#define BC ((uint32_t)Z->b << 8 | Z->c)
#define DE ((uint32_t)Z->d << 8 | Z->e)
#define HL ((uint32_t)Z->h << 8 | Z->l)
#define PON(x, y, v) do { const uint32_t v_ = (v); Z->x = (uint8_t)(v_ >> 8); Z->y = (uint8_t)v_; } while (0)
/* esperas dando vueltas: ver vueltas() en m68k.c */
static uint32_t oc_pc, oc_n;
static int32_t oc_c;
static Z80 oc_z;
static void vueltas(uint32_t desde)
{
    if (desde - Z->pc > LEJOS) return;
    if (oc_pc != Z->pc) { oc_pc = Z->pc; oc_n = 0; return; }
    if (oc_n && !z_sucio && Z->cic > 0) {
        const uint8_t r = Z->r; const int32_t c = Z->cic, l = oc_c - c;
        Z->r = oc_z.r; Z->cic = oc_z.cic;
        const uint8_t *const a = (const uint8_t *)Z, *const b = (const uint8_t *)&oc_z;
        uint32_t i = 0;
        while (i < sizeof *Z && a[i] == b[i]) i++;
        const int32_t k = i == sizeof *Z && l > 0 ? (c - 1) / l : 0;
        Z->cic = c - k * l; Z->r = (uint8_t)((r & 0x80u) | ((r + (uint32_t)k * (uint32_t)(r - oc_z.r)) & 0x7Fu));
        if (i == sizeof *Z) return;
    }
    if (oc_n++ & 7u) return;
    oc_z = *Z; oc_c = Z->cic; z_sucio = 0;
}
static uint32_t ix;                                      /* 0 HL, 1 IX, 2 IY */
static uint32_t hl(void) { return ix == 0u ? HL : ix == 1u ? Z->ix : Z->iy; }
static void phl(uint32_t v) { if (ix == 0u) PON(h, l, v); else if (ix == 1u) Z->ix = (uint16_t)v; else Z->iy = (uint16_t)v; }
static uint32_t dir(void) { if (!ix) return HL; const int32_t d = (int8_t)im(); Z->cic -= 8; return Z->wz = (uint16_t)(hl() + (uint32_t)d); }
static uint32_t r8(uint32_t i)
{
    switch (i) { case 0: return Z->b; case 1: return Z->c; case 2: return Z->d; case 3: return Z->e; case 4: return ix ? hl() >> 8 : Z->h; case 5: return ix ? hl() & 255u : Z->l; default: return Z->a; }
}
static void w8(uint32_t i, uint32_t v)
{
    v &= 255u;
    switch (i) {
    case 0: Z->b = (uint8_t)v; break; case 1: Z->c = (uint8_t)v; break; case 2: Z->d = (uint8_t)v; break; case 3: Z->e = (uint8_t)v; break;
    case 4: if (ix) phl((hl() & 255u) | v << 8); else Z->h = (uint8_t)v; break; case 5: if (ix) phl((hl() & 0xFF00u) | v); else Z->l = (uint8_t)v; break;
    default: Z->a = (uint8_t)v; break;
    }
}
static void alu(uint32_t op, uint32_t v)
{
    const uint32_t a = Z->a, c = Z->f & CF;
    uint32_t r;
    switch (op) {
    case 0: r = a + v; goto suma;
    case 1: r = a + v + c;
    suma: Z->f = (uint8_t)(szxy(r & 255u) | ((a ^ v ^ r) & HF) | ((~(a ^ v) & (a ^ r)) >> 5 & PF) | (r >> 8 & CF)); break;
    case 2: r = a - v; goto resta;
    case 3: r = a - v - c;
    resta: Z->f = (uint8_t)(szxy(r & 255u) | ((a ^ v ^ r) & HF) | (((a ^ v) & (a ^ r)) >> 5 & PF) | NF | (r >> 8 & CF)); break;
    case 4: r = a & v; Z->f = (uint8_t)(szxy(r) | HF | par(r)); break;
    case 5: r = a ^ v; Z->f = (uint8_t)(szxy(r) | par(r)); break;
    case 6: r = a | v; Z->f = (uint8_t)(szxy(r) | par(r)); break;
    default: r = a - v; Z->f = (uint8_t)((szxy(r & 255u) & ~(YF | XF)) | (v & (YF | XF)) | ((a ^ v ^ r) & HF) | (((a ^ v) & (a ^ r)) >> 5 & PF) | NF | (r >> 8 & CF)); return;
    }
    Z->a = (uint8_t)r;
}
static uint32_t inc8(uint32_t v) { const uint32_t r = (v + 1u) & 255u; Z->f = (uint8_t)((Z->f & CF) | szxy(r) | (r & 15u ? 0u : HF) | (r == 0x80u ? PF : 0u)); return r; }
static uint32_t dec8(uint32_t v) { const uint32_t r = (v - 1u) & 255u; Z->f = (uint8_t)((Z->f & CF) | szxy(r) | ((r & 15u) == 15u ? HF : 0u) | (r == 0x7Fu ? PF : 0u) | NF); return r; }
static uint32_t rota(uint32_t op, uint32_t v)
{
    uint32_t c, r;
    switch (op) {
    case 0: c = v >> 7; r = v << 1 | c; break;
    case 1: c = v & 1u; r = v >> 1 | c << 7; break;
    case 2: c = v >> 7; r = v << 1 | (Z->f & CF); break;
    case 3: c = v & 1u; r = v >> 1 | (Z->f & CF) << 7; break;
    case 4: c = v >> 7; r = v << 1; break;
    case 5: c = v & 1u; r = v >> 1 | (v & 128u); break;
    case 6: c = v >> 7; r = v << 1 | 1u; break;
    default: c = v & 1u; r = v >> 1; break;
    }
    r &= 255u;
    Z->f = (uint8_t)(szxy(r) | par(r) | c);
    return r;
}
static int cond(uint32_t y) { static const uint8_t M[4] = { ZF, CF, PF, SF }; return ((Z->f & M[y >> 1]) != 0) == (int)(y & 1u); }
static void cb(void)
{
    uint32_t a = 0, v, op;
    if (ix) { const int32_t d = (int8_t)im(); a = Z->wz = (uint16_t)(hl() + (uint32_t)d); op = im(); v = rd(a); Z->cic -= 19; }
    else { op = im(); Z->r++; Z->cic -= 8; if ((op & 7u) == 6u) { a = HL; v = rd(a); Z->cic -= (op >> 6) == 1u ? 4 : 7; } else v = r8(op & 7u); }
    const uint32_t y = op >> 3 & 7u, z = op & 7u;
    const int mem = ix || z == 6u;
    if (op >> 6 == 1u) {
        const uint32_t t = v & 1u << y, o = mem ? (uint32_t)Z->wz >> 8 : v;
        Z->f = (uint8_t)((Z->f & CF) | HF | (t & SF) | (t ? 0u : ZF | PF) | (o & (YF | XF)));
        if (ix) Z->cic += 3;
        Z->cic -= 0;
        return;
    }
    if (op < 64u) v = rota(y, v); else if (op < 192u) v &= ~(1u << y); else v |= 1u << y;
    if (mem) { wr(a, v); if (ix && z != 6u) { const uint32_t x = ix; ix = 0; w8(z, v); ix = x; } } else w8(z, v);
}
static void bloque(uint32_t y, uint32_t z)               /* LDI, CPI, INI, OUTI y las que repiten */
{
    const uint32_t d = y & 1u ? 0xFFFFu : 1u;
    int otra = 0;
    Z->cic -= 8;
    switch (z) {
    case 0: {
        const uint32_t v = rd(HL), n = (v + Z->a) & 255u;
        wr(DE, v); PON(h, l, HL + d); PON(d, e, DE + d); PON(b, c, BC - 1u);
        Z->f = (uint8_t)((Z->f & (SF | ZF | CF)) | (BC ? PF : 0u) | (n & XF) | (n << 4 & YF));
        otra = BC != 0;
        break;
    }
    case 1: {
        const uint32_t v = rd(HL), r = (Z->a - v) & 255u, hh = (Z->a ^ v ^ r) & HF, n = r - (hh ? 1u : 0u);
        PON(h, l, HL + d); PON(b, c, BC - 1u);
        Z->f = (uint8_t)((Z->f & CF) | (r & SF) | (r ? 0u : ZF) | hh | (BC ? PF : 0u) | NF | (n & XF) | (n << 4 & YF));
        otra = BC != 0 && r;
        break;
    }
    case 2: {
        const uint32_t v = ((void)SUCIO, z80_entra)(BC);
        wr(HL, v); PON(h, l, HL + d); Z->b--; Z->cic -= 0;
        const uint32_t k = v + ((Z->c + d) & 255u);
        Z->f = (uint8_t)(szxy(Z->b) | (v & 0x80u ? NF : 0u) | (k > 255u ? HF | CF : 0u) | par((k & 7u) ^ Z->b));
        otra = Z->b != 0;
        break;
    }
    default: {
        const uint32_t v = rd(HL);
        Z->b--; (void)SUCIO; z80_sale(BC, (uint8_t)v); PON(h, l, HL + d);
        const uint32_t k = v + Z->l;
        Z->f = (uint8_t)(szxy(Z->b) | (v & 0x80u ? NF : 0u) | (k > 255u ? HF | CF : 0u) | par((k & 7u) ^ Z->b));
        otra = Z->b != 0;
        break;
    }
    }
    if (y >= 6u && otra) { Z->pc = (uint16_t)(Z->pc - 2u); Z->wz = (uint16_t)(Z->pc + 1u); Z->cic -= 5; }
}
static void ed(void)
{
    const uint32_t op = im(), y = op >> 3 & 7u, z = op & 7u;
    Z->r++; Z->cic -= 8;
    if (op >= 0xA0u && op < 0xC0u && z < 4u && y > 3u) { bloque(y, z); return; }
    if (op < 0x40u || op >= 0x80u) return;
    switch (z) {
    case 0: { const uint32_t v = ((void)SUCIO, z80_entra)(BC); if (y != 6u) w8(y, v); Z->f = (uint8_t)((Z->f & CF) | szxy(v) | par(v)); Z->cic -= 4; return; }
    case 1: (void)SUCIO; z80_sale(BC, (uint8_t)(y == 6u ? 0u : r8(y))); Z->cic -= 4; return;
    case 2: {
        const uint32_t v = y >> 1 == 0u ? BC : y >> 1 == 1u ? DE : y >> 1 == 2u ? HL : Z->sp, h = HL, c = Z->f & CF;
        const uint32_t r = y & 1u ? h + v + c : h - v - c;
        const uint32_t o = y & 1u ? ~(h ^ v) & (h ^ r) : (h ^ v) & (h ^ r);
        Z->wz = (uint16_t)(h + 1u);
        Z->f = (uint8_t)((r >> 8 & (SF | YF | XF)) | (r & 0xFFFFu ? 0u : ZF) | ((h ^ v ^ r) >> 8 & HF) | (o >> 13 & PF) | (y & 1u ? 0u : NF) | (r >> 16 & CF));
        PON(h, l, r); Z->cic -= 7;
        return;
    }
    case 3: {
        const uint32_t a = im2(), p = y >> 1;
        Z->wz = (uint16_t)(a + 1u); Z->cic -= 12;
        if (!(y & 1u)) wr2(a, p == 0u ? BC : p == 1u ? DE : p == 2u ? HL : Z->sp);
        else { const uint32_t v = rd2(a); if (p == 0u) PON(b, c, v); else if (p == 1u) PON(d, e, v); else if (p == 2u) PON(h, l, v); else Z->sp = (uint16_t)v; }
        return;
    }
    case 4: { const uint32_t v = Z->a; Z->a = 0; alu(2, v); return; }
    case 5: Z->pc = (uint16_t)saca(); Z->wz = Z->pc; Z->iff1 = Z->iff2; Z->cic -= 6; return;
    case 6: { static const uint8_t M[4] = { 0, 0, 1, 2 }; Z->im = M[y & 3u]; return; }
    default:
        switch (y) {
        case 0: Z->i = Z->a; Z->cic -= 1; return;
        case 1: (void)SUCIO; Z->r = Z->a; Z->cic -= 1; return;
        case 2: case 3: (void)SUCIO; Z->a = y == 2u ? Z->i : Z->r; Z->f = (uint8_t)((Z->f & CF) | szxy(Z->a) | (Z->iff2 ? PF : 0u)); Z->cic -= 1; return;
        case 4: { const uint32_t v = rd(HL); wr(HL, v >> 4 | (uint32_t)(Z->a & 15u) << 4); Z->a = (uint8_t)((Z->a & 0xF0u) | (v & 15u)); Z->f = (uint8_t)((Z->f & CF) | szxy(Z->a) | par(Z->a)); Z->cic -= 10; return; }
        case 5: { const uint32_t v = rd(HL); wr(HL, (v << 4 & 0xF0u) | (Z->a & 15u)); Z->a = (uint8_t)((Z->a & 0xF0u) | v >> 4); Z->f = (uint8_t)((Z->f & CF) | szxy(Z->a) | par(Z->a)); Z->cic -= 10; return; }
        default: return;
        }
    }
}
static void una(void)
{
    uint32_t op = im();
    Z->r = (uint8_t)((Z->r & 0x80u) | ((Z->r + 1u) & 0x7Fu));
    ix = 0;
    while (op == 0xDDu || op == 0xFDu) { ix = op == 0xDDu ? 1u : 2u; op = im(); Z->cic -= 4; }
    const uint32_t y = op >> 3 & 7u, z = op & 7u;
    Z->cic -= 4;
    switch (op >> 6) {
    case 1:
        if (op == 0x76u) { Z->halt = 1; return; }
        if (z == 6u) { const uint32_t a = dir(); const uint32_t x = ix; ix = 0; w8(y, rd(a)); ix = x; Z->cic -= 3; return; }
        if (y == 6u) { const uint32_t a = dir(); ix = 0; wr(a, r8(z)); Z->cic -= 3; return; }
        w8(y, r8(z));
        return;
    case 2: if (z == 6u) { alu(y, rd(dir())); Z->cic -= 3; } else alu(y, r8(z)); return;
    case 0:
        switch (z) {
        case 0:
            if (y == 0u) return;
            if (y == 1u) { uint32_t t = (uint32_t)Z->a << 8 | Z->f; Z->a = (uint8_t)(Z->af2 >> 8); Z->f = (uint8_t)Z->af2; Z->af2 = (uint16_t)t; return; }
            { const int32_t d = (int8_t)im(); Z->cic -= y == 2u ? 4 : 3; if (y == 2u) Z->b--; if (y == 2u ? Z->b != 0 : y == 3u || cond(y & 3u)) { const uint32_t h = Z->pc; Z->pc = Z->wz = (uint16_t)(Z->pc + (uint32_t)d); Z->cic -= 5; if (d < 0) vueltas(h); } }
            return;
        case 1: {
            const uint32_t p = y >> 1;
            if (!(y & 1u)) { const uint32_t v = im2(); Z->cic -= 6; if (p == 0u) PON(b, c, v); else if (p == 1u) PON(d, e, v); else if (p == 2u) phl(v); else Z->sp = (uint16_t)v; return; }
            const uint32_t h = hl(), v = p == 0u ? BC : p == 1u ? DE : p == 2u ? h : Z->sp, r = h + v;
            Z->wz = (uint16_t)(h + 1u);
            Z->f = (uint8_t)((Z->f & (SF | ZF | PF)) | (r >> 8 & (YF | XF)) | ((h ^ v ^ r) >> 8 & HF) | (r >> 16 & CF));
            phl(r & 0xFFFFu); Z->cic -= 7;
            return;
        }
        case 2:
            if (y < 4u) { const uint32_t a = y & 2u ? DE : BC; Z->cic -= 3; if (y & 1u) { Z->a = (uint8_t)rd(a); Z->wz = (uint16_t)(a + 1u); } else { wr(a, Z->a); Z->wz = (uint16_t)(((a + 1u) & 255u) | (uint32_t)Z->a << 8); } return; }
            { const uint32_t a = im2(); Z->cic -= y < 6u ? 12 : 9; Z->wz = (uint16_t)(a + 1u); if (y == 4u) wr2(a, hl()); else if (y == 5u) phl(rd2(a)); else if (y == 6u) { wr(a, Z->a); Z->wz = (uint16_t)(((a + 1u) & 255u) | (uint32_t)Z->a << 8); } else Z->a = (uint8_t)rd(a); }
            return;
        case 3: { const uint32_t d = y & 1u ? 0xFFFFu : 1u, p = y >> 1; Z->cic -= 2; if (p == 0u) PON(b, c, BC + d); else if (p == 1u) PON(d, e, DE + d); else if (p == 2u) phl((hl() + d) & 0xFFFFu); else Z->sp = (uint16_t)(Z->sp + d); return; }
        case 4: case 5: if (y == 6u) { const uint32_t a = dir(), v = rd(a); wr(a, z == 4u ? inc8(v) : dec8(v)); Z->cic -= 7; } else w8(y, z == 4u ? inc8(r8(y)) : dec8(r8(y))); return;
        case 6: if (y == 6u) { const uint32_t a = dir(); if (ix) Z->cic += 3; wr(a, im()); Z->cic -= 6; } else { w8(y, im()); Z->cic -= 3; } return;
        default: {
            const uint32_t a = Z->a;
            switch (y) {
            case 0: Z->a = (uint8_t)(a << 1 | a >> 7); Z->f = (uint8_t)((Z->f & (SF | ZF | PF)) | (Z->a & (YF | XF)) | a >> 7); return;
            case 1: Z->a = (uint8_t)(a >> 1 | a << 7); Z->f = (uint8_t)((Z->f & (SF | ZF | PF)) | (Z->a & (YF | XF)) | (a & 1u)); return;
            case 2: Z->a = (uint8_t)(a << 1 | (Z->f & CF)); Z->f = (uint8_t)((Z->f & (SF | ZF | PF)) | (Z->a & (YF | XF)) | a >> 7); return;
            case 3: Z->a = (uint8_t)(a >> 1 | (Z->f & CF) << 7); Z->f = (uint8_t)((Z->f & (SF | ZF | PF)) | (Z->a & (YF | XF)) | (a & 1u)); return;
            case 4: {
                uint32_t k = 0, c = Z->f & CF;
                if ((Z->f & HF) || (a & 15u) > 9u) k = 6;
                if (c || a > 0x99u) { k |= 0x60u; c = CF; }
                const uint32_t r = (Z->f & NF ? a - k : a + k) & 255u;
                Z->f = (uint8_t)(szxy(r) | par(r) | ((a ^ r) & HF) | (Z->f & NF) | c);
                Z->a = (uint8_t)r;
                return;
            }
            case 5: Z->a = (uint8_t)~a; Z->f = (uint8_t)((Z->f & (SF | ZF | PF | CF)) | HF | NF | (Z->a & (YF | XF))); return;
            case 6: Z->f = (uint8_t)((Z->f & (SF | ZF | PF)) | CF | (a & (YF | XF))); return;
            default: Z->f = (uint8_t)((Z->f & (SF | ZF | PF)) | (Z->f & CF ? HF : CF) | (a & (YF | XF))); return;
            }
        }
        }
    default: break;
    }
    switch (z) {
    case 0: Z->cic -= 1; if (cond(y)) { Z->pc = Z->wz = (uint16_t)saca(); Z->cic -= 6; } return;
    case 1:
        if (!(y & 1u)) { const uint32_t v = saca(); Z->cic -= 6; if (y == 0u) PON(b, c, v); else if (y == 2u) PON(d, e, v); else if (y == 4u) phl(v); else { Z->a = (uint8_t)(v >> 8); Z->f = (uint8_t)v; } return; }
        if (y == 1u) { Z->pc = Z->wz = (uint16_t)saca(); Z->cic -= 6; }
        else if (y == 3u) { uint32_t t = BC; PON(b, c, Z->bc2); Z->bc2 = (uint16_t)t; t = DE; PON(d, e, Z->de2); Z->de2 = (uint16_t)t; t = HL; PON(h, l, Z->hl2); Z->hl2 = (uint16_t)t; }
        else if (y == 5u) Z->pc = (uint16_t)hl(); else { Z->sp = (uint16_t)hl(); Z->cic -= 2; }
        return;
    case 2: { const uint32_t a = im2(); Z->wz = (uint16_t)a; Z->cic -= 6; if (cond(y)) { const uint32_t h = Z->pc; Z->pc = (uint16_t)a; vueltas(h); } return; }
    case 3:
        switch (y) {
        case 0: { const uint32_t a = im2(), h = Z->pc; Z->pc = Z->wz = (uint16_t)a; Z->cic -= 6; vueltas(h); return; }
        case 1: Z->cic += 4; cb(); return;
        case 2: { const uint32_t p = im(); (void)SUCIO; z80_sale(p | (uint32_t)Z->a << 8, Z->a); Z->cic -= 7; return; }
        case 3: { const uint32_t p = im() | (uint32_t)Z->a << 8; Z->a = ((void)SUCIO, z80_entra)(p); Z->wz = (uint16_t)(p + 1u); Z->cic -= 7; return; }
        case 4: { const uint32_t v = rd2(Z->sp); wr2(Z->sp, hl()); phl(v); Z->wz = (uint16_t)v; Z->cic -= 15; return; }
        case 5: { const uint32_t t = DE; PON(d, e, HL); PON(h, l, t); return; }
        case 6: Z->iff1 = Z->iff2 = 0; return;
        default: Z->iff1 = Z->iff2 = 1; Z->ei = 1; return;
        }
    case 4: { const uint32_t a = im2(); Z->wz = (uint16_t)a; Z->cic -= 6; if (cond(y)) { mete(Z->pc); Z->pc = (uint16_t)a; Z->cic -= 7; } return; }
    case 5:
        if (!(y & 1u)) { mete(y == 0u ? BC : y == 2u ? DE : y == 4u ? hl() : (uint32_t)Z->a << 8 | Z->f); Z->cic -= 7; return; }
        if (y == 1u) { const uint32_t a = im2(); mete(Z->pc); Z->pc = Z->wz = (uint16_t)a; Z->cic -= 13; return; }
        if (y == 5u) { Z->cic += 4; ix = 0; ed(); }
        return;
    case 6: alu(y, im()); Z->cic -= 3; return;
    default: mete(Z->pc); Z->pc = Z->wz = (uint16_t)(y * 8u); Z->cic -= 7; return;
    }
}
void Z80_Corre(int32_t n)
{
    oc_pc = 0x10000u;
    Z->cic += n;
    while (Z->cic > 0) {
        if (Z->nmi) { Z->nmi = 0; Z->halt = 0; Z->iff1 = 0; mete(Z->pc); Z->pc = 0x66; Z->cic -= 11; Z->r++; continue; }
        if (Z->irq && Z->iff1 && !Z->ei) {
            Z->halt = 0; Z->iff1 = Z->iff2 = 0; Z->r++;
            mete(Z->pc);
            if (Z->im == 2u) { Z->pc = (uint16_t)rd2((uint32_t)Z->i << 8 | 0xFFu); Z->cic -= 19; } else { Z->pc = 0x38; Z->cic -= 13; }
            continue;
        }
        Z->ei = 0;
        if (Z->halt) { Z->cic = 0; return; }
        una();
    }
}
void Z80_Reinicia(void) { Z80 z = { .sp = 0xDFF0, .af2 = 0xFFFF, .a = 0xFF, .f = 0xFF }; *Z = z; }
