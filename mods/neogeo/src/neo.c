/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - la consola de cartuchos .NEO: memoria, dibujos, capa fija, colores y sonido (un Z80 y el YM2610, en ym2610.c). Sin BIOS: lo que los juegos piden a la BIOS se hace
 * aqui (entradas, empezar y volver) o vuelve sin hacer nada. El 68000 es el de EMULA. Todo el cartucho se lee de la tarjeta por paginas. */
#pragma GCC optimize("O2")
#include "../../emula/src/emu.h"
#include "../../emula/src/m68k.h"
#include "../../emula/src/z80.h"
#include "ym2610.h"
#include "ic705.h"
#define TROZO 18182                                      /* 1/11 de cuadro: 24 lineas. A trozos grandes, las esperas se saltan enteras */
typedef struct {
    M68 k; uint8_t ram[65536]; uint16_t vram[0x8800], pal[2][4096];
    uint16_t dir, mod; uint32_t banco, pb, linea, fase, antes, salta, anima, cuenta, vel;
    Z80 z; Ym2610 y; uint8_t zram[2048], manda, dice, pend, deja, zb[4]; int32_t zt, lp, hp; uint32_t ac;
    uint16_t azar, cuantos, pide, cram[4096];           /* los chips de algunos cartuchos: ver chip */
} Est;
static Est *E;
uint32_t neo_pag[4], neo_esp = 0x300000u;
static uint32_t cab_p, cab_s, cab_m, off_s, off_m, off_c, n_dib;      /* tamanos y sitios en el archivo, sin la cabecera */
/* ---- colores: 4096 en la consola; en pantalla caben 191 a la vez, que se reparten segun hacen falta ---- */
#define N_COL 191u
static uint8_t *lut, *cmap;                              /* lut: [256][16] -> color de pantalla. cmap: color de 12 bits -> el suyo, o 0 */
static uint8_t vieja[256]; static uint32_t ncol, lleno;
static uint32_t rgb(uint32_t v) { const uint32_t r = (v >> 7 & 30u) | (v >> 14 & 1u), g = (v >> 3 & 30u) | (v >> 13 & 1u), b = (v << 1 & 30u) | (v >> 12 & 1u); return (r << 3 | r >> 2) << 16 | (g << 3 | g >> 2) << 8 | (b << 3 | b >> 2); }
static uint32_t color(uint32_t v)
{
    const uint32_t k = v & 0xFFFu;                       /* los cuatro bits altos de cada uno */
    if (cmap[k]) return cmap[k];
    const uint32_t c = rgb(v);
    if (ncol < N_COL) { em_pal[ncol + 1u] = c; em_pal_n++; return cmap[k] = (uint8_t)++ncol; }
    lleno = 1;
    uint32_t m = 1, d = ~0u;
    for (uint32_t i = 1; i <= N_COL; i++) {
        const int32_t r = (int32_t)(em_pal[i] >> 16) - (int32_t)(c >> 16), g = (int32_t)(em_pal[i] >> 8 & 255u) - (int32_t)(c >> 8 & 255u), b = (int32_t)(em_pal[i] & 255u) - (int32_t)(c & 255u);
        const uint32_t e = (uint32_t)(2 * r * r + 4 * g * g + b * b);
        if (e < d) { d = e; m = i; }
    }
    return cmap[k] = (uint8_t)m;
}
static const uint8_t *tabla(uint32_t c)
{
    uint8_t *const l = lut + c * 16u;
    if (vieja[c]) { vieja[c] = 0; const uint16_t *const p = E->pal[E->pb] + c * 16u; for (uint32_t i = 1; i < 16u; i++) l[i] = (uint8_t)color(p[i]); }
    return l;
}
static void de_nuevo(void) { memset(cmap, 0, 4096); memset(vieja, 1, sizeof vieja); ncol = 0; lleno = 0; }

/* ---- el sonido: el Z80 tiene su programa en el cartucho, por ventanas, y habla con el 68000 por un octeto en cada sentido ---- */
static uint32_t v_pag[8]; static const uint8_t *v_pun[8]; static uint32_t v_n;
static void ventana(uint32_t kb, uint32_t n, uint32_t a)      /* n KB desde a, dentro del programa */
{
    for (uint32_t i = 0; i < n; i++, a += 1024u) {
        const uint32_t o = off_m + a % cab_m, q = o / PG;
        const uint8_t *p = rom_tabla[q]; if (!p) p = Pg(q);
        z_lee[kb + i] = (uint8_t *)(uintptr_t)(p + o % PG);
        if (!(i & 7u) && v_n < 8u) { v_pag[v_n] = q; v_pun[v_n++] = p; }
    }
}
static void ventanas(void)
{
    v_n = 0;
    ventana(0, 32, 0);
    ventana(32, 16, (uint32_t)E->zb[3] << 14); ventana(48, 8, (uint32_t)E->zb[2] << 13); ventana(56, 4, (uint32_t)E->zb[1] << 12); ventana(60, 2, (uint32_t)E->zb[0] << 11);
    z_lee[62] = E->zram; z_lee[63] = E->zram + 1024;
}
static uint8_t zlee(uint32_t a) { (void)a; return 0xFF; }
static void zesc(uint32_t a, uint8_t v) { if (a >= 0xF800u && E->zram[a & 2047u] != v) { E->zram[a & 2047u] = v; z_sucio = 1; } }
static uint8_t zent(uint32_t p)
{
    const uint32_t b = p & 15u;
    if (!b) { if (E->pend) z_sucio = 1; E->pend = 0; return E->manda; }
    if (b >= 4u && b < 8u) return Yo_Lee(&E->y, b & 3u);
    if (b >= 8u && b < 12u) { const uint8_t n = (uint8_t)(p >> 8); if (E->zb[b - 8u] != n) { E->zb[b - 8u] = n; ventanas(); z_sucio = 1; } }
    return 0;
}
static void zsal(uint32_t p, uint8_t v)
{
    const uint32_t b = p & 15u;
    z_sucio = 1;
    if (!b) E->pend = 0;
    else if (b >= 4u && b < 8u) { Yo_Escribe(&E->y, b & 3u, v); Z->irq = (E->y.fm.est & 3u) != 0u; }
    else if (b == 8u) { const uint8_t d = !(p & 16u); if (d && !E->deja && E->pend) Z->nmi = 1; E->deja = d; }
    else if (b == 12u) E->dice = v;
}
#define ZT 1512                                          /* un paso: 504 ciclos del Z80, 7 muestras del chip */
RAPIDO static void suena(int32_t hasta)                  /* pone el sonido al dia: hasta, en ciclos del 68000 de este trozo */
{
    if (!cab_m || E->zt + ZT > hasta) return;
    for (uint32_t i = 0; i < v_n; i++) if (rom_tabla[v_pag[i]] != v_pun[i]) { ventanas(); break; }      /* alguna pagina se ha apartado */
    while (E->zt + ZT <= hasta) {
        const int32_t m = E->zt + 3 * ZT <= hasta ? 3 : 1;      /* de tres en tres, las esperas se saltan mejor */
        E->zt += m * ZT;
        Z80_Corre(504 * m);
        Ym_Linea(&E->y.fm, m * 7 * 256);
        Z->irq = (E->y.fm.est & 3u) != 0u;
        E->ac += (uint32_t)m * 66962u;                                 /* 8000 x 1512 / (59,19 x 200002), de 65536 */
        while (E->ac >= 65536u) {
            E->ac -= 65536u;
            if (em_mudo) continue;
            const int32_t v = Yo_Muestra(&E->y) * 3 / 4;
            E->lp += (v - E->lp) * 3 / 4;
            E->hp += ((E->lp << 8) - E->hp) >> 8;
            Au(E->lp - (E->hp >> 8));
        }
    }
}
static int32_t van(void) { const int32_t c = TROZO - K->cic; return c < 0 ? 0 : c > TROZO ? TROZO : c; }      /* ciclos de este trozo ya hechos */
static void orden(uint8_t v)                             /* el 68000 manda algo: interrumpe al Z80 */
{
    suena(van());
    if (E->pend) suena(E->zt + 3 * ZT);                  /* la anterior aun no la ha leido */
    E->manda = v; E->pend = 1; if (E->deja) Z->nmi = 1;
}
static void suena_nuevo(void)
{
    memset(E->zram, 0, sizeof E->zram); memset(E->zb, 0, sizeof E->zb); E->zb[3] = 2; E->zb[2] = 6; E->zb[1] = 14; E->zb[0] = 30;      /* de entrada, seguidas */
    E->manda = E->dice = E->pend = E->deja = 0;
    Z80_Reinicia(); Yo_Reinicia(&E->y);
}

/* ---- lo que ve el 68000 fuera del cartucho y de su memoria ---- */
static uint32_t mando(uint32_t b)
{
    return (b & B_ARR ? 1u : 0) | (b & B_ABA ? 2u : 0) | (b & B_IZQ ? 4u : 0) | (b & B_DER ? 8u : 0) | (b & B_A ? 16u : 0) | (b & B_B ? 32u : 0) | (b & B_C ? 64u : 0) | (b & B_X ? 128u : 0);
}
#define R8(a) E->ram[(a) & 0xFFFFu]
static void entradas(void)                               /* SYSTEM_IO: lo que la BIOS deja escrito en cada cuadro */
{
    const uint32_t p = mando(em_botones), a = R8(0xFD96), c = p & ~a, s = (em_botones & B_START ? 1u : 0) | (em_botones & B_SEL ? 2u : 0) | (em_bot2 & B_START ? 4u : 0) | (em_bot2 & B_SEL ? 8u : 0), sc = s & ~(uint32_t)R8(0xFDAC);
    R8(0xFD94) = 1; R8(0xFD95) = (uint8_t)a; R8(0xFD96) = (uint8_t)p; R8(0xFD97) = (uint8_t)c;
    if (c) { R8(0xFD98) = (uint8_t)c; R8(0xFD99) = 16; } else if (p && !--R8(0xFD99)) { R8(0xFD98) = (uint8_t)p; R8(0xFD99) = 8; } else R8(0xFD98) = 0;
    const uint32_t p2 = mando(em_bot2), a2 = R8(0xFD9C); /* el jugador 2: lo mismo, seis mas alla */
    R8(0xFD9A) = 1; R8(0xFD9B) = (uint8_t)a2; R8(0xFD9C) = (uint8_t)p2; R8(0xFD9D) = (uint8_t)(p2 & ~a2);
    if (p2 & ~a2) { R8(0xFD9E) = (uint8_t)(p2 & ~a2); R8(0xFD9F) = 16; } else if (p2 && !--R8(0xFD9F)) { R8(0xFD9E) = (uint8_t)p2; R8(0xFD9F) = 8; } else R8(0xFD9E) = 0;
    R8(0xFDAC) = (uint8_t)s; R8(0xFDAD) = (uint8_t)sc;
    E->salta = 0;
    if ((sc & 5u) && ((sc & 4u) || R8(0xFDAF) != 2u)) { R8(0xFDB4) = (uint8_t)((sc & 1u) | (sc >> 1 & 2u)); E->salta = 1; }      /* PLAYER_START */
}
static void letras_fuera(void)                           /* FIX_CLEAR: la capa fija, vacia; los bordes, con su dibujo negro */
{
    for (uint32_t i = 0; i < 1280u; i++) E->vram[0x7000u + i] = i < 32u || i >= 1248u ? 0x120u : 0xFFu;
}
static void dibujos_fuera(void) { for (uint32_t s = 0; s < 512u; s++) { E->vram[0x8000u + s] = 0xFFF; E->vram[0x8200u + s] = E->vram[0x8400u + s] = 0; } }      /* LSP_1ST */
static uint32_t chip_lee(uint32_t a);
static int chip_esc(uint32_t a, uint32_t v, uint32_t mk);
uint32_t k_lee16(uint32_t a)
{
    if (a < 0x300000u) return chip_lee(a);
    if (a >= 0xC00000u && a < 0xD00000u) {
        a &= 0x1FFFEu;
        if (a >= 0x1000u) return (a * 40503u >> 5 ^ a * 7u) & 0xFFFFu;      /* algun juego saca de la BIOS numeros al azar */
        if (a == 0x438u || a == 0x43Eu) { K->irq = 0; return 0x4E73u; }      /* SYSTEM_INT: vuelve */
        if (a == 0x444u) return 0x60FEu;                 /* SYSTEM_RETURN: aqui se queda; lo ve cuadro() */
        if (a == 0x44Au) { entradas(); return E->salta ? 0x4EF9u : 0x4E75u; }
        if (a == 0x4C2u) letras_fuera();
        if (a == 0x4C8u) dibujos_fuera();
        if (a == 0x44Cu) return 0;
        if (a == 0x44Eu) return 0x0128u;
        return 0x4E75u;
    }
    if (a >= 0x400000u && a < 0x800000u) return E->pal[E->pb][a >> 1 & 4095u];
    if (a >= 0x3C0000u && a < 0x3E0000u) {
        a &= 6u;
        const int32_t h = K->cic < 0 ? 0 : K->cic > TROZO ? TROZO : K->cic;
        return a == 6u ? ((E->linea + (uint32_t)(TROZO - h) / 758u + 0xF8u) << 7 & 0xFF80u) | (E->anima & 7u) : a == 4u ? E->mod : E->vram[E->dir % 0x8800u];
    }
    if (a >= 0x300000u && a < 0x320000u) return (~mando(em_botones) & 255u) << 8 | 0xFFu;
    if (a >= 0x340000u && a < 0x360000u) return (~mando(em_bot2) & 255u) << 8 | 0xFFu;
    if (a >= 0x320000u && a < 0x340000u) { if (!cab_m) return 0x803Fu; suena(van()); return (uint32_t)E->dice << 8 | 0x3Fu; }
    if (a >= 0x380000u && a < 0x3A0000u) return (0x7Fu & ~((em_botones & B_START ? 1u : 0) | (em_botones & B_SEL ? 2u : 0) | (em_bot2 & B_START ? 4u : 0) | (em_bot2 & B_SEL ? 8u : 0))) << 8 | 0xFFu;      /* el bit 7 a cero: es la consola de casa, no la de los bares */
    return 0xFFFFu;
}
uint32_t k_lee8(uint32_t a) { const uint32_t v = k_lee16(a & ~1u); return a & 1u ? v & 255u : v >> 8; }
/* ---- los chips de los cartuchos grandes: cambian el banco a su manera y contestan a unas preguntas. Que hace cada uno, de la documentacion de MAME (BSD-3).
 * Los .NEO traen el programa ya claro: aqui no se descifra nada ---- */
enum { SIN, SLUGX, KOF98, GAROU, SLUG3, PVC };
static uint32_t chip, fijas;                             /* fijas: como se eligen los bancos de letras, si hay mas de uno */
static const uint8_t G_B[55] = { 0, 32, 64, 96, 80, 112, 90, 122, 94, 126, 128, 160, 132, 164, 136, 168, 147, 179, 148, 180, 149, 181, 150, 182, 151, 183, 152, 184, 153, 185, 154, 186,
    139, 171, 140, 172, 141, 173, 142, 174, 143, 175, 144, 176, 145, 177, 146, 178, 186, 187, 188, 189, 190, 191, 192 };      /* x 8000 */
static const uint8_t S_B[49] = { 0, 2, 4, 6, 7, 9, 11, 13, 14, 15, 18, 19, 20, 21, 24, 25, 26, 27, 30, 31, 32, 33, 36, 37, 38, 39, 42, 43, 44, 45, 48, 49, 50, 51, 54, 55, 56, 57, 60, 61,
    64, 65, 68, 69, 70, 71, 74, 75, 76 };                /* x 10000 */
#define BIT(v, n, a) (((v) >> (n) & 1u) << (a))
static void banco(uint32_t octetos) { E->banco = octetos / PG; neo_pag[0] = 0; neo_pag[2] = E->banco; }
static void elige(uint32_t v) { const uint32_t n = cab_p > 0x100000u ? (cab_p - 1u) >> 20 : 0u; banco(n ? (1u + v % n) << 20 : 0u); }
static void que_chip(uint32_t ngh)
{
    chip = ngh == 0x250u ? SLUGX : ngh == 0x242u ? KOF98 : ngh == 0x253u && cab_p >= 0x900000u ? GAROU : ngh == 0x256u && cab_p >= 0x900000u ? SLUG3 : ngh == 0x268u || ngh == 0x269u || ngh == 0x271u ? PVC : SIN;
    neo_esp = chip == PVC || chip == GAROU || chip == SLUG3 ? 0x2FE000u : chip == SLUGX ? 0x2FFFE0u : 0x300000u;
    fijas = cab_s <= 0x20000u ? 0u : ngh == 0x257u || ngh == 0x269u || ngh == 0x271u ? 2u : 1u;
}
static uint32_t rom8(uint32_t a) { const uint8_t *p = rom_tabla[a / PG]; if (!p) p = Pg(a / PG); return p[(a % PG) ^ 1u]; }
static uint32_t chip_lee(uint32_t a)
{
    if (chip == PVC) return E->cram[a >> 1 & 4095u];
    if (chip == SLUGX && a < 0x2FFFF0u) {
        const uint32_t n = E->pide == 1u ? E->cuantos++ : ((uint32_t)R8(0xF00A) << 8 | R8(0xF00B)) - 1u;
        return E->pide == 1u || E->pide == 0xFFFu ? rom8(0xDEDD2u + (n >> 3 & 0xFFFu)) >> (~n & 7u) & 1u : 0u;
    }
    if (a == 0x2FE446u && chip != SLUGX) return 0x9A37u;
    if (chip == SLUGX) {} else if (chip == GAROU ? a == 0x2FFFCCu || a == 0x2FFFF0u : a == 0x2FFFF8u || a == 0x2FFFFAu) {
        const uint32_t v = E->azar;
        E->azar = (uint16_t)(v << 1 | ((v >> 2 ^ v >> 3 ^ v >> 5 ^ v >> 6 ^ v >> 7 ^ v >> 11 ^ v >> 12 ^ v >> 15) & 1u));
        return v;
    }
    const uint32_t o = neo_pag[2] * PG + (a & 0xFFFFEu); return rom8(o) << 8 | rom8(o + 1u);
}
static int chip_esc(uint32_t a, uint32_t v, uint32_t mk) /* 1: era para el */
{
    if (chip == PVC && a >= 0x2FE000u) {
        uint16_t *const r = E->cram; const uint32_t i = a >> 1 & 4095u;
        r[i] = (uint16_t)((r[i] & ~mk) | (v & mk));
        if (i == 0xFF0u) { const uint32_t p = r[i]; r[0xFF1] = (uint16_t)(((p & 0xF0u) >> 3 | (p >> 13 & 1u)) << 8 | (p & 15u) << 1 | (p >> 12 & 1u)); r[0xFF2] = (uint16_t)((p >> 15) << 8 | (p & 0xF00u) >> 7 | (p >> 14 & 1u)); }
        else if (i == 0xFF4u || i == 0xFF5u) { const uint32_t g = r[0xFF4], s = r[0xFF5]; r[0xFF6] = (uint16_t)((g & 0x1Eu) >> 1 | (g & 0x1E00u) >> 5 | (s & 0x1Eu) << 7 | (g & 1u) << 12 | (g & 0x100u) << 5 | (s & 1u) << 14 | (s & 0x100u) << 7); }
        else if (i >= 0xFF8u) { banco((((uint32_t)r[0xFF8] >> 8 | (uint32_t)r[0xFF9] << 8) + 0x100000u) & 0xFFFFFFu); r[0xFF8] = (uint16_t)((r[0xFF8] & 0xFE00u) | 0xA0u); r[0xFF9] &= 0x7FFFu; }
        return 1;
    }
    if (chip == SLUGX && a >= 0x2FFFE0u && a < 0x2FFFF0u) {
        const uint32_t i = a & 14u;
        if (i == 0u) E->pide = 0; else if (i == 2u || i == 4u) E->pide |= (uint16_t)v; else if (i == 10u) E->pide = E->cuantos = 0;
        return 1;
    }
    if (chip == GAROU && a == 0x2FFFC0u) { const uint32_t n = BIT(v, 5, 0) | BIT(v, 9, 1) | BIT(v, 7, 2) | BIT(v, 6, 3) | BIT(v, 14, 4) | BIT(v, 12, 5); if (n < 55u) banco(0x100000u + (uint32_t)G_B[n] * 0x8000u); return 1; }
    if (chip == SLUG3 && a == 0x2FFFE4u) { const uint32_t n = BIT(v, 14, 0) | BIT(v, 12, 1) | BIT(v, 15, 2) | BIT(v, 6, 3) | BIT(v, 3, 4) | BIT(v, 9, 5); if (n < 49u) banco(0x100000u + ((uint32_t)S_B[n] << 16)); return 1; }
    if (chip == KOF98 && a == 0x20AAAAu) {               /* pregunta por la cabecera: se cambia en la pagina ya leida; al volver a leerla sale la buena */
        const uint8_t *p = rom_tabla[0]; if (!p) p = Pg(0);
        uint16_t *const q = (uint16_t *)(void *)(uintptr_t)(p + 0x100);
        if (v == 0x90u) { q[0] = 0xC2; q[1] = 0xFD; } else if (v == 0xF0u) { q[0] = 0x4E45; q[1] = 0x4F2D; }
        return 1;
    }
    return a < 0x2FFFF0u || chip == GAROU || chip == SLUG3;
}
void k_esc16(uint32_t a, uint32_t v)
{
    if (a >= 0x200000u && a < 0x300000u && chip_esc(a, v, 0xFFFFu)) return;
    if (a >= 0x400000u && a < 0x800000u) {
        uint16_t *const p = &E->pal[E->pb][a >> 1 & 4095u];
        if (*p != v) { *p = (uint16_t)v; vieja[a >> 5 & 255u] = 1; }
    } else if (a >= 0x3C0000u && a < 0x3E0000u) switch (a & 14u) {
        case 0: E->dir = (uint16_t)v; break;
        case 2: E->vram[E->dir % 0x8800u] = (uint16_t)v; E->dir = (uint16_t)((E->dir & 0x8000u) | ((uint32_t)(E->dir + E->mod) & 0x7FFFu)); break;
        case 4: E->mod = (uint16_t)v; break;
        case 6: E->vel = v; break;
        case 12: K->irq = 0; break;
        default: break;
    } else if (a >= 0x320000u && a < 0x340000u) orden((uint8_t)(v >> 8));
    else if (a >= 0x2FFFF0u && a < 0x300000u) elige(v & 7u);
    else if (a >> 16 == 0x3Au) { const uint32_t b = E->pb; if ((a & 0x1Eu) == 0x0Eu) E->pb = 1; if ((a & 0x1Eu) == 0x1Eu) E->pb = 0; if (b != E->pb) memset(vieja, 1, sizeof vieja); }
}
void k_esc8(uint32_t a, uint32_t v) { if (chip == PVC && a >= 0x2FE000u && a < 0x300000u) { chip_esc(a & ~1u, v << 8 | v, a & 1u ? 255u : 0xFF00u); return; } if (a >= 0x2FFFF0u && a < 0x3E0000u) k_esc16(a & ~1u, v << 8 | v); }
void k_atiende(uint32_t n) { (void)n; }
/* ---- los dibujos ---- */
static const uint8_t *dib(uint32_t a) { const uint8_t *p = rom_tabla[a / PG]; if (!p) p = Pg(a / PG); return p + a % PG; }
#define Q4(T, p, k) (T[p >> (k) & 15u] | T[p >> (16u + (k)) & 15u] << 1 | T[p >> (8u + (k)) & 15u] << 2 | T[p >> (24u + (k)) & 15u] << 3)
static uint8_t enc[17][16];                              /* al encoger a h, que linea o columna de las 16 toca: sin dividir, que esta CPU no sabe */
RAPIDO static void banda(uint32_t s, int32_t x, int32_t y, uint32_t alto, uint32_t zx, uint32_t zy)
{
    const uint16_t *const m = E->vram + s * 64u; const int32_t w = (int32_t)zx + 1, entera = w == 16 && x >= 0 && x <= 304;
    const uint32_t lin = alto > 32u ? 512u : alto * 16u;  /* el alto son lineas de pantalla: al encoger caben mas cuadros en ellas */
    for (uint32_t t = 0; ; t++) {
        uint32_t o = t * (zy + 1u) / 16u; const int32_t h = (int32_t)((t + 1u) * (zy + 1u) / 16u - o);
        if (alto <= 32u && t >= 16u) { if (t >= 32u) break; o += 511u - zy - (zy + 1u); }      /* la mitad de abajo cuelga del final */
        if (o >= lin) break;
        const int32_t y0 = (y + (int32_t)o) & 511;
        if (!h || (y0 >= 224 && y0 + h <= 512)) continue;
        const uint32_t tt = (t & 31u) * 2u, at = m[tt + 1u]; uint32_t c = m[tt] | (at & 0xF0u) << 12;
        if (!(E->vel & 8u)) { if (at & 8u) c = (c & ~7u) | (E->anima & 7u); else if (at & 4u) c = (c & ~3u) | (E->anima & 3u); }
        if (c >= n_dib) continue;
        const uint8_t *const d = dib(off_c + c * 128u), *const l = tabla(at >> 8);
        const uint32_t esp = at & 1u, j = esp ? 4u : 0u; const uint32_t *const T = esp ? N4 : N4 + 16;
        for (int32_t f = 0; f < h; f++) {
            const int32_t yy = (y0 + f) & 511; if (yy >= 224 || o + (uint32_t)f >= lin) continue;
            uint32_t r = h == 16 ? (uint32_t)f : enc[h][f]; if (at & 2u) r = 15u - r;
            const uint32_t iz = *(const uint32_t *)(const void *)(d + 64u + r * 4u), de = *(const uint32_t *)(const void *)(d + r * 4u);
            if (!(iz | de)) continue;
            const uint32_t a = esp ? de : iz, b = esp ? iz : de;
            uint8_t *q = em_px + yy * EW + x;
            if (entera) {
                #define CUATRO(w4, k) do { const uint32_t p = Q4(T, w4, k); if (p) { const uint32_t n = ((p + 0x7F7F7F7Fu) & 0x80808080u) >> 7, v = l[p & 15u] | (uint32_t)l[p >> 8 & 15u] << 8 | (uint32_t)l[p >> 16 & 15u] << 16 | (uint32_t)l[p >> 24] << 24; \
                    if (n == 0x01010101u) *(P4 *)(void *)q = v; else { const uint32_t mk = n * 255u; *(P4 *)(void *)q = (*(P4 *)(void *)q & ~mk) | (v & mk); } } q += 4; } while (0)
                if (a) { CUATRO(a, j); CUATRO(a, 4u - j); } else q += 8;
                if (b) { CUATRO(b, j); CUATRO(b, 4u - j); }
            } else {
                const uint32_t v[4] = { Q4(T, a, j), Q4(T, a, 4u - j), Q4(T, b, j), Q4(T, b, 4u - j) };
                for (int32_t k = 0; k < w; k++) { const uint32_t i = enc[w][k], p = v[i >> 2] >> (i & 3u) * 8u & 15u; if (p && x + k >= 0 && x + k < EW) q[k] = l[p]; }
            }
        }
    }
}
RAPIDO static void fija(void)                            /* letras y marcadores: 40 x 28, de 8 x 8 */
{
    static const uint8_t O[4] = { 16, 24, 0, 8 };
    uint8_t bl[34];                                      /* con mas de 128 KB de letras, el banco de cada fila esta escrito en la misma capa */
    if (fijas == 1u) for (uint32_t y = 0, k = 0, b = 0; y < 32u; k += 2u) {
        if (E->vram[0x7500u + k] == 0x200u && (E->vram[0x7580u + k] & 0xFF00u) == 0xFF00u) { b = E->vram[0x7580u + k] & 3u; bl[y++] = (uint8_t)b; }
        bl[y++] = (uint8_t)b;
    }
    for (uint32_t c = 0; c < 40u; c++) for (uint32_t f = 0; f < 28u; f++) {
        const uint32_t v = E->vram[0x7000u + c * 32u + f + 2u], n = ((v & 0xFFFu) + (fijas == 1u ? (bl[f] ^ 3u) << 12 : fijas == 2u ? ((E->vram[0x7500u + ((f + 1u) & 31u) + 32u * (c / 6u)] >> (5u - c % 6u) * 2u & 3u) ^ 3u) << 12 : 0u)) * 32u;
        if (n >= cab_s) continue;
        const uint8_t *const d = dib(off_s + n); const uint32_t *const q = (const uint32_t *)(const void *)d;
        if (!(q[0] | q[1] | q[2] | q[3] | q[4] | q[5] | q[6] | q[7])) continue;
        const uint8_t *const l = tabla(v >> 12);
        for (uint32_t y = 0; y < 8u; y++) { uint8_t *o = em_px + (f * 8u + y) * EW + c * 8u; for (uint32_t k = 0; k < 4u; k++, o += 2) { const uint32_t b = d[O[k] + y]; if (b & 15u) o[0] = l[b & 15u]; if (b >> 4) o[1] = l[b >> 4]; } }
    }
}
static void dibuja(void)
{
    if (lleno) de_nuevo();                               /* han pasado muchos colores: se reparten otra vez, solo entre los que se ven */
    memset(em_px, (int)color(E->pal[E->pb][4095]), EW * 224);
    int32_t x = 0, y = 0; uint32_t al = 0, zy = 255;
    for (uint32_t s = 1; s < 381u; s++) {
        const uint32_t z = E->vram[0x8000u + s], c = E->vram[0x8200u + s];
        if (c & 0x40u) x += (int32_t)(E->vram[0x8000u + s - 1u] >> 8 & 15u) + 1; else { x = E->vram[0x8400u + s] >> 7; y = 496 - (int32_t)(c >> 7); al = c & 63u; zy = z & 255u; }
        x &= 511;
        if (!al || (x >= 320 && x <= 496)) continue;
        banda(s, x > 496 ? x - 512 : x, y, al, z >> 8 & 15u, zy);
    }
    fija();
}
/* ---- la maquina ---- */
static void entra(uint32_t pide)                         /* la BIOS llama al juego: 0 preparar, 2 demostracion */
{
    memset(K, 0, sizeof *K); K->s = 1; K->im = 7; K->z = 1; K->a[7] = 0x10F300u; K->pc = 0x122u;
    R8(0xFDAE) = (uint8_t)pide; R8(0xFDAF) = 0; R8(0xFD80) = pide ? 0x80 : 0; R8(0xFD82) = 0; R8(0xFD83) = em_region == 1 ? 1 : em_region == 3 ? 2 : em_region == 2 ? 0 : 1;
    E->fase = pide;
}
static void une(void) { Z = &E->z; z80_lee = zlee; z80_escribe = zesc; z80_entra = zent; z80_sale = zsal; memset(z_lee, 0, sizeof z_lee); if (cab_m) ventanas(); K = &E->k; k_ram = E->ram; neo_pag[0] = 0; neo_pag[2] = E->banco; em_w = 320; em_h = 224; em_npal = N_COL + 1; em_fps100 = 5919; de_nuevo(); }
static void arranca(void)
{
    memset(E, 0, sizeof *E); E->azar = 0x2345; elige(0); Z = &E->z; suena_nuevo(); une(); letras_fuera(); dibujos_fuera(); entra(0);
    suena(30 * TROZO); E->zt = 0;                        /* como con la BIOS: el sonido arranca antes que el juego */
}
static void cuadro(void)
{
    if (K->pc >= 0xC00444u && K->pc <= 0xC00446u) entra(2);
    for (E->linea = 0; E->linea < 264u; E->linea += 24u) { if (E->linea == 240u) K->irq = 1; M68_Corre(TROZO); suena(TROZO); E->zt -= TROZO; }
    if (++E->cuenta > (E->vel >> 8)) { E->cuenta = 0; E->anima++; }
    if (em_pinta) dibuja();
}
static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int carga(const uint8_t *c, uint32_t n)
{
    if (n < 512u || memcmp(c, "NEO\x01", 4)) return 0;
    const uint32_t p = u32(c + 4), s = u32(c + 8), m = u32(c + 12), v1 = u32(c + 16), v2 = u32(c + 20), d = u32(c + 24);
    if (p < 0x20000u || p > 0x900000u || s > 0x200000u || m > 0x200000u || v1 > 0x2000000u || v2 > 0x2000000u || d > 0x8000000u || 4096u + p + s + m + v1 + v2 + d > rom_tam) return 0;
    rom_salta = 4096; rom_tam -= 4096u;
    for (uint32_t h = 1; h <= 16u; h++) for (uint32_t f = 0; f < h; f++) enc[h][f] = (uint8_t)(f * 16u / h);
    cab_p = p; cab_s = s; cab_m = m & ~1023u; off_m = p + s; ym_va = off_m + m; ym_na = v1; ym_vb = v2 ? ym_va + v1 : ym_va; ym_nb = v2 ? v2 : v1; off_s = p; off_c = p + s + m + v1 + v2; n_dib = d / 128u;
    if (((off_s | off_c) & 127u) || (off_m & 1023u)) return 0;
    que_chip(c[0x28] | (uint32_t)c[0x29] << 8);
    E = Ar_Pide(sizeof *E); lut = Ar_Pide(4096); cmap = Ar_Pide(4096);
    if (!E || !lut || !cmap || !Rom_Prepara()) return 0;
    arranca();
    return 1;
}
static void *estado(uint32_t *n) { *n = sizeof *E; return E; }
static void *con_pila(uint32_t *n) { *n = 0; return E->ram; }
const Maquina m_neo = { "Cartucho .NEO", carga, arranca, cuadro, une, estado, con_pila };
