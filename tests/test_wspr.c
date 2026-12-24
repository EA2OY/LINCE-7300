/* SPDX-License-Identifier: GPL-3.0-only - lee s16 a 12 kHz (120 s) y escribe lo descifrado */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "wsprd.h"
int main(int n, char **a)
{
    void *m = calloc(1, Wsprd_Bytes());
    static int16_t x[1440000];
    static Wspr_Spot s[50];
    FILE *f = fopen(a[n - 1], "rb");
    size_t k = f ? fread(x, 2, 1440000, f) : 0;
    Wsprd_Init(m);
    if (n > 2) {                                  /* tono: test_wspr CENTRO archivo */
        float r;
        Wsprd_Begin(m, (float)atof(a[1]));
        for (size_t i = 0; i + 120 <= k; i += 120) Wsprd_Feed(m, x + i, 120);
        const float hz = Wsprd_Tone(m, 4096, &r);
        printf("%.4f %.1f\n", hz, r);
        return 0;
    }
    Wsprd_Begin(m, 1500.0f);
    for (size_t i = 0; i + 120 <= k; i += 120) Wsprd_Feed(m, x + i, 120);
    clock_t t = clock();
    uint32_t g = Wsprd_Decode(m, s, 50, 0);
    for (uint32_t i = 0; i < g; i++)
        printf("%s %s %d %d %.1f %.1f %d\n", s[i].call, s[i].grid, s[i].dbm, s[i].snr, s[i].dt10 / 10.0, s[i].hz10 / 10.0, s[i].drift);
    fprintf(stderr, "%u bytes, %.2f s\n", Wsprd_Bytes(), (double)(clock() - t) / CLOCKS_PER_SEC);
    return 0;
}
