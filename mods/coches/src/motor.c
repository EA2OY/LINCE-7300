/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - CARRERAS, el dibujo: suelo con perspectiva fila a fila, cuestas, curvas, y encima lo de los lados y los coches, con niebla.
 * Todo sale de COCHES.BIN (herramientas/coches_datos.py). */
#pragma GCC optimize("O2")
#include "app.h"
#define FOC 283                                          /* la misma camara con la que se hicieron los coches: a 5,2 m y 2,35 de alto */
#define CAM_Z (5 * MT + 51)
#define CAM_Y (2 * MT + 90)
#define HOR 104
#define VE 170                                           /* tramos que se ven */
#define CERCA_ 1000
Tramo *tr; uint32_t n_tr; int circular;
Coche co[N_CO]; uint32_t n_co;
int g_porton_x, g_porton_y, g_porton_w;
static uint8_t *coches, *et; static uint32_t et_max;
static struct { uint32_t of, n; } blo[8];
static uint32_t pal[NP], niebla;
static uint8_t (*lut)[NP], *osc, *lco, *pano, *tex[3], *dib; static uint8_t *l_freno; static uint16_t *alt_;
static const char ARCH[] = "C:\\IC-705\\COCHES.BIN";
static int lee(uint32_t of, uint8_t *d, uint32_t n)
{
    const int f = ic_file_open(ARCH, 0);
    if (f < 0) return 0;
    int ok = ic_file_seek(f, of) >= 0;
    for (uint32_t k = 0; ok && k < n;) { const uint32_t q = n - k > 32768u ? 32768u : n - k; const int r = ic_file_read(f, d + k, q); if (r <= 0) ok = 0; else k += (uint32_t)r; }
    ic_file_close(f);
    return ok;
}
int G_Memoria(void)
{
    static uint8_t c[68];
    if (!lee(0, c, sizeof c) || memcmp(c, "LCAR", 4) || c[4] != 1u || c[8] != 7u) return 0;
    memcpy(blo, c + 12, 56);
    for (uint32_t k = 1; k < 7u; k++) if (blo[k].n > et_max) et_max = blo[k].n;
    et = ic_alloc(et_max + 256u); coches = ic_alloc(blo[0].n); tr = ic_alloc(N_TR * sizeof *tr);
    return et && coches && tr && lee(blo[0].of, coches, blo[0].n);
}
int G_Etapa(uint32_t k)
{
    static uint32_t hay = 99;
    if (k == hay) return 1;
    hay = 99;
    if (!lee(blo[k + 1u].of, et, blo[k + 1u].n)) return 0;
    const uint32_t *o = (const uint32_t *)(void *)et + 1;
    memcpy(pal, et + o[0], sizeof pal);
    lut = (void *)(et + o[1]); osc = et + et_max; lco = et + o[3]; l_freno = et + o[4]; alt_ = (void *)(et + o[5]); pano = et + o[6]; tex[0] = et + o[7]; tex[1] = et + o[8]; tex[2] = et + o[9]; dib = et + o[10];
    for (uint32_t i = 0; i < 256u; i++) osc[i] = (uint8_t)i;
    for (uint32_t i = 0; i < NP; i++) osc[P0 + i] = (uint8_t)(et[o[2] + i] + P0);
    uint8_t *p = et + o[1]; for (uint32_t i = 0; i < 8u * NP; i++) p[i] = (uint8_t)(p[i] + P0);
    p = lco; for (uint32_t i = 0; i < 6u * 8u * 128u; i++) p[i] = (uint8_t)(p[i] + P0);
    p = l_freno; for (uint32_t i = 0; i < 16u; i++) p[i] = (uint8_t)(p[i] + P0);
    p = pano; for (uint32_t i = 0; i < 1024u * 112u; i++) p[i] = (uint8_t)(p[i] + P0);
    uint32_t r = 0, g = 0, b = 0;
    for (uint32_t i = 0; i < 1024u; i += 4u) { const uint32_t c = pal[pano[111u * 1024u + i] - P0]; r += c >> 16 & 255u; g += c >> 8 & 255u; b += c & 255u; }
    niebla = r / 256u << 16 | g / 256u << 8 | b / 256u;
    hay = k;
    return 1;
}
void G_Paleta(int t)
{
    static uint32_t q[NP];
    for (uint32_t i = 0; i < NP; i++) q[i] = 0xFF000000u | (t ? L_mezcla(pal[i], niebla, t) : pal[i]);
    ic_gfx_palette(P0, NP, q);
}

/* ---- una fila del suelo ---- */
static const uint16_t T_W[4] = { 0, 256u * 81u, 384u * 81u, 448u * 81u };      /* donde empieza cada ancho */
static void fila(int y, int32_t xc, int32_t w, uint32_t za, uint32_t dz, uint32_t nb)
{
    if (w < 16) w = 16;                                  /* xc y w, en dieciseisavos de punto */
    const int32_t du = (int32_t)((100u << 20) / (uint32_t)w);      /* centimos de media pista por punto, << 16 */
    uint32_t n = 0;
    while (n < 3u && (du >> n) > 98304) n++;
    const uint8_t *const l = lut[nb];
    /* a lo largo: 10 m son 64 filas */
    const uint32_t an = 256u >> n, v64 = za / 40u & 63u;
    const uint32_t fv = dz < 100u ? v64 : dz < 640u ? 64u + (v64 >> 2) : 80u;
    const uint8_t *const c = tex[2] + T_W[n] + fv * an;
    uint8_t *const d = mr_fb + y * LW;
    int32_t xa = (xc - w * 128 / 100) >> 4, xb = (xc + w * 128 / 100) >> 4;
    const int32_t xa_ = xa, xb_ = xb;
    if (xa < 0) xa = 0;
    if (xb > LW) xb = LW;
    if (xa > LW) xa = LW;
    if (xb < 0) xb = 0;
    const uint32_t lim = an << 16, rep = (an >> 2) - 1u, ult = an - (an >> 2);
    const uint32_t ds = (uint32_t)du >> (n + 1u);        /* los lados, a la mitad de detalle */
    if (xa > 0) {                                        /* izquierda: de la pista hacia fuera */
        const uint8_t *const s = tex[0] + T_W[n] + fv * an;
        uint32_t u = (uint32_t)(xa_ - xa) * ds;
        int x = xa - 1;
        for (; x >= 0 && u < lim; x--, u += ds) d[x] = l[s[u >> 16]];
        for (; x >= 0; x--, u += ds) d[x] = l[s[ult + (u >> 16 & rep)]];
    }
    if (xb < LW) {
        const uint8_t *const s = tex[1] + T_W[n] + fv * an;
        uint32_t u = (uint32_t)(xb - xb_) * ds;
        int x = xb;
        for (; x < LW && u < lim; x++, u += ds) d[x] = l[s[u >> 16]];
        for (; x < LW; x++, u += ds) d[x] = l[s[ult + (u >> 16 & rep)]];
    }
    int32_t u = (int32_t)((128ll << 16) + ((int64_t)(xa * 16 - xc) * du >> 4)) >> n;
    const int32_t di = du >> n, mx = (int32_t)lim - 1;
    for (int x = xa; x < xb; x++, u += di) { const int32_t q = u < 0 ? 0 : u > mx ? mx : u; d[x] = l[c[q >> 16]]; }
}
/* ---- un dibujo a su tamano ---- */
typedef struct { uint8_t w, h; int16_t pie; uint32_t of; } Dib;
static void planta(const uint8_t *base, uint32_t k, int cx, int cy, int esc, const uint8_t *l, int coche, int esp, int corte)      /* esc: tamano, 65536 el del dibujo entero; corte: no baja de esa fila */
{
    uint32_t m = 0;
    while (m < 2u && esc < 40000) { m++; esc *= 2; }
    const Dib *const q = (const Dib *)(const void *)base + k * 3u + m;
    const int w = (int)((q->w * (int64_t)esc) >> 16), h = (int)((q->h * (int64_t)esc) >> 16);
    if (w < 1 || h < 1) return;
    const int32_t paso = (int32_t)(((int64_t)1 << 32) / esc);
    const int x0 = cx - w / 2, y0 = cy - (int)((q->pie * (int64_t)esc) >> 16);
    int xa = x0 < 0 ? 0 : x0, xb = x0 + w > LW ? LW : x0 + w, ya = y0 < 0 ? 0 : y0, yb = y0 + h > corte ? corte : y0 + h;
    if (xa >= xb) return;
    const uint8_t *const s0 = base + q->of;
    const uint32_t fs = ((uint32_t)q->w << 16) - 1u, us = esp ? fs - (uint32_t)(xa - x0) * (uint32_t)paso : (uint32_t)(xa - x0) * (uint32_t)paso;
    const int32_t dp = esp ? -paso : paso;
    uint32_t v = (uint32_t)(ya - y0) * (uint32_t)paso;
    if (!coche) l--;                                     /* el 0 es transparente: van de uno en adelante */
    for (int y = ya; y < yb; y++, v += (uint32_t)paso) {
        if (v >> 16 >= q->h) break;
        const uint8_t *const s = s0 + (v >> 16) * q->w;
        uint8_t *const d = mr_fb + y * LW;
        uint32_t u = us;
        if (coche) for (int x = xa; x < xb; x++, u += (uint32_t)dp) { const uint32_t p = u >> 16; if (p >= q->w) break; const uint8_t c = s[p]; if (c) d[x] = c == 127u ? osc[d[x]] : l[c]; }
        else for (int x = xa; x < xb; x++, u += (uint32_t)dp) { const uint32_t p = u >> 16; if (p >= q->w) break; const uint8_t c = s[p]; if (c) d[x] = l[c]; }
    }
}
static const uint8_t K_DIB[5] = { 0, 4, 7, 10, 13 };     /* donde empiezan los dibujos de cada coche */
static const uint8_t K_W[5] = { 106, 78, 74, 84, 104 };
static const uint16_t K_AN[5] = { 500, 455, 440, 490, 610 };      /* lo que mide de ancho, * 256 m */
static struct { int32_t x, y, e, clip; int32_t dx; } vi[VE + 1];
static void planta_coche(uint32_t tipo, int giro, int cx, int cy, int an, uint32_t color, uint32_t nb, int freno, int corte)
{
    static uint8_t l[128];
    const int a = giro < 0 ? -giro : giro, mx = tipo ? 2 : 3;
    memcpy(l, lco + (color * 8u + nb) * 128u, 128);
    if (freno) memcpy(l + 1 + 15 * 4, l_freno, 15);
    planta(coches, K_DIB[tipo] + (uint32_t)(a > mx ? mx : a), cx, cy, an * 65536 / K_W[tipo], l, 1, giro < 0, corte);
}
static inline uint32_t bruma(int32_t z) { const int32_t k = (z - 90 * MT) / (95 * MT); return k < 0 ? 0u : k > 7 ? 7u : (uint32_t)k; }
static inline const Tramo *T_(uint32_t i) { return &tr[circular ? i % n_tr : i < n_tr ? i : n_tr - 1u]; }

void G_Pinta(const Vista *v)
{
    const int32_t cz = v->z, base = cz / LS, res = cz % LS;
    const int32_t zc = cz + CAM_Z, ib = zc / LS;         /* la altura de la camara: la de donde va el coche */
    const int32_t cy = T_((uint32_t)ib)->y + (int32_t)((int64_t)(T_((uint32_t)ib + 1u)->y - T_((uint32_t)ib)->y) * (zc % LS) / LS) + CAM_Y;
    const int32_t cx = v->x * 5;                         /* media pista son 5 m */
    /* el cielo: baja o sube un poco con la cuesta */
    int sub = (T_((uint32_t)ib + 12u)->y - T_((uint32_t)ib)->y) / 260;
    sub = sub > 26 ? 26 : sub < -30 ? -30 : sub;
    const int hc = HOR + sub / 3 + v->tiembla;
    for (int y = 0; y < hc + 34; y++) {
        int f = 112 - hc + y;
        const uint32_t o = (uint32_t)(v->pan >> 4) & 1023u;
        if (f < 0) f = 0;
        if (f > 111) { memset(mr_fb + y * LW, lut[7][pano[111 * 1024 + (o & 1023u)] - P0], LW); continue; }
        const uint8_t *const s = pano + f * 1024;
        const uint32_t k = 1024u - o;
        if (k >= LW) memcpy(mr_fb + y * LW, s + o, LW); else { memcpy(mr_fb + y * LW, s + o, k); memcpy(mr_fb + y * LW + k, s, LW - k); }
    }
    /* el suelo, de cerca a lejos */
    int32_t x = 0, dx = -(int32_t)T_((uint32_t)base)->cur * res / LS, tope = LH;
    int32_t X1, Y1, W1; uint32_t I1;
    const int ho = HOR + v->tiembla;
    {
        const int32_t z = CERCA_, q = cz + CERCA_, y = T_((uint32_t)(q / LS))->y + (T_((uint32_t)(q / LS) + 1u)->y - T_((uint32_t)(q / LS))->y) * (q % LS) / LS;      /* el primer borde: justo delante de la camara */
        X1 = (240 << 4) + (int32_t)((int64_t)FOC * 16 * (-cx) / z); Y1 = (ho << 4) + (int32_t)((int64_t)FOC * 16 * (cy - y) / z); W1 = FOC * 16 * 5 * MT / z; I1 = (1u << 30) / (uint32_t)z;
        vi[0].x = X1; vi[0].y = Y1; vi[0].e = 0; vi[0].clip = LH; vi[0].dx = 0;
    }
    uint32_t n = 0;
    for (; n < VE; n++) {
        const Tramo *const a = T_((uint32_t)base + n), *const b = T_((uint32_t)base + n + 1u);
        const int32_t z2 = (int32_t)(n + 1u) * LS - res;
        x += dx; dx += a->cur;
        if (z2 <= CERCA_ + 40) { vi[n + 1u] = vi[n]; continue; }
        const int32_t X2 = (240 << 4) + (int32_t)((int64_t)FOC * 16 * (x - cx) / z2), Y2 = (ho << 4) + (int32_t)((int64_t)FOC * 16 * (cy - b->y) / z2), W2 = FOC * 16 * 5 * MT / z2;
        const uint32_t I2 = (1u << 30) / (uint32_t)z2;
        vi[n + 1u].x = X2; vi[n + 1u].y = Y2; vi[n + 1u].e = z2; vi[n + 1u].dx = dx;
        const int32_t ya = (Y2 + 15) >> 4;
        if (ya < tope && Y1 > Y2) {
            const int32_t al = Y1 - Y2;
            int32_t yb = (Y1 + 15) >> 4;
            if (yb > tope) yb = tope;
            const uint32_t nb = bruma(z2);
            uint32_t za = 0;
            for (int32_t y = yb - 1; y >= ya && y >= 0; y--) {
                const int32_t t = ((Y1 - (y << 4)) << 12) / al, tt = t < 0 ? 0 : t > 4096 ? 4096 : t;
                const uint32_t i = I1 - (uint32_t)(((uint64_t)(I1 - I2) * (uint32_t)tt) >> 12), z = (1u << 30) / i;
                const uint32_t dz = za ? z - za : (z * 16u) / (uint32_t)(y * 16 > (ho << 4) ? y * 16 - (ho << 4) + 16 : 16);
                za = z;
                fila(y, X1 + (int32_t)(((int64_t)(X2 - X1) * tt) >> 12), W1 + (((W2 - W1) * tt) >> 12), z + (uint32_t)cz, dz, nb);
            }
            if (ya < tope) tope = ya < 0 ? 0 : ya;
        }
        vi[n + 1u].clip = tope;
        X1 = X2; Y1 = Y2; W1 = W2; I1 = I2;
        if (tope <= 0) { n++; break; }
    }
    /* de lejos a cerca: lo de los lados y los coches */
    g_porton_w = 0;
    const uint32_t ult = n;
    int hecho = 0;
    for (int32_t k = (int32_t)ult; k >= 0; k--) {
        const Tramo *const a = T_((uint32_t)base + (uint32_t)k);
        const int32_t z = k * LS - res;
        if (!hecho && z <= CAM_Z) {                      /* aqui va el nuestro */
            hecho = 1;
            planta_coche(K_DEPOR, v->giro, 240, 232 + v->tiembla - v->alto, 106, (uint32_t)v->color, 0, v->freno, LH);
        }
        if (z > 1200) for (int s = 0; s < 2; s++) if (a->cosa[s] != 255u) {
            const uint32_t c = a->cosa[s];
            const int32_t al = alt_[c * 2u], hp = alt_[c * 2u + 1u], e = (int32_t)(((int64_t)FOC * al * 65536 / z) / hp);
            const int xx = (int)((vi[k].x + (int32_t)((int64_t)FOC * 16 * (a->lado[s] * 5) / z)) >> 4), yy = (int)(vi[k].y >> 4);
            if (c == 2u) { if (k < 90) { g_porton_x = xx; g_porton_y = yy - (int)((int64_t)FOC * al * 87 / 100 / z); g_porton_w = (int)(230ll * e >> 16); } }
            planta(dib, c, xx, yy, e, lut[bruma(z)], 0, 0, vi[k].clip);
        }
        for (uint32_t i = 0; i < n_co; i++) {
            int32_t d = co[i].z - cz;
            if (circular) { const int32_t T = (int32_t)n_tr * LS; while (d < 0) d += T; while (d >= T) d -= T; }
            if (d < 1100 || (d + res) / LS != k || (uint32_t)k >= ult) continue;
            const int32_t fr = (d + res) % LS, z0 = z > 900 ? z : 900, z1 = z + LS;
            /* entre los dos bordes del tramo, con perspectiva */
            const int32_t t = (int32_t)((int64_t)fr * 4096 / LS * z1 / (z0 + (int64_t)(z1 - z0) * fr / LS));
            const int32_t xm = vi[k].x + (int32_t)(((int64_t)(vi[k + 1].x - vi[k].x) * t) >> 12), ym = vi[k].y + (int32_t)(((int64_t)(vi[k + 1].y - vi[k].y) * t) >> 12);
            const int an = (int)(FOC * (int32_t)K_AN[co[i].tipo] / d);
            if (an < 2) continue;
            const int xx = (int)((xm + (int32_t)((int64_t)FOC * 16 * (co[i].x * 5) / d)) >> 4);
            int g = (240 - xx) / 55 + (int)(vi[k].dx / 260);
            g = g > 2 ? 2 : g < -2 ? -2 : g;
            planta_coche(co[i].tipo, g, xx, (int)(ym >> 4), an, co[i].color, bruma(d), co[i].freno, k ? (int)(vi[k].clip > (ym >> 4) ? vi[k].clip : vi[k + 1].clip) : LH);
        }
    }
}
void G_Polvo(int x, int y, int r, int claro)             /* a cuadros: se ve lo de detras */
{
    const uint8_t c = claro ? lut[7][0] : osc[lut[5][90]];
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r && ((x + i) ^ (y + j)) & 1 && x + i >= 0 && x + i < LW && y + j >= 0 && y + j < LH) mr_fb[(y + j) * LW + x + i] = c;
}
int mr_techo;                                            /* por encima de esta fila no se escribe: las listas que se arrastran */
void G_Oscurece(int x, int y, int w, int h) { for (int j = y < mr_techo ? mr_techo : y; j < y + h && j < LH; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < LW; i++) mr_fb[j * LW + i] = osc[mr_fb[j * LW + i]]; }
void H_txt(int x, int y, const char *s, int letra, uint32_t c, int donde)
{
    static uint8_t b[LW * 40];
    uint8_t *const v = lz; const int a0 = ly0, a1 = ly1;
    const int w = L_ancho(s, letra) + 2, h = L_alto(letra) + 3;      /* arriba, sitio para las tildes */
    if (donde == 1) x -= w / 2; else if (donde == 2) x -= w;
    lz = b; ly0 = 0; ly1 = 40;
    L_caja(0, 0, w, h, 0x000000);
    const uint8_t cero = b[0];
    L_txt(1, 3, s, letra, c);
    y -= 3;
    lz = v; ly0 = a0; ly1 = a1;
    for (int j = 0; j < h; j++) for (int i = 0; i < w && i < LW; i++) {
        const uint8_t q = b[j * LW + i];
        const int xx = x + i, yy = y + j; if (yy < mr_techo) continue;
        if (q == cero || xx < 0 || xx >= LW - 1 || yy < 0 || yy >= LH - 1) continue;
        mr_fb[yy * LW + xx] = q;
        if (i + 1 >= w || j + 1 >= h || b[(j + 1) * LW + i + 1] == cero) mr_fb[(yy + 1) * LW + xx + 1] = cero;       /* sombra: se lee sobre cualquier fondo */
    }
}
