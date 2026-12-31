/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: idioma, indicativo y locator, los mismos para todas las apps (LINCE.SET) */
#ifndef DATOS_H
#define DATOS_H
#include <stdint.h>
extern volatile uint32_t idioma;                         /* 0 castellano, 1 ingles */
#define T(es, en) (idioma ? (en) : (es))
void Dat_Bus(void);
extern char mi_call[12], mi_grid[8];                     /* "" si no se sabe */
extern char mi_nombre[13], mi_qth[17];                    /* para los textos; "" si no se han puesto */
extern volatile uint32_t mi_nr;                          /* el numero de concurso del proximo contacto */
extern int32_t mi_utc;                                   /* horas que la radio va por delante de UTC: las de FT8 */
extern volatile uint32_t mi_callar;                      /* los juegos callan la recepcion */
extern volatile uint32_t mi_grande, mi_verde;            /* pantalla grande; texto verde sobre negro */
extern volatile uint32_t mi_sola;                        /* 1: al elegir un modo, la radio va sola a su frecuencia. Luego el dial queda libre */
uint32_t Fr_Lejos(uint32_t dial, uint32_t hz);           /* lo lejos que cae esa frecuencia de trabajo; ~0: no vale (de 11 m no se sale) */
uint32_t Col(uint32_t c);                                /* un color de texto de la radio, con el esquema elegido */
int  Dat_Carga(void);                                    /* hilo: al empezar. Sin idioma guardado, ingles */
void Dat_Guarda(void);                                   /* hilo */
int  Dat_Indicativo(const char *s);                      /* 1 si puede serlo */
int  Dat_Locator(const char *s);                         /* AA00 */
void Dat_Propone(char out[12]);                          /* mi_call o, si no hay, el que tiene la radio en sus ajustes, o "" */
#endif
