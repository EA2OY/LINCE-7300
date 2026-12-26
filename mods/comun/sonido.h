/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - sonido propio por el altavoz, sin transmitir. La radio reproduce un WAV de silencio de la SD por su camino de
 * escuchar grabaciones (parches/sdk-sonido.patch) y en on_play se cambian sus muestras. Con el VOX puesto no suena: el altavoz podria
 * hacer transmitir a la radio por el microfono. */
#ifndef SONIDO_H
#define SONIDO_H
#include <stdint.h>
enum { SON_SQ, SON_SENO, SON_RUIDO };
typedef struct { uint16_t hz, ms; } Son_Nota;            /* hz 0: silencio; ms 0: fin */
extern volatile uint32_t son_on, son_vol;                /* son_on: lo pide la app. vol 0-4 */
#ifdef SON_RICO                                          /* JUEGOS: acompanamiento, pausa y musica grabada */
extern volatile uint32_t son_espera;                     /* ms de silencio antes de la siguiente Son_Musica */
extern volatile uint32_t son_quieto;                     /* 1: la musica se para donde esta */
void Son_Acomp(const char *ac, uint32_t corchea, int32_t ini);   /* un acorde cada 4 corcheas: letra minuscula menor, mayuscula mayor (B: si bemol, H: si). corchea en ms; ini: corcheas de anacrusa */
int32_t Son_Grabado(void);                               /* la pone la app: la siguiente muestra de su WAV, o 0 */
#endif
void Son_Hilo(void);                                     /* hilo: crea el WAV la primera vez */
void Son_Tick(uint32_t ms);                              /* ui.tick */
int  Son_Suena(void);                                    /* 1: la radio esta reproduciendo */
const char *Son_Aviso(void);                             /* por que no suena, o "" */
void Son_Nota1(uint32_t hz, uint32_t ms, uint32_t forma);/* un efecto; corta el anterior */
void Son_Notas(const Son_Nota *n, uint32_t forma);       /* varios seguidos */
void Son_Musica(const Son_Nota *n, uint32_t pct);        /* se repite; 0: ninguna. pct: velocidad, 100 la normal */
/* morse: hasta SON_VOCES a la vez */
#define SON_VOCES 3u
void Son_Morse(uint32_t voz, const char *t, uint32_t ppm, uint32_t ppm_ef, uint32_t hz, uint32_t vol);   /* ppm_ef: con las pausas alargadas */
int  Son_MorseBusy(void);
extern volatile uint32_t son_raya;                       /* 1 mientras hay tono: para la luz */
const char *Son_Codigo(char c);                          /* ".-" o 0 */
void Son_Fresco(void);                                   /* entre dos textos: si el WAV esta cerca del final, que empiece otra vez ahora */
void Son_Calla(void);
#endif
