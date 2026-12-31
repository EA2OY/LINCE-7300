/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: de HTML a una tira de texto con marcas. Sin nada de la radio: se prueba en el PC */
#ifndef HTML_H
#define HTML_H
#include <stdint.h>
/* la tira: letras (Latin-1, de 32 en adelante; 0x80, el euro) y marcas, cada una con sus octetos detras */
enum { M_ESTILO = 1, M_ENLACE, M_FIN_E, M_LINEA, M_PARRAFO, M_RAYA, M_FOTO, M_CAMPO, M_MAS, M_MENOS, M_PUNTO, M_CELDA, M_N };
extern const uint8_t M_LARGO[32];                        /* cuantos octetos lleva cada marca: ESTILO 1, ENLACE 2, FOTO 2, CAMPO 1, PUNTO 1 */
enum { ES_NEGRITA = 1, ES_FIJA = 2, ES_SUAVE = 4 };      /* y el nivel del titulo, por 8; siempre con 0x80 */
enum { C_TEXTO, C_OCULTO, C_ENVIA, C_MARCA, C_RADIO, C_LISTA };
#define N_ENL 1500u
#define N_CAM 48u
typedef struct { uint32_t de; uint16_t n; } Trozo;       /* en el HTML */
typedef struct { uint8_t tipo, form, si; char nombre[32], valor[64], rot[24]; Trozo opc; } Campo;      /* opc: lo de dentro de <select>; rot: lo que se ve de la elegida */
typedef struct { Trozo a; uint8_t post; } Form;
typedef struct {
    uint8_t *d; uint32_t n, cabe;                        /* la tira */
    char titulo[96];
    Trozo base, salta;                                   /* <base>, y a donde manda <meta refresh> */
    Trozo enl[N_ENL]; uint32_t n_enl;                    /* enlaces y fotos */
    Campo cam[N_CAM]; uint32_t n_cam;
    Form fo[12]; uint32_t n_fo;
    uint32_t contenido, ancla;                           /* donde empieza lo importante (<main>, <article> o <h1>), y el id que se busca; ~0: no hay */
} Pagina;
void Ht_Lee(Pagina *p, const uint8_t *h, uint32_t n, const char *ancla);
uint32_t Ht_Texto(const uint8_t *h, Trozo t, char *o, uint32_t cabe);      /* un atributo, con sus &amp; resueltos. Devuelve el largo */
int  Ht_Opcion(const uint8_t *h, Trozo t, uint32_t i, char *rotulo, uint32_t r, char *valor, uint32_t v);      /* la opcion i de una lista: 0 no hay, 1, 2 si es la elegida */
int  Ht_Junta(const char *base, const char *rel, char *o, uint32_t cabe);  /* una direccion a partir de otra. 0: no vale (javascript:, mailto:, muy larga) */
#endif
