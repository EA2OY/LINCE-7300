/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: dibujar en memoria, con bordes suaves; main.c lo lleva a la pantalla */
#ifndef LIENZO_H
#define LIENZO_H
#include <stdint.h>
#define LW 480
#define LH 272
extern int ly0, ly1;                                     /* las filas que se pueden pintar ahora */
void L_olvida(void);                                     /* los numeros de los colores han cambiado */
extern uint8_t *lz;                                      /* LW x LH, un numero de color por punto */
uint8_t L_color(uint32_t argb);                          /* lo pone quien ensena: el numero de un color */
uint8_t C(uint32_t rgb);
uint32_t L_mezcla(uint32_t a, uint32_t b, int t);        /* t de 0 (a) a 16 (b) */
void L_caja(int x, int y, int w, int h, uint32_t rgb);
void L_deg(int x, int y, int w, int h, uint32_t arriba, uint32_t abajo);      /* de arriba abajo, en 8 pasos */
void L_punto(int x, int y, uint32_t rgb, int t);         /* encima de lo que hay, t de 0 a 16 */
void L_marco(int x, int y, int w, int h, uint32_t rgb);
void L_redonda(int x, int y, int w, int h, uint32_t arriba, uint32_t abajo, uint32_t borde);
void L_linea(int x0, int y0, int x1, int y1, int grueso, uint32_t rgb);       /* en dieciseisavos de punto */
extern int L_cursiva;                                    /* lo que se inclina la letra, en dieciseisavos de punto por fila */
int  L_ancho(const char *s, int letra);
int  L_alto(int letra);
int  L_txt(int x, int y, const char *s, int letra, uint32_t rgb);             /* letra: 0 pequena, 1 normal, 2 y 3 solo cifras; devuelve la x de despues */
void L_centro(int x, int w, int y, const char *s, int letra, uint32_t rgb);
void L_dcha(int x, int y, const char *s, int letra, uint32_t rgb);
#ifdef REVISA                                            /* tests/ver_paneles.c: textos que se pisan o no caben */
void Rev_txt(int x, int y, int w, int h, const char *s);
void Rev_caja(int x, int y, int w, int h);
void Rev_no(const char *que, const char *s);
#endif
#endif
