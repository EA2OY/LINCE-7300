/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - Feld-Hell: 17,5 columnas por segundo, de abajo arriba, 7 puntos (14 medios) cada una; tono o nada. Audio a 8 kHz.
 * Lo recibido queda como grises, a 490 por segundo (28 por columna): al pintar se elige la inclinacion, tambien de lo ya oido.
 * Sin llamadas a la radio: se prueba en el PC (tests/test_hell.py). */
#ifndef HELL_H
#define HELL_H
#include <stdint.h>
#define HE_N 65536u                                      /* 133 s */
#define HE_COL 28u
extern uint8_t *he_b;                                    /* HE_N grises, 0..15. Lo pone quien lo usa */
extern volatile uint32_t he_w;                           /* escritos */
void He_Empieza(float tono);
void He_Tono(float hz);
void He_Mete(const int16_t *x, uint32_t n);
void He_Tx(const char *t, float hz);                     /* preparar */
int16_t He_Muestra(int *fin);                            /* la siguiente a 8 kHz; lo pinta tambien en he_b */
uint32_t He_Dura(const char *t);                         /* muestras */
#endif
