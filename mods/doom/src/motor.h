/* SPDX-License-Identifier: GPL-2.0-or-later - EA2OY: el motor del juego, visto desde la app */
#ifndef MOTOR_H
#define MOTOR_H
#include <stdint.h>
#include <stdbool.h>
#define HU_LARGO 64
typedef struct { int ade, lat, giro; bool corre, fuego, usa; int arma; bool sola; } Mandos;     /* ade y lat, de -100 a 100; arma: 0 a 8, -1 ninguna, -2 la de antes, -3 la de despues; sola: dispara al tener a alguien delante */
extern Mandos d_man;
extern char d_error[48];                                 /* por que se ha parado */
bool D_Arranca(const char *wad, void *zona, uint32_t bytes, const void *datos);      /* falso: d_error */
bool D_Nueva(int dificultad, int episodio, int mapa);
bool D_Paso(void);                                       /* un treintaicincoavo de segundo */
bool D_Pinta(uint8_t *fb);
bool D_Demo(const char *lump);                           /* para las pruebas */
bool D_Guarda(const char *ruta, const void *foto, uint32_t n);
int  D_Carga(const char *ruta, uint32_t salta);          /* 1: tal cual; 2: desde el principio del nivel; 0: no se puede */
extern uint8_t *d_fundido;                                       /* 480x272 fuera de la zona, para el cambio de pantalla; 0: de la zona, si queda */
void D_Textos(const void *t, int es);                          /* al cambiar de idioma */
void D_Colores(void);                                    /* al empezar una paleta: con L_color */
void D_Mapa(int que);                                    /* 0 quita o pone, 1 mas cerca, 2 mas lejos, 3 suelta la lupa, 4 seguir o no */
void D_Ajusta(int efectos, int musica, int brillo);      /* 0-15, 0-15, 0-4 */
void D_Calla(void);
void D_Sigue(void);
void D_Truco(int cual);
const char *D_Error(void);
void D_Cierra(void);                                     /* suelta el WAD; la memoria se puede usar para otro */
bool D_Hay(int episodio, int mapa);
const char *D_Nombre(void);                              /* el del nivel */
bool D_Titulo(uint8_t *fb);                              /* la portada del WAD */
typedef struct { uint8_t modo, mision, estado, mapa_en, vivo, episodio, nivel, dificultad, en_nivel, arma; short vida, tics; uint8_t armas[9]; } Estado;       /* modo: 0 shareware, 1 registrado, 2 Doom II, 3 Ultimate */
void D_Estado(Estado *e);
extern int d_paleta;                                     /* la que hay que poner: 0 normal, 1-8 dolor, 9-12 objeto, 13 traje */
void D_Color(int paleta, int i, uint32_t *argb);         /* el color i de esa paleta, con el brillo */
const uint8_t *D_Remap(void);
#endif
