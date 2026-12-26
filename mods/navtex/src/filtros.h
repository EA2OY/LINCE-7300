/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver filtros.inc */
#ifndef FILTROS_H
#define FILTROS_H
int  Fil_Oculto(char est, char tipo);                    /* 1: ese no se ensena */
void Fil_Abre(void);
void Fil_Carga(void);                                    /* hilo, despues de ic_settings_load() */
void Fil_Hilo(void);
#endif
