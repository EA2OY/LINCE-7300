/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - el menu de las apps, igual en todas: banda, indicativo, locator, idioma, ayuda y cerrar. A pantalla completa. */
#ifndef MENU_H
#define MENU_H
#include <stdint.h>
#include "datos.h"
#include "teclado.h"
enum { MEN_LSB = 0, MEN_USB = 1, MEN_CW = 3 };           /* los numeros de CI-V */
typedef struct { const char *n; uint32_t hz; uint8_t modo; } Men_Banda;
typedef struct {
    const char *const *ayuda[2];                         /* lineas de 39 letras como mucho, 11 lineas; acaba en 0. [0] castellano */
    uint32_t pide;                                       /* 0 nada, 1 indicativo, 2 indicativo y locator */
    uint32_t vista;                                      /* 1: tiene pantalla grande y colores a elegir */
} Men_App;
/* lo pone cada app */
extern const Men_App men_app;
uint32_t Men_Bandas(const Men_Banda **b);                /* las del modo en uso, hasta 12 */
uint32_t Men_Modos(const char *const **t);                /* los de la pagina de modos, hasta 15 */
uint32_t Men_ModoActual(void);
const char *Men_Extra(uint32_t k);                       /* dos botones de la app (0, 1), o 0. El 1 solo si no pide locator */

enum { MP_NADA, MP_MENU, MP_BANDAS, MP_MODOS, MP_AYUDA, MP_IDIOMA, MP_CALL, MP_GRID };
#define MP_PROPIA 8u                                     /* de aqui en adelante, las de contacto.inc */
typedef struct {
    int  (*dibuja)(uint32_t pag, uint32_t paso);         /* un trozo por vez; 1 al acabar */
    int  (*toca)(uint32_t pag, uint32_t x, uint32_t y);  /* MEN_* */
    void (*atras)(uint32_t pag);                         /* VOLVER o EXIT; con el teclado abierto, tambien */
} Men_Propia;
extern const Men_Propia *men_propia;
void Men_Repinta(void);                                  /* la pagina, otra vez entera; desde cualquier hilo */
enum { MEN_NADA, MEN_MODO, MEN_EXTRA, MEN_EXTRA2, MEN_DATOS, MEN_APAGA, MEN_TEC };      /* MEN_TEC + TEC_*: el teclado de la app */
extern volatile uint32_t men_pag, men_valor;
void Men_Carga(void);                                    /* hilo, al empezar */
void Men_Hilo(void);                                     /* hilo, en cada vuelta: guarda lo que haya cambiado */
void Men_Abre(uint32_t pag);
void Men_Cierra(void);                                   /* tambien el teclado */
int  Men_Pide(void);                                     /* 1: falta el indicativo (o el locator) y se ha abierto el teclado */
int  Men_Abierto(void);                                  /* menu o teclado */
int  Men_Pantalla(uint32_t on, uint32_t *shown, uint32_t *repinta);      /* ui.tick: 1 = la pantalla es suya */
int  Men_Toca(uint32_t x, uint32_t y);                   /* touch.event, al apoyar el dedo */
void Men_Exit(void);                                     /* tecla EXIT */

/* la zona de la app: la mitad de abajo (5 filas) o, si se elige, toda la pantalla (13), con la frecuencia en una linea */
#define VIS_MAX 13u
#define VIS_LIBRE 156u                                   /* de aqui abajo, la pantalla principal de la radio esta vacia */
extern volatile uint32_t vis_top, vis_y, vis_filas;
int  Vis_Cambia(uint32_t normal);                        /* ui.tick: 1 = hay que pintarlo todo. normal: ahora no, la grande (se emite) */
void Vis_Marco(void);                                    /* el fondo */
void Vis_Ensena(void);
int  Vis_Cabeza(void);                                   /* ui.tick: la linea de la frecuencia; 1 = ha pintado */
void Vis_Dedo(uint32_t abajo);                           /* touch.event, siempre: lo tapado de la radio no se toca */
int  Vis_Toca(uint32_t y);                               /* un toque en esa linea: vuelve a la normal */

/* la fila de abajo, en el mismo sitio en todas las apps: MODO, estado (lo escribe la app), TX, arriba, abajo y MENU */
#define BAR_Y   244u
#define BAR_H   27u
#define BAR_EX  112u                                     /* el estado: desde aqui, 14 letras dobles */
#define BAR_EW  172u
enum { BAR_NADA, BAR_MODO, BAR_ESTADO, BAR_TX, BAR_UP, BAR_DOWN, BAR_MENU };
void Bar_Dibuja(const char *modo, const char *tx, uint32_t sale, int up, int down);      /* tx: rotulo o 0; up, down: -1 no hay, 0 apagado, 1 */
void Bar_Estado(const char *t, uint32_t color);
int  Bar_Toca(uint32_t x, uint32_t y);
#endif
