/* Recepcion de FT8 / FT4 / FT2 en la IC-7300 (EA2OY, GPLv3). */
#ifndef RX_H
#define RX_H
#include <stdint.h>
#include <stdbool.h>
#include "ft8/decode.h"

/* 0 FT8, 1 FT4, 2 FT2. FT2 (Decodium, IU8LMC) es la trama de FT4 al doble de velocidad: simbolo de 24 ms,
 * tonos a 41,667 Hz, turnos de 3,75 s. Mismas Costas, mismo aleatorizador, mismo LDPC, BT 1. */
#ifdef LQ
enum { M_FT8, M_FT4, M_FT2, M_LQ16, M_COUNT };           /* LQ16: la trama de LQ8 a la mitad de velocidad. Simbolo de 320 ms, tonos a 3,125 Hz, turnos de 30 s */
#define M_LARGO M_LQ16                                   /* el de los bloques mas grandes */
#define NSPS_MAX 2560u
#else
enum { M_FT8, M_FT4, M_FT2, M_COUNT };
#define M_LQ16 99
#define M_LARGO M_FT8
#define NSPS_MAX 1280u
#endif
static inline int rx_es4(uint32_t mode) { return mode == M_FT4 || mode == M_FT2; }     /* cuatro tonos, trama de FT4 */
#define RX_FS 8000
static inline uint32_t rx_nsps(uint32_t mode) { return mode == M_FT2 ? 192u : mode == M_FT4 ? 384u : mode == M_LQ16 ? 2560u : 1280u; }
/* turno en cuartos de segundo */
static inline uint32_t rx_slot_q(uint32_t mode) { return mode == M_FT2 ? 15u : mode == M_FT4 ? 30u : mode == M_LQ16 ? 120u : 60u; }

/* rx_monitor.c, rx_decode.c */
extern float rx_symbol, rx_capture;
extern int rx_t_min, rx_t_max;
bool rx_decode_llr(int is_ft4, float *log174, int max_iterations, ftx_message_t *message, ftx_decode_status_t *status);

/* lo que ya se sabe de un mensaje (AP, como en WSJT-X): bits fijados y su valor, con el aleatorizador de FT4 aun sin poner */
typedef struct { uint8_t bits[10], mask[10]; } rx_ap_t;
int rx_ap_texto(rx_ap_t *ap, const char *texto, int bits, void *hash_if);       /* los primeros bits de ese mensaje, y su tipo; 0: no vale */
bool rx_decode_ap(int is_ft4, float *log174, const rx_ap_t *ap, int max_iterations, ftx_message_t *message, ftx_decode_status_t *status);
extern const rx_ap_t *rx_ap;                 /* rx_coh_decode prueba ademas estos, si con lo oido solo no sale */
extern int rx_ap_n;

/* antes de monitor_init: tiempos y margen de busqueda de un modo */
void rx_ldpc(const float llr[], int max_iters, uint8_t plain[], int *ok);
void rx_set_mode(uint32_t mode);
/* muestra (8 kHz, desde el principio del turno) en la que empieza la senal de un candidato */
int rx_start(uint32_t mode, int time_osr, int freq_osr, const ftx_candidate_t *c);

/* coh.c: a partir del audio, sumando en fase hasta 4 simbolos (FT8: 3). *hz y *start entran con los del
 * candidato y salen afinados. work: RX_COH_FLOATS numeros. */
#define RX_COH_FLOATS (2 * 16 * (105 + 4) + 8)
bool rx_coh_decode(const int16_t *x, int n, int nsps, float *hz, int *start, float *work, int max_iterations,
                   ftx_message_t *message, ftx_decode_status_t *status);
#endif
