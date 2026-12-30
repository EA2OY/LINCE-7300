/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: EMULA, Master System y Game Gear. La pantalla, linea a linea, en su modo 4. Escrito de cero. */
#pragma GCC optimize("O2")
#include "emu.h"
#include "z80.h"
#include "psg.h"
typedef struct {
    Z80 z; Psg p;
    uint8_t ram[8192], vram[16384], cram[64], sram[32768];
    uint8_t r[16], est, seg, lat, buf, cod, lc, irql, pausa, p3f, ggr[8]; uint16_t dir_; int16_t linea; int32_t ini;
    uint8_t map[4]; int32_t ac, hp;
} Sms;
static Sms *M;
static uint8_t lee_(uint32_t a), ent_(uint32_t p);
static void esc_(uint32_t a, uint8_t v), sal_(uint32_t p, uint8_t v);
static uint32_t gg, n16, codem, usada;                   /* usada: ha tocado la memoria con pila */
static uint8_t *sr0;

static void une(void) { Z = &M->z; z80_lee = lee_; z80_escribe = esc_; z80_entra = ent_; z80_sale = sal_; }
static void trozo(uint32_t en, uint8_t *p, uint32_t n) { for (uint32_t i = 0; i < n; i++) z_lee[en + i] = p + 1024u * i; }
static void mapea(void)
{
    for (uint32_t k = 0; k < 3u; k++) {
        const uint32_t b = (uint32_t)(codem ? M->map[k] : M->map[k + 1u]) % n16;
        if (k == 2u && !codem && (M->map[0] & 8u)) { sr0 = M->sram + (M->map[0] & 4u ? 16384u : 0u); trozo(32, sr0, 16); usada = 1; continue; }
        if (k == 2u) sr0 = 0;
        trozo(16u * k, Pg(2u * b), 8); trozo(16u * k + 8u, Pg(2u * b + 1u), 8);
    }
    if (!codem) z_lee[0] = Pg(0);
    trozo(48, M->ram, 8); trozo(56, M->ram, 8);
}
static void color(uint32_t i)
{
    if (gg) { const uint32_t v = M->cram[2u * i] | (uint32_t)M->cram[2u * i + 1u] << 8; em_pal[i] = (v & 15u) * 17u << 16 | (v >> 4 & 15u) * 17u << 8 | (v >> 8 & 15u) * 17u; }
    else { const uint32_t v = M->cram[i]; em_pal[i] = (v & 3u) * 85u << 16 | (v >> 2 & 3u) * 85u << 8 | (v >> 4 & 3u) * 85u; }
    em_pal_n++;
}
static void irq(void) { M->z.irq = ((M->est & 0x80u) && (M->r[1] & 0x20u)) || (M->irql && (M->r[0] & 0x10u)); }

static uint8_t lee_(uint32_t a) { (void)a; return 0xFF; }
static void esc_(uint32_t a, uint8_t v)
{
    if (a >= 0xC000u) {
        M->ram[a & 0x1FFFu] = v;
        if (a >= 0xFFFCu && !codem) { M->map[a & 3u] = v; mapea(); }
    } else if (a >= 0x8000u && sr0) sr0[a & 0x3FFFu] = v;
    else if (codem && !(a & 0x3FFFu)) { M->map[a >> 14] = v; mapea(); }
}
static uint8_t ent_(uint32_t p)
{
    p &= 255u;
    const uint32_t b = em_botones;
    if (gg && p < 7u) { if (!p) return (uint8_t)((b & B_START ? 0u : 0x80u) | 0x40u); return M->ggr[p]; }
    if (p >= 0x40u && p < 0x80u) {
        if (p & 1u) { int32_t h = (M->ini - M->z.cic) * 3 / 4; if (h > 0x93) h += 0xE9 - 0x94; return (uint8_t)h; }
        const int l = M->linea, alto = M->r[1] & 0x10u && (M->r[0] & 2u) ? 0xEA : 0xDA;
        return (uint8_t)(l <= alto ? l : l - 6);
    }
    if (p >= 0x80u && p < 0xC0u) {
        M->seg = 0;
        if (p & 1u) { const uint8_t v = M->est | 0x1Fu; M->est = 0; M->irql = 0; irq(); return v; }
        const uint8_t v = M->buf;
        M->buf = M->vram[M->dir_ & 0x3FFFu]; M->dir_++;
        return v;
    }
    if (p >= 0xC0u) {
        if (p & 1u) return (uint8_t)((0x3Fu & ~(em_bot2 >> 2 & 15u)) | (M->p3f & 0x20u ? 0x40u : 0u) | (M->p3f & 0x80u ? 0x80u : 0u)) ^ (em_region == 2 ? 0xC0u : 0u);      /* TH: asi miran si la consola es japonesa */
        return (uint8_t)~((b & B_ARR ? 1u : 0u) | (b & B_ABA ? 2u : 0u) | (b & B_IZQ ? 4u : 0u) | (b & B_DER ? 8u : 0u) | (b & B_A ? 16u : 0u) | (b & B_B ? 32u : 0u) | (em_bot2 & 3u) << 6);
    }
    return 0xFF;
}
static void sal_(uint32_t p, uint8_t v)
{
    p &= 255u;
    if (gg && p < 7u) { if (p == 6u) M->p.pan = v; else M->ggr[p] = v; return; }
    if (p < 0x40u) { if (p & 1u) M->p3f = v; return; }
    if (p < 0x80u) { Psg_Escribe(&M->p, v); return; }
    if (p >= 0xC0u) return;
    if (p & 1u) {
        if (!M->seg) { M->seg = 1; M->lat = v; M->dir_ = (uint16_t)((M->dir_ & 0xFF00u) | v); return; }
        M->seg = 0; M->cod = v >> 6; M->dir_ = (uint16_t)((uint32_t)(v & 0x3Fu) << 8 | M->lat);
        if (M->cod == 0u) { M->buf = M->vram[M->dir_ & 0x3FFFu]; M->dir_++; }
        else if (M->cod == 2u) { M->r[v & 15u] = M->lat; irq(); }
        return;
    }
    M->seg = 0; M->buf = v;
    if (M->cod == 3u) {
        if (gg) { const uint32_t a = M->dir_ & 63u; if (a & 1u) { M->cram[a & 62u] = M->lat; M->cram[a] = v & 15u; color(a >> 1); } else M->lat = v; }
        else { M->cram[M->dir_ & 31u] = v & 63u; color(M->dir_ & 31u); }
    } else M->vram[M->dir_ & 0x3FFFu] = v;
    M->dir_++;
}

static void linea(int y, int alto)
{
    uint8_t fila[256 + 16], pre_[256 + 16], *const d = fila + 8, *const pr = pre_ + 8;
    const uint8_t *r = M->r;
    if (!(r[1] & 0x40u)) { memset(d, 16 + (r[7] & 15u), 256); goto sale; }
    {
        if (em_pinta) {
        const int hs = y < 16 && (r[0] & 0x40u) ? 0 : r[8], fx = hs & 7;
        const uint32_t base = alto == 224 ? (uint32_t)(r[2] & 0x0Cu) << 10 | 0x700u : (uint32_t)(r[2] & 0x0Eu) << 10;
        memset(pre_, 0, sizeof pre_);
        for (int c = 0; c < 33; c++) {                   /* la columna 0 sale por fx */
            const int x = c * 8 + fx - 8, col = (c - 1 + 64 - (hs >> 3)) & 31;
            int vy = y + ((r[0] & 0x80u) && c > 24 ? 0 : r[9]);
            vy %= alto == 224 ? 256 : 224;
            const uint8_t *n = M->vram + ((base + (uint32_t)(vy >> 3) * 64u + (uint32_t)col * 2u) & 0x3FFFu);
            const uint32_t e = n[0] | (uint32_t)n[1] << 8;
            const uint32_t f = e & 0x400u ? 7u - ((uint32_t)vy & 7u) : (uint32_t)vy & 7u;
            const uint8_t *p = M->vram + (e & 511u) * 32u + f * 4u;
            const uint8_t cb = e & 0x800u ? 16 : 0, pp = e & 0x1000u ? 1 : 0;
            uint8_t *q = d + x;
            if (x < -8 || x > 255) continue;
            const uint32_t *const T_ = e & 0x200u ? N4 + 16 : N4;
            uint32_t a = e & 0x200u ? 0u : 4u;
            for (int b = 0; b < 8; b += 4, a = 4u - a) {
                const uint32_t v = T_[p[0] >> a & 15u] | T_[p[1] >> a & 15u] << 1 | T_[p[2] >> a & 15u] << 2 | T_[p[3] >> a & 15u] << 3;
                *(P4 *)(void *)(q + b) = v + X4(cb);
                *(P4 *)(void *)(pr + x + b) = pp ? (v | v >> 1 | v >> 2 | v >> 3) & X4(1) : 0u;
            }
        }
        }
        const uint8_t *s = M->vram + ((uint32_t)(r[5] & 0x7Eu) << 7);
        const int h = r[1] & 2u ? 16 : 8, z = r[1] & 1u ? 2 : 1;
        uint8_t hay[256 + 32];
        int n = 0;
        memset(hay, 0, sizeof hay);
        for (int i = 0; i < 64; i++) {
            int sy = s[i];
            if (sy == 0xD0 && alto == 192) break;
            if (sy >= 0xF0) sy -= 256;
            const int f = y - sy - 1;
            if (f < 0 || f >= h * z) continue;
            if (++n > 8) { M->est |= 0x40u; break; }
            int sx = s[128 + 2 * i] - (r[0] & 8u ? 8 : 0);
            uint32_t t = s[129 + 2 * i];
            if (h == 16) t &= 0xFEu;
            const uint8_t *p = M->vram + ((uint32_t)(r[6] & 4u) << 11) + t * 32u + (uint32_t)(f / z) * 4u;
            if (!(p[0] | p[1] | p[2] | p[3])) continue;
            for (int b = 0; b < 8 * z; b++) {
                const int k = 7 - b / z, x = sx + b;
                const uint32_t v = (p[0] >> k & 1u) | (p[1] >> k & 1u) << 1 | (p[2] >> k & 1u) << 2 | (p[3] >> k & 1u) << 3;
                if (!v || x < 0 || x > 255) continue;
                if (hay[x]) { M->est |= 0x20u; continue; }
                hay[x] = 1;
                if (!pr[x]) d[x] = (uint8_t)(16u + v);
            }
        }
        if (r[0] & 0x20u) memset(d, 16 + (r[7] & 15u), 8);
    }
sale:
    if (!em_pinta) return;
    if (gg) { const int a = y - (alto - 144) / 2; if (a >= 0 && a < 144) Copia(em_px + a * EW, d + 48, 160); }
    else if (y < EH) Copia(em_px + y * EW, d, 256);
}
static void cuadro(void)
{
    const int alto = (M->r[1] & 0x10u) && (M->r[0] & 2u) ? 224 : 192, total = em_ntsc ? 262 : 313;
    Z = &M->z;
    if (!rom_entera) mapea();
    if (!gg) { em_h = alto; const uint8_t p = (em_botones & B_START) != 0; if (p && !M->pausa) M->z.nmi = 1; M->pausa = p; }
    for (int l = 0; l < total; l++) {
        M->linea = (int16_t)l;
        if (l < alto) linea(l, alto);
        if (l <= alto) { if (!M->lc--) { M->lc = M->r[10]; M->irql = 1; irq(); } } else M->lc = M->r[10];
        if (l == alto + 1) { M->est |= 0x80u; irq(); }
        M->ini = M->z.cic + 228;
        Z80_Corre(228);
        M->ac += 228 * (int32_t)AU_HZ;
        while (M->ac >= 3579545) {
            M->ac -= 3579545;
            const int32_t v = Psg_Muestra(&M->p, 28) * 2;
            M->hp += ((v << 8) - M->hp) >> 8;
            Au(v - (M->hp >> 8));
        }
    }
}
static void arranca(void)
{
    em_ntsc = gg || em_region != 3; em_fps100 = em_ntsc ? 5992 : 4970;
    uint8_t *s = M->sram;
    memset(M, 0, (uint32_t)(s - (uint8_t *)M));
    memset(s + sizeof M->sram, 0, sizeof *M - (uint32_t)(s - (uint8_t *)M) - sizeof M->sram);
    une();
    Z80_Reinicia(); Psg_Reinicia(&M->p);
    if (codem) { M->map[1] = 1; } else { M->map[2] = 1; M->map[3] = 2; }
    M->r[0] = 0x36; M->r[1] = 0x80; M->r[2] = 0xFF; M->r[5] = 0xFF; M->r[6] = 0xFF; M->r[10] = 0xFF; M->lc = 255; M->p3f = 0xFF;
    M->ggr[1] = 0x7F; M->ggr[2] = 0xFF; M->ggr[4] = 0xFF;
    mapea();
}
static int carga(const uint8_t *c, uint32_t n)
{
    (void)c; (void)n;
    gg = em_ext[0] == 'G';
    rom_salta = (rom_tam & 0x3FFFu) == 512u ? 512u : 0u;
    rom_tam -= rom_salta;
    n16 = (rom_tam + 16383u) / 16384u;
    if (!n16 || rom_tam > 1024u * 1024u) return 0;
    M = Ar_Pide(sizeof *M);
    if (!M || !Rom_Prepara()) return 0;
    codem = 0; usada = 0;
    if (n16 > 1u) { const uint8_t *p = Pg(3) + 0x1FE6; codem = (((uint32_t)p[0] | (uint32_t)p[1] << 8) + ((uint32_t)p[2] | (uint32_t)p[3] << 8)) == 0x10000u && (p[0] | p[1]); }
    em_w = gg ? 160 : 256; em_h = gg ? 144 : 192; em_npal = 32;
    arranca();
    for (uint32_t i = 0; i < 32u; i++) color(i);
    return 1;
}
static void rehace(void) { une(); mapea(); for (uint32_t i = 0; i < 32u; i++) color(i); }
static void *estado(uint32_t *n) { *n = sizeof *M; return M; }
static void *con_pila(uint32_t *n) { *n = usada ? 32768u : 0u; return M->sram; }
const Maquina m_sms = { "MASTER SYSTEM / GAME GEAR", carga, arranca, cuadro, rehace, estado, con_pila };
