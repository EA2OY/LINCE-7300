/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - el ultimo minuto de lo recibido, en memoria: IMA ADPCM de 4 bits a 8 kHz, 256 kB. Cada trozo de un cuarto de segundo
 * lleva su estado, para poder empezar por cualquiera. Escribe una interrupcion; leen otra (al reproducir) o el hilo (al guardar). */
#ifndef ANILLO_H
#define ANILLO_H
#include <stdint.h>
#define AN_TR 2000u                                      /* muestras por trozo */
#define AN_NT 256u                                       /* trozos: 64 s */
typedef struct { int32_t v, i; } An_Est;
extern volatile uint32_t an_n;                           /* muestras escritas desde el principio */
extern uint8_t an_pico[AN_NT];                           /* el pico de cada trozo, 0..255 */
int  An_Empieza(void);                                   /* pide la memoria */
void An_Mete(const int16_t *x, uint32_t n);              /* a 8 kHz */
uint32_t An_Primera(void);                               /* la mas antigua que aun se puede leer */
int16_t An_Lee(An_Est *e, uint32_t pos);                 /* seguidas; si pos empieza un trozo, coge su estado */
int  An_Guarda(const char *ruta, uint32_t de, uint32_t a);       /* hilo: un WAV de 8 kHz. de, al principio de un trozo */
extern volatile uint32_t an_pct;                         /* por donde va al guardar */
#endif
