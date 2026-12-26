/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - varios receptores CW a la vez: busca tonos telegrafiados en todo el paso de banda y pone un
 * decodificador (cw2.c) en cada uno. Sin memoria propia: todo en el bloque que da quien llama. */
#ifndef CWMULTI_H
#define CWMULTI_H
#include <stdint.h>
#define CWM_CH   6u
#define CWM_TEXT 128u              /* ultimos caracteres de cada canal; potencia de dos */
typedef struct {
    volatile uint32_t active;      /* oyendo una senal ahora */
    volatile uint32_t n;           /* caracteres recibidos en total */
    char text[CWM_TEXT];           /* anillo: el caracter k esta en text[k % CWM_TEXT] */
    volatile int32_t hz, wpm, snr;
} Cwm_View;
uint32_t Cwm_Bytes(void);
/* line(): una linea completa para el archivo (al callar la senal o al llenarse) */
void Cwm_Init(void *mem, void (*line)(uint32_t ch, int hz, int wpm, const char *text));
void Cwm_Feed(void *mem, const float *x, uint32_t n);      /* 12 kHz */
void Cwm_Clear(void *mem);                                 /* suelta todos los canales y borra el texto */
void Cwm_Mueve(void *mem, float hz);                       /* la radio se ha movido: todas suenan hz mas arriba */
void Cwm_Stop(void *mem);                                  /* entrega las lineas a medias */
const Cwm_View *Cwm_Get(const void *mem, uint32_t ch);
#endif
