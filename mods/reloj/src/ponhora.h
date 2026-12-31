/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver ponhora.c */
#include <stdint.h>
enum { PH_HUSO = 20, PH_PON, PH_VUELVE };
extern int ph_ve;                                        /* la pantalla de poner en hora esta a la vista */
void Ph_Abre(void);
void Ph_Cierra(void);
void Ph_Tick(uint32_t t);
void Ph_Paso(void);
void Ph_Pinta(void);
void Ph_Toca(int a, int g);
