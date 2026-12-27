/* SPDX-License-Identifier: GPL-2.0-or-later
 * EA2OY - la memoria del juego. Lo fijo y lo del nivel, desde abajo; lo leido de la SD, desde arriba, y se quita solo
 * cuando hace falta sitio, lo que lleva mas tiempo sin usarse. Nada de lo usado en el cuadro de ahora se quita. */
#ifndef Z_ZONE_H
#define Z_ZONE_H
#include "doomtype.h"
#define PU_STATIC     1
#define PU_LEVEL      2
#define PU_LEVSPEC    3
#define PU_CACHE      4
#define PU_PURGELEVEL PU_CACHE
extern uint32_t z_marca;                                 /* el cuadro de ahora */
void  Z_Init(void *sitio, uint32_t bytes);
void *Z_Si(int size, int tag);                         /* a cero; 0 si no cabe */
void *Z_Malloc(int size, int tag, void **ptr);
void *Z_Calloc(size_t count, size_t size, int tag, void **user);
void *Z_Realloc(void *ptr, size_t n, int tag, void **user);
void  Z_Free(void *ptr);
void  Z_FreeTags(int lowtag, int hightag);
void *Z_Cache(int size, void **ptr, bool quita);         /* 0: no cabe. quita: puede tirar lo que no se usa */
void  Z_Usa(void *ptr);                                  /* se esta usando en este cuadro */
uint32_t Z_Libre(void);
int   Z_Recorre(int (*f)(void *p, uint32_t n, int tag, void **user));   /* lo que no es de la SD, de abajo arriba */
void  Z_Vacia(void);
void *Z_Pon(void *p, uint32_t n, int tag, void **user);  /* una partida guardada: un bloque en su sitio exacto */
#define Z_CheckHeap() ((void)0)
#endif
