/* SPDX-License-Identifier: GPL-2.0-or-later - de PrBoom/GBADoom: angulos y sus tablas, que estan en vista.h */
#ifndef TABLES_H
#define TABLES_H
#include "m_fixed.h"
#define FINEANGLES       8192
#define FINEMASK         (FINEANGLES-1)
#define ANGLETOFINESHIFT 19
#define ANG45   0x20000000u
#define ANG90   0x40000000u
#define ANG180  0x80000000u
#define ANG270  0xc0000000u
#define SLOPERANGE 2048
#define SLOPEBITS  11
#define DBITS      (FRACBITS-SLOPEBITS)
typedef unsigned angle_t;
#define finesine      (vi->t_finesine)
#define finecosine    (vi->t_finesine + FINEANGLES/4)
#define finetangent   (vi->t_finetangent)
#define tantoangle    (vi->t_tantoangle)
#define viewangletox  (vi->t_viewangletox)
#define xtoviewangle  (vi->t_xtoviewangle)
#define yslope        (vi->t_yslope)
#define distscale     (vi->t_distscale)
#define scalelight    (vi->t_scalelight)
#define zlight        (vi->t_zlight)
#endif
