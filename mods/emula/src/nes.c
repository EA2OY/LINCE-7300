/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - EMULA: NES. 6502, PPU por lineas y los cinco canales de sonido. Escrito de cero con lo que se sabe de la maquina (nesdev).
 * Cartuchos: 0 NROM, 1 MMC1, 2 UxROM, 3 CNROM, 4 MMC3, 7 AxROM, 9 y 10 MMC2/4, 11, 34, 66, 69 FME-7, 71, 21-23-25 VRC, 206. */
#include "emu.h"
typedef struct {
    /* 6502 */
    uint16_t pc; uint8_t a, x, y, s, p, nmi, irq, jam;   /* irq: 1 cuadro del sonido, 2 DMC, 4 cartucho */
    int32_t cic;                                         /* ciclos que quedan de este trozo */
    uint32_t reloj;
    uint8_t ram[2048], vram[4096], oam[256], pal[32], wram[8192], chrram[8192];
    /* PPU */
    uint16_t v, t; uint8_t fx, w, ctrl, mask, stat, oamad, buf, abierto;
    int16_t linea, s0; int32_t punto0; uint8_t impar;
    /* mandos */
    uint8_t strobe, sh; uint32_t bot;
    /* cartucho */
    uint8_t m[16], sr, srn, mir, irq_l, irq_c, irq_on, irq_r, wr_on; uint16_t irq16; uint8_t lat[2], vrc_p;
    /* sonido */
    struct { uint8_t r[4], env, envd, envs, len, swd, sws, sec; int32_t per, cnt; } ch[4];
    uint8_t lin, linr, tsec, dc, dcr[4], dbits, dbuf, dhay, dsil, bitsn; uint16_t lfsr, daddr, dlen; int32_t dcnt;
    uint8_t snd_on, fc, fcp; int32_t fcc, ac; int32_t hp;
} Nes;
static uint32_t nes_b2;                                  /* el mando 2 */
static Nes *N;
static uint8_t *prg[4], *chr[16], *nt[4];               /* chr: solo 8 */
static uint32_t n_prg8, n_chr1, mapa, chr_es_ram, pila, vrc_a0, vrc_a1;
static uint8_t *px;
#define C_ 1u
#define Z_ 2u
#define I_ 4u
#define D_ 8u
#define V_ 0x40u
#define N_ 0x80u

/* ---- cartucho ---- */
static void p8(int k, uint32_t b) { prg[k] = Pg(b % n_prg8); }
static uint8_t *chr_p(uint32_t b) { if (chr_es_ram) return N->chrram + (b & 7u) * 1024u; b %= n_chr1; return Pg(n_prg8 + b / 8u) + (b & 7u) * 1024u; }
static void c1(int k, uint32_t b) { chr[k] = chr_p(b); }
static void c2(int k, uint32_t b) { c1(k, b); c1(k + 1, b + 1u); }
static void c4(int k, uint32_t b) { for (int i = 0; i < 4; i++) c1(k + i, b + (uint32_t)i); }
static void c8(uint32_t b) { for (int i = 0; i < 8; i++) c1(i, b * 8u + (uint32_t)i); }
static void espejo(uint32_t m)                           /* 0 horizontal, 1 vertical, 2 y 3 una sola, 4 cuatro */
{
    static const uint8_t K[5][4] = { { 0, 0, 1, 1 }, { 0, 1, 0, 1 }, { 0, 0, 0, 0 }, { 1, 1, 1, 1 }, { 0, 1, 2, 3 } };
    N->mir = (uint8_t)m;
    for (int i = 0; i < 4; i++) nt[i] = N->vram + 1024u * K[m][i];
}
static void mapea(void)                                  /* todo, desde los registros */
{
    const uint8_t *m = N->m;
    const uint32_t u = n_prg8 - 1u;
    switch (mapa) {
    case 1: {
        const uint32_t b = (uint32_t)(m[3] & 15u) | (n_prg8 > 32u ? (uint32_t)(m[1] & 16u) : 0u);
        if (!(m[0] & 8u)) { p8(0, (b & ~1u) * 2u); p8(1, (b & ~1u) * 2u + 1u); p8(2, (b | 1u) * 2u); p8(3, (b | 1u) * 2u + 1u); }
        else if (m[0] & 4u) { const uint32_t f = (n_prg8 > 32u ? (b & 16u) | 15u : n_prg8 / 2u - 1u); p8(0, b * 2u); p8(1, b * 2u + 1u); p8(2, f * 2u); p8(3, f * 2u + 1u); }
        else { const uint32_t f = b & 16u; p8(0, f * 2u); p8(1, f * 2u + 1u); p8(2, b * 2u); p8(3, b * 2u + 1u); }
        if (m[0] & 16u) { c4(0, m[1] * 4u); c4(4, m[2] * 4u); } else c8(m[1] / 2u);
        espejo((m[0] & 3u) == 0u ? 2u : (m[0] & 3u) == 1u ? 3u : (m[0] & 3u) == 2u ? 1u : 0u);
        N->wr_on = !(m[3] & 16u);
        break;
    }
    case 2: case 71: p8(0, m[0] * 2u); p8(1, m[0] * 2u + 1u); p8(2, u - 1u); p8(3, u); c8(0); break;
    case 3: p8(0, 0); p8(1, 1); p8(2, u - 1u); p8(3, u); c8(m[0]); break;
    case 7: for (int i = 0; i < 4; i++) p8(i, (m[0] & 7u) * 4u + (uint32_t)i); c8(0); espejo(m[0] & 16u ? 3u : 2u); break;
    case 11: for (int i = 0; i < 4; i++) p8(i, (m[0] & 3u) * 4u + (uint32_t)i); c8(m[0] >> 4); break;
    case 66: for (int i = 0; i < 4; i++) p8(i, (m[0] >> 4 & 3u) * 4u + (uint32_t)i); c8(m[0] & 3u); break;
    case 34: for (int i = 0; i < 4; i++) p8(i, m[0] * 4u + (uint32_t)i); if (n_chr1 > 8u) { c4(0, m[1] * 4u); c4(4, m[2] * 4u); } else c8(0); break;
    case 4: case 206: {
        const int x = m[8] & 0x40u ? 2 : 0, y = m[8] & 0x80u ? 4 : 0;
        p8(x, m[6]); p8(1, m[7]); p8(2 - x, u - 1u); p8(3, u);
        c2(y, m[0] & 0xFEu); c2(y + 2, m[1] & 0xFEu);
        for (int i = 0; i < 4; i++) c1((4 ^ y) + i, m[2 + i]);
        break;
    }
    case 9: p8(0, m[0]); p8(1, u - 2u); p8(2, u - 1u); p8(3, u); c4(0, m[1 + N->lat[0]] * 4u); c4(4, m[3 + N->lat[1]] * 4u); break;
    case 10: p8(0, m[0] * 2u); p8(1, m[0] * 2u + 1u); p8(2, u - 1u); p8(3, u); c4(0, m[1 + N->lat[0]] * 4u); c4(4, m[3 + N->lat[1]] * 4u); break;
    case 69: for (int i = 0; i < 8; i++) c1(i, m[i]); p8(0, m[9]); p8(1, m[10]); p8(2, m[11]); p8(3, u); break;
    case 21: case 22: case 23: case 25: {
        const int x = N->vrc_p & 2u ? 2 : 0;
        p8(x, m[0]); p8(1, m[1]); p8(2 - x, u - 1u); p8(3, u);
        for (int i = 0; i < 8; i++) c1(i, mapa == 22u ? m[2 + i] >> 1 : m[2 + i]);
        break;
    }
    default: for (int i = 0; i < 4; i++) p8(i, (uint32_t)i & u); c8(0); break;
    }
}
static void toca_paginas(void) { if (!rom_entera) mapea(); }      /* que las que se usan no se vayan de la memoria */
static void m_escribe(uint32_t a, uint8_t v)
{
    uint8_t *m = N->m;
    switch (mapa) {
    case 1:
        if (v & 0x80u) { N->sr = N->srn = 0; m[0] |= 0x0Cu; break; }
        N->sr = (uint8_t)(N->sr | (v & 1u) << N->srn);
        if (++N->srn < 5u) return;
        m[a >> 13 & 3u] = N->sr; N->sr = N->srn = 0;
        break;
    case 2: case 3: case 7: case 11: case 66: m[0] = v; break;
    case 34: if (a >= 0x8000u) m[0] = v & 3u; break;
    case 71: if (a >= 0xC000u) m[0] = v & 15u; else if (a < 0xA000u && a >= 0x9000u) espejo(v & 16u ? 3u : 2u); break;
    case 206: case 4:
        switch (a & 0xE001u) {
        case 0x8000: m[8] = mapa == 206u ? v & 7u : v; break;
        case 0x8001: { const uint32_t r = m[8] & 7u; m[r] = r > 5u ? v & 0x3Fu : v; if (mapa == 206u && r < 6u) m[r] &= 0x3Fu; break; }
        case 0xA000: if (mapa == 4u && N->mir < 2u) espejo(v & 1u ? 0u : 1u); return;
        case 0xA001: return;
        case 0xC000: N->irq_l = v; return;
        case 0xC001: N->irq_r = 1; return;
        case 0xE000: N->irq_on = 0; N->irq &= ~4u; return;
        default: N->irq_on = 1; return;
        }
        break;
    case 9: case 10:
        switch (a >> 12) { case 10: m[0] = v & 15u; break; case 11: m[1] = v & 31u; break; case 12: m[2] = v & 31u; break; case 13: m[3] = v & 31u; break; case 14: m[4] = v & 31u; break; case 15: espejo(v & 1u ? 0u : 1u); break; default: return; }
        break;
    case 69:
        if (a < 0xA000u) { m[15] = v & 15u; return; }
        if (a >= 0xC000u) return;
        switch (m[15]) {
        case 12: { static const uint8_t E[4] = { 1, 0, 2, 3 }; espejo(E[v & 3u]); return; }
        case 13: N->irq_on = v; N->irq &= ~4u; return;
        case 14: N->irq16 = (uint16_t)((N->irq16 & 0xFF00u) | v); return;
        case 15: N->irq16 = (uint16_t)((N->irq16 & 0xFFu) | (uint32_t)v << 8); return;
        case 8: return;
        default: m[m[15]] = m[15] > 8u ? v & 0x3Fu : v; break;
        }
        break;
    case 21: case 22: case 23: case 25: {
        const uint32_t r = ((a & vrc_a0) ? 1u : 0u) | ((a & vrc_a1) ? 2u : 0u);
        switch (a >> 12) {
        case 8: m[0] = v & 31u; break;
        case 10: m[1] = v & 31u; break;
        case 9: if (r < 2u) { static const uint8_t E[4] = { 1, 0, 2, 3 }; espejo(E[v & (mapa == 22u ? 1u : 3u)]); return; } N->vrc_p = v; break;
        case 15:
            if (r == 0u) N->irq_l = (uint8_t)((N->irq_l & 0xF0u) | (v & 15u)); else if (r == 1u) N->irq_l = (uint8_t)((N->irq_l & 15u) | v << 4);
            else if (r == 2u) { N->irq_on = v & 7u; if (v & 2u) { N->irq_c = N->irq_l; N->irq16 = 0; } N->irq &= ~4u; } else { N->irq &= ~4u; N->irq_on = (uint8_t)((N->irq_on & 5u) | (N->irq_on & 1u) << 1); }
            return;
        default: { const uint32_t k = 2u + ((a >> 12) - 11u) * 2u + (r >> 1); m[k] = (uint8_t)(r & 1u ? (m[k] & 15u) | v << 4 : (m[k] & 0xF0u) | (v & 15u)); break; }
        }
        break;
    }
    default: return;
    }
    mapea();
}
static void m_linea(void)                                /* MMC3: una por linea que se dibuja */
{
    if (mapa != 4u) return;
    if (!N->irq_c || N->irq_r) { N->irq_c = N->irq_l; N->irq_r = 0; } else N->irq_c--;
    if (!N->irq_c && N->irq_on) N->irq |= 4u;
}
static void m_ciclos(uint32_t n)                         /* los que cuentan ciclos */
{
    if (mapa == 69u) { if (N->irq_on & 0x80u) { const uint32_t a = N->irq16; N->irq16 = (uint16_t)(a - n); if (n > a && (N->irq_on & 1u)) N->irq |= 4u; } }
    else if (mapa >= 21u && mapa <= 25u && (N->irq_on & 2u)) {
        if (N->irq_on & 4u) while (n--) { if (N->irq_c == 0xFFu) { N->irq_c = N->irq_l; N->irq |= 4u; } else N->irq_c++; }
        else { N->irq16 = (uint16_t)(N->irq16 + n * 3u); while (N->irq16 >= 341u) { N->irq16 = (uint16_t)(N->irq16 - 341u); if (N->irq_c == 0xFFu) { N->irq_c = N->irq_l; N->irq |= 4u; } else N->irq_c++; } }
    }
}

/* ---- PPU ---- */
static uint8_t vlee(uint32_t a)
{
    a &= 0x3FFFu;
    if (a < 0x2000u) return chr[a >> 10 & 7u][a & 1023u];
    if (a < 0x3F00u) return nt[a >> 10 & 3u][a & 1023u];
    return N->pal[(a & 3u) ? a & 31u : a & 15u];
}
static void vescribe(uint32_t a, uint8_t v)
{
    a &= 0x3FFFu;
    if (a < 0x2000u) { if (chr_es_ram) chr[a >> 10 & 7u][a & 1023u] = v; }
    else if (a < 0x3F00u) nt[a >> 10 & 3u][a & 1023u] = v;
    else N->pal[(a & 3u) ? a & 31u : a & 15u] = v & 63u;
}
static int punto(void) { return (int)((N->punto0 - N->cic) * 3); }      /* por donde va la linea */
static uint8_t ppu_lee(uint32_t r)
{
    uint8_t v;
    switch (r & 7u) {
    case 2:
        v = (uint8_t)((N->stat & 0xA0u) | (N->abierto & 31u));
        if ((N->stat & 0x40u) || (N->s0 >= 0 && N->linea < 240 && punto() > N->s0)) { v |= 0x40u; N->stat |= 0x40u; }
        N->stat &= 0x7Fu; N->w = 0;
        return N->abierto = v;
    case 4: return N->abierto = N->oam[N->oamad];
    case 7: {
        const uint32_t a = N->v & 0x3FFFu;
        v = N->buf;
        if (a >= 0x3F00u) { v = vlee(a); N->buf = nt[a >> 10 & 3u][a & 1023u]; } else N->buf = vlee(a);
        N->v = (uint16_t)(N->v + (N->ctrl & 4u ? 32u : 1u));
        return N->abierto = v;
    }
    default: return N->abierto;
    }
}
static void ppu_escribe(uint32_t r, uint8_t v)
{
    N->abierto = v;
    switch (r & 7u) {
    case 0: if (!(N->ctrl & 0x80u) && (v & 0x80u) && (N->stat & 0x80u)) N->nmi = 1; N->ctrl = v; N->t = (uint16_t)((N->t & 0xF3FFu) | (v & 3u) << 10); break;
    case 1: N->mask = v; break;
    case 3: N->oamad = v; break;
    case 4: N->oam[N->oamad++] = v; break;
    case 5: if (!N->w) { N->fx = v & 7u; N->t = (uint16_t)((N->t & 0xFFE0u) | v >> 3); } else N->t = (uint16_t)((N->t & 0x8C1Fu) | (v & 7u) << 12 | (v & 0xF8u) << 2); N->w ^= 1u; break;
    case 6: if (!N->w) N->t = (uint16_t)((N->t & 0xFFu) | (v & 0x3Fu) << 8); else { N->t = (uint16_t)((N->t & 0xFF00u) | v); N->v = N->t; } N->w ^= 1u; break;
    case 7: vescribe(N->v, v); N->v = (uint16_t)(N->v + (N->ctrl & 4u ? 32u : 1u)); break;
    default: break;
    }
}
RAPIDO static void linea_pinta(int y)
{
    uint8_t bg[272 + 16], sp[256], sa[256];
    uint8_t *d = px + y * EW;
    N->s0 = -1;
    if (!em_pinta && mapa != 9u && mapa != 10u) {        /* sin dibujar: solo cuentan el objeto 0 y si hay mas de ocho */
        if (!(N->mask & 0x18u)) return;
        const uint32_t alto = N->ctrl & 32u ? 16u : 8u;
        if (!(N->mask & 16u)) return;
        if ((uint32_t)(y - 1 - N->oam[0]) >= alto || !(N->mask & 8u)) {
            uint32_t n = 0;
            for (uint32_t i = 0; i < 64u; i++) if ((uint32_t)(y - 1 - N->oam[4u * i]) < alto && ++n > 8u) { N->stat |= 0x20u; break; }
            return;
        }
    }
    if (!(N->mask & 0x18u)) { if (em_pinta) memset(d, N->pal[0], 256); return; }
    if (N->mask & 8u) {
        uint32_t v = N->v;
        const uint32_t fy = v >> 12 & 7u, tb = N->ctrl & 16u ? 0x1000u : 0u;
        uint8_t *q = bg;
        for (int i = 0; i < 33; i++) {
            const uint8_t *n = nt[v >> 10 & 3u];
            const uint32_t c = n[v & 0x3FFu], at = n[0x3C0u | (v >> 4 & 0x38u) | (v >> 2 & 7u)] >> ((v >> 4 & 4u) | (v & 2u)) & 3u;
            const uint32_t a = tb | c << 4 | fy;
            const uint32_t l = chr[a >> 10 & 7u][a & 1023u], h = chr[a >> 10][(a & 1023u) + 8u];
            uint32_t p = N4[l >> 4] | N4[h >> 4] << 1, r = N4[l & 15u] | N4[h & 15u] << 1;
            p |= ((p | p >> 1) & X4(1)) * (at << 2); r |= ((r | r >> 1) & X4(1)) * (at << 2);
            ((P4 *)(void *)q)[0] = p; ((P4 *)(void *)q)[1] = r; q += 8;
            if (mapa == 9u || mapa == 10u) { if (c == 0xFDu || c == 0xFEu) { const uint32_t k = tb ? 1u : 0u; if (N->lat[k] != (c & 1u ? 0u : 1u)) { N->lat[k] = c & 1u ? 0u : 1u; mapea(); } } }
            if ((v & 31u) == 31u) v = (v & ~31u) ^ 0x400u; else v++;
        }
        q = bg + N->fx;
        if (!(N->mask & 2u)) memset(q, 0, 8);
    } else memset(bg, 0, sizeof bg);
    const uint8_t *const g = bg + N->fx;
    int hay = 0;
    if (N->mask & 16u) {
        const int alto = N->ctrl & 32u ? 16 : 8;
        int n = 0;
        for (int i = 0; i < 64; i++) {
            const uint8_t *o = N->oam + 4 * i;
            int f = y - 1 - o[0];
            if (f < 0 || f >= alto) continue;
            if (n == 8) { N->stat |= 0x20u; break; }
            n++;
            if (!hay) { memset(sp, 0, 256); hay = 1; }
            if (o[2] & 0x80u) f = alto - 1 - f;
            const uint32_t a = alto == 16 ? (o[1] & 1u) * 0x1000u | (o[1] & 0xFEu) << 4 | (uint32_t)(f & 8) << 1 | (uint32_t)(f & 7) : (N->ctrl & 8u ? 0x1000u : 0u) | (uint32_t)o[1] << 4 | (uint32_t)f;
            const uint32_t l = chr[a >> 10 & 7u][a & 1023u], h = chr[a >> 10][(a & 1023u) + 8u];
            for (int b = 0; b < 8 && o[3] + b < 256; b++) {
                const int k = o[2] & 0x40u ? b : 7 - b, x = o[3] + b;
                const uint32_t p = (l >> k & 1u) | (h >> k & 1u) << 1;
                if (!p || (x < 8 && !(N->mask & 4u))) continue;
                if (!i && N->s0 < 0 && g[x] && x < 255) N->s0 = (int16_t)(x + 1);
                if (sp[x]) continue;
                sp[x] = (uint8_t)(16u | (o[2] & 3u) << 2 | p); sa[x] = o[2] & 0x20u;
            }
            if ((mapa == 9u || mapa == 10u) && (o[1] == 0xFDu || o[1] == 0xFEu)) { const uint32_t k = a & 0x1000u ? 1u : 0u; if (N->lat[k] != (o[1] & 1u ? 0u : 1u)) { N->lat[k] = o[1] & 1u ? 0u : 1u; mapea(); } }
        }
    }
    if (!em_pinta) return;
    const uint32_t gr = N->mask & 1u ? 0x30u : 0x3Fu;
    uint8_t P[32];
    for (int i = 0; i < 32; i++) P[i] = (uint8_t)(N->pal[i & 3 ? i : 0] & gr);
    if (hay) for (int x = 0; x < 256; x += 4) {          /* los objetos, encima del fondo ya mezclado */
        if (!*(const P4 *)(const void *)(sp + x)) continue;
        for (int k = x; k < x + 4; k++) if (sp[k] && (!sa[k] || !g[k])) bg[N->fx + k] = sp[k];
    }
    const uint32_t vacio = X4(P[0]);
    for (int x = 0; x < 256; x += 4) if (!*(const P4 *)(const void *)(g + x)) *(P4 *)(void *)(d + x) = vacio; else *(P4 *)(void *)(d + x) = P[g[x]] | (uint32_t)P[g[x + 1]] << 8 | (uint32_t)P[g[x + 2]] << 16 | (uint32_t)P[g[x + 3]] << 24;
}
static void baja_v(void)
{
    uint32_t v = N->v;
    if ((v & 0x7000u) != 0x7000u) v += 0x1000u;
    else { v &= ~0x7000u; uint32_t y = v >> 5 & 31u; if (y == 29u) { y = 0; v ^= 0x800u; } else if (y == 31u) y = 0; else y++; v = (v & ~0x3E0u) | y << 5; }
    N->v = (uint16_t)v;
}

/* ---- sonido ---- */
static const uint8_t LEN[32] = { 10, 254, 20, 2, 40, 4, 80, 6, 160, 8, 60, 10, 14, 12, 26, 14, 12, 16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30 };
static const uint16_t NPER[16] = { 4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068 };
static const uint16_t DPER[16] = { 428, 380, 340, 320, 286, 254, 226, 214, 190, 160, 142, 128, 106, 84, 72, 54 };
static uint8_t cpu_lee(uint32_t a);
static void cuarto(void)
{
    for (int i = 0; i < 4; i++) {
        if (i == 2) continue;
        if (N->ch[i].envs) { N->ch[i].envs = 0; N->ch[i].env = 15; N->ch[i].envd = N->ch[i].r[0] & 15u; }
        else if (N->ch[i].envd) N->ch[i].envd--;
        else { N->ch[i].envd = N->ch[i].r[0] & 15u; if (N->ch[i].env) N->ch[i].env--; else if (N->ch[i].r[0] & 32u) N->ch[i].env = 15; }
    }
    if (N->linr) N->lin = N->ch[2].r[0] & 127u; else if (N->lin) N->lin--;
    if (!(N->ch[2].r[0] & 128u)) N->linr = 0;
}
static int32_t barre(int i) { const int32_t p = N->ch[i].per, d = p >> (N->ch[i].r[1] & 7u); return N->ch[i].r[1] & 8u ? p - d - (i ? 0 : 1) : p + d; }
static void medio(void)
{
    for (int i = 0; i < 4; i++) if (N->ch[i].len && !(N->ch[i].r[0] & (i == 2 ? 128u : 32u))) N->ch[i].len--;
    for (int i = 0; i < 2; i++) {
        const uint8_t s = N->ch[i].r[1];
        if (!N->ch[i].swd && (s & 128u) && (s & 7u) && N->ch[i].per >= 8 && barre(i) <= 0x7FF) N->ch[i].per = barre(i) < 0 ? 0 : barre(i);
        if (!N->ch[i].swd || N->ch[i].sws) { N->ch[i].swd = s >> 4 & 7u; N->ch[i].sws = 0; } else N->ch[i].swd--;
    }
}
static void au_escribe(uint32_t a, uint8_t v)
{
    if (a < 0x4010u) {
        const int i = (int)(a >> 2 & 3u), r = (int)(a & 3u);
        N->ch[i].r[r] = v;
        if (r == 1) N->ch[i].sws = 1;
        if (r == 2 && i < 3) N->ch[i].per = (N->ch[i].per & 0x700) | v;
        if (r == 2 && i == 3) N->ch[3].per = NPER[v & 15u];
        if (r == 3) { if (i < 3) N->ch[i].per = (N->ch[i].per & 0xFF) | (int32_t)(v & 7u) << 8; if (N->snd_on >> i & 1u) N->ch[i].len = LEN[v >> 3]; N->ch[i].envs = 1; if (i < 2) N->ch[i].sec = 0; if (i == 2) N->linr = 1; }
        return;
    }
    switch (a) {
    case 0x4010: N->dcr[0] = v; if (!(v & 128u)) N->irq &= ~2u; break;
    case 0x4011: N->dc = v & 127u; break;
    case 0x4012: N->dcr[2] = v; break;
    case 0x4013: N->dcr[3] = v; break;
    case 0x4015:
        N->snd_on = v; N->irq &= ~2u;
        for (int i = 0; i < 4; i++) if (!(v >> i & 1u)) N->ch[i].len = 0;
        if (!(v & 16u)) N->dlen = 0; else if (!N->dlen) { N->daddr = (uint16_t)(0xC000u + N->dcr[2] * 64u); N->dlen = (uint16_t)(N->dcr[3] * 16u + 1u); }
        break;
    case 0x4017: N->fcp = v; N->fc = 0; N->fcc = 7457; if (v & 0x40u) N->irq &= ~1u; if (v & 128u) { cuarto(); medio(); } break;
    default: break;
    }
}
static void dmc(int32_t n)                               /* n ciclos */
{
    N->dcnt -= n;
    while (N->dcnt <= 0) {
        N->dcnt += DPER[N->dcr[0] & 15u];
        if (!N->dsil) { if (N->dbits & 1u) { if (N->dc < 126u) N->dc += 2u; } else if (N->dc > 1u) N->dc -= 2u; }
        N->dbits >>= 1;
        if (!N->bitsn || !--N->bitsn) { N->bitsn = 8; N->dsil = !N->dhay; if (N->dhay) { N->dbits = N->dbuf; N->dhay = 0; } }
        if (!N->dhay && N->dlen) {
            N->dbuf = cpu_lee(N->daddr); N->dhay = 1; N->cic -= 4;
            N->daddr = N->daddr == 0xFFFFu ? 0x8000u : (uint16_t)(N->daddr + 1u);
            if (!--N->dlen) { if (N->dcr[0] & 64u) { N->daddr = (uint16_t)(0xC000u + N->dcr[2] * 64u); N->dlen = (uint16_t)(N->dcr[3] * 16u + 1u); } else if (N->dcr[0] & 128u) N->irq |= 2u; }
        }
    }
}
static void sonido(int32_t cic)                          /* han pasado cic ciclos: las muestras que toquen, haciendo la media de cada una */
{
    static const uint8_t DU[4] = { 0x02, 0x06, 0x1E, 0xF9 };
    N->fcc -= cic;
    if (N->fcc <= 0) {
        N->fcc += 7457;
        const uint32_t s = N->fc++, cinco = N->fcp >> 7;
        if (!cinco) { cuarto(); if (s & 1u) medio(); if (s >= 3u) { N->fc = 0; if (!(N->fcp & 0x40u)) N->irq |= 1u; } }
        else { if (s != 3u) { cuarto(); if (s == 1u || s == 4u) medio(); } if (s >= 4u) N->fc = 0; }
    }
    if (N->dlen || N->dhay || !N->dsil) dmc(cic);
    N->ac += cic * (int32_t)AU_HZ;
    while (N->ac >= 1789773) {
        N->ac -= 1789773;
        const int32_t T_ = 224;
        int32_t pu = 0, tr = 0, no = 0;
        for (int i = 0; i < 2; i++) {
            const int32_t per = N->ch[i].per;
            if (!N->ch[i].len || per < 8 || (!(N->ch[i].r[1] & 8u) && barre(i) > 0x7FF)) continue;
            const int32_t vol = N->ch[i].r[0] & 16u ? N->ch[i].r[0] & 15u : N->ch[i].env, paso = (per + 1) * 2;
            const uint32_t du = DU[N->ch[i].r[0] >> 6];
            int32_t q = T_, alto = 0;
            while (q > 0) { if (N->ch[i].cnt <= 0) { N->ch[i].cnt = paso; N->ch[i].sec = (N->ch[i].sec + 1u) & 7u; } const int32_t k = N->ch[i].cnt < q ? N->ch[i].cnt : q; if (du >> N->ch[i].sec & 1u) alto += k; N->ch[i].cnt -= k; q -= k; }
            pu += vol * alto;
        }
        if (N->ch[2].len && N->lin && N->ch[2].per > 3) {
            const int32_t paso = N->ch[2].per + 1;
            int32_t q = T_;
            while (q > 0) { if (N->ch[2].cnt <= 0) { N->ch[2].cnt = paso; N->tsec = (N->tsec + 1u) & 31u; } const int32_t k = N->ch[2].cnt < q ? N->ch[2].cnt : q; tr += (N->tsec < 16u ? 15 - N->tsec : N->tsec - 16) * k; N->ch[2].cnt -= k; q -= k; }
        } else tr = (N->tsec < 16u ? 15 - N->tsec : N->tsec - 16) * T_;
        if (N->ch[3].len) {
            const int32_t vol = N->ch[3].r[0] & 16u ? N->ch[3].r[0] & 15u : N->ch[3].env, paso = N->ch[3].per ? N->ch[3].per : 4;
            int32_t q = T_, alto = 0;
            while (q > 0) { if (N->ch[3].cnt <= 0) { N->ch[3].cnt = paso; const uint32_t l = N->lfsr, b = (l ^ l >> (N->ch[3].r[2] & 128u ? 6 : 1)) & 1u; N->lfsr = (uint16_t)(l >> 1 | b << 14); } const int32_t k = N->ch[3].cnt < q ? N->ch[3].cnt : q; if (!(N->lfsr & 1u)) alto += k; N->ch[3].cnt -= k; q -= k; }
            no = vol * alto;
        }
        const int32_t v = (pu * 246 + tr * 279 + no * 161) / T_ + N->dc * 109;      /* la mezcla de la maquina, en linea recta */
        N->hp += ((v << 8) - N->hp) >> 7;                /* quitar la continua */
        Au((v - (N->hp >> 8)) * 3 / 2);
    }
}

/* ---- 6502 ---- */
static uint8_t cpu_lee(uint32_t a)
{
    if (a < 0x2000u) return N->ram[a & 0x7FFu];
    if (a >= 0x8000u) return prg[a >> 13 & 3u][a & 0x1FFFu];
    if (a < 0x4000u) return ppu_lee(a);
    if (a >= 0x6000u) {
        if (mapa == 69u && !(N->m[8] & 0x40u)) return Pg((N->m[8] & 63u) % n_prg8)[a & 0x1FFFu];
        return N->wram[a & 0x1FFFu];
    }
    if (a == 0x4016u) { if (N->strobe) return 0x40u | ((em_botones & B_A) != 0); const uint8_t v = 0x40u | (N->bot & 1u); N->bot = N->bot >> 1 | 0x80u; return v; }
    if (a == 0x4017u) {
        uint8_t v = 0x40u | (nes_b2 & 1u); if (!N->strobe) nes_b2 >>= 1;
        if (em_zapper) {                                 /* luz: si lo que apunta se acaba de pintar claro */
            const int y = em_zy, l = N->linea;
            int luz = 0;
            if (y >= 0 && y < 240 && em_zx >= 0 && em_zx < 256 && l >= y && l < y + 26) { const uint32_t c = em_pal[px[y * EW + em_zx]]; luz = (c >> 16 & 255u) + (c >> 8 & 255u) + (c & 255u) > 380u; }
            v |= (uint8_t)((luz ? 0u : 8u) | (em_zt ? 16u : 0u));
        }
        return v;
    }
    if (a == 0x4015u) {
        uint8_t v = (uint8_t)((N->dlen ? 16u : 0u) | (N->irq & 1u) << 6 | (N->irq & 2u) << 6);
        for (int i = 0; i < 4; i++) if (N->ch[i].len) v |= (uint8_t)(1u << i);
        N->irq &= ~1u;
        return v;
    }
    return (uint8_t)(a >> 8);
}
static void cpu_escribe(uint32_t a, uint8_t v)
{
    if (a < 0x2000u) { N->ram[a & 0x7FFu] = v; return; }
    if (a >= 0x8000u) { m_escribe(a, v); return; }
    if (a < 0x4000u) { ppu_escribe(a, v); return; }
    if (a >= 0x6000u) {
        if (mapa == 34u && a >= 0x7FFDu) { N->m[a - 0x7FFDu] = v; mapea(); }
        N->wram[a & 0x1FFFu] = v;
        return;
    }
    if (a == 0x4014u) { for (uint32_t i = 0; i < 256u; i++) N->oam[(N->oamad + i) & 255u] = cpu_lee((uint32_t)v << 8 | i); N->cic -= 513; return; }
    if (a == 0x4016u) {
        if (N->strobe && !(v & 1u)) {
            for (uint32_t j = 0; j < 2u; j++) {
            const uint32_t b = j ? em_bot2 : em_botones;
            *(j ? &nes_b2 : &N->bot) = (b & B_A ? 1u : 0u) | (b & B_B ? 2u : 0u) | (b & B_SEL ? 4u : 0u) | (b & B_START ? 8u : 0u) | (b & B_ARR ? 16u : 0u) | (b & B_ABA ? 32u : 0u) | (b & B_IZQ ? 64u : 0u) | (b & B_DER ? 128u : 0u); }
        }
        N->strobe = v & 1u;
        return;
    }
    if (a < 0x4018u) au_escribe(a, v);
}
static const uint8_t CIC[256] = {
    7, 6, 2, 8, 3, 3, 5, 5, 3, 2, 2, 2, 4, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7, 6, 6, 2, 8, 3, 3, 5, 5, 4, 2, 2, 2, 4, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7,
    6, 6, 2, 8, 3, 3, 5, 5, 3, 2, 2, 2, 3, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7, 6, 6, 2, 8, 3, 3, 5, 5, 4, 2, 2, 2, 5, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7,
    2, 6, 2, 6, 3, 3, 3, 3, 2, 2, 2, 2, 4, 4, 4, 4, 2, 6, 2, 6, 4, 4, 4, 4, 2, 5, 2, 5, 5, 5, 5, 5, 2, 6, 2, 6, 3, 3, 3, 3, 2, 2, 2, 2, 4, 4, 4, 4, 2, 5, 2, 5, 4, 4, 4, 4, 2, 4, 2, 4, 4, 4, 4, 4,
    2, 6, 2, 8, 3, 3, 5, 5, 2, 2, 2, 2, 4, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7, 2, 6, 2, 8, 3, 3, 5, 5, 2, 2, 2, 2, 4, 4, 6, 6, 2, 5, 2, 8, 4, 4, 6, 6, 2, 4, 2, 7, 4, 4, 7, 7 };
static void corre(void)                                  /* hasta gastar N->cic */
{
    uint32_t pc = N->pc, A = N->a, X = N->x, Y = N->y, S = N->s, P = N->p;      /* P sin N ni Z: van en nz */
    uint32_t nn = P & N_, zz = !(P & Z_);                /* nn: bit 7; zz: 0 si Z */
#define RD(a) cpu_lee((a) & 0xFFFFu)
#define WR(a, v) cpu_escribe((a) & 0xFFFFu, (uint8_t)(v))
#define NEXT() (pc++, RD(pc - 1u))
#define PUSH(v) (N->ram[0x100u | S] = (uint8_t)(v), S = (S - 1u) & 255u)
#define POP() (S = (S + 1u) & 255u, (uint32_t)N->ram[0x100u | S])
#define NZ(v) (nn = zz = (v) & 255u)
#define GETP() ((P & ~(N_ | Z_)) | (nn & N_) | (zz ? 0u : Z_) | 0x20u)
#define SETP(v) do { P = (v) & ~0x10u; nn = P & N_; zz = !(P & Z_); } while (0)
#define ZP (e = NEXT())
#define ZPX (e = (NEXT() + X) & 255u)
#define ZPY (e = (NEXT() + Y) & 255u)
#define ABS (e = NEXT(), e |= (uint32_t)NEXT() << 8)
#define ABX(m) (ABS, b = e, e = (e + X) & 0xFFFFu, N->cic -= (m) && ((b ^ e) & 0x100u) ? 1 : 0)
#define ABY(m) (ABS, b = e, e = (e + Y) & 0xFFFFu, N->cic -= (m) && ((b ^ e) & 0x100u) ? 1 : 0)
#define INX (b = (NEXT() + X) & 255u, e = N->ram[b] | (uint32_t)N->ram[(b + 1u) & 255u] << 8)
#define INY(m) (b = NEXT(), e = N->ram[b] | (uint32_t)N->ram[(b + 1u) & 255u] << 8, b = e, e = (e + Y) & 0xFFFFu, N->cic -= (m) && ((b ^ e) & 0x100u) ? 1 : 0)
#define ADC(v) do { const uint32_t m_ = (v), r_ = A + m_ + (P & 1u); P = (P & ~(C_ | V_)) | (r_ > 255u) | (~(A ^ m_) & (A ^ r_) & 0x80u ? V_ : 0u); A = r_ & 255u; NZ(A); } while (0)
#define SBC(v) ADC((v) ^ 255u)
#define CMP(r, v) do { const uint32_t m_ = (v); P = (P & ~C_) | ((r) >= m_); NZ((r) - m_); } while (0)
#define ORA(v) do { A |= (v); NZ(A); } while (0)
#define AND(v) do { A &= (v); NZ(A); } while (0)
#define EOR(v) do { A ^= (v); NZ(A); } while (0)
#define ASLV(v) (P = (P & ~C_) | (v) >> 7, v = v << 1 & 255u, NZ(v))
#define LSRV(v) (P = (P & ~C_) | ((v) & 1u), v >>= 1, NZ(v))
#define ROLV(v) (b = P & 1u, P = (P & ~C_) | (v) >> 7, v = (v << 1 | b) & 255u, NZ(v))
#define RORV(v) (b = P & 1u, P = (P & ~C_) | ((v) & 1u), v = v >> 1 | b << 7, NZ(v))
#define RMW(ad, op) do { ad; m = RD(e); op; WR(e, m); } while (0)
#define SALTA(c) do { const int32_t d_ = (int8_t)NEXT(); if (c) { b = pc; pc = (pc + (uint32_t)d_) & 0xFFFFu; N->cic -= (b ^ pc) & 0xFF00u ? 2 : 1; } } while (0)
#define OCHO(b_, OP) case b_ | 1: INX; OP(RD(e)); break; case b_ | 5: ZP; OP(N->ram[e]); break; case b_ | 9: OP(NEXT()); break; case b_ | 13: ABS; OP(RD(e)); break; \
    case b_ | 17: INY(1); OP(RD(e)); break; case b_ | 21: ZPX; OP(N->ram[e]); break; case b_ | 25: ABY(1); OP(RD(e)); break; case b_ | 29: ABX(1); OP(RD(e)); break;
#define DESP(b_, OP) case b_ | 6: RMW(ZP, OP(m)); break; case b_ | 10: OP(A); break; case b_ | 14: RMW(ABS, OP(m)); break; case b_ | 22: RMW(ZPX, OP(m)); break; case b_ | 30: RMW(ABX(0), OP(m)); break;
#define RARO(b_, OP) case b_ | 3: RMW(INX, OP); break; case b_ | 7: RMW(ZP, OP); break; case b_ | 15: RMW(ABS, OP); break; case b_ | 19: RMW(INY(0), OP); break; case b_ | 23: RMW(ZPX, OP); break; case b_ | 27: RMW(ABY(0), OP); break; case b_ | 31: RMW(ABX(0), OP); break;
#define CMA(v) CMP(A, v)
#define LDAV(v) (A = (v), NZ(A))
    while (N->cic > 0) {
        if (N->nmi || (N->irq && !(P & I_))) {
            const uint32_t v = N->nmi ? 0xFFFAu : 0xFFFEu;
            N->nmi = 0;
            PUSH(pc >> 8); PUSH(pc); PUSH(GETP() & ~0x10u);
            P |= I_;
            pc = RD(v) | (uint32_t)RD(v + 1u) << 8;
            N->cic -= 7;
            continue;
        }
        uint32_t e, b, m;
        const uint32_t op = NEXT();
        N->cic -= CIC[op];
        switch (op) {
        OCHO(0x00, ORA) OCHO(0x20, AND) OCHO(0x40, EOR) OCHO(0x60, ADC) OCHO(0xA0, LDAV) OCHO(0xC0, CMA) OCHO(0xE0, SBC)
        case 0xEB: SBC(NEXT()); break;
        DESP(0x00, ASLV) DESP(0x20, ROLV) DESP(0x40, LSRV) DESP(0x60, RORV)
        case 0x81: INX; WR(e, A); break; case 0x85: ZP; N->ram[e] = (uint8_t)A; break; case 0x8D: ABS; WR(e, A); break; case 0x91: INY(0); WR(e, A); break; case 0x95: ZPX; N->ram[e] = (uint8_t)A; break; case 0x99: ABY(0); WR(e, A); break; case 0x9D: ABX(0); WR(e, A); break;
        case 0x86: ZP; N->ram[e] = (uint8_t)X; break; case 0x8E: ABS; WR(e, X); break; case 0x96: ZPY; N->ram[e] = (uint8_t)X; break;
        case 0x84: ZP; N->ram[e] = (uint8_t)Y; break; case 0x8C: ABS; WR(e, Y); break; case 0x94: ZPX; N->ram[e] = (uint8_t)Y; break;
        case 0xA2: X = NEXT(); NZ(X); break; case 0xA6: ZP; X = N->ram[e]; NZ(X); break; case 0xAE: ABS; X = RD(e); NZ(X); break; case 0xB6: ZPY; X = N->ram[e]; NZ(X); break; case 0xBE: ABY(1); X = RD(e); NZ(X); break;
        case 0xA0: Y = NEXT(); NZ(Y); break; case 0xA4: ZP; Y = N->ram[e]; NZ(Y); break; case 0xAC: ABS; Y = RD(e); NZ(Y); break; case 0xB4: ZPX; Y = N->ram[e]; NZ(Y); break; case 0xBC: ABX(1); Y = RD(e); NZ(Y); break;
        case 0xE0: CMP(X, NEXT()); break; case 0xE4: ZP; CMP(X, N->ram[e]); break; case 0xEC: ABS; CMP(X, RD(e)); break;
        case 0xC0: CMP(Y, NEXT()); break; case 0xC4: ZP; CMP(Y, N->ram[e]); break; case 0xCC: ABS; CMP(Y, RD(e)); break;
#define DECV(v) (v = (v - 1u) & 255u, NZ(v))
#define INCV(v) (v = (v + 1u) & 255u, NZ(v))
        case 0xC6: RMW(ZP, DECV(m)); break; case 0xCE: RMW(ABS, DECV(m)); break; case 0xD6: RMW(ZPX, DECV(m)); break; case 0xDE: RMW(ABX(0), DECV(m)); break;
        case 0xE6: RMW(ZP, INCV(m)); break; case 0xEE: RMW(ABS, INCV(m)); break; case 0xF6: RMW(ZPX, INCV(m)); break; case 0xFE: RMW(ABX(0), INCV(m)); break;
        case 0xCA: DECV(X); break; case 0x88: DECV(Y); break; case 0xE8: INCV(X); break; case 0xC8: INCV(Y); break;
        case 0xAA: X = A; NZ(X); break; case 0xA8: Y = A; NZ(Y); break; case 0x8A: A = X; NZ(A); break; case 0x98: A = Y; NZ(A); break; case 0xBA: X = S; NZ(X); break; case 0x9A: S = X; break;
        case 0x24: ZP; m = N->ram[e]; P = (P & ~V_) | (m & V_); nn = m; zz = m & A; break; case 0x2C: ABS; m = RD(e); P = (P & ~V_) | (m & V_); nn = m; zz = m & A; break;
        case 0x10: SALTA(!(nn & N_)); break; case 0x30: SALTA(nn & N_); break; case 0x50: SALTA(!(P & V_)); break; case 0x70: SALTA(P & V_); break;
        case 0x90: SALTA(!(P & C_)); break; case 0xB0: SALTA(P & C_); break; case 0xD0: SALTA(zz); break; case 0xF0: SALTA(!zz); break;
        case 0x4C: ABS; pc = e; break;
        case 0x6C: ABS; pc = RD(e) | (uint32_t)RD((e & 0xFF00u) | ((e + 1u) & 255u)) << 8; break;
        case 0x20: ABS; b = pc - 1u; PUSH(b >> 8); PUSH(b); pc = e; break;
        case 0x60: pc = POP(); pc |= POP() << 8; pc = (pc + 1u) & 0xFFFFu; break;
        case 0x40: b = POP(); SETP(b); pc = POP(); pc |= POP() << 8; break;
        case 0x00: pc++; PUSH(pc >> 8); PUSH(pc); PUSH(GETP() | 0x10u); P |= I_; pc = RD(0xFFFEu) | (uint32_t)RD(0xFFFFu) << 8; break;
        case 0x08: PUSH(GETP() | 0x10u); break; case 0x28: b = POP(); SETP(b); break; case 0x48: PUSH(A); break; case 0x68: A = POP(); NZ(A); break;
        case 0x18: P &= ~C_; break; case 0x38: P |= C_; break; case 0x58: P &= ~I_; break; case 0x78: P |= I_; break; case 0xB8: P &= ~V_; break; case 0xD8: P &= ~D_; break; case 0xF8: P |= D_; break;
        /* las que no salen en el manual */
        RARO(0x00, (ASLV(m), A |= m, NZ(A))) RARO(0x20, (ROLV(m), A &= m, NZ(A))) RARO(0x40, (LSRV(m), A ^= m, NZ(A)))
        case 0x63: INX; goto rra; case 0x67: ZP; goto rra; case 0x6F: ABS; goto rra; case 0x73: INY(0); goto rra; case 0x77: ZPX; goto rra; case 0x7B: ABY(0); goto rra; case 0x7F: ABX(0); rra: m = RD(e); RORV(m); WR(e, m); ADC(m); break;
        case 0xC3: INX; goto dcp; case 0xC7: ZP; goto dcp; case 0xCF: ABS; goto dcp; case 0xD3: INY(0); goto dcp; case 0xD7: ZPX; goto dcp; case 0xDB: ABY(0); goto dcp; case 0xDF: ABX(0); dcp: m = (RD(e) - 1u) & 255u; WR(e, m); CMP(A, m); break;
        case 0xE3: INX; goto isc; case 0xE7: ZP; goto isc; case 0xEF: ABS; goto isc; case 0xF3: INY(0); goto isc; case 0xF7: ZPX; goto isc; case 0xFB: ABY(0); goto isc; case 0xFF: ABX(0); isc: m = (RD(e) + 1u) & 255u; WR(e, m); SBC(m); break;
        case 0xA3: INX; goto lax; case 0xA7: ZP; goto lax; case 0xAF: ABS; goto lax; case 0xB3: INY(1); goto lax; case 0xB7: ZPY; goto lax; case 0xBF: ABY(1); lax: A = X = RD(e); NZ(A); break;
        case 0x83: INX; WR(e, A & X); break; case 0x87: ZP; WR(e, A & X); break; case 0x8F: ABS; WR(e, A & X); break; case 0x97: ZPY; WR(e, A & X); break;
        case 0x0B: case 0x2B: AND(NEXT()); P = (P & ~C_) | A >> 7; break;
        case 0x4B: AND(NEXT()); LSRV(A); break;
        case 0x6B: AND(NEXT()); A = A >> 1 | (P & 1u) << 7; NZ(A); P = (P & ~(C_ | V_)) | (A >> 6 & 1u) | ((A >> 6 ^ A >> 5) & 1u) << 6; break;
        case 0xCB: m = NEXT(); b = A & X; P = (P & ~C_) | (b >= m); X = (b - m) & 255u; NZ(X); break;
        case 0x80: case 0x82: case 0x89: case 0xC2: case 0xE2: case 0x04: case 0x44: case 0x64: case 0x14: case 0x34: case 0x54: case 0x74: case 0xD4: case 0xF4: pc++; break;
        case 0x0C: pc += 2; break;
        case 0x1C: case 0x3C: case 0x5C: case 0x7C: case 0xDC: case 0xFC: ABX(1); break;
        case 0x02: case 0x12: case 0x22: case 0x32: case 0x42: case 0x52: case 0x62: case 0x72: case 0x92: case 0xB2: case 0xD2: case 0xF2: pc--; N->cic = 0; N->jam = 1; break;      /* se queda colgada, como la de verdad */
        default: break;
        }
        pc &= 0xFFFFu;
    }
    N->pc = (uint16_t)pc; N->a = (uint8_t)A; N->x = (uint8_t)X; N->y = (uint8_t)Y; N->s = (uint8_t)S; N->p = (uint8_t)GETP();
}
static void trozo(int32_t n) { N->cic += n; N->punto0 = N->cic + (n < 40 ? 85 : 0); corre(); m_ciclos((uint32_t)n); sonido(n); }
static void cuadro(void)
{
    N->impar ^= 1u;
    toca_paginas();
    int32_t resto = 0;
    for (int l = 0; l < 262; l++) {
        N->linea = (int16_t)l;
        const int dib = N->mask & 0x18u;
        if (l < 240) linea_pinta(l);
        else N->s0 = -1;
        if (l == 241) { N->stat |= 0x80u; if (N->ctrl & 0x80u) N->nmi = 1; }
        if (l == 261) N->stat &= 0x1Fu;
        trozo(85);
        if ((l < 240 || l == 261) && (dib || (N->mask & 0x18u)) && (N->mask & 0x18u)) {
            if (l < 240) baja_v();
            N->v = (uint16_t)((N->v & ~0x41Fu) | (N->t & 0x41Fu));
            m_linea();
            if (l == 261) N->v = (uint16_t)((N->v & ~0x7BE0u) | (N->t & 0x7BE0u));
        }
        resto += 2;
        const int32_t k = resto / 3;
        resto -= k * 3;
        trozo(28 + k);
    }
}
static void reinicia(void)
{
    uint8_t w[8192];
    memcpy(w, N->wram, sizeof w);
    memset(N, 0, sizeof *N);
    memcpy(N->wram, w, sizeof w);
    if (mapa == 1u) N->m[0] = 0x0C;
    if (mapa == 4u || mapa == 206u) { N->m[0] = 0; N->m[1] = 2; for (int i = 2; i < 6; i++) N->m[i] = (uint8_t)(i + 2); N->m[7] = 1; }
    if (mapa == 34u) N->m[2] = 1;
    if (mapa >= 21u && mapa <= 25u) N->m[1] = 1;
    N->lfsr = 1; N->ch[3].per = 4; N->fcc = 7457; N->dcnt = 428; N->dsil = 1;
    N->s = 0xFD; N->p = 0x24;
}
static uint32_t mir0;
static void arranca(void) { em_fps100 = 6010; reinicia(); espejo(mir0); mapea(); N->pc = (uint16_t)(cpu_lee(0xFFFCu) | (uint32_t)cpu_lee(0xFFFDu) << 8); }
static int carga(const uint8_t *c, uint32_t n)
{
    static const uint32_t P[64] = {                      /* los colores de una tele, a ojo de los decodificadores mas usados */
        0x626262, 0x001FB2, 0x2404C8, 0x5200B2, 0x730076, 0x800024, 0x730B00, 0x522800, 0x244400, 0x005700, 0x005C00, 0x005324, 0x003C76, 0, 0, 0,
        0xABABAB, 0x0D57FF, 0x4B30FF, 0x8A13FF, 0xBC08D6, 0xD21269, 0xC72E00, 0x9D5400, 0x607B00, 0x209800, 0x00A300, 0x009942, 0x007DB4, 0, 0, 0,
        0xFFFFFF, 0x53AEFF, 0x9085FF, 0xD365FF, 0xFF57FF, 0xFF5DCF, 0xFF7757, 0xFA9E00, 0xBDC700, 0x7AE700, 0x43F611, 0x26EF7E, 0x2CD5F6, 0x4E4E4E, 0, 0,
        0xFFFFFF, 0xB6E1FF, 0xCED1FF, 0xE9C3FF, 0xFFBCFF, 0xFFBDF4, 0xFFC6C3, 0xFFD59A, 0xE9E681, 0xCEF481, 0xB6FB9A, 0xA9FAC3, 0xA9F0F4, 0xB8B8B8, 0, 0 };
    if (n < 16u || memcmp(c, "NES\x1A", 4)) return 0;
    const uint32_t sucia = c[12] | c[13] | c[14] | c[15];      /* cabeceras viejas con texto detras */
    mapa = (uint32_t)(c[6] >> 4) | (sucia ? 0u : c[7] & 0xF0u);
    n_prg8 = c[4] * 2u; n_chr1 = c[5] * 8u;
    pila = c[6] & 2u;
    if (!n_prg8 || (c[6] & 4u)) return 0;
    static const uint8_t SI[19] = { 0, 1, 2, 3, 4, 7, 9, 10, 11, 21, 22, 23, 25, 34, 66, 69, 71, 206, 0 };
    uint32_t si = 0;
    for (uint32_t i = 0; i < sizeof SI; i++) si |= SI[i] == mapa;
    if (!si) return -(int)mapa - 1;
    if (mapa == 21u) { vrc_a0 = 0x42; vrc_a1 = 0x84; } else if (mapa == 23u) { vrc_a0 = 0x05; vrc_a1 = 0x0A; } else { vrc_a0 = 0x0A; vrc_a1 = 0x05; }
    chr_es_ram = !n_chr1;
    if (chr_es_ram) n_chr1 = 8;
    rom_salta = 16;
    rom_tam = n_prg8 * PG + (chr_es_ram ? 0u : n_chr1 * 1024u);
    N = Ar_Pide(sizeof *N);
    if (!N || !Rom_Prepara()) return 0;
    px = em_px; em_w = 256; em_h = 240;
    memcpy(em_pal, P, sizeof P); em_npal = 64; em_pal_n++;
    mir0 = c[6] & 8u ? 4u : c[6] & 1u ? 1u : 0u;
    arranca();
    return 1;
}
static void rehace(void) { const uint32_t m = N->mir; mapea(); espejo(m); em_pal_n++; }
static void *estado(uint32_t *n) { *n = sizeof *N; return N; }
static void *con_pila(uint32_t *n) { *n = pila ? 8192u : 0u; return N->wram; }
const Maquina m_nes = { "NES", carga, arranca, cuadro, rehace, estado, con_pila };
