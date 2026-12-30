/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: teclado a pantalla completa */
#ifndef TECLADO_H
#define TECLADO_H
#include <stdint.h>
enum { TEC_NADA, TEC_VOLVER, TEC_OK, TEC_MACRO };         /* TEC_MACRO + n */
#define TEC_MACROS 4u
extern volatile uint32_t tec_abierto;
/* texto: se edita en su sitio, hasta max letras. macros: TEC_MACROS rotulos, o 0 */
void Tec_Abre(const char *titulo, char *texto, uint32_t max, const char *ok, const char *const *macros);
void Tec_Cierra(void);
void Tec_Bus(uint32_t abierta);                          /* en cada ui.tick: el teclado USB, por LINCE-BUS */
extern void (*tec_fuera)(int k);                         /* una tecla con el teclado cerrado */
int  Tec_Dibuja(uint32_t repinta);                       /* ui.tick, con la capa oculta mientras devuelva 0 */
int  Tec_Toca(uint32_t x, uint32_t y);
void Tec_Pon(const char *s);                             /* escribe donde esta el cursor */
extern int (*tec_vale)(char c);                          /* que signos admite el modo; 0: todos. Vale hasta el proximo Tec_Abre */
#endif
