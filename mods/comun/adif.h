/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: leer y escribir registros ADIF. Solo desde el hilo */
#ifndef ADIF_H
#define ADIF_H
#include <stdint.h>
typedef struct {
    char call[16], modo[10], sub[10], fecha[9], hora[7], rst_s[8], rst_r[8], grid[9], sig[8], ref[20], mi_sig[8], mi_ref[36], mi_call[16], mi_grid[9], nombre[16], nota[40];
    uint32_t hz, ini, fin;                               /* ini, fin: donde esta en el archivo */
} Adi;
int  Adi_Abre(const char *ruta);                         /* 1 bien. Uno cada vez */
int  Adi_Lee(Adi *a);                                    /* 1: un registro; 0: no hay mas */
uint32_t Adi_Tam(void);                                  /* lo leido hasta ahora */
void Adi_Cierra(void);
uint32_t Adi_Escribe(char *b, uint32_t cabe, const Adi *a);      /* el registro, acabado en <EOR> y salto de linea; 0: no cabe. mi_ref puede llevar varias, con comas */
uint32_t Adi_Resto(const char *ruta, uint32_t ini, uint32_t fin, char *b, uint32_t cabe);      /* los campos de ese registro que Adi no guarda, para no perderlos al cambiarlo */
uint32_t Adi_Banda(uint32_t hz);                         /* un numero por banda, para comparar; los 11 m aparte */
const char *Adi_NBanda(uint32_t hz);                     /* "20m" o ""; los 11 m, que no estan en ADIF, "11m" */
int  Adi_Grupo(const char *modo);                        /* 0 CW, 1 fonia, 2 digital */
/* cambia el trozo ini..fin de un ADI por nuevo (0: lo borra). Pasa por un archivo al lado, y el de antes no se borra hasta que esta entero */
int  Adi_Cambia(const char *ruta, const char *temporal, uint32_t ini, uint32_t fin, const char *nuevo);
#endif
