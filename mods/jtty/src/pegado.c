/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: lo que kiss_fft pide de la biblioteca de C. Se le da la memoria hecha: malloc no se usa */
#include <stddef.h>
#include <stdint.h>
#include "ic705.h"
void *malloc(size_t n) { (void)n; return 0; }
void *calloc(size_t n, size_t m) { (void)n; (void)m; return 0; }
void free(void *p) { (void)p; }
void exit(int c) { (void)c; for (;;) ic_sleep_ms(1000); }
int fprintf(void *f, const char *t, ...) { (void)f; ic_log(t); return 0; }
int fputs(const char *s, void *f) { (void)f; ic_log(s); return 0; }
static uint32_t nada[16];
void *_impure_ptr = nada;
