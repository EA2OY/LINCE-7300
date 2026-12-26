/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (C) 2026 Hany El Imam - 1KO125 firmware for the Xiegu X6100 (src/dsc/dsc_decoder.h de x6100_gui). Cambios de EA2OY: ver dsc.c.
 */
#ifndef DSC_H
#define DSC_H
#include <stdbool.h>
#include <stdint.h>

#define DSC_MAX_SYMBOLS 64             /* de los especificadores de formato a la comprobacion */

typedef struct {
    int   sym[DSC_MAX_SYMBOLS];        /* las dos copias juntas; -1: no se lee */
    int   n;
    int   raw_total, raw_valid;        /* caracteres recibidos, y cuantos con la comprobacion bien */
    int   repaired;                    /* recuperados con la segunda copia */
    float center_hz;                   /* desvio del demodulador que la leyo */
    bool  ecc_ok;
    int   unsure;                      /* los que no llegaron iguales dos veces */
    bool  verified;                    /* de fiar: comprobacion bien, como mucho un caracter dudoso y campos con sentido */
    double start_t;
} dsc_message_t;

typedef void (*dsc_message_cb_t)(const dsc_message_t *msg, void *user);
typedef struct dsc_decoder dsc_decoder_t;

unsigned dsc_decoder_bytes(void);
dsc_decoder_t *dsc_decoder_init(void *mem, float centro, dsc_message_cb_t cb, void *user);
void dsc_decoder_process(dsc_decoder_t *d, const float *x, int n);      /* 12 kHz; n, multiplo de 5 si puede ser */
void dsc_decoder_flush(dsc_decoder_t *d);                                /* suelta la que este a medias */

/* dsc_texto.c: la llamada en lineas de 38 letras como mucho; devuelve cuantas. canal: la frecuencia DSC en Hz, o 0 */
#define DSC_LINEAS 7
enum { DSC_RUTINA, DSC_SEGURIDAD, DSC_URGENCIA, DSC_SOCORRO };
uint32_t Dsc_Texto(const dsc_message_t *m, uint32_t ingles, uint32_t canal, char l[DSC_LINEAS][39], uint32_t *clase);
#endif
