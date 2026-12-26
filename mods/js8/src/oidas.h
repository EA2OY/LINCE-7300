/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: JS8: estaciones oidas, ordenes con un toque, buzon y contestacion automatica */
#ifndef OIDAS_H
#define OIDAS_H
#include <stdint.h>
enum { MP_OIDAS = 11, MP_ORDEN, MP_BUZON, MP_LEER };     /* detras de las de contacto.inc */
/* en oidas.inc */
extern volatile uint32_t oid_auto, oid_nuevos, oid_n;    /* oid_auto: contestar solo; apagado siempre al abrir la app */
void Oid_Carga(void);                                    /* hilo, despues de Con_Carga */
void Oid_Oida(const char *de, const char *txt, int snr, float hz);       /* hilo: una trama con remitente */
void Oid_Mensaje(const char *txt, int snr, int entero);  /* hilo: un mensaje acabado */
const char *Oid_Respuesta(uint32_t seg);                 /* ui.tick: lo que hay que contestar, una sola vez, o 0 */
void Oid_Toque(void);                                    /* hay alguien delante de la radio */
/* en main.c */
uint32_t Js_Seg(void);
const char *Js_Ultimo(void);                             /* lo ultimo emitido */
int  Js_Manda(const char *call, const char *t, int snr); /* 0: ahora no se puede */
void Js_Escribe(const char *call, const char *sigue, int snr);
void Js_Borra(void);
#endif
