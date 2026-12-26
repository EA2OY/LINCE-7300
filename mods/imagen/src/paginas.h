/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: las paginas propias de SSTV / FAX: lo que se escribe sobre la foto y los horarios de fax */
#ifndef PAGINAS_H
#define PAGINAS_H
#include <stdint.h>
enum { MP_FOTO = 8, MP_HORAS };                          /* desde MP_PROPIA */
enum { FT_NADA, FT_CQ, FT_CONTESTA, FT_INFORME, FT_73, FT_LIBRE, FT_N };
extern volatile uint32_t foto_txt, foto_fsk;
extern char foto_su[12];                                 /* a quien se le manda; lo pone tambien el FSKID recibido */
void Pag_Carga(void);                                    /* hilo, al empezar, con los ajustes ya leidos */
void Pag_Hilo(void);
void Pag_Prepara(void);                                  /* antes de pintar o emitir */
const uint8_t *Pag_Capa(uint32_t x, uint32_t y);         /* el color del letrero en ese punto de la foto, o 0 */
int  Pag_Menu(int r);                                    /* lo que devuelve Men_Toca: 1 si era para estas paginas */
extern volatile uint32_t pag_cambio;                     /* sube cada vez que cambia el letrero */
#endif
