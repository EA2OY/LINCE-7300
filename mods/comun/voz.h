/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - transmitir audio propio con una memoria de voz de la radio. Lo comun a las apps que transmiten. */
#ifndef VOZ_H
#define VOZ_H
#include <stdint.h>
#define VOZ_PRE 2000u                             /* un cuarto de segundo de silencio antes de la fuente */
enum { VOZ_NADA, VOZ_PREPARA, VOZ_LISTA, VOZ_EMITE };
extern volatile uint32_t voz_estado, voz_n;      /* voz_n: muestras (8 kHz) entregadas en esta emision */
extern volatile int32_t voz_fin;                  /* como acabo la ultima: IC_TX_*; 1000: la memoria de voz no se pudo preparar */
void Voz_Pide(uint32_t segundos);                 /* cualquiera: preparar una memoria de al menos eso */
void Voz_Hilo(void);                              /* hilo de la app, en cada vuelta */
void Voz_Cierra(void);                            /* hilo: devolver la memoria de voz como estaba */
/* Solo desde ui.tick, con VOZ_LISTA. fuente: la muestra siguiente; pone *fin a 1 al acabar. 1 = pedida */
int  Voz_Empieza(int16_t (*fuente)(int *fin), uint32_t segundos);
void Voz_Para(void);                              /* cualquiera */
void Voz_Tick(void);                              /* ui.tick */
void on_tx(int16_t *s);                           /* audio.tx */
const char *Voz_Texto(void);                      /* por que no salio, o "" */
#endif
