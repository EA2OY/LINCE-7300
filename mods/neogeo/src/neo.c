/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - la consola de cartuchos .NEO: memoria, dibujos, capa fija y colores. Sin sonido y sin BIOS: lo que los juegos piden a la BIOS se hace
 * aqui (entradas, empezar y volver) o vuelve sin hacer nada. El 68000 es el de EMULA. Todo el cartucho se lee de la tarjeta por paginas. */
#pragma GCC optimize("O2")
#include "../../emula/src/emu.h"
#include "../../emula/src/m68k.h"
#include "ic705.h"
#define TROZO 18182                                      /* 1/11 de cuadro: 24 lineas. A trozos grandes, las esperas se saltan enteras */
typedef struct {
    M68 k; uint8_t ram[65536]; uint16_t vram[0x8800], pal[2][4096];
    uint16_t dir, mod; uint32_t banco, pb, linea, son, fase, antes, salta, anima, cuenta, vel;
} Est;
static Est *E;
uint32_t neo_pag[4];
static uint32_t cab_p, cab_s, off_s, off_c, n_dib;      /* tamanos y sitios en el archivo, sin la cabecera */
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
uint32_t k_lee16(uint32_t a)
{
    if (a >= 0xC00000u && a < 0xD00000u) {
        a &= 0x1FFFEu;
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
    if (a >= 0x320000u && a < 0x340000u) return (E->son | 0x80u) << 8 | 0x3Fu;
    if (a >= 0x380000u && a < 0x3A0000u) return (0xFFu & ~((em_botones & B_START ? 1u : 0) | (em_botones & B_SEL ? 2u : 0) | (em_bot2 & B_START ? 4u : 0) | (em_bot2 & B_SEL ? 8u : 0))) << 8 | 0xFFu;
    return 0xFFFFu;
}
uint32_t k_lee8(uint32_t a) { const uint32_t v = k_lee16(a & ~1u); return a & 1u ? v & 255u : v >> 8; }
static void elige(uint32_t v) { E->banco = v; const uint32_t n = cab_p > 0x100000u ? (cab_p - 1u) >> 20 : 0u; neo_pag[0] = 0; neo_pag[2] = n ? 128u * (1u + v % n) : 0u; }
void k_esc16(uint32_t a, uint32_t v)
{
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
    } else if (a >= 0x320000u && a < 0x340000u) E->son = v >> 8;
    else if (a >= 0x2FFFF0u && a < 0x300000u) elige(v & 7u);
    else if (a >> 16 == 0x3Au) { const uint32_t b = E->pb; if ((a & 0x1Eu) == 0x0Eu) E->pb = 1; if ((a & 0x1Eu) == 0x1Eu) E->pb = 0; if (b != E->pb) memset(vieja, 1, sizeof vieja); }
}
void k_esc8(uint32_t a, uint32_t v) { if (a >= 0x2FFFF0u && a < 0x3E0000u) k_esc16(a & ~1u, v << 8 | v); }
void k_atiende(uint32_t n) { (void)n; }
/* ---- los dibujos ---- */
static const uint8_t *dib(uint32_t a) { const uint8_t *p = rom_tabla[a / PG]; if (!p) p = Pg(a / PG); return p + a % PG; }
#define Q4(T, p, k) (T[p >> (k) & 15u] | T[p >> (16u + (k)) & 15u] << 1 | T[p >> (8u + (k)) & 15u] << 2 | T[p >> (24u + (k)) & 15u] << 3)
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
            uint32_t r = h == 16 ? (uint32_t)f : (uint32_t)(f * 16 / h); if (at & 2u) r = 15u - r;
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
                for (int32_t k = 0; k < w; k++) { const uint32_t i = (uint32_t)(k * 16 / w), p = v[i >> 2] >> (i & 3u) * 8u & 15u; if (p && x + k >= 0 && x + k < EW) q[k] = l[p]; }
            }
        }
    }
}
RAPIDO static void fija(void)                            /* letras y marcadores: 40 x 28, de 8 x 8 */
{
    static const uint8_t O[4] = { 16, 24, 0, 8 };
    for (uint32_t c = 0; c < 40u; c++) for (uint32_t f = 0; f < 28u; f++) {
        const uint32_t v = E->vram[0x7000u + c * 32u + f + 2u], n = (v & 0xFFFu) * 32u;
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
static void une(void) { K = &E->k; k_ram = E->ram; elige(E->banco); em_w = 320; em_h = 224; em_npal = N_COL + 1; em_fps100 = 5919; de_nuevo(); }
static void arranca(void) { memset(E, 0, sizeof *E); une(); letras_fuera(); dibujos_fuera(); entra(0); }
static void cuadro(void)
{
    if (K->pc >= 0xC00444u && K->pc <= 0xC00446u) entra(2);
    for (E->linea = 0; E->linea < 264u; E->linea += 24u) { if (E->linea == 240u) K->irq = 1; M68_Corre(TROZO); }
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
    cab_p = p; cab_s = s; off_s = p; off_c = p + s + m + v1 + v2; n_dib = d / 128u;
    if ((off_s | off_c) & 127u) return 0;
    E = Ar_Pide(sizeof *E); lut = Ar_Pide(4096); cmap = Ar_Pide(4096);
    if (!E || !lut || !cmap || !Rom_Prepara()) return 0;
    arranca();
    return 1;
}
static void *estado(uint32_t *n) { *n = sizeof *E; return E; }
static void *con_pila(uint32_t *n) { *n = 0; return E->ram; }
const Maquina m_neo = { "Cartucho .NEO", carga, arranca, cuadro, une, estado, con_pila };
