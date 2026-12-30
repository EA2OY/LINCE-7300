/* SPDX-License-Identifier: GPL-3.0-only */
#include "app.h"
#define SON_RICO
#include "../../comun/sonido.h"
#include "../../comun/datos.h"
#include "../../comun/callar.inc"
void App_Tick(uint32_t ms, int abierta) { Son_Tick(ms); Ca_Tick(abierta && mi_callar); }
void App_Para(void) { Ca_Cierra(); }
