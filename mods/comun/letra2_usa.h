/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: incluir despues de ic705_ui.h. Los textos de la app, con la letra suave (letra2.c) */
#ifndef LETRA2_USA
#define LETRA2_USA
#include <stdint.h>
#include "ic705_ui.h"
uint32_t L2_texto(uint32_t x, uint32_t y, const char *s, int k, uint32_t argb);
#define ic_gfx_text(x, y, s, k, c) L2_texto(x, y, s, k, c)
#endif
