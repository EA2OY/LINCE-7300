/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: juegos de accion (2): asteroides, alunizaje, patos, rana, laberinto 3D y comecocos */
#include "juego.h"
#include <string.h>
static int absi(int v) { return v < 0 ? -v : v; }
static int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static uint32_t nivel, acum;
static int vidas;
static void vidas_(int y, uint32_t fondo)
{
    J_rect(4, y, 70, 6, fondo);
    for (int i = 0; i < vidas; i++)
        J_rect(4 + 14 * i, y, 10, 5, NARAN);
}

/* seno de 256 pasos la vuelta, -256..256 */
static const int16_t SENO[65] = { 0, 6, 13, 19, 25, 31, 38, 44, 50, 56, 62, 68, 74, 80, 86, 92, 98, 104, 109, 115, 121, 126, 132, 137, 142, 147, 152, 157, 162, 167, 172, 177, 181,
    185, 190, 194, 198, 202, 206, 209, 213, 216, 220, 223, 226, 229, 231, 234, 237, 239, 241, 243, 245, 247, 248, 250, 251, 252, 253, 254, 255, 255, 256, 256, 256 };
int J_sen(int a) { a &= 255; return a < 64 ? SENO[a] : a < 128 ? SENO[128 - a] : a < 192 ? -SENO[a - 128] : -SENO[256 - a]; }
int J_cos(int a) { return J_sen(a + 64); }
int J_ang(int x, int y)                                  /* 0..255 */
{
    int mejor = 0, v = -(1 << 30);
    for (int a = 0; a < 256; a += 2) {
        const int e = x * J_cos(a) + y * J_sen(a);
        if (e > v) { v = e; mejor = a; }
    }
    return mejor;
}

/* ---- ASTEROIDES: la nave en el centro ---- */
static struct { int x, y, vx, vy, r; } roca[12];
static struct { int x, y, vx, vy; uint32_t t; } bala[12];      /* de dos: seis cada una */
static int rumbo_[2], rumbo_v[2];
static uint32_t tiro_ms, roca_ms, escudo_ms[2];
#define NX(j) (J_dos ? 150 + 180 * (j) : 240)
static void nave(int j, int a, uint32_t c)
{
    const int x = NX(j), y = 148;
    ic_gfx_tri(x + J_cos(a) * 14 / 256, y + J_sen(a) * 14 / 256, x + J_cos(a + 96) * 11 / 256, y + J_sen(a + 96) * 11 / 256,
               x + J_cos(a - 96) * 11 / 256, y + J_sen(a - 96) * 11 / 256, c);
}
static void piedra(int i, uint32_t c)
{
    const int x = roca[i].x / 256, y = roca[i].y / 256, r = roca[i].r;
    J_rect(x - r, y - r / 2, 2 * r, r, c);
    J_rect(x - r / 2, y - r, r, 2 * r, c);
    J_rect(x - r * 3 / 4, y - r * 3 / 4, r * 3 / 2, r * 3 / 2, c);
}
static void lanza(int x, int y, int r)
{
    for (int i = 0; i < 12; i++)
        if (!roca[i].r) {
            const int a = J_ang(NX(J_dos ? (int)J_rnd(2) : 0) - x, 148 - y) + (int)J_rnd(50) - 25, v = 34 + (int)J_rnd(30) + 5 * (int)(nivel > 12u ? 12u : nivel);
            roca[i].x = x * 256; roca[i].y = y * 256; roca[i].r = r;
            roca[i].vx = J_cos(a) * v / 1000; roca[i].vy = J_sen(a) * v / 1000;
            if (!roca[i].vx && !roca[i].vy) roca[i].vx = 5;
            return;
        }
}
static void as_ini(void)
{
    J_limpia(NEGRO);
    memset(roca, 0, sizeof roca);
    memset(bala, 0, sizeof bala);
    vidas = J_dos ? 5 : 3; nivel = 0;
    tiro_ms = roca_ms = J_ms;
    vidas_(264, NEGRO);
    for (int j = 0; j <= (int)J_dos; j++) { rumbo_[j] = rumbo_v[j] = 192; escudo_ms[j] = J_ms + 1500u; nave(j, 192, J_dos ? J_col(j) : VERDE); }
}
static void as_toca(int x, int y, int ev) { (void)ev; if (absi(x - NX(J_jug)) + absi(y - 148) > 12) rumbo_[J_jug] = J_ang(x - NX(J_jug), y - 148); }
static void as_mando(int m) { int *const r = &rumbo_[J_jug]; *r = (m < M_ARR ? *r + (m == M_IZQ ? -16 : 16) : m == M_FUERTE ? *r + 128 : *r) & 255; }
static void as_dial(int d) { rumbo_[J_jug] = (rumbo_[J_jug] + 4 * d) & 255; }
static void as_paso(uint32_t dt)
{
    int cerca = 0;
    for (int j = 0; j <= (int)J_dos; j++) if (rumbo_[j] != rumbo_v[j]) { cerca = 1; nave(j, rumbo_v[j], NEGRO); rumbo_v[j] = rumbo_[j]; }
    if (J_ms - tiro_ms > 260u) {
        tiro_ms = J_ms;
        for (int j = 0; j <= (int)J_dos; j++) for (int i = 6 * j; i < 6 * j + 6; i++)
            if (!bala[i].t) {
                const int a = rumbo_[j];
                bala[i].x = (NX(j) + J_cos(a) * 16 / 256) * 256; bala[i].y = (148 + J_sen(a) * 16 / 256) * 256;
                bala[i].vx = J_cos(a) * 3 / 10; bala[i].vy = J_sen(a) * 3 / 10;
                bala[i].t = 1100;
                beep(1500, 15);
                break;
            }
    }
    if (J_ms - roca_ms > (nivel > 20u ? 700u : 1900u - 60u * nivel)) {
        roca_ms = J_ms;
        const int l = (int)J_rnd(4);
        lanza(l == 0 ? 4 : l == 1 ? 475 : (int)J_rnd(480), l == 2 ? 28 : l == 3 ? 268 : 24 + (int)J_rnd(248), 12 + (int)J_rnd(10));
    }
    for (int i = 0; i < 6 + 6 * (int)J_dos; i++)
        if (bala[i].t) {
            J_rect(bala[i].x / 256 - 1, bala[i].y / 256 - 1, 3, 3, NEGRO);
            bala[i].t = bala[i].t > dt ? bala[i].t - dt : 0u;
            bala[i].x += bala[i].vx * (int)dt;
            bala[i].y += bala[i].vy * (int)dt;
            const int x = bala[i].x / 256, y = bala[i].y / 256;
            if (x < 0 || x > 479 || y < Y0 || y > 271) bala[i].t = 0;
            for (int k = 0; k < 12 && bala[i].t; k++) {
                const int r = roca[k].r, dx = x - roca[k].x / 256, dy = y - roca[k].y / 256;
                if (!r || dx * dx + dy * dy > (r + 3) * (r + 3))
                    continue;
                piedra(k, NEGRO);
                roca[k].r = 0;
                bala[i].t = 0;
                J_jug = i / 6; J_suma(r > 13 ? 20 : 50); J_jug = 0;
                pum();
                if (r > 13) { lanza(x - 8, y, r / 2); lanza(x + 8, y, r / 2); }
                static uint32_t n; if (++n % 8u == 0) nivel++;
            }
            if (bala[i].t) J_rect(x - 1, y - 1, 3, 3, J_dos ? J_col(i / 6) : BLANCO);
        }
    for (int k = 0; k < 12; k++)
        if (roca[k].r) {
            piedra(k, NEGRO);
            roca[k].x += roca[k].vx * (int)dt;
            roca[k].y += roca[k].vy * (int)dt;
            const int x = roca[k].x / 256, y = roca[k].y / 256, r = roca[k].r;
            if (x < -30 || x > 510 || y < -10 || y > 300) { roca[k].r = 0; continue; }
            int toca = 0;
            for (int j = 0; j <= (int)J_dos && !toca; j++) {
            const int dx = x - NX(j), dy = y - 148;
            if (absi(dx) < 45 && absi(dy) < 45) cerca = 1;
            if (dx * dx + dy * dy < (r + 11) * (r + 11) && (int32_t)(J_ms - escudo_ms[j]) > 0) {
                toca = 1;
                roca[k].r = 0;
                vidas--;
                vidas_(264, NEGRO);
                pum();
                nave(j, rumbo_[j], ROJO);
                escudo_ms[j] = J_ms + 1500u;
                if (!vidas && J_dos) { J_gana(J_puntos == J_pts2 ? 2 : J_puntos < J_pts2); return; }
                if (!vidas) { J_fin(0, T("NAVE PERDIDA", "SHIP LOST")); return; }
            }
            }
            if (toca) continue;
            piedra(k, r > 13 ? GRIS : MARRON);
        }
    static uint32_t parp;
    if (cerca || J_ms - parp > 120u) { parp = J_ms; for (int j = 0; j <= (int)J_dos; j++) nave(j, rumbo_[j], (int32_t)(J_ms - escudo_ms[j]) > 0 ? J_dos ? J_col(j) : VERDE : J_dos ? BLANCO : CIAN); }
}
const Juego g_asteroides = { "ASTEROIDES", "ASTEROIDS", as_ini, as_paso, as_toca, as_dial, 0,
    "La nave apunta a donde tocas.\nDispara sola.\nNo dejes que las rocas te toquen.",
    "The ship aims where you touch.\nIt fires by itself.\nDo not let the rocks touch you.", as_mando, 0, 0,
    "`DIAL`, `TWIN PBT`, `MENU`, `FUNCTION`: girar.\n`QUICK`: media vuelta.", "`DIAL`, `TWIN PBT`, `MENU`, `FUNCTION`: turn.\n`QUICK`: turn around.", 0, 0,
    "Dos naves entre las rocas.\nLas vidas son de los dos.\nGana quien suma más.", "Two ships among the rocks.\nYou share the lives.\nThe highest score wins.", 0 };

/* ---- ALUNIZAJE ---- */
static int lx, ly, lvx, lvy, gas, suelo[25], base_, lvi_x, lvi_y;
static uint32_t mot;
static int lu_q[3];                                      /* ms de motor que quedan de cada golpe de tecla o mando: izquierda, derecha, abajo */
static const uint16_t MODULO[12] = { 0x07E0, 0x0FF0, 0x1998, 0x1998, 0x1FF8, 0x0FF0, 0x3FFC, 0x7FFE, 0x7C3E, 0x4812, 0x9009, 0xF00F };
static void terreno(void)
{
    J_limpia(NEGRO);
    for (int i = 0; i < 40; i++) J_rect((int)J_rnd(480), 30 + (int)J_rnd(150), 1, 1, GRIS);
    base_ = 2 + (int)J_rnd(19);
    for (int i = 0, h = 40; i < 25; i++) { h = lim(h + (int)J_rnd(41) - 20, 14, 84); suelo[i] = h; }
    suelo[base_ + 1] = suelo[base_ + 2] = suelo[base_];
    for (int x = 0; x < 480; x += 4) {
        const int i = x / 20, h = suelo[i] + (suelo[i + 1] - suelo[i]) * (x % 20) / 20;
        J_rect(x, 272 - h, 4, h, GRIS);
    }
    J_rect(base_ * 20, 272 - suelo[base_], 40, 4, VERDE);
}
static void lu_otra(void) { lx = (int)J_rnd(400) * 256 + 40 * 256; ly = 34 * 256; lvx = (int)J_rnd(1400) - 700; lvy = 0; memset(lu_q, 0, sizeof lu_q); gas = 1000 - 40 * (int)(nivel > 10u ? 10u : nivel); lvi_x = lx / 256; lvi_y = ly / 256; terreno(); mot = 9; }
static void lu_ini(void) { nivel = 0; lu_otra(); }
static void lu_mando(int m)
{
    const int i = m < M_ARR ? m : 2;
    if (m == M_ABA) { lu_q[2] = 0; return; }
    lu_q[i] = lim(lu_q[i] + (m == M_FUERTE ? 500 : 180), 0, 900);
}
static void lu_dial(int d) { const int i = d > 0; lu_q[!i] = 0; lu_q[i] = lim(lu_q[i] + 30 * absi(d), 0, 500); }
static void lu_paso(uint32_t dt)
{
    uint32_t m = 0;                                      /* 1 izquierda, 2 derecha, 4 abajo */
    if (J_dedo && gas > 0) m = J_x < 140 ? 1u : J_x > 340 ? 2u : 4u;
    for (int i = 0; i < 3; i++) if (lu_q[i] > 0) { lu_q[i] -= (int)dt; if (gas > 0) m |= 1u << i; }
    lvy += (int)dt * 2;                                  /* 1/256 de punto por segundo y milisegundo */
    if (m & 1u) lvx -= (int)dt * 4;
    if (m & 2u) lvx += (int)dt * 4;
    if (m & 4u) lvy -= (int)dt * (6 + (int)(nivel > 6u ? 0 : 6 - nivel) / 6);
    if (m) { gas -= (int)dt / 6 + 1; if (gas < 0) gas = 0; static uint32_t b; if (J_ms - b > 90u) { b = J_ms; Son_Nota1(700, 100, SON_RUIDO); } }
    lx += lvx * (int)dt / 256; ly += lvy * (int)dt / 256;
    lx = lim(lx, 0, 463 * 256);
    if (ly < Y0 * 256) { ly = Y0 * 256; lvy = 0; }
    const int x = lx / 256, y = ly / 256;
    if (x != lvi_x || y != lvi_y || m != mot) {
        J_rect(lvi_x - 6, lvi_y, 28, 20, NEGRO);
        J_dibujo(x, y, MODULO, 12, 1, BLANCO);
        if (m & 4u) J_rect(x + 6, y + 12, 4, 7, NARAN);
        if (m & 1u) J_rect(x + 16, y + 4, 5, 3, NARAN);
        if (m & 2u) J_rect(x - 5, y + 4, 5, 3, NARAN);
        lvi_x = x; lvi_y = y; mot = m;
    }
    static uint32_t t;
    if (J_ms - t > 150u) {
        t = J_ms;
        J_rect(0, Y0, 480, 8, NEGRO);
        J_rect(4, Y0 + 2, gas / 5, 5, gas > 250 ? VERDE : ROJO);
        J_txt(230, Y0, T("BAJA", "DOWN"), 1, GRIS); J_num(262, Y0, lvy * 1000 / 65536, 1, lvy < 2600 ? VERDE : ROJO);
        J_txt(320, Y0, T("LADO", "SIDE"), 1, GRIS); J_num(352, Y0, lvx * 1000 / 65536, 1, absi(lvx) < 1300 ? VERDE : ROJO);
    }
    int toca = 0;
    for (int k = 0; k <= 16; k += 4) {
        const int q = lim(x + k, 0, 479), i = q / 20, h = suelo[i] + (suelo[i + 1] - suelo[i]) * (q % 20) / 20;
        if (y + 12 >= 272 - h) toca = 1;
    }
    if (!toca)
        return;
    if (x >= base_ * 20 - 2 && x + 16 <= base_ * 20 + 42 && lvy < 2600 && absi(lvx) < 1300) {
        J_suma(100 + gas / 4 + 20 * (int)nivel);
        nivel++;
        bien();
        lu_otra();
        return;
    }
    J_disco(lim(x + 8, 20, 460), lim(y + 6, Y0 + 18, 253), 17, NARAN);
    pum();
    J_fin(0, x >= base_ * 20 - 2 && x + 16 <= base_ * 20 + 42 ? T("MUY RAPIDO", "TOO FAST") : T("FUERA DE LA BASE", "MISSED THE PAD"));
}
const Juego g_luna = { "ALUNIZAJE", "MOON LANDER", lu_ini, lu_paso, 0, lu_dial, 0,
    "Mantén el dedo en el centro para frenar.\nMantén el dedo a un lado para ir a ese lado.\nPósate en lo verde con las dos cifras en verde.",
    "Hold your finger in the center to brake.\nHold it at one side to go sideways.\nLand on the green pad with both numbers green.", lu_mando, 0, 0,
    "`M.SCOPE`, flecha arriba o `MULTI`: frenar.\n`DIAL`, `TWIN PBT`: a los lados.", "`M.SCOPE`, up arrow or `MULTI`: brake.\n`DIAL`, `TWIN PBT`: sideways." };

/* ---- PATOS ---- */
static struct { int x, y, vx, vy, st; } pat[2];          /* st: 0 no hay, 1 vuela, 2 cae, 3 se escapa */
static int tiros[2], vx_[2], vy_[2], fallos;
static uint32_t pata, pausa;
static const uint16_t PATO[2][12] = { { 0x0000, 0x0070, 0x00F8, 0x30DF, 0x7CF8, 0x7EF0, 0x3FF0, 0x1FF8, 0x3FF8, 0x7FF0, 0x0FC0, 0x0000 },
                                      { 0x0000, 0x0070, 0x00F8, 0x00DF, 0x00F8, 0x3FF0, 0x7FF0, 0x3FF8, 0x3FF8, 0x3CF0, 0x7800, 0x7000 } };
static const uint16_t PERRO[3][5][16] = {                /* pelo, orejas, hocico, negro y lengua; dibujo propio */
    { { 0x0FF0, 0x1FF8, 0x1FF8, 0x1BD8, 0x15A8, 0x1FF8, 0x1818, 0x1008, 0x1008, 0x1008, 0x1008, 0x0810, 0x0FF0, 0x1C38, 0x3C3C, 0x3C3C }, { 0x0000, 0x0000, 0x6006, 0xE007, 0xE007, 0xE007, 0xE007, 0x6006, 0x6006, 0x2004, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 }, { 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0660, 0x0E70, 0x0810, 0x0810, 0x0C30, 0x0660, 0x0000, 0x03C0, 0x03C0, 0x03C0 }, { 0x0000, 0x0000, 0x0000, 0x0420, 0x0A50, 0x0000, 0x0180, 0x0180, 0x07E0, 0x0420, 0x0240, 0x0180, 0x0000, 0x0000, 0x0000, 0x0000 }, { 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x03C0, 0x0180, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 } },
    { { 0x0000, 0x0FF0, 0x1FF8, 0x1FF8, 0x1BD8, 0x15A8, 0x1818, 0x1008, 0x1008, 0x1008, 0x1008, 0x0810, 0x0FF0, 0x1C38, 0x3C3C, 0x3C3C }, { 0x0000, 0x0000, 0x0000, 0x6006, 0xE007, 0xE007, 0xE007, 0xE007, 0x6006, 0x6006, 0x2004, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 }, { 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0660, 0x0E70, 0x0FF0, 0x0810, 0x0C30, 0x07E0, 0x0000, 0x03C0, 0x03C0, 0x03C0 }, { 0x0000, 0x0000, 0x0000, 0x0000, 0x0420, 0x0A50, 0x0180, 0x0180, 0x0000, 0x07E0, 0x0240, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 }, { 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0180, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 } },
    { { 0x0FF0, 0x1FF8, 0x1FF8, 0x13C8, 0x13C8, 0x1FF8, 0x1818, 0x1008, 0x1008, 0x1008, 0x1008, 0x0810, 0x6FF6, 0x7C3E, 0x3C3C, 0x1C38 }, { 0x0000, 0x0000, 0x6006, 0xE007, 0xE007, 0xE007, 0xE007, 0x6006, 0x6006, 0x2004, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 }, { 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0660, 0x0E70, 0x0FF0, 0x0BD0, 0x0C30, 0x07E0, 0x0000, 0x03C0, 0x03C0, 0x03C0 }, { 0x0000, 0x0000, 0x0000, 0x0C30, 0x0C30, 0x0000, 0x0180, 0x0180, 0x0000, 0x0420, 0x03C0, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 }, { 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000 } } };
static int mx_[2], my_[2], mira_on, acierto;                   /* la mira de los mandos; acierto: patos dados en esta tanda */
static uint32_t pe_ms, pe_v;                             /* el perro: desde cuando, y como esta dibujado */
static int pe_y, pe_q;                                   /* fila de arriba; 0 no hay, 1 se rie, 2 contento, 3 los dos patos */
static void campo(int x, int y, int w, int h)
{
    if (y < 220) J_rect(x, y, w, h < 220 - y ? h : 220 - y, CIELO);
    if (y + h > 220) J_rect(x, y > 220 ? y : 220, w, y + h - (y > 220 ? y : 220), HIERBA);
}
static void espejo(int x, int y, const uint16_t *f, int dcha, uint32_t c)
{
    uint16_t g[12];
    for (int j = 0; j < 12; j++) {
        g[j] = f[j];
        if (!dcha) { uint16_t r = 0; for (int i = 0; i < 16; i++) if (f[j] >> i & 1) r |= (uint16_t)(0x8000u >> i); g[j] = r; }
    }
    J_dibujo(x, y, g, 12, 3, c);
}
static void balas(void)
{
    J_rect(4, 252, 200, 16, HIERBA);
    for (int i = 0; i < tiros[0]; i++) J_rect(6 + 12 * i, 252, 6, 14, J_dos ? J_col(0) : AMAR);
    if (J_dos) { J_rect(420, 252, 56, 16, HIERBA); for (int i = 0; i < tiros[1]; i++) J_rect(468 - 12 * i, 252, 6, 14, J_col(1)); }
    J_txt(110, 254, T("ESCAPAN", "MISSED"), 1, BLANCO);
    J_num(160, 254, fallos, 1, BLANCO);
    J_txt(172, 254, "/ 10", 1, BLANCO);
}
static void mira(int on)
{
    static const int8_t R[4][4] = { { -14, -1, 10, 3 }, { 5, -1, 10, 3 }, { -1, -14, 3, 10 }, { -1, 5, 3, 10 } };
    for (int j = 0; j <= (int)J_dos; j++) for (int i = 0; i < 4; i++) {
        const int x = mx_[j] + R[i][0], y = my_[j] + R[i][1];
        if (on) J_rect(x, y, R[i][2], R[i][3], J_dos ? j ? ROJO : AZUL : ROJO); else campo(x < 0 ? 0 : x, y < Y0 ? Y0 : y, R[i][2], R[i][3]);
    }
}
/* asoma por la hierba, se rie de quien falla (o ensena lo cazado) y se esconde */
static void perro(void)
{
    static const uint32_t C[5] = { 0xFFB87838u, 0xFF703C18u, 0xFFF0D8B0u, NEGRO, ROSA };
    const int t = (int)(J_ms - pe_ms), y = t < 350 ? 220 - 64 * t / 350 : t < 1650 ? 156 : 156 + 64 * (t - 1650) / 250, f = pe_q > 1 ? 2 : t / 110 & 1;
    const uint32_t v = (uint32_t)(y << 2 | f);
    if (t > 1900) {
        campo(154, 156, 172, 64);
        pe_q = 0;
        return;
    }
    if (v == pe_v) return;
    pe_v = v;
    if (y > pe_y) campo(154, pe_y, 172, y - pe_y);
    pe_y = y;
    const int filas = lim((220 - y + 3) / 4, 0, 16);
    campo(pe_q > 1 ? 154 : 208, y, pe_q > 1 ? 172 : 64, 220 - y);
    for (int k = 0; k < 5; k++) J_dibujo(208, y, PERRO[f][k], filas, 4, C[k]);
    if (pe_q > 1) for (int i = 0; i < pe_q - 1; i++) {
        uint16_t g[12];                                  /* un pato en cada mano */
        for (int j = 0; j < 12; j++) { g[j] = 0; for (int b = 0; b < 16; b++) if (PATO[0][j] >> b & 1) g[j] |= (uint16_t)(i ? 1u << b : 0x8000u >> b); }
        J_dibujo(i ? 276 : 156, y + 18, g, lim((202 - y + 2) / 3, 0, 12), 3, i ? MARRON : 0xFF204828u);
    }
    J_rect(154, 220, 172, 4, HIERBA);
}
static void sale_perro(int q)
{
    static const Son_Nota JA[] = { { 0, 350 }, { 620, 70 }, { 520, 60 }, { 0, 40 }, { 590, 70 }, { 495, 60 }, { 0, 40 }, { 560, 70 }, { 470, 60 }, { 0, 40 }, { 530, 70 }, { 445, 60 }, { 0, 40 }, { 500, 70 }, { 420, 60 }, { 0, 40 }, { 470, 80 }, { 390, 160 }, { 0, 0 } },
        TOMA[] = { { 0, 200 }, { 523, 90 }, { 659, 90 }, { 784, 90 }, { 1047, 220 }, { 0, 0 } };
    pe_q = q; pe_ms = J_ms; pe_v = ~0u; pe_y = 220;
    Son_Notas(q == 1 ? JA : TOMA, SON_SQ);
}
static void suelta_(void)
{
    acierto = 0;
    const int n = J_dos || nivel > 4u ? 2 : 1;
    for (int i = 0; i < 2; i++) {
        pat[i].st = i < n;
        pat[i].x = vx_[i] = 60 + (int)J_rnd(340);
        pat[i].y = vy_[i] = 184;
        pat[i].x *= 256; pat[i].y *= 256;
        const int v = 26 + 4 * (int)(nivel > 12u ? 12u : nivel);
        pat[i].vx = J_rnd(2) ? v : -v;
        pat[i].vy = -v * 2 / 3;
    }
    tiros[0] = n + 2 - (int)J_dos; tiros[1] = J_dos ? 3 : 0;
    pata = J_ms;
    balas();
    beep(300, 60);
}
static void pa_ini(void) { J_limpia(CIELO); campo(0, 200, 480, 72); nivel = 0; fallos = 0; pe_q = 0; mira_on = (int)J_dos; mx_[0] = J_dos ? 140 : 240; mx_[1] = 340; my_[0] = my_[1] = 120; suelta_(); pausa = 0; }
static void pa_dispara(int x, int y)
{
    if (pausa || !tiros[J_jug])
        return;
    tiros[J_jug]--;
    balas();
    Son_Nota1(2500, 90, SON_RUIDO);
    for (int i = 0; i < 2; i++) {
        const int dx = x - pat[i].x / 256 - 24, dy = y - pat[i].y / 256 - 18;
        if (pat[i].st == 1 && absi(dx) < 30 && absi(dy) < 26) {
            pat[i].st = 2;
            acierto++;
            J_suma(100 + 20 * (int)nivel);
            pum();
            break;
        }
    }
}
static void pa_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA) return;
    if (J_dos) { mira(0); mx_[J_jug] = lim(x, 15, 464); my_[J_jug] = lim(y, 39, 200); }
    else if (mira_on) { mira(0); mira_on = 0; }
    pa_dispara(x, y);
}
static void pa_apunta(int dx, int dy)
{
    if (mira_on) mira(0);
    mira_on = 1;
    mx_[J_jug] = lim(mx_[J_jug] + dx, 15, 464); my_[J_jug] = lim(my_[J_jug] + dy, 39, 200);
    if (!pe_q) mira(1);
}
static void pa_dial(int d) { pa_apunta(7 * d, 0); }
static void pa_mando(int m)
{
    if (m >= M_OK) { if (mira_on) pa_dispara(mx_[J_jug], my_[J_jug]); else pa_apunta(0, 0); return; }
    pa_apunta(m == M_IZQ ? -18 : m == M_DCHA ? 18 : 0, m == M_ARR ? -14 : m == M_ABA ? 14 : 0);
}
static void pa_paso(uint32_t dt)
{
    if (pausa) {
        if (pe_q) perro();
        if ((int32_t)(J_ms - pausa) < 0) return;
        pausa = 0;
        nivel++;
        suelta_();
        return;
    }
    acum += dt;
    if (acum < 25u) return;
    const int k = (int)acum;
    acum = 0;
    int quedan = 0;
    for (int i = 0; i < 2; i++) {
        if (!pat[i].st) continue;
        if (pat[i].st == 1 && (J_ms - pata > 6500u || !(tiros[0] + tiros[1]))) pat[i].st = 3;
        if (pat[i].st == 1 && !J_rnd(45)) pat[i].vx = -pat[i].vx;
        if (pat[i].st == 1 && !J_rnd(45)) pat[i].vy = -pat[i].vy;
        pat[i].x += (pat[i].st == 2 ? 0 : pat[i].vx) * k;
        pat[i].y += (pat[i].st == 2 ? 55 : pat[i].st == 3 ? -60 : pat[i].vy) * k;
        int x = pat[i].x / 256, y = pat[i].y / 256;
        if (pat[i].st == 1) {
            if (x < 0) { pat[i].x = 0; pat[i].vx = absi(pat[i].vx); }
            if (x > 432) { pat[i].x = 432 * 256; pat[i].vx = -absi(pat[i].vx); }
            if (y < 28) { pat[i].y = 28 * 256; pat[i].vy = absi(pat[i].vy); }
            if (y > 170) { pat[i].y = 170 * 256; pat[i].vy = -absi(pat[i].vy); }
        }
        x = pat[i].x / 256; y = pat[i].y / 256;
        campo(vx_[i], vy_[i] < Y0 ? Y0 : vy_[i], 48, 37);
        if (y < -10 || y > 205) {
            if (pat[i].st == 3) fallos++; else beep(200, 80);
            pat[i].st = 0;
            balas();
            continue;
        }
        vx_[i] = x; vy_[i] = y;
        espejo(x, y, PATO[pat[i].st == 2 ? 1 : J_ms / 130u & 1u], pat[i].vx > 0, pat[i].st == 2 ? ROJO : i ? MARRON : 0xFF204828u);
        quedan++;
    }
    if (mira_on) mira(1);
    if (!quedan && !acierto && fallos < 10) sale_perro(1);
    else if (!quedan && acierto) sale_perro(1 + acierto);
    if (!quedan && mira_on) mira(0);
    if (fallos >= 10 && J_dos) { J_gana(J_puntos == J_pts2 ? 2 : J_puntos < J_pts2); return; }
    if (fallos >= 10) { J_fin(0, T("SE ESCAPARON 10", "10 GOT AWAY")); return; }
    if (!quedan) pausa = J_ms + 2000u;
}
const Juego g_patos = { "PATOS", "DUCKS", pa_ini, pa_paso, pa_toca, pa_dial, 0,
    "Toca los patos para darles.\nTienes pocos cartuchos en cada ronda.\nSi escapan diez patos, se acaba.",
    "Touch the ducks to hit them.\nYou have few shells in each round.\nTen missed ducks end the game.", pa_mando, 0, 0,
    "`DIAL`: mira a los lados.\n`MULTI`: mira arriba y abajo.\n`M.SCOPE` o `QUICK`: disparar.", "`DIAL`: aim sideways.\n`MULTI`: aim up and down.\n`M.SCOPE` or `QUICK`: fire.", 0, 0,
    "Dos miras: `J1` azul y `J2` roja.\nCaza más patos que el otro.\nCon diez escapados, se acaba.\n`P.AMP` y `NOTCH`: `J1` arriba y abajo.", "Two sights: `P1` blue and `P2` red.\nHit more ducks than the other.\nTen missed ducks end the game.\n`P.AMP` and `NOTCH`: `P1` up and down.", 0 };

/* ---- RANA: cruza la carretera y el rio ---- */
#define RF 20
static int rx2[2], ry2[2], rmax2[2], llegan;             /* de cada rana; de dos, gana quien cruza antes cinco veces */
#define rx rx2[J_jug]
#define ry ry2[J_jug]
#define rmax rmax2[J_jug]
#define RC (J_dos ? J_col(J_jug) : VERDE)
                        /* rx en puntos; ry fila 0 (arriba) a 11 */
static struct { int off, v, paso, w; uint32_t c; } carril[12];
static uint32_t fila_c(int f) { return f == 0 ? 0xFF205028u : f < 6 && f > 0 ? 0xFF183878u : f == 6 || f == 11 ? 0xFF504068u : 0xFF202224u; }
static int fy_(int f) { return 28 + f * RF; }
static void ra_carriles(void)
{
    for (int f = 1; f < 11; f++) {
        if (f == 6) continue;
        const int s = f & 1 ? 1 : -1;
        carril[f].v = s * (int)(9 + J_rnd(9) + 2u * (nivel > 8u ? 8u : nivel));
        carril[f].w = f < 6 ? 70 + (int)J_rnd(30) - 3 * (int)(nivel > 8u ? 8u : nivel) : 28 + 14 * (int)J_rnd(2);
        carril[f].paso = f < 6 ? 160 : 160 - 20 * (int)J_rnd(2);
        carril[f].off = (int)J_rnd(160) * 256;
        carril[f].c = f < 6 ? MARRON : (uint32_t[]){ ROJO, AMAR, CIAN, NARAN, BLANCO }[J_rnd(5)];
    }
}
static int resto(int a, int m) { a %= m; return a < 0 ? a + m : a; }
static void ra_fila1(int f)
{
    const int y = fy_(f);
    if (f == 0 || f == 6 || f == 11) { J_rect(0, y, 480, RF, fila_c(f)); return; }
    const int p = carril[f].paso, o = resto(carril[f].off / 256, p);
    J_rect(0, y, 480, 2, fila_c(f));
    J_rect(0, y + RF - 2, 480, 2, fila_c(f));
    for (int x = o - p; x < 480; x += p) {
        J_rect(x, y + 2, carril[f].w, RF - 4, carril[f].c);
        J_rect(x + carril[f].w, y + 2, p - carril[f].w, RF - 4, fila_c(f));
    }
}
static void rana_(uint32_t c)
{
    static const uint16_t R[8] = { 0x6006, 0x6FF6, 0x3FFC, 0x1FF8, 0x1FF8, 0x3FFC, 0x6FF6, 0x6006 };
    J_dibujo(rx, fy_(ry) + 2, R, 8, 2, c);
}
static void ra_fila(int f)                               /* y la otra rana, si esta en esa fila */
{
    ra_fila1(f);
    if (!J_dos) return;
    J_jug ^= 1;
    if (ry == f) rana_(RC);
    J_jug ^= 1;
}
static void ra_sale(void) { rx = J_dos ? 128 + 192 * J_jug : 224; ry = 11; rmax = 11; }
static void ra_ini(void)
{
    J_limpia(NEGRO);
    nivel = 0; vidas = 3; llegan = 0; acum = 0;
    ra_carriles();
    for (int f = 0; f < 12; f++) ra_fila1(f);
    for (J_jug = (int)J_dos; J_jug >= 0; J_jug--) { ra_sale(); rana_(RC); }
    J_jug = 0;
    if (!J_dos) vidas_(268, NEGRO);
}
static void ra_muere(const char *t)
{
    rana_(ROJO);
    pum();
    if (!J_dos) {
        vidas--;
        vidas_(268, NEGRO);
        if (!vidas) { J_fin(0, t); return; }
    }
    const int f = ry;
    ra_sale();
    ra_fila(f);
    rana_(RC);
}
static void ra_salta(int dx, int dy)
{
    const int f = ry;
    if (ry + dy > 11) return;
    ry += dy;
    rx = lim(rx + dx * 32, 0, 448);
    ra_fila(f);
    beep(700, 25);
    if (ry < rmax) { rmax = ry; if (!J_dos) J_suma(10); }
    if (ry == 0) {
        J_suma(J_dos ? 1 : 50);
        if (J_dos && (J_puntos > 4 || J_pts2 > 4)) { J_gana(J_jug); return; }
        bien();
        ra_fila(0);
        if (++llegan % 3 == 0) { nivel++; ra_carriles(); }
        ra_sale();
    }
    rana_(RC);
}
static void ra_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA) return;
    const int dx = x - rx - 16, dy = y - fy_(ry) - 10;
    if (absi(dx) > absi(dy) + 20) ra_salta(dx > 0 ? 1 : -1, 0);
    else ra_salta(0, dy > 0 ? 1 : -1);
}
static void ra_mando(int m) { if (m >= M_OK) ra_salta(0, -1); else ra_salta(m == M_IZQ ? -1 : m == M_DCHA ? 1 : 0, m == M_ARR ? -1 : m == M_ABA ? 1 : 0); }
static void ra_dial(int d) { static int q[2]; int *const a = &q[J_jug]; *a += d; if (absi(*a) >= 5) { const int s = *a > 0 ? 1 : -1; *a = 0; ra_salta(s, 0); } }
static void ra_mira(void);
static void ra_paso(uint32_t dt)
{
    acum += dt;
    if (acum < 40u) return;
    const int k = (int)acum;
    acum = 0;
    for (int f = 1; f < 11; f++) {
        if (f == 6) continue;
        const int a = carril[f].off / 256;
        carril[f].off += carril[f].v * k;
        for (int j = 0; j <= (int)J_dos; j++) if (f == ry2[j] && f < 6) rx2[j] += carril[f].off / 256 - a;
        ra_fila1(f);
    }
    for (J_jug = (int)J_dos; J_jug > 0; J_jug--) ra_mira();      /* se queda en la 0 */
    ra_mira();
}
static void ra_mira(void)
{
    if (rx < -20 || rx > 468) { rx = lim(rx, 0, 448); ra_muere(T("SE LA LLEVO EL RIO", "SWEPT AWAY")); return; }
    if (ry > 0 && ry < 11 && ry != 6) {
        const int p = carril[ry].paso, o = resto(rx + 16 - carril[ry].off / 256, p), en = ry < 6 ? o < carril[ry].w + 4 : o < carril[ry].w + 10 || o > p - 10;
        if (ry < 6 && !en) { ra_muere(T("AL AGUA", "SPLASH")); return; }
        if (ry > 6 && en) { ra_muere(T("ATROPELLADA", "RUN OVER")); return; }
        rana_(RC);
    }
}
#undef rx
#undef ry
#undef rmax
const Juego g_rana = { "RANA", "FROG", ra_ini, ra_paso, ra_toca, ra_dial, 0,
    "Toca delante, detrás o al lado de la rana.\nLa rana salta a ese lado.\nEvita los coches. Cruza el río en los troncos.",
    "Touch ahead of, behind or beside the frog.\nThe frog jumps that way.\nAvoid the cars. Cross the river on the logs.", ra_mando, 0, 0,
    "Flechas o `MULTI`: adelante y atrás.\n`MENU`, `FUNCTION`, `DIAL`: a los lados.\n`M.SCOPE`: saltar.", "Arrows or `MULTI`: ahead and back.\n`MENU`, `FUNCTION`, `DIAL`: sideways.\n`M.SCOPE`: jump.", 0, 0,
    "Una carrera de dos ranas.\nGana quien cruza cinco veces.\nEl botón salta adelante.", "A race of two frogs.\nThe first to cross five times wins.\nThe button jumps ahead.", 0 };

/* ---- LABERINTO 3D ---- */
#define LM 21
static uint8_t map[LM][LM];                              /* 0 paso, 1-3 pared, 4 la antena (salida) */
static int p_x, p_y, p_a, lado, l_vista;                 /* 1/256 de casilla; angulo 0..1023 */
static uint32_t l_t0, l_cambia, l_pasos;
static int l_anda, l_gira;                               /* lo que falta de andar y de girar por las teclas y los mandos */
static int sen4(int a) { const int b = a >> 2, f = a & 3; return (J_sen(b) * (4 - f) + J_sen(b + 1) * f) / 4; }
static int cos4(int a) { return sen4(a + 256); }
static void excava(void)
{
    static uint8_t pila[200][2];
    int n = 0, x = 1, y = 1;
    for (int j = 0; j < LM; j++) for (int i = 0; i < LM; i++) map[j][i] = i < lado && j < lado ? (uint8_t)(1 + J_rnd(3)) : 1;
    map[1][1] = 0;
    pila[n][0] = 1; pila[n++][1] = 1;
    while (n) {
        static const int8_t D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        int v[4], k = 0;
        x = pila[n - 1][0]; y = pila[n - 1][1];
        for (int d = 0; d < 4; d++) {
            const int a = x + 2 * D[d][0], b = y + 2 * D[d][1];
            if (a > 0 && b > 0 && a < lado - 1 && b < lado - 1 && map[b][a]) v[k++] = d;
        }
        if (!k) { n--; continue; }
        const int d = v[J_rnd((uint32_t)k)];
        map[y + D[d][1]][x + D[d][0]] = 0;
        x += 2 * D[d][0]; y += 2 * D[d][1];
        map[y][x] = 0;
        pila[n][0] = (uint8_t)x; pila[n++][1] = (uint8_t)y;
    }
    for (int k = 0; k < lado / 3; k++) {                 /* algun atajo */
        const int a = 1 + (int)J_rnd((uint32_t)lado - 2u), b = 1 + (int)J_rnd((uint32_t)lado - 2u);
        if ((a + b) & 1) map[b][a] = 0;
    }
    map[lado - 2][lado - 2] = 4;
}
static void mapa_(void)
{
    const int k = 4, x0 = 476 - lado * k;
    for (int j = 0; j < lado; j++)
        for (int i = 0; i < lado; i++)
            J_rect(x0 + i * k, 28 + j * k, k, k, map[j][i] == 4 ? ROJO : map[j][i] ? GRIS : NEGRO);
    J_rect(x0 + p_x / 256 * k, 28 + p_y / 256 * k, k, k, VERDE);
}
static uint32_t mezcla(uint32_t c, int d)                /* mas lejos, mas oscuro: 8 tonos */
{
    const uint32_t t = 9u - (uint32_t)lim(d / 220, 0, 7);
    return NEGRO | (c >> 16 & 255u) * t / 9u << 16 | (c >> 8 & 255u) * t / 9u << 8 | (c & 255u) * t / 9u;
}
static void vista(void)
{
    static const uint32_t C[5] = { 0, 0xFF6080A0u, 0xFF708060u, 0xFF906850u, 0xFFE02020u };
    for (int c = 0; c < 120; c++) {
        const int a = (p_a + (c - 60) * 170 / 120) & 1023, dx = cos4(a), dy = sen4(a);
        int mx = p_x >> 8, my = p_y >> 8, sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1, cara = 0;
        const int ex = dx ? 65536 / absi(dx) : 1 << 20, ey = dy ? 65536 / absi(dy) : 1 << 20;       /* camino por casilla */
        int tx = (dx < 0 ? p_x & 255 : 256 - (p_x & 255)) * ex / 256, ty = (dy < 0 ? p_y & 255 : 256 - (p_y & 255)) * ey / 256, d = 0;
        for (int n = 0; n < 60 && !map[my][mx]; n++) {
            if (tx < ty) { d = tx; tx += ex; mx += sx; cara = 0; } else { d = ty; ty += ey; my += sy; cara = 1; }
            if (mx < 0 || my < 0 || mx >= LM || my >= LM) { mx = my = 0; break; }
        }
        d = d * cos4((c - 60) * 170 / 120) / 256;        /* sin ojo de pez */
        if (d < 24) d = 24;
        int h = 150 * 256 / d;
        if (h > 246) h = 246;
        const int y = 148 - h / 2;
        uint32_t col = C[map[my][mx]];
        if (cara) col = NEGRO | (col >> 1 & 0x7F7F7Fu) | (col >> 2 & 0x3F3F3Fu);
        J_rect(c * 4, Y0, 4, y - Y0, 0xFF182030u);
        J_rect(c * 4, y, 4, h, mezcla(col, d));
        J_rect(c * 4, y + h, 4, 272 - y - h, 0xFF302820u);
    }
    if (l_vista) mapa_();
}
static void nuevo_lab(void) { lado = 9 + 2 * (int)(nivel > 6u ? 6u : nivel); excava(); p_x = p_y = 384; p_a = map[1][2] ? 256 : 0; l_vista = 1; l_cambia = 1; l_t0 = J_ms; l_anda = l_gira = 0; }
static void lb_ini(void) { nivel = 0; l_pasos = 0; nuevo_lab(); }
static void anda(int v)
{
    const int nx = p_x + cos4(p_a & 1023) * v / 256, ny = p_y + sen4(p_a & 1023) * v / 256, m = 60;
    const int ax = nx + (nx > p_x ? m : -m), ay = ny + (ny > p_y ? m : -m);
    if (map[p_y >> 8][ax >> 8] == 4 || map[ay >> 8][p_x >> 8] == 4) {
        const int s = (int)(J_ms - l_t0) / 1000, t = 30 + 15 * (int)nivel;
        J_suma(100 * (int)(nivel + 1u) + (s < t ? 5 * (t - s) : 0));
        nivel++;
        bien();
        nuevo_lab();
        return;
    }
    if (!map[p_y >> 8][ax >> 8]) p_x = nx;
    if (!map[ay >> 8][p_x >> 8]) p_y = ny;
    l_cambia = 1;
}
static void lb_mando(int m)
{
    if (m < M_ARR) l_gira = lim(l_gira + (m == M_IZQ ? -128 : 128), -512, 512);
    else if (m == M_FUERTE) { l_vista ^= 1; l_cambia = 1; }
    else l_anda = lim(l_anda + (m == M_ABA ? -200 : 256), -400, 768);
}
static void lb_dial(int d) { p_a = (p_a + 14 * d) & 1023; l_cambia = 1; }
static void lb_toca(int x, int y, int ev) { if (ev == EV_BAJA && x > 380 && y < 112) { l_vista ^= 1; l_cambia = 1; J_dedo = 0; } }
static void lb_paso(uint32_t dt)
{
    acum += dt;
    if (acum < 45u) return;
    const int k = (int)acum;
    acum = 0;
    if (J_dedo) {
        if (J_x < 130) { p_a = (p_a - k / 2) & 1023; l_cambia = 1; }
        else if (J_x > 350) { p_a = (p_a + k / 2) & 1023; l_cambia = 1; }
        else anda(J_y > 200 ? -k / 2 : k * 3 / 5);
        if (J_x >= 130 && J_x <= 350 && J_ms - l_pasos > 330u) { l_pasos = J_ms; beep(70, 25); }
    }
    if (l_gira) { const int g = lim(l_gira, -k * 2, k * 2); l_gira -= g; p_a = (p_a + g) & 1023; l_cambia = 1; }
    if (l_anda) {
        const int a = lim(l_anda, -k / 2, k * 3 / 5);
        l_anda -= a;
        anda(a);
        if (J_ms - l_pasos > 330u) { l_pasos = J_ms; beep(70, 25); }
    }
    if (J_ms - l_t0 > (90u + 30u * nivel) * 1000u) { J_fin(0, T("SIN TIEMPO", "TIME OUT")); return; }
    if (l_cambia) { l_cambia = 0; vista(); }
}
const Juego g_lab3d = { "LABERINTO 3D", "3D MAZE", lb_ini, lb_paso, lb_toca, lb_dial, 0,
    "Busca la puerta roja.\nToca un lado para girar y el centro para andar.\nToca abajo para ir atrás.\nToca el mapa para quitarlo.",
    "Find the red door.\nTouch a side to turn and the center to walk.\nTouch the bottom to go back.\nTouch the map to hide it.", lb_mando, 0, 0,
    "`DIAL`, `MENU`, `FUNCTION`: girar.\n`M.SCOPE`, flechas o `MULTI`: andar.\n`QUICK`: mapa.", "`DIAL`, `MENU`, `FUNCTION`: turn.\n`M.SCOPE`, arrows or `MULTI`: walk.\n`QUICK`: map." };

/* ---- COMECOCOS ---- */
#define CW 23
#define CH 12
static const char PLANO[CH][CW + 1] = {
    "#######################", "#o....#.........#....o#", "#.##.##.###.###.##.##.#", "#.....................#", "#.##.#.####-####.#.##.#", "#....#.#       #.#....#",
    "#.##.#.#########.#.##.#", "#..........P..........#", "#.##.##.###.###.##.##.#", "#o.#....#.....#....#.o#", "#......##.###.##......#", "#######################" };
static uint8_t cel[CH][CW];                              /* 0 nada, 1 pared, 2 punto, 3 pastilla, 4 puerta */
static struct { int x, y, dx, dy, q; } bi[4];            /* 0: el coco. x, y en puntos; q: ms que le queda dentro */
static int qdx, qdy, puntos_, susto, cadena;
#define CT 20
#define CX0 10
#define CY0 28
static void co_celda(int x, int y)
{
    if (x < 0 || y < 0 || x >= CW || y >= CH) return;
    const int px = CX0 + x * CT, py = CY0 + y * CT, c = cel[y][x];
    J_rect(px, py, CT, CT, c == 1 ? 0xFF2038A0u : NEGRO);
    if (c == 1) J_rect(px + 3, py + 3, CT - 6, CT - 6, 0xFF101C50u);
    if (c == 2) J_rect(px + 8, py + 8, 4, 4, AMAR);
    if (c == 3) J_disco(px + 10, py + 10, 6, AMAR);
    if (c == 4) J_rect(px, py + 8, CT, 4, ROSA);
}
static void co_pon(void)
{
    static const int8_t P[4][2] = { { 11, 7 }, { 9, 5 }, { 11, 5 }, { 13, 5 } };
    for (int i = 0; i < 4; i++) { bi[i].x = P[i][0] * CT; bi[i].y = P[i][1] * CT; bi[i].dx = bi[i].dy = 0; bi[i].q = i * 1800; }
    qdx = -1; qdy = 0; susto = 0;
}
static void co_tablero(void)
{
    puntos_ = 0;
    J_limpia(NEGRO);
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) {
            const char c = PLANO[y][x];
            cel[y][x] = c == '#' ? 1 : c == '.' ? 2 : c == 'o' ? 3 : c == '-' ? 4 : 0;
            puntos_ += c == '.' || c == 'o';
            co_celda(x, y);
        }
    co_pon();
}
static void co_vidas(void) { J_rect(470, 28, 10, 60, NEGRO); for (int i = 0; i < vidas; i++) J_disco(474, 34 + 14 * i, 4, AMAR); }
static void co_ini(void) { nivel = 0; vidas = 3; acum = 0; co_tablero(); co_vidas(); }
static int libre(int i, int x, int y) { return x >= 0 && y >= 0 && x < CW && y < CH && cel[y][x] != 1 && (i ? 1 : cel[y][x] != 4); }
static void co_toca(int x, int y, int ev)
{
    if (ev == EV_SUBE) return;
    const int dx = x - CX0 - bi[0].x - 10, dy = y - CY0 - bi[0].y - 10;
    if (absi(dx) + absi(dy) < 16) return;
    if (absi(dx) > absi(dy)) { qdx = dx > 0 ? 1 : -1; qdy = 0; } else { qdy = dy > 0 ? 1 : -1; qdx = 0; }
}
static void co_dial(int d) { static int a; a += d; if (absi(a) < 4) return; const int s = a > 0 ? 1 : -1, x = bi[0].dx, y = bi[0].dy; a = 0; if (x || y) { qdx = -y * s; qdy = x * s; } }
static void co_mando(int m) { if (m < M_OK) { qdx = m == M_IZQ ? -1 : m == M_DCHA ? 1 : 0; qdy = m == M_ARR ? -1 : m == M_ABA ? 1 : 0; } }
static void decide(int i)
{
    static const int8_t D[4][2] = { { 0, -1 }, { -1, 0 }, { 0, 1 }, { 1, 0 } };
    const int cx = bi[i].x / CT, cy = bi[i].y / CT;
    int mejor = -1, val = 1 << 20;
    for (int d = 0; d < 4; d++) {
        const int a = D[d][0], b = D[d][1];
        if (!libre(i, cx + a, cy + b) || (a == -bi[i].dx && b == -bi[i].dy && (a || b) && (bi[i].dx || bi[i].dy))) continue;
        if (cel[cy + b][cx + a] == 4 && b > 0) continue;                      /* a casa no se vuelve andando */
        int tx = bi[0].x / CT, ty = bi[0].y / CT;
        if (i == 2) { tx += 4 * bi[0].dx; ty += 4 * bi[0].dy; }
        if (cy == 5 && cx > 7 && cx < 15) { tx = 11; ty = 3; }
        int e = absi(cx + a - tx) + absi(cy + b - ty);
        if (susto > 0 || (i == 3 && J_rnd(3))) e = (int)J_rnd(50);
        if (e < val) { val = e; mejor = d; }
    }
    if (mejor < 0) { bi[i].dx = -bi[i].dx; bi[i].dy = -bi[i].dy; return; }
    bi[i].dx = D[mejor][0]; bi[i].dy = D[mejor][1];
}
static void co_paso(uint32_t dt)
{
    static const uint32_t C[4] = { AMAR, ROJO, ROSA, CIAN };
    acum += dt;
    if (acum < 24u) return;
    const int ms = (int)acum;
    acum = 0;
    if (susto > 0) susto -= ms;
    for (int i = 0; i < 4; i++) {
        const int x = bi[i].x / CT, y = bi[i].y / CT;
        co_celda(x, y);
        if (bi[i].x % CT) co_celda(x + 1, y);
        if (bi[i].y % CT) co_celda(x, y + 1);
    }
    for (int i = 0; i < 4; i++) {
        if (bi[i].q > 0) { bi[i].q -= ms; if (i) continue; }
        int k = i ? (susto > 0 ? 1 : 2) + (int)(nivel > 2u && susto <= 0 && (J_ms & 64u)) : 3;
        while (k--) {
            if (!(bi[i].x % CT) && !(bi[i].y % CT)) {
                const int x = bi[i].x / CT, y = bi[i].y / CT;
                if (i) decide(i);
                else {
                    if (cel[y][x] == 2 || cel[y][x] == 3) {
                        J_suma(cel[y][x] == 3 ? 50 : 10);
                        if (cel[y][x] == 3) { susto = 6500 - 500 * (int)(nivel > 8u ? 8u : nivel); cadena = 200; bien(); } else beep(puntos_ & 1 ? 520 : 440, 20);
                        cel[y][x] = 0;
                        if (!--puntos_) { nivel++; bien(); co_tablero(); co_vidas(); return; }
                    }
                    if (libre(0, x + qdx, y + qdy)) { bi[0].dx = qdx; bi[0].dy = qdy; }
                    if (!libre(0, x + bi[0].dx, y + bi[0].dy)) bi[0].dx = bi[0].dy = 0;
                }
            }
            bi[i].x += bi[i].dx; bi[i].y += bi[i].dy;
        }
    }
    for (int i = 3; i >= 0; i--) {
        const int x = CX0 + bi[i].x + 10, y = CY0 + bi[i].y + 10;
        if (i) {
            const uint32_t c = susto > 0 ? (susto < 1500 && susto / 200 & 1 ? BLANCO : AZUL) : C[i];
            J_disco(x, y - 1, 8, c);
            J_rect(x - 8, y, 17, 8, c);
            J_rect(x - 5, y - 4, 4, 4, BLANCO); J_rect(x + 2, y - 4, 4, 4, BLANCO);
        } else {
            J_disco(x, y, 8, AMAR);
            if (J_ms / 120u & 1u) {
                const int a = bi[0].dx ? bi[0].dx : bi[0].dy ? 0 : -1, b = bi[0].dy;
                ic_gfx_tri(x, y, x + 9 * a + 6 * b, y + 9 * b + 6 * a, x + 9 * a - 6 * b, y + 9 * b - 6 * a, NEGRO);
            }
        }
    }
    for (int i = 1; i < 4; i++)
        if (absi(bi[i].x - bi[0].x) + absi(bi[i].y - bi[0].y) < 13) {
            if (susto > 0) {
                J_suma(cadena);
                cadena *= 2;
                beep(1200, 120);
                bi[i].x = 11 * CT; bi[i].y = 5 * CT; bi[i].dx = bi[i].dy = 0; bi[i].q = 2500;
                continue;
            }
            vidas--;
            co_vidas();
            pum();
            if (!vidas) { J_fin(0, T("TE COMIERON", "CAUGHT")); return; }
            for (int j = 0; j < 4; j++) for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) co_celda(bi[j].x / CT + a, bi[j].y / CT + b);
            co_pon();
            return;
        }
}
const Juego g_coco = { "COMECOCOS", "DOT MUNCHER", co_ini, co_paso, co_toca, co_dial, 0,
    "Toca hacia donde quieres ir.\nCome todos los puntos.\nCon un punto grande puedes comerte a los fantasmas.",
    "Touch the way you want to go.\nEat all the dots.\nAfter a big dot you can eat the ghosts.", co_mando, 0, 0,
    "`MENU`, `FUNCTION`: izquierda y derecha.\nFlechas o `MULTI`: arriba y abajo.\n`DIAL`: girar en la esquina.", "`MENU`, `FUNCTION`: left and right.\nArrows or `MULTI`: up and down.\n`DIAL`: turn at the corner." };
