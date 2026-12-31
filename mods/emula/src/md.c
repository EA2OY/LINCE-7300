/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - EMULA: la Mega Drive: memoria, mandos, el chip de video linea a linea y el reparto de tiempo. Escrito de cero. */
#pragma GCC optimize("O2")
#include "emu.h"
#include "m68k.h"
#include "z80.h"
#include "psg.h"
#include "ym.h"
typedef struct {
    M68 k; Z80 z; Psg p; Ym y;
    uint8_t ram[65536], vram[65536], zram[8192];
    uint16_t cram[64], vsram[40], lat;
    uint8_t r[32], cod, seg, relleno, vint, hint, vbl, solapa, demas, impar;
    uint16_t dir; int16_t linea; int32_t hc, ini;
    uint32_t zban; uint8_t zbus, zres, sron, io[16], th[2], seis_n[2]; int32_t ac, hp, lp;
    uint8_t sram[];                                      /* sr_n octetos, tal como los ve el 68000 */
} Md;
static Md *M;
static uint32_t sr_a, sr_n, cabe;                        /* la memoria con pila: donde empieza y cuanta reservada; lo que mide M */
static uint8_t region;                                   /* el registro de version */
static int alto;

/* ---- colores: 3 juegos de 64. Sin sombras, un juego nuevo cuando cambian a media pantalla; con ellas, normal, sombra y brillo ---- */
static uint32_t banco, usado, sombras;
static uint32_t rgb(uint32_t c, uint32_t modo)
{
    static const uint8_t N[8] = { 0, 52, 87, 116, 144, 172, 206, 255 }, SO[8] = { 0, 29, 52, 70, 87, 101, 116, 130 }, BR[8] = { 130, 144, 158, 172, 187, 206, 228, 255 };
    const uint8_t *const t = modo == 0u ? N : modo == 1u ? SO : BR;
    return (uint32_t)t[c >> 1 & 7u] << 16 | (uint32_t)t[c >> 5 & 7u] << 8 | t[c >> 9 & 7u];
}
static void color(uint32_t i)
{
    if (sombras) for (uint32_t m = 0; m < 3u; m++) em_pal[64u * m + i] = rgb(M->cram[i], m);
    else {
        if (usado && banco < 2u) { banco++; usado = 0; memcpy(em_pal + 64u * banco, em_pal + 64u * (banco - 1u), 256); em_npal = (int)(64u * (banco + 1u)); }
        em_pal[64u * banco + i] = rgb(M->cram[i], 0);
    }
    em_pal_n++;
}
static void colores(void) { banco = usado = 0; em_npal = sombras ? 192 : 64; for (uint32_t i = 0; i < 64u; i++) color(i); }

/* ---- el chip de video ---- */
static void irq(void) { K->irq = M->vint && (M->r[1] & 0x20u) ? 6u : M->hint && (M->r[0] & 0x10u) ? 4u : 0u; }
void k_atiende(uint32_t n) { if (n == 6u) M->vint = 0; else M->hint = 0; irq(); }
static void vesc(uint32_t v)                             /* una palabra, al sitio que toque */
{
    switch (M->cod & 15u) {
    case 1: { const uint32_t a = M->dir; if (a & 1u) v = (v >> 8 | v << 8) & 0xFFFFu; M->vram[a & 0xFFFEu] = (uint8_t)(v >> 8); M->vram[a | 1u] = (uint8_t)v; break; }
    case 3: { const uint32_t i = M->dir >> 1 & 63u; if (M->cram[i] != (v & 0xEEEu)) { M->cram[i] = (uint16_t)(v & 0xEEEu); color(i); } break; }
    case 5: { const uint32_t i = M->dir >> 1 & 63u; if (i < 40u) M->vsram[i] = (uint16_t)(v & 0x7FFu); break; }
    default: break;
    }
    M->dir = (uint16_t)(M->dir + M->r[15]);
}
static void copia(void)                                  /* DMA */
{
    uint32_t n = M->r[19] | (uint32_t)M->r[20] << 8;
    if (!n) n = 65536u;
    const uint32_t act = !M->vbl && (M->r[1] & 0x40u);
    if (M->r[23] >> 7 == 0u) {                           /* del 68000 */
        uint32_t a = ((uint32_t)M->r[21] | (uint32_t)M->r[22] << 8 | (uint32_t)(M->r[23] & 0x7Fu) << 16) << 1;
        const uint32_t alta = a & 0xFE0000u;
        K->cic -= (int32_t)(n * 2u * 488u / (act ? 18u : 200u));
        for (uint32_t i = 0; i < n; i++) { vesc(M68_Lee16(a)); a = alta | ((a + 2u) & 0x1FFFFu); }
        a >>= 1; M->r[21] = (uint8_t)a; M->r[22] = (uint8_t)(a >> 8);
    } else if (M->r[23] >> 6 == 2u) { M->relleno = 1; return; }
    else {
        uint32_t a = M->r[21] | (uint32_t)M->r[22] << 8;
        for (uint32_t i = 0; i < n; i++) { M->vram[M->dir ^ 1u] = M->vram[(a & 0xFFFFu) ^ 1u]; a++; M->dir = (uint16_t)(M->dir + M->r[15]); }
        M->r[21] = (uint8_t)a; M->r[22] = (uint8_t)(a >> 8);
    }
    M->r[19] = M->r[20] = 0;
}
static void vdato(uint32_t v)
{
    M->seg = 0;
    vesc(v);
    if (!M->relleno) return;
    M->relleno = 0;
    uint32_t n = M->r[19] | (uint32_t)M->r[20] << 8;
    if (!n) n = 65536u;
    if ((M->cod & 15u) == 1u) for (uint32_t i = 0; i < n; i++) { M->vram[M->dir ^ 1u] = (uint8_t)(v >> 8); M->dir = (uint16_t)(M->dir + M->r[15]); }
    else for (uint32_t i = 0; i < n; i++) vesc(v);
    M->r[19] = M->r[20] = 0;
}
static void vorden(uint32_t v)
{
    if (!M->seg && (v & 0xC000u) == 0x8000u) {
        const uint32_t r = v >> 8 & 31u, x = v & 255u;
        M->cod = 0;
        if (r < 24u) { M->r[r] = (uint8_t)x; if (r < 2u) irq(); if (r == 12u && ((x & 8u) != 0u) != sombras) { sombras = (x & 8u) != 0u; colores(); } }
        return;
    }
    if (!M->seg) { M->seg = 1; M->lat = (uint16_t)v; M->dir = (uint16_t)((M->dir & 0xC000u) | (v & 0x3FFFu)); M->cod = (uint8_t)((M->cod & 0x3Cu) | v >> 14); return; }
    M->seg = 0;
    M->dir = (uint16_t)((M->lat & 0x3FFFu) | (v & 3u) << 14);
    M->cod = (uint8_t)((M->cod & 3u) | (v >> 2 & 0x3Cu));
    if ((M->cod & 0x20u) && (M->r[1] & 0x10u)) copia();
}
static uint32_t vlee(void)
{
    uint32_t v = 0;
    M->seg = 0;
    switch (M->cod & 15u) {
    case 0: v = (uint32_t)M->vram[M->dir & 0xFFFEu] << 8 | M->vram[M->dir | 1u]; break;
    case 8: v = M->cram[M->dir >> 1 & 63u]; break;
    case 4: { const uint32_t i = M->dir >> 1 & 63u; v = M->vsram[i < 40u ? i : 0u]; break; }
    default: break;
    }
    M->dir = (uint16_t)(M->dir + M->r[15]);
    return v;
}
static uint32_t paso_h(void) { const int32_t p = M->ini - K->cic; return p < 0 ? 0u : p > 487 ? 487u : (uint32_t)p; }
static uint32_t vestado(void)
{
    const uint32_t h = paso_h();
    const uint32_t v = 0x3600u | (uint32_t)M->vint << 7 | (uint32_t)M->demas << 6 | (uint32_t)M->solapa << 5 | (uint32_t)M->impar << 4 | (M->vbl || !(M->r[1] & 0x40u) ? 8u : 0u) | (h > 400u ? 4u : 0u) | (em_ntsc ? 0u : 1u);
    M->seg = 0; M->demas = M->solapa = 0;
    return v;
}
static uint32_t vhv(void)
{
    uint32_t h = paso_h() * 213u >> 9, l = (uint32_t)M->linea;
    if (h > 0xB6u) h += 0xE4u - 0xB7u;
    if (em_ntsc) { if (l > 0xEAu) l -= 6u; } else if (l > 0x102u) l -= 0x39u;
    if ((M->r[12] & 6u) == 6u) l = (l << 1 & 0xFEu) | (l >> 7 & 1u);
    return (l & 255u) << 8 | (h & 255u);
}

/* ---- mandos ---- */
static uint32_t mando(uint32_t j)
{
    const uint32_t b = j ? em_bot2 : em_botones, d = M->io[1u + j], c = M->io[4u + j], th = c & 0x40u ? d & 0x40u : 0x40u;
    uint32_t v;
    const uint32_t n = em_seis && !j ? M->seis_n[0] : 0u;
#define X(q, w) (b & (q) ? 0u : (w))
    if (th) v = n == 3u ? 0x40u | X(B_Z, 1u) | X(B_Y, 2u) | X(B_X, 4u) | 8u | X(B_B, 16u) | X(B_C, 32u) : 0x40u | X(B_ARR, 1u) | X(B_ABA, 2u) | X(B_IZQ, 4u) | X(B_DER, 8u) | X(B_B, 16u) | X(B_C, 32u);
    else v = (n == 3u ? 0u : n == 4u ? 15u : X(B_ARR, 1u) | X(B_ABA, 2u)) | X(B_A, 16u) | X(B_START, 32u);
#undef X
    return (d & c) | (v & ~c & 0x7Fu) | (d & 0x80u);
}
static uint32_t io_lee(uint32_t a)
{
    a = a >> 1 & 15u;
    if (!a) return region;
    if (a < 3u) return mando(a - 1u);
    return a == 3u ? 0x7Fu : M->io[a];
}
static void io_esc(uint32_t a, uint32_t v)
{
    a = a >> 1 & 15u;
    if (a == 1u || a == 2u) { const uint8_t t = (uint8_t)(v & 0x40u); if (M->th[a - 1u] && !t) { if (++M->seis_n[a - 1u] > 4u) M->seis_n[a - 1u] = 1; } M->th[a - 1u] = t; }      /* cuenta las bajadas: a la tercera salen los otros botones */
    if (a) M->io[a] = (uint8_t)v;
}

/* ---- lo que ve el Z80 ---- */
static uint8_t zlee(uint32_t a)
{
    if (a < 0x4000u) return M->zram[a & 0x1FFFu];
    if (a < 0x6000u) return M->y.est;
    z_sucio = 1;
    if (a >= 0x8000u) { const uint32_t q = M->zban | (a & 0x7FFFu); if (q >= 0xA00000u && q < 0xA10000u) return 0xFF; const uint32_t w = M68_Lee16(q); return (uint8_t)(q & 1u ? w : w >> 8); }
    if ((a & 0xFF00u) == 0x7F00u && (a & 0xE0u) == 0u) { if ((a & 0x1Cu) == 4u) return (uint8_t)(a & 1u ? vestado() : vestado() >> 8); if ((a & 0x1Cu) == 8u) return (uint8_t)(a & 1u ? vhv() : vhv() >> 8); }
    return 0xFF;
}
static void zesc(uint32_t a, uint8_t v)
{
    if (a < 0x4000u) { M->zram[a & 0x1FFFu] = v; return; }
    if (a < 0x6000u) { Ym_Escribe(&M->y, a & 3u, v); return; }
    if (a >= 0x8000u) {
        const uint32_t q = M->zban | (a & 0x7FFFu);
        if (q >= 0xE00000u) M->ram[q & 0xFFFFu] = v; else if (q < 0xA00000u || q >= 0xA10000u) k_esc8(q, v);
        return;
    }
    if (a < 0x6100u) { M->zban = (M->zban >> 1 | (uint32_t)(v & 1u) << 23) & 0xFF8000u; return; }
    if ((a & 0xFFF9u) == 0x7F11u || (a & 0xFFFCu) == 0x7F10u) { if (a & 1u) Psg_Escribe(&M->p, v); return; }
    if ((a & 0xFFE0u) == 0x7F00u) k_esc8(0xC00000u | (a & 31u), v);
}
static uint8_t zent(uint32_t p) { (void)p; return 0xFF; }
static void zsal(uint32_t p, uint8_t v) { (void)p; (void)v; }
static void une(void)
{
    K = &M->k; Z = &M->z; k_ram = M->ram;
    z80_lee = zlee; z80_escribe = zesc; z80_entra = zent; z80_sale = zsal;
    memset(z_lee, 0, sizeof z_lee);
    for (uint32_t i = 0; i < 16u; i++) z_lee[i] = M->zram + 1024u * (i & 7u);
}

/* ---- lo que ve el 68000 fuera del cartucho y la memoria ---- */
static uint32_t zlee68(uint32_t a) { return M->zbus ? zlee(a & 0x7FFFu) : 0xFFu; }
uint32_t k_lee8(uint32_t a)
{
    if (sr_n && M->sron && a - sr_a < sr_n) return M->sram[a - sr_a];
    if (a < 0xA00000u) return 0xFF;
    if (a < 0xA10000u) return zlee68(a);
    if (a < 0xA10020u) return io_lee(a);
    if ((a & 0xFFFFFEu) == 0xA11100u) return a & 1u ? 0u : M->zbus && !M->zres ? 0u : 1u;
    if (a >= 0xC00000u) { const uint32_t v = k_lee16(a & 0xFFFFFEu); return a & 1u ? v & 255u : v >> 8; }
    return 0xFF;
}
uint32_t k_lee16(uint32_t a)
{
    if (sr_n && M->sron && a - sr_a < sr_n) { const uint8_t *const p = M->sram + (a - sr_a); return (uint32_t)p[0] << 8 | p[1]; }
    if (a < 0xA00000u) return 0xFFFF;
    if (a < 0xA10000u) { const uint32_t v = zlee68(a); return v << 8 | v; }
    if (a < 0xA10020u) { const uint32_t v = io_lee(a); return v << 8 | v; }
    if (a == 0xA11100u) return M->zbus && !M->zres ? 0u : 0x100u;
    if (a >= 0xC00000u && a < 0xE00000u) switch (a >> 2 & 7u) { case 0: return vlee(); case 1: return vestado(); case 2: case 3: return vhv(); default: return 0xFFFF; }
    return 0xFFFF;
}
static void tapa(uint32_t si)                            /* en los cartuchos grandes, la memoria con pila tapa un trozo */
{
    M->sron = (uint8_t)si;
    for (uint32_t i = 0; i < sr_n >> 13 && (sr_a >> 13) + i < rom_paginas; i++) rom_tabla[(sr_a >> 13) + i] = si ? M->sram + PG * i : 0;
}
void k_esc8(uint32_t a, uint32_t v)
{
    if (sr_n && M->sron && a - sr_a < sr_n) { M->sram[a - sr_a] = (uint8_t)v; return; }
    if (a < 0xA00000u) return;
    if (a < 0xA10000u) { if (M->zbus) zesc(a & 0x7FFFu, (uint8_t)v); return; }
    if (a < 0xA10020u) { io_esc(a, v); return; }
    if (a >= 0xC00000u) { if (a & 0x10u) { if (a & 1u) Psg_Escribe(&M->p, (uint8_t)v); } else k_esc16(a & 0xFFFFFEu, v << 8 | v); return; }
    if (a == 0xA11100u) { M->zbus = v & 1u; return; }
    if (a == 0xA11200u) { const uint8_t r = !(v & 1u); if (r && !M->zres) { Z80_Reinicia(); Ym_Reinicia(&M->y); } M->zres = r; return; }
    if (a == 0xA130F1u && sr_n) tapa(v & 1u);
}
void k_esc16(uint32_t a, uint32_t v)
{
    if (sr_n && M->sron && a - sr_a < sr_n) { M->sram[a - sr_a] = (uint8_t)(v >> 8); M->sram[a - sr_a + 1u] = (uint8_t)v; return; }
    if (a >= 0xC00000u && a < 0xE00000u) switch (a >> 2 & 7u) { case 0: vdato(v); return; case 1: vorden(v); return; case 4: Psg_Escribe(&M->p, (uint8_t)v); return; default: return; }
    if (a >= 0xA10000u && a < 0xA10020u) { io_esc(a, v & 255u); return; }
    if (a == 0xA130F0u) { k_esc8(a + 1u, v & 255u); return; }
    k_esc8(a, v >> 8);
}

/* ---- una linea ---- */
#define BO 16                                            /* margen a los lados, para no recortar */
static uint8_t n_al[3];                                  /* las tejas con prioridad: del plano A, del B y de la ventana. Se apuntan al pasar y se pintan luego */
typedef struct { uint16_t e; int16_t q; uint8_t f; } Tapa; _Static_assert(sizeof(Tapa) * 48u * 3u == MD_AL, "");

#define al_ ((Tapa (*)[48])md_al)
#define APUNTA(k, e_, q_, f_) do { if (n_al[k] < 48u) { al_[k][n_al[k]].e = (uint16_t)(e_); al_[k][n_al[k]].q = (int16_t)(q_); al_[k][n_al[k]++].f = (uint8_t)(f_); } } while (0)
static inline uint32_t abre4(uint32_t v) { v = (v | v << 8) & 0x00FF00FFu; return (v | v << 4) & 0x0F0F0F0Fu; }      /* 4 medios octetos en 4 octetos */
static inline void pon4(uint8_t *d, uint32_t v, uint32_t c)
{
    if (!v) return;
    const uint32_t m = (((v + 0x0F0F0F0Fu) & 0x10101010u) >> 4) * 255u;
    P4 *const q = (P4 *)(void *)d;
    *q = m == 0xFFFFFFFFu ? v + c : (*q & ~m) | ((v + c) & m);
}
static inline void pega(uint8_t *d, const uint8_t *p, uint32_t giro, uint8_t c)      /* ocho puntos; el 0 deja lo de abajo */
{
    uint32_t w = *(const uint32_t *)(const void *)p;
    if (!w) return;
    w = giro ? __builtin_bswap32(w) : (w & 0x0F0F0F0Fu) << 4 | (w >> 4 & 0x0F0F0F0Fu);      /* el primer punto, abajo del todo */
    pon4(d, abre4(w & 0xFFFFu), X4(c)); pon4(d + 4, abre4(w >> 16), X4(c));
}
static uint32_t entre;                                   /* 1: el modo de doble linea */
static void teja(uint8_t *d, uint32_t e, uint32_t fila, uint8_t c)
{
    const uint8_t *const p = entre ? M->vram + ((e & 0x3FFu) * 64u + (e & 0x1000u ? 15u - fila : fila) * 4u) : M->vram + ((e & 0x7FFu) * 32u + (e & 0x1000u ? 7u - fila : fila) * 4u);
    pega(d, p, e & 0x800u, (uint8_t)(c + (e >> 9 & 0x30u)));
}
static void altas(uint8_t *d, uint32_t k, uint8_t *pr)
{
    for (uint32_t i = 0; i < n_al[k]; i++) { if (pr) memset(pr + BO + al_[k][i].q, 1, 8); teja(d + BO + al_[k][i].q, al_[k][i].e, al_[k][i].f, 0); }
}
/* un plano, desde x0 hasta x1: pinta las tejas sin prioridad y apunta las otras */
static void plano(uint8_t *d, uint32_t cual, uint32_t y, int x0, int x1)
{
    static const uint8_t TA[4] = { 32, 64, 32, 128 };
    const uint8_t *const r = M->r, *const v = M->vram;
    const uint32_t an = TA[r[16] & 3u], al = TA[r[16] >> 4 & 3u], base = cual ? (uint32_t)(r[4] & 7u) << 13 : (uint32_t)(r[2] & 0x38u) << 10;
    const uint32_t fh = r[11] & 3u, th = (uint32_t)(r[13] & 0x3Fu) << 10, ht = (th + (fh == 0u ? 0u : fh == 1u ? (y & 7u) * 4u : fh == 2u ? (y & ~7u) * 4u : y * 4u) + 2u * cual) & 0xFFFFu;
    const uint32_t hs = ((uint32_t)v[ht] << 8 | v[ht + 1u]) & 1023u;
    const uint32_t bits = entre ? 4u : 3u, mask = entre ? 15u : 7u, yy = entre ? y * 2u + M->impar : y;
    int x = -(int)(16u - (hs & 15u)) % 16;
    if (hs & 15u) x = (int)(hs & 15u) - 16;
    uint32_t col = (uint32_t)((x - (int)hs) >> 3);
    for (; x < x1; x += 16, col += 2u) {                 /* de dos en dos: el desplazamiento vertical va por parejas */
        if (x + 16 <= x0) continue;
        const uint32_t par = r[11] & 4u ? (uint32_t)(x < 0 ? 0 : x >> 4) : 0u;
        const uint32_t vy = yy + M->vsram[(par < 20u ? par : 19u) * 2u + cual], fila = vy & mask;
        const uint32_t f = base + (((vy >> bits) & (al - 1u)) * an) * 2u;
        for (uint32_t k = 0; k < 2u; k++) {
            const int q = x + 8 * (int)k;
            if (q + 8 <= x0 || q >= x1) continue;
            const uint32_t t = (f + ((col + k) & (an - 1u)) * 2u) & 0xFFFEu, e = (uint32_t)v[t] << 8 | v[t + 1u];
            if (e >> 15) APUNTA(cual, e, q, fila); else teja(d + BO + q, e, fila, 0);
        }
    }
}
static void ventana(uint8_t *d, uint32_t y, int x0, int x1, uint32_t h40)
{
    const uint8_t *const v = M->vram;
    const uint32_t f = ((uint32_t)(M->r[3] & (h40 ? 0x3Cu : 0x3Eu)) << 10) + (y >> 3) * (h40 ? 128u : 64u);
    for (int x = x0; x < x1; x += 8) {
        const uint32_t t = (f + ((uint32_t)x >> 3) * 2u) & 0xFFFEu, e = (uint32_t)v[t] << 8 | v[t + 1u];
        const uint32_t fi = entre ? (y & 7u) * 2u + M->impar : y & 7u;
        if (e >> 15) APUNTA(2, e, x, fi); else teja(d + BO + x, e, fi, 0);
    }
}
static uint32_t figuras(uint8_t *d, uint32_t y, int an)  /* en su propia linea, con la prioridad en el bit 6; 1: hay alguna */
{
    const uint32_t h40 = an > 256, base = (uint32_t)(M->r[5] & (h40 ? 0x7Eu : 0x7Fu)) << 9, max = h40 ? 80u : 64u;
    uint32_t i = 0, n = 0, hay = 0;
    int quedan = an, tapado = 0;
    const int yy = entre ? (int)(y * 2u + M->impar) + 256 : (int)y + 128;
    for (uint32_t k = 0; k < max; k++) {
        const uint8_t *const s = M->vram + ((base + i * 8u) & 0xFFFFu);
        const uint32_t w = (s[2] >> 2 & 3u) + 1u, h = (s[2] & 3u) + 1u, sig = s[3] & 127u;
        const int sy = (int)(((uint32_t)s[0] << 8 | s[1]) & (entre ? 1023u : 511u)), f = yy - sy;
        if (f >= 0 && f < (int)(h * (entre ? 16u : 8u))) {
            if (++n > (h40 ? 20u : 16u)) { M->demas = 1; break; }
            const uint32_t e = (uint32_t)s[4] << 8 | s[5];
            int x = (int)(((uint32_t)s[6] << 8 | s[7]) & 511u) - 128;
            if (x == -128) { if (n > 1u) tapado = 1; }
            const uint32_t alt = entre ? 16u : 8u, ff = e & 0x1000u ? h * alt - 1u - (uint32_t)f : (uint32_t)f;
            for (uint32_t c = 0; c < w && quedan > 0; c++, quedan -= 8, x += 8) {
                if (tapado || x <= -8 || x >= an) continue;
                const uint32_t t = (e & 0x7FFu) + ((e & 0x800u ? w - 1u - c : c) * h + ff / alt) * (entre ? 1u : 1u);
                const uint8_t *const p = M->vram + (entre ? (t & 0x3FFu) * 64u : (t & 0x7FFu) * 32u) + (ff & (alt - 1u)) * 4u;
                const uint32_t q = __builtin_bswap32(*(const uint32_t *)(const void *)p);
                if (!q) continue;
                uint8_t *const o = d + BO + x;
                const uint8_t cc = (uint8_t)((e >> 9 & 0x30u) | (e >> 9 & 0x40u));
                hay = 1;
                for (int b = 0; b < 8; b++) { const uint32_t v = q >> (e & 0x800u ? 4 * b : 28 - 4 * b) & 15u; if (!v) continue; if (o[b]) { M->solapa = 1; continue; } o[b] = (uint8_t)(cc | v); }
            }
            if (quedan <= 0) break;
        }
        if (!sig || sig >= max) break;
        i = sig;
    }
    return hay;
}
static void pinta(uint32_t y)
{
    static uint8_t l[320 + 2 * BO], s[320 + 2 * BO], pr[320 + 2 * BO];
    const uint8_t *const r = M->r;
    const int an = r[12] & 0x81u ? 320 : 256;
    const uint8_t fondo = r[7] & 63u;
    if ((int)y >= EH) return;
    em_w = an; usado = 1;
    uint8_t *const q = em_px + y * EW;
    if (!(r[1] & 0x40u)) { memset(q, (int)(fondo + 64u * banco), (size_t)an); return; }
    entre = (r[12] & 6u) == 6u;
    /* la ventana tapa el plano A en un trozo */
    const int wy = (r[18] & 31) * 8, wx = (r[17] & 31) * 16;
    int w0 = 0, w1 = 0;
    if (r[18] & 0x80u ? (int)y >= wy : (int)y < wy) w1 = an;
    else if (r[17] & 0x80u) { w0 = wx < an ? wx : an; w1 = an; } else w1 = wx < an ? wx : an;
    const int a0 = w0 == 0 ? w1 : 0, a1 = w0 == 0 ? an : w0;
    uint8_t *const sp = sombras ? pr : 0;
    memset(l, fondo, sizeof l); memset(s, 0, sizeof s);
    if (sombras) memset(pr, 0, sizeof pr);
    const uint32_t hs = figuras(s, y, an);
    n_al[0] = n_al[1] = n_al[2] = 0;
#define PLANO_A(p) do { if (a1 > a0 && (!(p) || n_al[0])) { \
        if (w1 > w0) { static uint8_t t[320 + 2 * BO]; memset(t, 0, sizeof t); if (p) altas(t, 0, sp); else plano(t, 0, y, a0, a1); for (int i = a0; i < a1; i += 8) if (((const P4 *)(const void *)(t + BO + i))[0] | ((const P4 *)(const void *)(t + BO + i))[1]) for (int k = i; k < i + 8; k++) if (t[BO + k]) l[BO + k] = t[BO + k]; } \
        else if (p) altas(l, 0, sp); else plano(l, 0, y, 0, an); } if (w1 > w0) { if (p) altas(l, 2, sp); else ventana(l, y, w0, w1, an > 256); } } while (0)
    plano(l, 1, y, 0, an);
    PLANO_A(0);
    if (!sombras) {
        if (hs) for (int i = BO; i < an + BO; i += 4) if (*(const P4 *)(const void *)(s + i)) for (int k = i; k < i + 4; k++) if (s[k] && !(s[k] & 64u)) l[k] = s[k];
        altas(l, 1, sp);
        if (n_al[0] | n_al[2]) PLANO_A(1);
        if (hs) for (int i = BO; i < an + BO; i += 4) if (*(const P4 *)(const void *)(s + i) & X4(64)) for (int k = i; k < i + 4; k++) if (s[k] & 64u) l[k] = s[k] & 63u;
        const uint32_t b = banco * 64u;
        if (b) for (int i = 0; i < an; i += 4) *(P4 *)(void *)(q + i) = *(const P4 *)(const void *)(l + BO + i) + X4(b); else Copia(q, l + BO, (uint32_t)an);
    } else {
        static uint8_t alt[320 + 2 * BO];                /* donde hay algo de los planos altos */
        memset(alt, 0, sizeof alt);
        altas(alt, 1, sp);
        if (n_al[0] | n_al[2]) { uint8_t *const t = l; static uint8_t g[320 + 2 * BO]; memcpy(g, l, sizeof g); memset(l, 0, sizeof l); PLANO_A(1); for (int i = BO; i < an + BO; i++) if (t[i]) alt[i] = t[i]; memcpy(l, g, sizeof g); }
        for (int i = 0; i < an; i++) {
            const uint32_t f = s[BO + i], a = alt[BO + i], c = f & 63u;
            uint32_t v = a ? a : l[BO + i], luz = pr[BO + i] ? 0u : 1u;
            if (f && ((f & 64u) || !a)) {
                if (c == 62u) luz = luz ? 0u : 2u; else if (c == 63u) luz = 1u;
                else { v = c; if ((f & 64u) || (c & 15u) == 14u) luz = 0u; }
            }
            q[i] = (uint8_t)(v + 64u * luz);
        }
    }
    if (r[0] & 0x20u) memset(q, (int)(fondo + (sombras ? 0u : 64u * banco)), 8);
#undef PLANO_A
}

/* ---- un cuadro ---- */
static void sonido(void)
{
    Ym_Linea(&M->y, 868);                                /* 488 / 144 x 256 */
    M->ac += 488 * (int32_t)AU_HZ;
    while (M->ac >= 7670454) {
        M->ac -= 7670454;
        const int32_t v = Ym_Muestra(&M->y) * 2 + Psg_Muestra(&M->p, 28);
        M->lp += (v - M->lp) * 3 / 4;
        M->hp += ((M->lp << 8) - M->hp) >> 8;
        Au(M->lp - (M->hp >> 8));
    }
}
static void corre(int32_t n, int32_t nz) { M68_Corre(n); if (!M->zbus && !M->zres) Z80_Corre(nz); }
static void cuadro(void)
{
    const int total = em_ntsc ? 262 : 313;
    alto = M->r[1] & 8u ? 240 : 224;
    em_h = alto;
    if (banco) colores();
    usado = 0;
    M->impar = (M->r[12] & 2u) ? !M->impar : 0;
    M->hc = M->r[10];
    M->vbl = 0;
    for (int l = 0; l < total; l++) {
        M->linea = (int16_t)l;
        M->ini = K->cic + 488;
        if (!(l % 24)) M->seis_n[0] = M->seis_n[1] = 0;
        if (l < alto) {
            if (em_pinta) pinta((uint32_t)l);
            if (--M->hc < 0) { M->hc = M->r[10]; M->hint = 1; irq(); }
            corre(488, 228);
        } else if (l == alto) {
            M->vbl = 1;
            corre(40, 18);
            M->vint = 1; irq(); Z->irq = 1;
            corre(448, 210);
            Z->irq = 0;
        } else { if (l == total - 1) M->vbl = 0; corre(488, 228); }
        sonido();
    }
}
static void arranca(void)
{
    memset(M, 0, sizeof *M);
    une();
    const uint8_t *const c = Pg(0);
    int e = em_region;
    if (!e) {                                            /* la que diga el cartucho; primero America, luego Japon */
        int j = 0, u = 0, x = 0;
        for (uint32_t i = 0x1F0; i < 0x1F3u; i++) { j |= c[i] == 'J'; u |= c[i] == 'U'; x |= c[i] == 'E'; }
        if (c[0x1F0] >= '0' && c[0x1F0] <= '9') { const int v = c[0x1F0] - '0'; j |= v & 1; u |= v >> 2 & 1; x |= v >> 3; }
        e = u ? 1 : j ? 2 : x ? 3 : 1;
    }
    region = e == 1 ? 0xA0 : e == 2 ? 0x20 : 0xE0;
    em_ntsc = e != 3; em_fps100 = em_ntsc ? 5992 : 4970;
    Z80_Reinicia(); Psg_Reinicia(&M->p); Ym_Reinicia(&M->y);
    M->zres = 1; M->zbus = 0;
    for (uint32_t i = 1; i < 4u; i++) M->io[i] = 0x7F;
    M->r[15] = 2; M->r[10] = 255; M->r[12] = 0x81;
    sombras = 0; alto = 224; em_w = 320; em_h = 224;
    if (sr_n) tapa(rom_tam <= sr_a);
    colores();
    M68_Reinicia();
}
static int carga(const uint8_t *c, uint32_t n)
{
    rom_salta = (rom_tam & 0x3FFFu) == 512u ? 512u : 0u;
    rom_tam -= rom_salta;
    rom_smd = rom_salta && n > 10u && c[8] == 0xAA && c[9] == 0xBB;
    if (rom_tam < 1024u || rom_tam > 4096u * 1024u) return 0;
    rom_tam &= ~1u;
    uint8_t cab[512];
    if (!Rom_Trozo(0, cab, sizeof cab)) return 0;
    sr_n = 0;
    if (cab[0x1B0] == 'R' && cab[0x1B1] == 'A' && (cab[0x1B2] & 0x40u)) {
        const uint32_t a = ((uint32_t)cab[0x1B4] << 24 | (uint32_t)cab[0x1B5] << 16 | (uint32_t)cab[0x1B6] << 8 | cab[0x1B7]) & ~1u, b = (uint32_t)cab[0x1B8] << 24 | (uint32_t)cab[0x1B9] << 16 | (uint32_t)cab[0x1BA] << 8 | cab[0x1BB];
        if (a >= 0x200000u && b > a && b < 0x400000u) { sr_a = a & ~8191u; sr_n = (b - sr_a + 8192u) & ~8191u; if (sr_n > 65536u) sr_n = 65536u; }
    }
    cabe = sizeof *M + sr_n;
    M = Ar_Pide(cabe);
    if (!M || !Rom_Prepara()) return 0;
    if (sr_n) memset(M->sram, 0xFF, sr_n);
    arranca();
    return 1;
}
static void rehace(void) { une(); if (sr_n) tapa(M->sron); sombras = (M->r[12] & 8u) != 0u; colores(); }
static void *estado(uint32_t *n) { *n = cabe; return M; }
static void *con_pila(uint32_t *n) { *n = sr_n; return M->sram; }
const Maquina m_md = { "MEGA DRIVE", carga, arranca, cuadro, rehace, estado, con_pila };
