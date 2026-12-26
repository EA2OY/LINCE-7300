/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: 2 s de antes y el turno de una baliza, por la entrada, 12 kHz; ver test_balizas.py */
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "balizas.h"
int main(int n, char **a)
{
    int16_t x[240]; void *m = malloc(Bal_Bytes()); int32_t db, ms; float r; (void)n;
#ifdef _WIN32
    _setmode(0, _O_BINARY);
#endif
    Bal_Init(m);
    for (int i = 0; i < 100 + 350 && fread(x, 2, 240, stdin) == 240; i++) Bal_Mete(m, x, 240, 1000.0f);
    const int ok = Bal_Mira(m, 100, (uint32_t)atoi(a[1]), &db, &ms, &r);
    printf("%d %d %d %.2f\n", ok, (int)db, (int)ms, r); return 0;
}
