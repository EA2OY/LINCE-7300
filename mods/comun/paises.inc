/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver paises.h. Se incluye en una fuente de cada app, que lleva tambien ft8/src/cty.c */
#include <string.h>
#include "ic705.h"
#include "paises.h"
#include "mundo.h"
#include "../ft8/src/cty.h"
const char PA_CON[7][3] = { "EU", "NA", "SA", "AF", "AS", "OC", "AN" };
static int pa_f = -1;
static struct cty *pa_t;
static int pa_lee(void *c, uint32_t en, void *b, uint32_t n) { (void)c; return !(pa_f >= 0 && ic_file_seek(pa_f, en) >= 0 && ic_file_read(pa_f, b, n) == (int)n); }
void Pa_Cierra(void) { if (pa_f >= 0) ic_file_close(pa_f); pa_f = -1; if (pa_t) pa_t->ok = 0; }
int Pa_Busca(const char *call, Pa_Quien *q)
{
    memset(q, 0, sizeof *q);
    if (!call[0] || (!pa_t && !(pa_t = ic_alloc(sizeof *pa_t)))) return 0;
    if (pa_f < 0) { pa_f = ic_file_open("C:\\IC-705\\FT8\\CTY.BIN", 0); if (pa_f < 0) return 0; if (!cty_open(pa_t, pa_lee, 0)) { Pa_Cierra(); return 0; } }
    const uint32_t e = cty_lookup(pa_t, call);
    if (e == CTY_NONE || !cty_name(pa_t, e, q->nombre)) { if (pa_t->err) Pa_Cierra(); return 0; }
    uint32_t h = 2166136261u, a = 0, b = N_PAIS;
    for (const char *p = q->nombre; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    while (a < b) { const uint32_t m = (a + b) / 2u; if (PAISES[m].h < h) a = m + 1u; else b = m; }
    if (a < N_PAIS && PAISES[a].h == h) { q->p.la = (float)PAISES[a].la / 100.f; q->p.lo = (float)PAISES[a].lo / 100.f; q->utc = PAISES[a].utc; q->con = PAISES[a].con; q->cq = PAISES[a].cq; q->itu = PAISES[a].itu; q->sitio = 1; }
    return 1;
}
