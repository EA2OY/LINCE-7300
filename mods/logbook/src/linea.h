/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: lo que no depende de la radio: programas, referencias y la linea rapida. Con tests/test_logbook.c */
#ifndef LINEA_H
#define LINEA_H
#include "../../comun/adif.h"
typedef struct { char n[8]; uint16_t meta; } Programa;   /* meta: los contactos que piden; 0: no hay */
#define N_PRO 11u
extern const Programa PRO[N_PRO];                        /* 0: ninguno */
uint32_t Li_Programa(const char *ref);                   /* de quien es una referencia, por su forma; 0: no lo parece */
int  Li_Rapida(const char *t, Adi *a, int *hora);        /* "EA5TEST 59 57 ES-0123 Juan": rellena lo que haya. *hora: se ha escrito. 0: falta el indicativo */
void Li_Mayus(char *t);
int  Li_Tiene(const char *lista, const char *ref);       /* si esa referencia esta en una lista con comas */
#endif
