/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: juegos de pensar: minas, 2048, sudoku, sokoban, quince, codigo secreto, Simon y parejas */
#include "juego.h"
#include <string.h>
static int absi(int v) { return v < 0 ? -v : v; }
static uint32_t t0;
static int32_t seg(void) { return (int32_t)((J_ms - t0) / 1000u); }

/* ---- MINAS: 16 x 9, 24 minas ---- */
#define MW 16
#define MH 9
#define MN 24
static uint8_t mi[MH][MW];                               /* 1 mina, 2 abierta, 4 bandera */
static int mi_quedan, mi_ban, mi_modo;
static int cerca(int y, int x, int bit) { int n = 0; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) if (y + j >= 0 && y + j < MH && x + i >= 0 && x + i < MW) n += (mi[y + j][x + i] & bit) != 0; return n; }
static void mi_celda(int y, int x, int todo)
{
    static const uint32_t C[9] = { 0, 0xFF60A0F0u, VERDE, ROJO, MORADO, NARAN, CIAN, BLANCO, GRIS };
    const int q = mi[y][x], px = 2 + 25 * x, py = 40 + 25 * y;
    J_rect(px, py, 24, 24, q & 2 ? 0xFF202428u : 0xFF506070u);
    if ((todo && q & 1) || (q & 3) == 3) { J_disco(px + 12, py + 12, 7, q & 2 ? ROJO : NEGRO); return; }
    if (q & 4) { J_rect(px + 11, py + 5, 2, 15, BLANCO); ic_gfx_tri(px + 11, py + 5, px + 11, py + 13, px + 3, py + 9, ROJO); return; }
    if (q & 2) { const int n = cerca(y, x, 1); if (n) J_num(px + 7, py + 5, n, 2, C[n]); }
}
static void mi_lado(void)
{
    J_boton(406, 40, 72, 60, T("ABRIR", "OPEN"), !mi_modo);
    J_boton(406, 106, 72, 60, T("MARCA", "FLAG"), mi_modo);
    J_rect(406, 180, 72, 20, NEGRO);
    J_num(430, 182, MN - mi_ban, 2, ROJO);
}
static void mi_ini(void) { memset(mi, 0, sizeof mi); mi_quedan = MW * MH - MN; mi_ban = 0; mi_modo = 0; J_menos = 1; t0 = 0; J_limpia(NEGRO); for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) mi_celda(y, x, 0); mi_lado(); }
static void mi_abre(int y, int x)
{
    static uint8_t pila[MW * MH][2];
    int n = 0;
    pila[n][0] = (uint8_t)y; pila[n++][1] = (uint8_t)x; mi[y][x] |= 2;
    while (n) {
        n--;
        y = pila[n][0]; x = pila[n][1];
        mi_quedan--;
        mi_celda(y, x, 0);
        if (cerca(y, x, 1)) continue;
        for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) {
            const int a = y + j, b = x + i;
            if (a < 0 || b < 0 || a >= MH || b >= MW || mi[a][b] & 6) continue;
            mi[a][b] |= 2;
            pila[n][0] = (uint8_t)a; pila[n++][1] = (uint8_t)b;
        }
    }
}
static int mi_pisa(int y, int x)
{
    if (mi[y][x] & 6) return 0;
    if (mi[y][x] & 1) {
        mi[y][x] |= 2;
        for (int j = 0; j < MH; j++) for (int i = 0; i < MW; i++) mi_celda(j, i, 1);
        pum();
        J_pon(0);
        J_fin(0, T("BOOM", "BOOM"));
        return 1;
    }
    mi_abre(y, x);
    if (mi_quedan <= 0) { J_pon(seg() + 1); J_fin(1, T("CAMPO LIMPIO", "ALL CLEAR")); return 1; }
    return 0;
}
static void mi_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA) return;
    if (x >= 404) { if (y >= 36 && y < 170) { mi_modo = y >= 103; mi_lado(); } return; }
    x = (x - 2) / 25; y = (y - 40) / 25;
    if (x < 0 || y < 0 || x >= MW || y >= MH) return;
    if (mi_quedan == MW * MH - MN && !mi_modo) {         /* las minas se ponen con el primer toque: ahi no hay ninguna */
        for (int j = 0; j < MH; j++) for (int i = 0; i < MW; i++) mi[j][i] &= (uint8_t)~1;
        for (int n = 0; n < MN;) { const int a = (int)J_rnd(MH), b = (int)J_rnd(MW); if (mi[a][b] & 1 || (absi(a - y) < 2 && absi(b - x) < 2)) continue; mi[a][b] |= 1; n++; }
        t0 = J_ms;
    }
    if (mi_modo) { if (!(mi[y][x] & 2)) { mi[y][x] ^= 4; mi_ban += mi[y][x] & 4 ? 1 : -1; mi_celda(y, x, 0); mi_lado(); beep(700, 30); } return; }
    if (mi[y][x] & 2) {                                  /* un numero con sus banderas puestas: abre las de alrededor */
        const int n = cerca(y, x, 1);
        if (n && n == cerca(y, x, 4)) for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) if (y + j >= 0 && y + j < MH && x + i >= 0 && x + i < MW && mi_pisa(y + j, x + i)) return;
        return;
    }
    if (!mi_pisa(y, x)) beep(500, 25);
}
static void mi_mando(int m) { (void)m; const int a = mi_modo; if (J_cx > 402) return; mi_modo = 1; mi_toca(J_cx, J_cy, EV_BAJA); if (!J_acabado()) { mi_modo = a; mi_lado(); } }
static void mi_paso(uint32_t dt) { (void)dt; if (mi_quedan < MW * MH - MN) J_pon(seg() + 1); }
static const Zona minas_z[2] = { { 2, 40, 24, 24, 25, 25, MW, MH, 0 }, { 406, 40, 72, 60, 0, 66, 1, 2, 0 } };
const Juego g_minas = { "BUSCAMINAS", "MINES", mi_ini, mi_paso, mi_toca, 0, 0,
    "La cifra dice cuántas minas hay alrededor.\nToca `MARCA` para poner banderas.\nGana el menor tiempo.",
    "The number tells how many mines are around.\nTouch `FLAG` to mark the mines.\nThe shortest time wins.", mi_mando, minas_z, 2,
    "`DIAL`, teclas y flechas: mover el marco.\n`M.SCOPE`: abrir. `QUICK`: bandera.", "`DIAL`, keys and arrows: move the frame.\n`M.SCOPE`: open. `QUICK`: flag." };

/* ---- 2048 ---- */
static uint8_t d8[4][4];
static int d_x, d_y, d_on;
static void d8_celda(int y, int x)
{
    static const uint32_t C[12] = { 0xFF30343Au, 0xFF606870u, 0xFF708090u, 0xFFC07030u, 0xFFD06020u, 0xFFD04830u, 0xFFD02820u, 0xFFB09020u, 0xFFC0A020u, 0xFFD0B020u, 0xFF30A050u, 0xFF2080D0u };
    const int q = d8[y][x], px = 122 + 60 * x, py = 30 + 60 * y;
    char b[12];
    J_rect(px, py, 57, 57, C[q > 11 ? 11 : q]);
    if (q) { J_cifras(b, 1 << q); J_centro(px + 2, 53, py + 21, b, 2, BLANCO); }
}
static void d8_nueva(void) { int n = 0; for (int i = 0; i < 16; i++) n += !d8[i / 4][i % 4]; if (!n) return; n = (int)J_rnd((uint32_t)n); for (int i = 0; i < 16; i++) if (!d8[i / 4][i % 4] && !n--) { d8[i / 4][i % 4] = J_rnd(10) ? 1 : 2; return; } }
static void d8_dibuja(void) { for (int i = 0; i < 16; i++) d8_celda(i / 4, i % 4); }
static void d8_ini(void) { memset(d8, 0, 16); d8_nueva(); d8_nueva(); d_on = 0; J_limpia(NEGRO); d8_dibuja(); J_boton(10, 120, 96, 50, "<", 0); J_boton(374, 120, 96, 50, ">", 0); J_boton(374, 40, 96, 50, T("ARRIBA", "UP"), 0); J_boton(374, 200, 96, 50, T("ABAJO", "DOWN"), 0); }
static void d8_mueve(int dir)                            /* 0 izq, 1 dcha, 2 arriba, 3 abajo */
{
    int cambio = 0, gana = 0, sube = 0;
    for (int l = 0; l < 4; l++) {
        uint8_t v[4] = { 0 }, *c[4];
        int n = 0, junta = 0;
        for (int k = 0; k < 4; k++) { const int i = dir & 1 ? 3 - k : k; c[k] = dir < 2 ? &d8[l][i] : &d8[i][l]; }
        for (int k = 0; k < 4; k++) {
            if (!*c[k]) continue;
            if (junta && v[n - 1] == *c[k]) { v[n - 1]++; sube += 1 << v[n - 1]; gana |= v[n - 1] == 11; junta = 0; }
            else { v[n++] = *c[k]; junta = 1; }
        }
        for (int k = 0; k < 4; k++) { cambio |= *c[k] != v[k]; *c[k] = v[k]; }
    }
    if (!cambio) return;
    J_suma(sube);
    beep(sube ? 700 : 400, 40);
    d8_nueva();
    d8_dibuja();
    if (gana) bien();
    for (int i = 0; i < 16; i++) { const int y = i / 4, x = i % 4; if (!d8[y][x] || (x < 3 && d8[y][x] == d8[y][x + 1]) || (y < 3 && d8[y][x] == d8[y + 1][x])) return; }
    int m = 0;
    for (int i = 0; i < 16; i++) if (d8[i / 4][i % 4] > m) m = d8[i / 4][i % 4];
    J_fin(m >= 11, T("NO CABE MAS", "NO MOVES LEFT"));
}
static void d8_toca(int x, int y, int ev)
{
    if (ev == EV_BAJA) {
        if (x < 112) { d8_mueve(0); return; }
        if (x >= 370) { d8_mueve(y < 100 ? 2 : y < 185 ? 1 : 3); return; }
        d_x = x; d_y = y; d_on = 1;
        return;
    }
    const int dx = x - d_x, dy = y - d_y;
    if (d_on && (absi(dx) > 30 || absi(dy) > 30)) { d_on = 0; d8_mueve(absi(dx) > absi(dy) ? dx > 0 : dy > 0 ? 3 : 2); }
    if (ev == EV_SUBE) d_on = 0;
}
static void d8_mando(int m) { if (m < M_OK) d8_mueve(m); }
const Juego g_2048 = { "2048", "2048", d8_ini, 0, d8_toca, 0, 0,
    "Arrastra el dedo a un lado.\nDos fichas iguales se juntan.\nLlega a 2048.",
    "Drag your finger to one side.\nTwo equal tiles merge.\nReach 2048.", d8_mando, 0, 0,
    "`MENU`, `FUNCTION`: izquierda y derecha.\nFlechas: arriba y abajo.", "`MENU`, `FUNCTION`: left and right.\nArrows: up and down." };

/* ---- SUDOKU: se parte de uno resuelto, se baraja y se quitan cifras mientras la solucion sea unica ---- */
static uint8_t su[81], su_s[81], su_f[81];               /* lo escrito, la solucion y lo que viene dado */
static int su_c, su_fallos, su_listo;
static uint32_t su_dif = 1;
static int su_vale(const uint8_t *b, int s, int n) { for (int k = 0; k < 9; k++) if (b[s / 9 * 9 + k] == n || b[k * 9 + s % 9] == n || b[s / 27 * 27 + s % 9 / 3 * 3 + k / 3 * 9 + k % 3] == n) return 0; return 1; }
static uint32_t su_nod;
static int su_cuenta(uint8_t *b)                         /* 0, 1 o 2 soluciones; 2 tambien si cuesta demasiado */
{
    int s = -1, m = 10;
    if (++su_nod > 3000u || (!(su_nod & 7u) && J_corta())) return 2;
    for (int i = 0; i < 81 && m > 1; i++) if (!b[i]) { int n = 0; for (int v = 1; v < 10; v++) n += su_vale(b, i, v); if (n < m) { m = n; s = i; } }
    if (s < 0) return 1;
    int t = 0;
    for (int v = 1; v < 10 && t < 2; v++) if (su_vale(b, s, v)) { b[s] = (uint8_t)v; t += su_cuenta(b); b[s] = 0; }
    return t;
}
static uint8_t su_nue[81], su_res[81];
static void su_piensa(void)
{
    uint8_t r[9], c[9], d[9], o[81], b[81];
    for (int i = 0; i < 9; i++) d[i] = (uint8_t)(i + 1);
    for (uint32_t i = 8; i; i--) { const uint32_t j = J_rnd(i + 1u); const uint8_t t = d[i]; d[i] = d[j]; d[j] = t; }
    for (int q = 0; q < 2; q++) {                        /* filas y columnas, dentro de sus bandas, y las bandas */
        uint8_t *const v = q ? c : r;
        uint8_t g[3] = { 0, 1, 2 };
        for (uint32_t i = 2; i; i--) { const uint32_t j = J_rnd(i + 1u); const uint8_t t = g[i]; g[i] = g[j]; g[j] = t; }
        for (int k = 0; k < 3; k++) { uint8_t h[3] = { 0, 1, 2 }; for (uint32_t i = 2; i; i--) { const uint32_t j = J_rnd(i + 1u); const uint8_t t = h[i]; h[i] = h[j]; h[j] = t; } for (int i = 0; i < 3; i++) v[k * 3 + i] = (uint8_t)(g[k] * 3 + h[i]); }
    }
    for (int y = 0; y < 9; y++) for (int x = 0; x < 9; x++) su_res[y * 9 + x] = d[(r[y] * 3 + r[y] / 3 + c[x]) % 9];
    memcpy(b, su_res, 81);
    for (int i = 0; i < 81; i++) o[i] = (uint8_t)i;
    for (uint32_t i = 80; i; i--) { const uint32_t j = J_rnd(i + 1u); const uint8_t t = o[i]; o[i] = o[j]; o[j] = t; }
    static const int Q[3] = { 38, 46, 53 };
    int fuera = 0;
    for (int i = 0; i < 81 && fuera < Q[su_dif]; i++) {
        const uint8_t v = b[o[i]];
        b[o[i]] = 0;
        su_nod = 0;
        if (su_cuenta(b) == 1) fuera++; else b[o[i]] = v;
        if (J_corta()) return;
    }
    memcpy(su_nue, b, 81);
}
static void su_celda(int s)
{
    const int x = s % 9, y = s / 9, px = 6 + 26 * x + x / 3 * 2, py = 30 + 26 * y + y / 3 * 2;
    J_rect(px, py, 25, 25, s == su_c ? 0xFF3060A0u : su_c >= 0 && su[s] && su[s] == su[su_c] ? 0xFF405028u : 0xFF202428u);
    if (su[s]) J_num(px + 7, py + 6, su[s], 2, su_f[s] ? BLANCO : su[s] == su_s[s] ? CIAN : ROJO);
}
static void su_dibuja(void) { for (int s = 0; s < 81; s++) su_celda(s); }
static void su_nivel(void) { static const char *const E[3] = { "FACIL", "MEDIO", "ALTO" }, *const I[3] = { "EASY", "MEDIUM", "HARD" }; J_boton(384, 212, 90, 52, T(E[su_dif], I[su_dif]), 0); }
static void su_ini(void)
{
    J_limpia(NEGRO);
    su_listo = 0; su_fallos = 0; su_c = -1; J_menos = 1;
    J_centro(0, 250, 140, T("PREPARANDO...", "PREPARING..."), 2, GRIS);
    for (int i = 0; i < 9; i++) { const char t[2] = { (char)('1' + i), 0 }; J_boton(262 + 72 * (i % 3), 30 + 58 * (i / 3), 68, 54, t, 0); }
    J_boton(262, 212, 116, 52, T("BORRA", "CLEAR"), 0);
    su_nivel();
    J_pide();
}
static void su_paso(uint32_t dt)
{
    (void)dt;
    if (J_lista()) {
        J_piensa = 0;
        memcpy(su, su_nue, 81); memcpy(su_s, su_res, 81);
        for (int s = 0; s < 81; s++) su_f[s] = su[s] != 0;
        su_listo = 1; t0 = J_ms;
        J_rect(4, 28, 246, 242, GRIS);
        su_dibuja();
    }
    if (su_listo) J_pon(seg() + 20 * su_fallos + 1);
}
static void su_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA) return;
    if (J_en(x, y, 384, 212, 96, 56)) { su_dif = (su_dif + 1u) % 3u; su_nivel(); J_otra(); return; }
    if (!su_listo) return;
    if (x < 250) {
        const int a = (x - 6) / 27, b = (y - 30) / 27;
        if (a >= 0 && b >= 0 && a < 9 && b < 9) { su_c = b * 9 + a; su_dibuja(); }
        return;
    }
    if (su_c < 0 || su_f[su_c]) return;
    if (y >= 210) { if (x < 380) { su[su_c] = 0; su_dibuja(); } return; }
    const int n = (y - 28) / 58 * 3 + (x - 262 < 0 ? 0 : x - 262) / 72 + 1;
    if (n < 1 || n > 9 || (x - 262) / 72 > 2) return;
    su[su_c] = (uint8_t)n;
    if (n != su_s[su_c]) { su_fallos++; beep(180, 120); } else beep(800, 40);
    su_dibuja();
    if (!memcmp(su, su_s, 81)) J_fin(1, T("RESUELTO", "SOLVED"));
}
static int su_n = 1, su_ac;                              /* la cifra elegida con el dial */
static void su_tecla(int n, int on) { const char t[2] = { (char)('0' + n), 0 }; J_boton(262 + 72 * ((n - 1) % 3), 30 + 58 * ((n - 1) / 3), 68, 54, t, on); }
static void su_dial(int d)
{
    su_ac += d;
    if (absi(su_ac) < 3) return;
    su_tecla(su_n, 0);
    su_n = (su_n + 8 + su_ac / 3 % 9) % 9 + 1;
    su_ac = 0;
    su_tecla(su_n, 1);
}
static void su_mando(int m)
{
    if (!su_listo) return;
    if (m == M_OK) { su_tecla(su_n, 1); su_toca(262 + 72 * ((su_n - 1) % 3) + 30, 30 + 58 * ((su_n - 1) / 3) + 20, EV_BAJA); return; }
    if (m == M_FUERTE) { su_toca(300, 230, EV_BAJA); return; }
    if (su_c < 0) su_c = 40;
    else su_c = m == M_IZQ ? su_c / 9 * 9 + (su_c + 8) % 9 : m == M_DCHA ? su_c / 9 * 9 + (su_c + 1) % 9 : (su_c + (m == M_ARR ? 72 : 9)) % 81;
    su_dibuja();
}
const Juego g_sudoku = { "SUDOKU", "SUDOKU", su_ini, su_paso, su_toca, su_dial, su_piensa,
    "Toca una casilla y después la cifra.\nUn error sale en rojo y suma 20 segundos.\nGana el menor tiempo.",
    "Touch a cell and then the digit.\nAn error is red and adds 20 seconds.\nThe shortest time wins.", su_mando, 0, 0,
    "Teclas y flechas: casilla. `DIAL`: cifra.\n`M.SCOPE`: ponerla. `QUICK`: borrar.", "Keys and arrows: cell. `DIAL`: digit.\n`M.SCOPE`: write it. `QUICK`: clear." };

/* ---- SOKOBAN: niveles propios, comprobados en tests/prueba_sokoban.py ---- */
/* # pared, . sitio, $ caja, * caja en su sitio, @ quien empuja */
static const char *const SK[] = {
#include "sokoban_niveles.h"
};
#define SK_N (sizeof SK / sizeof *SK)
#define SK_W 18
#define SK_H 11
static char sk[SK_H][SK_W + 1];
static int sk_x, sk_y, sk_w, sk_h, sk_mov;
static uint32_t sk_niv;
static struct { uint8_t x, y; int8_t dx, dy, c; } sk_a[64];
static uint32_t sk_an;
static void sk_celda(int y, int x)
{
    const int k = 22, px = 6 + (SK_W - sk_w) * k / 2 + x * k, py = 28 + (SK_H - sk_h) * k / 2 + y * k;
    const char c = sk[y][x];
    J_rect(px, py, k, k, c == '#' ? 0xFF605040u : 0xFF181C20u);
    if (c == '#') J_rect(px + 1, py + 1, k - 3, k - 3, 0xFF807058u);
    if (c == '.' || c == '*' ) J_disco(px + 11, py + 11, 4, ROJO);
    if (c == '$' || c == '*') { J_rect(px + 3, py + 3, k - 6, k - 6, c == '*' ? VERDE : MARRON); J_marco(px + 5, py + 5, k - 10, k - 10, NEGRO); }
    if (x == sk_x && y == sk_y) { J_disco(px + 11, py + 11, 8, AMAR); J_rect(px + 7, py + 8, 3, 3, NEGRO); J_rect(px + 13, py + 8, 3, 3, NEGRO); }
}
static void sk_carga(void)
{
    const char *s = SK[sk_niv % SK_N];
    J_rect(0, Y0, 402, 248, NEGRO);
    memset(sk, 0, sizeof sk);
    sk_w = sk_h = 0;
    for (int x = 0, y = 0; *s; s++) {
        if (*s == '|') { y++; x = 0; continue; }
        if (y < SK_H && x < SK_W) { if (*s == '@') { sk_x = x; sk_y = y; } sk[y][x] = *s == '@' ? ' ' : *s; }
        if (++x > sk_w) sk_w = x;
        sk_h = y + 1;
    }
    sk_an = 0; sk_mov = 0;
    for (int y = 0; y < sk_h; y++) for (int x = 0; x < sk_w; x++) { if (!sk[y][x]) sk[y][x] = ' '; sk_celda(y, x); }
    J_rect(406, 28, 72, 40, NEGRO);
    J_centro(406, 72, 30, T("NIVEL", "LEVEL"), 1, GRIS);
    J_num(424, 44, (int)(sk_niv % SK_N) + 1, 2, BLANCO);
    J_pon((int)sk_niv);
}
static void sk_ini(void)
{
    J_limpia(NEGRO);
    J_boton(406, 76, 72, 56, T("ATRAS", "BACK"), 0);
    J_boton(406, 138, 72, 56, T("REPITE", "RETRY"), 0);
    J_boton(406, 200, 72, 56, T("SALTA", "SKIP"), 0);
    sk_carga();
}
static void sk_anda(int dx, int dy)
{
    char *const a = &sk[sk_y + dy][sk_x + dx];
    int caja = 0;
    if (*a == '#') return;
    if (*a == '$' || *a == '*') {
        char *const b = &sk[sk_y + 2 * dy][sk_x + 2 * dx];
        if (*b == '#' || *b == '$' || *b == '*') { beep(120, 40); return; }
        *b = *b == '.' ? '*' : '$';
        *a = *a == '*' ? '.' : ' ';
        caja = 1;
    }
    if (sk_an == 64u) { memmove(sk_a, sk_a + 1, 63u * sizeof *sk_a); sk_an--; }
    sk_a[sk_an].dx = (int8_t)dx; sk_a[sk_an].dy = (int8_t)dy; sk_a[sk_an++].c = (int8_t)caja;
    const int x = sk_x, y = sk_y;
    sk_x += dx; sk_y += dy; sk_mov++;
    sk_celda(y, x); sk_celda(sk_y, sk_x);
    if (!caja) return;
    sk_celda(sk_y + dy, sk_x + dx);
    beep(260, 40);
    for (int j = 0; j < sk_h; j++) for (int i = 0; i < sk_w; i++) if (sk[j][i] == '$') return;
    bien();
    sk_niv++;
    if (sk_niv % SK_N == 0) { J_pon((int)SK_N); sk_niv = 0; J_fin(1, T("TODOS HECHOS", "ALL SOLVED")); return; }
    sk_carga();
}
static void sk_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA) return;
    if (x >= 404) {
        if (y >= 76 && y < 134 && sk_an) {
            sk_an--;
            const int dx = sk_a[sk_an].dx, dy = sk_a[sk_an].dy, ox = sk_x, oy = sk_y;
            if (sk_a[sk_an].c) {
                char *const b = &sk[oy + dy][ox + dx];
                *b = *b == '*' ? '.' : ' ';
                sk[oy][ox] = sk[oy][ox] == '.' ? '*' : '$';
            }
            sk_x -= dx; sk_y -= dy;
            sk_celda(oy + dy, ox + dx); sk_celda(oy, ox); sk_celda(sk_y, sk_x);
        } else if (y >= 136 && y < 196) sk_carga();
        else if (y >= 198) { sk_niv = (sk_niv + 1u) % SK_N; sk_carga(); }
        return;
    }
    const int k = 22, px = 6 + (SK_W - sk_w) * k / 2 + sk_x * k + 11, py = 28 + (SK_H - sk_h) * k / 2 + sk_y * k + 11, dx = x - px, dy = y - py;
    if (absi(dx) > absi(dy)) sk_anda(dx > 0 ? 1 : -1, 0); else sk_anda(0, dy > 0 ? 1 : -1);
}
static void sk_mando(int m) { if (m < M_ARR) sk_anda(m == M_IZQ ? -1 : 1, 0); else if (m < M_OK) sk_anda(0, m == M_ARR ? -1 : 1); else if (m == M_FUERTE) sk_toca(440, 100, EV_BAJA); }
const Juego g_sokoban = { "SOKOBAN", "SOKOBAN", sk_ini, 0, sk_toca, 0, 0,
    "Lleva las cajas a los puntos rojos.\nToca al lado del muñeco para moverlo.\nSolo puedes empujar las cajas.",
    "Put the boxes on the red dots.\nTouch beside the man to move him.\nYou can only push the boxes.", sk_mando, 0, 0,
    "`MENU`, `FUNCTION`: izquierda y derecha.\nFlechas: arriba y abajo.\n`QUICK`: deshacer.", "`MENU`, `FUNCTION`: left and right.\nArrows: up and down.\n`QUICK`: undo." };

/* ---- QUINCE ---- */
static uint8_t qn[16];
static void qn_celda(int s)
{
    const int x = 122 + 60 * (s % 4), y = 30 + 60 * (s / 4);
    J_rect(x, y, 57, 57, !qn[s] ? NEGRO : qn[s] == s + 1 ? 0xFF207848u : 0xFF385878u);
    if (qn[s]) J_num(x + (qn[s] > 9 ? 12 : 21), y + 18, qn[s], 3, BLANCO);
}
static int qn_corre(int s)                               /* mueve toda la fila o columna hasta el hueco */
{
    int h = 0, n = 0;
    while (qn[h]) h++;
    if (s == h || (s / 4 != h / 4 && s % 4 != h % 4)) return 0;
    const int d = s / 4 == h / 4 ? (s > h ? 1 : -1) : s > h ? 4 : -4;
    for (; h != s; h += d, n++) { qn[h] = qn[h + d]; qn[h + d] = 0; }
    return n;
}
static void qn_ini(void)
{
    for (int i = 0; i < 16; i++) qn[i] = (uint8_t)((i + 1) % 16);
    for (int i = 0; i < 300; i++) qn_corre((int)J_rnd(16));
    J_menos = 1;
    J_limpia(NEGRO);
    for (int i = 0; i < 16; i++) qn_celda(i);
}
static void qn_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA || !J_en(x, y, 122, 30, 240, 240)) return;
    const int n = qn_corre((y - 30) / 60 * 4 + (x - 122) / 60);
    if (!n) return;
    J_suma(n);
    beep(400, 30);
    for (int i = 0; i < 16; i++) qn_celda(i);
    for (int i = 0; i < 15; i++) if (qn[i] != i + 1) return;
    J_fin(1, T("EN ORDEN", "IN ORDER"));
}
static void qn_mando(int m)                              /* la ficha del lado se mueve hacia donde se dice */
{
    int h = 0;
    while (qn[h]) h++;
    const int s = m == M_IZQ ? (h % 4 < 3 ? h + 1 : -1) : m == M_DCHA ? (h % 4 ? h - 1 : -1) : m == M_ARR ? h + 4 : m == M_ABA ? h - 4 : -1;
    if (s >= 0 && s < 16) qn_toca(122 + 60 * (s % 4) + 20, 30 + 60 * (s / 4) + 20, EV_BAJA);
}
const Juego g_quince = { "QUINCE", "FIFTEEN", qn_ini, 0, qn_toca, 0, 0,
    "Pon los números en orden.\nToca una ficha de la fila o la columna del hueco.\nGana quien hace menos movimientos.",
    "Put the numbers in order.\nTouch a tile in the row or column of the gap.\nThe fewest moves win.", qn_mando, 0, 0,
    "`MENU`, `FUNCTION` y flechas: mover la ficha que está junto al hueco.", "`MENU`, `FUNCTION` and arrows: move the tile next to the gap." };

/* ---- CODIGO SECRETO ---- */
static uint8_t ms_s[4], ms_p[4];
static int ms_f, ms_c;
static const uint32_t MC[6] = { ROJO, VERDE, AZUL, AMAR, NARAN, BLANCO };
static void ms_fila(void) { for (int i = 0; i < 4; i++) J_disco(30 + 34 * i, 42 + 23 * ms_f, 9, ms_p[i] ? MC[ms_p[i] - 1] : OSCURO); }
static void ms_ini(void)
{
    for (int i = 0; i < 4; i++) { ms_s[i] = (uint8_t)(1 + J_rnd(6)); ms_p[i] = 0; }
    ms_f = ms_c = 0;
    J_menos = 1;
    J_limpia(NEGRO);
    for (int f = 0; f < 10; f++) for (int i = 0; i < 4; i++) J_disco(30 + 34 * i, 42 + 23 * f, 9, OSCURO);
    for (int i = 0; i < 6; i++) { const int x = 280 + 66 * (i % 3), y = 60 + 60 * (i / 3); J_rect(x - 26, y - 26, 54, 54, OSCURO); J_disco(x, y, 20, MC[i]); }
    J_boton(254, 160, 104, 48, T("BORRA", "CLEAR"), 0);
    J_boton(366, 160, 104, 48, T("PRUEBA", "TRY"), 0);
    J_rect(256, 224, 10, 10, VERDE); J_txt(272, 226, T("COLOR EN SU SITIO", "RIGHT COLOUR, RIGHT PLACE"), 1, GRIS);
    J_rect(256, 242, 10, 10, AMAR); J_txt(272, 244, T("COLOR EN OTRO SITIO", "RIGHT COLOUR, WRONG PLACE"), 1, GRIS);
}
static void ms_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA) return;
    if (x >= 254 && y >= 34 && y < 148) {
        const int c = (y - 34) / 60 * 3 + (x - 254) / 66;
        if ((x - 254) / 66 > 2 || c > 5 || ms_c > 3) return;
        ms_p[ms_c++] = (uint8_t)(c + 1); ms_fila(); beep((uint32_t)(300 + 100 * c), 50);
    } else if (y >= 158 && y < 212 && x >= 250 && x < 362) { memset(ms_p, 0, 4); ms_c = 0; ms_fila(); }
    else if (y >= 158 && y < 212 && x >= 362) {
        if (ms_c < 4) return;
        int a = 0, b = 0;
        for (int c = 1; c < 7; c++) { int m = 0, n = 0; for (int i = 0; i < 4; i++) { m += ms_s[i] == c; n += ms_p[i] == c; } b += m < n ? m : n; }
        for (int i = 0; i < 4; i++) a += ms_s[i] == ms_p[i];
        for (int i = 0; i < b; i++) J_rect(168 + 16 * i, 36 + 23 * ms_f, 11, 11, i < a ? VERDE : AMAR);
        J_pon(ms_f + 1);
        if (a == 4) { J_fin(1, T("DESCUBIERTO", "CRACKED IT")); return; }
        beep(a > 1 ? 700 : 300, 100);
        memset(ms_p, 0, 4); ms_c = 0;
        if (++ms_f > 9) { ms_f = 9; memcpy(ms_p, ms_s, 4); ms_fila(); J_fin(0, T("ERA ESE", "THAT WAS IT")); }
    }
}
static const Zona master_z[2] = { { 254, 34, 54, 54, 66, 60, 3, 2, 0 }, { 254, 160, 104, 48, 112, 0, 2, 1, 0 } };
const Juego g_master = { "COLORES", "COLOUR CODE", ms_ini, 0, ms_toca, 0, 0,
    "Adivina cuatro colores en diez intentos.\nUn color puede repetirse.\nGana quien usa menos intentos.",
    "Guess four colors in ten tries.\nA color can repeat.\nThe fewest tries win.", 0, master_z, 2, 0, 0 };

/* ---- SIMON ---- */
static uint8_t si[64];
static int si_n, si_i, si_est, si_luz;                   /* est 0 pausa, 1 suena, 2 hueco, 3 le toca a quien juega */
static uint32_t si_ms;
static const uint16_t SF[4] = { 330, 440, 554, 659 };
static void si_boton(int i, int on)
{
    static const uint32_t A[4] = { 0xFF60FF80u, 0xFFFF6060u, 0xFFFFF060u, 0xFF70A0FFu }, B[4] = { 0xFF104820u, 0xFF501414u, 0xFF504808u, 0xFF142860u };
    J_rect(i & 1 ? 243 : 90, i & 2 ? 150 : 30, 147, 114, on ? A[i] : B[i]);
}
static void si_luce(int i) { si_luz = i; si_boton(i, 1); beep(SF[i], 260); }
static void si_apaga(void) { if (si_luz >= 0) si_boton(si_luz, 0); si_luz = -1; }
static void si_ini(void) { J_limpia(NEGRO); si_luz = -1; for (int i = 0; i < 4; i++) si_boton(i, 0); si_n = 1; si[0] = (uint8_t)J_rnd(4); si_i = 0; si_est = 0; si_ms = J_ms + 600u; }
static void si_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA || si_est != 3 || !J_en(x, y, 90, 30, 300, 234)) return;
    const int i = (x >= 240) + 2 * (y >= 147);
    si_apaga();
    si_luce(i);
    si_ms = J_ms + 250u;
    if (i != si[si_i]) { si_apaga(); si_boton(si[si_i], 1); J_fin(0, T("NO ERA ESE", "WRONG ONE")); return; }
    if (++si_i < si_n) return;
    J_suma(1);
    if (si_n > 63) { J_fin(1, T("QUE MEMORIA", "WHAT A MEMORY")); return; }
    si[si_n++] = (uint8_t)J_rnd(4);
    si_i = 0; si_est = 0; si_ms = J_ms + 900u;
}
static void si_paso(uint32_t dt)
{
    (void)dt;
    if ((int32_t)(J_ms - si_ms) < 0) return;
    if (si_est == 3) { si_apaga(); return; }
    if (si_est == 1) { si_apaga(); si_ms = J_ms + 90u; si_est = 2; return; }
    si_apaga();
    if (si_i >= si_n) { si_i = 0; si_est = 3; return; }
    si_luce(si[si_i++]);
    si_est = 1;
    si_ms = J_ms + (si_n > 12 ? 220u : 460u - 20u * (uint32_t)si_n);
}
static const Zona simon_z[1] = { { 90, 30, 147, 114, 153, 120, 2, 2, 0 } };
const Juego g_simon = { "SIMON", "SIMON", si_ini, si_paso, si_toca, 0, 0,
    "Mira y escucha.\nRepite los colores en el mismo orden.\nCada vez hay uno más.",
    "Watch and listen.\nRepeat the colors in the same order.\nEach time there is one more.", 0, simon_z, 1, 0, 0 };

/* ---- PAREJAS: simbolos de radio ---- */
static uint8_t pj[24], pj_v[24];
static int pj_a, pj_b, pj_ok;
static uint32_t pj_ms;
static const uint16_t PJ[12][12] = {
    { 0xFFFF, 0x4182, 0x2184, 0x1188, 0x0990, 0x05A0, 0x03C0, 0x0180, 0x0180, 0x0180, 0x0180, 0x0180 }, { 0x0180, 0x0180, 0x0180, 0x0180, 0x0180, 0x7FFE, 0, 0x3FFC, 0, 0x0FF0, 0, 0x03C0 },
    { 0x0000, 0x0180, 0x0180, 0x0180, 0xFDBF, 0xFDBF, 0xFDBF, 0xFDBF, 0x0180, 0x0180, 0x0180, 0x0000 }, { 0x3000, 0x3C00, 0x3F06, 0x3FC6, 0x3FF6, 0xFFFF, 0xFFFF, 0x3FF6, 0x3FC6, 0x3F06, 0x3C00, 0x3000 },
    { 0x0000, 0x1C1C, 0x3636, 0x6363, 0xC1C1, 0x8080, 0x8080, 0xC1C1, 0x6363, 0x3636, 0x1C1C, 0x0000 }, { 0x07E0, 0x1818, 0x2004, 0x4182, 0x4182, 0x8181, 0x8181, 0x4242, 0x4422, 0x2004, 0x1818, 0x07E0 },
    { 0x07E0, 0x0FF0, 0x0FF0, 0x0FF0, 0x0FF0, 0x2FF4, 0x27E4, 0x3008, 0x1FF8, 0x0180, 0x0180, 0x0FF0 }, { 0x07E0, 0x1FF8, 0x3FFC, 0x700E, 0x6006, 0xE007, 0xE007, 0xF00F, 0xF81F, 0x7000, 0x7000, 0x0000 },
    { 0x0018, 0x0030, 0x0060, 0x00C0, 0x0180, 0x03FC, 0x07F8, 0x0030, 0x0060, 0x00C0, 0x0180, 0x0300 }, { 0x3FFC, 0x2004, 0x2FF4, 0x2814, 0x2814, 0x2FF4, 0x2004, 0x26C4, 0x26C4, 0x2004, 0x3FFC, 0x1008 },
    { 0x0180, 0x03C0, 0x07E0, 0x03C0, 0x0180, 0x03C0, 0x0660, 0x0C30, 0x1FF8, 0x300C, 0x6006, 0xC003 }, { 0x0FF0, 0x1008, 0x23C4, 0x4422, 0x4992, 0x0BD0, 0x0BD0, 0x4992, 0x4422, 0x23C4, 0x1008, 0x0FF0 } };
static void pj_carta(int i)
{
    static const uint32_t C[4] = { AMAR, CIAN, VERDE, NARAN };
    const int x = 6 + 78 * (i % 6), y = 30 + 60 * (i / 6);
    J_rect(x, y, 74, 56, pj_v[i] == 2 ? 0xFF102818u : pj_v[i] ? OSCURO : 0xFF304878u);
    if (pj_v[i]) J_dibujo(x + 13, y + 10, PJ[pj[i]], 12, 3, C[pj[i] % 4]);
    else J_marco(x + 5, y + 5, 64, 46, 0xFF5070A0u);
}
static void pj_ini(void)
{
    J_limpia(NEGRO);
    for (int i = 0; i < 24; i++) { pj[i] = (uint8_t)(i / 2); pj_v[i] = 0; }
    for (uint32_t i = 23; i; i--) { const uint32_t j = J_rnd(i + 1u); const uint8_t t = pj[i]; pj[i] = pj[j]; pj[j] = t; }
    pj_a = pj_b = -1; pj_ok = 0;
    if (J_dos) J_tur(0);
    J_menos = 1;
    for (int i = 0; i < 24; i++) pj_carta(i);
}
static void pj_tapa(void) { if (pj_b < 0) return; pj_v[pj_a] = pj_v[pj_b] = 0; pj_carta(pj_a); pj_carta(pj_b); pj_a = pj_b = -1; }
static void pj_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA || !J_en(x, y, 6, 30, 468, 240)) return;
    const int i = (y - 30) / 60 * 6 + (x - 6) / 78;
    pj_tapa();
    if (pj_v[i]) return;
    pj_v[i] = 1;
    pj_carta(i);
    beep(500, 40);
    if (pj_a < 0) { pj_a = i; return; }
    if (!J_dos) J_suma(1);
    if (pj[i] != pj[pj_a]) { pj_b = i; pj_ms = J_ms + 1100u; if (J_dos) J_tur(!J_turno); return; }
    if (J_dos) { J_jug = J_turno; J_suma(1); J_jug = 0; }
    pj_v[i] = pj_v[pj_a] = 2;
    pj_carta(i); pj_carta(pj_a);
    pj_a = -1;
    bien();
    if (++pj_ok > 11 && J_dos) J_gana(J_puntos == J_pts2 ? 2 : J_puntos < J_pts2);
    else if (pj_ok > 11) J_fin(1, T("TODAS", "ALL FOUND"));
}
static void pj_paso(uint32_t dt) { (void)dt; if (pj_b >= 0 && (int32_t)(J_ms - pj_ms) > 0) pj_tapa(); }
static const Zona parejas_z[1] = { { 6, 30, 74, 56, 78, 60, 6, 4, 0 } };
const Juego g_parejas = { "PAREJAS", "PAIRS", pj_ini, pj_paso, pj_toca, 0, 0,
    "Toca dos cartas para verlas.\nBusca las que son iguales.\nGana quien usa menos intentos.",
    "Touch two cards to see them.\nFind the equal ones.\nThe fewest tries win.", 0, parejas_z, 1, 0, 0, 0, 0,
    "Busca dos iguales. Si aciertas, sigues tú.\nGana quien tiene más parejas.", "Find two equal cards. If you do, play again.\nThe most pairs win.", 0 };
