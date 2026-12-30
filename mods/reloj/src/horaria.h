/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - senales horarias, de audio a 8 kHz. CHU: diez octetos a 300 baudios (2225 y 2025 Hz) del segundo 31 al 39; el ultimo bit
 * acaba a los 500 ms justos. WWV: golpe de 1000 Hz (1200 en Hawai) cada segundo y un codigo BCD de un bit por segundo en 100 Hz.
 * Sin llamadas a la radio: se prueba en el PC (tests/test_reloj_selcal.py). */
#ifndef HORARIA_H
#define HORARIA_H
#include <stdint.h>
typedef struct {
    uint8_t est;                                         /* 1 CHU, 2 WWV, 3 WWVH */
    uint8_t h, m, s;                                     /* UTC */
    uint16_t dia, ano;                                   /* 1..366; el ano, 0 si no se sabe */
    double n0;                                           /* la muestra en la que empieza ese segundo */
} Trama_H;
void Ho_Empieza(void (*trama)(const Trama_H *t));
void Ho_Mete(const int16_t *x, uint32_t n);
extern uint32_t ho_n;                                    /* muestras metidas */
extern uint32_t ho_chu_octetos;                          /* octetos bien enmarcados de CHU */
extern float ho_golpe;                                   /* los golpes de cada segundo, sobre el ruido: mas de 4, seguro */
extern int ho_fase;                                      /* centesima en la que empieza el segundo (muestra / 80 % 100); -1 no se sabe */
extern uint8_t ho_hawai;
extern int8_t ho_bits[60]; extern uint32_t ho_nb;        /* WWV: los ultimos 60 bits, 0, 1, 2 marca, -1 no se oye; ho_nb, el siguiente */
#endif
