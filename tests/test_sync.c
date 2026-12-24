/* SPDX-License-Identifier: GPL-3.0-only - el ajuste de hora (mods/ft8/src/sync.c) con gente que va bien y gente que no */
#include <stdio.h>
#include <stdlib.h>
#include "sync.h"
static int mal;
static uint32_t rs = 7; static int32_t rnd(int32_t a, int32_t b) { rs = rs * 1103515245u + 12345u; return a + (int32_t)((rs >> 8) % (uint32_t)(b - a + 1)); }
static void debe(int c, const char *t, int32_t v) { printf("%s %s (%d ms)\n", c ? "PASS" : "FAIL", t, v); mal += !c; }
/* turnos con nb estaciones buenas (a clock ms) y nm malas (a bad ms, cada una con su error si suelto) */
static int32_t corre(struct sync *s, uint32_t mode, int turnos, int nb, int32_t clock, int nm, int32_t bad, int suelto, int qso, int32_t *salto)
{
    static int32_t extra[64];
    for (int i = 0; i < 64; i++) extra[i] = suelto ? rnd(-2500, 2500) : 0;
    int32_t before = s->adj; *salto = 0;
    for (int t = 0; t < turnos; t++) {
        uint32_t id[32], n = 0; int16_t dt[32]; const int32_t run = s->adj;
        for (int i = t & 1; i < nb && n < 32; i += 2) { id[n] = 1000u + (uint32_t)i; dt[n++] = (int16_t)(clock - run + rnd(-60, 60) + (mode == 2 ? rnd(0, 700) : 0)); }
        for (int i = t & 1; i < nm && n < 32; i += 2) { id[n] = 5000u + (uint32_t)i; dt[n++] = (int16_t)(bad + extra[i] - run + rnd(-20, 20)); }
        Sync_Slot(s, mode, run, id, dt, n, qso);
        if (abs(s->adj - before) > *salto) *salto = abs(s->adj - before);
        before = s->adj;
    }
    return s->adj;
}
int main(void)
{
    struct sync s; int32_t j, a;
#define NUEVO Sync_Reset(&s)
    NUEVO; a = corre(&s, 0, 8, 10, 1300, 0, 0, 0, 0, &j); debe(abs(a - 1300) < 90, "FT8: reloj 1,3 s mal, se corrige", a);
    NUEVO; a = corre(&s, 1, 10, 8, -1800, 0, 0, 0, 0, &j); debe(abs(a + 1800) < 90, "FT4: reloj 1,8 s mal al reves", a);
    NUEVO; a = corre(&s, 0, 30, 10, 0, 4, 1500, 0, 0, &j); debe(abs(a) < 90, "cuatro que van 1,5 s mal, juntos, contra diez: ni caso", a);
    NUEVO; a = corre(&s, 0, 30, 9, 700, 6, 0, 1, 0, &j); debe(abs(a - 700) < 90, "seis cada uno con su error entre nueve buenos", a);
    NUEVO; a = corre(&s, 0, 30, 0, 0, 12, 0, 1, 0, &j); debe(abs(a) < 400, "doce cada uno por su lado: no se fia", a);
    NUEVO; a = corre(&s, 0, 40, 2, 1500, 0, 0, 0, 0, &j); debe(a == 0, "solo dos estaciones: no se fia", a);
    NUEVO; a = corre(&s, 0, 40, 0, 0, 1, 2000, 0, 0, &j); debe(a == 0, "una sola que insiste: ni caso", a);
    NUEVO; a = corre(&s, 0, 20, 10, 4200, 0, 0, 0, 0, &j); debe(a == 0 && s.far, "4,2 s: no corrige y avisa", a);
    NUEVO; a = corre(&s, 0, 20, 10, 1000, 0, 0, 0, 1, &j); debe(a == 0, "salto grande durante un contacto: espera", a);
    a = corre(&s, 0, 6, 10, 1000, 0, 0, 0, 0, &j); debe(abs(a - 1000) < 90, "y al acabar el contacto lo hace", a);
    a = corre(&s, 0, 40, 10, 1250, 0, 0, 0, 1, &j); debe(abs(a - 1250) < 90 && j <= 100, "deriva pequena durante un contacto: poco a poco", j);
    a = corre(&s, 2, 60, 6, 1250, 0, 0, 0, 0, &j); debe(abs(a - 1250) < 260, "FT2 despues de FT8: conserva el ajuste", a);
    NUEVO; a = corre(&s, 2, 60, 6, -900, 0, 0, 0, 0, &j); debe(a > -1150 && a < -600, "FT2 solo: reloj 0,9 s mal", a);
    NUEVO; a = corre(&s, 2, 60, 6, 1000, 0, 0, 0, 0, &j); debe(a > 600 && a < 1300, "FT2 solo: reloj 1 s mal al reves", a);
    NUEVO; a = corre(&s, 2, 200, 6, 0, 0, 0, 0, 0, &j); debe(abs(a) < 260, "FT2 en hora: los 0,7 s de Decodium no lo mueven", a);
    debe(Sync_Id("CQ EA2OY IN91") == Sync_Id("EA1ABC EA2OY -07") && Sync_Id("CQ DX EA2OY IN91") == Sync_Id("EA1ABC <EA2OY> 73") && Sync_Id("CQ EA2OY IN91"), "la misma estacion en CQ y contestando", 0);
    debe(Sync_Id("EA1ABC EA2OY -07") != Sync_Id("EA2OY EA1ABC -07") && !Sync_Id("EA1ABC <...> 73") && !Sync_Id("TNX BOB 73 GL") && !Sync_Id(""), "quien transmite, y textos sin indicativo", 0);
    printf("RESULTADO: %s\n", mal ? "FAIL" : "PASS");
    return mal != 0;
}
