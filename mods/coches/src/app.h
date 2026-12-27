/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: CARRERAS, lo que comparten el motor, la conduccion, la musica y los menus */
#ifndef APP_H
#define APP_H
#include <string.h>
#include "../../comun/marco/marco.h"
#define SON_RICO
#include "../../comun/sonido.h"
#define MT 256                                           /* un metro */
#define LS (5 * MT)                                      /* un tramo de pista */
#define P0 64u                                           /* de aqui en adelante, los colores de la etapa */
#define NP 192u
#define N_ET 6u
enum { K_DEPOR, K_TURIS, K_COMPA, K_FURGO, K_CAMION };
/* ---- motor.c: los graficos ---- */
int  G_Memoria(void);                                    /* pide memoria y lee los coches; 0: falta COCHES.BIN o memoria */
int  G_Etapa(uint32_t k);                                /* lee el paisaje k */
void G_Paleta(int t);                                    /* 0 los colores de verdad, 16 todo del color de la niebla */
typedef struct { int32_t y; int16_t cur; uint8_t cosa[2]; int16_t lado[2]; } Tramo;      /* y y lado en metros * 256 y en 1/256 de media pista */
typedef struct { int32_t z; int16_t x, v; uint8_t tipo, color, freno, vuelta; int16_t quiere; } Coche;
#define N_TR 1100u
#define N_CO 14u
extern Tramo *tr; extern uint32_t n_tr; extern int circular;
extern Coche co[N_CO]; extern uint32_t n_co;
typedef struct { int32_t z, x, alto, pan; int giro, color, freno, bota, tiembla; } Vista;      /* x en 1/256 de media pista; giro de -3 a 3; alto: salto del coche, en puntos */
void G_Pinta(const Vista *v);
void G_Polvo(int x, int y, int r, int claro);
extern int mr_techo;
void G_Oscurece(int x, int y, int w, int h);
void H_txt(int x, int y, const char *s, int letra, uint32_t c, int donde);     /* encima de la imagen; donde: 0 izquierda, 1 centrado en x, 2 derecha */
extern int g_porton_x, g_porton_y, g_porton_w;           /* donde ha salido el portico; w 0: no se ve */
/* ---- musica.c ---- */
extern volatile uint32_t mu_vol, ef_vol;                 /* 0 a 8 */
extern volatile int32_t mo_rpm, mo_gas, mo_chirria, mo_tierra, mo_viento;       /* el coche: 0 callado */
void Mu_Pon(int k);                                      /* -1 ninguna */
void Mu_Efecto(int k);                                   /* 0 pitido, 1 salida, 2 choque, 3 control, 4 adelantar, 5 meta, 6 marcha */
#define N_MUS 4
extern const char *const MU_N[N_MUS][2];
/* ---- conduce.c ---- */
enum { J_NADA, J_CUENTA, J_CORRE, J_CONTROL, J_FIN };
typedef struct {
    int fase; uint32_t t_fase; int modo;                 /* modo 0 el viaje, 1 la carrera */
    uint32_t etapa, tramo_n, vuelta, puesto;             /* tramo_n: 0 a 4 en el viaje */
    int32_t z, x, v, vol_, tiempo, puntos, total, mejor, ultima, t_vuelta; int marcha, rpm, choque, fuera, gana, rec, frena; uint32_t sig[2];
} Juego;
extern Juego jg;
typedef struct { int vol, gas, freno, marcha, mano; } Mandos;  /* vol de -256 a 256 */
void C_Viaje(void); void C_Carrera(uint32_t etapa);
void C_Paso(uint32_t dt, const Mandos *m);
void C_Pinta(void);
void C_Sigue(void);
void C_Pista(uint32_t etapa, int cerrada);
/* ---- ajustes ---- */
typedef struct { uint32_t marca; uint8_t vol, mus, ef, gas_auto, mar_auto, dif, toque, dial, millas, cancion, color, reves; int32_t rec_viaje; uint32_t rec_vuelta[N_ET]; } Cfg;
extern Cfg cfg;
extern const char *const ET_N[N_ET][2];
char *P_tiempo(char *b, uint32_t ms);
#endif
