/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: repartir la pagina en lineas, a cualquier tamano de letra, y pintarla */
#ifndef PAG_H
#define PAG_H
#include "html.h"
#define N_LIN 9000u
typedef struct { uint32_t ini, y; uint16_t enl, h; uint8_t est, san; } Lin;      /* con que estilo, enlace y sangria empieza */
typedef struct { int16_t x0, y0, x1, y1; uint16_t que; uint8_t tipo; } Zona;      /* lo que se puede tocar y se ve: tipo M_ENLACE, M_FOTO o M_CAMPO */
#define N_ZO 120u
extern Lin *pg_l; extern uint32_t pg_n, pg_alto;
extern Zona pg_z[N_ZO]; extern uint32_t pg_nz;
extern uint32_t pg_sel;                                  /* el enlace marcado, +1 */
void Pg_Parte(const Pagina *p, int letra, int ancho);    /* letra: puntos de alto */
void Pg_Pinta(const Pagina *p, int letra, int ancho, int desde, int y0, int y1);      /* desde: que altura de la pagina cae en y0 */
uint32_t Pg_Donde(uint32_t y);                           /* la linea que cae a esa altura */
uint32_t Pg_Linea(uint32_t pos);                         /* la linea que lleva ese octeto de la tira */
int  Lt_Txt(int x, int y, const char *latin1, int alto, uint32_t rgb, int negrita);
int  Lt_Ancho(const char *latin1, int alto);
#endif
