/* SPDX-License-Identifier: GPL-2.0-or-later - EA2OY: dibujar en llano, de 320 x 200 a 480 x 272 */
#ifndef V_VIDEO_H
#define V_VIDEO_H
#include "doomdef.h"
#include "r_data.h"
void V_FillRect(int x, int y, int w, int h, byte color);
void V_DrawPatch(int x, int y, const patch_t *p);
void V_DrawNumPatch(int x, int y, int scrn, int lump);
#define V_DrawNamePatch(x,y,s,n) V_DrawNumPatch(x,y,s,W_GetNumForName(n))
int V_Ancho(int lump); int V_Alto(int lump);
#define V_NamePatchWidth(n)  V_Ancho(W_GetNumForName(n))
#define V_NamePatchHeight(n) V_Alto(W_GetNumForName(n))
#define V_DrawNameRawPage(n) V_DrawNamePatch(0, 0, 0, n)
void V_DrawBackground(const char *flat);
void V_SetPalette(int pal);
typedef struct { int x, y; } fpoint_t;
typedef struct { fpoint_t a, b; } fline_t;
void V_DrawLine(fline_t *fl, int color);
#endif
