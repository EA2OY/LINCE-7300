/* SPDX-License-Identifier: GPL-3.0-only
 * Ajedrez: cuenta las jugadas legales desde posiciones conocidas (perft) y que el programa vea mates sencillos. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define PRUEBA_AJEDREZ
#include "../mods/juegos/src/ajedrez.c"
volatile uint32_t idioma, J_piensa; uint32_t J_ms, J_menos; int J_dedo, J_x, J_y; int32_t J_puntos;
uint32_t J_rnd(uint32_t n) { return n ? (uint32_t)rand() % n : 0; }
int J_corta(void) { static int k; if (!(++k & 63)) J_ms++; return 0; }
void J_pide(void) {} int J_lista(void) { return 0; } void J_otra(void) {} void J_rect(int x, int y, int w, int h, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
void J_dibujo(int x, int y, const uint16_t *f, int n, int k, uint32_t c) { (void)x; (void)y; (void)f; (void)n; (void)k; (void)c; }
void J_centro(int x, int w, int y, const char *s, int k, uint32_t c) { (void)x; (void)w; (void)y; (void)s; (void)k; (void)c; }
void J_boton(int x, int y, int w, int h, const char *t, int p) { (void)x; (void)y; (void)w; (void)h; (void)t; (void)p; }
void J_limpia(uint32_t c) { (void)c; } void J_pon(int32_t n) { (void)n; } void J_fin(int g, const char *t) { (void)g; (void)t; } void beep(uint32_t a, uint32_t b) { (void)a; (void)b; }
int main(void)
{
    static const struct { const char *f; int d; uint32_t n; } T_[] = {
        { "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4, 197281 },
        { "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862 },
        { "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624 } };
    int mal = 0;
    for (int i = 0; i < 3; i++) { aj_pon(T_[i].f); const uint32_t n = aj_cuenta(T_[i].d, 0); printf("%s: %u, se esperaban %u\n", n == T_[i].n ? "PASS" : "FAIL", n, T_[i].n); mal += n != T_[i].n; }
    static const struct { const char *f; int de, a; } M[] = { { "6k1/5ppp/8/8/8/8/8/R3K3 w Q - 0 1", 0x00, 0x70 }, { "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 0 1", 0x47, 0x65 } };
    for (int i = 0; i < 2; i++) for (int v = 1; v < 3; v++) { aj_pon(M[i].f); const uint32_t m = aj_piensa(v); const int ok = (int)(m & 255) == M[i].de && (int)(m >> 8 & 255) == M[i].a; printf("%s: mate en una, nivel %d\n", ok ? "PASS" : "FAIL", v); mal += !ok; }
    aj_pon("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"); nodos = 0; aj_piensa(1); printf("nivel medio: %u posiciones, profundidad %u\n", nodos, aj_prof);
    return mal != 0;
}
