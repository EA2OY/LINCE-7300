/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la musica de BLOQUES: grabada (WAV de la SD), en RTTTL o la de fabrica */
#ifndef CANCION_H
#define CANCION_H
#include <stdint.h>
void Can_Carga(void);                                    /* hilo, una vez: mira que canciones hay en la SD */
void Can_Hilo(void);                                     /* hilo, siempre: lee el WAV que suena */
void Can_Tick(void);                                     /* ui.tick */
void Can_Inicio(void);                                   /* mientras se lee como se juega */
void Can_Nivel(uint32_t nivel, int como);                /* 0: la del nivel; 1: antes, la de nivel superado; 2: antes, el baile */
void Can_Fin(void);                                      /* fin de partida */
void Can_Calla(void);
#endif
