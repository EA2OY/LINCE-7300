/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: de quien es un indicativo y donde esta. FT8\CTY.BIN da el nombre; mundo.h, el sitio. Solo desde el hilo */
#ifndef PAISES_H
#define PAISES_H
#include <stdint.h>
#include "geo.h"
typedef struct { char nombre[24]; Geo p; int8_t utc; uint8_t con, cq, itu, sitio; } Pa_Quien;      /* utc: cuartos de hora; con: PA_CON; sitio: p vale */
extern const char PA_CON[7][3];
int  Pa_Busca(const char *call, Pa_Quien *q);            /* 0: no se sabe */
void Pa_Cierra(void);                                    /* suelta CTY.BIN: solo puede haber dos archivos abiertos */
#endif
