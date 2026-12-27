/* SPDX-License-Identifier: GPL-2.0-or-later - EA2OY: lo que el motor usa de d_juego.c y de la app */
#ifndef MOTOR_D_H
#define MOTOR_D_H
#include "motor.h"
void D_Mensajes(void);
void D_Descansa(void);                                   /* la app: tras cada lectura larga de la SD */
void D_Escribe(int x, int y, const char *t, int n);      /* la app: n letras de t en v_fb; x -1: centrado */
#endif
