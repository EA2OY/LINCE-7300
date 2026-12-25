/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: de texto a tramas de JS8 y al reves, como JS8Call 2.x */
#ifndef TEXTO_H
#define TEXTO_H
#include "js8.h"
#define TXT_TRAMA 160                                             /* lo mas largo que sale de una trama */
#define TXT_TRAMAS 60u
/* de: quien la envia, o "" si la trama no lo dice; fin: suma de comprobacion que hay que mirar al acabar el mensaje (0 no) */
typedef struct { char txt[TXT_TRAMA], de[12]; uint8_t suma; } Txt_Leida;
int Txt_Lee(const Js8_Trama *t, Txt_Leida *o);                    /* 0: no es una trama valida */
/* las tramas del mensaje s (mayusculas); yo y loc: indicativo y locator. Cuantas, o 0 si no se puede. Usa el diccionario */
uint32_t Txt_Tramas(const char *yo, const char *loc, const char *s, uint32_t modo, Js8_Trama *o, uint32_t max);
void Txt_Suma(const char *s, uint32_t n, char out[4]);            /* las tres letras de comprobacion */
int  Txt_Indicativo(const char *s, uint32_t n, int *compuesto);
#endif
