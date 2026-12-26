/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: indicativos vigilados y los que no se quieren ver (FT8VIG.TXT). La idea es de FT8CN */
#ifndef VIGILA_H
#define VIGILA_H
#include <stdint.h>
#define VI_MAX 100u
void Vi_Vacia(void);
void Vi_Texto(const char *t, uint32_t n);                /* el archivo, a trozos de cualquier tamano; n 0: se acabo */
int  Vi_Mira(const char *call);                          /* 1 vigilado, -1 oculto, 0 ninguna de las dos */
void Vi_Carga(void);                                     /* hilo: lee el archivo, y si no esta deja uno con las instrucciones */
#endif
