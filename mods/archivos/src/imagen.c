/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - ARCHIVOS: leer imagenes BMP, PNG y JPEG (el de siempre, no el progresivo) y reducirlas mientras se leen, sin tenerlas enteras.
 * Escrito a partir de las normas (RFC 1951, W3C PNG, ITU T.81). */
#include "archivos.h"
volatile uint32_t im_lleva, im_total;
int (*im_para)(void);
static int f;
static uint8_t bu[4096];
static uint32_t bn, bi, bf;                              /* bytes en bu, por cual va; posicion del archivo tras bu */
static int malo;
static uint8_t *mem;                                     /* ventana de inflate, filas y tablas */
#define MEM (32768u + 2u * 24600u)
static void salta(uint32_t p) { if (p >= bf - bn && p <= bf) { bi = p - (bf - bn); return; } if (ic_file_seek(f, p) < 0) malo = 1; bf = p; bn = bi = 0; }
static uint32_t donde(void) { return bf - bn + bi; }
static int by(void)
{
    if (bi >= bn) {
        const int r = ic_file_read(f, bu, sizeof bu);
        if (r <= 0) { malo = 1; bn = bi = 0; return 0; }
        bn = (uint32_t)r; bi = 0; bf += bn;
        im_lleva = bf;
        if (im_para && im_para()) malo = 2;
    }
    return bu[bi++];
}
static uint32_t le(uint32_t n) { uint32_t v = 0; for (uint32_t i = 0; i < n; i++) v |= (uint32_t)by() << (8u * i); return v; }
static uint32_t be(uint32_t n) { uint32_t v = 0; while (n--) v = v << 8 | (uint32_t)by(); return v; }

/* ---- la salida: filas de RGB, reducidas haciendo la media ---- */
static uint16_t *sal;
static uint32_t ow, oh, red, sw, sh, fy, fn;
static uint32_t *suma;
static void fila(uint32_t y, const uint8_t *rgb)         /* 3 bytes por punto, sw puntos */
{
    if (y / red >= oh) return;
    if (fy != y / red) { fy = y / red; fn = 0; memset(suma, 0, ow * 12u); }
    for (uint32_t x = 0, o = 0; o < ow; o++) {
        uint32_t r = 0, g = 0, b = 0;
        for (uint32_t k = 0; k < red; k++, x++) { r += rgb[3u * x]; g += rgb[3u * x + 1u]; b += rgb[3u * x + 2u]; }
        suma[3u * o] += r; suma[3u * o + 1u] += g; suma[3u * o + 2u] += b;
    }
    fn++;
    const uint32_t n = fn * red;
    uint16_t *d = sal + fy * ow;
    if (y % red == red - 1u || fn == red || y == sh - 1u)
        for (uint32_t o = 0; o < ow; o++) d[o] = (uint16_t)(suma[3u * o] / n >> 3 << 11 | suma[3u * o + 1u] / n >> 2 << 5 | suma[3u * o + 2u] / n >> 3);
}
static int cabe(uint32_t max, uint32_t mw, uint32_t mh, int dos)
{
    if (!sw || !sh || sw > 8192u || sh > 20000u) return 0;
    for (red = 1; red <= 64u; red = dos ? red * 2u : red + 1u) {
        ow = sw / red; oh = sh / red;
        if (!ow || !oh) return 0;
        if (ow <= mw && oh <= mh && ow * oh <= max) return !dos || red <= 8u;
    }
    return 0;
}

/* ---- BMP ---- */
static int bmp(uint32_t max, uint32_t mw, uint32_t mh, int rapido)
{
    salta(10);
    const uint32_t datos = le(4), cab = le(4);
    int32_t w, h;
    uint32_t bits, comp = 0, np = 0;
    if (cab == 12u) { w = (int32_t)le(2); h = (int32_t)le(2); le(2); bits = le(2); }
    else { w = (int32_t)le(4); h = (int32_t)le(4); le(2); bits = le(2); comp = le(4); le(12); np = le(4); le(4); }
    if (malo || w <= 0 || !h || (bits != 1u && bits != 4u && bits != 8u && bits != 16u && bits != 24u && bits != 32u) || (comp && comp != 3u)) return IM_FORMATO;
    uint32_t mr = 0x7C00u, mg = 0x3E0u, mb = 0x1Fu;
    if (comp == 3u) { salta(54); mr = le(4); mg = le(4); mb = le(4); }
    sw = (uint32_t)w; sh = (uint32_t)(h < 0 ? -h : h);
    if (sw * 3u > 24576u || !cabe(max, mw, mh, 0)) return IM_GRANDE;
    uint8_t *pal = mem, *lin = mem + 2048;
    if (bits <= 8u) {
        if (!np || np > 1u << bits) np = 1u << bits;
        salta(14u + cab);
        for (uint32_t i = 0; i < np; i++) { pal[4u * i + 2u] = (uint8_t)by(); pal[4u * i + 1u] = (uint8_t)by(); pal[4u * i] = (uint8_t)by(); if (cab != 12u) by(); }
    }
    const uint32_t paso = (sw * bits + 31u) / 32u * 4u;
    int sr = 0, sg = 0, sb = 0;
    if (bits >= 16u) { while (mr && !(mr >> sr & 1u)) sr++; while (mg && !(mg >> sg & 1u)) sg++; while (mb && !(mb >> sb & 1u)) sb++; }
    const uint32_t tr = mr >> sr ? mr >> sr : 1u, tg = mg >> sg ? mg >> sg : 1u, tb = mb >> sb ? mb >> sb : 1u;
    const uint32_t salto = rapido && red > 1u ? red : 1u;
    for (uint32_t i = 0; i < oh * red && !malo; i += salto) {      /* de abajo arriba casi siempre: se lee en el orden del archivo */
        const uint32_t y = h < 0 ? i : sh - 1u - i;
        salta(datos + i * paso);
        if (bits == 24u) for (uint32_t x = 0; x < sw; x++) { lin[3u * x + 2u] = (uint8_t)by(); lin[3u * x + 1u] = (uint8_t)by(); lin[3u * x] = (uint8_t)by(); }
        else if (bits >= 16u) for (uint32_t x = 0; x < sw; x++) {
            const uint32_t v = le(bits / 8u);
            if (bits == 32u && !comp) { lin[3u * x] = (uint8_t)(v >> 16); lin[3u * x + 1u] = (uint8_t)(v >> 8); lin[3u * x + 2u] = (uint8_t)v; }
            else { lin[3u * x] = (uint8_t)((uint64_t)((v & mr) >> sr) * 255u / tr); lin[3u * x + 1u] = (uint8_t)((uint64_t)((v & mg) >> sg) * 255u / tg); lin[3u * x + 2u] = (uint8_t)((uint64_t)((v & mb) >> sb) * 255u / tb); }
        } else for (uint32_t x = 0, b = 0; x < sw; x++) {
            if (!(x * bits & 7u)) b = (uint32_t)by();
            memcpy(lin + 3u * x, pal + 4u * (b >> (8u - bits - (x * bits & 7u)) & ((1u << bits) - 1u)), 3);
        }
        if (salto > 1u) { const uint32_t o = y / red; if (o >= oh) continue; fy = 0xFFFFFFFFu; fila(o * red, lin); uint16_t *d = sal + o * ow; for (uint32_t q = 0; q < ow; q++) d[q] = (uint16_t)(suma[3u * q] / red >> 3 << 11 | suma[3u * q + 1u] / red >> 2 << 5 | suma[3u * q + 2u] / red >> 3); }
        else fila(y, lin);
    }
    return malo ? IM_ROTA : IM_BIEN;
}

/* ---- PNG: descomprimir (RFC 1951) segun se lee ---- */
static uint32_t bb, bc, quedan, en_idat;                 /* bits en espera; bytes que quedan del trozo IDAT */
static int dato(void)
{
    while (!quedan) {
        if (!en_idat || malo) { malo = malo ? malo : 1; return 0; }
        be(4);                                           /* CRC */
        quedan = be(4);
        if (be(4) != 0x49444154u) { en_idat = quedan = 0; }
    }
    quedan--;
    return by();
}
static uint32_t bit(uint32_t n) { while (bc < n) { bb |= (uint32_t)dato() << bc; bc += 8u; } const uint32_t v = bb & ((1u << n) - 1u); bb >>= n; bc -= n; return v; }
typedef struct { uint16_t n[16], s[288]; } Huf;
static void huf(Huf *h, const uint8_t *l, uint32_t n)
{
    uint16_t o[16];
    memset(h->n, 0, sizeof h->n);
    for (uint32_t i = 0; i < n; i++) h->n[l[i]]++;
    h->n[0] = 0; o[1] = 0;
    for (int i = 1; i < 15; i++) o[i + 1] = (uint16_t)(o[i] + h->n[i]);
    for (uint32_t i = 0; i < n; i++) if (l[i]) h->s[o[l[i]]++] = (uint16_t)i;
}
static uint32_t sim(const Huf *h)
{
    int c = 0, p = 0, k = 0;
    for (int l = 1; l < 16; l++) {
        c |= (int)bit(1);
        const int n = h->n[l];
        if (c - n < p) return h->s[k + (c - p)];
        k += n; p = (p + n) << 1; c <<= 1;
    }
    malo = 1;
    return 0;
}
static uint8_t *ven, *la, *lb;                           /* ventana; fila de ahora y la de antes */
static uint32_t vp, pl, py, bpp, pbits, pcol, filt, pn;
static uint8_t ppal[768];
static uint8_t *prgb;
static void fila_png(void)
{
    const uint32_t n = pn;
    for (uint32_t i = 0; i < n; i++) {
        const int a = i >= bpp ? la[i - bpp] : 0, b = lb[i], c = i >= bpp ? lb[i - bpp] : 0;
        int v = 0;
        if (filt == 1u) v = a; else if (filt == 2u) v = b; else if (filt == 3u) v = (a + b) / 2;
        else if (filt == 4u) { const int p = a + b - c, pa = p > a ? p - a : a - p, pb = p > b ? p - b : b - p, pc = p > c ? p - c : c - p; v = pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
        la[i] = (uint8_t)(la[i] + v);
    }
    for (uint32_t x = 0; x < sw; x++) {
        uint8_t *const d = prgb + 3u * x;
        const uint32_t e = pbits / 8u;
        if (pcol == 2u || pcol == 6u) { const uint8_t *s = la + x * bpp; d[0] = s[0]; d[1] = s[e]; d[2] = s[2u * e]; if (pcol == 6u) for (int k = 0; k < 3; k++) d[k] = (uint8_t)((uint32_t)d[k] * s[3u * e] / 255u); }
        else if (pcol == 4u) { const uint8_t *s = la + x * bpp; d[0] = d[1] = d[2] = (uint8_t)((uint32_t)s[0] * s[e] / 255u); }
        else {
            const uint32_t v = pbits >= 8u ? la[x * e] : la[x * pbits / 8u] >> (8u - pbits - (x * pbits & 7u)) & ((1u << pbits) - 1u);
            if (pcol == 3u) memcpy(d, ppal + 3u * v, 3); else d[0] = d[1] = d[2] = (uint8_t)(pbits >= 8u ? v : v * 255u / ((1u << pbits) - 1u));
        }
    }
    fila(py, prgb);
    uint8_t *const t = la; la = lb; lb = t;
    py++;
}
static void sale(uint8_t v)
{
    ven[vp++ & 32767u] = v;
    if (py >= sh) return;
    if (!pl) { filt = v; pl = 1; return; }
    la[pl++ - 1u] = v;
    if (pl > pn) { pl = 0; fila_png(); }
}
static int png(uint32_t max, uint32_t mw, uint32_t mh)
{
    static Huf hl, hd;
    static const uint16_t LB[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const uint8_t LE[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const uint16_t DB[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const uint8_t OR[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    uint8_t l[320];
    salta(16);
    sw = be(4); sh = be(4); pbits = (uint32_t)by(); pcol = (uint32_t)by(); by(); by();
    if (by()) return IM_FORMATO;                         /* entrelazado */
    if (malo || pbits > 16u || !pbits || pcol > 6u || pcol == 1u || pcol == 5u) return IM_FORMATO;
    const uint32_t can = pcol == 2u ? 3u : pcol == 4u ? 2u : pcol == 6u ? 4u : 1u;
    bpp = (can * pbits + 7u) / 8u;
    pn = (sw * can * pbits + 7u) / 8u;
    if (pn > 16380u || sw > 5400u || !cabe(max, mw, mh, 0)) return IM_GRANDE;
    ven = mem; la = mem + 32768u; lb = la + 16384u; prgb = lb + 16384u;
    memset(lb, 0, 16384u);
    vp = pl = py = bb = bc = 0;
    be(4);
    for (;;) {                                           /* los trozos, hasta el primero con imagen */
        const uint32_t n = be(4), t = be(4);
        if (malo || t == 0x49454E44u) return IM_ROTA;
        if (t == 0x49444154u) { quedan = n; en_idat = 1; break; }
        const uint32_t p = donde();
        if (t == 0x504C5445u) for (uint32_t i = 0; i < n && i < 768u; i++) ppal[i] = (uint8_t)by();
        salta(p + n + 4u);
    }
    dato(); dato();
    for (uint32_t ult = 0; !ult && !malo && py < sh;) {
        ult = bit(1);
        const uint32_t t = bit(2);
        if (!t) {
            bb = bc = 0;
            uint32_t n = (uint32_t)dato(); n |= (uint32_t)dato() << 8; dato(); dato();
            while (n-- && !malo) sale((uint8_t)dato());
            continue;
        }
        if (t == 3u) return IM_ROTA;
        if (t == 1u) {
            for (uint32_t i = 0; i < 288u; i++) l[i] = i < 144u ? 8 : i < 256u ? 9 : i < 280u ? 7 : 8;
            huf(&hl, l, 288);
            memset(l, 5, 30); huf(&hd, l, 30);
        } else {
            const uint32_t nl = bit(5) + 257u, nd = bit(5) + 1u, nc = bit(4) + 4u;
            memset(l, 0, 19);
            for (uint32_t i = 0; i < nc; i++) l[OR[i]] = (uint8_t)bit(3);
            huf(&hl, l, 19);
            for (uint32_t i = 0; i < nl + nd && !malo;) {
                const uint32_t s = sim(&hl);
                uint32_t n = 1, v = s;
                if (s == 16u) { v = i ? l[i - 1u] : 0; n = 3u + bit(2); } else if (s == 17u) { v = 0; n = 3u + bit(3); } else if (s == 18u) { v = 0; n = 11u + bit(7); }
                while (n-- && i < 320u) l[i++] = (uint8_t)v;
            }
            uint8_t d[32];
            memcpy(d, l + nl, nd > 32u ? 32u : nd);
            huf(&hl, l, nl > 288u ? 288u : nl); huf(&hd, d, nd > 30u ? 30u : nd);
        }
        while (!malo && py < sh) {
            uint32_t s = sim(&hl);
            if (s < 256u) { sale((uint8_t)s); continue; }
            if (s == 256u) break;
            s -= 257u;
            if (s > 28u) { malo = 1; break; }
            uint32_t n = LB[s] + (LE[s] ? bit(LE[s]) : 0u);
            const uint32_t d = sim(&hd);
            if (d > 29u) { malo = 1; break; }
            const uint32_t e = d < 4u ? 0u : d / 2u - 1u, q = DB[d] + (e ? bit(e) : 0u);
            while (n--) sale(ven[(vp - q) & 32767u]);
        }
    }
    return malo && py < sh ? (py > sh / 8u ? IM_BIEN : IM_ROTA) : IM_BIEN;      /* cortada: lo que haya */
}

/* ---- JPEG de siempre ---- */
typedef struct { uint8_t n[17], s[256]; } Jhuf;
static Jhuf *jh;                                         /* 0, 1: DC; 2, 3: AC */
static uint8_t qt[4][64];
static uint32_t jb, jc;
static int jfin;
static int jbit(void)
{
    if (!jc) {
        uint32_t v = 0xFF;
        if (!jfin) { v = (uint32_t)by(); if (v == 0xFFu) { uint32_t m = (uint32_t)by(); while (m == 0xFFu) m = (uint32_t)by(); if (m) { jfin = (int)m; v = 0; } } }
        else v = 0;
        jb = v; jc = 8;
    }
    return (int)(jb >> --jc & 1u);
}
static int jsim(const Jhuf *h)
{
    int c = 0, p = 0, k = 0;
    for (int l = 1; l <= 16; l++) { c |= jbit(); const int n = h->n[l]; if (c - n < p) return h->s[(k + c - p) & 255]; k += n; p = (p + n) << 1; c <<= 1; }
    malo = malo ? malo : 1;
    return 0;
}
static int jval(int n) { int v = 0; for (int i = 0; i < n; i++) v = v << 1 | jbit(); return n && v < 1 << (n - 1) ? v - (1 << n) + 1 : v; }
static const uint8_t ZZ[64] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };
static void idct1(int32_t *b, int s)                     /* ocho valores, separados s; cosenos en 1/2048 */
{
    static const int16_t K[8] = { 1448, 2009, 1892, 1703, 1448, 1138, 784, 400 };
    const int32_t a = b[0], c = b[4 * s], d = b[2 * s], e = b[6 * s], p = b[s], q = b[3 * s], r = b[5 * s], t = b[7 * s];
    const int32_t x0 = (a + c) * K[4], x1 = (a - c) * K[4], x2 = d * K[2] + e * K[6], x3 = d * K[6] - e * K[2];
    const int32_t y0 = x0 + x2, y3 = x0 - x2, y1 = x1 + x3, y2 = x1 - x3;
    const int32_t z0 = p * K[1] + q * K[3] + r * K[5] + t * K[7], z1 = p * K[3] - q * K[7] - r * K[1] - t * K[5], z2 = p * K[5] - q * K[1] + r * K[7] + t * K[3], z3 = p * K[7] - q * K[5] + r * K[3] - t * K[1];
    b[0] = (y0 + z0) >> 12; b[7 * s] = (y0 - z0) >> 12; b[s] = (y1 + z1) >> 12; b[6 * s] = (y1 - z1) >> 12;
    b[2 * s] = (y2 + z2) >> 12; b[5 * s] = (y2 - z2) >> 12; b[3 * s] = (y3 + z3) >> 12; b[4 * s] = (y3 - z3) >> 12;
}
static uint8_t recorta(int v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }
static int jpeg(uint32_t max, uint32_t mw, uint32_t mh)
{
    static struct { uint8_t id, h, v, q, d, a; int32_t dc; } co[3];
    static uint8_t mcu[3][256];
    uint32_t nc = 0, hm = 1, vm = 1, rst = 0;
    jh = (Jhuf *)(void *)mem;
    salta(2);
    for (;;) {
        uint32_t m = (uint32_t)by();
        if (malo) return IM_ROTA;
        if (m != 0xFFu) continue;
        while (m == 0xFFu && !malo) m = (uint32_t)by();
        if (!m || (m >= 0xD0u && m <= 0xD8u)) continue;
        const uint32_t p = donde(), n = be(2);
        if (m == 0xD9u) return IM_ROTA;
        if (m == 0xDBu) while (donde() < p + n && !malo) { const uint32_t t = (uint32_t)by(); for (int i = 0; i < 64; i++) qt[t & 3u][i] = (uint8_t)(t >> 4 ? be(2) : (uint32_t)by()); }
        else if (m == 0xC4u) while (donde() < p + n && !malo) {
            const uint32_t t = (uint32_t)by();
            Jhuf *h = &jh[(t & 1u) + (t >> 4 & 1u) * 2u];
            uint32_t k = 0;
            for (int i = 1; i <= 16; i++) k += h->n[i] = (uint8_t)by();
            for (uint32_t i = 0; i < k; i++) { const uint8_t v = (uint8_t)by(); if (i < 256u) h->s[i] = v; }
        } else if (m == 0xDDu) rst = be(2);
        else if (m == 0xC0u || m == 0xC1u) {
            if (by() != 8) return IM_FORMATO;
            sh = be(2); sw = be(2); nc = (uint32_t)by();
            if (nc != 1u && nc != 3u) return IM_FORMATO;
            for (uint32_t i = 0; i < nc; i++) { co[i].id = (uint8_t)by(); const uint32_t s = (uint32_t)by(); co[i].h = (uint8_t)(s >> 4); co[i].v = (uint8_t)(s & 15u); co[i].q = (uint8_t)(by() & 3); if (co[i].h > hm) hm = co[i].h; if (co[i].v > vm) vm = co[i].v; }
            if (nc == 1u) hm = vm = co[0].h = co[0].v = 1;
            for (uint32_t i = 0; i < nc; i++) if (!co[i].h || !co[i].v || co[i].h > 2u || co[i].v > 2u) return IM_FORMATO;
        } else if (m >= 0xC2u && m <= 0xCFu && m != 0xC8u && m != 0xCCu) return IM_FORMATO;      /* progresivo y otros */
        else if (m == 0xDAu) {
            if (!nc) return IM_ROTA;
            const uint32_t k = (uint32_t)by();
            if (k != nc) return IM_FORMATO;
            for (uint32_t i = 0; i < k; i++) { const int id = by(), t = by(); for (uint32_t j = 0; j < nc; j++) if (co[j].id == id) { co[j].d = (uint8_t)(t >> 4 & 1); co[j].a = (uint8_t)(2 + (t & 1)); } }
            be(3);
            break;
        }
        salta(p + n);
    }
    if (!cabe(max, mw, mh, 1)) return IM_GRANDE;
    memset(sal, 0, ow * oh * 2u);
    jc = 0; jfin = 0;
    for (uint32_t i = 0; i < 3u; i++) co[i].dc = 0;
    const uint32_t pw = 8u * hm, ph = 8u * vm, mx = (sw + pw - 1u) / pw, my = (sh + ph - 1u) / ph;
    for (uint32_t m = 0; m < mx * my; m++) {
        if (rst && m && !(m % rst)) {                    /* marca de volver a empezar */
            jc = 0;
            if (!jfin) for (uint32_t a = 0, b; !malo; a = b) { b = (uint32_t)by(); if (a == 0xFFu && b >= 0xD0u && b <= 0xD7u) break; }
            jfin = 0;
            for (uint32_t i = 0; i < 3u; i++) co[i].dc = 0;
        }
        for (uint32_t c = 0; c < nc; c++)
            for (uint32_t v = 0; v < co[c].v; v++)
                for (uint32_t h = 0; h < co[c].h; h++) {
                    int32_t b[64] = { 0 };
                    const uint8_t *q = qt[co[c].q];
                    int hay = 0;
                    co[c].dc += jval(jsim(&jh[co[c].d]) & 15);
                    b[0] = co[c].dc * q[0];
                    for (int k = 1; k < 64; k++) {
                        const int s = jsim(&jh[co[c].a]), r = s >> 4;
                        if (!(s & 15)) { if (r < 15) break; k += 15; continue; }
                        k += r;
                        if (k > 63) break;
                        b[ZZ[k]] = jval(s & 15) * q[k];
                        hay = 1;
                    }
                    uint8_t *d = mcu[c] + v * 128u + h * 8u;
                    if (red >= 8u || !hay) { const uint8_t p = recorta(b[0] / 8 + 128); for (int y = 0; y < 8; y++) memset(d + 16 * y, p, 8); continue; }
                    for (int i = 0; i < 64; i++) b[i] *= 8;
                    for (int i = 0; i < 8; i++) idct1(b + i, 8);
                    for (int i = 0; i < 8; i++) idct1(b + 8 * i, 1);
                    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) d[16 * y + x] = recorta((b[8 * y + x] + 4) / 8 + 128);
                }
        if (malo) break;
        const uint32_t x0 = m % mx * pw / red, y0 = m / mx * ph / red;
        for (uint32_t y = 0; y < ph / red && y0 + y < oh; y++)
            for (uint32_t x = 0; x < pw / red && x0 + x < ow; x++) {
                int32_t a = 0, u = 0, w = 0;
                for (uint32_t j = 0; j < red; j++) for (uint32_t i = 0; i < red; i++) {
                    const uint32_t yy = y * red + j, xx = x * red + i;
                    a += mcu[0][yy * co[0].v / vm * 16u + xx * co[0].h / hm];
                    if (nc == 3u) { u += mcu[1][yy * co[1].v / vm * 16u + xx * co[1].h / hm]; w += mcu[2][yy * co[2].v / vm * 16u + xx * co[2].h / hm]; }
                }
                const int32_t n = (int32_t)(red * red);
                a /= n;
                int32_t r = a, g = a, b = a;
                if (nc == 3u) { u = u / n - 128; w = w / n - 128; r = a + (w * 359 >> 8); g = a - ((u * 88 + w * 183) >> 8); b = a + (u * 454 >> 8); }
                sal[(y0 + y) * ow + x0 + x] = (uint16_t)(recorta(r) >> 3 << 11 | recorta(g) >> 2 << 5 | recorta(b) >> 3);
            }
        if (jfin && jfin == 0xD9) break;
    }
    return IM_BIEN;
}

int Img_Carga(const char *ruta, uint16_t *d, uint32_t max, uint32_t mw, uint32_t mh, int rapido, int *w, int *h, int *w0, int *h0)
{
    if (!mem) { mem = ic_alloc(MEM); suma = ic_alloc(1024u * 12u); if (!mem || !suma) { mem = 0; return IM_NO; } }
    if (mw > 1024u) mw = 1024u;
    f = ic_file_open(ruta, 0);
    if (f < 0) return IM_NO;
    bn = bi = bf = 0; malo = 0; sal = d; fy = 0xFFFFFFFFu; fn = 0; im_lleva = 0;
    const int a = by(), b = by();
    int r = IM_FORMATO;
    if (a == 'B' && b == 'M') r = bmp(max, mw, mh, rapido);
    else if (a == 0x89 && b == 'P') r = png(max, mw, mh);
    else if (a == 0xFF && b == 0xD8) r = jpeg(max, mw, mh);
    ic_file_close(f);
    if (malo == 2) r = IM_PARADA;
    *w = (int)ow; *h = (int)oh; *w0 = (int)sw; *h0 = (int)sh;
    return r;
}
