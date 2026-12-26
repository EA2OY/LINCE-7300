/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - FSKID: el indicativo que MMSSTV y otros mandan detras de la foto. 22 ms por bit, 1900 Hz = 1 y 2100 Hz = 0,
 * letras de 6 bits (ASCII - 32) con el bit bajo primero: 2A, indicativo, 01 y el XOR de las letras. */
#ifndef FSKID_H
#define FSKID_H
#include <stdint.h>
#define FSK_MAX 17u
void Fsk_Empieza(void);                                  /* al acabar una foto */
int  Fsk_Oye(const float *x, uint32_t n, char out[FSK_MAX + 1u]);        /* 12 kHz; 1: ya esta en out */
/* emision: la nota que toca en el milisegundo t; dura lo que diga Fsk_Dura */
float Fsk_Dura(const char *call);                        /* ms; 0 si call es "" */
float Fsk_Nota(const char *call, float t);
#endif
