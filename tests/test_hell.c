/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: Feld-Hell en el PC. test_hell tx TEXTO HZ > audio; test_hell rx HZ < audio > grises (16 bits, 8 kHz) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "../mods/hell/src/hell.h"
static uint8_t b[HE_N];
int main(int a, char **v)
{
#ifdef _WIN32
    _setmode(0, _O_BINARY); _setmode(1, _O_BINARY);
#endif
    he_b = b;
    if (a > 3 && !strcmp(v[1], "tx")) { int fin = 0; He_Tx(v[2], (float)atof(v[3])); for (;;) { const int16_t s = He_Muestra(&fin); if (fin) return 0; fwrite(&s, 2, 1, stdout); } }
    static int16_t x[400];
    He_Empieza((float)atof(v[2]));
    for (size_t n; (n = fread(x, 2, 400, stdin)) > 0;) He_Mete(x, (uint32_t)n);
    fwrite(b, 1, he_w < HE_N ? he_w : HE_N, stdout);
    return 0;
}
