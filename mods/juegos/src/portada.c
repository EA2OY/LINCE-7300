/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la portada de BLOQUES. Las letras son de bloques y se mecen; a los lados caen piezas, y abajo
 * hay una catedral. La idea y la catedral vienen del juego de EA2OY para el navegador. */
#include "juego.h"
#include <string.h>
#define LB 8                                             /* lado de un bloque del titulo */
#define PB 12                                            /* de una pieza que cae */
#define LY 34
static const uint32_t C[7] = { CIAN, AMAR, MORADO, VERDE, ROJO, AZUL, NARAN };
static const uint8_t L[9][7] = {                         /* B L O Q U E S C K, de 5 x 7 */
    { 30, 17, 17, 30, 17, 17, 30 }, { 16, 16, 16, 16, 16, 16, 31 }, { 14, 17, 17, 17, 17, 17, 14 }, { 14, 17, 17, 17, 21, 18, 13 }, { 17, 17, 17, 17, 17, 17, 14 },
    { 31, 16, 16, 30, 16, 16, 31 }, { 15, 16, 16, 14, 1, 1, 30 }, { 14, 17, 16, 16, 16, 17, 14 }, { 17, 18, 20, 24, 20, 18, 17 } };
static const uint8_t NOMBRE[2][7] = { { 0, 1, 2, 3, 4, 5, 6 }, { 0, 1, 2, 7, 8, 6, 99 } };
static const int8_t ONDA[16] = { 0, 1, 2, 3, 3, 3, 2, 1, 0, -1, -2, -3, -3, -3, -2, -1 };
static const uint16_t F[7] = { 0x2222, 0x6600, 0x4640, 0x4620, 0x2640, 0x6440, 0x4460 };
static uint32_t fase;
static int8_t alto[7];
static struct { int y, f, c; } cae[4];                   /* dos a cada lado */

static uint32_t claro(uint32_t c) { return 0xFF000000u | (((c & 0xFEFEFEu) >> 1) + 0x7F7F7Fu); }
static uint32_t oscuro(uint32_t c) { return 0xFF000000u | ((c & 0xFEFEFEu) >> 1); }
static void bloque(int x, int y, int b, uint32_t c)      /* con brillo arriba y sombra abajo; la ultima fila y columna, negras */
{
    J_rect(x, y, b - 1, b - 1, c);
    J_rect(x, y, b - 1, b > 9 ? 2 : 1, claro(c));
    J_rect(x, y + b - 3, b - 1, 2, oscuro(c));
    J_rect(x, y + b - 1, b, 1, NEGRO);
}
static void letra(int i, int y, int antes)               /* al moverse, solo se borra lo que deja al aire: asi no parpadea */
{
    const uint8_t *const g = L[NOMBRE[idioma & 1u][i]];
    const int n = idioma ? 6 : 7, x = 240 - (n * 6 * LB - LB) / 2 + i * 6 * LB, d = y - antes;
    for (int f = 0; f < 7; f++)
        for (int k = 0; k < 5; k++)
            if (g[f] >> (4 - k) & 1) {
                if (d > 0) J_rect(x + k * LB, antes + f * LB, LB, d, NEGRO);
                if (d < 0) J_rect(x + k * LB, antes + f * LB + LB + d, LB, -d, NEGRO);
            }
    for (int f = 0; f < 7; f++)
        for (int k = 0; k < 5; k++)
            if (g[f] >> (4 - k) & 1) bloque(x + k * LB, y + f * LB, LB, C[i]);
}
static void pieza(int i, int y, int antes)
{
    const int x = i & 1 ? 424 : 8;
    for (int p = 0; p < 2; p++)
        for (int q = 0; q < 16; q++)
            if (F[cae[i].f] >> (15 - q) & 1) {
                if (p) bloque(x + q % 4 * PB, y + q / 4 * PB, PB, oscuro(C[cae[i].c]));
                else J_rect(x + q % 4 * PB, antes + q / 4 * PB, PB, y - antes, NEGRO);
            }
}
static void nueva(int i, int y) { cae[i].y = y; cae[i].f = (int)J_rnd(7); cae[i].c = cae[i].f; }

static void cupula(int x, int y, int w, uint32_t c)
{
    static const uint8_t R[7][2] = { { 25, 1 }, { 50, 1 }, { 75, 2 }, { 100, 2 }, { 100, 2 }, { 80, 1 }, { 55, 1 } };
    J_rect(x - 1, y - 9, 2, 9, AMAR);
    J_rect(x - 3, y - 7, 6, 2, AMAR);
    for (int i = 0; i < 7; i++) {
        const int r = w * R[i][0] / 200;
        J_rect(x - r, y, 2 * r, R[i][1] * 2, c);
        J_rect(x - r + 2, y, r / 2, R[i][1] * 2, claro(c));
        y += R[i][1] * 2;
    }
}
static void torre(int x, int y, int w, uint32_t c, uint32_t cup)
{
    J_rect(x - w / 2, y, w, 272 - y, c);
    J_rect(x + w / 2 - 2, y, 2, 272 - y, oscuro(c));
    for (int v = y + 5; v < 266; v += 9) J_rect(x - 2, v, 4, 5, 0xFF000000u);
    cupula(x, y - 20, w + 5, cup);
}
static void modo(void)
{
    J_boton(100, 164, 190, 32, J_normal ? T("MODO: NORMAL", "MODE: NORMAL") : T("MODO: CONTINUO", "MODE: CONTINUOUS"), 0);
}
void port_dibuja(int todo)
{
    if (todo) {
        fase = 0;
        J_limpia(NEGRO);
        J_rect(130, 252, 220, 20, 0xFF283070u);
        for (int x = 134; x < 346; x += 9) J_rect(x, 256, 5, 5, 0xFF141838u);
        torre(166, 246, 12, 0xFF903030u, AMAR);
        torre(314, 246, 12, 0xFF903030u, AMAR);
        torre(203, 240, 13, 0xFF283070u, VERDE);
        torre(277, 240, 13, 0xFF283070u, VERDE);
        torre(240, 231, 15, 0xFFA83434u, AMAR);
        for (int i = 0; i < (idioma ? 6 : 7); i++) { alto[i] = ONDA[i * 2 & 15]; letra(i, LY + alto[i], LY + alto[i]); }
        for (int i = 0; i < 4; i++) { nueva(i, i < 2 ? 40 + 50 * i : -90 + 40 * i); }
        if (J_record()) {
            char b[24];
            strcpy(b, T("RECORD ", "RECORD "));
            J_cifras(b + 7, J_record());
            J_centro(90, 300, 98, b, 2, AMAR);
        }
        J_boton(150, 118, 180, 40, T("JUGAR", "PLAY"), 1);
        modo();
        J_boton(296, 164, 84, 32, T("AYUDA", "HELP"), 0);
    }
    fase++;
    if (!(fase & 1u))                                    /* las letras, cada 100 ms */
        for (int i = 0; i < (idioma ? 6 : 7); i++) {
            const int a = ONDA[(fase / 2u + (uint32_t)i * 2u) & 15u];
            if (a != alto[i]) { letra(i, LY + a, LY + alto[i]); alto[i] = (int8_t)a; }
        }
    for (int i = 0; i < 4; i++) {
        const int antes = cae[i].y;
        cae[i].y += 2;
        pieza(i, cae[i].y, antes);
        if (cae[i].y > 272) nueva(i, -30 - (int)J_rnd(40));
    }
}
int port_toque(int x, int y)
{
    if (x >= 0 && !(y >= 160 && y < 200 && x >= 96 && x < 384))
        return 0;
    if (x >= 293) { J_ayuda(2); return 1; }
    J_normal ^= 1u;
    J_guarda();
    modo();
    beep(660, 40);
    return 1;
}
