/* SPDX-License-Identifier: GPL-2.0-or-later - EA2OY: el WAD, leido de la SD a trozos (w_wad.h) */
#include "ic705.h"
#include "w_wad.h"
#include "z_zone.h"
#include "lprintf.h"
#include "motor_d.h"
static char ruta[96];
static int fd = -1;
static filelump_t *dir;
static void **pista;                                     /* donde esta cada trozo, si esta */
int w_num;
#ifdef REVISA
int w_faltas;
#endif
uint32_t w_firma;
void W_Cierra(void) { if (fd >= 0) ic_file_close(fd); fd = -1; }
static bool lee(void *a, int en, int n)
{
    for (int vez = 0; vez < 2; vez++) {                  /* si se ha sacado y metido la tarjeta, se abre otra vez */
        if (fd < 0) fd = ic_file_open(ruta, 0);
        if (fd < 0) return false;
        if (ic_file_seek(fd, (uint32_t)en) >= 0 && ic_file_read(fd, a, (uint32_t)n) == n) return true;
        W_Cierra();
    }
    return false;
}
bool W_Abre(const char *r)
{
    wadinfo_t h;
    W_Cierra();
    strncpy(ruta, r, sizeof ruta - 1u);
    if (!lee(&h, 0, sizeof h) || memcmp(h.identification + 1, "WAD", 3) || h.numlumps < 1 || h.numlumps > 20000) return false;
    w_num = h.numlumps;
    dir = Z_Malloc(w_num * (int)sizeof *dir, PU_STATIC, 0);
    pista = Z_Calloc((size_t)w_num, sizeof *pista, PU_STATIC, 0);
    if (!lee(dir, h.infotableofs, w_num * (int)sizeof *dir)) return false;
    w_firma = (uint32_t)h.infotableofs * 31u + (uint32_t)w_num;
    for (int i = 0; i < w_num; i++) for (int k = 0, f = 0; k < 8; k++) { char *c = &dir[i].name[k]; if (!*c) f = 1; *c = f ? 0 : (char)toupper(*c); }      /* tras el cero, a veces hay basura */
    return true;
}
int W_CheckNumIn(const char *n, int a, int z)
{
    uint32_t q[2] = { 0, 0 };
    char *const c = (char *)q;
    for (int i = 0; i < 8 && n[i]; i++) c[i] = (char)toupper(n[i]);
    for (int i = z; i >= a; i--) if (!memcmp(dir[i].name, q, 8)) return i;
    return -1;
}
int W_CheckNumForName(const char *n) { return W_CheckNumIn(n, 0, w_num - 1); }
int W_GetNumForName(const char *n) { const int i = W_CheckNumForName(n); if (i < 0) I_Error("%.8s", n); return i; }
const char *W_GetNameForNum(int l) { return dir[l].name; }
int W_LumpLength(int l) { if ((unsigned)l >= (unsigned)w_num) I_Error("LUMP %d", l); return dir[l].size; }
void W_LeeEn(int l, void *a, int desde, int n) { if (n && !lee(a, dir[l].filepos + desde, n)) I_Error("SD"); if (n > 8191) D_Descansa(); }
static const void *trae(int l, bool quita)
{
    if ((unsigned)l >= (unsigned)w_num) I_Error("LUMP %d", l);
    if (pista[l]) { Z_Usa(pista[l]); return pista[l]; }
    void *const p = Z_Cache(dir[l].size, &pista[l], quita);
    if (p) W_LeeEn(l, p, 0, dir[l].size);
#ifdef REVISA
    else if (quita) w_faltas++;
#endif
    return p;
}
const void *W_CacheLumpNum(int l) { return trae(l, true); }
void W_Adelanta(int l) { trae(l, false); }
const void *W_Fija(int l, int tag) { void *const p = Z_Malloc(W_LumpLength(l) + 4, tag, 0); W_LeeEn(l, p, 0, dir[l].size); return p; }
const void *W_Mira(int l) { if ((unsigned)l < (unsigned)w_num && pista[l]) { Z_Usa(pista[l]); return pista[l]; } return 0; }
