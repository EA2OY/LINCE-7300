/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - lo de hacer un contacto escribiendo, igual en todas las apps con teclado: textos preparados que se pueden cambiar, datos del
 * corresponsal, CQ repetido, numero de concurso y log ADIF (LINCELOG.ADI). Se apoya en menu.inc y teclado.inc. */
#ifndef CONTACTO_H
#define CONTACTO_H
#include <stdint.h>
enum { MP_TEXTOS = 8, MP_CONTACTO, MP_CQ };              /* desde MP_PROPIA */
typedef struct {
    const char *const (*serie)[12][2];                   /* los de fabrica, [castellano, ingles][texto][nombre, texto], o 0: los de contacto.inc */
    const char *rst;                                     /* el informe de costumbre: "599", o "" si lo da la app */
    const char *archivo;                                 /* los textos, en la SD */
    void (*teclado)(void);                               /* abre el del mensaje */
    void (*envia)(void);                                 /* manda lo que hay en el mensaje */
    char *mensaje;                                       /* lo que se esta escribiendo */
    const char *(*modo)(char sub[20]);                   /* MODE y SUBMODE de ADIF, para el log */
    uint32_t (*hz)(void);                                /* donde se transmite */
} Con_App;
extern const Con_App con_app;                            /* lo pone cada app */
void Con_Carga(void);                                    /* hilo, al empezar */
void Con_Hilo(void);                                     /* hilo, en cada vuelta */
void Con_Enviado(const char *t);                         /* lo que se manda: para poder repetirlo */
int  Con_Macro(uint32_t i);                              /* los cuatro botones del teclado: con_boton[] */
extern const char *const con_boton_es[4], *const con_boton_en[4];
int  Con_Menu(int r);                                    /* lo que devuelve Men_Toca: 1 si era para nosotros */
int  Con_Toca(const char *linea, uint32_t col);          /* han tocado esa linea: 1 si hay un indicativo cerca */
void Con_Pon(const char *call, const char *rst);         /* la app ya sabe quien es */
void Con_Recorta(char *t);                               /* quita los espacios del final */
const char *Con_Su(void);                                /* el del corresponsal, o "" */
/* CQ repetido */
int  Con_Repite(void);                                   /* 1: en marcha */
void Con_Para(void);
void Con_Tick(uint32_t seg, uint32_t ocupado, int mal);  /* ui.tick; ocupado: transmitiendo; mal: la ultima no salio */
void Con_Estado(char *out);                              /* "CQ 2/10 EN 8 S" */
#endif
