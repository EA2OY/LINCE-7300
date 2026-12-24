/* SPDX-License-Identifier: GPL-3.0-only
 * Banco de PC de los receptores de la app IMAGEN: lee audio s16 a 12 kHz y escribe la imagen (PPM / PGM).
 *   test_imagen sstv entrada.raw salida.ppm        test_imagen fax120|fax90|fax60 entrada.raw salida.pgm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sstv.h"
#include "wefax.h"
static uint8_t img[1200u * 1810u * 3u];
static uint32_t W, H;
static void color(void *c, uint16_t y, const uint8_t *p, uint16_t w)
{ (void)c; W = w; if (y < 1200u) { memcpy(img + 3u * w * y, p, 3u * w); if (y >= H) H = y + 1u; } }
static void gris(void *c, uint16_t y, const uint8_t *p, uint16_t w)
{ (void)c; W = w; if (y < 1200u) { memcpy(img + (uint32_t)w * y, p, w); if (y >= H) H = y + 1u; } }
int main(int n, char **a)
{
    if (n < 4) return 2;
    const int fax = !strncmp(a[1], "fax", 3);
    void *m = malloc(fax ? Wefax_WorkBytes() : Sstv_WorkBytes());
    if (!(fax ? Wefax_Start(m, Wefax_WorkBytes(), gris, 0, (uint8_t)atoi(a[1] + 3))
              : Sstv_Start(m, Sstv_WorkBytes(), color, 0))) return 3;
    FILE *f = fopen(a[2], "rb");
    int16_t s[120]; float x[120];
    while (f && fread(s, 2, 120, f) == 120) {
        for (int i = 0; i < 120; i++) x[i] = (float)s[i] / 32768.0f;
        if (fax) { Wefax_IsrRx12k(x, 120); Wefax_Step(1000000); } else { Sstv_IsrRx12k(x, 120); Sstv_Step(1000000); }
    }
    if (fax) {
        Wefax_Status_t t; Wefax_Status(&t);
        printf("estado %u lineas %u fase %u parada %u reloj %d ppm imagen %u bytes %u\n", t.state, t.line, t.phasing_lines,
               t.stop_seen, t.clock_ppm, t.image_id, Wefax_WorkBytes());
        if (t.state == WEFAX_IMAGE) Wefax_ForceStop();
    } else {
        Sstv_Status_t t; Sstv_Status(&t);
        printf("modo %s estado %u lineas %u/%u reloj %d ppm bytes %u\n", t.mode_name, t.state, t.line, t.lines_total,
               t.clock_ppm, Sstv_WorkBytes());
    }
    f = fopen(a[3], "wb");
    fprintf(f, "P%c\n%u %u\n255\n", fax ? '5' : '6', W, H);
    fwrite(img, fax ? 1 : 3, W * H, f);
    fclose(f);
    return 0;
}
