/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - ver ym2610.h. Los FM son los de EMULA (ym.c, con NEO definido: 8 MHz y cuatro voces). Lo demas se calcula aqui, a 8 kHz.
 * Relojes: 8 MHz / 432 = 18518 muestras por segundo en las voces A, 8 MHz / 144 = 55556 en la B, y 250000 pasos por segundo en los tonos. */
#pragma GCC optimize("O2")
#include "../../emula/src/emu.h"
#include "ym2610.h"
uint32_t ym_va, ym_vb, ym_na, ym_nb;
static inline uint32_t v_rom(uint32_t a) { const uint8_t *p = rom_tabla[a / PG]; if (!p) p = Pg(a / PG); return p[a % PG]; }
static const uint16_t PASO[49] = { 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552 };
static const uint16_t INV[9] = { 0, 4096, 2048, 1365, 1024, 819, 683, 585, 512 };      /* 4096 / n: la media, sin dividir */
void Yo_Reinicia(Ym2610 *y)
{
    memset(y, 0, sizeof *y);
    Ym_Reinicia(&y->fm);
    y->t.lfsr = 1; y->t.r[7] = 0x3F; y->t.quieta = 1; y->b.step = 127;
}
static void voces_a(Ym2610 *y, uint32_t r, uint8_t v)
{
    if (!r) {
        for (uint32_t c = 0; c < 6u; c++) if (v >> c & 1u) {
            VozA *const a = &y->va[c];
            a->on = !(v & 0x80u) && ym_na;
            if (a->on) { a->a = (uint32_t)a->ini << 9; a->fin = ((uint32_t)a->end + 1u) << 9; a->acc = 0; a->step = 0; y->fin &= (uint8_t)~(1u << c); }
        }
        return;
    }
    if (r == 1u) { y->va_tl = v & 63u; return; }
    if ((r & 7u) > 5u) return;
    VozA *const a = &y->va[r & 7u];
    switch (r >> 3) {
    case 1: a->vol = v & 31u; a->pan = v >> 6; break;
    case 2: a->ini = (uint16_t)((a->ini & 0xFF00u) | v); break;
    case 3: a->ini = (uint16_t)((a->ini & 0xFFu) | (uint32_t)v << 8); break;
    case 4: a->end = (uint16_t)((a->end & 0xFF00u) | v); break;
    case 5: a->end = (uint16_t)((a->end & 0xFFu) | (uint32_t)v << 8); break;
    default: break;
    }
}
static void voz_b(Ym2610 *y, uint32_t r, uint8_t v)
{
    switch (r) {
    case 0: y->b.ctrl = v; if (v & 1u) y->b.on = 0; else if (v & 0x80u) { y->b.on = ym_nb != 0u; y->b.a = (uint32_t)y->b.ini << 9; y->b.f = 0; y->b.v = y->b.ant = 0; y->b.step = 127; y->fin &= 0x7Fu; } else y->b.on = 0; break;
    case 1: y->b.pan = v >> 6; break;
    case 2: y->b.ini = (uint16_t)((y->b.ini & 0xFF00u) | v); break;
    case 3: y->b.ini = (uint16_t)((y->b.ini & 0xFFu) | (uint32_t)v << 8); break;
    case 4: y->b.end = (uint16_t)((y->b.end & 0xFF00u) | v); break;
    case 5: y->b.end = (uint16_t)((y->b.end & 0xFFu) | (uint32_t)v << 8); break;
    case 9: y->b.delta = (uint16_t)((y->b.delta & 0xFF00u) | v); break;
    case 10: y->b.delta = (uint16_t)((y->b.delta & 0xFFu) | (uint32_t)v << 8); break;
    case 11: y->b.vol = v; break;
    case 12: y->masc = v; y->fin &= (uint8_t)~v; break;  /* lo tapado no avisa */
    default: break;
    }
}
void Yo_Escribe(Ym2610 *y, uint32_t p, uint8_t v)
{
    const uint32_t b = p >> 1 & 1u;
    if (!(p & 1u)) { y->dir[b] = v; return; }
    const uint32_t r = y->dir[b];
    if (b ? r >= 0x30u : r >= 0x20u) { Ym_Escribe(&y->fm, b * 2u, (uint8_t)r); Ym_Escribe(&y->fm, b * 2u + 1u, v); }
    else if (b) voces_a(y, r, v);
    else if (r >= 16u) voz_b(y, r - 16u, v);
    else {
        y->t.r[r] = v;
        if (r == 13u) { y->t.ec = 0; y->t.quieta = 0; y->t.sube = v >> 2 & 1u; y->t.env = y->t.sube ? 0 : 15; }
    }
}
uint8_t Yo_Lee(const Ym2610 *y, uint32_t p)
{
    if (p == 0u) return y->fm.est;
    if (p == 1u) return y->dir[0] < 14u ? y->t.r[y->dir[0]] : y->dir[0] == 0xFFu ? 1 : 0;
    return p == 2u ? (uint8_t)(y->fin & ~y->masc) : 0;
}
/* cuantas veces da la vuelta una cuenta en n pasos. Con cada tono son pocas: restar sale mejor que dividir */
static int32_t tonos(Ym2610 *y)
{
    static const uint16_t VOL[16] = { 0, 27, 38, 54, 76, 108, 152, 215, 304, 430, 608, 860, 1216, 1720, 2432, 3440 };      /* 3 dB por paso */
    const uint8_t *const r = y->t.r;
    y->t.resto += 5u;                                    /* 31,25 pasos por muestra */
    uint32_t n = 31u; if (y->t.resto >= 20u) { y->t.resto -= 20u; n = 32u; }
    if (!((r[8] | r[9] | r[10]) & 31u)) return 0;
    uint32_t np = (r[6] & 31u) * 2u; if (!np) np = 2u;
    for (y->t.nc += n; y->t.nc >= np; y->t.nc -= np) y->t.lfsr = y->t.lfsr >> 1 | ((y->t.lfsr ^ y->t.lfsr >> 3) & 1u) << 16;
    uint32_t ep = ((uint32_t)r[11] | (uint32_t)r[12] << 8) * 32u; if (!ep) ep = 32u;
    if (!y->t.quieta) for (y->t.ec += n; y->t.ec >= ep && !y->t.quieta; y->t.ec -= ep) {
        if (y->t.sube ? y->t.env < 15u : y->t.env) { y->t.env = (uint8_t)(y->t.sube ? y->t.env + 1u : y->t.env - 1u); continue; }
        const uint32_t f = r[13];                        /* al llegar al final: 8 sigue, 4 sube, 2 va y viene, 1 se queda */
        if (!(f & 8u)) { y->t.env = 0; y->t.quieta = 1; }
        else if (f & 1u) { if (f & 2u) y->t.env = (uint8_t)(15u - y->t.env); y->t.quieta = 1; }
        else if (f & 2u) y->t.sube ^= 1u;
        else y->t.env = y->t.sube ? 0 : 15;
    }
    int32_t s = 0;
    for (uint32_t c = 0; c < 3u; c++) {
        const uint32_t vo = r[8u + c] & 16u ? y->t.env : r[8u + c] & 15u, sin_t = r[7] >> c & 1u, sin_n = r[7] >> (3u + c) & 1u;
        uint32_t p = r[c * 2u] | (uint32_t)(r[c * 2u + 1u] & 15u) << 8; if (!p) p = 1u;
        int32_t alto = 0;                                /* cuantos de los n pasos esta arriba: un filtro sencillo */
        uint32_t q = n, sal = y->t.sal >> c & 1u;
        while (y->t.cnt[c] + q >= p) { const uint32_t k = p > y->t.cnt[c] ? p - y->t.cnt[c] : 0u; if (sal) alto += (int32_t)k; q -= k; y->t.cnt[c] = 0; sal ^= 1u; }
        y->t.cnt[c] += q; if (sal) alto += (int32_t)q;
        y->t.sal = (uint8_t)((y->t.sal & ~(1u << c)) | sal << c);
        if (!vo || (sin_t && sin_n)) continue;
        if (sin_t) alto = (int32_t)n;
        if (!sin_n && !(y->t.lfsr & 1u)) alto = 0;
        s += (alto * 2 - (int32_t)n) * VOL[vo] >> 6;
    }
    return s;
}
int32_t Yo_Muestra(Ym2610 *y)
{
    int32_t s = Ym_Muestra(&y->fm) * 3 / 2 + tonos(y);
    y->va_f += 151703u;                                  /* 18518,5 / 8000 */
    const uint32_t n = y->va_f >> 16; y->va_f &= 0xFFFFu;
    for (uint32_t c = 0; c < 6u; c++) {
        VozA *const a = &y->va[c];
        if (!a->on) continue;
        int32_t t = 0; uint32_t k = 0;
        for (; k < n; k++) {
            if (a->a >= a->fin) { a->on = 0; y->fin |= (uint8_t)(1u << c); break; }
            const uint32_t o = a->a >> 1, d = v_rom(ym_va + (o < ym_na ? o : o % ym_na)) >> (a->a & 1u ? 0 : 4) & 15u;
            a->a++;
            const int32_t e = (int32_t)((2u * (d & 7u) + 1u) * PASO[a->step] / 8u);
            a->acc = (int16_t)((int32_t)((uint32_t)(a->acc + (d & 8u ? -e : e)) << 20) >> 20);      /* 12 bits, y da la vuelta */
            static const int8_t I[8] = { -1, -1, -1, -1, 2, 5, 7, 9 };
            const int32_t w = a->step + I[d & 7u]; a->step = (uint8_t)(w < 0 ? 0 : w > 48 ? 48 : w);
            t += a->acc;
        }
        const uint32_t v = (uint32_t)(y->va_tl ^ 63u) + (uint32_t)(a->vol ^ 31u);      /* en pasos de 0,75 dB */
        if (!k || v >= 63u || !a->pan) continue;
        s += (t * INV[k] >> 12) * (int32_t)(15u - (v & 7u)) >> (1u + (v >> 3));
    }
    if (y->b.on) {
        y->b.f += (uint32_t)y->b.delta * 6u + (uint32_t)y->b.delta * 1933u / 2048u;      /* 55555,6 / 8000 = 6,944 */
        const uint32_t m = y->b.f >> 16; y->b.f &= 0xFFFFu;
        int32_t t = 0; uint32_t k = 0;
        for (; k < m; k++) {
            if (y->b.a >= ((uint32_t)y->b.end + 1u) << 9) { if (y->b.ctrl & 0x10u) { y->b.a = (uint32_t)y->b.ini << 9; y->b.v = 0; y->b.step = 127; } else { y->b.on = 0; y->fin |= 0x80u; break; } }
            const uint32_t o = y->b.a >> 1, d = v_rom(ym_vb + (o < ym_nb ? o : o % ym_nb)) >> (y->b.a & 1u ? 0 : 4) & 15u;
            y->b.a++;
            static const uint8_t G[8] = { 57, 57, 57, 57, 77, 102, 128, 153 };
            const int32_t e = (int32_t)(2u * (d & 7u) + 1u) * y->b.step / 8;
            y->b.ant = y->b.v;
            y->b.v += d & 8u ? -e : e; if (y->b.v > 32767) y->b.v = 32767; else if (y->b.v < -32768) y->b.v = -32768;
            y->b.step = y->b.step * G[d & 7u] / 64; if (y->b.step < 127) y->b.step = 127; else if (y->b.step > 24576) y->b.step = 24576;
            t += y->b.v >> 3;
        }
        /* despacio: entre dos muestras, en linea recta; deprisa: la media */
        const int32_t v = m > 1u ? (k ? (t * INV[k] >> 12) * 8 : 0) : y->b.ant + (int32_t)((y->b.v - y->b.ant) * (int32_t)(y->b.f >> 4) / 4096);
        if (y->b.pan && y->b.on) s += v * y->b.vol >> 9;
    }
    return s;
}
