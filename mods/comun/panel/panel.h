/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: lo que se sabe de la radio, y lo que se le puede pedir */
#ifndef PANEL_H
#define PANEL_H
#include <stdint.h>
#include "ic705.h"
#include "lienzo.h"
#include "../datos.h"
/* lo que se pregunta a la radio con sus ordenes CI-V, por turnos; en P[] queda la ultima respuesta, o -1 */
enum { P_S, P_PO, P_ALC, P_SWR, P_COM, P_ID, P_VD, P_TX, P_MODO, P_DATA, P_FIL, P_HZB, P_ATT, P_PRE, P_AGC, P_NB, P_NR, P_ANF, P_MN, P_COMP, P_VOX, P_BK, P_SPLIT,
       P_RIT, P_RITHZ, P_AF, P_RF, P_SQL, P_PWR, P_MIC, P_NBN, P_NRN, P_KEY, P_ANCHO, P_TUNER, P_LOCK, P_SCOPE, P_SFIJO, P_SPAN, P_HOLD, P_REF,
       P_IPP, P_AGCT, P_PBT1, P_PBT2, P_NPOS, P_NANCHO, P_FORMA, P_TBW, P_PICO, P_COMPN, P_MON, P_MONN, P_VOXN, P_AVOX, P_PITCH, P_BKD, P_TONO, P_TSQL, P_TONF, P_TSQF, P_DTX, P_PASO,
       P_SVEL, P_STX, P_SCEN, P_SVBW, P_SBORDE, P_BRILLO, P_OVF, P_EQB, P_EQT, P_EQTB, P_EQTT, P_EQH, P_EQL, P_MODOB, P_TBC, P_GAN, P_DBM, P_N };      /* las dos ultimas no se preguntan: son de X_vista */
extern int32_t P[P_N];
extern uint32_t R_hz;                                    /* la frecuencia en uso */
extern struct ic_clock R_hora;
extern struct ic_scope R_onda;
extern uint32_t R_hay_onda;                              /* llegan barridos */
extern uint32_t R_ms;
uint32_t ahora_ms(void);
/* lo que hace un toque */
enum { A_NADA, A_ATT, A_PRE, A_AGC, A_NB, A_NR, A_NOTCH, A_COMP, A_VOX, A_BK, A_SPLIT, A_RIT, A_RIT0, A_TUNER, A_LOCK, A_AB, A_IGUAL, A_FIL, A_MODO, A_DATA, A_BANDA, A_NIVEL, A_CIFRA,
       A_SPAN, A_SFIJO, A_HOLD, A_REF, A_ONDA, A_HOJA, A_RADIO, A_AYUDA, A_IDIOMA, A_CIERRA, A_ANCHO, A_SCOPE,
       A_IPP, A_AGCT, A_PBT0, A_NANCHO, A_FORMA, A_TBW, A_PICO, A_MON, A_TONO, A_TSQL, A_TONF, A_TSQF, A_DTX, A_PASO, A_SVEL, A_STX, A_SCEN, A_SVBW, A_SBORDE, A_EQ, A_EQH, A_EQL, A_RITD, A_SPLITQ,
       A_VFO, A_MVFO, A_MEM, A_MPAG, A_MGUARDA, A_SCAN, A_TEC, A_HABLA, A_VISTA,
       A_PON, A_VENT, A_NIV, A_MAS, A_PAGF, A_MED, A_DISP, A_DSP, A_DSPM, A_MORE, A_TBL, A_TBH, A_ESSB };      /* A_PON: p << 8 | valor */
void R_haz(int accion, int arg);                         /* ui.tick */
void R_mira(int p, int q);                                /* leer ya este ajuste, y otro si no es 0 */
void R_paso(void);                                       /* ui.tick: una pregunta a la radio, y las ordenes que esperan */
void R_abre(void);
void R_deja(void);                                       /* al cerrar: el espectro, como estaba */
int32_t R_hz_ancho(void);                                /* el filtro en uso, en Hz; 0 si no se sabe */
void R_banda_paso(int32_t *lo, int32_t *hi);             /* lo que pasa por el filtro, respecto al dial */
const char *R_modo(void);
const char *R_modo_de(int32_t m, int32_t datos);
void R_pregunta_todo(void);                              /* repasar deprisa los ajustes */
/* las memorias, de ocho en ocho */
typedef struct { uint32_t hz; char nombre[11]; uint8_t estado, modo, datos; } Memo;      /* estado: 0 sin leer, 1 vacia, 2 llena */
extern Memo R_mem[8];
extern int32_t R_mpag, R_melige, R_mconf;                /* la pagina; la ultima elegida; 1 + la que pide confirmar */
extern uint32_t R_mguarda, R_barre;                      /* guardando; buscando, 1 + el tipo */
extern char R_tec[12];                                   /* lo que se teclea */
#define N_CAN 101                                        /* 99 y los dos bordes del barrido, P1 y P2 */
uint32_t R_tono(int32_t v);                              /* de su lista, el mas cercano */
/* textos */
char *F_num(char *p, int32_t n);
void F_hz(char *b, uint32_t hz);                         /* 14.074.000 */
void F_ancho(char *b, int32_t hz);                       /* 2.4k, 500 */
int  M_s(int32_t v, char *b);                            /* S9+20, o -53 dBm; devuelve de 0 a 1000 */
int  M_w(int32_t v);                                     /* vatios */
int  M_vd(int32_t v);                                    /* decimas de voltio */
int  M_id(int32_t v);                                    /* decimas de amperio */
int  M_swr(int32_t v);                                   /* por diez */
/* los estilos */
void Z_pon(int x, int y, int w, int h, int accion, int arg);      /* un sitio que se toca */
typedef struct { int16_t x, y, w, h; void (*pinta)(void); uint32_t (*clave)(void); uint8_t ms; } Zona_p;    /* se pinta cuando cambia su clave; ms: cada cuanto como mucho */
typedef struct { const char *n; const Zona_p *z; int nz; int hoja_y; uint32_t fondo, tinta, vivo, tecla_a, tecla_b, borde; } Estilo;
extern const Estilo ESTILO_Y, ESTILO_Y1, ESTILO_Y2, ESTILO_K, ESTILO_KG, ESTILO_X, ESTILO_XG, ESTILO_I, ESTILO_I1, ESTILO_IG;
const Estilo *Est_de(void);                               /* la pantalla que toque */
/* piezas.c: lo que usan varios estilos */
extern volatile uint32_t X_vista;                        /* 1 cascada; 2 sin el sonido; 4 y 8, 16, 32 y 64: escalas; 128 un solo VFO; 256 a 1024 la segunda escala del Y; 2048 el espectro, mas grande; 4096 los VFO, uno encima del otro; 8192 la S en dBm; 16384 y 32768 las senales del espectro, por 2 o por 4 */
#define UNO ((X_vista & 128u) && P[P_SPLIT] <= 0)          /* con SPLIT hacen falta los dos */
void X_audio(const int16_t *x);
void X_toca(int g);
typedef struct { int16_t xn, xl, xr, y; } Arco;      /* una escala: su nombre y donde, de xl a xr, y arriba en y */
enum { E_PO, E_COMP, E_ALC, E_VDD, E_ID, E_SWR, E_S };
void Pz_escala(int ox, const Arco *a, uint32_t q, uint32_t c, uint32_t cr);
const char *Pz_nom(uint32_t q);
const char *Pz_centro(void);                             /* CENTER, FIX... */
const uint8_t *Pz_pico(void);
void Pz_corre(int x, int w, int ya, int yb, uint32_t fondo);
uint8_t Pz_calor(int v);
int  M_comp(int32_t v);                                  /* dB */
void Pz_aguja(int ox, const Arco *a, const Arco *b, int v, int g);
void Pz_segmentos(int x, int y, int w, uint32_t q, int v, int tope, int viva);      /* escala de segmentos, 20 filas; v y tope de 0 a 1000 */
void Pz_dec1(char *b, int v, const char *u);
int  Pz_cae(int i, int v);                               /* la aguja i sube deprisa y baja despacio */
int  Pz_va(int i);
int  Pz_tope(int v);                                     /* lo mas alto del ultimo segundo y medio */
int  Pz_uno(void);                                       /* de 0 a 1000: S, o potencia */
int  Pz_val(uint32_t q, char *b);                        /* 0 PO, 1 COMP, 2 ALC, 3 VDD, 4 ID, 5 SWR */
int  Pz_dos(char *b);                                    /* ALC, tension, corriente o ROE, segun X_vista */
uint32_t Pz_oido(void);
void Pz_filtro(int x, int y, int w, int h, uint32_t c, uint32_t suelo);
uint32_t Pz_k_filtro(void);
void Pz_barras(int x, int y, int w, int h);
void Pz_onda(int oy, int fin_m, int fin_s, int modo);
uint32_t Pz_k_onda(void);
void Pz_sonido(int y);
uint32_t Pz_k_sonido(void);
const char *Dib_banda(void);                             /* "14" */
uint32_t K_(uint32_t h, int32_t v);                      /* para las claves */
void Dib_tecla(int x, int y, int w, int h, const char *t, const char *v, int on, const Estilo *e);
int  Dib_cabe(int w, const char *t);
void Dib_chica(int si);
#define REL_N 22
void Dib_cifras(int x, int y, uint32_t hz, int letra, uint32_t color, uint32_t ultima);       /* la frecuencia, y sus sitios de tocar */
/* las hojas */
enum { H_NO, H_BANDA, H_MODO, H_NIVEL, H_ONDA, H_MENU, H_RX, H_TX, H_CW, H_FM, H_SPLIT, H_MEM, H_SCAN, H_MED, H_EQ, H_TEC, H_AJU, H_ONDA2, H_AUD, H_N };
extern volatile uint32_t hoja;
void Hoja_pinta(const Estilo *e);
uint32_t Hoja_clave(void);
/* las ventanas, encima del espectro */
enum { V_NO, V_MED, V_SPAN, V_VEL, V_ATT, V_PRE, V_AGC, V_NOTCH, V_FIL, V_MODO, V_DSP, V_NIV, V_N };
extern volatile uint32_t ventana, V_niv, V_pest, V_pag, V_mas, V_equis;      /* cual; el nivel que se mueve; la pestana del filtro; la pagina de FUNC; las teclas del K; 1 en el X */
extern volatile int32_t V_x;                             /* donde se toco */
void V_caja(const Estilo *e, int *x, int *y, int *w, int *h);
void V_pinta(const Estilo *e);
uint32_t V_clave(void);
void V_funciones(const Estilo *e);
const char *V_nombre(void);
int  V_sube(int g);
void V_valor(int p, char *b);
#endif
