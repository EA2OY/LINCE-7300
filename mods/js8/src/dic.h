/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: el diccionario de JS8Call, leido de JS8.BIN (herramientas/js8_datos.py) */
#ifndef DIC_H
#define DIC_H
#include <stdint.h>
#define DIC_MAX 26                                                /* la palabra mas larga */
int Dic_Abre(void);                                               /* 1: el archivo esta y es bueno. Dic_Cierra al acabar, siempre */
void Dic_Cierra(void);
int Dic_Hay(void);                                                /* lo que dijo el ultimo Dic_Abre */
int Dic_Palabra(uint32_t num, char out[DIC_MAX + 1]);             /* letras, o 0 */
int Dic_Busca(const char *s, uint32_t n, uint32_t *num);          /* la palabra mas larga con la que empieza s: letras, o 0 */
/* la pone quien lo use: lee n bytes desde la posicion pos; 1 si han llegado todos. pos ~0: abrir (n 1) o cerrar (n 0) */
int Dic_Lee(uint32_t pos, void *b, uint32_t n);
#endif
