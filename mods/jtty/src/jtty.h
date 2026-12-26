/* SPDX-License-Identifier: GPL-3.0-or-later - EA2OY: JTTY, receptor y emisor a 8 kHz */
#ifndef JTTY_H
#define JTTY_H
#include "jt_trama.h"
#define JT_ANILLO 65536u                                 /* muestras; potencia de dos: 8,2 s */
#define JT_SLOTS  12
typedef struct {
    uint32_t id, ini, sigue;                             /* ini: donde empezo; sigue: donde debe empezar la trama siguiente */
    float hz;                                            /* del tono mas bajo */
    int16_t snr;
    uint8_t abierto, hueco, acabado, mirada, tramas;     /* hueco: falta un trozo */
    char text[JTTY_MSG_MAX + 1];
} Jt_Msg;
uint32_t Jt_Bytes(void);
void Jt_Init(void *mem, const int16_t *anillo, void (*sale)(const Jt_Msg *));       /* mem, a cero */
void Jt_Vuelta(const volatile uint32_t *wr);             /* en el hilo, a menudo: hace lo que toque */
void Jt_Olvida(uint32_t wr);                             /* lo oido hasta aqui no vale (cambio de banda, o emitiendo) */
extern volatile uint32_t jt_tarde;                       /* veces que no ha dado tiempo */
/* ---- emision ---- */
uint32_t Jt_Emite(const jtty_payload_t *p, uint32_t n, float hz);        /* las muestras que va a durar */
int16_t  Jt_Muestra(int *fin);
#endif
