/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ARCHIVOS, el gestor de la tarjeta */
#ifndef ARCHIVOS_H
#define ARCHIVOS_H
#include <string.h>
#include "../../comun/marco/marco.h"
enum { T_DIR, T_IMG, T_SON, T_LOG, T_TXT, T_CSV, T_ROM, T_APP, T_CONF, T_OTRO, T_N };
#define RUTA 240u                                        /* lo mas largo que puede ser una ruta */
#define GRANDE (500u * 1024u)
extern uint8_t *grande;                                  /* para lo que se este viendo */
/* ---- imagen.c ---- */
enum { IM_BIEN, IM_NO, IM_FORMATO, IM_GRANDE, IM_ROTA, IM_PARADA };
extern volatile uint32_t im_lleva, im_total;             /* por donde va */
int  Img_Carga(const char *ruta, uint16_t *d, uint32_t max, uint32_t mw, uint32_t mh, int rapido, int *w, int *h, int *w0, int *h0);      /* RGB565; reduce lo que haga falta; max: puntos que caben */
extern int (*im_para)(void);                             /* 1: dejarlo */
/* ---- main.c ---- */
int  Tipo(const char *nombre);
void Icono(int x, int y, int tipo);                      /* 30 x 28 */
const char *Base(const char *ruta);                      /* el nombre, sin la carpeta */
char *F_tam(char *b, uint32_t n);                        /* 1.2 MB */
char *F_fecha(char *b, uint32_t t);
void Cabecera(const char *t, const char *sub);           /* la barra de arriba con la flecha de volver */
#define CAB 34
void Error_SD(int r);
int  Otro_Archivo(int d);                                /* el siguiente o el anterior de la lista que se pueda ver igual; 0 si no hay */
/* ---- visores.c ---- */
int  V_Abre(const char *ruta, uint32_t tam, int tipo);   /* 0: no se puede */
void V_Cierra(void);
void V_Pinta(void);
void V_Toque(int x, int y, int ev);
void V_Mando(int cual, int d);
int  V_Tecla(uint32_t k);
void V_Paso(void);
int  V_Atras(void);                                      /* 1: ha vuelto a algo suyo; 0: cerrar el visor */
void V_Menu(int id, int i);
void V_Texto(int id, int ok);
extern int v_que;                                        /* 0: ninguno */
/* las acciones de las zonas, unicas en toda la app */
enum { A_NADA, A_ATRAS, A_CAT, A_FILA, A_PUNTOS, A_MENU, A_BUSCA, A_ORDEN, A_TODO, A_COPIA, A_CORTA, A_BORRA, A_PEGA, A_NOPEGA, A_MAS, A_PARA, A_NADAMAS, A_VISTA, A_SD, A_VMENU, A_VAT, A_VAD, A_VPLAY, A_VBARRA, A_VVOL, A_VFILA, A_VBUSCA, A_VLETRA, A_VFIN, A_VMAS, A_VMENOS };
enum { M_LISTA = 1, M_FILA, M_SEL, M_ORDEN, M_INICIO, M_VISOR, M_BUS };
enum { TE_CARPETA = 1, TE_NOMBRE, TE_BUSCA, TE_VBUSCA };
#endif
