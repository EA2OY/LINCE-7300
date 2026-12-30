/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ajedrez, con todas las reglas. El tablero, en 0x88 */
#include "juego.h"
#include <string.h>
enum { P = 1, N, A, R, D, K };                           /* las negras, con 8 mas */
typedef struct { uint8_t b[128]; uint8_t k[2], turno, enr, ep, medio; } Pos;       /* enr: 1 K blanca, 2 Q, 4 k, 8 q. ep 255: no hay */
static Pos p, juego, pensada;
#ifdef __arm__
static uint32_t *mv;                                     /* en el monton: la app va justa. Se pide una vez */
#else
static uint32_t mv[2400];
#endif
static int16_t *orden;                                   /* 2400, tras las jugadas */
static const int8_t DN[8] = { 33, 31, 18, 14, -33, -31, -18, -14 }, DK[8] = { 1, -1, 16, -16, 17, 15, -17, -15 };
#define MV(f, t, c, x) ((uint32_t)(f) | (uint32_t)(t) << 8 | (uint32_t)(c) << 16 | (uint32_t)(x) << 24)   /* x: 1 al paso, 2 enroque, 3 dama */

static int atacada(const int s, const int por)           /* por: 0 blancas, 1 negras. Las blancas suben: +16 */
{
    const int c = por * 8, d = por ? 16 : -16;
    for (int i = -1; i <= 1; i += 2)
        if (!((s + d + i) & 0x88) && p.b[s + d + i] == (P | c)) return 1;
    for (int i = 0; i < 8; i++) {
        if (!((s + DN[i]) & 0x88) && p.b[s + DN[i]] == (N | c)) return 1;
        int t = s + DK[i];
        if (!(t & 0x88) && p.b[t] == (K | c)) return 1;
        for (; !(t & 0x88); t += DK[i])
            if (p.b[t]) {
                if (p.b[t] == (D | c) || p.b[t] == ((i < 4 ? R : A) | c)) return 1;
                break;
            }
    }
    return 0;
}
static int genera(int n, const int solo)                 /* solo: capturas y coronaciones */
{
    const int yo = p.turno, c = yo * 8;
    for (int s = 0; s < 120; s++) {
        if (s & 0x88) { s += 7; continue; }
        const int q = p.b[s];
        if (!q || (q & 8) != c) continue;
        const int t = q & 7;
        if (t == P) {
            const int d = yo ? -16 : 16, fin = yo ? 0 : 7;
            int u = s + d;
            if (!(u & 0x88) && !p.b[u]) {
                if (u >> 4 == fin) mv[n++] = MV(s, u, 0, 3);
                else if (!solo) {
                    mv[n++] = MV(s, u, 0, 0);
                    if (s >> 4 == (yo ? 6 : 1) && !p.b[u + d]) mv[n++] = MV(s, u + d, 0, 0);
                }
            }
            for (int i = -1; i <= 1; i += 2) {
                u = s + d + i;
                if (u & 0x88) continue;
                if (p.b[u] && (p.b[u] & 8) != c) mv[n++] = MV(s, u, p.b[u], u >> 4 == fin ? 3 : 0);
                else if (u == p.ep) mv[n++] = MV(s, u, P | (c ^ 8), 1);
            }
        } else if (t == N || t == K) {
            for (int i = 0; i < 8; i++) {
                const int u = s + (t == N ? DN : DK)[i];
                if (!(u & 0x88) && (p.b[u] ? (p.b[u] & 8) != c : !solo)) mv[n++] = MV(s, u, p.b[u], 0);
            }
            if (t == K && !solo && p.enr >> 2 * yo & 3 && !atacada(s, !yo)) {
                if (p.enr >> 2 * yo & 1 && !p.b[s + 1] && !p.b[s + 2] && !atacada(s + 1, !yo)) mv[n++] = MV(s, s + 2, 0, 2);
                if (p.enr >> 2 * yo & 2 && !p.b[s - 1] && !p.b[s - 2] && !p.b[s - 3] && !atacada(s - 1, !yo)) mv[n++] = MV(s, s - 2, 0, 2);
            }
        } else {
            for (int i = t == A ? 4 : 0; i < (t == R ? 4 : 8); i++)
                for (int u = s + DK[i]; !(u & 0x88); u += DK[i]) {
                    if (p.b[u] ? (p.b[u] & 8) != c : !solo) mv[n++] = MV(s, u, p.b[u], 0);
                    if (p.b[u]) break;
                }
        }
    }
    return n;
}
typedef struct { uint8_t enr, ep, medio; } Antes;
static uint8_t quita_enr(int s) { return s == 0 ? 2 : s == 4 ? 3 : s == 7 ? 1 : s == 0x70 ? 8 : s == 0x74 ? 12 : s == 0x77 ? 4 : 0; }
static int juega(const uint32_t m, Antes *u)             /* 0: deja al rey en jaque; hay que deshacer igual */
{
    const int f = m & 255, t = m >> 8 & 255, x = (int)(m >> 24), yo = p.turno, q = p.b[f];
    u->enr = p.enr; u->ep = p.ep; u->medio = p.medio;
    p.medio = (uint8_t)(m >> 16 & 255 || (q & 7) == P ? 0 : p.medio < 250 ? p.medio + 1 : 250);
    p.b[t] = (uint8_t)(x == 3 ? D | yo * 8 : q);
    p.b[f] = 0;
    if (x == 1) p.b[t + (yo ? 16 : -16)] = 0;
    if (x == 2) { const int r = t > f ? f + 3 : f - 4, v = t > f ? f + 1 : f - 1; p.b[v] = p.b[r]; p.b[r] = 0; }
    if ((q & 7) == K) p.k[yo] = (uint8_t)t;
    p.enr &= (uint8_t)~(quita_enr(f) | quita_enr(t));
    p.ep = (uint8_t)((q & 7) == P && (t - f == 32 || f - t == 32) ? (f + t) / 2 : 255);
    p.turno ^= 1;
    return !atacada(p.k[yo], !yo);
}
static void deshaz(const uint32_t m, const Antes *u)
{
    const int f = m & 255, t = m >> 8 & 255, x = (int)(m >> 24);
    p.turno ^= 1;
    const int yo = p.turno;
    p.b[f] = (uint8_t)(x == 3 ? P | yo * 8 : p.b[t]);
    p.b[t] = (uint8_t)(x == 1 ? 0 : m >> 16 & 255);
    if (x == 1) p.b[t + (yo ? 16 : -16)] = (uint8_t)(m >> 16 & 255);
    if (x == 2) { const int r = t > f ? f + 3 : f - 4, v = t > f ? f + 1 : f - 1; p.b[r] = p.b[v]; p.b[v] = 0; }
    if ((p.b[f] & 7) == K) p.k[yo] = (uint8_t)f;
    p.enr = u->enr; p.ep = u->ep; p.medio = u->medio;
}

/* ---- valorar y buscar ---- */
static const int16_t VAL[8] = { 0, 100, 320, 330, 500, 900, 0, 0 };
static int valora(void)                                  /* a favor de quien mueve */
{
    static const int8_t CEN[8] = { 0, 1, 2, 3, 3, 2, 1, 0 };
    int v = 0, mat = 0;
    for (int s = 0; s < 120; s++) {
        if (s & 0x88) { s += 7; continue; }
        const int q = p.b[s];
        if (!q) continue;
        const int neg = q >> 3, col = s & 7, fila = neg ? 7 - (s >> 4) : s >> 4, c = CEN[col] + CEN[s >> 4];
        int w = VAL[q & 7];
        switch (q & 7) {
        case P: w += fila * fila * 2 + (col > 1 && col < 6 && fila > 1 && fila < 5 ? 6 * CEN[col] : 0); break;
        case N: w += 9 * c - 30; break;
        case A: w += 5 * c - 10; break;
        case R: w += (fila == 6 ? 20 : 0) + 3 * CEN[col]; break;
        case D: w += 2 * c; break;
        }
        if ((q & 7) > P && (q & 7) < K) mat += VAL[q & 7];
        v += neg ? -w : w;
    }
    for (int i = 0; i < 2; i++) {                        /* el rey: escondido al principio, al centro al final */
        const int s = p.k[i], f = i ? 7 - (s >> 4) : s >> 4, c = CEN[s & 7] + CEN[s >> 4], w = mat > 2600 ? -12 * f - ((s & 7) > 2 && (s & 7) < 6 ? 25 : 0) : 8 * c;
        v += i ? -w : w;
    }
    return p.turno ? -v : v;
}
static uint32_t nodos;
static int cortado;
static uint32_t limite, desde;
static int16_t puntua(const uint32_t m)
{
    const int c = m >> 16 & 7;
    return (int16_t)((c ? 1000 + VAL[c] - (p.b[m & 255] & 7) * 10 : 0) + (m >> 24 == 3 ? 900 : 0));
}
static void elige(int i, int n)                          /* la mejor de las que quedan, delante */
{
    int b = i;
    for (int j = i + 1; j < n; j++) if (orden[j] > orden[b]) b = j;
    const uint32_t m = mv[i]; mv[i] = mv[b]; mv[b] = m;
    const int16_t o = orden[i]; orden[i] = orden[b]; orden[b] = o;
}
static int busca(int prof, int a, int b, int n0, int capa)
{
    if (!(++nodos & 15u) && !cortado && (J_corta() || J_ms - desde > limite)) cortado = 1;
    if (cortado) return 0;
    const int yo = p.turno, jaque = atacada(p.k[yo], !yo);
    if (jaque && capa < 14) prof++;
    const int solo = prof <= 0;
    if (n0 > 2100 || capa > 24) return valora();
    if (p.medio >= 100) return 0;
    if (solo) {
        const int v = valora();
        if (v >= b) return v;
        if (v > a) a = v;
    }
    const int n = genera(n0, solo);
    int hay = 0;
    for (int i = n0; i < n; i++) orden[i] = puntua(mv[i]);
    for (int i = n0; i < n; i++) {
        Antes u;
        elige(i, n);
        const uint32_t m = mv[i];
        if (juega(m, &u)) {
            hay = 1;
            const int v = -busca(prof - 1, -b, -a, n, capa + 1);
            if (v > a) a = v;
        }
        deshaz(m, &u);
        if (cortado) return 0;
        if (a >= b) return a;
    }
    if (!hay && !solo) return jaque ? -30000 + capa : 0;
    return a;
}
static uint32_t nivel = 1, elegida, humano;
uint32_t aj_prof;                                        /* para las pruebas */
static void piensa(void)
{
    memcpy(&p, &pensada, sizeof p);
    static const uint32_t MS[3] = { 600, 2500, 9000 };
    static const int PR[3] = { 1, 3, 8 };
    desde = J_ms; limite = MS[nivel]; cortado = 0; nodos = 0;
    int n = genera(0, 0), k = 0;
    for (int i = 0; i < n; i++) {                        /* solo las legales */
        Antes u;
        const uint32_t m = mv[i];
        if (juega(m, &u)) mv[k++] = m;
        deshaz(m, &u);
    }
    n = k;
    if (!n) return;
    for (int i = n - 1; i > 0; i--) { const int j = (int)J_rnd((uint32_t)i + 1u); const uint32_t m = mv[i]; mv[i] = mv[j]; mv[j] = m; }
    uint32_t mejor = mv[0];
    for (int d = 1; d <= PR[nivel] && !cortado; d++) {
        int a = -32000;
        uint32_t m1 = mv[0];
        for (int i = 0; i < n; i++) {
            Antes u;
            const uint32_t m = mv[i];
            juega(m, &u);
            int v = -busca(d - 1, -32000, -a, n, 1);
            deshaz(m, &u);
            if (cortado) break;
            if (!nivel) v += (int)J_rnd(60);             /* facil: a veces se equivoca */
            if (v > a) { a = v; m1 = m; for (int j = i; j > 0; j--) mv[j] = mv[j - 1]; mv[0] = m; }
        }
        if (a > -32000) mejor = m1;                      /* la primera que se mira es la mejor de antes: a medias tambien vale */
        if (!cortado) aj_prof = (uint32_t)d;
        if (a > 29000 || a < -29000) break;
    }
    elegida = mejor;
}

/* ---- pantalla ---- */
#define TX 6
#define TY 28
#define TC 30
static const uint16_t FIG[7][13] = { { 0 },
    { 0, 0x0780, 0x0FC0, 0x0FC0, 0x0780, 0x0300, 0x0780, 0x0780, 0x0FC0, 0x1FE0, 0x3FF0, 0x3FF0, 0 },
    { 0x0480, 0x0FC0, 0x1FE0, 0x37F0, 0x7FF0, 0x7FF8, 0x79F8, 0x03F8, 0x07F0, 0x0FF0, 0x1FF0, 0x3FF0, 0x3FF0 },
    { 0x0300, 0x0780, 0x0FC0, 0x0CC0, 0x0CC0, 0x0FC0, 0x0780, 0x0300, 0x0780, 0x0FC0, 0x1FE0, 0x3FF0, 0x7FF8 },
    { 0x6798, 0x6798, 0x7FF8, 0x3FF0, 0x1FE0, 0x1FE0, 0x1FE0, 0x1FE0, 0x1FE0, 0x1FE0, 0x3FF0, 0x7FF8, 0x7FF8 },
    { 0x4308, 0x6318, 0x6798, 0x77B8, 0x7FF8, 0x3FF0, 0x3FF0, 0x1FE0, 0x0FC0, 0x0FC0, 0x1FE0, 0x3FF0, 0x3FF0 },
    { 0x0300, 0x0FC0, 0x0300, 0x0780, 0x3CF0, 0x7FF8, 0x7FF8, 0x7FF8, 0x3FF0, 0x1FE0, 0x1FE0, 0x3FF0, 0x3FF0 } };
static int cogida, ult_f, ult_t;                         /* -1: ninguna */
static uint32_t legales[220], n_leg, jugadas;
static struct { Pos p; } *hist;                          /* 24, con mv */
#define LADO (J_dos ? 0u : humano)                       /* desde donde se mira; de dos, las blancas abajo */
#define MIO (J_dos ? juego.turno : humano)               /* quien puede tocar */
static uint32_t n_hist, repes[128], n_rep;
static void casilla(int s)
{
    const int f = s >> 4, c = s & 7, x = TX + TC * (LADO ? 7 - c : c), y = TY + TC * (LADO ? f : 7 - f), q = juego.b[s];
    uint32_t col = (f + c) & 1 ? 0xFF789860u : 0xFF486838u;
    if (s == ult_f || s == ult_t) col = 0xFF8A8430u;
    if (s == cogida) col = 0xFF3878C0u;
    J_rect(x, y, TC, TC, col);
    if (q) J_dibujo(x + 1, y + 2, FIG[q & 7], 13, 2, q & 8 ? 0xFF101010u : BLANCO);
    if (cogida >= 0)
        for (uint32_t i = 0; i < n_leg; i++)
            if ((int)(legales[i] & 255) == cogida && (int)(legales[i] >> 8 & 255) == s) { J_rect(x + 11, y + 11, 8, 8, AMAR); break; }
}
static void tablero(void) { for (int s = 0; s < 120; s++) if (!(s & 0x88)) casilla(s); }
static void dice(const char *a, uint32_t c) { J_rect(252, 30, 226, 44, NEGRO); J_centro(252, 226, 40, a, 2, c); }
static void mira_legales(void)                           /* en el dibujo: el hilo esta parado */
{
    memcpy(&p, &juego, sizeof p);
    const int n = genera(0, 0);
    n_leg = 0;
    for (int i = 0; i < n && n_leg < 220u; i++) {
        Antes u;
        const uint32_t m = mv[i];
        if (juega(m, &u)) legales[n_leg++] = m;
        deshaz(m, &u);
    }
}
static uint32_t huella(void)
{
    uint32_t h = 2166136261u ^ juego.turno ^ (uint32_t)juego.enr << 4 ^ (uint32_t)juego.ep << 8;
    for (int s = 0; s < 120; s++) if (!(s & 0x88)) h = (h ^ juego.b[s]) * 16777619u;
    return h;
}
static int pocas(void)                                   /* rey contra rey, con un caballo o alfil como mucho */
{
    int n = 0;
    for (int s = 0; s < 120; s++) {
        if (s & 0x88) continue;
        const int t = juego.b[s] & 7;
        if (t == P || t == R || t == D) return 0;
        n += t == N || t == A;
    }
    return n < 2;
}
static void turno_(void)
{
    mira_legales();
    memcpy(&p, &juego, sizeof p);
    const int jaque = atacada(juego.k[juego.turno], !juego.turno);
    const uint32_t h = huella();
    uint32_t r = 0;
    for (uint32_t i = 0; i < n_rep; i++) r += repes[i] == h;
    if (!juego.medio) n_rep = 0;
    if (n_rep < 128u) repes[n_rep++] = h;
    if (!n_leg) {
        if (J_dos) J_gana(jaque ? !juego.turno : 2);
        else if (jaque && juego.turno != humano) { J_pon((int32_t)(100u * (nivel + 1u) + (jugadas < 60u ? 60u - jugadas : 0u))); J_fin(1, T("JAQUE MATE", "CHECKMATE")); }
        else J_fin(0, jaque ? T("TE DAN MATE", "YOU ARE MATED") : T("TABLAS: AHOGADO", "STALEMATE"));
        return;
    }
    if (r >= 2u || juego.medio >= 100 || pocas()) { J_fin(0, T("TABLAS", "DRAW")); return; }
    if (J_dos) {
        dice(J_tur(juego.turno), J_col(juego.turno));
        if (jaque) J_centro(252, 226, 60, T("JAQUE", "CHECK"), 1, NARAN);
    } else if (juego.turno == humano)
        dice(jaque ? T("JAQUE: TE TOCA", "CHECK: YOU PLAY") : T("TE TOCA", "YOUR MOVE"), jaque ? NARAN : VERDE);
    else {
        dice(T("PENSANDO...", "THINKING..."), GRIS);
        memcpy(&pensada, &juego, sizeof pensada);
        J_pide();
    }
}
static void aplica(uint32_t m)
{
    Antes u;
    memcpy(&p, &juego, sizeof p);
    if ((J_dos || p.turno == humano) && hist) {
        if (n_hist == 24u) { memmove(&hist[0], &hist[1], 23u * sizeof hist[0]); n_hist--; }
        hist[n_hist++].p = juego;
        jugadas++;
    }
    juega(m, &u);
    memcpy(&juego, &p, sizeof p);
    ult_f = m & 255; ult_t = m >> 8 & 255; cogida = -1;
    tablero();
    beep(m >> 16 & 255 ? 300 : 600, 50);
    turno_();
}
static void botones(void)
{
    static const char *const E[3] = { "NIVEL: FACIL", "NIVEL: MEDIO", "NIVEL: ALTO" }, *const I[3] = { "LEVEL: EASY", "LEVEL: MEDIUM", "LEVEL: HARD" };
    if (!J_dos) J_boton(262, 100, 206, 36, T(E[nivel], I[nivel]), 0);
    if (!J_dos) J_boton(262, 142, 206, 36, humano ? T("JUGAR BLANCAS", "PLAY WHITE") : T("JUGAR NEGRAS", "PLAY BLACK"), 0);
    J_boton(262, 184, 206, 36, T("DESHACER", "UNDO"), 0);
}
static void ini(void)
{
    static const uint8_t F[8] = { R, N, A, D, K, A, N, R };
#ifdef __arm__
    if (!mv && (mv = ic_alloc(2400u * (sizeof *mv + sizeof *orden)))) orden = (int16_t *)(void *)(mv + 2400);
    if (!hist) hist = ic_alloc(24u * sizeof *hist);
    if (!mv) { J_limpia(NEGRO); return; }
#endif
    memset(&juego, 0, sizeof juego);
    for (int i = 0; i < 8; i++) { juego.b[i] = F[i]; juego.b[16 + i] = P; juego.b[0x60 + i] = P | 8; juego.b[0x70 + i] = (uint8_t)(F[i] | 8); }
    juego.k[0] = 4; juego.k[1] = 0x74; juego.enr = 15; juego.ep = 255;
    cogida = ult_f = ult_t = -1;
    n_hist = n_rep = jugadas = 0;
    J_limpia(NEGRO);
    n_leg = 0;
    tablero();
    botones();
    turno_();
}
static void toca(int x, int y, int ev)
{
    if (ev != EV_BAJA) return;
    if (x >= 262) {
        if (J_dos && y < 184) return;
        if (y >= 100 && y < 136) { nivel = (nivel + 1u) % 3u; botones(); }
        else if (y >= 142 && y < 178) { humano ^= 1u; J_otra(); }
        else if (y >= 184 && y < 220 && n_hist && !J_piensa) {
            juego = hist[--n_hist].p;
            cogida = ult_f = ult_t = -1;
            if (n_rep > 1u) n_rep -= 2u; else n_rep = 0;
            tablero();
            turno_();
        }
        return;
    }
    if (J_piensa || juego.turno != MIO || x < TX || y < TY || x >= TX + 8 * TC || y >= TY + 8 * TC) return;
    int c = (x - TX) / TC, f = 7 - (y - TY) / TC;
    if (LADO) { c = 7 - c; f = 7 - f; }
    const int s = f * 16 + c;
    if (cogida >= 0)
        for (uint32_t i = 0; i < n_leg; i++)
            if ((int)(legales[i] & 255) == cogida && (int)(legales[i] >> 8 & 255) == s) { aplica(legales[i]); return; }
    cogida = juego.b[s] && juego.b[s] >> 3 == (int)MIO && s != cogida ? s : -1;
    tablero();
}
static void paso(uint32_t dt)
{
    (void)dt;
    if (!J_lista()) return;
    J_piensa = 0;
    aplica(elegida);
}
static const Zona ajedrez_z[2] = { { TX, TY, TC, TC, TC, TC, 8, 8, 0 }, { 262, 100, 206, 36, 0, 42, 1, 3, 0 } };
const Juego g_ajedrez = { "AJEDREZ", "CHESS", ini, paso, toca, 0, piensa,
    "Toca una pieza. Las jugadas posibles salen en amarillo.\nToca la casilla de destino.",
    "Touch a piece. The legal moves are yellow.\nTouch the square where it goes.", 0, ajedrez_z, 2, 0, 0, 0, 0,
    "`J1`, blancas. `J2`, negras.\n`DESHACER`, con el dedo: vuelve una jugada.", "`P1`, white. `P2`, black.\n`UNDO`, by touch: takes one move back.", 0 };

#ifdef PRUEBA_AJEDREZ                                    /* tests/prueba_ajedrez.c: contar jugadas y comparar con las conocidas */
void aj_pon(const char *fen)
{
    memset(&p, 0, sizeof p);
    int s = 0x70;
    for (; *fen != ' '; fen++) {
        if (*fen == '/') s -= 24;
        else if (*fen < '9') s += *fen - '0';
        else { static const char L[] = " PNBRQK"; const int neg = *fen > 'Z', t = (int)(strchr(L, *fen & ~32) - L); p.b[s] = (uint8_t)(t | neg * 8); if (t == K) p.k[neg] = (uint8_t)s; s++; }
    }
    p.turno = fen[1] == 'b';
    for (fen += 3; *fen != ' '; fen++) p.enr |= *fen == 'K' ? 1 : *fen == 'Q' ? 2 : *fen == 'k' ? 4 : *fen == 'q' ? 8 : 0;
    p.ep = fen[1] == '-' ? 255 : (uint8_t)((fen[2] - '1') * 16 + fen[1] - 'a');
}
uint32_t aj_cuenta(int d, int n0)
{
    if (!d) return 1;
    uint32_t t = 0;
    const int n = genera(n0, 0);
    for (int i = n0; i < n; i++) { Antes u; const uint32_t m = mv[i]; if (juega(m, &u)) t += aj_cuenta(d - 1, n); deshaz(m, &u); }
    return t;
}
uint32_t aj_piensa(int niv) { memcpy(&pensada, &p, sizeof p); nivel = (uint32_t)niv; elegida = 0; piensa(); return elegida; }
#endif
