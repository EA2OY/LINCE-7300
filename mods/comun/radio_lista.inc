/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - deja la radio lista para una app digital: quita el espectro (M.SCOPE) al abrirla y lo vuelve a poner al cerrarla.
 * Con el puesto, la radio gasta tiempo en dibujarlo, tapa la app, y hubo quien paso horas sin descifrar nada (EA1HG, EA5AOK).
 * Solo se quita una vez, al abrir: si el operador lo pone luego, se respeta. Permiso radio.control. Se incluye en un .c de la app. */
static uint8_t rl_visto, rl_mio, rl_veces;
static uint32_t rl_t;
static int rl_pon(uint8_t v) { const uint8_t c[3] = { 0x27, 0x10, v }; return !ic_civ(c, 3, 0, 0); }
static void Rl_Tick(uint32_t abierta)                    /* en cada ui.tick */
{
    if (abierta == rl_visto || rl_t++ % 64u) return;
    uint8_t a[4] = { 0 };
    static const uint8_t Q[2] = { 0x27, 0x10 };
    const int cansado = ++rl_veces > 60u;                /* 2,5 s sin poder: se deja estar */
    if (abierta) {
        const int n = ic_civ(Q, 2, a, sizeof a);
        if (!cansado && (n < 3 || (a[2] == 1u && !rl_pon(0)))) return;
        rl_mio = n >= 3 && a[2] == 1u && !cansado;
        if (rl_mio) ic_log("radio.scope_off");
    } else {
        if (rl_mio && !cansado && !rl_pon(1)) return;
        rl_mio = 0;
    }
    rl_visto = (uint8_t)abierta;
    rl_veces = 0;
}
static void Rl_Cierra(void)                              /* en on_stop: ya no hay mas vueltas */
{
    for (int i = 0; i < 20 && rl_mio; i++) if (rl_pon(1)) rl_mio = 0;
}
