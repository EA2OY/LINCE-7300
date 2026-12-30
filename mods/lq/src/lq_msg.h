/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - los mensajes de LQ16 / LQ8 / LQ4 / LQ2 (Luis Quesada, HB9IPH; lq8.org), 77 bits. Hecho a partir de su biblioteca lq_lib
 * (MIT), confirmacion 2470241 del 29-12-2026. Se comprueba con sus vectores (tests/test_lq.py). Sin llamadas a la radio. */
#ifndef LQ_MSG_H
#define LQ_MSG_H
#include <stdint.h>
#define LQ_TXT 36u                                       /* con el cero */
int  Lq_Cifra(const char *texto, uint8_t p[10]);         /* 0: no cabe */
int  Lq_Lee(const uint8_t p[10], char texto[LQ_TXT]);    /* 0: no vale. Los indicativos que llegan como numero, si se han oido antes; si no, "<...>" */
void Lq_Apunta(const char *call);                        /* recordar ese indicativo */
void Lq_Mio(const char *call);                           /* el propio: no se olvida nunca */
uint32_t Lq_Num24(const char *call);
uint32_t Lq_Num16(const char *call);
int  Lq_Normal(const char *call);                        /* 1: de los corrientes, con o sin /P */
#endif
