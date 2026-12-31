/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: EMULA, lo comun a todas las maquinas */
#ifndef EMU_H
#define EMU_H
#include <stdint.h>
#include <string.h>
#define EW 320                                           /* ancho de una fila del dibujo */
#define EH 240
enum { B_ARR = 1, B_ABA = 2, B_IZQ = 4, B_DER = 8, B_A = 16, B_B = 32, B_C = 64, B_X = 128, B_Y = 256, B_Z = 512, B_START = 1024, B_SEL = 2048 };
/* lo que ve la app */
extern uint8_t *em_px;                                   /* EW x EH; numeros de color de la maquina */
extern int em_w, em_h;                                   /* lo que se usa */
extern uint32_t *em_pal;                                 /* RGB, 256. En ic_alloc: la memoria de la app va justa */
extern void *md_al;                                      /* MD_AL octetos para Mega Drive, tambien */
#define MD_AL (3u * 48u * 6u)
extern int em_npal;
extern volatile int em_pal_n;                            /* cambia cuando cambia algun color */
extern uint32_t em_botones, em_bot2;                    /* el segundo, solo con mandos USB */
extern int em_pinta;                                     /* 0: esta vuelta no hace falta dibujar */
extern int em_zapper, em_zx, em_zy, em_zt;               /* la pistola: puesta, donde apunta y si dispara */
void Au(int32_t v);                                      /* una muestra, a 8 kHz */
extern int em_mudo;                                      /* sin sonido elegido: no hace falta calcularlo */
#define AU_HZ 8000u
/* memoria: un trozo grande que se reparte al cargar */
void *Ar_Pide(uint32_t n);                               /* a cero; 0 si no cabe */
uint32_t Ar_Queda(void);
void Ar_Monta(void *a, uint32_t na, void *b, uint32_t nb);      /* los dos trozos de la radio, una vez */
void Ar_Vacia(void);                                     /* al cambiar de cartucho */
/* el cartucho, por paginas de 8 KB: entero en memoria si cabe; si no, se va leyendo de la tarjeta */
#define PG 8192u
extern uint32_t rom_tam;                                 /* sin la cabecera */
uint8_t *Pg(uint32_t n);                                 /* esa pagina. Vale mientras no se pidan muchas mas */
extern int rom_entera;
extern uint8_t **rom_tabla;                              /* donde esta cada pagina, o 0: para leer deprisa */
extern uint32_t rom_paginas;
extern int (*rom_archivo)(uint32_t a, uint8_t *d, uint32_t n);      /* lee del archivo; 1 bien */
extern void (*rom_avance)(uint32_t hecho, uint32_t total);
extern int rom_error;                                    /* no se ha podido leer un trozo */
void Rom_Descansa(void);                                 /* una vez por cuadro: para saber que paginas se usan */
/* cada maquina */
typedef struct {
    const char *nombre;
    int  (*carga)(const uint8_t *cab, uint32_t n);       /* cab: el principio del archivo, sin recortar. 1 bien; 0 no se puede */
    void (*reinicia)(void);
    void (*cuadro)(void);
    void (*rehace)(void);                                /* tras leer una partida guardada: punteros y colores */
    void *(*estado)(uint32_t *n);                        /* lo que hay que guardar */
    void *(*pila)(uint32_t *n);                          /* la memoria con pila del cartucho; n 0: no tiene */
} Maquina;
extern const Maquina m_nes, m_gb, m_sms, m_md, m_neo;                 /* m_neo: en mods/neogeo */
extern uint32_t rom_salta;                               /* octetos de cabecera que no son del cartucho: lo pone carga antes de pedir paginas */
extern int rom_smd;                                      /* el cartucho viene mezclado (.SMD) */
int Rom_Trozo(uint32_t a, uint8_t *d, uint32_t n);        /* lee del principio, ya sin mezclar (hasta una pagina), antes de repartir */
int Rom_Prepara(void);                                   /* carga, cuando ya ha pedido su memoria: reparte la que queda */
extern int em_ntsc;                                      /* 0: europea, si la maquina lo distingue */
extern int em_region;                                    /* lo elegido: 0 la que diga el cartucho, 1 America, 2 Japon, 3 Europa */
extern int em_seis;                                      /* mando de seis botones */
extern uint32_t em_fps100;                               /* cuadros por segundo x 100: lo pone reinicia */
extern char em_ext[6];                                   /* extension del archivo, en mayusculas */
/* rom de menos de una pagina o que no es multiplo: se repite */
/* cuatro puntos de una vez: el bit alto de los cuatro, en el primer octeto */
typedef uint32_t __attribute__((aligned(1), may_alias)) P4;
#define X4(v) ((uint32_t)(v) * 0x01010101u)
static inline void Copia(void *d, const void *s, uint32_t n)      /* multiplo de 4 */
{
    P4 *p = d; const P4 *q = s;
    for (P4 *const e = p + n / 4u; p < e;) *p++ = *q++;
}
extern const uint32_t N4[32];                            /* 0 a 15, de izquierda a derecha; 16 a 31, al reves */
#define RAPIDO __attribute__((optimize("O2")))
#endif
