/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - ver ym.h. Escrito de cero a partir del manual del YM2608 y de lo que se sabe del chip.
 * El de verdad saca 53267 muestras por segundo. Aqui se calculan 16000 y se juntan de dos en dos. */
#pragma GCC optimize("O2")
#include <string.h>
#include "ym.h"
#include "ym_tab.h"
#ifdef NEO                                               /* el YM2610: 8 MHz, 55556 muestras por segundo y solo cuatro voces, 1, 2, 4 y 5 */
#define ESC 14222u
#define EAC 1185u
#define LAC 889u
#define NO_HAY(c) (!((c) % 3u))
#else
#define ESC 13637u                                       /* 53267 / 16000 x 4096: de la fase de 20 bits a la de 32 */
#define EAC 1136u                                        /* 53267 / 3 pasos por segundo, entre 16000, x 1024 */
#define LAC 852u
#define NO_HAY(c) 0
#endif
enum { ATA, DEC, SOS, SUE };
static const uint8_t DT[3][32] = {
    { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 8, 8 },
    { 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14, 16, 16, 16, 16 },
    { 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 20, 22, 22, 22, 22 } };
static uint32_t clave(uint32_t fn, uint32_t blo)
{
    const uint32_t f = fn >> 7, a = f >> 3 & 1u, b = f & 7u;
    return blo << 2 | a << 1 | (a ? b != 0u : b == 7u);
}
static uint8_t ritmo(uint32_t r, uint32_t ks, uint32_t kc) { if (!r) return 0; r = 2u * r + (kc >> (3u - ks)); return (uint8_t)(r > 63u ? 63u : r); }
static void rehaz(Ym *y, uint32_t c)                     /* pasos y ritmos de sus cuatro operadores */
{
    YmCh *const h = &y->c[c];
    for (uint32_t i = 0; i < 4u; i++) {
        YmOp *const o = &h->o[i];
        uint32_t fn = h->fn, blo = h->blo;
        if (c == 2u && (y->modo & 0xC0u) && i < 3u) { static const uint8_t Q[3] = { 1, 2, 0 }; fn = y->f3[Q[i]]; blo = y->b3[Q[i]]; }      /* AD op1, AE op2, AC op3... */
        const uint32_t kc = clave(fn, blo);
        int32_t p = (int32_t)(fn << blo >> 1);
        if (o->dt & 3u) { const int32_t d = DT[(o->dt & 3u) - 1u][kc]; p += o->dt & 4u ? -d : d; }
        p &= 0x1FFFF;
        p = o->mul ? p * o->mul : p >> 1;
        o->paso = (uint32_t)p * ESC;
        o->rar = ritmo(o->ar, o->ks, kc); o->rd1 = ritmo(o->d1, o->ks, kc); o->rd2 = ritmo(o->d2, o->ks, kc); o->rrr = ritmo(2u * o->rr + 1u, o->ks, kc);
    }
}
static void aprieta(YmOp *o) { if (o->on) return; o->on = 1; o->fase = 0; o->est = ATA; if (o->rar >= 62u) { o->att = 0; o->est = DEC; } }
static void suelta(YmOp *o) { if (!o->on) return; o->on = 0; o->est = SUE; }
static void reg(Ym *y, uint32_t b, uint32_t r, uint8_t v)
{
    if (r < 0x30u) {
        if (b) return;
        switch (r) {
        case 0x22: y->lfo_on = v >> 3 & 1u; y->lfo_v = v & 7u; if (!y->lfo_on) y->lfo = 0; return;
        case 0x24: y->na = (uint16_t)((y->na & 3u) | (uint32_t)v << 2); return;
        case 0x25: y->na = (uint16_t)((y->na & 0x3FCu) | (v & 3u)); return;
        case 0x26: y->nb = v; return;
        case 0x27:
            if ((v & 1u) && !(y->modo & 1u)) y->ta = (int32_t)(1024u - y->na) * 256;
            if ((v & 2u) && !(y->modo & 2u)) y->tb = (int32_t)(256u - y->nb) * 4096;
            if (v & 0x10u) y->est &= 2u;
            if (v & 0x20u) y->est &= 1u;
            { const uint8_t a = y->modo; y->modo = v; if ((a ^ v) & 0xC0u) rehaz(y, 2); }
            return;
        case 0x28: {
            uint32_t c = v & 7u;
            if ((c & 3u) == 3u) return;
            if (c > 3u) c--;
            for (uint32_t i = 0; i < 4u; i++) if (v >> (4u + i) & 1u) aprieta(&y->c[c].o[i]); else suelta(&y->c[c].o[i]);
            return;
        }
        case 0x2A: y->dac = (int16_t)(((int32_t)v - 128) * 64); return;
        case 0x2B: y->dac_on = v >> 7; return;
        default: return;
        }
    }
    uint32_t c = r & 3u;
    if (c == 3u) return;
    const uint32_t k = c;
    c += b * 3u;
    YmCh *const h = &y->c[c];
    if (r < 0xA0u) {
        static const uint8_t O[4] = { 0, 2, 1, 3 };
        YmOp *const o = &h->o[O[r >> 2 & 3u]];
        switch (r >> 4) {
        case 3: o->mul = v & 15u; o->dt = v >> 4 & 7u; break;
        case 4: o->tl = (uint16_t)((v & 127u) << 3); return;
        case 5: o->ar = v & 31u; o->ks = v >> 6; break;
        case 6: o->d1 = v & 31u; o->am = v >> 7; break;
        case 7: o->d2 = v & 31u; break;
        case 8: o->rr = v & 15u; o->sl = (uint16_t)((v >> 4) == 15 ? 0x3E0 : (v >> 4) * 32); break;
        default: return;
        }
        rehaz(y, c);
        return;
    }
    switch (r & 0xFCu) {
    case 0xA0: h->fn = (uint16_t)((uint32_t)(h->alto & 7u) << 8 | v); h->blo = h->alto >> 3 & 7u; rehaz(y, c); return;
    case 0xA4: h->alto = v; return;
    case 0xA8: if (!b) { y->f3[k] = (uint16_t)((uint32_t)(y->a3 & 7u) << 8 | v); y->b3[k] = y->a3 >> 3 & 7u; rehaz(y, 2); } return;
    case 0xAC: if (!b) y->a3 = v; return;
    case 0xB0: h->alg = v & 7u; h->fbk = v >> 3 & 7u; return;
    case 0xB4: h->pan = v >> 6; h->ams = v >> 4 & 3u; h->pms = v & 7u; return;
    default: return;
    }
}
void Ym_Escribe(Ym *y, uint32_t p, uint8_t v) { if (p & 1u) reg(y, y->dir[1], y->dir[0], v); else { y->dir[0] = v; y->dir[1] = p >> 1 & 1u; } }
void Ym_Reinicia(Ym *y)
{
    memset(y, 0, sizeof *y);
    for (uint32_t c = 0; c < 6u; c++) { y->c[c].pan = 3; for (uint32_t i = 0; i < 4u; i++) { YmOp *const o = &y->c[c].o[i]; o->att = 1023; o->tl = 1016; o->est = SUE; } rehaz(y, c); }
}
void Ym_Linea(Ym *y, int32_t n)
{
    if (y->modo & 1u) {
        y->ta -= n;
        while (y->ta <= 0) {
            y->ta += (int32_t)(1024u - y->na) * 256;
            if (y->modo & 4u) y->est |= 1u;
            if ((y->modo & 0xC0u) == 0x80u) for (uint32_t i = 0; i < 4u; i++) { YmOp *const o = &y->c[2].o[i]; if (!o->on) { aprieta(o); suelta(o); } }
        }
    }
    if (y->modo & 2u) { y->tb -= n; while (y->tb <= 0) { y->tb += (int32_t)(256u - y->nb) * 4096; if (y->modo & 8u) y->est |= 2u; } }
    y->dacs += y->dac; y->dacn++;
}
static uint32_t sube(uint32_t r, uint32_t cnt)           /* cuanto se mueve la envolvente en este paso */
{
    static const uint8_t T[4] = { 0xAA, 0xBA, 0xEE, 0xFE };
    if (r < 2u) return 0;
    if (r < 48u) { const uint32_t s = 11u - (r >> 2); if (cnt & ((1u << s) - 1u)) return 0; return T[r & 3u] >> (cnt >> s & 7u) & 1u; }
    if (r >= 60u) return 8;
    static const uint8_t U[4] = { 0x00, 0x88, 0xAA, 0xEE };
    return (1u + (U[r & 3u] >> (cnt & 7u) & 1u)) << ((r >> 2) - 12u);
}
static void envuelve(Ym *y)
{
    const uint32_t n = ++y->cnt;
    for (uint32_t c = 0; c < 6u; c++) if (!NO_HAY(c)) for (uint32_t i = 0; i < 4u; i++) {
        YmOp *const o = &y->c[c].o[i];
        uint32_t k;
        switch (o->est) {
        case ATA: k = sube(o->rar, n); if (k) o->att = (uint16_t)(o->att + ((int32_t)(~(uint32_t)o->att) * (int32_t)k >> 4)); if (!o->att || o->att > 1023u) { o->att = 0; o->est = DEC; } break;
        case DEC: o->att = (uint16_t)(o->att + sube(o->rd1, n)); if (o->att >= o->sl) o->est = SOS; break;
        case SOS: k = o->att + sube(o->rd2, n); o->att = (uint16_t)(k > 1023u ? 1023u : k); break;
        default: if (o->att < 1023u) { k = o->att + sube(o->rrr, n); o->att = (uint16_t)(k > 1023u ? 1023u : k); } break;
        }
    }
}
static inline int32_t opera(const YmOp *o, int32_t mod, uint32_t am)
{
    uint32_t a = (uint32_t)o->att + o->tl + (o->am ? am : 0u);
    if (a >= 832u) return 0;                             /* ya no se oye */
    const uint32_t f = (o->fase >> 22) + (uint32_t)mod, l = LS[f & 256u ? ~f & 255u : f & 255u] + (a << 2);
    const int32_t v = (int32_t)((EX[l & 255u] + 1024u) << 2 >> (l >> 8));
    return f & 512u ? -v : v;
}
static int32_t una(Ym *y)
{
    static const uint8_t LP[8] = { 108, 77, 71, 67, 62, 44, 8, 5 }, AS[4] = { 31, 3, 1, 0 };
    static const uint8_t PM[8] = { 0, 2, 4, 6, 8, 12, 24, 47 };
    int32_t s = 0;
    y->eac += EAC;
    while (y->eac >= 1024u) { y->eac -= 1024u; envuelve(y); }
    if (y->lfo_on) { y->lac += LAC; const uint32_t p = LP[y->lfo_v] * 256u; while (y->lac >= p) { y->lac -= p; y->lfo = (y->lfo + 1u) & 127u; } }
    const uint32_t t = y->lfo, am0 = y->lfo_on ? (t < 64u ? (63u - t) * 2u : (t - 64u) * 2u) : 0u;
    const int32_t pm = !y->lfo_on ? 0 : t < 32u ? (int32_t)t : t < 96u ? 64 - (int32_t)t : (int32_t)t - 128;
    for (uint32_t c = 0; c < 6u; c++) {
        YmCh *const h = &y->c[c];
        YmOp *const o = h->o;
        if (NO_HAY(c) || (c == 5u && y->dac_on)) continue;
        if (o[0].att >= 1023u && o[1].att >= 1023u && o[2].att >= 1023u && o[3].att >= 1023u) { h->fb[0] = h->fb[1] = 0; continue; }
        const uint32_t am = am0 >> AS[h->ams];
        const int32_t a = opera(&o[0], h->fbk ? (h->fb[0] + h->fb[1]) >> (10 - h->fbk) : 0, am);
        int32_t v, b;
#define OP(i, m) opera(&o[i], (m) >> 1, am)
        switch (h->alg) {
        case 0: v = OP(3, OP(2, OP(1, a))); break;
        case 1: v = OP(3, OP(2, a + OP(1, 0))); break;
        case 2: v = OP(3, a + OP(2, OP(1, 0))); break;
        case 3: v = OP(3, OP(1, a) + OP(2, 0)); break;
        case 4: v = OP(1, a) + OP(3, OP(2, 0)); break;
        case 5: b = a >> 1; v = opera(&o[1], b, am) + opera(&o[2], b, am) + opera(&o[3], b, am); break;
        case 6: v = OP(1, a) + OP(2, 0) + OP(3, 0); break;
        default: v = a + OP(1, 0) + OP(2, 0) + OP(3, 0); break;
        }
        h->fb[0] = h->fb[1]; h->fb[1] = (int16_t)a;
        if (v > 8191) v = 8191; else if (v < -8192) v = -8192;
        if (h->pan) s += v;
        const int32_t q = h->pms ? pm * PM[h->pms] : 0;
        for (uint32_t i = 0; i < 4u; i++) o[i].fase += o[i].paso + (q ? (uint32_t)((int32_t)(o[i].paso >> 15) * q) : 0u);
    }
    return s;
}
int32_t Ym_Muestra(Ym *y)
{
    int32_t s = (una(y) + una(y)) / 2;
    if (y->dacn) { if (y->dac_on && y->c[5].pan) s += y->dacs / y->dacn; y->dacs = y->dacn = 0; }
    return s / 3;
}
