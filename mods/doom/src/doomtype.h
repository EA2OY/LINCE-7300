/* SPDX-License-Identifier: GPL-2.0-or-later - de PrBoom/GBADoom, reducido para LINCE */
#ifndef DOOMTYPE_H
#define DOOMTYPE_H
#ifdef __arm__                                           /* los angulos dan la vuelta; y los avisos de estilo del codigo original, fuera */
#pragma GCC optimize ("wrapv")
#pragma GCC diagnostic ignored "-Wparentheses"
#pragma GCC diagnostic ignored "-Wunused"
#endif
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <limits.h>
#include <assert.h>
typedef unsigned char byte;
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define int_64_t  long long
#define uint_64_t unsigned long long
#define CONSTFUNC __attribute__((const))
#define PUREFUNC  __attribute__((pure))
#define NORETURN  __attribute__((noreturn))
#define PACKEDATTR __attribute__((packed))
#define SHORT(x) ((short)(x))
#define LONG(x)  ((int)(x))
#ifdef __arm__
#define RAPIDO __attribute__((optimize("O2")))
#else
#define RAPIDO
#endif
static inline int toupper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
#endif
