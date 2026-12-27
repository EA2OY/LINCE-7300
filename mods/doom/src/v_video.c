/* SPDX-License-Identifier: GPL-2.0-or-later - EA2OY: dibujar en llano (v_video.h) */
#include "w_wad.h"
#include "global_data.h"
#define DX  98304                                        /* 480 / 320 */
#define DXI 43691
#define DY  89129                                        /* 272 / 200 */
#define DYI 48188
int d_paleta;
void V_SetPalette(int p) { d_paleta = p; }
int V_Ancho(int l) { const patch_t *const p = W_CacheLumpNum(l); return p ? p->width : 0; }
int V_Alto(int l) { const patch_t *const p = W_CacheLumpNum(l); return p ? p->height : 0; }
void V_FillRect(int x, int y, int w, int h, byte c) { for (; h-- > 0; y++) memset(v_fb + y * SCREENWIDTH + x, vi->remap[c], (size_t)w); }
void V_DrawBackground(const char *flat)
{
    const byte *const s = R_Suelo(W_GetNumForName(flat));
    for (int y = 0; y < SCREENHEIGHT; y++) for (int x = 0; x < SCREENWIDTH; x++) v_fb[y * SCREENWIDTH + x] = vi->remap[s[(y * 3 / 4 & 63) * 64 + (x * 2 / 3 & 63)]];
}
RAPIDO void V_DrawPatch(int x, int y, const patch_t *p)
{
    if (!p) return;
    x -= p->leftoffset; y -= p->topoffset;
    const int x0 = (x * DX + 0xFFFF) >> 16, x1 = ((x + p->width) * DX + 0xFFFF) >> 16;
    const byte *const re = vi->remap;
    for (int X = MAX(x0, 0); X < x1 && X < SCREENWIDTH; X++) {
        const int c = (X * DXI >> 16) - x;
        if ((unsigned)c >= (unsigned)p->width) continue;
        for (const column_t *k = (const column_t *)((const byte *)p + p->columnofs[c]); k->topdelta != 0xff; k = (const column_t *)((const byte *)k + k->length + 4)) {
            const int a = y + k->topdelta;
            int Y = (a * DY + 0xFFFF) >> 16, Z = ((a + k->length) * DY + 0xFFFF) >> 16;
            const byte *const s = (const byte *)k + 3;
            if (Y < 0) Y = 0;
            if (Z > SCREENHEIGHT) Z = SCREENHEIGHT;
            byte *d = v_fb + Y * SCREENWIDTH + X;
            for (int f = Y * DYI - (a << 16); Y < Z; Y++, f += DYI, d += SCREENWIDTH) { const int q = f >> 16; *d = re[s[q < 0 ? 0 : q >= k->length ? k->length - 1 : q]]; }
        }
    }
}
void V_DrawNumPatch(int x, int y, int s, int l) { (void)s; V_DrawPatch(x, y, W_CacheLumpNum(l)); }
void V_DrawLine(fline_t *l, int color)
{
    int x = l->a.x, y = l->a.y;
    const int dx = D_abs(l->b.x - x), dy = D_abs(l->b.y - y), sx = x < l->b.x ? 1 : -1, sy = y < l->b.y ? 1 : -1;
    const byte c = vi->remap[color & 255];
    for (int e = dx - dy;;) {
        if ((unsigned)x < SCREENWIDTH && (unsigned)y < SCREENHEIGHT) v_fb[y * SCREENWIDTH + x] = c;
        if (x == l->b.x && y == l->b.y) break;
        const int q = 2 * e;
        if (q > -dy) { e -= dy; x += sx; }
        if (q < dx) { e += dx; y += sy; }
    }
}
