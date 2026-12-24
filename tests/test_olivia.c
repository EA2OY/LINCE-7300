/* SPDX-License-Identifier: GPL-3.0-only - lee s16 a 12 kHz y escribe el texto Olivia; argumentos: modo archivo */
#include <stdio.h>
#include <stdlib.h>
#include "olivia.h"
static void put(char c) { putchar(c); }
int main(int n, char **a)
{
    void *m = calloc(1, Olv_Bytes());
    FILE *f = fopen(a[n - 1], "rb");
    int16_t s[120]; float x[120];
    Olv_Init(m, (uint32_t)atoi(a[1]), 1500, put);
    int hz = 0;
    while (f && fread(s, 2, 120, f) == 120) {
        for (int i = 0; i < 120; i++) x[i] = (float)s[i] / 32768.0f;
        Olv_Feed(m, x, 120);
        if (Olv_Get(m)->sync) hz = Olv_Get(m)->hz;
    }
    fprintf(stderr, "%d Hz, %u bytes\n", hz, Olv_Bytes());
    return 0;
}
