/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - el armazon de las apps con pantalla propia: lienzo en memoria, dedo, teclas y mandos, teclado, avisos, menus y ayuda.
 * Todo lo de la app corre en su hilo (App_*); ui.tick solo recoge lo que se toca y ensena u oculta la pantalla. */
#ifndef MARCO_H
#define MARCO_H
#include <stdint.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "../datos.h"
#include "../ayuda.h"
#include "../panel/lienzo.h"
enum { EV_BAJA, EV_MUEVE, EV_SUBE, EV_LARGA };           /* EV_LARGA: medio segundo sin moverse */
enum { MA_DIAL, MA_MULTI, MA_PBT, MA_AF };
/* ---- lo que pone la app ---- */
extern const char App_marca[];                           /* para el registro: "archivos" */
int  App_Empieza(void);                                  /* una vez, con la memoria sin pedir. 0: no se puede */
void App_Abre(void);
void App_Cierra(void);
void App_Toque(int x, int y, int ev);
int  App_Tecla(uint32_t k);                              /* al apretar; 1 si la usa. EXIT sin usar cierra la app */
int App_Letra(int k);                                    /* si la app quiere lo que se escribe en un teclado USB: con 0 contesta 1, y con lo demas hace lo suyo */
void App_Mando(int cual, int d);
void App_Paso(void);                                     /* cada vuelta del hilo, unos 10 ms */
void App_Pinta(void);                                    /* la pantalla entera, en el lienzo */
void App_Para(void);                                     /* en module.stop: dejar la radio como estaba */
void App_Tick(uint32_t ms, int abierta);                              /* en ui.tick: el sonido */
void App_Texto(int id, int ok);                          /* se cerro el teclado */
void App_Dialogo(int id, int boton);                     /* que se toco en el aviso: 0, 1, 2; -1 EXIT */
void App_Menu(int id, int i);                            /* que se eligio; -1 nada */
#ifdef MARCO_RADIO                                       /* apps que se usan con la radio en marcha: el dial y sus teclas siguen siendo suyos */
int  App_Quiere(uint32_t k);                             /* desde un gancho: 1 si esa tecla es de la app. EXIT lo es siempre */
const char *App_Pista(int id, const char *t, uint32_t *color);   /* lo que se dice arriba del teclado mientras se escribe, o 0 */
extern volatile uint32_t mr_todo;                        /* 1: todo para la app */
#endif
/* ---- lo que da el armazon ---- */
extern volatile uint32_t ahora;                          /* ms */
extern volatile uint32_t mr_cambio;                      /* pintar otra vez */
extern uint8_t *mr_fb;                                   /* LW x LH */
void Mr_Paleta(void);                                    /* empezar con los 256 colores libres */
extern void (*mr_colores)(void);                         /* al empezar una paleta: la app reserva los suyos */
void Mr_Cierra(void);
int App_Jugando(void);                                   /* 1: hay un juego en marcha y los mandos son suyos (si no esta, 0) */
int Tec_De(int k);
void Mr_Reserva(void);                                   /* los colores de las piezas del armazon, antes que los de una foto */
int  Mr_Apretada(uint32_t pos);                          /* si esa tecla esta apretada ahora (posicion del frontal) */
int  Mr_Pide(void);                                      /* hay un toque o una tecla esperando */
extern volatile uint32_t mr_prisa;                       /* lo pone App_Paso cada vez: 0 descanso normal (5 ms), 1 corto (1 ms), 2 ninguno: va tarde */
uint32_t Mr_Fino(void);                                  /* como `ahora`, pero al milisegundo */
int  Mr_Ahora(int y0, int y1);                           /* lleva ya esas filas a la pantalla */
/* colores */
#define CF  0x0B0F14u
#define CP  0x151C25u
#define CP2 0x1E2732u
#define CRA 0x2C3846u
#define CT  0xF0F4F8u
#define CG  0x93A1B0u
#define CV  0x34C66Cu
#define CAM 0xF0AE2Cu
#define CRO 0xEC4848u
#define CC  0x4FD8E8u
#define CAZ 0x2C6FB0u
/* zonas: la ultima puesta gana */
void Z_borra(void);
void Z_pon(int x, int y, int w, int h, int a, int g);
int  Z_busca(int x, int y, int *g);                      /* la accion, o 0 */
/* piezas */
char *P_s(char *b, const char *s);
char *P_n(char *b, uint32_t v);
char *P_n2(char *b, uint32_t v);                         /* dos cifras */
void U_boton(int x, int y, int w, int h, const char *t, uint32_t c, int a, int g);
void U_dato(int x, int y, int w, int h, const char *t, const char *v, uint32_t cv, int a, int g);
void U_fuerte(int x, int y, int w, int h, const char *t, uint32_t c, int a, int g);
void U_corta(char *b, const char *s, int w, int letra);  /* cabe en w; si no, acaba en ... */
/* teclado: ids de la app. texto se edita en su sitio */
void Te_Abre(int id, const char *titulo, char *texto, uint32_t max);
/* aviso con hasta tres botones; el ultimo es el que hace algo, en rojo si malo */
void Di_Abre(int id, const char *titulo, const char *texto, const char *b0, const char *b1, const char *b2, int malo);
/* menu desplegable: rotulos con | en medio; una marca * delante sale elegida */
void Me_Abre(int id, int x, int y, const char *rotulos);
void To_Pon(const char *s);                              /* un aviso corto abajo, que se va solo */
void Ma_Ayuda(uint32_t tema);                            /* 99: el indice */
int  Mr_Encima(void);                                    /* hay teclado, aviso, menu o ayuda */
/* lista que se arrastra y sigue sola */
typedef struct { int pos, vel, total, alto, cogida, y0, yu, tu, mov; } Lista;      /* pos en dieciseisavos de punto */
void Li_Lim(Lista *l);
int  Li_Toque(Lista *l, int y, int ev);                  /* 1: se esta arrastrando */
void Li_Paso(Lista *l);
void Li_Barra(const Lista *l, int x, int y, int h);
void Li_Ver(Lista *l, int y, int h);                     /* que se vea ese trozo */
#endif
