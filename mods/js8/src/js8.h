/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - JS8: la trama (LDPC 174,87 y CRC de 12 bits), el receptor y el emisor, a 8 kHz.
 * El formato es el de JS8Call (GPL-3, (C) 2018 Jordan Sherer KN4CRD); el codigo es propio. */
#ifndef JS8_H
#define JS8_H
#include <stdint.h>
enum { JS8_NORMAL, JS8_RAPIDO, JS8_TURBO, JS8_LENTO, JS8_MODOS };
typedef struct { uint16_t nsps, turno, espera; } Js8_Modo;       /* muestras por simbolo; turno en s; espera en ms */
extern const Js8_Modo js8_modo[JS8_MODOS];
#define JS8_NN 79
enum { JS8_PRIMERA = 1, JS8_ULTIMA = 2, JS8_DATOS = 4 };         /* los tres bits sueltos de la trama */
typedef struct { uint8_t b[9], tipo; } Js8_Trama;
void Js8_Tonos(const Js8_Trama *t, uint32_t modo, uint8_t tonos[JS8_NN]);

/* ---- recepcion ---- */
#define JS8_ANILLO 262144u                                        /* muestras; potencia de dos: 32,7 s */
#define JS8_CAND   80
typedef struct { Js8_Trama t; float hz; int16_t snr, dt; } Js8_Oida;     /* dt: ms de retraso */
uint32_t Js8_Bytes(void);                                         /* memoria que hay que dar a Js8_Init, a cero */
void Js8_Init(void *mem, const int16_t *anillo);
void Js8_Turno(uint32_t modo, uint32_t de);                       /* empieza un turno en la muestra de */
int  Js8_Avanza(uint32_t wr);                                     /* 1: ya esta todo el audio del turno */
void Js8_Busca(const volatile uint32_t *wr, void (*sale)(const Js8_Oida *));
void Js8_Nada(void);                                              /* olvidar el turno en marcha */

/* ---- emision ---- */
void    Js8_Emite(const Js8_Trama *t, uint32_t modo, float hz);
int16_t Js8_Muestra(int *fin);
#endif
