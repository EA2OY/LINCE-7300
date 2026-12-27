/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - la ayuda de las apps: un indice de temas y, en cada tema, texto en paginas. En castellano y en ingles.
 * Los textos van en ayuda_txt.h de cada app, en UTF-8: `asi` sale en otro color (botones y teclas) y una linea que empieza por # es un titulo.
 * Como se escriben: docs/TECNICO.md, "Los textos". */
#ifndef AYUDA_H
#define AYUDA_H
#include <stdint.h>
#define AY_COL 39u                                       /* letras por linea */
#define AY_FIL 11u                                       /* lineas por pagina */
typedef struct { const char *t[2], *x[2]; } Ay_Tema;     /* titulo y texto: [0] castellano, [1] ingles */
extern const Ay_Tema ay_temas[];                         /* hasta diez; acaba en { { 0 } } */
enum { AY_NADA, AY_PINTA, AY_SALE };
void Ay_Espanol(uint32_t x, uint32_t y, uint32_t w, uint32_t h);      /* ESPAÑOL, centrado en un boton: la letra de la radio no tiene la eñe */
void Ay_Abre(void);                                      /* el indice */
void Ay_Tema_(uint32_t i);                               /* ese tema */
uint32_t Ay_Indice(void);                                /* cuantos temas hay en el indice; 0: se esta en un tema */
int  Ay_Dibuja(uint32_t paso, int formas, int botones);  /* un trozo por vez, sobre fondo limpio; 1 al acabar */
int  Ay_Toca(uint32_t x, uint32_t y);
int  Ay_Atras(void);
uint32_t Ay_Texto(const char *s, uint32_t desde, uint32_t cuantas, int x, int y, uint32_t color);   /* escribe esas lineas; devuelve cuantas hay en total */
void Ay_Boton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *t);                        /* lo pone cada app, con sus botones */
#endif
