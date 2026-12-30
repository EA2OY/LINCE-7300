/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: EMULA, la app: lista de juegos, ajustes, partidas y mandos */
#ifndef APP_H
#define APP_H
#include <string.h>
#include "../../comun/marco/marco.h"
#include "emu.h"
#define SON_RICO
#include "../../comun/sonido.h"
#define RUTA 200u
#ifdef NEO                                               /* mods/neogeo compila estos mismos archivos */
#define APP_N "NEOGEO"
#define APP_T "EMULA NEO"
#else
#define APP_N "EMULA"
#define APP_T "EMULA"
#endif
#define CAB 34
#define N_TEC 12u
uint32_t J_Tecla(uint32_t i);                             /* en que sitio de cfg.tecla esta el boton i: en las Sega, A va a la izquierda de B */
/* ---- lo que se guarda en EMULA.SET ---- */
typedef struct {
    uint32_t marca;
    uint8_t tam, salto, vol, region, seis, gris, dial, multi, fija, dedos, fps, autog, pistola, turbo[2];
    uint8_t tecla[N_TEC];                                /* posicion en el frontal; 255 ninguna. En el orden de los bits B_* */
    char ruta[RUTA];
    uint8_t cambia;                                      /* el mando USB 1 lleva al jugador 2, y el 2, al 1 */
} Cfg;
extern Cfg cfg;
void Cfg_Guarda(void);
extern const char *const TEC_N[40];                      /* como se llama cada tecla de la radio; 0: no se usa */
/* ---- juego.c ---- */
extern const Maquina *maq;                               /* 0: ninguno abierto */
extern char j_ruta[RUTA], j_nom[96];
extern uint32_t cuadro_n;
int  J_Memoria(void);                                    /* una vez */
int  J_Abre(const char *ruta, uint32_t tam);             /* 1 bien; si no, dice por que */
void J_Cierra(void);                                     /* guarda la pila y, si se pide, la partida */
void J_Corre(int si);                                    /* juego en marcha, con su pantalla y sus colores; 0: parado */
void J_Paso(void);
void J_Pinta(void);
void J_Toque(int x, int y, int ev);
void J_Mando(int cual, int d);
int  J_Guarda(uint32_t k);                               /* k: 0 la de salir, 1 a 4 */
int  J_Carga(uint32_t k);
#define MW 64
#define MH 48
int  J_Mini(uint32_t k, uint8_t *m);                     /* la foto de esa partida, colores 0-63; 0: no hay */
void J_MiniAhora(uint8_t *m);
void J_Pila(void);                                       /* a la tarjeta, si ha cambiado */
int  J_Consola(const char *nombre);                      /* 0 NES, 1 GB, 2 GBC, 3 SMS, 4 GG, 5 MD, 6 no se sabe; -1 no es un juego */
void P_Partida(char *b, const char *ruta, uint32_t k);   /* donde se guarda; 9: la pila */
void F_Olvida(const char *ruta);                         /* borra sus partidas */
void Gb_Gris(uint32_t v);
void Dice(const char *s);                                /* aviso encima del juego */
#endif
