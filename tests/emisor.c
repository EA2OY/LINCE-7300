/* SPDX-License-Identifier: GPL-3.0-only - banco de PC de los emisores: escribe s16 a 8 kHz
 *   emisor olivia MODO CENTRO TEXTO salida | emisor sstv MODO FILAS imagen.rgb salida | emisor wspr INDICATIVO LOCATOR DBM HZ salida | emisor simbolos ... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../mods/texto/src/olivia_tx.h"
#include "../mods/imagen/src/sstv_tx.h"
#include "../mods/wspr/src/wspr_tx.h"
int main(int n, char **a)
{
    int fin = 0; uint32_t k = 0, pico = 0, total = 0; int16_t (*f)(int *);
    static uint8_t im[320 * 256 * 3], s[162];
    if (!strcmp(a[1], "olivia")) { total = Otx_Init((uint32_t)atoi(a[2]), atoi(a[3]), a[4]); f = Otx_Muestra; }
    else if (!strcmp(a[1], "sstv")) { FILE *g = fopen(a[4], "rb"); if (!g || fread(im, 1, sizeof im, g) != sizeof im) return 2; fclose(g); total = Stx_Init((uint32_t)atoi(a[2]), im, (uint32_t)atoi(a[3])); f = Stx_Muestra; }
    else { if (!Wtx_Codifica(a[2], a[3], atoi(a[4]), s)) { puts("NO CABE"); return 3; }
        if (!strcmp(a[1], "simbolos")) { for (int i = 0; i < 162; i++) putchar('0' + s[i]); return 0; }
        Wtx_Init(s, (float)atof(a[5]), 8000); total = WTX_MUESTRAS + 8000; f = Wtx_Muestra; }
    FILE *o = fopen(a[n - 1], "wb");
    while (!fin && k < 5000000) { int16_t v = f(&fin); uint32_t z = (uint32_t)abs(v); if (z > pico) pico = z; fwrite(&v, 2, 1, o); k++; }
    fclose(o);
    printf("%u muestras (previstas %u), %.2f s, pico %u\n", k, total, k / 8000.0, pico);
    return !fin;
}
