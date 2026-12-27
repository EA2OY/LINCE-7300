/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - CARRERAS, la conduccion: las pistas, el coche, los demas y las reglas. */
#pragma GCC optimize("O2")
#include "app.h"
#define CAM_ (5 * MT + 51)                               /* lo que va el coche por delante de la camara */
Juego jg;
const char *const ET_N[N_ET][2] = { { "COSTA", "COAST" }, { "DESIERTO", "DESERT" }, { "ALPES", "ALPS" }, { "OTOÑO", "AUTUMN" }, { "CIUDAD", "CITY" }, { "NIEVE", "SNOW" } };
static uint32_t az = 0x7300u;
static uint32_t rnd(uint32_t n) { az ^= az << 13; az ^= az >> 17; az ^= az << 5; return az % n; }
/* la pista, de dos en dos: la curva (s recta; a b c a la derecha, cada vez mas cerrada; A B C a la izquierda) y la cuesta
 * (0 llano, + y - suave, # y = fuerte, ^ un cambio de rasante, v una hondonada) */
static const char *const PIS[N_ET] = {
    "s0a0s^A+s0B0s-a0b0s^A0s0C0s+c0s=a0A0s^b0s0B-s0a^c0s0A0",
    "s0s^a0s#B0s=s^c0s0A+b-s^s0C0s0a#s=B0s^c0s0a0s#C-s0A0",
    "s0a#B0s+C0s#b0s=c0A0s#C+s=B0a0s^c#s0C=b0s^B0s0a0A0",
    "s0b0B0s^a+C0s0c-A0s^b0s0B0c+s=A0C0s0a^b0s0B-s^a0s0",
    "s0s0C0s0c0s^B0s+b0s-C0s0s^c0B0s0a0s#s=C0s^b0A0s0s0",
    "s0A-s^b0s#B0c0s=s^C0s+a0s-s^B0b0s#C0s=c0s0A^a0s0s0" };
static int32_t suave_(int32_t a, int32_t b, int32_t i, int32_t n) { const int32_t t = i * 256 / n; return a + (int32_t)((int64_t)(b - a) * (t * t * (768 - 2 * t) >> 8) >> 16); }
static void mete(uint32_t i, uint32_t s, uint32_t c, int lado) { if (i < n_tr) { tr[i].cosa[s] = (uint8_t)c; tr[i].lado[s] = (int16_t)(s ? lado : -lado); } }
void C_Pista(uint32_t e, int cerrada)
{
    static const int16_t CU[7] = { 0, 14, 25, 40, -14, -25, -40 };
    uint32_t n = 0;
    int32_t y = 0;
    az = 0x7300u + e * 977u;
    circular = cerrada;
    memset(tr, 0, N_TR * sizeof *tr);
    for (const char *p = PIS[e]; *p && n < 860u; p += 2) {
        if (cerrada && p > PIS[e] + 38) break;
        const int k = *p == 's' ? 0 : *p >= 'a' ? *p - 'a' + 1 : *p - 'A' + 4;
        const int32_t cu = CU[k], l = *p == 's' ? 26 : 34 - (k - 1) % 3 * 4;
        const int32_t s = p[1] == '+' ? 9 : p[1] == '-' ? -9 : p[1] == '#' ? 20 : p[1] == '=' ? -20 : 0, y1 = y + s * MT;
        for (int32_t i = 0; i < l; i++) {
            tr[n].cur = (int16_t)(i < 9 ? suave_(0, cu, i, 9) : i >= l - 9 ? suave_(cu, 0, i - (l - 9), 9) : cu);
            tr[n].y = suave_(y, y1, i, l);
            if (p[1] == '^' || p[1] == 'v') { const int32_t h = suave_(0, 5 * MT, i < l / 2 ? i : l - i, l / 2); tr[n].y += p[1] == '^' ? h : -h; }
            n++;
        }
        y = y1;
    }
    const uint32_t f = cerrada ? 40u : 240u;             /* la meta, y lo que se ve detras; en el circuito, para volver a la altura de la salida */
    for (uint32_t i = 0; i < f; i++) { tr[n + i].y = cerrada ? suave_(y, 0, (int32_t)i, (int32_t)f) : y; }
    jg.total = (int32_t)(cerrada ? n + f : n) * LS;
    n_tr = n + f;
    for (uint32_t i = 0; i < n_tr; i++) tr[i].cosa[0] = tr[i].cosa[1] = 255u;
    /* lo de los lados: 3 y 4 altos, 5 mata, 6 lo raro, 7 cartel, 8 torre */
    for (uint32_t i = 6; i < n_tr; i++) for (uint32_t s = 0; s < 2u; s++) {
        const uint32_t r = rnd(100);
        if (e == 4u) {                                   /* la ciudad: farolas seguidas y casas detras */
            if (i % 8u == s * 4u) mete(i, s, 5, 345); else if (r < 34u) mete(i, s, 3u + rnd(2), 700 + (int)rnd(260)); else if (r < 37u) mete(i, s, 6, 330);
        } else {
            if (i % 5u == s * 2u && r < 72u) mete(i, s, 3u + rnd(2), (e == 1u ? 440 : 370) + (int)rnd(e == 0u && !s ? 120 : 330));
            else if (r < 16u) mete(i, s, 5, 340 + (int)rnd(420));
            else if (r < 20u) mete(i, s, 6, (e == 2u || e == 5u ? 620 : e == 1u ? 680 : 420) + (int)rnd(200));
        }
        if (i % 97u == 40u + s * 48u) mete(i, s, 7, 460);
        if (i % 211u == 120u + s * 100u) mete(i, s, 8, 640);
        const int c = tr[i].cur;                         /* flechas por fuera de las curvas cerradas */
        if (i % 5u == 0u && (s ? -c : c) >= 24) mete(i, s ^ 0u, c > 0 ? 1u : 0u, 318);
    }
    if (e == 0u) for (uint32_t i = 0; i < n_tr; i++) if (tr[i].cosa[0] != 255u && tr[i].cosa[0] > 2u && tr[i].lado[0] < -720) tr[i].lado[0] = -700;     /* que no crezcan en el mar */
    const uint32_t sal = cerrada ? 0u : 4u, met = cerrada ? 0u : n;
    for (uint32_t i = 0; i < 3u; i++) { tr[(sal + i) % n_tr].cosa[0] = tr[(sal + i) % n_tr].cosa[1] = 255u; tr[(met + i) % n_tr].cosa[0] = tr[(met + i) % n_tr].cosa[1] = 255u; }
    tr[met].cosa[0] = 2; tr[met].lado[0] = 0;
    if (!cerrada && !jg.tramo_n) { tr[8].cosa[0] = 2; tr[8].lado[0] = 0; tr[8].cosa[1] = 255u; }
}
/* ---- los demas ---- */
static void pon_coche(uint32_t i, int32_t z)
{
    static const uint8_t T[8] = { K_TURIS, K_COMPA, K_FURGO, K_TURIS, K_CAMION, K_COMPA, K_DEPOR, K_FURGO };
    Coche *const c = &co[i];
    c->z = z; c->tipo = T[rnd(8)]; c->color = (uint8_t)rnd(6); c->x = c->quiere = (int16_t)(((int)rnd(3) - 1) * 168); c->freno = 0; c->vuelta = 0;
    c->v = (int16_t)((c->tipo == K_CAMION ? 24 + rnd(6) : c->tipo == K_DEPOR ? 44 + rnd(8) : 30 + rnd(12)) * MT);
}
static void reparte(void)
{
    static const uint8_t N[3] = { 6, 9, 12 };
    if (jg.modo) {                                       /* siete rivales, delante, en dos filas */
        n_co = 7;
        for (uint32_t i = 0; i < 7u; i++) { Coche *const c = &co[i]; c->z = CAM_ + (int32_t)(7u - i) * 9 * MT; c->x = c->quiere = (int16_t)(i & 1u ? 120 : -120); c->tipo = K_DEPOR; c->color = (uint8_t)((cfg.color + 1u + i % 5u) % 6u); c->v = 0; c->freno = 0; c->vuelta = 0; }
    } else { n_co = N[cfg.dif]; for (uint32_t i = 0; i < n_co; i++) pon_coche(i, (int32_t)(jg.tramo_n ? 160 : 90) * MT + (int32_t)(i * (900u / n_co) + rnd(40)) * MT); }
}
static void fase(int f) { jg.fase = f; jg.t_fase = 0; }
static uint32_t tiempo_de(void) { static const uint8_t T[3] = { 90, 76, 66 }; return T[cfg.dif]; }
static uint32_t vistas;                                  /* las etapas por las que ya se ha pasado */
static void elige(void)                                  /* a donde llevan la izquierda y la derecha */
{
    uint32_t k = 0;
    for (uint32_t j = 0; k < 2u && j < 24u; j++) { const uint32_t e = (jg.etapa + 1u + j) % N_ET; if (!(vistas >> e & 1u) && (!k || jg.sig[0] != e)) jg.sig[k++] = e; }
    if (k < 2u) jg.sig[1] = jg.sig[0];
}
static uint32_t pasados;
void C_Viaje(void)
{
    memset(&jg, 0, sizeof jg);
    jg.modo = 0; jg.etapa = 0; vistas = 1u; jg.tiempo = (int32_t)tiempo_de() * 1000;
    C_Pista(0, 0); elige(); reparte(); jg.z = 0; jg.marcha = 1; pasados = 0;
    fase(J_CUENTA);
}
void C_Carrera(uint32_t e)
{
    memset(&jg, 0, sizeof jg);
    jg.modo = 1; jg.etapa = e; C_Pista(e, 1); reparte(); jg.z = jg.total - 20 * MT; jg.x = 120; jg.marcha = 1; jg.puesto = 8;
    for (uint32_t i = 0; i < 7u; i++) { co[i].z = (jg.z + CAM_ + (int32_t)(7u - i) * 8 * MT) % jg.total; if (co[i].z < jg.total / 2) co[i].vuelta = 1; }
    fase(J_CUENTA);
}
static const int16_t VM[6] = { 0, 22, 38, 54, 70, 85 };  /* m/s a tope en cada marcha */
static struct { int x, y, r, v; } pv[10];
static void polvo(int x, int y) { static uint32_t k; pv[k].x = x; pv[k].y = y; pv[k].r = 4; pv[k].v = 9; k = (k + 1u) % 10u; }
static int32_t giro_v, salto, salto_v, pan, sacude;
static void coches(int32_t dt)
{
    const int32_t yo = jg.z + CAM_;
    for (uint32_t i = 0; i < n_co; i++) {
        Coche *const c = &co[i];
        int32_t d = c->z - yo;                           /* delante de mi */
        if (circular) { if (d > jg.total / 2) d -= jg.total; if (d < -jg.total / 2) d += jg.total; }
        const uint32_t k = (uint32_t)(c->z / LS) % n_tr;
        const int cu = tr[k].cur < 0 ? -tr[k].cur : tr[k].cur;
        c->freno = 0;
        if (jg.modo) {                                   /* rivales: cada uno con su punta; aflojan en las curvas y no se escapan del todo */
            static const uint8_t P[3] = { 64, 70, 76 };
            int32_t q = ((int32_t)P[cfg.dif] - (int32_t)i * 2 - cu * (cu > 30 ? 22 : 12) / 40) * MT;
            if (d > 260 * MT) q -= 6 * MT;
            if (d < -160 * MT) q += 3 * MT;
            if (c->v < q) c->v = (int16_t)(c->v + (int32_t)(c->v < 30 * MT ? 15 : 8) * MT * dt / 1000); else { c->v = (int16_t)(c->v - 14 * MT * dt / 1000); c->freno = c->v > q + 2 * MT; }
            if (!rnd(260)) c->quiere = (int16_t)((int)rnd(320) - 160);
        } else if (!rnd(700)) c->quiere = (int16_t)(((int)rnd(3) - 1) * 168);
        for (uint32_t j = 0; j < n_co; j++) if (j != i) {        /* no atropellar al de delante: frenar o cambiar de carril */
            int32_t e = co[j].z - c->z;
            if (circular && e < -jg.total / 2) e += jg.total;
            if (e > 0 && e < 16 * MT && co[j].v < c->v && co[j].x - c->x < 100 && co[j].x - c->x > -100) { c->v = co[j].v; c->quiere = (int16_t)(co[j].x > 0 ? co[j].x - 170 : co[j].x + 170); if (e < 6 * MT) c->freno = 1; }
        }
        if (d < -5 * MT && d > -14 * MT && jg.v > c->v && c->x - jg.x < 100 && c->x - jg.x > -100) c->quiere = c->x;
        const int lim = 120 * (int)dt / 1000 + 1;
        if (c->x < c->quiere - 3) c->x = (int16_t)(c->x + lim); else if (c->x > c->quiere + 3) c->x = (int16_t)(c->x - lim);
        const int32_t antes = d;
        c->z += c->v * dt / 1000; d += (c->v - jg.v) * dt / 1000;
        if (antes > 0 && d <= 0 && jg.v > c->v + 5 * MT) { if (c->x - jg.x < 230 && c->x - jg.x > -230) Mu_Efecto(4); if (!jg.modo) { pasados++; jg.puntos += 200; } }
        if (circular) { if (c->z >= jg.total) { c->z -= jg.total; c->vuelta++; } }
        else if (d < -60 * MT || c->z > (int32_t)(n_tr - 4u) * LS) {     /* se ha quedado atras: otro delante */
            const int32_t nz = yo + (int32_t)(620 + rnd(320)) * MT;
            if (nz < jg.total - 60 * MT) pon_coche(i, nz); else { c->z = 0; c->v = 0; c->x = c->quiere = 0; if (yo < 200 * MT) c->z = -1; }
        }
        /* golpe */
        if (!jg.choque && antes > -2 * MT && d < 4 * MT + 60 && d > -4 * MT - 60) {
            const int dx = c->x - (int)jg.x;
            if (dx < 98 && dx > -98) {
                if (d > 0 && jg.v > c->v) { const int32_t w = jg.v - c->v; jg.v = c->v * 3 / 4; c->v = (int16_t)(c->v + w / 4 > 80 * MT ? 80 * MT : c->v + w / 4); sacude = 260; Mu_Efecto(2); jg.x += dx > 0 ? -18 : 18; }
                else if (d <= 0 && d > -4 * MT) { jg.x += dx > 0 ? -5 : 5; c->quiere = (int16_t)(c->x + (dx > 0 ? 60 : -60)); if (sacude <= 0) { sacude = 120; Mu_Efecto(2); } }
            }
        }
    }
}
static void anda(int32_t dt, const Mandos *m)            /* el coche */
{
    const uint32_t k = (uint32_t)((jg.z + CAM_) / LS) % n_tr;
    const int cu = tr[k].cur, ax = jg.x < 0 ? -(int)jg.x : (int)jg.x;
    int gas = m->gas, fr = m->freno;
    jg.frena = fr;
    if (jg.choque > 0) {                                 /* dando vueltas; luego, otra vez a la pista */
        jg.choque -= (int)dt; jg.v -= jg.v * dt / 500;
        salto += salto_v * dt / 1000; salto_v -= 420 * dt / 1000; if (salto < 0) { salto = 0; salto_v = -salto_v / 2; if (salto_v > 30) Mu_Efecto(2); }
        jg.x -= jg.x * dt / 900;
        if (jg.choque <= 0) { jg.choque = 0; jg.v = 0; salto = 0; jg.x = 0; jg.marcha = 1; }
        jg.z += jg.v * dt / 1000; giro_v = 0; mo_chirria = 200; return;
    }
    /* marchas */
    if (cfg.mar_auto) { if (jg.v > VM[jg.marcha] * MT * 94 / 100 && jg.marcha < 5) { jg.marcha++; Mu_Efecto(6); } else if (jg.marcha > 1 && jg.v < VM[jg.marcha - 1] * MT * 72 / 100) jg.marcha--; }
    else if (m->marcha) { const int q = jg.marcha + m->marcha; if (q >= 1 && q <= 5) { jg.marcha = q; Mu_Efecto(6); } }
    const int32_t vm = VM[jg.marcha] * MT, r = jg.v * 256 / vm;      /* 256: a tope de vueltas */
    int32_t a = 0;
    if (gas) { static const uint8_t A[6] = { 0, 15, 12, 9, 7, 5 }; a = A[jg.marcha] * MT; a = r < 60 ? a * (90 + r) / 256 : r < 200 ? a : r < 262 ? a * (262 - r) / 62 : -6 * MT; if (r < 60 && jg.marcha > 1) a = a * 2 / 3; }
    else a = -(3 * MT + jg.v / 16);
    if (r > 270) a = -14 * MT;                           /* reducir de mas: el motor frena */
    if (fr) a = -34 * MT;
    const int mano = m->mano && jg.v > 8 * MT;           /* freno de mano: frena menos, pero el coche cruza y gira mucho mas */
    if (mano && !fr) a = -19 * MT;
    const int32_t cue = tr[(k + 1u) % n_tr].y - tr[k].y; a -= cue * 2;
    jg.fuera = ax > 262;
    if (jg.fuera && jg.v > 22 * MT) a -= (jg.v - 22 * MT) * 9 / 8 + 6 * MT;
    jg.v += a * dt / 1000; if (jg.v < 0) jg.v = 0;
    /* volante */
    const int32_t dv = m->vol - jg.vol_, vv = dt * 1300 / 1000; jg.vol_ += dv > vv ? vv : dv < -vv ? -vv : dv;
    const int32_t q = jg.v > 24 * MT ? 256 : jg.v / 24, lat = jg.vol_ * q / 256 * (mano ? 520 : 330) / 256, cen = (int32_t)((int64_t)cu * jg.v / MT * jg.v / MT / 760);      /* la curva echa hacia fuera, con el cuadrado de la velocidad */
    jg.x += (lat - cen) * dt / 1000; jg.x = jg.x > 760 ? 760 : jg.x < -760 ? -760 : jg.x;
    const int32_t car = (cen < 0 ? -cen : cen) + (jg.vol_ < 0 ? -jg.vol_ : jg.vol_) * q / 700;
    mo_chirria = jg.fuera || jg.v < 20 * MT ? 0 : mano ? 200 : fr && jg.v > 30 * MT ? 150 : car > 235 ? (car - 235) * 3 : 0;
    mo_tierra = jg.fuera ? jg.v / 60 : ax > 226 && jg.v > 10 * MT ? 90 : 0;
    const int32_t gq = jg.vol_ * (mano ? 6 : 3) / 220 * 256 + cu * 7; giro_v += (gq - giro_v) * dt / 90;
    pan += (int32_t)((int64_t)cu * jg.v * dt / (MT * 330));
    jg.rpm = (int)(r > 256 ? 256 : r < 40 ? 40 : r); mo_rpm = jg.rpm; mo_gas = gas ? 256 : 90; mo_viento = jg.v / 90;
    const int32_t za = jg.z; jg.z += jg.v * dt / 1000;
    /* contra lo de los lados */
    if (ax > 280 && jg.v > 9 * MT) for (uint32_t i = (uint32_t)((za + CAM_) / LS); i <= (uint32_t)((jg.z + CAM_) / LS); i++) {
        const Tramo *const t = &tr[i % n_tr]; const uint32_t s = jg.x > 0; const uint32_t c = t->cosa[s];
        if (c == 255u || c == 5u || c == 2u) { if (jg.etapa != 4u || c != 5u) continue; }
        const int d = (int)jg.x - t->lado[s];
        const int an = c == 6u && jg.etapa == 1u ? 260 : 80;      /* la roca grande es muy ancha */
        if (d < an && d > -an && i != (uint32_t)((za + CAM_) / LS)) { jg.choque = 1500; salto = 1; salto_v = 60 + jg.v / 160; sacude = 500; Mu_Efecto(2); break; }
    }
    static int32_t tp; tp += dt;
    if (tp > 60 && (mo_chirria > 60 || jg.fuera) && jg.v > 14 * MT) { tp = 0; polvo(240 - 44 + (int)rnd(8), 234); polvo(240 + 38 + (int)rnd(8), 234); }
}
void C_Paso(uint32_t dt_, const Mandos *m)
{
    static const Mandos SUELTO = { 0, 0, 1, 0 }, CORRE = { 0, 1, 0, 0 };
    const int32_t dt = (int32_t)dt_;
    const uint32_t antes = jg.t_fase;
    jg.t_fase += dt_;
    if (sacude > 0) sacude -= dt;
    for (uint32_t i = 0; i < 10u; i++) if (pv[i].r) { pv[i].r += (int)(dt + 16) / 24; pv[i].y -= 1; pv[i].v--; if (pv[i].v <= 0) pv[i].r = 0; }
    if (jg.fase == J_CUENTA) {
        if (antes / 1000u != jg.t_fase / 1000u) Mu_Efecto(jg.t_fase >= 3000u ? 1 : 0);
        mo_rpm = m->gas && !cfg.gas_auto ? 150 : 50; mo_gas = 128; mo_chirria = mo_tierra = mo_viento = 0; jg.rpm = mo_rpm;
        if (jg.t_fase >= 3000u) fase(J_CORRE);
        return;
    }
    const uint32_t v0 = (uint32_t)(jg.z / MT);
    if (jg.fase == J_FIN) { anda(dt, jg.gana && jg.t_fase < 1500u ? &CORRE : &SUELTO); coches(dt); if (jg.v < 60) { mo_rpm = 40; } if (circular && jg.z >= jg.total) jg.z -= jg.total; if (!circular && jg.z > (int32_t)(n_tr - 190u) * LS) jg.v = 0; return; }
    if (jg.fase == J_CONTROL) return;
    anda(dt, m); coches(dt);
    if (jg.modo) {
        jg.t_vuelta += dt; jg.tiempo += dt;
        if (jg.z >= jg.total) {
            jg.z -= jg.total;
            if (jg.vuelta) { jg.ultima = jg.t_vuelta; if (!jg.mejor || jg.ultima < jg.mejor) jg.mejor = jg.ultima; Mu_Efecto(3); }
            jg.t_vuelta = 0; jg.vuelta++;
        }
        uint32_t p = 1;                                  /* el puesto: vueltas y metros */
        const int64_t yo = (int64_t)jg.vuelta * jg.total + jg.z + CAM_;
        for (uint32_t i = 0; i < n_co; i++) if ((int64_t)co[i].vuelta * jg.total + co[i].z > yo) p++;
        jg.puesto = p;
        if (jg.vuelta == 4u) {
            jg.gana = p <= 3u; if (!cfg.rec_vuelta[jg.etapa] || (uint32_t)jg.mejor < cfg.rec_vuelta[jg.etapa]) { cfg.rec_vuelta[jg.etapa] = (uint32_t)jg.mejor; jg.rec = 1; }
            Mu_Efecto(5); fase(J_FIN);
        }
        return;
    }
    jg.puntos += (int32_t)((uint32_t)(jg.z / MT) - v0);
    const int32_t t0 = jg.tiempo;
    jg.tiempo -= dt;
    if (jg.tiempo < 10000 && t0 / 1000 != jg.tiempo / 1000 && jg.tiempo > 0) Mu_Efecto(0);
    if (jg.z + CAM_ >= jg.total) {                       /* el control: seguir por el lado que se lleva */
        jg.puntos += jg.tiempo > 0 ? jg.tiempo / 1000 * 50 : 0;
        if (jg.tramo_n >= 4u) { jg.gana = 1; jg.puntos += 10000; Mu_Efecto(5); }
        else { Mu_Efecto(3); fase(J_CONTROL); return; }
    } else if (jg.tiempo > 0) return;
    if (jg.tiempo < 0) jg.tiempo = 0;
    if (jg.puntos > cfg.rec_viaje) { cfg.rec_viaje = jg.puntos; jg.rec = 1; }
    fase(J_FIN);
}
void C_Sigue(void)                                       /* tras el control, con la etapa nueva ya leida */
{
    jg.tramo_n++; vistas |= 1u << jg.etapa;
    jg.tiempo = (jg.tiempo > 0 ? jg.tiempo : 0) + (int32_t)(tiempo_de() - 4u) * 1000;
    C_Pista(jg.etapa, 0); elige(); jg.z = 0; reparte(); fase(J_CORRE);
}
void C_Pinta(void)
{
    Vista v;
    const uint32_t k = (uint32_t)((jg.z + CAM_) / LS) % n_tr;
    v.z = jg.z; v.x = jg.x; v.pan = pan; v.color = cfg.color; v.freno = jg.frena || jg.fase == J_CUENTA; v.alto = (int)salto; v.bota = 0;
    v.giro = jg.choque ? (int)(jg.t_fase / 90u % 7u) - 3 : (int)(giro_v / 256);
    v.giro = v.giro > 3 ? 3 : v.giro < -3 ? -3 : v.giro;
    v.tiembla = sacude > 0 ? (int)rnd(5) - 2 : jg.fuera && jg.v > 8 * MT ? (int)rnd(3) - 1 : jg.v > 74 * MT && !rnd(3) ? 1 : 0;
    (void)k;
    G_Pinta(&v);
    for (uint32_t i = 0; i < 10u; i++) if (pv[i].r) G_Polvo(pv[i].x, pv[i].y, pv[i].r, !jg.fuera || jg.etapa == 5u);
}
