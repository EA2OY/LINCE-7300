/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: DOOM, la app: portada, partidas, ajustes y mandos. El motor, en motor.h */
#ifndef APP_H
#define APP_H
#include <string.h>
#include "../../comun/marco/marco.h"
#include "motor.h"
#define SON_RICO
#include "../../comun/sonido.h"
#define CAB 34
enum { K_ADE, K_ATR, K_LIZ, K_LDE, K_GIZ, K_GDE, K_FUE, K_USA, K_ARM, K_ARA, K_MAP, K_COR, N_TEC };
typedef struct {                                         /* DOOM.SET */
    uint32_t marca;
    uint8_t vol, mus, ef, brillo, dial, multi, corre, toque, sola, autog, fps, dedo;
    uint8_t tecla[N_TEC];                                /* posicion en el frontal; 255 ninguna */
    char wad[40];                                        /* el ultimo, sin la carpeta */
} Cfg;
extern Cfg cfg;
extern const char *const TEC_N[42];
void Cfg_Guarda(void);
/* ---- juega.c ---- */
extern int j_abierto;                                    /* hay un WAD en la memoria */
extern char j_nom[40];                                   /* su nombre, sin .WAD */
int  J_Memoria(void);
int  J_Abre(const char *wad);                            /* 0: dice por que */
void J_Cierra(void);
int  J_Nueva(int dif, int ep, int mapa);
void J_Corre(int si);
void J_Paso(void);
void J_Pinta(void);
void J_Portada(void);                                    /* la del WAD, en el lienzo */
void J_Toque(int x, int y, int ev);
void J_Mando(int cual, int d);
void J_Ajusta(void);                                     /* volumen y brillo */
void J_Idioma(void);
int  J_Fallo(void);                                      /* si el motor se ha parado, lo dice y cierra: 1 */
#define MW 72
#define MH 40
typedef struct { uint32_t marca; uint8_t dif, ep, mapa, vida, arma, comercial; uint16_t seg; uint8_t mini[MW * MH]; } Ficha;
int  J_Guarda(uint32_t k);                               /* 0 la de salir, 1 a 4 */
int  J_Carga(uint32_t k);
int  J_Ficha(uint32_t k, Ficha *f);
uint32_t J_64(uint32_t i);                               /* los 64 colores de las fotos pequenas */
extern Ficha *j_foto;                                    /* como estaba al parar */
void colores_j(void);
void App_Pausa(void);
void Muerto(void);
#endif
