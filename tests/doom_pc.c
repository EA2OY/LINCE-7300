/* SPDX-License-Identifier: GPL-2.0-or-later
 * EA2OY - el motor de DOOM en el PC, sin la radio: juega solo con las demos del WAD o con ordenes, y saca fotos.
 *   doom_pc WAD DOOM.BIN CARPETA orden...
 * ordenes: demo N | nueva DIF EP MAP | m ADE LAT GIRO FUEGO USA TICS | arma N | tics N | foto NOMBRE | mapa N | guarda F | carga F | truco N | wav F SEG | estado | libre
 * | nivel (pasa al siguiente) | es | mem KB (antes de nada) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ic705.h"
#include "motor_d.h"
#include "g_game.h"
#include "z_zone.h"
#include "global_data.h"
#include "i_sound.h"
static FILE *f[4];
int ic_file_open(const char *p, int w) { for (int i = 0; i < 4; i++) if (!f[i]) { f[i] = fopen(p, w ? "wb" : "rb"); return f[i] ? i : -1; } return -1; }
int ic_file_read(int h, void *b, uint32_t n) { return (int)fread(b, 1, n, f[h]); }
int ic_file_write(int h, const void *b, uint32_t n) { return (int)fwrite(b, 1, n, f[h]); }
int ic_file_seek(int h, uint32_t o) { return fseek(f[h], (long)o, SEEK_SET); }
int ic_file_close(int h) { fclose(f[h]); f[h] = 0; return 0; }
static uint32_t pal[256]; static int npal;
uint8_t L_color(uint32_t c) { for (int i = 0; i < npal; i++) if (pal[i] == c) return (uint8_t)i; pal[npal] = c; return (uint8_t)npal++; }
void D_Descansa(void) { }
void D_Escribe(int x, int y, const char *t, int n) { static char u[600]; if (strncmp(u, t, 599)) { strncpy(u, t, 599); printf("texto %d,%d: %.60s\n", x, y, t); } (void)n; }
static _Alignas(16) uint8_t fb[480 * 272], zona[4 << 20];
static void foto(const char *n)
{
    FILE *o = fopen(n, "wb");
    fprintf(o, "P6 480 272 255\n");
    const uint8_t *re = D_Remap();
    uint32_t p[256] = { 0 };
    for (int i = 0; i < 256; i++) D_Color(d_paleta, i, &p[re[i]]);
    for (int i = 0; i < 480 * 272; i++) { const uint32_t c = p[fb[i]]; fputc(c >> 16 & 255, o); fputc(c >> 8 & 255, o); fputc(c & 255, o); }
    fclose(o);
}
static uint32_t mal, cuadros;
static void va(int n) { for (int i = 0; i < n; i++) { if (!D_Paso() || !D_Pinta(fb)) { printf("ERROR %s en el tic %d\n", D_Error(), _g->gametic); mal = 1; return; } cuadros++; if (Z_Libre() < 0) mal = 1; } }
void Z_Lista(void);
extern int w_faltas;
static uint8_t fund[480 * 272];
int main(int c, char **v)
{
    static uint8_t d[200000];
    uint32_t mem = 1000u << 10;
    setvbuf(stdout, 0, _IONBF, 0);
    FILE *b = fopen(v[2], "rb");
    fread(d, 1, sizeof d, b); fclose(b);
    int i = 4;
    if (c > i && !strcmp(v[i], "mem")) { mem = (uint32_t)atoi(v[i + 1]) << 10; i += 2; }
    d_fundido = fund;
    if (!D_Arranca(v[1], zona, mem, d)) { printf("ERROR al abrir: %s\n", D_Error()); return 1; }
    D_Colores();
    printf("abierto; libre %u\n", Z_Libre());
    for (; i < c && !mal; i++) {
        const char *o = v[i]; char r[300];
#define N atoi(v[++i])
        if (!strcmp(o, "demo")) { static char n[8]; sprintf(n, "DEMO%d", N); D_Demo(n); }
        else if (!strcmp(o, "nueva")) { const int a = N, e = N, m = N; if (!D_Nueva(a, e, m)) { printf("ERROR %s\n", D_Error()); return 1; } va(1); printf("E%dM%d; libre %u\n", e, m, Z_Libre()); }
        else if (!strcmp(o, "m")) { d_man.ade = N; d_man.lat = N; d_man.giro = N; d_man.fuego = N; d_man.usa = N; va(N); }
        else if (!strcmp(o, "corre")) d_man.corre = N;
        else if (!strcmp(o, "arma")) d_man.arma = N;
        else if (!strcmp(o, "tics")) va(N);
        else if (!strcmp(o, "mapa")) D_Mapa(N);
        else if (!strcmp(o, "truco")) D_Truco(N);
        else if (!strcmp(o, "es")) D_Textos(d, 1);
        else if (!strcmp(o, "titulo")) { D_Titulo(fb); printf("titulo; libre %u\n", Z_Libre()); }
        else if (!strcmp(o, "zona")) Z_Lista();
        else if (!strcmp(o, "nivel")) G_ExitLevel();
        else if (!strcmp(o, "secreto")) G_SecretExitLevel();
        else if (!strcmp(o, "foto")) { sprintf(r, "%s/%s.ppm", v[3], v[++i]); foto(r); }
        else if (!strcmp(o, "guarda")) { sprintf(r, "%s/%s", v[3], v[++i]); printf("guarda %d\n", D_Guarda(r, "hola", 4)); }
        else if (!strcmp(o, "carga")) { sprintf(r, "%s/%s", v[3], v[++i]); printf("carga %d\n", D_Carga(r, 4)); }
        else if (!strcmp(o, "wav")) {
            sprintf(r, "%s/%s", v[3], v[++i]);
            const int s = N * 8000; FILE *w = fopen(r, "wb");
            const uint32_t h[11] = { 0x46464952, 36 + s * 2, 0x45564157, 0x20746D66, 16, 0x00010001, 8000, 16000, 0x00100002, 0x61746164, s * 2 };
            fwrite(h, 4, 11, w);
            int32_t mx = 0; double e = 0;
            for (int k = 0; k < s; k++) { if (k % 229 == 0) va(1); const int16_t q = (int16_t)I_Muestra(); if (abs(q) > mx) mx = abs(q); e += (double)q * q; fwrite(&q, 2, 1, w); }
            fclose(w); printf("wav: tope %d, media %d\n", mx, (int)__builtin_sqrt(e / s));
        }
        else if (!strcmp(o, "estado")) { Estado e; D_Estado(&e); const mobj_t *p = _g->player.mo; printf("tic %d estado %d E%dM%d vida %d arma %d municion %d x %d y %d ang %u muertos %d/%d libre %u faltas %d\n", _g->gametic, e.estado, e.episodio, e.nivel, e.vida, e.arma, _g->player.ammo[0], p ? p->x >> 16 : 0, p ? p->y >> 16 : 0, p ? p->angle >> 24 : 0, _g->player.killcount, _g->totalkills, Z_Libre(), w_faltas); }
        else printf("?? %s\n", o);
    }
    printf("fin: %u cuadros\n", cuadros);
    return (int)mal;
}
