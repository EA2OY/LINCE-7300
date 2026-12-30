/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - con un juego abierto, calla lo que se recibe y deja solo el sonido del juego: cierra del todo el silenciador (SQL, orden 14 03)
 * y al salir lo deja como estaba. El volumen no se toca: bajaria tambien el juego. Si mientras tanto se gira el mando SQL, manda el mando.
 * Una senal muy fuerte puede abrirlo. Permiso radio.control. Se incluye en un .c de la app; el ajuste es mi_callar (LINCE.SET). */
#include "ic705.h"
static uint8_t ca_puesto, ca_antes[2], ca_veces;
static uint32_t ca_t;
static int ca_pon(uint8_t a, uint8_t b) { const uint8_t c[4] = { 0x14, 0x03, a, b }; return !ic_civ(c, 4, 0, 0); }
static int ca_lee(uint8_t *a) { static const uint8_t Q[2] = { 0x14, 0x03 }; return ic_civ(Q, 2, a, 4) >= 4; }
static int ca_quita(void)
{
    uint8_t a[4];
    if (!ca_lee(a)) return 0;
    if (a[2] != 2u || a[3] < 0x54u) return 1;            /* lo ha movido el operador */
    return ca_pon(ca_antes[0], ca_antes[1]);
}
static void Ca_Tick(uint32_t callar)                     /* en cada ui.tick: 1 con el juego abierto y el ajuste puesto */
{
    uint8_t a[4];
    if (callar == ca_puesto) { ca_veces = 0; return; }
    if (ca_t++ % 64u || ca_veces > 60u) return;          /* sin poder: se deja estar */
    ca_veces++;
    if (callar) {
        if (!ca_lee(a)) return;
        ca_antes[0] = a[2]; ca_antes[1] = a[3];
        if (!ca_pon(2, 0x55)) return;
        ic_log("radio.callada");
    } else {
        if (!ca_quita()) return;
        ic_log("radio.devuelta");
    }
    ca_puesto = (uint8_t)callar;
}
static void Ca_Cierra(void)                              /* en on_stop */
{
    for (int i = 0; i < 20 && ca_puesto; i++) if (ca_quita()) ca_puesto = 0;
}
