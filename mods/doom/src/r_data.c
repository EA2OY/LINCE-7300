/* SPDX-License-Identifier: GPL-2.0-or-later
 * EA2OY - texturas, suelos y sprites, hechos con los trozos del WAD original cuando se ven por primera vez.
 * Los nombres de las funciones y los formatos, de PrBoom/GBADoom. */
#include "doomstat.h"
#include "w_wad.h"
#include "r_main.h"
#include "r_sky.h"
#include "lprintf.h"
#include "global_data.h"
typedef struct { short originx, originy, patch, stepdir, colormap; } PACKEDATTR mappatch_t;
typedef struct { char name[8]; char pad2[4]; short width, height; char pad[4]; short patchcount; mappatch_t patches[1]; } PACKEDATTR maptexture_t;
static const int *tx[2];                                 /* TEXTURE1 y TEXTURE2, tal cual */
static int tx_n[2];
static const char *pnames;
static texture_t *nada;                                  /* lo que se ve cuando no cabe la buena */
static byte *gris;
static const maptexture_t *def(int t)
{
    const int k = t >= tx_n[0];
    return (const maptexture_t *)((const byte *)tx[k] + tx[k][1 + t - (k ? tx_n[0] : 0)]);
}
static int trozo(int p) { return W_CheckNumForName((const char[9]){ pnames[4+p*8], pnames[5+p*8], pnames[6+p*8], pnames[7+p*8], pnames[8+p*8], pnames[9+p*8], pnames[10+p*8], pnames[11+p*8], 0 }); }
/* cada columna de un parche: f dice que hacer con cada trozo opaco */
static texture_t *haz(int t)
{
    const maptexture_t *const d = def(t);
    const int w = d->width, h = MIN(d->height, 128);
    int postes = 0;
    if (w < 1 || w > 1024 || h < 1) return nada;
    for (int i = 0; i < d->patchcount; i++) {
        const int l = trozo(d->patches[i].patch);
        const patch_t *const p = l < 0 ? 0 : W_CacheLumpNum(l);
        if (!p) continue;
        for (int x = 0; x < p->width; x++) for (const column_t *c = (const column_t *)((const byte *)p + p->columnofs[x]); c->topdelta != 0xff; c = (const column_t *)((const byte *)c + c->length + 4)) postes++;
    }
    const int cab = (int)((sizeof(texture_t) + 7u) & ~7u);
    byte *const cub = Z_Cache(w * 16, 0, true);          /* que puntos estan pintados, un bit cada uno */
    byte *const b = cub ? Z_Cache(cab + w * 130 + (postes + w + 2) * 2, (void **)&textures[t], true) : 0;
    if (!b) { Z_Free(cub); return nada; }
    texture_t *const r = (texture_t *)b;
    byte *const cols = b + cab;
    unsigned short *const ofs = (unsigned short *)(cols + w * 128);
    texrun_t *const runs = (texrun_t *)(ofs + w);
    memset(cols, 0, (size_t)w * 128); memset(cub, 0, (size_t)w * 16);
    for (int i = 0; i < d->patchcount; i++) {
        const mappatch_t *const m = &d->patches[i];
        const int l = trozo(m->patch);
        const patch_t *const p = l < 0 ? 0 : W_CacheLumpNum(l);
        if (!p) continue;
        for (int x = 0; x < p->width; x++) {
            const int X = x + m->originx;
            if (X < 0 || X >= w) continue;
            for (const column_t *c = (const column_t *)((const byte *)p + p->columnofs[x]); c->topdelta != 0xff; c = (const column_t *)((const byte *)c + c->length + 4)) {
                int y = m->originy + c->topdelta, n = c->length;
                const byte *s = (const byte *)c + 3;
                if (y < 0) { s -= y; n += y; y = 0; }
                if (y + n > h) n = h - y;
                for (int k = 0; k < n; k++) { cols[X * 128 + y + k] = s[k]; cub[X * 16 + ((y + k) >> 3)] |= (byte)(1u << ((y + k) & 7)); }
            }
        }
    }
    int nr = 2;
    runs[0] = (texrun_t){ 0, (byte)h }; runs[1].topdelta = 0xff;       /* el de las columnas llenas, que son casi todas */
    for (int x = 0; x < w; x++) {
        const byte *const q = cub + x * 16;
        const int nr0 = nr;
#define HAY(y) (q[(y) >> 3] >> ((y) & 7) & 1)
        for (int y = 0; y < h;) {
            if (!HAY(y)) { y++; continue; }
            const int a = y;
            while (y < h && HAY(y)) y++;
            runs[nr++] = (texrun_t){ (byte)a, (byte)(y - a) };
        }
        if (nr == nr0 + 1 && !runs[nr0].topdelta && runs[nr0].length == h) { nr = nr0; ofs[x] = 0; }
        else { ofs[x] = (unsigned short)nr0; runs[nr++].topdelta = 0xff; }
        for (int y = h; y < 128; y++) cols[x * 128 + y] = cols[x * 128 + y - h];
    }
    Z_Free(cub);
    int m = 1;
    while (m * 2 <= w) m <<= 1;
    *r = (texture_t){ (short)w, (short)h, (short)(m - 1), cols, ofs, runs };
    return r;
}
const texture_t *R_GetTexture(int t)
{
    if ((unsigned)t >= (unsigned)_g->numtextures) return nada;
    if (textures[t]) { Z_Usa((void *)(uintptr_t)textures[t]); return textures[t]; }
    return haz(t);
}
const byte *R_Suelo(int l) { const byte *const p = W_LumpLength(l) >= 4096 ? W_CacheLumpNum(l) : 0; return p ? p : gris; }
int R_CheckTextureNumForName(const char *n)
{
    static uint32_t q[2]; static int v;
    uint32_t b[2] = { 0, 0 };
    if (n[0] == '-') return 0;
    for (int i = 0; i < 8 && n[i]; i++) ((char *)b)[i] = (char)toupper(n[i]);
    if (b[0] == q[0] && b[1] == q[1] && b[0]) return v;
    for (int i = 0; i < _g->numtextures; i++) if (!memcmp(def(i)->name, b, 8) || (toupper(def(i)->name[0]) == *(char *)b && !strncmp(def(i)->name, (char *)b, 8))) { q[0] = b[0]; q[1] = b[1]; return v = i; }
    return -1;
}
int R_LoadTextureByName(const char *n) { const int t = R_CheckTextureNumForName(n); return t < 0 ? NO_TEXTURE : t; }
int R_FlatNumForName(const char *n)
{
    const int i = W_CheckNumIn(n, _g->firstflat, _g->firstflat + _g->numflats - 1);
    return i < 0 ? 0 : i - _g->firstflat;
}
void R_InitData(void)
{
    const int t2 = W_CheckNumForName("TEXTURE2");
    tx[0] = W_Fija(W_GetNumForName("TEXTURE1"), PU_STATIC); tx_n[0] = *tx[0];
    tx[1] = t2 < 0 ? 0 : W_Fija(t2, PU_STATIC); tx_n[1] = t2 < 0 ? 0 : *tx[1];
    pnames = W_Fija(W_GetNumForName("PNAMES"), PU_STATIC);
    const int n = _g->numtextures = tx_n[0] + tx_n[1];
    textures = Z_Calloc((size_t)n, sizeof *textures, PU_STATIC, 0);
    textureheight = Z_Malloc(n * (int)sizeof *textureheight, PU_STATIC, 0);
    texturetranslation = Z_Malloc((n + 1) * (int)sizeof *texturetranslation, PU_STATIC, 0);
    for (int i = 0; i < n; i++) { textureheight[i] = def(i)->height << FRACBITS; texturetranslation[i] = (short)i; }
    _g->firstflat = W_GetNumForName("F_START") + 1;
    _g->numflats = W_GetNumForName("F_END") - _g->firstflat;
    flattranslation = Z_Malloc((_g->numflats + 1) * (int)sizeof *flattranslation, PU_STATIC, 0);
    for (int i = 0; i < _g->numflats; i++) flattranslation[i] = (short)i;
    _g->firstspritelump = W_GetNumForName("S_START") + 1;
    _g->lastspritelump = W_GetNumForName("S_END") - 1;
    _g->numspritelumps = _g->lastspritelump - _g->firstspritelump + 1;
    gris = Z_Malloc(4096, PU_STATIC, 0);
    for (int i = 0; i < 4096; i++) gris[i] = (byte)(104 + ((i ^ i >> 6) >> 3 & 1));
    nada = Z_Malloc(sizeof *nada + 8, PU_STATIC, 0);
    texrun_t *const r = (texrun_t *)(nada + 1);
    static const unsigned short cero[8];
    r[0] = (texrun_t){ 0, 128 }; r[1].topdelta = 0xff;
    *nada = (texture_t){ 8, 128, 7, gris, cero, r };
}
