/* SPDX-License-Identifier: GPL-2.0-or-later
 * EA2OY - las tablas del dibujo, en la memoria del juego. La pantalla es de 480 x 272; la vista, de 480 x 228 */
#ifndef VISTA_H
#define VISTA_H
#include "doomdef.h"
#include "m_fixed.h"
#include "r_defs.h"
#define VIEWH      (SCREENHEIGHT - ST_ALTO)
#define PROY_X     200                                   /* lo ancho del campo de vision: unos 100 grados */
#define PROY_Y     218
#define NUMCOLORMAPS 32
#define INVERSO    32                                    /* el mapa de la invulnerabilidad */
#define NUMLIGHTSCALE 160
#define DSCLIP_MASKED 0x8000
typedef struct {
    fixed_t  t_finesine[10240], t_finetangent[4096];
    unsigned t_tantoangle[2049];
    short    t_viewangletox[4096];
    unsigned t_xtoviewangle[SCREENWIDTH + 1];
    fixed_t  t_yslope[VIEWH], t_distscale[SCREENWIDTH];
    byte     t_scalelight[16][NUMLIGHTSCALE], t_zlight[16][128];
    byte     lightColormaps[33][256];                    /* de color de Doom a color de la pantalla, con su luz */
    byte     fuzzmap[256];                               /* de la pantalla a la pantalla, algo mas oscuro */
    byte     remap[256];                                 /* de color de Doom a color de la pantalla */
    short    screenheightarray[SCREENWIDTH], negonearray[SCREENWIDTH], floorclip[SCREENWIDTH], ceilingclip[SCREENWIDTH];
    fixed_t  tmpbbox[4];
    byte     solidcol[SCREENWIDTH + 4];
    short    spanstart[VIEWH + 4];
    vissprite_t *vissprite_ptrs[MAXVISSPRITES];
    short    dsclipInfo[MAXDRAWSEGS];
    unsigned dsclipXkey[MAXDRAWSEGS];                    /* x2 << 16 | (511 - x1) */
    fixed_t  dsclipLowscale[MAXDRAWSEGS], dsclipScale[MAXDRAWSEGS];
} vista_t;
extern vista_t *vi;
extern byte *v_fb;                                       /* SCREENWIDTH x SCREENHEIGHT, un color por punto */
#endif
