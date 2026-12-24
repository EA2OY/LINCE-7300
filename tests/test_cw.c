/* SPDX-License-Identifier: GPL-3.0-only - lee s16 a 12 kHz y escribe las lineas de cada canal CW */
#include <stdio.h>
#include <stdlib.h>
#include "cwmulti.h"
static void line(uint32_t c, int hz, int wpm, const char *t) { printf("%u|%d|%d|%s\n", c, hz, wpm, t); }
int main(int n, char **a)
{
    void *m = calloc(1, Cwm_Bytes());
    FILE *f = fopen(a[n - 1], "rb");
    int16_t s[120]; float x[120];
    Cwm_Init(m, line);
    while (f && fread(s, 2, 120, f) == 120) {
        for (int i = 0; i < 120; i++) x[i] = (float)s[i] / 32768.0f;
        Cwm_Feed(m, x, 120);
    }
    Cwm_Stop(m);
    fprintf(stderr, "%u bytes\n", Cwm_Bytes());
    return 0;
}
