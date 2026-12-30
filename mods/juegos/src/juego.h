/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: lo que comparten los juegos */
#ifndef JUEGO_H
#define JUEGO_H
#include <stdint.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "../../comun/datos.h"
#define SON_RICO
#include "../../comun/sonido.h"
#define Y0 24                                            /* el juego: de aqui a 271; encima, la barra */
enum { EV_BAJA, EV_MUEVE, EV_SUBE };
enum { M_IZQ, M_DCHA, M_ARR, M_ABA, M_OK, M_FUERTE };    /* lo que se manda con teclas y mandos: ver main.c */
typedef struct { int16_t x, y, w, h, dx, dy; uint8_t nx, ny, n; } Zona;       /* sitios que se tocan, en filas y columnas; n: cuantos hay (0: todos) */
typedef struct {
    const char *es, *en;
    void (*ini)(void);                                   /* partida nueva: dibuja todo */
    void (*paso)(uint32_t dt);                           /* cada ui.tick; dt en ms, 100 como mucho. 0: no hace falta */
    void (*toca)(int x, int y, int ev);
    void (*dial)(int d);                                 /* pasos del mando de sintonia */
    void (*piensa)(void);                                /* en el hilo, tras J_pide; trabaja con una copia */
    const char *ay_es, *ay_en;                           /* como se juega, una linea de 39 letras */
    void (*mando)(int m);                                /* sin zonas: todas las M_; con zonas, solo M_FUERTE */
    const Zona *z;                                       /* donde se puede poner el marco para elegir sin tocar la pantalla */
    int nz;
    const char *ma_es, *ma_en;                           /* los mandos; 0: los de elegir con el marco */
    void (*portada)(int nueva);                          /* en vez de como se juega: 1, entera; 0, el trozo que se mueve, cada 50 ms */
    int  (*port_toca)(int x, int y);                     /* 1: ese toque no empieza la partida. x < 0: una tecla de moverse */
    const char *dos_es, *dos_en;                         /* a que se juega de dos en dos; 0: es de un jugador */
    const Zona *z2;                                      /* de dos: el sitio de cada uno, si no es el mismo */
} Juego;
extern uint32_t J_ms;                                    /* reloj de la app */
extern int J_dedo, J_x, J_y;                             /* el dedo, ahora */
void J_ayuda(uint32_t tema);                             /* abre la ayuda de la app; al volver, este juego */
extern uint32_t J_normal;                                /* BLOQUES: vaciar el pozo al subir de nivel */
void J_guarda(void);                                     /* los ajustes y los records */
int32_t J_record(void);
void J_pide(void);                                       /* que el hilo llame a piensa */
int  J_lista(void);                                      /* ya ha pensado: usar la jugada y poner J_piensa a 0 */
extern int J_cx, J_cy;                                    /* el centro del marco */
void J_otra(void);                                       /* partida nueva, cuando el hilo este quieto */
int  J_corta(void);                                      /* dentro de piensa, a menudo: 1 si hay que dejarlo */
extern volatile uint32_t J_piensa;
extern int32_t J_puntos;
extern uint32_t J_dos;                                   /* 1: dos jugadores. El 1, a la izquierda: TWIN PBT; el 2, a la derecha: DIAL. O un mando cada uno */
extern int J_jug, J_turno;                               /* de quien es lo que llega a dial, mando y toca (0 o 1); a quien le toca, si va por turnos (-1: no va) */
extern int32_t J_pts2;                                   /* los del 2; J_suma los da a J_jug */
uint32_t J_col(int j);
const char *J_tur(int j);                                /* le toca a j: lo apunta y da el rotulo */
void J_gana(int j);                                      /* de dos: gana j; 2, empate */
extern uint32_t J_menos;                                 /* 1: el record es el numero mas bajo */
uint32_t J_rnd(uint32_t n);
void J_rect(int x, int y, int w, int h, uint32_t c);     /* recorta a la zona del juego */
void J_marco(int x, int y, int w, int h, uint32_t c);
void J_disco(int x, int y, int r, uint32_t c);
void J_txt(int x, int y, const char *s, int k, uint32_t c);
void J_centro(int x, int w, int y, const char *s, int k, uint32_t c);
void J_num(int x, int y, int32_t n, int k, uint32_t c);
char *J_cifras(char *p, int32_t n);
void J_boton(int x, int y, int w, int h, const char *t, int puesto);
int  J_en(int x, int y, int bx, int by, int bw, int bh);
void J_dibujo(int x, int y, const uint16_t *f, int n, int k, uint32_t c);      /* mapa de bits de 16 de ancho y n filas, ampliado k veces */
void J_limpia(uint32_t c);
void J_suma(int32_t n);                                  /* al marcador */
void J_pon(int32_t n);
void J_fin(int gana, const char *t);                     /* se acabo; gana: vale para record */
int  J_acabado(void);
#define NEGRO  0xFF000000u
#define BLANCO 0xFFF0F0F0u
#define GRIS   0xFF808488u
#define OSCURO 0xFF282C30u
#define ROJO   0xFFE03030u
#define VERDE  0xFF30C050u
#define AZUL   0xFF3070E0u
#define AMAR   0xFFF0D030u
#define NARAN  0xFFF08020u
#define CIAN   0xFF30C8D8u
#define MORADO 0xFFA050D8u
#define ROSA   0xFFF080B0u
#define CIELO  0xFF4898D8u
#define HIERBA 0xFF287830u
#define MARRON 0xFF805028u
int  J_sen(int a);                                       /* 256 pasos la vuelta, -256..256 */
int  J_cos(int a);
int  J_ang(int x, int y);
void beep(uint32_t hz, uint32_t ms);
void pum(void);
void bien(void);
void mal_(void);
extern const Juego g_bloques, g_serpiente, g_flappy, g_ladrillos, g_pong, g_invasores, g_asteroides, g_luna, g_patos, g_rana, g_lab3d, g_coco,
    g_ajedrez, g_damas, g_reversi, g_conecta, g_raya, g_flota, g_veintiuno,
    g_minas, g_2048, g_sudoku, g_sokoban, g_quince, g_master, g_simon, g_parejas,
    g_ahorcado, g_pais, g_codq, g_zorro, g_sintoniza;
#endif
