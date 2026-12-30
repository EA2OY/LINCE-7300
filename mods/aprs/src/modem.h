/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - recepcion de paquetes AX.25 a 300 baudios (HF, 1600 y 1800 Hz) y 1200 (FM, 1200 y 2200 Hz), de audio a 8 kHz.
 * Varios demoduladores a la vez: a 300, cinco corridos de 40 en 40 Hz, por si el dial no esta fino; a 1200, tres con distinto peso
 * para el tono agudo. Escrito desde las normas AX.25 2.2 y RFC 1662. Sin llamadas a la radio: se prueba en el PC. */
#ifndef MODEM_H
#define MODEM_H
#include <stdint.h>
#define PK_MAX 332u
void Pk_Empieza(uint32_t baudios, void (*trama)(const uint8_t *b, uint32_t n, int corrido));   /* n: sin el FCS */
void Pk_Mete(const int16_t *x, uint32_t n);
int  Pk_Ocupado(void);                                   /* se esta recibiendo algo que parece una trama */
extern uint32_t pk_buenas, pk_malas;
extern float pk_nivel;                                   /* 0..1 */
uint16_t aprs_fcs(const uint8_t *p, uint32_t n);
#endif
