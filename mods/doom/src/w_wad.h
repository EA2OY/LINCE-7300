/* SPDX-License-Identifier: GPL-2.0-or-later
 * EA2OY - el WAD, leido de la SD a trozos: solo el indice esta siempre en la memoria */
#ifndef W_WAD_H
#define W_WAD_H
#include "doomtype.h"
typedef struct { char identification[4]; int numlumps, infotableofs; } wadinfo_t;
typedef struct { int filepos, size; char name[8]; } filelump_t;
bool W_Abre(const char *ruta);                           /* con la zona lista */
void W_Cierra(void);
int  W_CheckNumForName(const char *name);                /* el ultimo con ese nombre, o -1 */
int  W_CheckNumIn(const char *name, int a, int z);
int  W_GetNumForName(const char *name);
const char *W_GetNameForNum(int lump);                   /* ocho letras, sin cero al final */
int  W_LumpLength(int lump);
const void *W_CacheLumpNum(int lump);                    /* vale hasta el cuadro siguiente; 0 si no cabe */
const void *W_Fija(int lump, int tag);                   /* se queda: PU_STATIC o PU_LEVEL */
void W_LeeEn(int lump, void *donde, int desde, int n);
void W_Adelanta(int lump);                               /* lo lee ya, si hay sitio libre */
const void *W_Mira(int lump);                            /* solo si ya esta */
#define W_CacheLumpName(n) W_CacheLumpNum(W_GetNumForName(n))
extern int w_num;
extern uint32_t w_firma;                                 /* de que WAD es una partida guardada */
#endif
