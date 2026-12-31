/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - las maquinas de EMULA en el PC:  emula_pc juego.nes cuadros salida [memoria en KB] [cuadro:botones ...]
 * Deja salida.ppm (el ultimo cuadro), salida.raw (el sonido, 8 kHz, 16 bits) y dice los tiempos. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../mods/emula/src/emu.h"
static FILE *f, *au;
static int32_t pico;
static uint32_t nau, leidas;
void Au(int32_t v) { if (v > 32767) v = 32767; if (v < -32768) v = -32768; if (abs(v) > pico) pico = abs(v); const int16_t s = (int16_t)v; fwrite(&s, 2, 1, au); nau++; }
static int lee(uint32_t a, uint8_t *d, uint32_t n) { leidas++; return !fseek(f, (long)a, SEEK_SET) && fread(d, 1, n, f) == n; }
static void foto(const char *s)
{
    FILE *o = fopen(s, "wb");
    fprintf(o, "P6 %d %d 255\n", em_w, em_h);
    for (int y = 0; y < em_h; y++) for (int x = 0; x < em_w; x++) { const uint32_t c = em_pal[em_px[y * EW + x]]; fputc((int)(c >> 16 & 255u), o); fputc((int)(c >> 8 & 255u), o); fputc((int)(c & 255u), o); }
    fclose(o);
}
int main(int argc, char **argv)
{
    static uint32_t pal[256]; static uint8_t tapa[MD_AL]; em_pal = pal; md_al = tapa;
    char b[600];
    const int n = atoi(argv[2]), kb = argc > 4 ? atoi(argv[4]) : 1200;
    f = fopen(argv[1], "rb"); if (!f) return 2;
    snprintf(b, sizeof b, "%s.raw", argv[3]); au = fopen(b, "wb");
    fseek(f, 0, SEEK_END); rom_tam = (uint32_t)ftell(f);
    const char *e = strrchr(argv[1], '.') + 1;
    for (int i = 0; i < 5 && e[i]; i++) em_ext[i] = (char)(e[i] >= 'a' ? e[i] - 32 : e[i]);
    const uint32_t kk = (uint32_t)kb * 1024u;
    Ar_Monta(calloc(1, kk - 200u * 1024u), kk - 200u * 1024u, calloc(1, 200u * 1024u), 200u * 1024u);
    em_px = calloc(EW, EH);
    rom_archivo = lee;
    const Maquina *m = !strcmp(em_ext, "NES") ? &m_nes : em_ext[0] == 'G' && (em_ext[1] == 'B' ) ? &m_gb : !strcmp(em_ext, "SMS") || !strcmp(em_ext, "GG") || !strcmp(em_ext, "SG") ? &m_sms : &m_md;
    uint8_t cab[512] = { 0 }; fseek(f, 0, SEEK_SET); const size_t nc = fread(cab, 1, 512, f);
    if (getenv("REGION")) em_region = atoi(getenv("REGION"));
    const int r = m->carga(cab, (uint32_t)nc);
    if (r != 1) { printf("no carga: %d\n", r); return 1; }
    const clock_t t0 = clock();
    int k = 5;
    for (int i = 0; i < n; i++) {
        while (k < argc && atoi(argv[k]) <= i) { const char *q = strchr(argv[k], ':') + 1; if (*q == 'S') { uint32_t z; void *p = m->estado(&z); static uint8_t *g; if (q[1] == '1') { g = malloc(z); memcpy(g, p, z); } else { memcpy(p, g, z); m->rehace(); } } else if (*q == 'F') { snprintf(b, sizeof b, "%s_%d.ppm", argv[3], i); foto(b); } else em_botones = (uint32_t)atoi(q); k++; }
        Rom_Descansa();
        m->cuadro();
    }
    snprintf(b, sizeof b, "%s.ppm", argv[3]); foto(b);
    uint32_t z = 0, zp = 0; (void)m->estado(&z); (void)m->pila(&zp);
    printf("%s %dx%d entera %d lecturas %u muestras %u (%.1f por cuadro) pico %d estado %u pila %u error %d  %.2f ms por cuadro\n", m->nombre, em_w, em_h, rom_entera, leidas, nau, (double)nau / n, pico, z, zp, rom_error, 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC / n);
    return 0;
}
