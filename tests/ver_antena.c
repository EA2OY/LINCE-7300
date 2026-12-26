/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ANTENA en el PC: escribe cada pantalla en PPM y avisa de textos que se pisan o no caben.
 *   ver_antena VISTA CASO IDIOMA salida.ppm      CASO: 0 sin medir, 1 medida, 2 midiendo, 3 con comparacion, 4 avisos */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../mods/antena/src/antena.h"
volatile uint32_t idioma, voz_estado, voz_n; volatile int32_t voz_fin; char mi_call[12];
volatile uint32_t vista, volver, eligiendo, marca_sel, slot, seguro, cambio, plan_que, acoplador, M_fase, M_fin, M_i, M_n, M_aire, M_tope, M_mal;
uint32_t marca[2], obj_hz, his_n, M_temp, M_vd, M_po, M_dir, M_ref, M_w, ahora; uint16_t his[N_HIS];
Medida med, otra; Hueco hue[N_HUE]; Mejor tod[N_BAN]; Medidor mv; Punto M_p[N_PUN];
Cfg cfg = { 1, 2, 1, 1, 2, 0, 3, 0, 0xFB, 0x07, 0, 0 };
const uint8_t VATIOS[4] = { 5, 10, 20, 30 }; const uint16_t CORTES[4] = { 300, 500, 1000, 0 };
uint32_t roe(uint32_t r) { return r >= 4014u ? 9999u : 100u * (4096u + r) / (4096u - r); }
uint32_t M_vatios(void) { return VATIOS[cfg.w]; }
static uint32_t pal[4096], np = 1;
uint8_t L_color(uint32_t c) { for (uint32_t i = 0; i < np; i++) if (pal[i] == c) return (uint8_t)i; if (np < 253u) { pal[np] = c; return (uint8_t)np++; } printf("REVISAR faltan colores\n"); return 1; }
void Z_pon(int x, int y, int w, int h, int a, int g) { (void)a; (void)g; if (x < 0 || y < 0 || x + w > 480 || y + h > 272) printf("zona fuera %d %d %d %d\n", x, y, w, h); }
static struct { int x, y, w, h; char s[40]; } tx_[200];
static int nt; static const char *donde = "";
static int mudo;
void Rev_no(const char *q, const char *s) { if (mudo) return; printf("REVISAR %s: %s: %s\n", donde, q, s); }
void Rev_txt(int x, int y, int w, int h, const char *s)
{
    if (!*s) return;
    if (x < 0 || y < 0 || x + w > LW || y + h > LH) Rev_no("fuera de la pantalla", s);
    for (int i = 0; i < nt; i++) if (x < tx_[i].x + tx_[i].w - 1 && tx_[i].x < x + w - 1 && y + 1 < tx_[i].y + tx_[i].h - 2 && tx_[i].y + 1 < y + h - 2) { if (!mudo) printf("%s <> ", tx_[i].s); Rev_no("se pisa", s); }
    if (nt < 200) { tx_[nt].x = x; tx_[nt].y = y; tx_[nt].w = w; tx_[nt].h = h; snprintf(tx_[nt++].s, 40, "%s", s); }
}
void Rev_caja(int x, int y, int w, int h)                /* lo que tapa una caja deja de contar */
{
    if (w < 6 || h < 1) return;
    for (int i = 0; i < nt; i++) if (w > 16 && h > 9) {   /* a medias: tapado */
        const int m = tx_[i].y + tx_[i].h / 2, a = tx_[i].x, b = a + tx_[i].w;
        if (m >= y && m < y + h && a < x + w - 3 && b > x + 3 && (a + 2 < x || b - 2 > x + w)) Rev_no("tapado a medias", tx_[i].s);
    }
    for (int i = 0; i < nt; i++) {
        const int m = tx_[i].y + tx_[i].h / 2;
        if (tx_[i].x + 2 >= x && tx_[i].x + tx_[i].w - 2 <= x + w && m >= y && m < y + h) tx_[i--] = tx_[--nt];
    }
}
static double rho(double f, double f0) { const double x = 14 * (f / f0 - f0 / f) * 60, R = 62; return sqrt(((R - 50) * (R - 50) + x * x) / ((R + 50) * (R + 50) + x * x)); }
static void haz(Medida *m, double f0, int n, uint32_t lo, uint32_t hi) { m->si = 1; m->n = (uint8_t)n; m->w = 10; m->banda = 3; for (int i = 0; i < n; i++) { m->p[i].hz = lo + (hi - lo) / (uint32_t)(n - 1) * (uint32_t)i; m->p[i].st = P_BIEN; m->p[i].rho = (uint16_t)(4096 * rho(m->p[i].hz / 1e6, f0)); } }
int main(int c, char **v)
{
    static uint8_t px[LW * LH]; static char don[80];
    if (c < 5) return 2;
    vista = (uint32_t)atoi(v[1]); const int k = atoi(v[2]); idioma = (uint32_t)atoi(v[3]); snprintf(don, 80, "vista %s caso %s l%s", v[1], v[2], v[3]); donde = don;
    volver = V_BANDA; plan_que = (uint32_t)(k == 2 ? V_TODAS : k == 3 ? V_AJUSTE : V_BANDA); obj_hz = 7100000; strcpy(mi_call, k ? "EA2OY" : "");
    mv.po = mv.sw = mv.vd = -1;
    if (k) {
        haz(&med, 7.055, 21, 7000000, 7200000); marca[0] = 7040000; marca[1] = 7150000; M_aire = 4700; M_w = 10; M_vd = 180; M_temp = 40; M_dir = 209; M_fin = FIN_BIEN; med.p[13].st = P_OCUPADA;
        for (uint32_t i = 0; i < 40; i++) his[his_n++] = (uint16_t)(1900 - 40 * i + i * i % 90);
        for (uint32_t i = 0; i < N_BAN; i++) { tod[i].st = i == 11 ? P_NADA : i == 2 ? P_OCUPADA : P_BIEN; tod[i].hz = BAN[i].lo / 2 + BAN[i].hi / 2; tod[i].rho = (uint16_t)(200 + i * i * 33 % 3900); }
        for (uint32_t i = 0; i < 6; i++) hue[i] = (Hueco){ 1, (uint8_t)(i * 2), 26, 12, 14, 32, (uint16_t)(110 + 90 * i), BAN[i * 2].lo, BAN[i * 2].hi, BAN[i * 2].lo };
        mv = (Medidor){ 1, 209, 157, 819, 40, 55, 64, 48, 180, 47, 212, 4, 120 };
    }
    if (k == 2) { M_fase = F_EMITE; M_i = 9; M_n = 21; M_p[9].hz = 7090000; for (int i = 10; i < 21; i++) med.p[i].st = P_NADA; eligiendo = 0; seguro = 1; }
    if (k == 3) { haz(&otra, 7.12, 15, 6980000, 7200000); med.p[13] = med.p[12]; med.p[13].hz += 10000; cfg.antena = 1; eligiendo = 1; seguro = 5; cfg.banda = 12; }
    if (k == 4) { cfg.w = 3; cfg.corte = 3; cfg.escucha = cfg.acop = 0; cfg.probada = 1; acoplador = 1; M_fin = FIN_SINPOT; haz(&med, 6.9, 31, 7000000, 7200000); marca[0] = 7196000; marca[1] = 7199000; seguro = 2; M_mal = vista == V_OPC; }
    if (vista == V_PLAN) { M_n = plan_que == V_TODAS ? 30 : plan_que == V_AJUSTE ? 40 : 21; for (uint32_t i = 0; i < M_n; i++) M_p[i].hz = k == 4 ? 27000000 + i * 1000 : 7000000 + i * 10000; cfg.probada = k == 1; acoplador = k > 1; M_fase = 0; }
    if (c > 5) M_fin = (uint32_t)atoi(v[5]);
    lz = px; ly0 = 0; ly1 = LH;
    Foto(); Pinta();
    printf("%s ppm colores %u\n", don, np);
    FILE *g = fopen(v[4], "wb"); fprintf(g, "P6 480 272 255\n"); for (int i = 0; i < LW * LH; i++) { const uint32_t q = pal[px[i]]; fputc((int)(q >> 16 & 255), g); fputc((int)(q >> 8 & 255), g); fputc((int)(q & 255), g); } fclose(g);
    return 0;
}
