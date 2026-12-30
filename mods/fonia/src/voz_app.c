/* SPDX-License-Identifier: GPL-3.0-only */
#include "../../comun/voz.inc"
/* la memoria de voz que esta ocupada por el silencio (1-8) y con copia: la grabacion del usuario esta en la copia. 0: ninguna */
uint32_t Voz_Ocupada(void)
{
    char m[2] = { 0, 0 };
    const int f = ic_file_open(INF, 0);
    if (f < 0) return 0;
    const int n = lee(f, m, 2);
    ic_file_close(f);
    return n == 2 && m[1] == 'B' ? (uint32_t)(m[0] - '0') : 0;
}
