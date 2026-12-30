/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - ensayo de Neo Geo: solo el 68000 de EMULA y el dibujo, con el cartucho entero en memoria y sin sonido, para contar cuanto cuesta un
 * cuadro. No es una app. Sin BIOS: sus llamadas vuelven sin hacer nada. Lo lleva tests/neogeo/ensayo.py */
#include "m68k_neo.c"
#define P_ROM ((uint8_t *)0x20000000)
#define C_ROM ((const uint8_t *)0x30000000)
uint32_t rom_tam = 0x100000, em_botones; uint8_t **rom_tabla; static uint8_t *tabla[128]; uint8_t *Pg(uint32_t n) { return P_ROM + n * PG; }
static M68 cpu; static uint8_t ram[65536] __attribute__((aligned(4))); static uint16_t vram[0x8800], vdir, vmod, pal[2][4096]; static uint32_t banco, pb, linea, son;
uint8_t px[224][352]; uint32_t fase, dib, frm, max_c, n_tile; uint16_t usados[20000]; int pinta = 1; static uint32_t N[16], G[16];
uint32_t k_lee16(uint32_t a)
{
    if (a >= 0x200000u && a < 0x300000u) return be16(P_ROM + 0x100000u + banco + (a & 0xFFFFEu));
    if (a >= 0xC00000u) { a &= 0x1FFFEu; if (a == 0x444u) return 0x60FEu; if (a == 0x438u || a == 0x43Eu) { K->irq = 0; return 0x4E73u; } return 0x4E75u; }
    if (a >= 0x400000u && a < 0x800000u) return pal[pb][a >> 1 & 4095u];
    if (a >= 0x3C0000u && a < 0x3E0000u) { a &= 6u; return a == 6u ? ((linea + (uint32_t)(18182 - (K->cic < 0 ? 0 : K->cic > 18182 ? 18182 : K->cic)) / 758u + 0xF8u) << 7 & 0xFF80u) : a == 4u ? vmod : vram[vdir % 0x8800u]; }
    if (a >= 0x320000u && a < 0x340000u) return (son | 0x80u) << 8 | 0x3Fu;
    if (a >= 0x300000u && a < 0x3A0000u) return 0xFFFFu;
    return 0xFFFFu;
}
uint32_t k_lee8(uint32_t a) { const uint32_t v = k_lee16(a & ~1u); return a & 1u ? v & 255u : v >> 8; }
void k_esc16(uint32_t a, uint32_t v)
{
    if (a >= 0x400000u && a < 0x800000u) pal[pb][a >> 1 & 4095u] = (uint16_t)v;
    else if (a >= 0x3C0000u && a < 0x3E0000u) switch (a & 14u) { case 0: vdir = (uint16_t)v; break; case 2: vram[vdir % 0x8800u] = (uint16_t)v; vdir = (uint16_t)((vdir & 0x8000u) | ((vdir + vmod) & 0x7FFFu)); break; case 4: vmod = (uint16_t)v; break; case 12: K->irq = 0; break; default: break; }
    else if (a >= 0x320000u && a < 0x340000u) son = v >> 8;
    else if (a >= 0x2FFFF0u && a < 0x300000u) banco = 0;
    else if ((a & 0xFF0000u) == 0x3A0000u) { if ((a & 0xFEu) == 0x0Eu) pb = 1; if ((a & 0xFEu) == 0x1Eu) pb = 0; }
}
void k_esc8(uint32_t a, uint32_t v) { if ((a & 0xFF0000u) == 0x3A0000u || (a >= 0x320000u && a < 0x340000u) || (a >= 0x3C0000u && a < 0x3E0000u)) k_esc16(a & ~1u, v << 8 | v); }
void k_atiende(uint32_t n) { (void)n; }
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) { uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }
void *memset(void *d, int c, __SIZE_TYPE__ n) { uint8_t *p = d; while (n--) *p++ = (uint8_t)c; return d; }
static void entra(uint32_t pide) { memset(K, 0, sizeof *K); K->s = 1; K->im = 7; K->z = 1; K->a[7] = 0x10F300u; ram[0xFDAE] = (uint8_t)pide; ram[0xFD80] = pide ? 0x80 : 0; K->pc = 0x122u; fase = pide; }
void prepara(void)
{
    rom_tabla = tabla; for (uint32_t i = 0; i < 128u; i++) tabla[i] = P_ROM + i * PG;
    for (uint32_t i = 0; i < 16u; i++) { N[i] = (i & 1u) | (i & 2u) << 7 | (i & 4u) << 14 | (i & 8u) << 21; G[i] = (i >> 3 & 1u) | (i >> 2 & 1u) << 8 | (i >> 1 & 1u) << 16 | (i & 1u) << 24; }
    K = &cpu; k_ram = ram; ram[0xFD82] = 0; ram[0xFD83] = 2; entra(0);
}
static void banda(uint32_t s, int32_t x, int32_t y, uint32_t alto, uint32_t zx, uint32_t zy)
{
    const uint16_t *const m = vram + s * 64u; const int32_t w = (int32_t)zx + 1;
    if (alto > 32u) alto = 32;
    for (uint32_t t = 0; t < alto; t++) {
        const uint32_t at = m[t * 2u + 1u]; uint32_t c = m[t * 2u] | (at & 0xF0u) << 12; const uint32_t col = at >> 8;
        const int32_t h = (int32_t)((zy + 1u) / 16u), y0 = (y + (int32_t)t * h) & 511;
        if (y0 >= 224 && y0 + h <= 512) continue;
        if (at & 8u) c = (c & ~7u) | (frm & 7u); else if (at & 4u) c = (c & ~3u) | (frm & 3u);
        if (c >= 0x20000u) continue;
        if (n_tile < 20000u) usados[n_tile++] = (uint16_t)c;
        const uint8_t *const d = C_ROM + c * 128u; const uint32_t base = X4(col & 255u);
        for (int32_t f = 0; f < h; f++) {
            const int32_t yy = (y0 + f) & 511; if (yy >= 224) continue;
            uint32_t r = (uint32_t)(f * 16 / (h ? h : 1)); if (at & 2u) r = 15u - r;
            const uint32_t iz = *(const uint32_t *)(d + 64u + r * 4u), de = *(const uint32_t *)(d + r * 4u);
            if (!(iz | de)) continue;
            uint32_t v[4]; const uint32_t *const T = at & 1u ? G : N; const uint32_t a = at & 1u ? de : iz, b = at & 1u ? iz : de; const uint32_t j = at & 1u ? 4u : 0u;
            #define Q(p, k) (T[p >> (k) & 15u] | T[p >> (16u + (k)) & 15u] << 1 | T[p >> (8u + (k)) & 15u] << 2 | T[p >> (24u + (k)) & 15u] << 3)
            v[0] = Q(a, j); v[1] = Q(a, 4u - j); v[2] = Q(b, j); v[3] = Q(b, 4u - j);
            uint8_t *o = px[yy] + 16 + x;
            if (w == 16) for (uint32_t k = 0; k < 4u; k++, o += 4) { const uint32_t p = v[k]; if (!p) continue; const uint32_t q = ((p + 0x7F7F7F7Fu) & 0x80808080u) >> 7, mk = q * 255u; *(P4 *)o = (*(P4 *)o & ~mk) | ((p | (base << 4 & 0xF0F0F0F0u)) & mk); }
            else for (int32_t k = 0; k < w; k++) { const uint32_t p = ((const uint8_t *)v)[k * 16 / w]; if (p) o[k] = (uint8_t)(p | col << 4); }
        }
    }
}
void dibuja(void)
{
    memset(px, 0, sizeof px); n_tile = 0;
    int32_t x = 0, y = 0; uint32_t al = 0, zy = 255;
    for (uint32_t s = 1; s < 381u; s++) {
        const uint32_t z = vram[0x8000u + s], c = vram[0x8200u + s], zx = z >> 8 & 15u;
        if (c & 0x40u) x += (int32_t)(vram[0x8000u + s - 1u] >> 8 & 15u) + 1; else { x = vram[0x8400u + s] >> 7; y = 496 - (int32_t)(c >> 7); al = c & 63u; zy = z & 255u; }
        x &= 511; if (!al || (x >= 320 && x <= 496)) continue;
        banda(s, x > 496 ? x - 512 : x, y, al, zx, zy);
    }
    frm = frm + (dib++ % 4u == 0);
}
void cpu_cuadro(void)
{
    static const uint8_t sig[4] = { 2, 2, 2, 2 };
    if (K->pc == 0xC00444u || K->pc == 0xC00446u) entra(sig[fase & 3u]);
    for (linea = 0; linea < 264u; linea += 24u) { if (linea == 240u) K->irq = 1; M68_Corre(18182); }      /* a trozos grandes: las esperas se saltan enteras */
}
