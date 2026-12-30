/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: SELCAL y senales horarias en el PC. test_reloj_selcal selcal|hora < audio de 16 bits a 8 kHz */
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "../mods/selcal/src/selcal.h"
#include "../mods/reloj/src/horaria.h"
static void cod(const char *c, int d) { printf("%s %d\n", c, d); }
static void hora(const Trama_H *t) { printf("%d %d %d %d %d %d %.1f\n", t->est, t->ano, t->dia, t->h, t->m, t->s, t->n0); }
int main(int a, char **v)
{
    static int16_t x[400];
#ifdef _WIN32
    _setmode(0, _O_BINARY);
#endif
    const int h = a > 1 && !strcmp(v[1], "hora");
    if (h) Ho_Empieza(hora); else Sc_Empieza(cod);
    for (size_t n; (n = fread(x, 2, 400, stdin)) > 0;) if (h) Ho_Mete(x, (uint32_t)n); else Sc_Mete(x, (uint32_t)n);
    if (h) fprintf(stderr, "octetos %u golpe %.1f fase %d bits %u\n", ho_chu_octetos, ho_golpe, ho_fase, ho_nb);
    return 0;
}
