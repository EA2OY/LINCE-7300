/* SPDX-License-Identifier: GPL-2.0-or-later
 * EA2OY - las tablas del dibujo para 480 x 228, hechas al empezar con las cuentas de Doom (R_InitTextureMapping y las de la luz) */
#include "r_main.h"
#include "r_plane.h"
#include "r_things.h"
#include "global_data.h"
vista_t *vi;
/* t: el seno, media tangente y el arco tangente, de DOOM.BIN */
visplane_t *vis_sobra;
void R_Init(const int *t)
{
    vi = Z_Calloc(1, sizeof *vi, PU_STATIC, 0);
    vis_sobra = Z_Calloc(1, sizeof *vis_sobra, PU_STATIC, 0);
    memcpy(finesine, t, sizeof(vi->t_finesine));
    t += 10240;
    for (int i = 0; i < 2048; i++) { finetangent[2048 + i] = t[i]; finetangent[2047 - i] = -t[i]; }
    t += 2048;
    memcpy(tantoangle, t, sizeof tantoangle);
    for (int i = 0; i < 4096; i++) {
        int x = finetangent[i] > FRACUNIT * 8 ? -1 : finetangent[i] < -FRACUNIT * 8 ? SCREENWIDTH + 1 : (SCREENWIDTH / 2 * FRACUNIT - finetangent[i] * PROY_X + FRACUNIT - 1) >> FRACBITS;
        viewangletox[i] = (short)MAX(-1, MIN(x, SCREENWIDTH + 1));
    }
    for (int x = 0, i = 4095; x <= SCREENWIDTH; x++) {   /* el angulo mas pequeno que llega a esa columna */
        while (i > 0 && viewangletox[i - 1] <= x) i--;
        while (viewangletox[i] > x) i++;
        xtoviewangle[x] = ((unsigned)i << ANGLETOFINESHIFT) - ANG90;
    }
    for (int i = 0; i < 4096; i++) viewangletox[i] = (short)MAX(0, MIN(viewangletox[i], SCREENWIDTH));
    for (int y = 0; y < VIEWH; y++) yslope[y] = FixedDiv(PROY_Y * FRACUNIT, D_abs(((y - VIEWH / 2) << FRACBITS) + FRACUNIT / 2));
    for (int x = 0; x < SCREENWIDTH; x++) distscale[x] = FixedDiv(FRACUNIT, D_abs(finecosine[xtoviewangle[x] >> ANGLETOFINESHIFT]));
    for (int i = 0; i < 16; i++) {
        const int s = (15 - i) * 4;
        for (int k = 0; k < NUMLIGHTSCALE; k++) scalelight[i][k] = (byte)MAX(0, MIN(s - (int)(((unsigned)(k << 10) + 512u) * 160u / PROY_Y >> 12) / 2, NUMCOLORMAPS - 1));
        for (int j = 0; j < MAXLIGHTZ; j++) zlight[i][j] = (byte)MAX(0, MIN(s - (FixedDiv(160 * FRACUNIT, (j + 1) << LIGHTZSHIFT) >> 12) / 2, NUMCOLORMAPS - 1));
    }
    for (int i = 0; i < SCREENWIDTH; i++) { vi->negonearray[i] = -1; vi->screenheightarray[i] = VIEWH; }
    _g->tmbbox = vi->tmpbbox;
    R_InitData();
}
void R_SetupFrame(player_t *p)
{
    viewx = p->mo->x; viewy = p->mo->y; viewz = p->viewz; viewangle = p->mo->angle;
    extralight = p->extralight;
    viewsin = finesine[viewangle >> ANGLETOFINESHIFT]; viewcos = finecosine[viewangle >> ANGLETOFINESHIFT];
    fixedcolormap = p->fixedcolormap ? vi->lightColormaps[p->fixedcolormap] : 0;
    _g->validcount++;
}
void R_ResetPlanes(void) { memset(_g->visplanes, 0, sizeof _g->visplanes); _g->freetail = 0; _g->freehead = &_g->freetail; }
