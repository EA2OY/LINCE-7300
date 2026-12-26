/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - RTTY (45,45 baudios, 170 Hz) y PSK31 / PSK63: receptor a 12 kHz y emisor a 8 kHz. Sin memoria propia el receptor. */
#ifndef TELETIPO_H
#define TELETIPO_H
#include <stdint.h>
#include "olivia.h"
enum { TTY_RTTY, TTY_PSK31, TTY_PSK63, TTY_MODES };
extern const char *const tty_mode[TTY_MODES];
#define TTY_CH   6u                 /* estaciones a la vez */
#define TTY_TEXT 128u               /* ultimas letras de cada una; potencia de dos */
#define TTY_LIN  72u
typedef struct {
    Olv_View v;
    volatile uint32_t n;            /* letras en total; la k esta en text[k % TTY_TEXT] */
    char text[TTY_TEXT];
} Tty_Can;
uint32_t Tty_Bytes(void);
/* Lee hasta seis estaciones a la vez. put(): las letras de la elegida (la mas fuerte, mientras no se diga otra);
 * linea(): las de las demas, por lineas, para el archivo; puede ser 0 */
void Tty_Init(void *mem, uint32_t mode, int center_hz, void (*put)(char c), void (*linea)(uint32_t ch, int hz, const char *t));
void Tty_Feed(void *mem, const float *x, uint32_t n);
void Tty_Otra(void *mem);                                    /* pasa a la siguiente que se lea; si no hay, suelta esta y busca */
void Tty_Elige(void *mem, uint32_t ch);
uint32_t Tty_Elegida(const void *mem);
uint32_t Tty_Repite(const void *mem);                        /* dentro de put(): letras viejas, al cambiar de estacion */
void Tty_Mueve(void *mem, float hz);                         /* la radio se ha movido: todas suenan hz mas arriba */
void Tty_Para(void *mem);                                    /* entrega las lineas a medias */
const Olv_View *Tty_Get(const void *mem);                    /* la elegida */
const Tty_Can *Tty_Canal(const void *mem, uint32_t ch);
uint32_t Ttx_Init(uint32_t mode, int32_t hz, const char *texto);      /* como olivia_tx.h */
int16_t  Ttx_Muestra(int *fin);
uint32_t Ttx_Letras(void);
#endif
