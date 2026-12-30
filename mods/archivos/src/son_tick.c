/* SPDX-License-Identifier: GPL-3.0-only */
#include "archivos.h"
#define SON_RICO
#include "../../comun/sonido.h"
void App_Tick(uint32_t ms, int abierta) { (void)abierta; Son_Tick(ms); }
void App_Para(void) {}
