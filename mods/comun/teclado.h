/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: teclado a pantalla completa y datos de la estacion */
#ifndef TECLADO_H
#define TECLADO_H
#include <stdint.h>
enum { TEC_NADA, TEC_VOLVER, TEC_OK, TEC_MACRO };         /* TEC_MACRO + n */
#define TEC_MACROS 4u
extern volatile uint32_t tec_abierto;
/* texto: se edita en su sitio, hasta max letras. macros: TEC_MACROS rotulos, o 0 */
void Tec_Abre(const char *titulo, char *texto, uint32_t max, const char *ok, const char *const *macros);
void Tec_Cierra(void);
int  Tec_Dibuja(uint32_t repinta);                       /* ui.tick, con la capa oculta mientras devuelva 0 */
int  Tec_Toca(uint32_t x, uint32_t y);
void Tec_Pon(const char *s);                             /* escribe al final */
/* hilo: clave ("mycall", "mygrid") de esta app o, si esta vacia, de FT8.SET */
void Dat_Lee(const char *clave, char *out, uint32_t size);
int  Dat_Indicativo(const char *s);                      /* 1 si puede serlo */
int  Dat_Locator(const char *s);                         /* AA00 */
#endif
