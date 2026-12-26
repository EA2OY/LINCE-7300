/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: RTTY y PSK, del archivo (12 kHz, 16 bits) al texto, o del texto a 8 kHz.
 *   rx MODO archivo | varias MODO archivo (las seis, al final) | tx MODO hz texto salida */
#include "../mods/texto/src/teletipo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void pon(char c) { if (c != '\r') putchar(c); }
int main(int c, char **a)
{
    (void)c;
    const uint32_t m = (uint32_t)atoi(a[2]);
    if (a[1][0] == 't') {
        FILE *f = fopen(a[5], "wb");
        uint32_t n = 0;
        const uint32_t dice = Ttx_Init(m, atoi(a[3]), a[4]);
        for (int fin = 0; !fin; n++) { int16_t s = Ttx_Muestra(&fin); fwrite(&s, 2, 1, f); }
        fclose(f);
        printf("%u de %u muestras\n", n, dice);
        return n > dice;
    }
    void *o = malloc(Tty_Bytes());
    Tty_Init(o, m, 1500, pon, 0);
    FILE *f = fopen(a[3], "rb");
    int16_t s[120]; float x[120]; uint32_t sync = 0, t = 0;
    while (fread(s, 2, 120, f) == 120) {
        for (int i = 0; i < 120; i++) x[i] = s[i] / 32768.0f;
        Tty_Feed(o, x, 120);
        t++;
        if (Tty_Get(o)->sync != sync) { sync = Tty_Get(o)->sync; fprintf(stderr, "[%.1f s %s %d Hz q%d]\n", t / 100.0, sync ? "SI" : "no", Tty_Get(o)->hz, Tty_Get(o)->snr10); }
    }
    if (a[1][0] == 'v') {
        printf("\n");
        Tty_Para(o);
        for (uint32_t k = 0; k < TTY_CH; k++) {
            const Tty_Can *v = Tty_Canal(o, k);
            printf("#%u %d %s", k, v->v.hz, k == Tty_Elegida(o) ? "* " : "");
            for (uint32_t i = v->n > TTY_TEXT ? v->n - TTY_TEXT : 0; i < v->n; i++) putchar(v->text[i % TTY_TEXT]);
            printf("\n");
        }
    }
    return 0;
}
