/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: juegos de accion (1): bloques, serpiente, Flappy Icom, ladrillos, pong e invasores */
#include "juego.h"
#include "cancion.h"
#include <string.h>
static uint32_t acum, nivel;
static int absi(int v) { return v < 0 ? -v : v; }
static int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

/* ---- BLOQUES: diez de ancho, veinte de alto ---- */
#define BX (J_dos ? J_jug ? 276 : 84 : 180)
#define BP (J_dos ? J_jug ? 412 : 8 : 330)                /* la pieza que viene y las cifras */
#define BY 28
#define BL 12
static uint8_t pozo[20][10];
static int px, py, pt, pg, sig;
static uint32_t lineas, rep_ms, rep_b;
static const uint16_t PIEZA[7][4] = {                    /* 4 x 4, de arriba abajo */
    { 0x0F00, 0x2222, 0x00F0, 0x4444 }, { 0x6600, 0x6600, 0x6600, 0x6600 }, { 0x4E00, 0x4640, 0x0E40, 0x4C40 }, { 0x6C00, 0x4620, 0x06C0, 0x8C40 },
    { 0xC600, 0x2640, 0x0C60, 0x4C80 }, { 0x8E00, 0x6440, 0x0E20, 0x44C0 }, { 0x2E00, 0x4460, 0x0E80, 0xC440 } };
static const uint32_t COL[9] = { 0xFF101418u, CIAN, AMAR, MORADO, VERDE, ROJO, AZUL, NARAN, GRIS };

static uint32_t luz_ms, luz, nace_ms;                    /* filas que brillan, un bit cada una; la siguiente pieza, a punto de salir */
static uint32_t suelo_ms, espera_n;                      /* lo que lleva en el suelo; veces que se ha recolocado alli */
static int fant, baja, py_max;                           /* donde caeria: se ve la sombra; puntos que ya ha bajado de la fila siguiente */
static int vx, vy, vg, vf, vb;                           /* lo pintado */
static uint8_t tinta[9][3], t_som, t_luz;                /* cada color: normal, claro y oscuro */

/* De dos: las reglas son las mismas y trabajan siempre con estas variables; las del otro pozo esperan guardadas, y se cambian */
static int bl_ac; static uint32_t bl_dial_ms;            /* lo que lleva el dial */
static uint32_t bas[2];                                  /* filas de basura que le van a caer a cada uno */
static void cambia(void)
{
    static uint8_t g[384];
    uint8_t *o = g;
#define W(v) for (uint32_t i = 0; i < sizeof v; i++, o++) { uint8_t *const q = (uint8_t *)&v + i, t = *q; *q = *o; *o = t; }
    W(pozo) W(px) W(py) W(pt) W(pg) W(sig) W(lineas) W(luz_ms) W(luz) W(nace_ms) W(suelo_ms) W(espera_n) W(fant) W(baja) W(py_max)
    W(vx) W(vy) W(vg) W(vf) W(vb) W(acum) W(nivel) W(bl_ac) W(bl_dial_ms)
#undef W
}
static uint32_t claro(uint32_t c) { return 0xFF000000u | (((c & 0xFEFEFEu) >> 1) + 0x7F7F7Fu); }
static uint32_t oscuro(uint32_t c) { return 0xFF000000u | ((c & 0xFEFEFEu) >> 1); }
static void tintas(void)
{
    for (int i = 0; i < 9; i++) {
        tinta[i][0] = (uint8_t)ic_gfx_color(COL[i]);
        tinta[i][1] = (uint8_t)ic_gfx_color(i ? claro(COL[i]) : 0xFF1C2228u);      /* el fondo: la rejilla */
        tinta[i][2] = (uint8_t)ic_gfx_color(i ? oscuro(COL[i]) : COL[0]);
    }
    t_som = (uint8_t)ic_gfx_color(0xFF788088u);
    t_luz = (uint8_t)ic_gfx_color(BLANCO);
}
/* Cada fila de cuadros se compone en memoria y se copia de una vez: la pieza se desliza sin parpadear */
static uint8_t tira[BL][10 * BL];
static void ladrillo(int x, int y, const uint8_t *c)     /* y: respecto a la tira; se recorta */
{
    for (int j = y < 0 ? -y : 0; j < BL && y + j < BL; j++) {
        uint8_t *const p = tira[y + j] + x * BL;
        for (int i = 0; i < BL; i++)
            p[i] = j == BL - 1 || i == BL - 1 ? tinta[0][0] : j < 2 || !i ? c[1] : j == BL - 2 || i == BL - 2 ? c[2] : c[0];
    }
}
static int bits(int g, int f) { return f < 0 || f > 3 ? 0 : PIEZA[pt][g] >> (12 - 4 * f) & 15; }
static void fila(int y, int pieza)
{
    for (int x = 0; x < 10; x++) {
        const uint8_t v = pozo[y][x];
        if (v) { ladrillo(x, 0, tinta[v]); continue; }
        for (int j = 0; j < BL; j++) {
            uint8_t *const p = tira[j] + x * BL;
            memset(p, tinta[0][j == BL - 1], BL);
            p[BL - 1] = tinta[0][1];
        }
    }
    if (luz >> y & 1u) memset(tira, t_luz, sizeof tira);
    if (pieza) {
        const int s = bits(pg, y - fant);
        for (int x = 0; x < 4; x++)
            if (s >> (3 - x) & 1)
                for (int i = 1; i < BL - 2; i++) {
                    uint8_t *const p = &tira[0][(px + x) * BL];
                    p[BL * 10 + i] = p[(BL - 3) * BL * 10 + i] = p[i * BL * 10 + 1] = p[i * BL * 10 + BL - 3] = t_som;
                }
        for (int k = 0; k < 2; k++)                      /* la fila de la pieza que empieza en esta, y la que viene de la de arriba */
            for (int x = 0, m = bits(pg, y - k - py); x < 4; x++)
                if (m >> (3 - x) & 1 && (!k || baja)) ladrillo(px + x, k ? baja - BL : baja, tinta[pt + 1]);
    }
    (void)ic_gfx_copy(BX, (uint32_t)(BY + y * BL), 10 * BL, BL, tira[0], 1);
}
static void filas(int a, int b, int pieza) { for (int y = a < 0 ? 0 : a; y < b && y < 20; y++) fila(y, pieza); }
static int cabe(int x, int y, int g)
{
    for (int i = 0; i < 16; i++)
        if (PIEZA[pt][g] >> (15 - i) & 1) {
            const int a = x + i % 4, b = y + i / 4;
            if (a < 0 || a > 9 || b > 19 || (b >= 0 && pozo[b][a]))
                return 0;
        }
    return 1;
}
static void pinta(void)                                  /* solo las filas que cambian */
{
    for (fant = py; cabe(px, fant + 1, pg);) fant++;
    if (fant == py) baja = 0;
    if (px == vx && py == vy && pg == vg && fant == vf && baja == vb) return;
    const int a = py < vy ? py : vy, b = (py > vy ? py : vy) + 5, c = fant < vf ? fant : vf, d = (fant > vf ? fant : vf) + 4;
    const int s = px != vx || pg != vg || fant != vf;    /* la sombra, solo si cambia */
    vx = px; vy = py; vg = pg; vf = fant; vb = baja;
    if (s && c < b && d > a) filas(a < c ? a : c, b > d ? b : d, 1);
    else { filas(a, b, 1); if (s) filas(c, d, 1); }
}
static int mueve(int x, int y, int g)
{
    if (!cabe(x, y, g))
        return 0;
    const int suelo = !cabe(px, py + 1, pg);
    px = x; py = y; pg = g;
    if (py > py_max) { py_max = py; espera_n = 0; }      /* mas abajo que nunca: otra vez todo el margen */
    if (suelo && espera_n < 15u) { espera_n++; suelo_ms = 0; }      /* en el suelo aun se puede colocar */
    if (!cabe(px, py + 1, pg)) acum = 0;
    return 1;
}
static int saca(void)                                    /* de una bolsa con las siete: ninguna tarda demasiado */
{
    static uint8_t b[7];
    static uint32_t n;
    if (!n) {
        for (int i = 0; i < 7; i++) b[i] = (uint8_t)i;
        for (uint32_t i = 6; i; i--) { const uint32_t k = J_rnd(i + 1u); const uint8_t t = b[i]; b[i] = b[k]; b[k] = t; }
        n = 7;
    }
    return b[--n];
}
static void otra(void)
{
    pt = sig;
    sig = saca();
    if (J_dos && bas[J_jug]) {                           /* sube el pozo: filas grises con un hueco */
        const uint32_t n = bas[J_jug] > 8u ? 8u : bas[J_jug], h = J_rnd(10);
        bas[J_jug] = 0;
        memmove(pozo[0], pozo[n], (20u - n) * 10u);
        for (uint32_t y = 20u - n; y < 20u; y++) for (uint32_t x = 0; x < 10u; x++) pozo[y][x] = x == h ? 0 : 8;
        filas(0, 20, 0);
        beep(90, 120);
    }
    pg = 0; px = 3; py = py_max = 0; espera_n = suelo_ms = acum = 0; baja = 0; vx = -99; vy = vf = 0; nace_ms = 0;
    J_rect(BP, 40, 60, 40, NEGRO);
    for (int i = 0; i < 16; i++)
        if (PIEZA[sig][0] >> (15 - i) & 1)
            { const int x = BP + 14 * (i % 4), y = 42 + 14 * (i / 4); J_rect(x, y, 13, 13, COL[sig + 1]); J_rect(x, y, 13, 2, claro(COL[sig + 1])); J_rect(x, y + 11, 13, 2, oscuro(COL[sig + 1])); }
    J_rect(BP, 100, 64, 16, NEGRO);
    J_num(BP, 100, (int32_t)lineas, 2, BLANCO);
    J_rect(BP, 140, 60, 16, NEGRO);
    J_num(BP, 140, (int32_t)nivel + 1, 2, BLANCO);
    if (!cabe(px, py, pg)) {
        fant = py;
        filas(0, 4, 1);
        if (J_dos) J_gana(!J_jug); else J_fin(0, T("SE LLENO", "GAME OVER"));
        Can_Fin();
        return;
    }
    pinta();
}
static void fija(void)
{
    for (int i = 0; i < 16; i++)
        if ((PIEZA[pt][pg] >> (15 - i) & 1) && py + i / 4 >= 0)
            pozo[py + i / 4][px + i % 4] = (uint8_t)(pt + 1);
    luz = 0;
    for (int y = 0; y < 20; y++) {
        int k = 0;
        while (k < 10 && pozo[y][k])
            k++;
        if (k < 10)
            continue;
        luz |= 1u << y;
    }
    baja = 0;
    filas(0, 20, 0);
    if (luz) { luz_ms = J_ms; return; }                  /* brillan un momento; sigue en bl_paso */
    beep(110, 40);
    nace_ms = J_ms | 1u;
}
static void quita_filas(void)
{
    static const uint16_t P[5] = { 0, 100, 300, 500, 800 };
    uint32_t n = 0;
    for (int y = 0; y < 20; y++)
        if (luz >> y & 1u) {
            memmove(pozo[1], pozo[0], (size_t)y * 10u);
            memset(pozo[0], 0, 10);
            n++;
        }
    luz = 0;
    if (n > 4u) n = 4;
    J_suma((int32_t)(P[n] * (nivel + 1u)));
    lineas += n;
    const uint32_t antes = nivel;
    nivel = lineas / 10u;
    if (J_dos && n > 1u) {                               /* 2, 3 o 4 filas: 1, 2 o 4 para el otro; antes, las que me venian */
        uint32_t b = n == 4u ? 4u : n - 1u;
        const uint32_t mias = bas[J_jug] < b ? bas[J_jug] : b;
        bas[J_jug] -= mias; bas[!J_jug] += b - mias;
    }
    if (nivel != antes && J_normal && !J_dos) memset(pozo, 0, sizeof pozo);
    filas(0, 20, 0);
    if (nivel != antes && !J_jug) Can_Nivel(nivel, nivel == 3u || nivel == 5u ? 2 : 1);
    else if (n == 4) bien(); else beep(660 + 110 * n, 120);
    otra();
}
static int bl_dx, bl_dy, bl_mov;                         /* el dedo dentro del pozo */
static void bl_ini1(void)
{
    memset(pozo, 0, sizeof pozo);
    lineas = nivel = acum = rep_b = luz = nace_ms = 0;
    bl_mov = 2; bl_ac = 0;
    sig = saca();
    J_marco(BX - 2, BY - 2, 10 * BL + 3, 20 * BL + 3, GRIS);
    tintas();
    filas(0, 20, 0);
    if (J_dos) {
        J_txt(BP, 90, T("LINEAS", "LINES"), 1, GRIS);
        J_txt(BP, 130, T("NIVEL", "LEVEL"), 1, GRIS);
        J_txt(BP, 220, T(J_jug ? "J2" : "J1", J_jug ? "P2" : "P1"), 4, J_col(J_jug));
        if (!J_jug) Can_Nivel(0, 0);
        otra();
        return;
    }
    J_txt(400, 50, T("LUEGO", "NEXT"), 1, GRIS);
    J_txt(400, 104, T("LINEAS", "LINES"), 1, GRIS);
    J_txt(400, 144, T("NIVEL", "LEVEL"), 1, GRIS);
    J_boton(4, 176, 82, 92, "<", 0);
    J_boton(90, 176, 82, 92, ">", 0);
    J_boton(308, 176, 82, 92, T("GIRA", "TURN"), 0);
    J_boton(394, 176, 82, 92, T("CAE", "DROP"), 0);
    Can_Nivel(0, 0);
    otra();
}
#define DE(f) do { if (J_jug) cambia(); f; if (J_jug) cambia(); } while (0)
static void bl_ini(void)
{
    J_limpia(NEGRO);
    bas[0] = bas[1] = 0;
    for (J_jug = (int)J_dos; J_jug > 0; J_jug--) DE(bl_ini1());
    J_jug = 0;
    bl_ini1();
}
/* Los giros de siempre: si no cabe, prueba al lado, y arriba o abajo (la barra tiene los suyos); al final, tres mas, para que casi siempre gire */
static void bl_gira(void)
{
    static const int8_t D[4][5][2] = { { { 0, 0 }, { -1, 0 }, { -1, -1 }, { 0, 2 }, { -1, 2 } }, { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, -2 }, { 1, -2 } },
                                       { { 0, 0 }, { 1, 0 }, { 1, -1 }, { 0, 2 }, { 1, 2 } }, { { 0, 0 }, { -1, 0 }, { -1, 1 }, { 0, -2 }, { -1, -2 } } };
    static const int8_t I[4][5][2] = { { { 0, 0 }, { -2, 0 }, { 1, 0 }, { -2, 1 }, { 1, -2 } }, { { 0, 0 }, { -1, 0 }, { 2, 0 }, { -1, -2 }, { 2, 1 } },
                                       { { 0, 0 }, { 2, 0 }, { -1, 0 }, { 2, -1 }, { -1, 2 } }, { { 0, 0 }, { 1, 0 }, { -2, 0 }, { 1, 2 }, { -2, -1 } } };
    static const int8_t E[3][2] = { { 1, 0 }, { -1, 0 }, { 0, -1 } };
    if (pt == 1) { beep(440, 20); return; }
    for (int k = 0; k < 8; k++) {
        const int8_t *const d = k > 4 ? E[k - 5] : pt ? D[pg][k] : I[pg][k];
        if (mueve(px + d[0], py + d[1], (pg + 1) & 3)) { beep(440, 20); return; }
    }
}
static void bl_baja(void) { if (mueve(px, py + 1, pg)) { acum = suelo_ms = 0; baja = 0; J_suma(1); } }
static void bl_cae(void)
{
    for (fant = py; cabe(px, fant + 1, pg);) fant++;
    J_suma(2 * (fant - py));
    py = fant;
    fija();
}
static void bl_mando1(int m)
{
    if (luz || nace_ms) return;
    if (m == M_IZQ) mueve(px - 1, py, pg);
    else if (m == M_DCHA) mueve(px + 1, py, pg);
    else if (m == M_ABA) bl_baja();
    else if (m == M_FUERTE) bl_cae();
    else bl_gira();
}
static void bl_mando(int m) { DE(bl_mando1(m)); }
static void bl_toca1(int x, int y, int ev)
{
    const int bot = !J_dos && y >= 170;                  /* los botones, solo con un jugador */
    if (ev == EV_SUBE) {
        rep_b = 0;
        if (!bl_mov && !luz && !nace_ms) bl_gira();                  /* un toque sin arrastrar: gira */
        bl_mov = 2;
        return;
    }
    if (ev == EV_MUEVE) {                                /* arrastrar dentro del pozo: la pieza sigue al dedo */
        if (bl_mov > 1 || luz || nace_ms) return;
        for (; x - bl_dx >= 14; bl_dx += 14) { bl_mov = 1; mueve(px + 1, py, pg); }
        for (; bl_dx - x >= 14; bl_dx -= 14) { bl_mov = 1; mueve(px - 1, py, pg); }
        for (; y - bl_dy >= 14; bl_dy += 14) { bl_mov = 1; bl_baja(); }
        return;
    }
    rep_b = 0;
    bl_mov = 2;
    if (luz) return;
    if (nace_ms && !(bot && x < 174)) return;
    if (bot && x < 174) {
        rep_b = x < 88 ? 1 : 2;
        rep_ms = J_ms + 170u;
        if (!nace_ms) mueve(px + (rep_b == 1 ? -1 : 1), py, pg);
    } else if (bot && x >= 392) {
        bl_cae();
    } else if (bot && x > 304) {
        bl_gira();
    } else {
        bl_mov = 0; bl_dx = x; bl_dy = y;
    }
}
static void bl_toca(int x, int y, int ev) { DE(bl_toca1(x, y, ev)); }
static void bl_dial1(int d)
{
    if (J_ms - bl_dial_ms > 400u) bl_ac = 0;
    bl_dial_ms = J_ms;
    bl_ac += d;
    for (; absi(bl_ac) >= 2 && !luz && !nace_ms; bl_ac -= bl_ac > 0 ? 2 : -2) mueve(px + (bl_ac > 0 ? 1 : -1), py, pg);
}
static void bl_dial(int d) { DE(bl_dial1(d)); }
static void bl_paso1(uint32_t dt)
{
    /* lo que tarda una fila en cada nivel: en centesimas, como en las consolas de 8 bits */
    static const uint8_t V[20] = { 80, 72, 63, 55, 47, 38, 30, 22, 13, 10, 8, 8, 8, 7, 7, 7, 5, 5, 5, 3 };
    if (luz) {
        if (J_ms - luz_ms > 220u) quita_filas();
        return;
    }
    if (nace_ms) {
        if (J_ms - nace_ms > 90u) otra();
        return;
    }
    if (rep_b && (int32_t)(J_ms - rep_ms) >= 0) {
        rep_ms = J_ms + 50u;
        mueve(px + (rep_b == 1 ? -1 : 1), py, pg);
    }
    const uint32_t v = 10u * V[nivel > 19u ? 19u : nivel];
    if (cabe(px, py + 1, pg)) {
        suelo_ms = 0;
        for (acum += dt; acum >= v && cabe(px, py + 1, pg); acum -= v)
            if (++py > py_max) { py_max = py; espera_n = 0; }
        if (!cabe(px, py + 1, pg)) acum = 0;
        baja = (int)(acum * BL / v);                     /* entre dos filas, poco a poco */
        if (baja >= BL) baja = BL - 1;
    } else {
        baja = 0; acum = 0;
        suelo_ms += dt;
        if (suelo_ms >= 500u) { fija(); return; }        /* medio segundo en el suelo para girarla o moverla */
    }
    pinta();
}
static void bl_paso(uint32_t dt)
{
    for (J_jug = 0; J_jug <= (int)J_dos && !J_acabado(); J_jug++) DE(bl_paso1(dt));
    J_jug = 0;
}
void port_dibuja(int todo);                                /* portada.c */
int port_toque(int x, int y);
const Juego g_bloques = { "BLOQUES", "BLOCKS", bl_ini, bl_paso, bl_toca, bl_dial, 0,
    "Arrastra la pieza. Un toque la gira.\nLlena filas enteras.",
    "Drag the piece. A tap turns it.\nFill whole rows.", bl_mando, 0, 0,
    "`DIAL`, `MENU`, `FUNCTION`: a los lados.\n`M.SCOPE`: girar. `MULTI`: bajar.\n`QUICK`: caer.", "`DIAL`, `MENU`, `FUNCTION`: sideways.\n`M.SCOPE`: turn. `MULTI`: down.\n`QUICK`: drop.", port_dibuja, port_toque,
    "", "", 0 };

/* ---- SERPIENTE ---- */
#define SW 30
#define SH 15
static uint8_t sx[SW * SH], sy[SW * SH], hay[SH][SW];
static uint32_t s_n, s_c;                                /* largo y donde esta la cabeza, en un anillo */
static int sdx, sdy, ndx, ndy, udx, udy, cx, cy, dial_ac;      /* ndx, ndy: el giro que viene; udx, udy: el de despues */
static void celda(int x, int y, uint32_t c) { J_rect(x * 16, 28 + y * 16, 15, 15, c); }
static void comida(void)
{
    do { cx = (int)J_rnd(SW); cy = (int)J_rnd(SH); } while (hay[cy][cx]);
    J_disco(cx * 16 + 7, 28 + cy * 16 + 7, 6, ROJO);
}
/* De dos: media tabla para cada una. Pierde la que choca */
#define S2 (SW * SH / 2)
static struct { int n, c, dx, dy, nx, ny, ac; } sp[2];
static void se_ini2(void)
{
    for (int j = 0; j < 2; j++) {
        sp[j].n = 4; sp[j].c = 3; sp[j].nx = sp[j].dx = j ? -1 : 1; sp[j].ny = sp[j].dy = sp[j].ac = 0;
        for (int i = 0; i < 4; i++) {
            const int x = j ? 24 - i : 5 + i, y = j ? 10 : 4;
            sx[j * S2 + i] = (uint8_t)x; sy[j * S2 + i] = (uint8_t)y; hay[y][x] = 1;
            celda(x, y, J_col(j));
        }
    }
}
static void se_paso2(uint32_t dt)
{
    int x[2], y[2], come[2], mal[2];
    acum += dt;
    const int l = sp[0].n > sp[1].n ? sp[0].n : sp[1].n;
    if (acum < (uint32_t)(l > 45 ? 80 : 170 - 2 * l)) return;
    acum = 0;
    for (int j = 0; j < 2; j++) {
        sp[j].dx = sp[j].nx; sp[j].dy = sp[j].ny;
        x[j] = sx[j * S2 + sp[j].c] + sp[j].dx; y[j] = sy[j * S2 + sp[j].c] + sp[j].dy;
        come[j] = x[j] == cx && y[j] == cy;
        if (come[j] && sp[j].n < S2 - 1) { sp[j].n++; continue; }
        const int q = j * S2 + (sp[j].c + 2 * S2 - sp[j].n + 1) % S2;
        hay[sy[q]][sx[q]] = 0;
        celda(sx[q], sy[q], 0xFF0C1810u);
    }
    for (int j = 0; j < 2; j++) mal[j] = x[j] < 0 || y[j] < 0 || x[j] >= SW || y[j] >= SH || hay[y[j]][x[j]];
    if (x[0] == x[1] && y[0] == y[1]) mal[0] = mal[1] = 1;
    for (int j = 0; j < 2; j++) {
        celda(sx[j * S2 + sp[j].c], sy[j * S2 + sp[j].c], mal[j] ? ROJO : J_col(j));
        if (mal[j]) continue;
        sp[j].c = (sp[j].c + 1) % S2;
        sx[j * S2 + sp[j].c] = (uint8_t)x[j]; sy[j * S2 + sp[j].c] = (uint8_t)y[j];
        hay[y[j]][x[j]] = 1;
        celda(x[j], y[j], BLANCO);
        J_jug = j; if (come[j]) J_suma(10); J_jug = 0;
    }
    if (mal[0] || mal[1]) { pum(); J_gana(mal[0] && mal[1] ? 2 : mal[0]); return; }
    if (come[0] || come[1]) { beep(880, 50); comida(); }
}
static void se_ini(void)
{
    J_limpia(0xFF0C1810u);
    memset(hay, 0, sizeof hay);
    if (J_dos) { acum = 0; se_ini2(); comida(); return; }
    s_n = 4; s_c = 3; sdx = ndx = 1; sdy = ndy = udx = udy = 0; acum = 0; dial_ac = 0;
    for (int i = 0; i < 4; i++) {
        sx[i] = (uint8_t)(5 + i); sy[i] = 7;
        hay[7][5 + i] = 1;
        celda(5 + i, 7, VERDE);
    }
    comida();
}
static void rumbo(int x, int y)
{
    if (J_dos) { if (x != -sp[J_jug].dx || y != -sp[J_jug].dy) { sp[J_jug].nx = x; sp[J_jug].ny = y; } return; }
    if (ndx == sdx && ndy == sdy) { if (x != -sdx || y != -sdy) { ndx = x; ndy = y; } }
    else if (x != -ndx || y != -ndy) { udx = x; udy = y; }      /* dos giros seguidos: no se pierde el segundo */
}
static void se_mando(int m) { if (m < M_OK) rumbo(m == M_IZQ ? -1 : m == M_DCHA ? 1 : 0, m == M_ARR ? -1 : m == M_ABA ? 1 : 0); }
static void se_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA)
        return;
    if (J_dos) { const int q = J_jug * S2 + sp[J_jug].c; if (sp[J_jug].dx) rumbo(0, y > 36 + sy[q] * 16 ? 1 : -1); else rumbo(x > sx[q] * 16 + 8 ? 1 : -1, 0); return; }
    const int dx = x - (sx[s_c] * 16 + 8), dy = y - (28 + sy[s_c] * 16 + 8);
    if (sdx ? 1 : 0) rumbo(0, dy > 0 ? 1 : -1);          /* va de lado: arriba o abajo de la cabeza */
    else rumbo(dx > 0 ? 1 : -1, 0);
}
static void se_dial(int d)
{
    if (J_dos) {
        int *const a = &sp[J_jug].ac;
        *a += d;
        if (absi(*a) < 3) return;
        const int s = *a > 0 ? 1 : -1;
        *a = 0;
        rumbo(-sp[J_jug].dy * s, sp[J_jug].dx * s);
        return;
    }
    dial_ac += d;
    if (absi(dial_ac) < 3)
        return;
    const int s = dial_ac > 0 ? 1 : -1;
    dial_ac = 0;
    rumbo(-sdy * s, sdx * s);
}
static void se_paso(uint32_t dt)
{
    if (J_dos) { se_paso2(dt); return; }
    acum += dt;
    if (acum < (s_n > 60u ? 70u : 190u - 2u * s_n))
        return;
    acum = 0;
    sdx = ndx; sdy = ndy;
    if ((udx || udy) && (udx != -sdx || udy != -sdy)) { ndx = udx; ndy = udy; }
    udx = udy = 0;
    const int x = sx[s_c] + sdx, y = sy[s_c] + sdy;
    const uint32_t cola = (s_c + SW * SH - s_n + 1u) % (SW * SH);
    const int come = x == cx && y == cy;
    if (!come) {
        hay[sy[cola]][sx[cola]] = 0;
        celda(sx[cola], sy[cola], 0xFF0C1810u);
    }
    if (x < 0 || y < 0 || x >= SW || y >= SH || hay[y][x]) {
        J_fin(0, T("CHOQUE", "CRASH"));
        return;
    }
    celda(sx[s_c], sy[s_c], VERDE);
    s_c = (s_c + 1u) % (SW * SH);
    sx[s_c] = (uint8_t)x; sy[s_c] = (uint8_t)y;
    hay[y][x] = 1;
    celda(x, y, AMAR);
    if (come) {
        s_n++;
        J_suma(10);
        beep(880, 50);
        if (s_n >= SW * SH) { J_fin(1, T("ENTERO", "PERFECT")); return; }
        comida();
    }
}
const Juego g_serpiente = { "SERPIENTE", "SNAKE", se_ini, se_paso, se_toca, se_dial, 0,
    "Toca al lado de la cabeza para girar.\nCome los puntos rojos.\nNo toques las paredes ni tu cola.",
    "Touch beside the head to turn.\nEat the red dots.\nDo not touch the walls or your tail.", se_mando, 0, 0,
    "`DIAL`: girar.\n`MENU`, `FUNCTION`: izquierda y derecha.\nFlechas o `MULTI`: arriba y abajo.", "`DIAL`: turn.\n`MENU`, `FUNCTION`: left and right.\nArrows or `MULTI`: up and down.", 0, 0,
    "Dos serpientes en la misma mesa.\nEncierra a la otra.\nPierde quien choca.", "Two snakes on the same board.\nTrap the other one.\nWho crashes loses.", 0 };

/* ---- FLAPPY ICOM: un lince entre torres de antena ---- */
#define FX(j) (100 + 60 * (j))                           /* de dos: el segundo, algo por delante */
static int fy[2], fv[2], f_x[3], f_h[3], f_ok[3], f_vista[2];
static uint32_t f_ini;
#define F_HUECO 92
static const uint16_t LINCE[13] = { 0x4010, 0x6030, 0x7070, 0x7FF0, 0x7FF0, 0xFFF8, 0xDFD8, 0xFFF8, 0x7FF0, 0x3DE0, 0x1FC0, 0x0F80, 0x0000 };
static void torre(int i, int x, int w)
{
    J_rect(x, Y0, w, f_h[i] - Y0, 0xFF606870u);
    J_rect(x, f_h[i] + F_HUECO, w, 272 - f_h[i] - F_HUECO, 0xFF606870u);
    J_rect(x, f_h[i] - 6, w, 6, ROJO);
    J_rect(x, f_h[i] + F_HUECO, w, 6, ROJO);
}
static void fl_nueva(int i, int x) { f_x[i] = x * 256; f_h[i] = 44 + (int)J_rnd(116); f_ok[i] = 0; }
static void fl_ini(void)
{
    J_limpia(CIELO);
    for (int j = 0; j < 2; j++) { fy[j] = 130 * 256; fv[j] = 0; f_vista[j] = 130; }
    f_ini = 1; nivel = 0;
    for (int i = 0; i < 3; i++) { fl_nueva(i, 480 + 176 * i); }
    for (int j = 0; j <= (int)J_dos; j++) J_dibujo(FX(j), 130, LINCE, 13, 2, J_dos ? j ? NARAN : AZUL : NARAN);
    J_centro(0, 480, 220, T("TOCA PARA VOLAR", "TOUCH TO FLY"), 2, BLANCO);
}
static void salta(void)
{
    if (f_ini) { f_ini = 0; J_rect(0, 216, 480, 24, CIELO); fv[0] = fv[1] = -1500; }
    fv[J_jug] = -1500;                                          /* 1/256 de punto por centesima */
    beep(520, 40);
}
static void fl_toca(int x, int y, int ev) { (void)x; (void)y; if (ev == EV_BAJA) salta(); }
static void fl_dial(int d) { static int a[2]; a[J_jug] += absi(d); if (a[J_jug] >= 4) { a[J_jug] = 0; salta(); } }
static void fl_mando(int m) { (void)m; salta(); }
static void fl_paso(uint32_t dt)
{
    if (f_ini)
        return;
    const int v = (int)(dt * (30u + (nivel > 30u ? 30u : nivel)));
    int cae[2] = { 0, 0 };
    for (int j = 0; j <= (int)J_dos; j++) {
        fv[j] += (int)dt * 11 / 2;
        fy[j] += fv[j] * (int)dt / 16;
        J_rect(FX(j), f_vista[j], 32, 26, CIELO);
    }
    for (int i = 0; i < 3; i++) {
        const int a = f_x[i] / 256;
        f_x[i] -= v;
        const int b = (f_x[i] < 0 ? f_x[i] - 255 : f_x[i]) / 256;
        if (a != b) {
            J_rect(b + 44, Y0, a - b + 1, f_h[i] - Y0, CIELO);
            J_rect(b + 44, f_h[i] + F_HUECO, a - b + 1, 272 - f_h[i] - F_HUECO, CIELO);
            torre(i, b, a - b + 2 > 44 ? 44 : a - b + 2);
        }
        if (b < FX(J_dos) + 32 && b + 44 > 100)
            torre(i, b, 44);
        for (int j = 0; j <= (int)J_dos; j++) {
            const int y = fy[j] / 256;
            if (b < FX(j) + 28 && b + 44 > FX(j) + 6 && (y + 4 < f_h[i] || y + 22 > f_h[i] + F_HUECO)) {
                J_dibujo(FX(j), y, LINCE, 13, 2, ROJO);
                cae[j] = 1;
            }
        }
        if (cae[0] | cae[1]) {
            pum();
            if (J_dos) J_gana(cae[0] && cae[1] ? 2 : cae[0]); else J_fin(0, T("CONTRA LA TORRE", "HIT THE TOWER"));
            return;
        }
        if (!f_ok[i] && b + 44 < 100) {
            f_ok[i] = 1;
            nivel++;
            J_suma(1);
            if (J_dos) J_pts2++;
            beep(1040, 60);
        }
        if (b < -44) {
            J_rect(0, Y0, 2, 248, CIELO);
            fl_nueva(i, b + 528);
        }
    }
    for (int j = 0; j <= (int)J_dos; j++) { f_vista[j] = fy[j] / 256; cae[j] = f_vista[j] < Y0 - 20 || f_vista[j] > 252; }
    if (J_dos && (cae[0] | cae[1])) { J_gana(cae[0] && cae[1] ? 2 : cae[0]); return; }
    for (int j = 0; j <= (int)J_dos; j++) {
    const int y = f_vista[j];
    if (cae[j]) {
        J_fin(0, y > 200 ? T("AL SUELO", "GROUNDED") : T("MUY ALTO", "TOO HIGH"));
        return;
    }
    J_dibujo(FX(j), y, LINCE, 13, 2, J_dos && !j ? AZUL : NARAN);
    J_rect(FX(j) + 6, y + 12, 4, 2, NEGRO);
    J_rect(FX(j) + 18, y + 12, 4, 2, NEGRO);
    }
}
const Juego g_flappy = { "FLAPPY ICOM", "FLAPPY ICOM", fl_ini, fl_paso, fl_toca, fl_dial, 0,
    "Toca la pantalla para subir.\nPasa entre las torres.",
    "Touch the screen to go up.\nFly between the towers.", fl_mando, 0, 0,
    "`DIAL`, `M.SCOPE` o `QUICK`: subir.", "`DIAL`, `M.SCOPE` or `QUICK`: go up.", 0, 0,
    "Dos linces entre las mismas torres.\nGana el último que quede en el aire.", "Two lynxes between the same towers.\nThe last one in the air wins.", 0 };

/* ---- LADRILLOS ---- */
static uint16_t muro[6];
static int bx, by, bvx, bvy, pala[2], pala_v[2], vidas, pegada, quedan, suya;      /* suya: de quien fue el ultimo golpe */
#define PA (J_dos && J_jug ? 240 : 0)                    /* de dos: media pantalla cada pala */
#define PZ (J_dos && !J_jug ? 240 - PW : 480 - PW)
#define PC(j) (J_dos ? J_col(j) : BLANCO)
#define PW 70
static void vidas_(void)
{
    J_rect(4, 262, 70, 8, NEGRO);
    for (int i = 0; i < vidas; i++)
        J_rect(4 + 14 * i, 264, 10, 4, NARAN);
}
static void muro_nuevo(void)
{
    quedan = 0;
    for (int f = 0; f < 6; f++) {
        muro[f] = 0;
        for (int c = 0; c < 12; c++)
            if ((nivel % 3u == 0) || (nivel % 3u == 1 && ((f + c) & 1)) || (nivel % 3u == 2 && c != 3 && c != 8)) {
                muro[f] |= (uint16_t)(1u << c);
                quedan++;
                J_rect(1 + c * 40, 40 + f * 14, 38, 12, COL[1 + f]);
            }
    }
}
static void saque(void) { pegada = 1; bvx = (int)J_rnd(2) ? 900 : -900; bvy = -(1500 + 120 * (int)(nivel > 8u ? 8u : nivel)); }
static void la_ini(void)
{
    J_limpia(NEGRO);
    vidas = J_dos ? 5 : 3; nivel = 0; suya = 0;
    pala[0] = pala_v[0] = J_dos ? 85 : 205; pala[1] = pala_v[1] = 325;
    muro_nuevo(); vidas_(); saque();
    bx = 240 * 256; by = 238 * 256;
    for (int j = 0; j <= (int)J_dos; j++) J_rect(pala[j], 246, PW, 8, PC(j));
}
static void la_toca(int x, int y, int ev)
{
    (void)y;
    if (ev == EV_BAJA && pegada && J_jug == suya) { pegada = 0; beep(500, 40); }
    pala[J_jug] = lim(x - PW / 2, PA, PZ);
}
static void la_dial(int d) { pala[J_jug] = lim(pala[J_jug] + 5 * d, PA, PZ); }
static void la_mando(int m)
{
    if (m < M_ARR) pala[J_jug] = lim(pala[J_jug] + (m == M_IZQ ? -36 : 36), PA, PZ);
    else if (m >= M_OK && pegada && J_jug == suya) { pegada = 0; beep(500, 40); }
}
static void pala_dibuja(int j, int y)
{
    const int p = pala[j], v = pala_v[j];
    if (p == v)
        return;
    if (p > v) J_rect(v, y, p - v < PW ? p - v : PW, 8, NEGRO);
    else J_rect(p + PW > v ? p + PW : v, y, v - p < PW ? v - p : PW, 8, NEGRO);
    J_rect(p, y, PW, 8, PC(j));
    pala_v[j] = p;
}
static void la_paso(uint32_t dt)
{
    const int ox = bx / 256, oy = by / 256;
    for (int j = 0; j <= (int)J_dos; j++) pala_dibuja(j, 246);
    if (pegada) {
        bx = (pala[suya] + PW / 2) * 256;
        by = 240 * 256;
    } else for (uint32_t k = 0; k < dt; k += 4u) {       /* a pasos cortos: que no se salte un ladrillo */
        bx += bvx * 4 / 34;
        by += bvy * 4 / 34;
        int x = bx / 256, y = by / 256;
        if (x < 4) { bx = 4 * 256; bvx = absi(bvx); }
        if (x > 475) { bx = 475 * 256; bvx = -absi(bvx); }
        if (y < Y0 + 4) { by = (Y0 + 4) * 256; bvy = absi(bvy); }
        if (y >= 40 && y < 124) {
            const int f = (y - 40) / 14, c = lim(x / 40, 0, 11);
            if (muro[f] >> c & 1) {
                muro[f] &= (uint16_t)~(1u << c);
                J_rect(1 + c * 40, 40 + f * 14, 38, 12, NEGRO);
                bvy = -bvy;
                J_jug = J_dos ? suya : 0; J_suma(10 * (6 - f)); J_jug = 0;
                beep((uint32_t)(900 - 80 * f), 30);
                if (!--quedan) {
                    nivel++;
                    if (vidas < 5) vidas++;              /* cada muro, una vida mas */
                    vidas_();
                    bien();
                    J_rect(ox - 5, oy - 5, 11, 11, NEGRO);
                    muro_nuevo();
                    saque();
                    return;
                }
            }
        }
        for (int j = 0; j <= (int)J_dos; j++) if (bvy > 0 && y >= 242 && y < 254 && x >= pala[j] - 4 && x <= pala[j] + PW + 4) {
            bvy = -absi(bvy);
            bvx = (x - pala[j] - PW / 2) * 52;
            suya = j;
            beep(330, 30);
        }
        if (y > 266) {
            J_rect(ox - 5, oy - 5, 11, 11, NEGRO);
            vidas--;
            vidas_();
            mal_();
            if (!vidas) { if (J_dos) J_gana(J_puntos == J_pts2 ? 2 : J_puntos < J_pts2); else J_fin(0, T("FIN DEL JUEGO", "GAME OVER")); return; }
            if (J_dos) suya = x >= 240;                  /* saca quien la ha dejado caer */
            saque();
            return;
        }
    }
    const int x = bx / 256, y = by / 256;
    if (x == ox && y == oy)
        return;
    J_rect(ox - 4, oy - 4, 9, 9, NEGRO);
    if (oy > 36 && oy < 130)                             /* lo que haya pisado del muro */
        for (int f = lim((oy - 45) / 14, 0, 5); f <= lim((oy - 35) / 14, 0, 5); f++)
            for (int c = lim((ox - 5) / 40, 0, 11); c <= lim((ox + 5) / 40, 0, 11); c++)
                if (muro[f] >> c & 1)
                    J_rect(1 + c * 40, 40 + f * 14, 38, 12, COL[1 + f]);
    if (oy > 240) for (int j = 0; j <= (int)J_dos; j++) J_rect(pala[j], 246, PW, 8, PC(j));
    J_disco(x, y, 4, AMAR);
}
const Juego g_ladrillos = { "LADRILLOS", "BRICKS", la_ini, la_paso, la_toca, la_dial, 0,
    "Mueve la pala con el dedo.\nToca para sacar la bola.\nRompe todos los ladrillos.",
    "Move the paddle with your finger.\nTouch to serve the ball.\nBreak all the bricks.", la_mando, 0, 0,
    "`DIAL`, `TWIN PBT`, `MENU`, `FUNCTION`: pala.\n`M.SCOPE` o `QUICK`: sacar.", "`DIAL`, `TWIN PBT`, `MENU`, `FUNCTION`: paddle.\n`M.SCOPE` or `QUICK`: serve.", 0, 0,
    "Una bola y dos palas, media mesa cada una.\nEl ladrillo es de quien dio a la bola.", "One ball and two paddles, half a table each.\nThe brick is for who hit the ball.", 0 };

/* ---- PONG contra la radio ---- */
static int yo, ella, yo_v, ella_v, pa, pb;
#define PH 48
static void marca(void)
{
    J_rect(180, 30, 120, 22, NEGRO);
    J_num(192, 30, pa, 3, BLANCO);
    J_num(270, 30, pb, 3, BLANCO);
}
static void po_saque(int s) { bx = 240 * 256; by = (100 + (int)J_rnd(90)) * 256; bvx = s * (1300 + 60 * (pa + pb)); bvy = (int)J_rnd(1400) - 700; }
static void po_ini(void)
{
    J_limpia(NEGRO);
    pa = pb = 0;
    yo = yo_v = ella = ella_v = 124;
    J_rect(10, yo, 8, PH, J_dos ? CIAN : VERDE);
    J_rect(462, ella, 8, PH, NARAN);
    marca();
    po_saque(1);
}
static void po_toca(int x, int y, int ev) { (void)x; (void)ev; *(J_jug ? &ella : &yo) = lim(y - PH / 2, Y0, 272 - PH); }
static void po_dial(int d) { int *const p = J_jug ? &ella : &yo; *p = lim(*p + 5 * d, Y0, 272 - PH); }
static void po_mando(int m) { int *const p = J_jug ? &ella : &yo; if (m < M_OK) *p = lim(*p + (m == M_ARR || m == M_IZQ ? -26 : 26), Y0, 272 - PH); }
static void palo(int x, int *v, int n, uint32_t c)
{
    if (*v == n)
        return;
    if (n > *v) J_rect(x, *v, 8, n - *v < PH ? n - *v : PH, NEGRO);
    else J_rect(x, n + PH > *v ? n + PH : *v, 8, *v - n < PH ? *v - n : PH, NEGRO);
    J_rect(x, n, 8, PH, c);
    *v = n;
}
static void po_paso(uint32_t dt)
{
    const int ox = bx / 256, oy = by / 256;
    int m = by / 256 - PH / 2 - ella;                    /* la radio: mas lista cuanto mas gana quien juega */
    if (bvx < 0) m = (124 - ella) / 3;
    const int vm = (int)dt * (13 + 2 * pa) / 100;
    if (!J_dos) ella = lim(ella + lim(m, -vm, vm), Y0, 272 - PH);
    for (uint32_t k = 0; k < dt; k += 4u) {
        bx += bvx * 4 / 30;
        by += bvy * 4 / 30;
        const int x = bx / 256, y = by / 256;
        if (y < Y0 + 4) { by = (Y0 + 4) * 256; bvy = absi(bvy); }
        if (y > 267) { by = 267 * 256; bvy = -absi(bvy); }
        if (bvx < 0 && x < 22 && x > 8 && y > yo - 5 && y < yo + PH + 5) { bvx = -bvx + 60; bvy += (y - yo - PH / 2) * 45; beep(440, 30); }
        if (bvx > 0 && x > 457 && x < 472 && y > ella - 5 && y < ella + PH + 5) { bvx = -bvx - 60; bvy += (y - ella - PH / 2) * 45; beep(330, 30); }
        bvy = lim(bvy, -1900, 1900);
        bvx = lim(bvx, -3600, 3600);
        if (x < 2 || x > 477) {
            if (x < 2) { pb++; if (J_dos) J_pts2++; } else { pa++; J_suma(1); }
            J_rect(ox - 5, oy - 5, 11, 11, NEGRO);
            marca();
            if (J_dos && (pa > 6 || pb > 6)) { J_gana(pb > pa); return; }
            if (pa > 8 || pb > 8) { J_pon(pa > pb ? 10 + pa - pb : 0); J_fin(pa > pb, pa > pb ? T("GANAS", "YOU WIN") : T("GANA LA RADIO", "RADIO WINS")); return; }
            if (x < 2 && !J_dos) mal_(); else bien();
            po_saque(x < 2 ? 1 : -1);
            return;
        }
    }
    J_rect(ox - 4, oy - 4, 9, 9, NEGRO);
    for (int y = Y0 + 4; y < 272; y += 16)
        J_rect(239, y, 2, 8, OSCURO);
    if (oy < 58 && ox > 175 && ox < 305) marca();
    palo(10, &yo_v, yo, J_dos ? CIAN : VERDE);
    palo(462, &ella_v, ella, NARAN);
    if (ox < 26) J_rect(10, yo, 8, PH, J_dos ? CIAN : VERDE);
    if (ox > 453) J_rect(462, ella, 8, PH, NARAN);
    J_disco(lim(bx / 256, 4, 475), lim(by / 256, Y0 + 4, 267), 4, BLANCO);
}
const Juego g_pong = { "PONG", "PONG", po_ini, po_paso, po_toca, po_dial, 0,
    "Mueve tu pala con el dedo. Es la verde.\nLa radio lleva la otra.\nGana quien llega antes a 9.",
    "Move your paddle with your finger.\nYours is green. The radio has the other.\nThe first to reach 9 wins.", po_mando, 0, 0,
    "`DIAL`, `MULTI` o flechas: la pala.", "`DIAL`, `MULTI` or arrows: paddle.", 0, 0,
    "Una pala para cada uno.\nGana quien llega antes a 7.", "One paddle for each player.\nThe first to reach 7 wins.", 0 };

/* ---- INVASORES ---- */
static const uint16_t BICHO[3][8] = { { 0x1818, 0x3C3C, 0x7E7E, 0xDBDB, 0xFFFF, 0x2424, 0x5A5A, 0xA5A5 }, { 0x2424, 0x2424, 0x7E7E, 0xDBDB, 0xFFFF, 0xFFFF, 0xA5A5, 0x2424 },
                                      { 0x3C3C, 0x7E7E, 0xFFFF, 0xDBDB, 0xFFFF, 0x3C3C, 0x6666, 0xC3C3 } };
static uint8_t viv[4];                                   /* un bit por bicho, 8 por fila */
static int ivx, ivy, idir, nave[2], nave_v[2], tx_[2], ty_[2];
static struct { int x, y, on; } bom[5];
static uint32_t disp_ms[2], bom_ms;
static void bicho(int f, int c, int on)
{
    const int x = ivx + c * 42, y = ivy + f * 24;
    J_rect(x, y, 24, 16, NEGRO);
    if (on)
        for (int j = 0; j < 8; j++)
            for (int i = 0; i < 8; i++)
                if (BICHO[f % 3][j] >> (7 - i) & 1)
                    J_rect(x + 3 * i, y + 2 * j, 3, 2, COL[f + 1]);
}
static void bichos(int on) { for (int f = 0; f < 4; f++) for (int c = 0; c < 8; c++) if (viv[f] >> c & 1) bicho(f, c, on); }
static void nave_(int j, uint32_t c) { J_rect(nave_v[j] + 12, 244, 4, 6, c); J_rect(nave_v[j], 250, 28, 8, c); }
#define NC(j) (J_dos ? J_col(j) : VERDE)
static void in_ola(void) { memset(viv, 255, 4); ivx = 20; ivy = 34 + 6 * (int)(nivel > 6u ? 6u : nivel); idir = 1; quedan = 32; acum = 0; memset(bom, 0, sizeof bom); ty_[0] = ty_[1] = 0; bichos(1); }
static void in_ini(void)
{
    J_limpia(NEGRO);
    nivel = 0; vidas = J_dos ? 5 : 3;
    nave[0] = nave_v[0] = J_dos ? 120 : 226; nave[1] = nave_v[1] = 332;
    vidas_(); in_ola();
    for (int j = 0; j <= (int)J_dos; j++) nave_(j, NC(j));
    disp_ms[0] = disp_ms[1] = bom_ms = J_ms;
}
static void in_toca(int x, int y, int ev) { (void)y; (void)ev; nave[J_jug] = lim(x - 14, 0, 452); }
static void in_dial(int d) { nave[J_jug] = lim(nave[J_jug] + 5 * d, 0, 452); }
static void in_mando(int m) { if (m < M_ARR) nave[J_jug] = lim(nave[J_jug] + (m == M_IZQ ? -28 : 28), 0, 452); else if (m >= M_OK) disp_ms[J_jug] = J_ms - 1000u; }
static void in_paso(uint32_t dt)
{
    for (int j = 0; j <= (int)J_dos; j++)
        if (nave[j] != nave_v[j]) {
            nave_(j, NEGRO); nave_v[j] = nave[j];
            if (J_dos) nave_(!j, NC(!j));                /* por si la pisaba */
            nave_(j, NC(j));
        }
    acum += dt;
    if (acum > (uint32_t)(60 + 16 * quedan) - (nivel > 5u ? 5u : nivel) * 8u) {
        acum = 0;
        int a = 9, b = -1, bajo = 0;
        for (int f = 0; f < 4; f++) for (int c = 0; c < 8; c++) if (viv[f] >> c & 1) { if (c < a) a = c; if (c > b) b = c; bajo = f; }
        bichos(0);
        if ((idir > 0 && ivx + b * 42 + 24 + 8 > 478) || (idir < 0 && ivx + a * 42 - 8 < 2)) { idir = -idir; ivy += 12; }
        else ivx += 8 * idir;
        bichos(1);
        static uint32_t t; beep(t++ & 1u ? 90 : 110, 30);
        if (ivy + bajo * 24 + 16 > 240) { if (J_dos) J_gana(J_puntos == J_pts2 ? 2 : J_puntos < J_pts2); else J_fin(0, T("HAN LLEGADO", "THEY LANDED")); return; }
    }
    for (int j = 0; j <= (int)J_dos; j++)
    if (ty_[j] > 0) {
        J_rect(tx_[j], ty_[j], 2, 10, NEGRO);
        for (int k = (int)dt * 4 / 10; k >= 0 && ty_[j] > 0; k -= 6) {
            ty_[j] -= k < 6 ? k : 6;
            const int tx = tx_[j], ty = ty_[j], c = (tx - ivx) / 42, f = (ty - ivy) / 24;
            if (tx >= ivx && ty >= ivy && f < 4 && c < 8 && (viv[f] >> c & 1) && (tx - ivx) % 42 < 24 && (ty - ivy) % 24 < 16) {
                viv[f] &= (uint8_t)~(1u << c);
                bicho(f, c, 0);
                J_jug = j; J_suma(10 * (4 - f)); J_jug = 0;
                pum();
                ty_[j] = 0;
                if (!--quedan) { nivel++; if (vidas < 5) vidas++; vidas_(); bien(); for (int i = 0; i < 5; i++) if (bom[i].on) J_rect(bom[i].x, bom[i].y, 3, 8, NEGRO); if (ty_[!j] > 0) J_rect(tx_[!j], ty_[!j], 2, 10, NEGRO); in_ola(); return; }
            }
            if (ty_[j] < Y0) ty_[j] = 0;
        }
        if (ty_[j] > 0) J_rect(tx_[j], ty_[j], 2, 10, J_dos ? J_col(j) : BLANCO);
    } else if (J_ms - disp_ms[j] > 300u) {                  /* dispara sola */
        disp_ms[j] = J_ms;
        tx_[j] = nave[j] + 13; ty_[j] = 232;
        beep(1400, 25);
    }
    if (J_ms - bom_ms > 900u - 60u * (nivel > 8u ? 8u : nivel)) {
        bom_ms = J_ms;
        const int c = (int)J_rnd(8);
        for (int f = 3; f >= 0; f--)
            if (viv[f] >> c & 1) {
                for (int i = 0; i < 5; i++) if (!bom[i].on) { bom[i].on = 1; bom[i].x = ivx + c * 42 + 11; bom[i].y = ivy + f * 24 + 18; break; }
                break;
            }
    }
    for (int i = 0; i < 5; i++)
        if (bom[i].on) {
            J_rect(bom[i].x, bom[i].y, 3, 8, NEGRO);
            bom[i].y += (int)dt / 7 + 1;
            if (bom[i].y > 262) { bom[i].on = 0; continue; }
            int j = 0;
            while (j <= (int)J_dos && !(bom[i].y > 240 && bom[i].y < 258 && bom[i].x > nave[j] - 3 && bom[i].x < nave[j] + 28)) j++;
            if (j <= (int)J_dos) {
                bom[i].on = 0;
                vidas--; vidas_();
                pum();
                nave_(j, ROJO);
                if (!vidas && J_dos) { J_gana(J_puntos == J_pts2 ? 2 : J_puntos < J_pts2); return; }
                if (!vidas) { J_fin(0, T("FIN DEL JUEGO", "GAME OVER")); return; }
                nave_(j, NC(j));
                continue;
            }
            J_rect(bom[i].x, bom[i].y, 3, 8, AMAR);
        }
}
const Juego g_invasores = { "INVASORES", "INVADERS", in_ini, in_paso, in_toca, in_dial, 0,
    "Mueve la nave con el dedo.\nLa nave dispara sola.\nNo dejes que lleguen abajo.",
    "Move the ship with your finger.\nThe ship fires by itself.\nDo not let them land.", in_mando, 0, 0,
    "`DIAL`, `TWIN PBT`, `MENU`, `FUNCTION`: nave.\n`M.SCOPE` o `QUICK`: disparar ya.", "`DIAL`, `TWIN PBT`, `MENU`, `FUNCTION`: ship.\n`M.SCOPE` or `QUICK`: fire now.", 0, 0,
    "Dos naves contra los bichos.\nLas vidas son de los dos.\nGana quien suma más.", "Two ships against the aliens.\nYou share the lives.\nThe highest score wins.", 0 };
