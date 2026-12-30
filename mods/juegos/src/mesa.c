/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: juegos de mesa: damas, reversi, conecta cuatro, tres en raya, hundir la flota y veintiuna */
#include "juego.h"
#include <string.h>
static uint32_t nivel = 1;                               /* el mismo para todos: 0 facil, 1 medio, 2 dificil */
static void b_nivel(int y)
{
    if (J_dos) return;                                   /* de dos no piensa la radio */
    static const char *const E[3] = { "NIVEL: FACIL", "NIVEL: MEDIO", "NIVEL: ALTO" }, *const I[3] = { "LEVEL: EASY", "LEVEL: MEDIUM", "LEVEL: HARD" };
    J_boton(262, y, 206, 36, T(E[nivel], I[nivel]), 0);
}
static int t_nivel(int x, int y, int y0)
{
    if (J_dos || !J_en(x, y, 262, y0, 206, 36)) return 0;
    nivel = (nivel + 1u) % 3u;
    b_nivel(y0);
    return 1;
}
static void dice(const char *a, uint32_t c) { J_rect(252, 30, 226, 44, NEGRO); J_centro(252, 226, 40, a, 2, c); }
static void dice_t(int j) { dice(J_tur(j), J_col(j)); J_centro(252, 226, 60, j ? "DIAL, A/B" : "TWIN PBT, M.SCOPE", 1, GRIS); }
static uint32_t ia_desde, ia_max;
static int corta;
static int harto(void) { static uint32_t n; if (!corta && !(++n & 15u) && (J_corta() || J_ms - ia_desde > ia_max)) corta = 1; return corta; }
static void ia_empieza(void) { static const uint32_t M[3] = { 400, 2000, 6000 }; ia_desde = J_ms; ia_max = M[nivel]; corta = 0; }

/* ---- DAMAS, a la espanola: la dama vuela, se come lo mas que se pueda y el peon solo come hacia delante ---- */
typedef struct { uint8_t c[64]; uint8_t turno; } Dam;    /* 0 nada, 1 peon, 2 dama; las de la radio, con 4 mas. Quien juega sube */
typedef struct { uint8_t f, t, n, damas; uint8_t com[12]; } Jug;
static Dam da, da_ia;
#define JM 48
static Jug da_leg[JM], da_mejor;
static Jug (*pila_j)[JM];                                /* 12, de la memoria grande: se pide al empezar */
static uint32_t da_n, da_sin;
static int da_cog, da_uf, da_ut;
static int duenyo(int q) { return !q ? -1 : q >> 2; }
static int come(const Dam *d, Jug *l, int n, Jug *j, int s, int q)     /* sigue comiendo desde s */
{
    int sigue = 0;
    for (int i = 0; i < 4 && j->n < 12; i++) {
        const int dx = i & 1 ? 1 : -1, dy = i & 2 ? 1 : -1, yo = q >> 2;
        if ((q & 3) == 1 && dy != (yo ? 1 : -1)) continue;
        int x = s % 8 + dx, y = s / 8 + dy, k = 0;
        if ((q & 3) == 2) while (x >= 0 && y >= 0 && x < 8 && y < 8 && (!d->c[y * 8 + x] || y * 8 + x == j->f)) { x += dx; y += dy; if (++k > 7) break; }
        if (x < 0 || y < 0 || x > 7 || y > 7) continue;
        const int v = y * 8 + x;
        if (duenyo(d->c[v]) != !yo) continue;
        int ya = 0;
        for (int a = 0; a < j->n; a++) ya |= j->com[a] == v;
        if (ya) continue;
        for (x += dx, y += dy; x >= 0 && y >= 0 && x < 8 && y < 8 && (!d->c[y * 8 + x] || y * 8 + x == j->f); x += dx, y += dy) {
            sigue = 1;
            j->com[j->n++] = (uint8_t)v;
            j->damas = (uint8_t)(j->damas + ((d->c[v] & 3) == 2));
            n = come(d, l, n, j, y * 8 + x, q);
            j->n--;
            j->damas = (uint8_t)(j->damas - ((d->c[v] & 3) == 2));
            if ((q & 3) == 1) break;
        }
    }
    if (!sigue && j->n && n < JM) { l[n] = *j; l[n].t = (uint8_t)s; n++; }
    return n;
}
static int da_genera(const Dam *d, Jug *l)
{
    int n = 0;
    for (int s = 0; s < 64; s++)
        if (duenyo(d->c[s]) == d->turno) {
            Jug j;
            memset(&j, 0, sizeof j);
            j.f = (uint8_t)s;
            n = come(d, l, n, &j, s, d->c[s]);
        }
    if (n) {                                             /* obliga la que mas come; a igual numero, la que mas damas */
        int m = 0, k = 0;
        for (int i = 0; i < n; i++) if (l[i].n * 16 + l[i].damas > m) m = l[i].n * 16 + l[i].damas;
        for (int i = 0; i < n; i++) if (l[i].n * 16 + l[i].damas == m) l[k++] = l[i];
        return k;
    }
    for (int s = 0; s < 64; s++) {
        const int q = d->c[s];
        if (duenyo(q) != d->turno) continue;
        for (int i = 0; i < 4; i++) {
            const int dx = i & 1 ? 1 : -1, dy = i & 2 ? 1 : -1;
            if ((q & 3) == 1 && dy != (q >> 2 ? 1 : -1)) continue;
            for (int x = s % 8 + dx, y = s / 8 + dy; x >= 0 && y >= 0 && x < 8 && y < 8 && !d->c[y * 8 + x] && n < JM; x += dx, y += dy) {
                memset(&l[n], 0, sizeof l[n]);
                l[n].f = (uint8_t)s;
                l[n++].t = (uint8_t)(y * 8 + x);
                if ((q & 3) == 1) break;
            }
        }
    }
    return n;
}
static void da_juega(Dam *d, const Jug *j)
{
    const uint8_t q = d->c[j->f];
    d->c[j->f] = 0;
    for (int i = 0; i < j->n; i++) d->c[j->com[i]] = 0;
    d->c[j->t] = (q & 3) == 1 && j->t / 8 == (q >> 2 ? 7 : 0) ? q + 1u : q;
    d->turno ^= 1u;
}
static int da_valor(const Dam *d)
{
    int v = 0;
    for (int s = 0; s < 64; s++) {
        const int q = d->c[s];
        if (!q) continue;
        const int a = q >> 2 ? s / 8 : 7 - s / 8, w = (q & 3) == 2 ? 330 : 100 + 3 * a + (s % 8 > 1 && s % 8 < 6 ? 3 : 0);
        v += q >> 2 ? -w : w;
    }
    return d->turno ? -v : v;
}
static int da_busca(const Dam *d, int prof, int a, int b, int capa)
{
    if (harto()) return 0;
    if (capa > 11 || !pila_j) return da_valor(d);
    Jug *const l = pila_j[capa];
    const int n = da_genera(d, l);
    if (!n) return -20000 + capa;
    if (prof <= 0 && !l[0].n) return da_valor(d);
    for (int i = 0; i < n; i++) {
        Dam e = *d;
        da_juega(&e, &l[i]);
        const int v = -da_busca(&e, prof - 1, -b, -a, capa + 1);
        if (corta) return 0;
        if (v > a) a = v;
        if (a >= b) break;
    }
    return a;
}
static void da_piensa(void)
{
    static const int PR[3] = { 1, 4, 9 };
    static Jug l[JM];
    const Dam d = da_ia;
    ia_empieza();
    const int n = da_genera(&d, l);
    if (!n) return;
    Jug mejor = l[J_rnd((uint32_t)n)];
    for (int p = 1; p <= PR[nivel] && !corta; p++) {
        int a = -30000;
        Jug m = mejor;
        for (int i = 0; i < n; i++) {
            Dam e = d;
            da_juega(&e, &l[i]);
            const int v = -da_busca(&e, p - 1, -30000, -a, 0) + (nivel ? 0 : (int)J_rnd(40));
            if (corta) break;
            if (v > a) { a = v; m = l[i]; }
        }
        if (!corta) mejor = m;
    }
    da_mejor = mejor;
}
static void da_casilla(int s)
{
    const int x = 6 + 30 * (s % 8), y = 28 + 30 * (s / 8), q = da.c[s];
    uint32_t c = (s / 8 + s % 8) & 1 ? 0xFF704828u : 0xFFC8B088u;
    if (s == da_uf || s == da_ut) c = 0xFF908030u;
    if (s == da_cog) c = 0xFF3878C0u;
    J_rect(x, y, 30, 30, c);
    if (q) {
        J_disco(x + 15, y + 15, 12, q >> 2 ? 0xFF181818u : BLANCO);
        if ((q & 3) == 2) J_disco(x + 15, y + 15, 6, AMAR);
    }
    for (uint32_t i = 0; i < da_n; i++) {
        if (da_cog < 0 && (J_dos || da.turno == 0) && da_leg[i].n && da_leg[i].f == s) J_marco(x + 1, y + 1, 28, 28, AMAR);
        if (da_leg[i].f == da_cog && da_leg[i].t == s) { J_rect(x + 11, y + 11, 8, 8, AMAR); break; }
    }
}
static void da_dibuja(void) { for (int s = 0; s < 64; s++) da_casilla(s); }
static void da_turno(void)
{
    da_n = (uint32_t)da_genera(&da, da_leg);
    da_dibuja();
    if (!da_n && J_dos) J_gana(!da.turno);
    else if (!da_n) {
        int k = 0;
        for (int s = 0; s < 64; s++) k += duenyo(da.c[s]) == 0;
        if (da.turno) J_pon((int32_t)(100u * (nivel + 1u)) + 5 * k);
        J_fin(da.turno, da.turno ? T("GANAS", "YOU WIN") : T("GANA LA RADIO", "RADIO WINS"));
    } else if (da_sin > 50u) J_fin(0, T("TABLAS", "DRAW"));
    else if (J_dos) { dice_t(da.turno); if (da_leg[0].n) J_centro(252, 226, 100, T("TIENES QUE COMER", "YOU MUST CAPTURE"), 2, AMAR); else J_rect(252, 96, 226, 24, NEGRO); }
    else if (da.turno) { dice(T("PENSANDO...", "THINKING..."), GRIS); da_ia = da; J_pide(); }
    else dice(da_leg[0].n ? T("TIENES QUE COMER", "YOU MUST CAPTURE") : T("TE TOCA", "YOUR MOVE"), VERDE);
}
static void da_ini(void)
{
    if (!pila_j) pila_j = ic_alloc(12u * sizeof *pila_j);
    memset(&da, 0, sizeof da);
    for (int s = 0; s < 64; s++) if ((s / 8 + s % 8) & 1) da.c[s] = s < 24 ? 5 : s >= 40 ? 1 : 0;
    da_cog = da_uf = da_ut = -1; da_sin = 0;
    J_limpia(NEGRO);
    b_nivel(100);
    da_turno();
}
static void da_aplica(const Jug *j)
{
    const Jug k = *j;
    da_sin = k.n || (da.c[k.f] & 3) == 1 ? 0u : da_sin + 1u;
    da_juega(&da, &k);
    da_cog = -1; da_uf = k.f; da_ut = k.t;
    beep(k.n ? 300 : 600, 50);
    da_turno();
}
static void da_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA || t_nivel(x, y, 100) || J_piensa || (da.turno && !J_dos) || !J_en(x, y, 6, 28, 240, 240)) return;
    const int s = (y - 28) / 30 * 8 + (x - 6) / 30;
    if (da_cog >= 0) for (uint32_t i = 0; i < da_n; i++) if (da_leg[i].f == da_cog && da_leg[i].t == s) { da_aplica(&da_leg[i]); return; }
    da_cog = -1;
    for (uint32_t i = 0; i < da_n; i++) if (da_leg[i].f == s) da_cog = s;
    da_dibuja();
}
static void da_paso(uint32_t dt) { (void)dt; if (J_lista()) { J_piensa = 0; da_aplica(&da_mejor); } }
static const Zona damas_z[2] = { { 6, 28, 30, 30, 30, 30, 8, 8, 0 }, { 262, 100, 206, 36, 0, 0, 1, 1, 0 } };
const Juego g_damas = { "DAMAS", "DRAUGHTS", da_ini, da_paso, da_toca, 0, da_piensa,
    "Reglas españolas.\nEs obligatorio comer, y comer lo máximo.\nLa dama se mueve por toda la diagonal.",
    "Spanish rules.\nYou must capture, and capture the most.\nA king moves along the whole diagonal.", 0, damas_z, 2, 0, 0, 0, 0,
    "`J1`, blancas. `J2`, negras.\nEs obligatorio comer, y comer lo máximo.", "`P1`, white. `P2`, black.\nYou must capture, and capture the most.", 0 };

/* ---- REVERSI: 1 quien juega (blancas), 2 la radio ---- */
static uint8_t rv[64], rv_ia[64];
static int rv_turno, rv_ult;
static volatile int rv_mejor;
static const int8_t DV[8] = { -9, -8, -7, -1, 1, 7, 8, 9 };
static int rv_pon(uint8_t *b, int s, int yo, int hazlo)  /* cuantas da la vuelta */
{
    int t = 0;
    if (b[s]) return 0;
    for (int i = 0; i < 8; i++) {
        const int dx = (DV[i] + 9) % 8 - 1;              /* -9 -1, -8 0, -7 1, -1 -1, 1 1, 7 -1, 8 0, 9 1 */
        int k = s, x = s % 8, n = 0;
        for (;;) {
            k += DV[i]; x += dx;
            if (x < 0 || x > 7 || k < 0 || k > 63 || !b[k]) { n = 0; break; }
            if (b[k] == yo) break;
            n++;
        }
        t += n;
        if (hazlo) for (k = s + DV[i]; n--; k += DV[i]) b[k] = (uint8_t)yo;
    }
    if (t && hazlo) b[s] = (uint8_t)yo;
    return t;
}
static int rv_hay(uint8_t *b, int yo) { int n = 0; for (int s = 0; s < 64; s++) n += rv_pon(b, s, yo, 0) > 0; return n; }
static int rv_valor(uint8_t *b, int yo)
{
    static const int8_t W[16] = { 100, -25, 10, 5, -25, -45, 1, 1, 10, 1, 3, 2, 5, 1, 2, 1 };
    int v = 0, n = 0, d = 0;
    for (int s = 0; s < 64; s++) {
        if (!b[s]) continue;
        const int x = s % 8 > 3 ? 7 - s % 8 : s % 8, y = s / 8 > 3 ? 7 - s / 8 : s / 8, g = b[s] == yo ? 1 : -1;
        v += g * W[y * 4 + x]; d += g; n++;
    }
    return n > 54 ? 10 * d + v / 4 : v + 6 * (rv_hay(b, yo) - rv_hay(b, 3 - yo));
}
static int rv_busca(const uint8_t *b0, int yo, int prof, int a, int b, int paso_)
{
    uint8_t t[64];
    int hay = 0;
    if (harto()) return 0;
    memcpy(t, b0, 64);
    if (prof <= 0) return rv_valor(t, yo);
    for (int s = 0; s < 64 && a < b; s++) {
        memcpy(t, b0, 64);
        if (!rv_pon(t, s, yo, 1)) continue;
        hay = 1;
        const int v = -rv_busca(t, 3 - yo, prof - 1, -b, -a, 0);
        if (corta) return 0;
        if (v > a) a = v;
    }
    if (hay) return a;
    if (!paso_) return -rv_busca(b0, 3 - yo, prof - 1, -b, -a, 1);
    int d = 0;
    for (int s = 0; s < 64; s++) d += b0[s] == yo ? 1 : b0[s] ? -1 : 0;
    return 1000 * d;
}
static void rv_piensa(void)
{
    static const int PR[3] = { 1, 3, 7 };
    uint8_t b[64], t[64];
    memcpy(b, rv_ia, 64);
    ia_empieza();
    int mejor = -1;
    for (int p = 1; p <= PR[nivel] && !corta; p++) {
        int a = -100000, m = -1;
        for (int s = 0; s < 64; s++) {
            memcpy(t, b, 64);
            if (!rv_pon(t, s, 2, 1)) continue;
            const int v = -rv_busca(t, 1, p - 1, -100000, -a, 0) + (nivel ? 0 : (int)J_rnd(30));
            if (corta) break;
            if (v > a) { a = v; m = s; }
        }
        if ((!corta || mejor < 0) && m >= 0) mejor = m;
    }
    if (mejor < 0) for (int s = 0; s < 64; s++) if (rv_pon(b, s, 2, 0)) mejor = s;
    rv_mejor = mejor;
}
static void rv_dibuja(void)
{
    int a = 0, b = 0;
    for (int s = 0; s < 64; s++) {
        const int x = 6 + 30 * (s % 8), y = 28 + 30 * (s / 8);
        a += rv[s] == 1; b += rv[s] == 2;
        J_rect(x, y, 29, 29, s == rv_ult ? 0xFF308848u : 0xFF206838u);
        if (rv[s]) J_disco(x + 14, y + 14, 12, rv[s] == 1 ? BLANCO : 0xFF101010u);
        else if ((rv_turno == 1 || (J_dos && rv_turno)) && rv_pon(rv, s, rv_turno, 0)) J_rect(x + 12, y + 12, 5, 5, AMAR);
    }
    J_rect(262, 160, 206, 60, NEGRO);
    J_disco(290, 176, 10, BLANCO); J_num(310, 168, a, 2, BLANCO);
    J_disco(290, 204, 10, 0xFF404040u); J_num(310, 196, b, 2, BLANCO);
    J_pon(a);
    if (J_dos) J_pts2 = b;
}
static void rv_sigue(void)
{
    if (!rv_hay(rv, rv_turno)) {
        rv_turno = 3 - rv_turno;
        if (!rv_hay(rv, rv_turno)) {
            rv_turno = 0;
            rv_dibuja();
            int a = 0, b = 0;
            for (int s = 0; s < 64; s++) { a += rv[s] == 1; b += rv[s] == 2; }
            if (J_dos) { J_gana(a == b ? 2 : a < b); return; }
            J_pon(a > b ? a + 64 * (int)nivel : 0);
            J_fin(a > b, a > b ? T("GANAS", "YOU WIN") : a < b ? T("GANA LA RADIO", "RADIO WINS") : T("EMPATE", "DRAW"));
            return;
        }
    }
    rv_dibuja();
    if (J_dos) dice_t(rv_turno - 1);
    else if (rv_turno == 2) { dice(T("PENSANDO...", "THINKING..."), GRIS); memcpy(rv_ia, rv, 64); J_pide(); }
    else dice(T("TE TOCA", "YOUR MOVE"), VERDE);
}
static void rv_ini(void)
{
    memset(rv, 0, 64);
    rv[27] = rv[36] = 1; rv[28] = rv[35] = 2;
    rv_turno = 1; rv_ult = -1;
    J_limpia(NEGRO);
    b_nivel(100);
    rv_sigue();
}
static void rv_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA || t_nivel(x, y, 100) || (J_dos ? !rv_turno : rv_turno != 1) || !J_en(x, y, 6, 28, 240, 240)) return;
    const int s = (y - 28) / 30 * 8 + (x - 6) / 30;
    if (!rv_pon(rv, s, rv_turno, 1)) return;
    rv_ult = s; rv_turno = 3 - rv_turno;
    beep(600, 50);
    rv_sigue();
}
static void rv_paso(uint32_t dt)
{
    (void)dt;
    if (!J_lista()) return;
    J_piensa = 0;
    if (rv_mejor >= 0) { rv_pon(rv, rv_mejor, 2, 1); rv_ult = rv_mejor; }
    rv_turno = 1;
    beep(400, 50);
    rv_sigue();
}
static const Zona reversi_z[2] = { { 6, 28, 30, 30, 30, 30, 8, 8, 0 }, { 262, 100, 206, 36, 0, 0, 1, 1, 0 } };
const Juego g_reversi = { "REVERSI", "REVERSI", rv_ini, rv_paso, rv_toca, 0, rv_piensa,
    "Pon una ficha blanca y encierra fichas negras.\nLas encerradas pasan a ser tuyas.\nLas esquinas no se pierden.",
    "Place a white disc and trap black discs.\nThe trapped discs become yours.\nYou cannot lose a corner.", 0, reversi_z, 2, 0, 0, 0, 0,
    "`J1`, blancas. `J2`, negras.\nEncierra fichas del otro.\nGana quien acaba con más.", "`P1`, white. `P2`, black.\nTrap the discs of the other player.\nThe most discs win.", 0 };

/* ---- CONECTA 4: 7 x 6 ---- */
static uint8_t c4[6][7], c4_ia[6][7];                    /* fila 0 abajo */
static int c4_turno, c4_n;
static volatile int c4_mejor;
static int c4_gana(uint8_t b[6][7], int f, int c)
{
    const int q = b[f][c];
    static const int8_t E[4][2] = { { 0, 1 }, { 1, 0 }, { 1, 1 }, { 1, -1 } };
    for (int i = 0; i < 4; i++) {
        int n = 1;
        for (int s = -1; s <= 1; s += 2)
            for (int k = 1; k < 4; k++) {
                const int y = f + s * k * E[i][0], x = c + s * k * E[i][1];
                if (x < 0 || y < 0 || x > 6 || y > 5 || b[y][x] != q) break;
                n++;
            }
        if (n > 3) return 1;
    }
    return 0;
}
static int c4_cae(uint8_t b[6][7], int c, int q) { for (int f = 0; f < 6; f++) if (!b[f][c]) { b[f][c] = (uint8_t)q; return f; } return -1; }
static int c4_valor(uint8_t b[6][7], int yo)             /* las lineas de cuatro que aun se pueden hacer */
{
    static const int8_t E[4][2] = { { 0, 1 }, { 1, 0 }, { 1, 1 }, { 1, -1 } }, W[4] = { 0, 1, 5, 20 };
    int v = 0;
    for (int f = 0; f < 6; f++) for (int c = 0; c < 7; c++) for (int i = 0; i < 4; i++) {
        const int f3 = f + 3 * E[i][0], g3 = c + 3 * E[i][1];
        if (f3 > 5 || g3 > 6 || g3 < 0) continue;
        int m = 0, o = 0;
        for (int k = 0; k < 4; k++) { const int q = b[f + k * E[i][0]][c + k * E[i][1]]; m += q == yo; o += q && q != yo; }
        if (!o && m < 4) v += W[m];
        if (!m && o < 4) v -= W[o];
    }
    return v;
}
static int c4_busca(uint8_t b[6][7], int yo, int prof, int a, int be, int n)
{
    static const uint8_t O[7] = { 3, 2, 4, 1, 5, 0, 6 };
    if (harto() || n >= 42) return 0;
    if (!prof) return c4_valor(b, yo);
    for (int i = 0; i < 7 && a < be; i++) {
        const int f = c4_cae(b, O[i], yo);
        if (f < 0) continue;
        const int v = c4_gana(b, f, O[i]) ? 10000 - n : -c4_busca(b, 3 - yo, prof - 1, -be, -a, n + 1);
        b[f][O[i]] = 0;
        if (v > a) a = v;
    }
    return a;
}
static void c4_piensa(void)
{
    static const int PR[3] = { 2, 5, 12 };
    uint8_t b[6][7];
    memcpy(b, c4_ia, sizeof b);
    int n = 0, mejor = -1;
    for (int f = 0; f < 6; f++) for (int c = 0; c < 7; c++) n += b[f][c] != 0;
    ia_empieza();
    for (int p = 1; p <= PR[nivel] && !corta; p++) {
        int a = -30000, m = -1;
        for (int i = 0; i < 7; i++) {
            const int c = (i + 3) % 7, f = c4_cae(b, c, 2);
            if (f < 0) continue;
            int v = c4_gana(b, f, c) ? 10000 : -c4_busca(b, 1, p - 1, -30000, -a, n + 1);
            b[f][c] = 0;
            if (corta) break;
            if (!nivel) v += (int)J_rnd(8);
            if (v > a) { a = v; m = c; }
        }
        if ((!corta || mejor < 0) && m >= 0) mejor = m;
    }
    if (mejor < 0) for (int c = 0; c < 7; c++) if (!b[5][c]) mejor = c;
    c4_mejor = mejor;
}
static void c4_ficha(int f, int c) { J_disco(6 + 34 * c + 17, 54 + 34 * (5 - f) + 17, 14, c4[f][c] == 1 ? AMAR : c4[f][c] == 2 ? ROJO : 0xFF101420u); }
static void c4_turno_(void)
{
    if (J_dos) dice_t(c4_turno - 1);
    else if (c4_turno == 2) { dice(T("PENSANDO...", "THINKING..."), GRIS); memcpy(c4_ia, c4, sizeof c4); J_pide(); }
    else dice(T("TE TOCA", "YOUR MOVE"), VERDE);
}
static void c4_ini(void)
{
    memset(c4, 0, sizeof c4);
    c4_n = 0;
    c4_turno = 1 + (int)J_rnd(2);
    J_limpia(NEGRO);
    J_rect(4, 52, 242, 208, 0xFF2040A0u);
    for (int f = 0; f < 6; f++) for (int c = 0; c < 7; c++) c4_ficha(f, c);
    b_nivel(100);
    c4_turno_();
}
static void c4_echa(int c)
{
    const int f = c4_cae(c4, c, c4_turno);
    if (f < 0) return;
    c4_ficha(f, c);
    beep(c4_turno == 1 ? 600 : 400, 60);
    if (c4_n > 40 || c4_gana(c4, f, c)) dice("", GRIS);
    if (J_dos && c4_gana(c4, f, c)) { J_gana(c4_turno - 1); return; }
    if (c4_gana(c4, f, c)) { if (c4_turno == 1) J_pon((int)(100 * (nivel + 1u)) + 42 - c4_n); J_fin(c4_turno == 1, c4_turno == 1 ? T("CUATRO EN RAYA", "FOUR IN A ROW") : T("GANA LA RADIO", "RADIO WINS")); return; }
    if (++c4_n > 41) { J_fin(0, T("EMPATE", "DRAW")); return; }
    c4_turno = 3 - c4_turno;
    c4_turno_();
}
static void c4_toca(int x, int y, int ev) { if (ev == EV_BAJA && !t_nivel(x, y, 100) && (J_dos || c4_turno == 1) && x >= 6 && x < 244) c4_echa((x - 6) / 34); }
static void c4_paso(uint32_t dt) { (void)dt; if (J_lista()) { J_piensa = 0; if (c4_mejor >= 0) c4_echa(c4_mejor); } }
static const Zona conecta_z[2] = { { 6, 54, 34, 204, 34, 0, 7, 1, 0 }, { 262, 100, 206, 36, 0, 0, 1, 1, 0 } };
const Juego g_conecta = { "4 EN RAYA", "4 IN A ROW", c4_ini, c4_paso, c4_toca, 0, c4_piensa,
    "Toca una columna y la ficha cae.\nPon cuatro seguidas.",
    "Touch a column to drop a disc.\nPut four in a row.", 0, conecta_z, 2, 0, 0, 0, 0,
    "`J1`, amarillas. `J2`, rojas.\nPon cuatro seguidas.", "`P1`, yellow. `P2`, red.\nPut four in a row.", 0 };

/* ---- TRES EN RAYA ---- */
static uint8_t tr[9];
static int tr_n, tr_g;                                   /* puestas; ganadas seguidas sin perder */
static uint32_t tr_ms;
static int tr_gana(const uint8_t *b)
{
    static const uint8_t L[8][3] = { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 }, { 0, 3, 6 }, { 1, 4, 7 }, { 2, 5, 8 }, { 0, 4, 8 }, { 2, 4, 6 } };
    for (int i = 0; i < 8; i++) if (b[L[i][0]] && b[L[i][0]] == b[L[i][1]] && b[L[i][0]] == b[L[i][2]]) return b[L[i][0]];
    return 0;
}
static int tr_busca(uint8_t *b, int yo, int n)           /* 1 gana yo, 0 empate, -1 pierde */
{
    int m = -2;
    if (tr_gana(b)) return -1;
    if (n > 8) return 0;
    for (int s = 0; s < 9 && m < 1; s++) if (!b[s]) { b[s] = (uint8_t)yo; const int v = -tr_busca(b, 3 - yo, n + 1); b[s] = 0; if (v > m) m = v; }
    return m;
}
static void tr_ficha(int s)
{
    const int x = 10 + 80 * (s % 3), y = 30 + 80 * (s / 3);
    J_rect(x, y, 76, 76, OSCURO);
    if (tr[s] == 1) for (int d = -2; d <= 2; d++) { ic_gfx_line(x + 14 + d, y + 14, x + 60 + d, y + 60, VERDE); ic_gfx_line(x + 60 + d, y + 14, x + 14 + d, y + 60, VERDE); }
    if (tr[s] == 2) { J_disco(x + 38, y + 38, 27, NARAN); J_disco(x + 38, y + 38, 20, OSCURO); }
}
static int tr_t;                                         /* de dos: 0 la X, 1 el circulo; empieza cada vez uno */
static void tr_mesa(void) { memset(tr, 0, 9); tr_n = 0; tr_ms = 0; for (int s = 0; s < 9; s++) tr_ficha(s); if (J_dos) { tr_t = (J_puntos + J_pts2 + tr_g++) & 1; dice_t(tr_t); return; } if (J_rnd(2)) tr_ms = J_ms + 400u; dice(T("TU ERES LA X", "YOU ARE X"), BLANCO); }
static void tr_ini(void) { J_limpia(NEGRO); tr_g = 0; b_nivel(100); if (J_dos) { tr_mesa(); return; } J_txt(262, 160, T("EL MARCADOR SUBE CON CADA", "SCORE GOES UP WITH EACH"), 1, GRIS); J_txt(262, 172, T("VICTORIA; SE ACABA AL PERDER", "WIN; IT ENDS WHEN YOU LOSE"), 1, GRIS); tr_mesa(); }
static uint32_t tr_otra;
static int tr_mira(void)
{
    const int g = tr_gana(tr);
    if (!g && tr_n < 9) return 0;
    if (J_dos) {
        J_jug = g == 2; if (g) J_suma(1); J_jug = 0;
        if (J_puntos > 2 || J_pts2 > 2) { J_gana(g - 1); return 1; }
        if (g) bien();
        dice(!g ? T("EMPATE", "DRAW") : g == 2 ? T("PUNTO J2", "POINT: P2") : T("PUNTO J1", "POINT: P1"), g ? J_col(g - 1) : AMAR);
        tr_otra = (J_ms + 1200u) | 1u;
        return 1;
    }
    if (g == 2) { J_fin(0, T("GANA LA RADIO", "RADIO WINS")); return 1; }
    if (g == 1) { J_suma(1 + (int)nivel * 2); bien(); }
    dice(g ? T("GANAS", "YOU WIN") : T("EMPATE", "DRAW"), g ? VERDE : AMAR);
    tr_otra = J_ms + 1200u;
    if (!tr_otra) tr_otra = 1;
    return 1;
}
static void tr_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA || t_nivel(x, y, 100) || tr_ms || tr_otra || !J_en(x, y, 10, 30, 240, 240)) return;
    const int s = (y - 30) / 80 * 3 + (x - 10) / 80;
    if (tr[s]) return;
    tr[s] = (uint8_t)(1 + (J_dos ? tr_t : 0)); tr_n++;
    tr_ficha(s);
    beep(tr[s] == 1 ? 600 : 400, 50);
    if (J_dos) { if (!tr_mira()) { tr_t ^= 1; dice_t(tr_t); } return; }
    if (!tr_mira()) tr_ms = J_ms + 450u;
}
static void tr_paso(uint32_t dt)
{
    (void)dt;
    if (tr_otra) { if ((int32_t)(J_ms - tr_otra) >= 0) { tr_otra = 0; tr_mesa(); } return; }
    if (!tr_ms || (int32_t)(J_ms - tr_ms) < 0) return;
    tr_ms = 0;
    int m = -2, c = 0;
    const int al = J_rnd(100) < (nivel == 0 ? 60u : nivel == 1 ? 25u : 6u), o = (int)J_rnd(9);      /* a veces se despista: si no, no se le ganaria nunca */
    for (int k = 0; k < 9; k++) {
        const int s = (k + o) % 9;
        if (tr[s]) continue;
        tr[s] = 2;
        const int v = al ? 0 : -tr_busca(tr, 1, tr_n + 1);
        tr[s] = 0;
        if (v > m) { m = v; c = s; }
    }
    tr[c] = 2; tr_n++;
    tr_ficha(c);
    beep(400, 50);
    tr_mira();
}
static void tr_ini2(void) { tr_otra = 0; tr_ini(); }
static const Zona raya_z[2] = { { 10, 30, 80, 80, 80, 80, 3, 3, 0 }, { 262, 100, 206, 36, 0, 0, 1, 1, 0 } };
const Juego g_raya = { "TRES EN RAYA", "TIC-TAC-TOE", tr_ini2, tr_paso, tr_toca, 0, 0,
    "Pon tres seguidas.\nCada victoria suma un punto.\nSi pierdes una partida, se acaba.",
    "Put three in a row.\nEach win is one point.\nOne defeat ends the game.", 0, raya_z, 2, 0, 0, 0, 0,
    "`J1`, la X. `J2`, el círculo.\nGana quien llega antes a tres victorias.", "`P1`, the X. `P2`, the circle.\nThe first to win three times wins.", 0 };

/* ---- HUNDIR LA FLOTA: 10 x 10 ---- */
static uint8_t mar[2][10][10];                           /* 0 agua, 1-5 barco; +16 disparado. 0: la de la radio */
static uint8_t queda_[2][6];
static int fl_tiros, fl_pon, fl_turno;
static uint32_t fl_ms;
static const uint8_t ESL[6] = { 0, 5, 4, 3, 3, 2 };
static void fl_coloca(int l)
{
    memset(mar[l], 0, 100);
    for (int b = 1; b < 6; b++) {
        queda_[l][b] = ESL[b];
        for (;;) {
            const int h = (int)J_rnd(2), x = (int)J_rnd(h ? 11u - ESL[b] : 10u), y = (int)J_rnd(h ? 10u : 11u - ESL[b]);
            int ok = 1;
            for (int j = -1; j <= (h ? 1 : ESL[b]); j++) for (int i = -1; i <= (h ? ESL[b] : 1); i++)      /* sin tocarse */
                if (x + i >= 0 && x + i < 10 && y + j >= 0 && y + j < 10 && mar[l][y + j][x + i]) ok = 0;
            if (!ok) continue;
            for (int k = 0; k < ESL[b]; k++) mar[l][y + (h ? 0 : k)][x + (h ? k : 0)] = (uint8_t)b;
            break;
        }
    }
}
static void fl_celda(int l, int y, int x)
{
    const int q = mar[l][y][x], b = q & 15, px = (l ? 254 : 6) + 22 * x, py = 44 + 22 * y;
    uint32_t c = 0xFF184880u;
    if (q & 16) c = !b ? 0xFF6888A8u : queda_[l][b] ? NARAN : ROJO;
    else if (l && b && !J_dos) c = 0xFFA0A8B0u;          /* de dos no se ve ninguna */
    J_rect(px, py, 21, 21, c);
    if (q & 16 && !b) J_rect(px + 8, py + 8, 5, 5, BLANCO);
}
static void fl_mar(int l) { for (int y = 0; y < 10; y++) for (int x = 0; x < 10; x++) fl_celda(l, y, x); }
static void fl_cab(void)
{
    J_rect(0, Y0, 480, 18, NEGRO);
    if (J_dos) {
        J_turno = fl_turno;
        J_txt(8, 29, T("J1 DISPARA AQUI", "P1 SHOOTS HERE"), 1, fl_turno ? GRIS : J_col(0));
        J_txt(256, 29, T("J2 DISPARA AQUI", "P2 SHOOTS HERE"), 1, fl_turno ? J_col(1) : GRIS);
        return;
    }
    J_txt(8, 29, T("ENEMIGO: DISPARA AQUI", "ENEMY: SHOOT HERE"), 1, fl_turno ? GRIS : VERDE);
    J_txt(256, 29, fl_pon ? T("LA TUYA: TOCA PARA RECOLOCAR", "YOURS: TOUCH TO REARRANGE") : T("LA TUYA", "YOURS"), 1, GRIS);
}
static void fl_ini_(void) { J_limpia(NEGRO); fl_coloca(0); fl_coloca(1); fl_tiros = 0; fl_pon = 1; fl_turno = 0; fl_mar(0); fl_mar(1); fl_cab(); }
static int fl_dispara(int l, int x, int y)               /* 1: tocado */
{
    const int b = mar[l][y][x] & 15;
    mar[l][y][x] |= 16;
    if (b && !--queda_[l][b]) { fl_mar(l); pum(); }
    else { fl_celda(l, y, x); if (b) Son_Nota1(1500, 120, SON_RUIDO); else beep(180, 90); }
    int n = 0;
    for (int i = 1; i < 6; i++) n += queda_[l][i];
    if (!n && J_dos) { J_gana(l); return b; }
    if (!n) { if (!l) J_pon(200 - fl_tiros); J_fin(!l, l ? T("FLOTA HUNDIDA", "YOUR FLEET SANK") : T("GANAS", "YOU WIN")); }
    return b;
}
static void fl_toca_(int x, int y, int ev)
{
    if (ev != EV_BAJA || (fl_turno && !J_dos) || y < 44 || y >= 264) return;
    if (J_dos) {                                         /* cada uno, a su mar; si da, repite */
        const int l = fl_turno, x0 = l ? 254 : 6;
        if (x < x0 || x >= x0 + 220) return;
        x = (x - x0) / 22; y = (y - 44) / 22;
        if (mar[l][y][x] & 16) return;
        if (!fl_dispara(l, x, y)) fl_turno = !l;
        if (!J_acabado()) fl_cab();
        return;
    }
    if (x >= 254) { if (fl_pon) { fl_coloca(1); fl_mar(1); } return; }
    if (x < 6 || x >= 226) return;
    x = (x - 6) / 22; y = (y - 44) / 22;
    if (mar[0][y][x] & 16) return;
    fl_pon = 0;
    fl_tiros++;
    if (!fl_dispara(0, x, y) && !J_acabado()) { fl_turno = 1; fl_ms = J_ms + 600u; }
    if (!J_acabado()) fl_cab();
}
static void fl_paso_(uint32_t dt)
{
    (void)dt;
    if (J_dos || !fl_turno || (int32_t)(J_ms - fl_ms) < 0) return;
    int bx = 0, by = 0, best = -1;
    for (int y = 0; y < 10; y++) for (int x = 0; x < 10; x++) {              /* por donde caben mas barcos, y al lado de lo tocado */
        if (mar[1][y][x] & 16) continue;
        int v = (int)J_rnd(4);
        for (int i = 0; i < 4; i++) {
            const int dx = i == 0 ? 1 : i == 1 ? -1 : 0, dy = i == 2 ? 1 : i == 3 ? -1 : 0;
            int k = 0;
            for (int n = 1; n < 5; n++) {
                const int a = x + n * dx, b = y + n * dy;
                if (a < 0 || b < 0 || a > 9 || b > 9) break;
                const int q = mar[1][b][a], t = q & 16 && q & 15;
                if (t && !queda_[1][q & 15] && n == 1) { v -= 100; break; }  /* junto a uno hundido no hay nada */
                if (q & 16 && !t) break;
                if (t && queda_[1][q & 15] && n == ++k) v += 40;
                v++;
            }
        }
        if (v > best || best < 0) { best = v; bx = x; by = y; }
    }
    if (fl_dispara(1, bx, by)) fl_ms = J_ms + 700u; else fl_turno = 0;
    if (!J_acabado()) fl_cab();
}
static const Zona flota_z2[2] = { { 6, 44, 21, 21, 22, 22, 10, 10, 0 }, { 254, 44, 21, 21, 22, 22, 10, 10, 0 } };
static const Zona flota_z[2] = { { 6, 44, 21, 21, 22, 22, 10, 10, 0 }, { 254, 44, 219, 219, 0, 0, 1, 1, 0 } };
const Juego g_flota = { "HUNDIR FLOTA", "BATTLESHIPS", fl_ini_, fl_paso_, fl_toca_, 0, 0,
    "Dispara en el mar de la izquierda.\nSi das a un barco, tiras otra vez.\nHay barcos de 5, 4, 3, 3 y 2. No se tocan.",
    "Shoot at the sea on the left.\nA hit gives you another shot.\nThe ships are 5, 4, 3, 3 and 2 long.\nThey do not touch.", 0, flota_z, 2, 0, 0, 0, 0,
    "`J1` dispara a la izquierda. `J2`, a la derecha.\nLos barcos no se ven: los pone la radio.\nSi das a uno, tiras otra vez.", "`P1` shoots on the left, `P2` on the right.\nThe ships are hidden. The radio places them.\nA hit gives you another shot.", flota_z2 };

/* ---- VEINTIUNA: fichas de mentira, diez manos ---- */
static uint8_t baraja[52];
static int bj_i, bj_yo[12], bj_el[12], bj_n, bj_m, bj_fich, bj_ap, bj_est, bj_mano;  /* est: 0 juega, 1 juega la radio, 2 entre manos */
static uint32_t bj_ms;
static int bj_suma(const int *c, int n) { int s = 0, a = 0; for (int i = 0; i < n; i++) { const int v = c[i] % 13; s += v == 0 ? 11 : v > 8 ? 10 : v + 1; a += v == 0; } while (s > 21 && a--) s -= 10; return s; }
static int bj_saca(void)
{
    if (bj_i > 51) bj_i = 0;
    if (!bj_i) for (uint32_t i = 51; i > 0; i--) { const uint32_t j = J_rnd(i + 1u); const uint8_t t = baraja[i]; baraja[i] = baraja[j]; baraja[j] = t; }
    return baraja[bj_i++];
}
static void bj_carta(int x, int y, int c)
{
    static const char *const V[13] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K" };
    ic_gfx_rrect((uint32_t)x, (uint32_t)y, 40, 56, 4, c < 0 ? 0xFF3050A0u : BLANCO, c < 0 ? 0xFF3050A0u : BLANCO, NEGRO);
    if (c < 0) return;
    const uint32_t k = c / 13 & 1 ? ROJO : NEGRO;
    J_centro(x, 40, y + 6, V[c % 13], 2, k);
    const int m = x + 20, n = y + 38;
    if (c / 13 == 1) { ic_gfx_tri(m - 8, n, m + 8, n, m, n - 11, k); ic_gfx_tri(m - 8, n, m + 8, n, m, n + 11, k); }
    else if (c / 13 == 3) { J_disco(m - 4, n - 4, 4, k); J_disco(m + 4, n - 4, 4, k); ic_gfx_tri(m - 8, n - 2, m + 8, n - 2, m, n + 10, k); }
    else { if (c / 13) { J_disco(m, n - 6, 4, k); J_disco(m - 5, n + 1, 4, k); J_disco(m + 5, n + 1, 4, k); } else { ic_gfx_tri(m - 9, n + 3, m + 9, n + 3, m, n - 11, k); } J_rect(m - 1, n, 3, 11, k); }
}
static void bj_dibuja(void)
{
    J_rect(0, Y0, 480, 190, 0xFF105028u);
    for (int i = 0; i < bj_m; i++) bj_carta(70 + 33 * i, 30, i == 1 && !bj_est ? -1 : bj_el[i]);
    for (int i = 0; i < bj_n; i++) bj_carta(70 + 33 * i, 150, bj_yo[i]);
    J_num(24, 50, bj_est ? bj_suma(bj_el, bj_m) : bj_suma(bj_el, 1), 2, BLANCO);
    J_num(24, 170, bj_suma(bj_yo, bj_n), 2, AMAR);
    J_txt(8, 30, T("RADIO", "RADIO"), 1, BLANCO); J_txt(8, 150, T("TU", "YOU"), 1, BLANCO);
    J_txt(8, 104, T("MANO", "HAND"), 1, BLANCO); J_num(40, 104, bj_mano, 1, BLANCO); J_txt(56, 104, "/ 10", 1, BLANCO);
    J_txt(100, 104, T("APUESTA", "BET"), 1, BLANCO); J_num(150, 104, bj_ap, 1, BLANCO);
    J_pon(bj_fich);
}
static void bj_reparte(void)
{
    bj_mano++;
    bj_n = bj_m = 0;
    bj_ap = bj_fich < 20 ? bj_fich : 20;
    for (int i = 0; i < 2; i++) { bj_yo[bj_n++] = bj_saca(); bj_el[bj_m++] = bj_saca(); }
    bj_est = 0;
    bj_dibuja();
    if (bj_suma(bj_yo, 2) == 21) { bj_est = 1; bj_ms = J_ms + 700u; }
}
static void bj_ini(void)
{
    for (int i = 0; i < 52; i++) baraja[i] = (uint8_t)i;
    bj_i = 0; bj_fich = 100; bj_mano = 0;
    J_limpia(0xFF105028u);
    J_boton(6, 220, 152, 46, T("CARTA", "HIT"), 0);
    J_boton(164, 220, 152, 46, T("ME PLANTO", "STAND"), 0);
    J_boton(322, 220, 152, 46, T("DOBLO", "DOUBLE"), 0);
    bj_reparte();
}
static void bj_cierra(int g, const char *t)              /* g: lo que se gana */
{
    bj_fich += g;
    bj_est = 2;
    bj_ms = J_ms + 1800u;
    bj_dibuja();
    J_centro(200, 270, 100, t, 2, g > 0 ? AMAR : BLANCO);
    if (g > 0) bien(); else if (g) mal_(); else beep(440, 100);
}
static void bj_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA || y < 216 || bj_est) return;
    if (x >= 160 && x < 320) { bj_est = 1; bj_ms = J_ms + 400u; bj_dibuja(); return; }
    if (x >= 320) { if (bj_n != 2 || bj_fich < 2 * bj_ap) { beep(200, 80); return; } bj_ap *= 2; }
    bj_yo[bj_n++] = bj_saca();
    beep(500, 30);
    bj_dibuja();
    if (bj_suma(bj_yo, bj_n) > 21) bj_cierra(-bj_ap, T("TE PASAS", "BUST"));
    else if (x >= 320 || bj_n > 10 || bj_suma(bj_yo, bj_n) == 21) { bj_est = 1; bj_ms = J_ms + 600u; }
}
static void bj_paso(uint32_t dt)
{
    (void)dt;
    if (!bj_est || (int32_t)(J_ms - bj_ms) < 0) return;
    if (bj_est == 2) {
        if (bj_fich <= 0) J_fin(0, T("SIN FICHAS", "NO CHIPS LEFT"));
        else if (bj_mano > 9) J_fin(bj_fich > 100, bj_fich > 100 ? T("SALES GANANDO", "YOU ARE AHEAD") : T("DIEZ MANOS", "TEN HANDS"));
        else bj_reparte();
        return;
    }
    const int a = bj_suma(bj_yo, bj_n), b = bj_suma(bj_el, bj_m), n21 = a == 21 && bj_n == 2;
    if (b < 17 && bj_m < 11 && !n21) { bj_el[bj_m++] = bj_saca(); bj_ms = J_ms + 600u; bj_dibuja(); beep(350, 30); return; }
    if (n21 && !(b == 21 && bj_m == 2)) bj_cierra(bj_ap * 3 / 2, T("VEINTIUNA", "BLACKJACK"));
    else if (b == 21 && bj_m == 2 && !n21) bj_cierra(-bj_ap, T("GANA LA RADIO", "RADIO WINS"));
    else if (b > 21) bj_cierra(bj_ap, T("LA RADIO SE PASA", "RADIO BUSTS"));
    else bj_cierra(a > b ? bj_ap : a < b ? -bj_ap : 0, a > b ? T("GANAS", "YOU WIN") : a < b ? T("GANA LA RADIO", "RADIO WINS") : T("EMPATE", "PUSH"));
}
static const Zona veintiuno_z[1] = { { 6, 220, 152, 46, 158, 0, 3, 1, 0 } };
const Juego g_veintiuno = { "VEINTIUNA", "TWENTY-ONE", bj_ini, bj_paso, bj_toca, 0, 0,
    "Suma 21 o acércate sin pasarte.\nSon diez manos.\nLa radio pide carta hasta 17.",
    "Reach 21, or get close without going over.\nThere are ten hands.\nThe radio draws to 17.", 0, veintiuno_z, 1, 0, 0 };
