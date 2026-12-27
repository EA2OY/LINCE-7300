/* SPDX-License-Identifier: GPL-2.0-or-later - de PrBoom/GBADoom: numeros con dieciseis bits detras de la coma */
#ifndef M_FIXED_H
#define M_FIXED_H
#include "doomtype.h"
#define FRACBITS 16
#define FRACUNIT (1<<FRACBITS)
typedef int fixed_t;
static inline int CONSTFUNC D_abs(const fixed_t x) { return x < 0 ? -x : x; }
static inline __attribute__((always_inline)) fixed_t CONSTFUNC FixedMul(fixed_t a, fixed_t b) { return (fixed_t)((int_64_t)a * b >> FRACBITS); }
fixed_t CONSTFUNC FixedDiv(fixed_t a, fixed_t b);
fixed_t CONSTFUNC FixedReciprocal(fixed_t v);            /* 2^32 / v */
#define FixedApproxDiv FixedDiv
static inline fixed_t CONSTFUNC FixedMod(const fixed_t a, const fixed_t b)
{
    if (!a || !b) return 0;
    if (b & (b - 1)) { const fixed_t r = a % b; return r < 0 ? r + b : r; }
    return a & (b - 1);
}
static inline int CONSTFUNC IDiv32(int a, int b) { return a / b; }
static inline void BlockCopy(void *d, const void *s, unsigned n) { memcpy(d, s, n); }
static inline void ByteSet(byte *d, byte v, unsigned n) { memset(d, v, n); }
static inline byte *ByteFind(byte *m, byte v, unsigned n) { do if (*m == v) return m; else m++; while (--n); return 0; }
#endif
