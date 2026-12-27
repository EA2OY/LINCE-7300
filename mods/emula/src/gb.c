/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - EMULA: Game Boy y Game Boy Color. Procesador, pantalla por lineas, cuatro canales de sonido y cartuchos sin chip, MBC1, 2, 3 y 5.
 * Escrito de cero con lo que se sabe de la maquina (Pan Docs). */
#pragma GCC optimize("O2")
#include "emu.h"
typedef struct {
    uint16_t pc, sp; uint8_t a, f, b, c, d, e, h, l, ime, halt, ei, doble;
    int32_t cic;
    uint8_t vram[16384], wram[32768], oam[160], hram[128], io[128], ie, cram[32768], bgp[64], obp[64];
    uint32_t div, tim; int32_t punto; uint8_t ly_int, modo, win, stat_l;
    uint8_t rb, rbh, ramb, ram_on, mbcm; uint8_t rtc[5], rtcl[5], rtcs; uint32_t seg;
    uint16_t hdma_s, hdma_d; uint8_t hdma_n, hdma_on;
    struct { int32_t cnt, per, len; uint8_t on, vol, env, pos, dac; } ch[4];
    uint16_t lfsr, sw_f; uint8_t sw_t, sw_on, fs; int32_t fsc, ac, hp;
} Gb;
static Gb *G;
static uint8_t *r0, *r1, *r0b, *r1b, *vr, *wr1, *cr;     /* paginas: 0-3FFF y 4000-7FFF en dos mitades de 8 KB */
static uint32_t cgb, mbc, n_bk, n_ram, tiene_pila, em_gris;
#define IO(a) G->io[(a) & 127u]
#define FZ 0x80u
#define FN 0x40u
#define FH 0x20u
#define FC 0x10u

static void mapea(void)
{
    uint32_t a = 0, b = G->rb;
    if (mbc == 1u) { if (!(b & 31u)) b |= 1u; b = (b & 31u) | (uint32_t)(G->rbh & 3u) << 5; a = G->mbcm ? (uint32_t)(G->rbh & 3u) << 5 : 0u; }
    else if (mbc == 2u) { b &= 15u; if (!b) b = 1; }
    else if (mbc == 3u) { b &= 127u; if (!b) b = 1; }
    else if (mbc == 5u) b |= (uint32_t)(G->rbh & 1u) << 8;
    else b = 1;
    a %= n_bk; b %= n_bk;
    r0 = Pg(a * 2u); r0b = Pg(a * 2u + 1u); r1 = Pg(b * 2u); r1b = Pg(b * 2u + 1u);
    vr = G->vram + (cgb && (IO(0x4F) & 1u) ? 8192u : 0u);
    const uint32_t w = cgb ? IO(0x70) & 7u : 1u;
    wr1 = G->wram + 4096u * (w ? w : 1u);
    const uint32_t k = mbc == 1u ? (G->mbcm ? G->rbh & 3u : 0u) : G->ramb & 15u;
    cr = G->cram + 8192u * (n_ram ? k % n_ram : 0u);
}
/* ---- colores: 0 a 31 el fondo, 32 a 63 los objetos ---- */
static uint32_t rgb15(uint32_t v)
{
    const uint32_t r = v & 31u, g = v >> 5 & 31u, b = v >> 10 & 31u;      /* mezclados un poco, como en su pantalla */
    const uint32_t R = (r * 26u + g * 4u + b * 2u), GG = (g * 24u + b * 8u), B = (r * 6u + g * 4u + b * 22u);
    return (R > 960u ? 960u : R) >> 2 << 16 | (GG > 960u ? 960u : GG) >> 2 << 8 | (B > 960u ? 960u : B) >> 2;
}
static void color(uint32_t i) { const uint8_t *p = i < 32u ? G->bgp + 2u * i : G->obp + 2u * (i - 32u); em_pal[i] = rgb15(p[0] | (uint32_t)p[1] << 8); em_pal_n++; }
static void pal_gb(void)
{
    static const uint32_t P[3][4] = { { 0xE8F4D0, 0x9CC070, 0x4C7848, 0x18281C }, { 0xF4F4F4, 0xACACAC, 0x585858, 0x101010 }, { 0xFFF0C8, 0xF0A850, 0xA04828, 0x301018 } };
    if (cgb) return;
    for (uint32_t k = 0; k < 3u; k++) { const uint32_t v = IO(0x47 + k); for (uint32_t i = 0; i < 4u; i++) em_pal[k * 4u + i] = P[em_gris % 3u][v >> (2u * i) & 3u]; }
    em_pal_n++;
}

/* ---- pantalla ---- */
static void linea(int y)
{
    uint8_t fila[8 + 160 + 16], pre_[8 + 160 + 16], *const d = fila + 8, *const pr = pre_ + 8;      /* pr: 0 fondo color 0, 1 fondo, 2 fondo con preferencia */
    const uint32_t lc = IO(0x40);
    if (!em_pinta) { if ((lc & 0x20u) && y >= IO(0x4A) && IO(0x4B) < 167u && (cgb || (lc & 1u))) G->win++; return; }
    if (!(lc & 1u) && !cgb) { memset(d, 0, 160); memset(pr, 0, 160); }
    else {
        for (int ven = 0; ven < 2; ven++) {
            int x, yy, x0 = 0;
            uint32_t mapb;
            if (!ven) { x = IO(0x43); yy = (y + IO(0x42)) & 255; mapb = lc & 8u ? 0x1C00u : 0x1800u; }
            else {
                if (!(lc & 0x20u) || y < IO(0x4A) || IO(0x4B) > 166u) break;
                x0 = IO(0x4B) - 7; x = 0; yy = G->win++; mapb = lc & 0x40u ? 0x1C00u : 0x1800u;
            }
            const uint8_t *m = G->vram + mapb + (uint32_t)(yy >> 3 & 31) * 32u;
            for (int px = x0 - (x & 7); px < 160; px += 8, x += 8) {
                const uint32_t col = (uint32_t)(x >> 3 & 31), t = m[col], at = cgb ? m[col + 8192u] : 0u;
                uint32_t f = (uint32_t)yy & 7u;
                if (at & 0x40u) f = 7u - f;
                const uint8_t *p = G->vram + (at & 8u ? 8192u : 0u) + (lc & 16u ? t * 16u : (uint32_t)(0x1000 + (int8_t)t * 16)) + 2u * f;
                const uint32_t l = p[0], h = p[1], base = (at & 7u) * 4u, pre = at & 0x80u ? 2u : 1u;
                const uint32_t *const T_ = at & 0x20u ? N4 + 16 : N4;
                const uint32_t a = at & 0x20u ? 0u : 4u, i = T_[l >> a & 15u] | T_[h >> a & 15u] << 1, j = T_[l >> (4u - a) & 15u] | T_[h >> (4u - a) & 15u] << 1;
                P4 *const D = (P4 *)(void *)(d + px), *const R = (P4 *)(void *)(pr + px);
                const uint32_t u = (i | i >> 1) & X4(1), w = (j | j >> 1) & X4(1), z = at & 0x80u ? 4u : 0u;
                D[0] = i + X4(base); D[1] = j + X4(base);
                R[0] = u * pre + (u ^ X4(1)) * z; R[1] = w * pre + (w ^ X4(1)) * z;
            }
        }
    }
    if (lc & 2u) {
        const int alto = lc & 4u ? 16 : 8;
        uint8_t cual[10], n = 0, ox[160];
        for (uint8_t i = 0; i < 40u && n < 10u; i++) { const int f = y + 16 - G->oam[4 * i]; if (f >= 0 && f < alto) cual[n++] = i; }
        if (!cgb) for (int i = 1; i < n; i++) for (int j = i; j && G->oam[4 * cual[j] + 1] < G->oam[4 * cual[j - 1] + 1]; j--) { const uint8_t t = cual[j]; cual[j] = cual[j - 1]; cual[j - 1] = t; }
        memset(ox, 0, sizeof ox);
        for (int i = 0; i < n; i++) {
            const uint8_t *o = G->oam + 4 * cual[i];
            int f = y + 16 - o[0];
            if (o[3] & 0x40u) f = alto - 1 - f;
            const uint8_t *p = G->vram + (cgb && (o[3] & 8u) ? 8192u : 0u) + (uint32_t)(alto == 16 ? (o[2] & 0xFEu) : o[2]) * 16u + 2u * (uint32_t)f;
            const uint32_t base = cgb ? 32u + (o[3] & 7u) * 4u : o[3] & 16u ? 8u : 4u;
            for (int b = 0; b < 8; b++) {
                const int px = o[1] - 8 + b, k = o[3] & 0x20u ? b : 7 - b;
                const uint32_t c = (p[0] >> k & 1u) | (p[1] >> k & 1u) << 1;
                if (!c || px < 0 || px >= 160 || ox[px]) continue;
                ox[px] = 1;
                const uint32_t q = pr[px] & 3u;
                if (cgb ? (lc & 1u) && q && (q == 2u || (o[3] & 0x80u)) : (o[3] & 0x80u) && q) continue;
                d[px] = (uint8_t)(base + c);
            }
        }
    }
    Copia(em_px + y * EW, d, 160);
}

/* ---- sonido ---- */
static void fs_paso(void)                                /* 512 Hz */
{
    const uint32_t s = G->fs++ & 7u;
    if (!(s & 1u)) for (int i = 0; i < 4; i++) if ((IO(0x14 + 5 * i) & 0x40u) && G->ch[i].len && !--G->ch[i].len) G->ch[i].on = 0;
    if (s == 7u) for (int i = 0; i < 4; i++) {
        if (i == 2) continue;
        const uint32_t e = IO(0x12 + 5 * i);
        if (!(e & 7u) || !G->ch[i].env || --G->ch[i].env) continue;
        G->ch[i].env = e & 7u;
        if (e & 8u) { if (G->ch[i].vol < 15u) G->ch[i].vol++; } else if (G->ch[i].vol) G->ch[i].vol--;
    }
    if ((s == 2u || s == 6u) && G->sw_on && G->sw_t && !--G->sw_t) {
        const uint32_t v = IO(0x10), p = v >> 4 & 7u;
        G->sw_t = (uint8_t)(p ? p : 8u);
        if (p) {
            const uint32_t d = G->sw_f >> (v & 7u), n = v & 8u ? G->sw_f - d : G->sw_f + d;
            if (n > 2047u) G->ch[0].on = 0;
            else if (v & 7u) { G->sw_f = (uint16_t)n; IO(0x13) = (uint8_t)n; IO(0x14) = (uint8_t)((IO(0x14) & 0xF8u) | n >> 8); if (!(v & 8u) && n + (n >> (v & 7u)) > 2047u) G->ch[0].on = 0; }
        }
    }
}
static void au_escribe(uint32_t a, uint8_t v)            /* a: FF10 a FF3F */
{
    if (a == 0x26u) { if (!(v & 0x80u)) { memset(&IO(0x10), 0, 0x16); for (int i = 0; i < 4; i++) G->ch[i].on = 0; } IO(0x26) = v & 0x80u; return; }
    if (a < 0x26u && !(IO(0x26) & 0x80u)) return;
    IO(a) = v;
    if (a >= 0x24u) return;
    const int i = (int)(a - 0x10u) / 5, r = (int)(a - 0x10u) % 5;
    if (r == 1) G->ch[i].len = i == 2 ? 256 - v : 64 - (v & 63);
    if (r == 2 && i != 2) { G->ch[i].dac = (v & 0xF8u) != 0; if (!G->ch[i].dac) G->ch[i].on = 0; }
    if (r == 0 && i == 2) { G->ch[2].dac = v >> 7; if (!(v & 0x80u)) G->ch[2].on = 0; }
    if (r == 4 && (v & 0x80u)) {
        G->ch[i].on = G->ch[i].dac;
        if (!G->ch[i].len) G->ch[i].len = i == 2 ? 256 : 64;
        G->ch[i].vol = IO(0x12 + 5 * i) >> 4; G->ch[i].env = IO(0x12 + 5 * i) & 7u; G->ch[i].cnt = 0;
        if (i == 2) G->ch[2].pos = 0;
        if (i == 3) G->lfsr = 0x7FFF;
        if (i == 0) { G->sw_f = (uint16_t)(IO(0x13) | (v & 7u) << 8); const uint32_t s = IO(0x10), p = s >> 4 & 7u; G->sw_t = (uint8_t)(p ? p : 8u); G->sw_on = (s & 0x77u) != 0; if ((s & 7u) && !(s & 8u) && G->sw_f + (G->sw_f >> (s & 7u)) > 2047u) G->ch[0].on = 0; }
    }
}
static void sonido(int32_t cic)                          /* a 4,19 MHz */
{
    static const uint8_t DU[4] = { 0x01, 0x81, 0x87, 0x7E };
    if ((G->fsc -= cic) <= 0) { G->fsc += 8192; fs_paso(); }
    G->ac += cic * (int32_t)AU_HZ;
    while (G->ac >= 4194304) {
        G->ac -= 4194304;
        const int32_t T_ = 524;
        int32_t v = 0;
        const uint32_t pan = IO(0x25), pp = pan | pan >> 4;
        for (int i = 0; i < 4 && (IO(0x26) & 0x80u); i++) {
            if (!G->ch[i].on) continue;
            const int32_t f = IO(0x13 + 5 * i) | (IO(0x14 + 5 * i) & 7) << 8;
            int32_t paso, q = T_, s = 0;
            if (i == 3) { const uint32_t n = IO(0x22); paso = (int32_t)((n & 7u ? (n & 7u) * 16u : 8u) << (n >> 4)); } else paso = (2048 - f) * (i == 2 ? 2 : 4);
            const int32_t vol = G->ch[i].vol;
            while (q > 0) {
                if (G->ch[i].cnt <= 0) {
                    G->ch[i].cnt = paso; G->ch[i].pos++;
                    if (i == 3) { const uint32_t x = (G->lfsr ^ G->lfsr >> 1) & 1u; G->lfsr = (uint16_t)(G->lfsr >> 1 | x << 14); if (IO(0x22) & 8u) G->lfsr = (uint16_t)((G->lfsr & ~0x40u) | x << 6); }
                }
                const int32_t k = G->ch[i].cnt < q ? G->ch[i].cnt : q;
                if (i < 2) s += (DU[IO(0x11 + 5 * i) >> 6] >> (G->ch[i].pos & 7u) & 1u) ? vol * k : -vol * k;
                else if (i == 3) s += G->lfsr & 1u ? -vol * k : vol * k;
                else { const uint32_t w = IO(0x30 + (G->ch[2].pos >> 1 & 15u)), c = G->ch[2].pos & 1u ? w & 15u : w >> 4, l = IO(0x1C) >> 5 & 3u; if (l) s += ((int32_t)c * 2 - 15) * k >> (l - 1u); }
                G->ch[i].cnt -= k; q -= k;
            }
            if (pp >> i & 1u) v += (pan >> i & 1u) && (pan >> (i + 4) & 1u) ? s : s / 2;
        }
        const int32_t m = (IO(0x24) & 7) + (IO(0x24) >> 4 & 7) + 2;
        v = v / T_ * m * 24;
        G->hp += ((v << 8) - G->hp) >> 8;
        Au(v - (G->hp >> 8));
    }
}

/* ---- memoria ---- */
static uint8_t lee(uint32_t a);
static void stat_mira(void)
{
    const uint32_t s = IO(0x41), l = (IO(0x44) == IO(0x45) && (s & 0x40u)) || (G->modo == 0u && (s & 8u)) || (G->modo == 1u && (s & 16u)) || (G->modo == 2u && (s & 32u));
    if (l && !G->stat_l) IO(0x0F) |= 2u;
    G->stat_l = (uint8_t)l;
}
static void hdma(uint32_t n)                             /* bloques de 16 */
{
    while (n--) { for (int i = 0; i < 16; i++) vr[(G->hdma_d++) & 0x1FFFu] = lee(G->hdma_s++); G->cic -= 8 << G->doble; }
}
static uint8_t io_lee(uint32_t a)
{
    switch (a) {
    case 0x00: {
        uint32_t v = 15; const uint32_t b = em_botones, s = IO(0);
        if (!(s & 16u)) v &= ~((b & B_DER ? 1u : 0u) | (b & B_IZQ ? 2u : 0u) | (b & B_ARR ? 4u : 0u) | (b & B_ABA ? 8u : 0u));
        if (!(s & 32u)) v &= ~((b & B_A ? 1u : 0u) | (b & B_B ? 2u : 0u) | (b & B_SEL ? 4u : 0u) | (b & B_START ? 8u : 0u));
        return (uint8_t)(0xC0u | (s & 0x30u) | v);
    }
    case 0x04: return (uint8_t)(G->div >> 8);
    case 0x0F: return IO(a) | 0xE0u;
    case 0x26: { uint32_t v = (IO(0x26) & 0x80u) | 0x70u; for (int i = 0; i < 4; i++) if (G->ch[i].on) v |= 1u << i; return (uint8_t)v; }
    case 0x41: return (uint8_t)(0x80u | (IO(a) & 0x78u) | (IO(0x44) == IO(0x45) ? 4u : 0u) | (IO(0x40) & 0x80u ? G->modo : 0u));
    case 0x4D: return cgb ? (uint8_t)(0x7Eu | (IO(a) & 1u) | (uint32_t)G->doble << 7) : 0xFFu;
    case 0x4F: return cgb ? IO(a) | 0xFEu : 0xFFu;
    case 0x55: return G->hdma_on ? (uint8_t)(G->hdma_n - 1u) : 0xFFu;
    case 0x69: return G->bgp[IO(0x68) & 63u];
    case 0x6B: return G->obp[IO(0x6A) & 63u];
    case 0x70: return cgb ? IO(a) | 0xF8u : 0xFFu;
    default: return IO(a);
    }
}
static void io_escribe(uint32_t a, uint8_t v)
{
    if (a >= 0x10u && a < 0x40u) { au_escribe(a, v); return; }
    switch (a) {
    case 0x04: G->div = 0; return;
    case 0x02: IO(a) = v; if ((v & 0x81u) == 0x81u) { IO(1) = 0xFF; IO(2) &= 0x7Fu; IO(0x0F) |= 8u; } return;      /* no hay nadie al otro lado del cable */
    case 0x07: IO(a) = v; return;
    case 0x40: if ((IO(a) & 0x80u) && !(v & 0x80u)) { IO(0x44) = 0; G->modo = 0; G->punto = 0; G->win = 0; } else if (!(IO(a) & 0x80u) && (v & 0x80u)) { G->punto = 0; G->modo = 2; G->win = 0; IO(a) = v; stat_mira(); } IO(a) = v; return;
    case 0x41: IO(a) = v & 0x78u; if (IO(0x40) & 0x80u) stat_mira(); return;
    case 0x44: return;
    case 0x45: IO(a) = v; if (IO(0x40) & 0x80u) stat_mira(); return;
    case 0x46: IO(a) = v; for (uint32_t i = 0; i < 160u; i++) G->oam[i] = lee((uint32_t)v << 8 | i); return;
    case 0x47: case 0x48: case 0x49: IO(a) = v; pal_gb(); return;
    case 0x4D: IO(a) = v & 1u; return;
    case 0x4F: case 0x70: if (cgb) { IO(a) = v; mapea(); } return;
    case 0x51: G->hdma_s = (uint16_t)((G->hdma_s & 0xFFu) | (uint32_t)v << 8); return;
    case 0x52: G->hdma_s = (uint16_t)((G->hdma_s & 0xFF00u) | (v & 0xF0u)); return;
    case 0x53: G->hdma_d = (uint16_t)((G->hdma_d & 0xFFu) | (uint32_t)(v & 31u) << 8); return;
    case 0x54: G->hdma_d = (uint16_t)((G->hdma_d & 0xFF00u) | (v & 0xF0u)); return;
    case 0x55: if (!cgb) return; if (G->hdma_on && !(v & 0x80u)) { G->hdma_on = 0; return; } G->hdma_n = (uint8_t)((v & 127u) + 1u); if (v & 0x80u) G->hdma_on = 1; else hdma(G->hdma_n); return;
    case 0x69: { const uint32_t i = IO(0x68) & 63u; G->bgp[i] = v; if (cgb) color(i >> 1); if (IO(0x68) & 0x80u) IO(0x68) = (uint8_t)(0x80u | ((i + 1u) & 63u)); return; }
    case 0x6B: { const uint32_t i = IO(0x6A) & 63u; G->obp[i] = v; if (cgb) color(32u + (i >> 1)); if (IO(0x6A) & 0x80u) IO(0x6A) = (uint8_t)(0x80u | ((i + 1u) & 63u)); return; }
    default: IO(a) = v; return;
    }
}
static uint8_t lee(uint32_t a)
{
    a &= 0xFFFFu;
    switch (a >> 13) {
    case 0: return r0[a];
    case 1: return r0b[a & 0x1FFFu];
    case 2: return r1[a & 0x1FFFu];
    case 3: return r1b[a & 0x1FFFu];
    case 4: return vr[a & 0x1FFFu];
    case 5: if (!G->ram_on) return 0xFF; if (mbc == 3u && G->ramb >= 8u) return G->ramb <= 12u ? G->rtcl[G->ramb - 8u] : 0xFFu; if (mbc == 2u) return G->cram[a & 511u] | 0xF0u; return n_ram ? cr[a & 0x1FFFu] : 0xFFu;
    case 6: return a & 0x1000u ? wr1[a & 0xFFFu] : G->wram[a & 0xFFFu];
    default:
        if (a < 0xFE00u) return a & 0x1000u ? wr1[a & 0xFFFu] : G->wram[a & 0xFFFu];
        if (a < 0xFEA0u) return G->oam[a & 255u];
        if (a < 0xFF00u) return 0xFF;
        if (a < 0xFF80u) return io_lee(a & 127u);
        return a == 0xFFFFu ? G->ie : G->hram[a & 127u];
    }
}
static void escribe(uint32_t a, uint8_t v)
{
    a &= 0xFFFFu;
    switch (a >> 13) {
    case 0: if (mbc == 2u) { if (a & 0x100u) { G->rb = v; mapea(); } else G->ram_on = (v & 15u) == 10u; } else G->ram_on = (v & 15u) == 10u; return;
    case 1: if (mbc == 2u) { if (a & 0x100u) { G->rb = v; mapea(); } else G->ram_on = (v & 15u) == 10u; } else if (mbc == 5u && a >= 0x3000u) { G->rbh = v; mapea(); } else { G->rb = v; mapea(); } return;
    case 2: if (mbc == 1u) G->rbh = v; else G->ramb = v; mapea(); return;
    case 3: if (mbc == 1u) { G->mbcm = v & 1u; mapea(); } else if (mbc == 3u) { if (!G->rtcs && v == 1u) memcpy(G->rtcl, G->rtc, 5); G->rtcs = v; } return;
    case 4: vr[a & 0x1FFFu] = v; return;
    case 5: if (!G->ram_on) return; if (mbc == 3u && G->ramb >= 8u) { if (G->ramb <= 12u) G->rtc[G->ramb - 8u] = v; return; } if (mbc == 2u) { G->cram[a & 511u] = v & 15u; return; } if (n_ram) cr[a & 0x1FFFu] = v; return;
    case 6: if (a & 0x1000u) wr1[a & 0xFFFu] = v; else G->wram[a & 0xFFFu] = v; return;
    default:
        if (a < 0xFE00u) { if (a & 0x1000u) wr1[a & 0xFFFu] = v; else G->wram[a & 0xFFFu] = v; }
        else if (a < 0xFEA0u) G->oam[a & 255u] = v;
        else if (a < 0xFF00u) return;
        else if (a < 0xFF80u) io_escribe(a & 127u, v);
        else if (a == 0xFFFFu) G->ie = v; else G->hram[a & 127u] = v;
    }
}

/* ---- procesador ---- */
static uint8_t *reg(uint32_t i) { uint8_t *const R[8] = { &G->b, &G->c, &G->d, &G->e, &G->h, &G->l, 0, &G->a }; return R[i]; }
#define HL ((uint32_t)G->h << 8 | G->l)
#define BC ((uint32_t)G->b << 8 | G->c)
#define DE ((uint32_t)G->d << 8 | G->e)
#define PON(x, y, v) do { const uint32_t v_ = (v); G->x = (uint8_t)(v_ >> 8); G->y = (uint8_t)v_; } while (0)
static uint32_t rlee(uint32_t i) { if (i == 6u) { G->cic -= 4; return lee(HL); } return *reg(i); }
static void rpon(uint32_t i, uint32_t v) { if (i == 6u) { G->cic -= 4; escribe(HL, (uint8_t)v); } else *reg(i) = (uint8_t)v; }
static uint32_t im8(void) { const uint32_t v = lee(G->pc); G->pc++; G->cic -= 4; return v; }
static uint32_t im16(void) { const uint32_t v = im8(); return v | im8() << 8; }
static void mete(uint32_t v) { escribe(--G->sp, (uint8_t)(v >> 8)); escribe(--G->sp, (uint8_t)v); G->cic -= 12; }
static uint32_t saca(void) { const uint32_t v = lee(G->sp) | (uint32_t)lee(G->sp + 1u) << 8; G->sp = (uint16_t)(G->sp + 2u); G->cic -= 8; return v; }
static void alu(uint32_t op, uint32_t v)
{
    const uint32_t a = G->a, c = G->f >> 4 & 1u;
    uint32_t r;
    switch (op) {
    case 0: r = a + v; G->f = (uint8_t)((r & 255u ? 0u : FZ) | ((a ^ v ^ r) & 16u ? FH : 0u) | (r > 255u ? FC : 0u)); break;
    case 1: r = a + v + c; G->f = (uint8_t)((r & 255u ? 0u : FZ) | ((a ^ v ^ r) & 16u ? FH : 0u) | (r > 255u ? FC : 0u)); break;
    case 2: case 7: r = a - v; G->f = (uint8_t)((r & 255u ? 0u : FZ) | FN | ((a ^ v ^ r) & 16u ? FH : 0u) | (r > 255u ? FC : 0u)); if (op == 7u) return; break;
    case 3: r = a - v - c; G->f = (uint8_t)((r & 255u ? 0u : FZ) | FN | ((a ^ v ^ r) & 16u ? FH : 0u) | (r > 255u ? FC : 0u)); break;
    case 4: r = a & v; G->f = (uint8_t)((r ? 0u : FZ) | FH); break;
    case 5: r = a ^ v; G->f = r ? 0u : FZ; break;
    default: r = a | v; G->f = r ? 0u : FZ; break;
    }
    G->a = (uint8_t)r;
}
static uint32_t rota(uint32_t op, uint32_t v)
{
    const uint32_t c = G->f >> 4 & 1u;
    uint32_t r, k;
    switch (op) {
    case 0: k = v >> 7; r = v << 1 | k; break;
    case 1: k = v & 1u; r = v >> 1 | k << 7; break;
    case 2: k = v >> 7; r = v << 1 | c; break;
    case 3: k = v & 1u; r = v >> 1 | c << 7; break;
    case 4: k = v >> 7; r = v << 1; break;
    case 5: k = v & 1u; r = v >> 1 | (v & 128u); break;
    case 6: k = 0; r = v >> 4 | v << 4; break;
    default: k = v & 1u; r = v >> 1; break;
    }
    r &= 255u;
    G->f = (uint8_t)((r ? 0u : FZ) | (k ? FC : 0u));
    return r;
}
static void una(void)
{
    const uint32_t op = lee(G->pc);
    G->pc++; G->cic -= 4;
    const uint32_t y = op >> 3 & 7u, z = op & 7u;
#define COND(i) (((i) & 2u ? (G->f & FC) != 0 : (G->f & FZ) != 0) == ((i) & 1u))
    switch (op >> 6) {
    case 1: if (op == 0x76u) { G->halt = 1; return; } rpon(y, rlee(z)); return;
    case 2: alu(y, rlee(z)); return;
    case 0:
        switch (z) {
        case 0:
            if (y == 0u) return;
            if (y == 1u) { const uint32_t a = im16(); escribe(a, (uint8_t)G->sp); escribe(a + 1u, (uint8_t)(G->sp >> 8)); G->cic -= 8; return; }
            if (y == 2u) { G->pc++; if (cgb && (IO(0x4D) & 1u)) { G->doble ^= 1u; IO(0x4D) = 0; G->div = 0; } else G->halt = 1; return; }
            { const int32_t d = (int8_t)im8(); if (y == 3u || COND(y & 3u)) { G->pc = (uint16_t)(G->pc + d); G->cic -= 4; } }
            return;
        case 1:
            if (!(y & 1u)) { const uint32_t v = im16(); if (y == 0u) PON(b, c, v); else if (y == 2u) PON(d, e, v); else if (y == 4u) PON(h, l, v); else G->sp = (uint16_t)v; return; }
            { const uint32_t v = y == 1u ? BC : y == 3u ? DE : y == 5u ? HL : G->sp, h = HL, r = h + v; G->f = (uint8_t)((G->f & FZ) | ((h ^ v ^ r) & 0x1000u ? FH : 0u) | (r > 0xFFFFu ? FC : 0u)); PON(h, l, r); G->cic -= 4; }
            return;
        case 2: {
            const uint32_t p = y >> 1, a = p == 0u ? BC : p == 1u ? DE : HL;
            if (p == 2u) PON(h, l, a + 1u); else if (p == 3u) PON(h, l, a - 1u);
            G->cic -= 4;
            if (y & 1u) G->a = lee(a); else escribe(a, G->a);
            return;
        }
        case 3: {
            const uint32_t d = y & 1u ? 0xFFFFu : 1u, p = y >> 1;
            if (p == 0u) PON(b, c, BC + d); else if (p == 1u) PON(d, e, DE + d); else if (p == 2u) PON(h, l, HL + d); else G->sp = (uint16_t)(G->sp + d);
            G->cic -= 4;
            return;
        }
        case 4: { const uint32_t r = (rlee(y) + 1u) & 255u; G->f = (uint8_t)((G->f & FC) | (r ? 0u : FZ) | (r & 15u ? 0u : FH)); rpon(y, r); return; }
        case 5: { const uint32_t r = (rlee(y) - 1u) & 255u; G->f = (uint8_t)((G->f & FC) | (r ? 0u : FZ) | FN | ((r & 15u) == 15u ? FH : 0u)); rpon(y, r); return; }
        case 6: rpon(y, im8()); return;
        default:
            switch (y) {
            case 0: case 1: case 2: case 3: G->a = (uint8_t)rota(y, G->a); G->f &= FC; return;
            case 4: {
                uint32_t a = G->a, c = G->f & FC;
                if (!(G->f & FN)) { if (c || a > 0x99u) { a += 0x60u; c = FC; } if ((G->f & FH) || (G->a & 15u) > 9u) a += 6u; }
                else { if (c) a -= 0x60u; if (G->f & FH) a -= 6u; }
                G->a = (uint8_t)a; G->f = (uint8_t)((G->f & FN) | (G->a ? 0u : FZ) | c);
                return;
            }
            case 5: G->a = (uint8_t)~G->a; G->f |= FN | FH; return;
            case 6: G->f = (uint8_t)((G->f & FZ) | FC); return;
            default: G->f = (uint8_t)((G->f & FZ) | ((G->f & FC) ^ FC)); return;
            }
        }
    default: break;
    }
    switch (z) {
    case 0:
        if (y < 4u) { G->cic -= 4; if (COND(y)) { G->pc = (uint16_t)saca(); G->cic -= 4; } return; }
        if (y == 4u) { escribe(0xFF00u + im8(), G->a); G->cic -= 4; return; }
        if (y == 6u) { G->a = lee(0xFF00u + im8()); G->cic -= 4; return; }
        { const uint32_t d = (uint32_t)(int32_t)(int8_t)im8(), s = G->sp, r = s + d; G->f = (uint8_t)(((s ^ d ^ r) & 16u ? FH : 0u) | ((s ^ d ^ r) & 256u ? FC : 0u)); if (y == 5u) { G->sp = (uint16_t)r; G->cic -= 8; } else { PON(h, l, r); G->cic -= 4; } }
        return;
    case 1:
        if (!(y & 1u)) { const uint32_t v = saca(); if (y == 0u) PON(b, c, v); else if (y == 2u) PON(d, e, v); else if (y == 4u) PON(h, l, v); else { G->a = (uint8_t)(v >> 8); G->f = (uint8_t)(v & 0xF0u); } return; }
        if (y == 1u) { G->pc = (uint16_t)saca(); G->cic -= 4; } else if (y == 3u) { G->pc = (uint16_t)saca(); G->cic -= 4; G->ime = 1; } else if (y == 5u) G->pc = (uint16_t)HL; else { G->sp = (uint16_t)HL; G->cic -= 4; }
        return;
    case 2:
        if (y < 4u) { const uint32_t a = im16(); if (COND(y)) { G->pc = (uint16_t)a; G->cic -= 4; } return; }
        { const uint32_t a = y & 1u ? im16() : 0xFF00u + G->c; G->cic -= 4; if (y < 6u) escribe(a, G->a); else G->a = lee(a); }
        return;
    case 3:
        if (y == 0u) { G->pc = (uint16_t)im16(); G->cic -= 4; }
        else if (y == 1u) {
            const uint32_t o = im8(), b = o >> 3 & 7u, r = o & 7u, v = rlee(r);
            if (o < 64u) rpon(r, rota(b, v)); else if (o < 128u) G->f = (uint8_t)((G->f & FC) | FH | (v >> b & 1u ? 0u : FZ)); else if (o < 192u) rpon(r, v & ~(1u << b)); else rpon(r, v | 1u << b);
        }
        else if (y == 6u) G->ime = G->ei = 0; else if (y == 7u) G->ei = 2;
        return;
    case 4: if (y < 4u) { const uint32_t a = im16(); if (COND(y)) { mete(G->pc); G->pc = (uint16_t)a; } } return;
    case 5: if (!(y & 1u)) { mete(y == 0u ? BC : y == 2u ? DE : y == 4u ? HL : (uint32_t)G->a << 8 | G->f); } else if (y == 1u) { const uint32_t a = im16(); mete(G->pc); G->pc = (uint16_t)a; } return;
    case 6: alu(y, im8()); return;
    default: mete(G->pc); G->pc = (uint16_t)(y * 8u); return;
    }
}
static void reloj(int32_t n)                             /* n ciclos del procesador */
{
    static const uint8_t K[4] = { 9, 3, 5, 7 };
    const uint32_t a = G->div;
    G->div += (uint32_t)n;
    if (IO(7) & 4u) {
        uint32_t v = (G->div >> (K[IO(7) & 3u] + 1u)) - (a >> (K[IO(7) & 3u] + 1u));
        while (v--) if (!++IO(5)) { IO(5) = IO(6); IO(0x0F) |= 4u; }
    }
}
static void corre(int32_t n)                             /* n ciclos a 4,19 MHz */
{
    G->cic += n << G->doble;
    while (G->cic > 0) {
        const int32_t a = G->cic;
        const uint32_t p = IO(0x0F) & G->ie & 31u;
        if (p) {
            G->halt = 0;
            if (G->ime) {
                uint32_t k = 0;
                while (!(p >> k & 1u)) k++;
                IO(0x0F) &= (uint8_t)~(1u << k);
                G->ime = 0; mete(G->pc); G->pc = (uint16_t)(0x40u + 8u * k); G->cic -= 8;
            }
        }
        if (G->halt) { int32_t s = G->cic; if ((IO(7) & 4u) && s > 16) s = 16; G->cic -= s; }
        else { if (G->ei && !--G->ei) G->ime = 1; una(); }
        reloj(a - G->cic);
    }
}
static void cuadro(void)
{
    if (!rom_entera) mapea();
    for (int k = 0; k < 154; k++) {
        const int on = IO(0x40) & 0x80u;
        const int y = IO(0x44);
        if (!on) { corre(456); sonido(456); if (em_pinta && k < 144) memset(em_px + k * EW, 0, 160); continue; }
        if (y < 144) {
            G->modo = 2; stat_mira(); corre(80);
            if (IO(0x40) & 0x80u) { G->modo = 3; corre(172); linea(y); }
            if (IO(0x40) & 0x80u) { G->modo = 0; stat_mira(); if (G->hdma_on) { hdma(1); if (!--G->hdma_n) G->hdma_on = 0; } corre(204); }
        } else {
            if (y == 144) { G->modo = 1; IO(0x0F) |= 1u; G->win = 0; stat_mira(); }
            corre(456);
        }
        sonido(456);
        if (IO(0x40) & 0x80u) { IO(0x44) = (uint8_t)(y >= 153 ? 0 : y + 1); stat_mira(); }
    }
    if (mbc == 3u && !(G->rtc[4] & 0x40u) && ++G->seg >= 60u) {      /* el reloj del cartucho, mientras se juega */
        G->seg = 0;
        if (++G->rtc[0] >= 60u) { G->rtc[0] = 0; if (++G->rtc[1] >= 60u) { G->rtc[1] = 0; if (++G->rtc[2] >= 24u) { G->rtc[2] = 0; if (!++G->rtc[3]) G->rtc[4] ^= 1u; } } }
    }
}
static void arranca(void)
{
    em_fps100 = 5973;
    uint8_t *const c = G->cram;
    memset(G, 0, (uint32_t)(c - (uint8_t *)G));
    memset(c + sizeof G->cram, 0, sizeof *G - (uint32_t)(c - (uint8_t *)G) - sizeof G->cram);
    G->rb = 1;
    G->pc = 0x100; G->sp = 0xFFFE; G->a = cgb ? 0x11 : 0x01; G->f = cgb ? 0x80 : 0xB0; G->c = 0x13; G->e = cgb ? 0x56 : 0xD8; G->h = cgb ? 0 : 1; G->l = cgb ? 0x0D : 0x4D; if (cgb) { G->c = 0; G->d = 0xFF; }
    IO(0x40) = 0x91; IO(0x47) = 0xFC; IO(0x48) = IO(0x49) = 0xFF; IO(0x26) = 0x80; IO(0x24) = 0x77; IO(0x25) = 0xF3; IO(0x0F) = 1;
    G->lfsr = 0x7FFF; G->fsc = 8192; G->modo = 2;
    memset(G->bgp, 0xFF, 64);
    if (cgb) for (uint32_t i = 0; i < 64u; i++) color(i); else pal_gb();
    mapea();
}
static int carga(const uint8_t *c, uint32_t n)
{
    static const uint8_t RA[6] = { 0, 1, 1, 4, 16, 8 };
    if (n < 0x150u) return 0;
    const uint32_t t = c[0x147];
    mbc = t == 0u || t == 8u || t == 9u ? 0u : t <= 3u ? 1u : t == 5u || t == 6u ? 2u : t >= 0x0Fu && t <= 0x13u ? 3u : t >= 0x19u && t <= 0x1Eu ? 5u : 99u;
    if (mbc == 99u) return -(int)t - 1;
    tiene_pila = t == 3u || t == 6u || t == 9u || t == 0x0Fu || t == 0x10u || t == 0x13u || t == 0x1Bu || t == 0x1Eu;
    n_ram = c[0x149] < 6u ? RA[c[0x149]] : 0u;
    if (n_ram > 4u) n_ram = 4;                           /* 32 KB como mucho */
    cgb = c[0x143] & 0x80u;
    n_bk = c[0x148] < 9u ? 2u << c[0x148] : 2u;
    if (rom_tam < n_bk * 16384u) n_bk = rom_tam / 16384u;
    if (!n_bk) return 0;
    rom_salta = 0;
    G = Ar_Pide(sizeof *G);
    if (!G || !Rom_Prepara()) return 0;
    em_w = 160; em_h = 144; em_npal = cgb ? 64 : 12;
    arranca();
    return 1;
}
static void rehace(void) { mapea(); if (cgb) for (uint32_t i = 0; i < 64u; i++) color(i); else pal_gb(); }
void Gb_Gris(uint32_t v) { em_gris = v; if (G) pal_gb(); }
static void *estado(uint32_t *n) { *n = sizeof *G; return G; }
static void *con_pila(uint32_t *n) { *n = tiene_pila ? mbc == 2u ? 512u : n_ram * 8192u : 0u; return G->cram; }
const Maquina m_gb = { "GAME BOY", carga, arranca, cuadro, rehace, estado, con_pila };
