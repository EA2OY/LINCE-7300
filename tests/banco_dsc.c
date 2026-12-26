/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: el receptor DSC de la app en el PC. banco_dsc IN.wav [centro [en [canal]]]; el centro, si no se da, 1000.
 * Escribe como dsc_wav de x6100_gui, para usar su run_tests.py, y detras las lineas de la pantalla. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dsc.h"
static uint32_t en, canal;
static void sale(const dsc_message_t *m, void *u)
{
    char l[DSC_LINEAS][39]; uint32_t c, k = Dsc_Texto(m, en, canal, l, &c); (void)u;
    printf("%.1f %s", m->start_t, m->verified ? "OK " : m->ecc_ok ? "ECC" : "BAD");
    for (int i = 0; i < m->n; i++) printf(" %d", m->sym[i]);
    printf(" | %u", (unsigned)c);
    for (uint32_t i = 0; i < k; i++) printf(" / %s", l[i]);
    printf("\n");
}
int main(int n, char **a)
{
    short b[120]; float x[120]; size_t k; FILE *f = fopen(a[1], "rb");
    if (!f) return 1;
    en = n > 3 && !strcmp(a[3], "en"); canal = n > 4 ? (uint32_t)atol(a[4]) : 2187500u;
    dsc_decoder_t *d = dsc_decoder_init(malloc(dsc_decoder_bytes()), n > 2 ? (float)atof(a[2]) : 1000.0f, sale, 0);
    fseek(f, 44, SEEK_SET);
    while ((k = fread(b, 2, 120, f)) == 120) { for (int i = 0; i < 120; i++) x[i] = b[i] / 32768.0f; dsc_decoder_process(d, x, 120); }
    memset(x, 0, sizeof x); for (int i = 0; i < 400; i++) dsc_decoder_process(d, x, 120);
    dsc_decoder_flush(d); fprintf(stderr, "memoria %u\n", dsc_decoder_bytes()); return 0;
}
