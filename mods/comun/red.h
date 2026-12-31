/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: Internet, por el aparato que haya en LINCE-BUS (un ESP32 con LINCE Web). Todo desde el hilo y sin esperar:
 * Red_Paso() en cada App_Paso; de una en una, primero lo que se manda */
#ifndef RED_H
#define RED_H
#include <stdint.h>
enum { RED_NO, RED_SIN, RED_BIEN };                      /* sin aparato; con el, sin Internet; con Internet */
extern uint32_t red_hay;
extern uint8_t red_ip[4]; extern int8_t red_rssi;
void Red_Empieza(void);                                  /* al abrir la app */
void Red_Paso(void);
void Red_Fuera(void);                                    /* al cerrarla: cierra lo abierto */
/* una pagina: metodo 0 tal cual, 2 solo el texto. fin(estado, n): 200 y los octetos, u otro numero HTTP; 0 si no se pudo. 0: hay otra en marcha, o no cabe */
#define RED_URL 360u
int  Red_Pide(const char *url, uint32_t metodo, uint8_t *b, uint32_t cabe, void (*fin)(int estado, uint32_t n));
int  Red_Va(void);                                       /* 1: hay una pagina en marcha */
void Red_Para(void);                                     /* dejar la pagina que se esta bajando */
extern volatile uint32_t red_n, red_tot;                 /* lo que lleva */
char *Red_Url(char *b, const char *s);                   /* escribe s con los %XX que haga falta; devuelve el final */
void Red_Hora(int si);                                   /* encender o apagar la hora de Internet, y guardarlo */
const char *Red_Halla(const char *t, const char *p);       /* donde esta p en t, o 0 */
/* conexiones seguidas (telnet), dos */
enum { RT_NADA, RT_ABRE, RT_BIEN, RT_MAL };
void Red_Abre(int i, const char *host, uint32_t puerto);
void Red_Cierra(int i);
int  Red_Estado(int i);
int  Red_Manda(int i, const char *s);                    /* 0: aun no ha salido lo anterior */
extern void (*red_llega)(int i, const uint8_t *d, uint32_t n);
/* una orden suelta (0x60 en adelante): da(n, d) con n < 0 si no contesta */
int  Red_Orden(uint32_t orden, const void *d, uint32_t n, uint32_t ms, void (*da)(int n, const uint8_t *d));
#endif
