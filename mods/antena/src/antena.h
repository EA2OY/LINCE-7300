/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ANTENA, analizador de antena con los medidores de la radio */
#ifndef ANTENA_H
#define ANTENA_H
#include <stdint.h>
#include "ic705.h"
#include "../../comun/datos.h"
#include "../../comun/voz.h"
#include "../../comun/panel/lienzo.h"

/* ---- medir (medir.c): lo unico que transmite ---- */
#define TONO    1500u                                    /* la portadora sale a esto del dial, justo en la frecuencia que se mide */
#define N_PUN   45u
#define SIN_RHO 0xFFFFu
enum { P_NADA, P_BIEN, P_OCUPADA, P_NEGADA };            /* ocupada: habia alguien, y no se transmitio; negada: la radio no transmite ahi */
typedef struct { uint32_t hz; uint16_t rho; uint8_t st, banda; } Punto;      /* rho: de 0 a 4096, lo que vuelve */
enum { F_NADA, F_LEE, F_GUARDA, F_PON, F_VOZ, F_AFINA, F_COMPRUEBA, F_ESCUCHA, F_PIDE, F_EMITE, F_DESCANSA, F_DEVUELVE, F_BORRA };
enum { FIN_NO, FIN_BIEN, FIN_PARADO, FIN_ROE, FIN_SINPOT, FIN_MUCHA, FIN_TEMP, FIN_TX, FIN_RADIO, FIN_SD, FIN_VOZ, FIN_FREC, FIN_TIEMPO, FIN_DEVUELTO, FIN_OCUPADO };
typedef struct {
    uint8_t w, corte, escucha, acop, np, antena, banda, ancho, todas_l, todas_h, probada, libre;
} Cfg;
extern Cfg cfg;
extern const uint8_t VATIOS[4];                          /* 5 10 20 30 */
extern const uint16_t CORTES[4];                         /* ROE x 100; 0: no corta */
extern Punto M_p[N_PUN];
extern volatile uint32_t M_fase, M_fin, M_i, M_n;        /* M_i: por cual va */
extern volatile uint32_t M_aire, M_tope, M_mal;          /* ms de emision; ROE a la que corta; no se pudo devolver algo */
extern uint32_t M_temp, M_vd, M_po, M_dir, M_ref, M_w;   /* del ultimo golpe */
extern uint32_t ahora;                                   /* ms */
uint32_t M_vatios(void);                                 /* los que se van a usar */
int  M_Empieza(uint32_t n);                              /* con M_p[].hz puestos; 0 si no puede */
void M_Para(void);
void M_Paso(void);                                       /* ui.tick */
void M_Hilo(void);                                       /* hilo */
void M_Cierra(void);                                     /* on_stop: lo que se pueda devolver ya */
void M_Hecho(uint32_t i);                                /* lo pone main.c: un punto mas */
int  civ(const uint8_t *c, uint32_t n, uint8_t *a, uint32_t max);
int32_t civ_num(uint8_t a, uint8_t b);                   /* un nivel o medidor, 0..255; -1 no; -2 ocupada */
uint32_t roe(uint32_t rho);                              /* x 100, hasta 9999 */
int  En_banda(uint32_t hz);                              /* en banda de radioaficionado (region 1) */

/* ---- datos y cuentas (main.c, cuentas.c) ---- */
#define N_BAN 12u
typedef struct { const char *n; uint32_t lo, hi; } Banda;
extern const Banda BAN[N_BAN];
typedef struct { uint8_t n, banda, dia, mes, hora, min, w, si; Punto p[N_PUN]; } Medida;
extern Medida med, otra;                                 /* la de ahora, y la de comparar */
typedef struct { uint8_t si, banda, dia, mes, hora, min; uint16_t roe; uint32_t lo, hi, hz; } Hueco;
#define N_HUE 8u
extern Hueco hue[N_HUE];
typedef struct { uint16_t rho; uint8_t st; uint32_t hz; } Mejor;
extern Mejor tod[N_BAN];
#define N_HIS 60u
extern uint16_t his[N_HIS];                              /* ajuste: las ultimas lecturas, rho */
extern uint32_t his_n;
uint32_t Rho_en(const Medida *m, uint32_t hz);           /* entre puntos; SIN_RHO si no se sabe */
int  Minimo(const Medida *m, uint32_t *hz, uint32_t *rho);       /* 0 no hay; 1 dentro; 2 en un extremo: el de verdad esta fuera */
uint32_t Ancho(const Medida *m, uint32_t tope, int *abierto);    /* Hz por debajo de esa ROE alrededor del minimo; abierto: sigue mas alla */
int32_t Retorno(uint32_t rho);                           /* perdidas de retorno, en decimas de dB */
int32_t PerdidaRoe(uint32_t rho);                        /* lo que se pierde por la ROE, en centesimas de dB */
int32_t Largo(uint32_t hz_es, uint32_t hz_quiero, int vertical);         /* cm que hay que alargar (o acortar, si sale negativo) */
char *F_num(char *b, uint32_t v);
char *F_mhz(char *b, uint32_t hz);                       /* 7.100 */
char *F_roe(char *b, uint32_t r100);
char *F_dec(char *b, int32_t decimas);

/* ---- pantallas (vistas.c) ---- */
enum { V_BANDA, V_TODAS, V_AJUSTE, V_DATOS, V_SD, V_OPC, V_ELIGE, V_PLAN, V_MEDID };
enum { A_NADA, A_VISTA, A_MEDIR, A_EMITIR, A_CANCELA, A_ELIGE, A_BANDA, A_ANCHO, A_PUNTOS, A_W, A_CORTE, A_ESCUCHA, A_ACOP, A_ANTENA, A_IDIOMA, A_AYUDA, A_CIERRA, A_CURVA, A_COL,
       A_BANDAS, A_FREC, A_HUECO, A_GUARDA, A_VER, A_COMPARA, A_BORRA, A_CALL, A_MEDID, A_APUNTA, A_QUITA };
extern volatile uint32_t vista, volver, eligiendo, marca_sel, slot, seguro, cambio, plan_que;
extern uint32_t marca[2], obj_hz;                        /* las dos marcas; la frecuencia del ajuste */
extern volatile uint32_t acoplador;                      /* 1: puesto en la radio */
void Z_pon(int x, int y, int w, int h, int a, int g);
void Foto(void);                                         /* antes de Pinta: lo que se va a ensenar */
void Pinta(void);                                        /* la pantalla entera, en lo que toque de lienzo */
/* los medidores, cuando transmite el operador */
typedef struct { uint32_t tx, dir, ref, rho, temp, lecturas; int32_t po, sw, vd, id; uint32_t max_dir, igual, filas; } Medidor;
extern Medidor mv;
uint32_t Roe_radio(int32_t v);                           /* la del medidor de la radio, x 100 */
uint32_t W_radio(int32_t v);                             /* sus vatios */
#define GX 26
#define GW 316
#define GY 32
#define GA 170
#endif
