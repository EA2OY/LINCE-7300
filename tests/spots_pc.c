/* SPDX-License-Identifier: GPL-3.0-only - prueba en el PC del lector de spots: spots_pc linea|0..3 < datos */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../mods/cluster/src/spots.h"
static void da(Spot *s) { int m, d; const uint32_t f = Sp_Dial(s, &m, &d); printf("%s|%u|%s|%d|%s|%s|%s|%d|%u|%d|%d\n", s->call, s->hz, s->modo, s->gr, s->ref, s->nota, s->de, s->min, f, m, d); }
int main(int c, char **v)
{
    static char b[1 << 20];
    if (c < 2) return 1;
    if (v[1][0] == 'l') { Spot s; while (fgets(b, 300, stdin)) if (Sp_Linea(b, &s)) da(&s); else puts("no"); return 0; }
    const size_t n = fread(b, 1, sizeof b - 1, stdin);
    Sp_Json(b, (uint32_t)n, atoi(v[1]), da);
    return 0;
}
