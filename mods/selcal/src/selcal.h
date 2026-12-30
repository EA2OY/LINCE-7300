/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - SELCAL: dos pulsos de un segundo, con dos tonos a la vez cada uno, separados 0,2 s (OACI, Anexo 10). Audio a 8 kHz.
 * Los 16 tonos de siempre (A a S) y los 16 de SELCAL 32 (T a Z y 1 a 9), que van en medio de los otros. Admite el dial corrido.
 * Sin llamadas a la radio: se prueba en el PC (tests/test_reloj_selcal.py). */
#ifndef SELCAL_H
#define SELCAL_H
#include <stdint.h>
#define SC_N 32u
extern const char SC_L[SC_N + 1u];                       /* las letras, de grave a agudo */
extern float sc_niv[SC_N];                               /* 0..1, cada tono ahora: para la pantalla */
extern uint32_t sc_pulso;                                /* 1: se esta oyendo un par de tonos */
void Sc_Empieza(void (*codigo)(const char *c, int corrido_hz));      /* c: "ABCD" */
void Sc_Mete(const int16_t *x, uint32_t n);
#endif
