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
/* con el juego abierto, fuera lo que no se ve ni se oye: el espectro, que lo dibuja la CPU, y NR, NB y el notch automatico. Al salir, como estaba:
 * si la radio esta ocupada se repite hasta que lo acepte */
static uint8_t cm_mio, cm_visto, cm_paso, cm_veces;
static int cm_pon(uint32_t i, uint8_t v)
{
    static const uint8_t Q[4][2] = { { 0x27, 0x10 }, { 0x16, 0x40 }, { 0x16, 0x22 }, { 0x16, 0x41 } };
    uint8_t c[4] = { Q[i][0], Q[i][1], v, 0 };
    if (v < 2u) return !ic_civ(c, 3, 0, 0);
    return ic_civ(Q[i], 2, c, sizeof c) >= 3 ? 1 + c[2] : 0;      /* 0 no contesta, 1 quitado, 2 puesto */
}
static void Cm_Tick(uint32_t abierta)                    /* en cada ui.tick */
{
    static uint32_t t;
    if (abierta == cm_visto || t++ % 16u) return;
    if (abierta) {
        const int r = cm_pon(cm_paso, 2);
        if ((!r || (r == 2 && !cm_pon(cm_paso, 0))) && ++cm_veces < 60u) return;
        if (r == 2 && cm_veces < 60u) cm_mio |= (uint8_t)(1u << cm_paso);
    } else if (cm_mio >> cm_paso & 1u) { if (!cm_pon(cm_paso, 1)) return; cm_mio &= (uint8_t)~(1u << cm_paso); }
    cm_veces = 0;
    if (++cm_paso == 4u) { cm_paso = 0; cm_visto = (uint8_t)abierta; ic_log_u32("radio.calma", cm_mio); }
}
static void Cm_Cierra(void) { for (uint32_t k = 0; k < 80u && cm_mio; k++) if (cm_mio >> (k & 3u) & 1u && cm_pon(k & 3u, 1)) cm_mio &= (uint8_t)~(1u << (k & 3u)); }      /* en on_stop */
