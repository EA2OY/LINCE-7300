/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: donde hay sitio para transmitir */
#ifndef HUECO_H
#define HUECO_H
#include <stdint.h>
#define HU_CELDAS 54u                                    /* de 50 Hz, desde 0 */
#define HU_MIN 400
#define HU_MAX 2400
extern int32_t hu_desde;                                 /* no buscar por debajo de aqui */
void Hu_Borra(void);
/* un turno recien oido: nivel medio de cada celda en medios dB (0: no se sabe) */
void Hu_Oye(uint32_t paridad, const uint8_t nivel[HU_CELDAS]);
void Hu_Senal(uint32_t paridad, int32_t hz, int32_t ancho);      /* y encima, una estacion descifrada */
/* tono mas bajo de una senal de ese ancho, en el sitio con menos ruido y lo mas cerca de `cerca` */
int32_t Hu_Busca(uint32_t paridad, int32_t ancho, int32_t cerca);
uint32_t Hu_Ocupadas(uint32_t paridad);                  /* celdas con senal; 0xFF si ese turno no se ha oido */
#endif
