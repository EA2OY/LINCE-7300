/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: a quien se ha trabajado, por banda y modo, y el lector del log ADIF */
#ifndef TRABAJADOS_H
#define TRABAJADOS_H
#include <stdint.h>
#ifdef LQ
#define TR_OTRO 4u                                       /* un modo que no es de los nuestros */
#else
#define TR_OTRO 3u                                       /* un modo que no es FT8, FT4 ni FT2 */
#endif
enum { TR_ALGUNA = 1, TR_BANDA = 2, TR_IGUAL = 4 };      /* alguna vez; en esta banda; en esta banda y modo */
#define TR_CUBOS 1024u
#define TR_POR   8u
typedef struct { uint32_t h; uint16_t m[TR_OTRO + 1u]; } Tr_Uno;     /* h: el indicativo resumido (0: libre); m: bandas de cada modo */
#define TR_BYTES (TR_CUBOS * TR_POR * sizeof(Tr_Uno))    /* 98 kB: hasta 8192 indicativos */

void Tr_Memoria(void *p);                                /* TR_BYTES, o 0; la deja vacia */
int  Tr_Banda(uint32_t hz);                              /* 0..15; 15 = ninguna */
const char *Tr_NombreBanda(uint32_t hz);                 /* "20m", o "" */
void Tr_Apunta(const char *call, int banda, uint32_t modo);
uint32_t Tr_Mira(const char *call, int banda, uint32_t modo);
uint32_t Tr_Cuantos(void);
/* paises, por su numero en CTY.BIN */
#define TR_PAISES 512u
void Tr_Pais(uint32_t ent);
int  Tr_PaisVisto(uint32_t ent);
int  Tr_PaisPendiente(const char *call);                 /* 1 la primera vez que se pregunta por un indicativo apuntado */

/* quien emite un mensaje de FT8: 1 si se sabe */
int  Tr_Emisor(const char *texto, char out[12]);
int  Tr_EsCall(const char *s);
/* el mensaje doble de una expedicion (Fox): "K1ABC RR73; W9XYZ <KH1/KH7Z> -08": acaba con a y le da el informe a b */
int  Tr_Zorro(const char *t, char a[12], char b[12], char zorro[12], char inf[4]);
int32_t Tr_Distancia(const char *a, const char *b);      /* km entre dos locator de 4, o -1 */

/* ADIF letra a letra, a prueba de archivos rotos y de los de otros programas */
typedef struct {
    uint8_t est, nn, nv;
    uint32_t quedan;
    char nom[10], val[12];
    char call[12], band[6], mode[8], sub[8], freq[12];
} Adif;
int  Adif_Byte(Adif *a, char c);                         /* 1: registro completo en a->call, band... */
int  Adif_Banda(const Adif *a);
uint32_t Adif_Modo(const Adif *a);
void Adif_Otro(Adif *a);                                 /* tras un registro: vacia los campos */
#endif
