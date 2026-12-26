/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - balizas NCDXF/IARU. 18 balizas se turnan cada 10 s en cinco bandas: cada una manda su indicativo a 22 palabras por minuto y
 * cuatro rayas. Se busca el indicativo que toca, no una senal cualquiera. Horario y lista: ncdxf.org/beacon (diciembre de 2026). */
#ifndef BALIZAS_H
#define BALIZAS_H
#include <stdint.h>
#define BAL_N 18u
#define BAL_B 5u
typedef struct { const char *call, *es, *en, *grid; } Baliza;
extern const Baliza bal[BAL_N];
extern const uint32_t bal_hz[BAL_B];
uint32_t Bal_Bytes(void);
void     Bal_Init(void *mem);
uint32_t Bal_Toca(uint32_t seg, uint32_t banda);         /* seg: del ciclo de 180 */
void     Bal_Mete(void *mem, const int16_t *x, uint32_t n, float hz);    /* 12 kHz; hz: donde cae la portadora en el audio */
uint32_t Bal_Ahora(const void *mem);                     /* contador de trozos de 20 ms */
/* se llama 7 s despues de empezar su turno, que fue en el trozo t0. 1: es ella; *db, en 2500 Hz; *ms: cuanto llega tarde */
int      Bal_Mira(const void *mem, uint32_t t0, uint32_t cual, int32_t *db, int32_t *ms, float *parecido);
#endif
