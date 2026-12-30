/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - ANTENA: medir. Es lo unico de la app que transmite.
 *
 * Cada punto es un golpe corto de tono por la memoria de voz de la radio, en USB o LSB sin DATA (en DATA la radio no coge el sonido de esa memoria): portadora fija, con las comprobaciones de la
 * propia radio. El tono dura lo justo para leer los medidores y nunca mas de TONO_MAX; el cargador lo corta por su cuenta a los 2 s.
 * Antes de tocar nada se apunta en la SD como estaba la radio (ANTENA.TMP). La potencia se pone, se lee de vuelta, y si no es la
 * pedida no se emite. Al acabar, o al volver a abrir la app tras un corte de luz, todo queda como estaba. */
#include <string.h>
#include "antena.h"
#define PRE       (VOZ_PRE + 80u)                        /* muestras (8 kHz) hasta que el tono esta entero */
#define TONO_MAX  4800u                                  /* 0,6 s */
#define ASIENTA   640u                                   /* desde que hay directa hasta la primera lectura: 80 ms */
#define LEE       960u                                   /* y leyendo, 120 ms por lo menos */
#define LEE_MAX   3000u                                  /* si los medidores aun se mueven, hasta aqui */
#define N_LEC     16u
#define TEMP_MAX  205u                                   /* 80 % del medidor: en una radio de verdad, sin forzarla, ya marca el 60 % (visto en una foto) */
#define TEMP_SUBE 40u                                    /* o si ha subido esto (16 %) desde que se empezo, pasada la mitad */
#define S_OCUPADA 120                                    /* S9 */
static const char F_MARCA[] = "C:\\IC-705\\ANTENA.TMP";
const uint8_t VATIOS[4] = { 5, 10, 20, 30 };
const uint16_t CORTES[4] = { 300, 500, 1000, 0 };
Cfg cfg = { 1, 2, 1, 1, 2, 0, 3, 0, 0xFB, 0x07, 0, 0 };
Punto M_p[N_PUN];
volatile uint32_t M_fase, M_fin, M_i, M_n, M_aire, M_tope, M_mal;
uint32_t M_temp, M_vd, M_po, M_dir, M_ref, M_w;
static struct { uint32_t hz; int32_t v[8]; } era;        /* como estaba la radio: potencia, modo (modo, DATA, filtro), SPLIT, XIT, acoplador, compresor, VOX, emitiendo */
static volatile uint32_t para, hilo_pide, hilo_ok;       /* al hilo: 1 escribe la marca, 2 la borra */
static uint32_t q, veces, t0, altas, tocada, anterior, pot, nivel_, ocupada;
static volatile uint32_t corta;                          /* al tono: acaba ya */

uint32_t roe(uint32_t r) { return r >= 4014u ? 9999u : 100u * (4096u + r) / (4096u - r); }
uint32_t M_vatios(void) { const uint32_t w = VATIOS[cfg.w & 3u]; return !CORTES[cfg.corte & 3u] && w > 10u ? 10u : w; }

/* ---- hablar con la radio ---- */
int civ(const uint8_t *c, uint32_t n, uint8_t *a, uint32_t max) { return ic_civ(c, n, a, max); }
static int cifras(uint8_t v) { return (v >> 4) < 10 && (v & 15) < 10; }
static int32_t bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
int32_t civ_num(uint8_t x, uint8_t y)
{
    const uint8_t c[2] = { x, y };
    uint8_t a[8] = { 0 };
    const int n = ic_civ(c, 2, a, sizeof a);
    if (n == IC_CIV_E_BUSY) return -2;
    return n >= 4 && a[1] == y && cifras(a[2]) && cifras(a[3]) ? bcd(a[2]) * 100 + bcd(a[3]) : -1;
}
enum { E_POT, E_MODO, E_SPLIT, E_XIT, E_ACOP, E_COMP, E_VOX, E_TX };
static const uint8_t VUELTA[E_TX] = { E_POT, E_COMP, E_VOX, E_MODO, E_SPLIT, E_XIT, E_ACOP };       /* al devolver: compresor y VOX, aun en SSB */
static int si_estaba(uint32_t k) { return k == E_SPLIT || k == E_XIT || k == E_COMP || k == E_VOX; }     /* solo se quitan, y se vuelven a poner, si estaban */
static int32_t lee(uint32_t k)                           /* -1 no; -2 ocupada */
{
    static const uint8_t C[8][3] = { { 2, 0x14, 0x0A }, { 2, 0x26, 0 }, { 1, 0x0F, 0 }, { 2, 0x21, 2 }, { 2, 0x1C, 1 }, { 2, 0x16, 0x44 }, { 2, 0x16, 0x46 }, { 2, 0x1C, 0 } };
    uint8_t a[12] = { 0 };
    if (k == E_POT) return civ_num(0x14, 0x0A);
    const uint32_t m = C[k][0];
    const int n = ic_civ(C[k] + 1, m, a, sizeof a);
    if (n == IC_CIV_E_BUSY) return -2;
    if (n < (int)m + (k == E_MODO ? 3 : 1) || a[0] != C[k][1] || (m == 2u && a[1] != C[k][2])) return -1;
    return k == E_MODO ? a[2] | a[3] << 8 | a[4] << 16 : a[m];
}
static int pon(uint32_t k, int32_t v)                    /* 0 hecho; -2 ocupada; otro, no */
{
    static const uint8_t D[2] = { 0x14, 0x0A };
    uint8_t c[5] = { D[0], D[1], (uint8_t)(v / 100), (uint8_t)(v % 100 / 10 << 4 | v % 10), 0 };
    uint32_t n = 4;
    if (k == E_MODO) { c[0] = 0x26; c[1] = 0; c[2] = (uint8_t)v; c[3] = (uint8_t)(v >> 8); c[4] = (uint8_t)(v >> 16); n = 5; }
    else if (k == E_SPLIT) { c[0] = 0x0F; c[1] = (uint8_t)v; n = 2; }
    else if (k == E_XIT) { c[0] = 0x21; c[1] = 2; c[2] = (uint8_t)v; n = 3; }
    else if (k == E_ACOP) { c[0] = 0x1C; c[1] = 1; c[2] = (uint8_t)v; n = 3; }
    else if (k == E_COMP || k == E_VOX) { c[0] = 0x16; c[1] = k == E_COMP ? 0x44 : 0x46; c[2] = (uint8_t)v; n = 3; }
    return ic_civ(c, n, 0, 0);
}
static int vale(uint32_t k, int32_t v)
{
    if (k == E_POT) return v <= 255;
    if (k == E_MODO) return (v & 255) <= 0x17 && (v >> 8 & 255) <= 1 && (v >> 16 & 255) >= 1 && (v >> 16 & 255) <= 3;
    return v <= (k == E_ACOP ? 2 : 1);
}
#define EN_USB(v) (1 | ((v) & 0xFF0000))                 /* el filtro, el que habia */

/* en el borde de abajo de una banda, en USB el dial se queda fuera y la radio no transmite: ahi va en LSB, con el dial por encima */
static uint32_t en_lsb(uint32_t hz) { for (uint32_t i = 0; i < N_BAN; i++) if (hz >= BAN[i].lo && hz < BAN[i].lo + TONO) return 1; return 0; }
static uint32_t dial_de(uint32_t hz) { return en_lsb(hz) ? hz + TONO : hz - TONO; }

/* ---- el tono: 1500 Hz a 8 kHz son 3 vueltas cada 16 muestras ---- */
static int16_t tono(int *fin)
{
    static const int16_t S[16] = { 0, 6123, 11314, 14782, 16000, 14782, 11314, 6123, 0, -6123, -11314, -14782, -16000, -14782, -11314, -6123 };
    static uint32_t baja;
    const uint32_t k = voz_n - VOZ_PRE;
    if (!k) baja = 0;
    int32_t g = k < 64u ? (int32_t)k : 64;
    if (!baja && (corta || k >= TONO_MAX)) baja = k + 1u;
    if (baja) { g = 64 - (int32_t)(k + 1u - baja); if (g <= 0) { *fin = 1; return 0; } }
    return (int16_t)(S[k * 3u % 16u] * g / 64);
}

/* ---- la marca en la SD, en el hilo ---- */
#define N_MAR 32u
static void empaqueta(uint8_t *b)
{
    const uint8_t v[4] = { 'A', 'N', 'T', '1' };
    memset(b, 0, N_MAR);
    memcpy(b, v, 4);
    memcpy(b + 4, &era.hz, 4);
    memcpy(b + 8, era.v, 20);
    b[28] = era.v[E_COMP] > 0;                           /* la marca de la 0.7 lleva aqui un 0 */
    b[29] = era.v[E_VOX] > 0;
    uint32_t s = 0;
    for (uint32_t i = 0; i < N_MAR - 1u; i++) s += b[i] * (i + 1u);
    b[N_MAR - 1u] = (uint8_t)s;
}
static int marca_escribe(void)
{
    uint8_t b[N_MAR], c[N_MAR] = { 0 };
    empaqueta(b);
    ic_file_delete(F_MARCA);
    int f = ic_file_open(F_MARCA, 1);
    if (f < 0) return 0;
    int ok = ic_file_write(f, b, N_MAR) == (int)N_MAR;
    ok = ic_file_close(f) == 0 && ok;
    if (!ok || (f = ic_file_open(F_MARCA, 0)) < 0) return 0;
    uint32_t n = 0;
    for (int r; n < N_MAR && (r = ic_file_read(f, c + n, N_MAR - n)) > 0;) n += (uint32_t)r;
    ic_file_close(f);
    return n == N_MAR && !memcmp(b, c, N_MAR);
}
static int marca_lee(void)
{
    uint8_t b[N_MAR] = { 0 }, c[N_MAR];
    const int f = ic_file_open(F_MARCA, 0);
    if (f < 0) return 0;
    uint32_t n = 0;
    for (int r; n < N_MAR && (r = ic_file_read(f, b + n, N_MAR - n)) > 0;) n += (uint32_t)r;
    ic_file_close(f);
    memcpy(&era.hz, b + 4, 4);
    memcpy(era.v, b + 8, 20);
    era.v[E_COMP] = b[28];
    era.v[E_VOX] = b[29];
    empaqueta(c);
    return n == N_MAR && !memcmp(b, c, N_MAR) && era.hz >= 30000u && era.hz <= 74800000u && vale(E_POT, era.v[E_POT]) && era.v[E_POT] >= 0 && vale(E_MODO, era.v[E_MODO]);
}
void M_Hilo(void)
{
    static uint32_t mirado;
    if (!mirado) {                                       /* un corte de luz a medias: devolver lo de entonces */
        mirado = 1;
        if (marca_lee()) { M_fin = FIN_DEVUELTO; tocada = 1; q = veces = 0; M_fase = F_DEVUELVE; ic_log("antena.recupera"); }
    }
    if (hilo_pide == 1u) { hilo_ok = marca_escribe() ? 1u : 2u; hilo_pide = 0; }
    else if (hilo_pide == 2u) { const int f = ic_file_open(F_MARCA, 0); if (f >= 0) { ic_file_close(f); if (ic_file_delete(F_MARCA)) { ic_sleep_ms(100); return; } } hilo_ok = 1; hilo_pide = 0; }
    Voz_Hilo();
}

/* ---- la medida, paso a paso, en ui.tick ---- */
static uint16_t lec[N_LEC];                              /* las ultimas lecturas */
static uint32_t repite, previa, desvio, libres, quitado, de_base;  /* golpe de prueba; veces que se ha movido por estar ocupado; escuchas libres seguidas; acoplador quitado en esta banda; la frecuencia pedida */
static uint32_t s_dir, s_n, n0, visto_n, por_leer, parado_tx, listo_t;
static void pasa(uint32_t f) { M_fase = f; q = veces = 0; t0 = ahora; }
static void acaba(uint32_t por)
{
    if (M_fin == FIN_NO) { M_fin = por; ic_log_u32("antena.fin", por); }
    pasa(tocada ? F_DEVUELVE : F_BORRA);
}
static uint32_t temp0;                                   /* al empezar */
static int caliente(uint32_t t) { return t >= TEMP_MAX || (t >= 128u && t >= temp0 + TEMP_SUBE); }
int M_Empieza(uint32_t n)
{
    if (M_fase != F_NADA || !n || n > N_PUN || !Dat_Indicativo(mi_call) || voz_estado == VOZ_EMITE || ic_tx_state() > 0) return 0;
    for (uint32_t i = 0; i < n; i++) { if (M_p[i].hz < 100000u || M_p[i].hz > 74700000u) return 0; M_p[i].st = P_NADA; M_p[i].rho = SIN_RHO; }
    M_n = n;
    M_i = M_aire = altas = tocada = para = M_mal = desvio = quitado = 0;
    previa = 1;
    repite = 0;
    M_tope = CORTES[cfg.corte & 3u];
    anterior = temp0 = SIN_RHO;
    M_fin = FIN_NO;
    pasa(F_LEE);
    ic_log_u32("antena.puntos", n);
    return 1;
}
void M_Para(void) { if (M_fase && M_fase < F_DEVUELVE) { para = 1; corta = 1; Voz_Para(); } }
/* al entrar en una banda, un golpe de prueba con 5 W, que no se apunta: asi todos los puntos se miden con la misma potencia. Si vuelve mucho, no se pasa de 10 */
static uint32_t vatios(void)
{
    const uint32_t w = M_vatios();
    if (previa || anterior == SIN_RHO) return 5;
    return roe(anterior) > 300u && w > 10u ? 10u : w;
}
static int de_varias(void) { return M_p[0].banda != M_p[M_n - 1u].banda; }
static int otra_banda(uint32_t i) { return i >= M_n || !i || M_p[i].banda != M_p[i - 1u].banda; }
static void siguiente(void) { M_i++; desvio = 0; if (otra_banda(M_i)) { previa = 1; anterior = SIN_RHO; altas = 0; } pasa(F_AFINA); }
/* la de en medio de las ultimas: una lectura suelta no la mueve. *baila: lo que va de la menor a la mayor */
static uint32_t mediana(uint32_t *baila)
{
    uint16_t v[N_LEC];
    const uint32_t n = s_n < N_LEC ? s_n : N_LEC;
    for (uint32_t i = 0; i < n; i++) { const uint16_t x = lec[i]; uint32_t k = i; while (k && v[k - 1u] > x) { v[k] = v[k - 1u]; k--; } v[k] = x; }
    *baila = n ? (uint32_t)(v[n - 1u - n / 8u] - v[n / 8u]) : 0u;
    return !n ? 0u : n & 1u ? v[n / 2u] : (v[n / 2u - 1u] + v[n / 2u] + 1u) / 2u;
}
static void medido(void)                                 /* acabo el golpe */
{
    Punto *const p = &M_p[M_i];
    uint32_t b;
    M_aire += voz_n > VOZ_PRE ? (voz_n - VOZ_PRE) / 8u : 0u;
    parado_tx = voz_n / 4u;                              /* descansa el doble de lo que ha estado en el aire */
    if (parado_tx < 250u) parado_tx = 250u;
    if (para) { acaba(FIN_PARADO); return; }
    if (M_fin != FIN_NO) { acaba(M_fin); return; }
    if (voz_fin < 0 || voz_fin == IC_TX_CANCELLED) { acaba(FIN_TX); return; }
    if (s_n < 3u) { acaba(FIN_SINPOT); return; }
    M_dir = s_dir / s_n;
    anterior = mediana(&b);
    if (previa) {
        previa = 0;
        if (vatios() != 5u) { repite = 1; pasa(F_DESCANSA); return; }      /* y ahora el de verdad */
    }
    p->rho = (uint16_t)anterior;
    p->st = P_BIEN;
    altas = M_tope && roe(p->rho) >= M_tope ? altas + 1u : 0u;
    M_Hecho(M_i);
    if (altas >= 2u && M_i + 1u < M_n) {
        uint32_t k = M_i + 1u;
        while (k < M_n && !otra_banda(k)) k++;
        if (k >= M_n) { if (de_varias()) { M_i = M_n - 1u; pasa(F_DESCANSA); return; } acaba(FIN_ROE); return; }
        M_i = k - 1u;                                    /* midiendo varias bandas, a la siguiente: esta antena no es para esta */
    }
    pasa(F_DESCANSA);
}
static void emite(void)
{
    if (voz_estado != VOZ_EMITE) { medido(); return; }
    if (ahora - t0 > 4000u) { corta = 1; Voz_Para(); if (M_fin == FIN_NO) M_fin = FIN_TIEMPO; }
    if (voz_n < PRE || corta) return;
    struct ic_meter m = { 0 };
    if (!ic_meter(&m)) { M_fin = FIN_RADIO; corta = 1; return; }
    if (caliente(m.temp)) { M_fin = FIN_TEMP; corta = 1; return; }
    if (m.rho == SIN_RHO) return;                        /* aun no sale potencia. Si no llega a salir, el tono se acaba solo */
    if (!n0) n0 = voz_n + (ocupada ? 1600u : 0u);        /* ocupada: el medidor no estaba a cero antes de emitir */
    const uint32_t k = voz_n;
    if (k < n0 + ASIENTA) return;
    if (por_leer) {                                      /* un medidor de la radio por vuelta */
        const int32_t v = civ_num(0x15, por_leer == 2u ? 0x11 : 0x15);
        if (v != -2) {
            if (por_leer == 2u && v >= 0) { M_po = (uint32_t)v; if (M_po > (pot <= 10u ? 100u : pot <= 20u ? 130u : 150u)) { M_fin = FIN_MUCHA; corta = 1; return; } }
            else if (v >= 0) M_vd = (uint32_t)v;
            por_leer--;
        }
    }
    if (k != visto_n) { visto_n = k; s_dir += m.forward; lec[s_n % N_LEC] = m.rho; s_n++; M_ref = m.reflected; M_temp = m.temp; }
    if (k >= n0 + ASIENTA + LEE && s_n >= 3u) {
        uint32_t b;
        const uint32_t v = mediana(&b);
        if (b <= 40u + v / 16u || k >= n0 + ASIENTA + LEE_MAX) corta = 1;      /* quieta, o ya es bastante */
    }
}
void M_Paso(void)
{
    Voz_Tick();
    const uint32_t t = ahora - t0;
    int32_t v;
    if (!M_fase) return;
    if (para && M_fase < F_DEVUELVE && M_fase != F_EMITE && M_fase != F_GUARDA) { acaba(FIN_PARADO); return; }
    switch (M_fase) {
    case F_LEE:
        v = lee(q);
        if (v == -2) { if (t > 3000u) acaba(FIN_RADIO); return; }
        if (v >= 0 && !vale(q, v)) v = -1;               /* lo que no puede ser no se guarda: luego habria que devolverlo */
        if (v < 0 && ++veces < 20u) return;
        if (v < 0 && (q == E_COMP || q == E_VOX)) v = 0;         /* no lo dice: no se toca */
        if (v < 0 || (q == E_TX && v)) { acaba(FIN_RADIO); return; }
        era.v[q++] = v;
        veces = 0;
        if (q <= E_TX) return;
        era.hz = ic_frequency_hz();
        hilo_ok = 0;
        hilo_pide = 1;
        pasa(F_GUARDA);
        return;
    case F_GUARDA:
        if (!hilo_ok) return;
        if (hilo_ok == 2u) { acaba(FIN_SD); return; }
        tocada = 1;
        pasa(F_PON);
        return;
    case F_PON: {                                        /* primero, poca potencia */
        const int32_t que[E_TX] = { 13, EN_USB(era.v[E_MODO]), 0, 0, 0, 0, 0 };
        if (q >= E_TX) { Voz_Pide(2u); listo_t = 0; pasa(F_VOZ); return; }
        if (si_estaba(q) && !era.v[q]) { q++; return; }
        if (q == E_ACOP && (!cfg.acop || !era.v[q])) { q++; return; }
        v = pon(q, que[q]);
        if (!v) { q++; veces = 0; }
        else if (t > 3000u || (v != IC_CIV_E_BUSY && ++veces > 20u)) acaba(FIN_RADIO);
        return;
    }
    case F_VOZ:
        if (voz_estado == VOZ_LISTA) pasa(F_AFINA);
        else if (voz_estado == VOZ_NADA || t > 60000u) acaba(FIN_VOZ);
        return;
    case F_AFINA:
        if (M_i >= M_n) {
            uint32_t bien = 0, no = 0, oc = 0;
            for (uint32_t i = 0; i < M_n; i++) { bien += M_p[i].st == P_BIEN; no += M_p[i].st == P_NEGADA; oc += M_p[i].st == P_OCUPADA; }
            acaba(!bien && no ? FIN_TX : !bien && oc ? FIN_OCUPADO : FIN_BIEN);
            return;
        }
        if (!q) {
            if (quitado && M_i && otra_banda(M_i)) {     /* la radio puede guardar el acoplador en cada banda: se deja como estaba antes de irse */
                v = pon(E_ACOP, 1);
                if (!v) quitado = 0; else if (t > 3000u) acaba(FIN_RADIO);
                return;
            }
            if (!desvio) de_base = M_p[M_i].hz;
            v = ic_radio_tune(dial_de(M_p[M_i].hz));
            if (v) { if (t > 2000u) acaba(FIN_FREC); return; }
            pot = vatios();
            M_w = pot;
            nivel_ = ((M_p[M_i].hz > 60000000u ? 2u : 1u) * pot * 255u + 50u) / 100u;      /* en 70 MHz el 100 % son 50 W */
            q = 1;
        }
        v = pon(E_POT, (int32_t)nivel_);
        if (!v) pasa(F_COMPRUEBA);
        else if (t > 3000u) acaba(FIN_RADIO);
        return;
    case F_COMPRUEBA:                                    /* lo que diga la radio, no lo que se le mando */
        if (t < 60u) return;
        if (!q) {
            const uint32_t f = dial_de(M_p[M_i].hz), tx = ic_tx_frequency_hz();
            if (ic_frequency_hz() != f || (tx && tx != f)) { if (t > 1500u) acaba(FIN_FREC); return; }
            q = 1;
        }
        if (q == 1u) {
            v = lee(E_MODO);
            const int32_t quiero = EN_USB(era.v[E_MODO]) - (int32_t)en_lsb(M_p[M_i].hz);
            if (v < 0 || (v & 0xFFFF) != (quiero & 0xFFFF)) { if (v != -2 && v >= 0) pon(E_MODO, quiero); if (t > 3000u) acaba(FIN_RADIO); return; }
            q = 2;
        }
        if (q == 2u) {
            v = cfg.acop ? lee(E_ACOP) : 0;              /* al cambiar de banda, el acoplador puede volver solo */
            if (v) { if (v > 0 && !pon(E_ACOP, 0)) quitado = 1; if (t > 3000u) acaba(FIN_RADIO); return; }
            q = 3;
        }
        v = lee(E_POT);
        if (v != (int32_t)nivel_) { if (v >= 0) pon(E_POT, (int32_t)nivel_); if (t > 3000u) acaba(FIN_RADIO); return; }
        pasa(F_ESCUCHA);
        return;
    case F_ESCUCHA:
        /* tres escuchas libres seguidas. Se espera casi un segundo: tras una senal fuerte, el CAG tarda en bajar y la siguiente parece ocupada */
        if (!cfg.escucha) { pasa(F_PIDE); return; }
        if (!q) libres = 0;
        if (t < 60u + 40u * q) return;
        v = civ_num(0x15, 0x02);
        if (v == -2 && t < 2000u) return;
        if (v < 0) { if (t > 1500u) acaba(FIN_RADIO); return; }
        q++;
        libres = v > S_OCUPADA ? 0u : libres + 1u;
        if (libres >= 3u) { pasa(F_PIDE); return; }
        if (t < 900u) return;
        {                                                /* hay alguien: se prueba un poco a cada lado, sin llegar al punto vecino */
            Punto *const p = &M_p[M_i];
            const uint32_t i = M_i, a = i && !otra_banda(i) ? de_base - M_p[i - 1u].hz : 0u, z = i + 1u < M_n && !otra_banda(i + 1u) ? M_p[i + 1u].hz - de_base : 0u;
            uint32_t d = a && z ? (a < z ? a : z) / 3u : (a + z) / 3u;
            if (d > 3000u) d = 3000u;
            while (d >= 200u && desvio < 2u) {
                desvio++;
                if (desvio == 1u ? z : a) { p->hz = desvio == 1u ? de_base + d : de_base - d; pasa(F_AFINA); return; }
            }
            p->hz = de_base;
            p->st = P_OCUPADA;
        }
        M_Hecho(M_i);
        siguiente();
        return;
    case F_PIDE: {
        struct ic_meter m = { 0 };
        if (!ic_meter(&m)) { acaba(FIN_RADIO); return; }
        if (temp0 == SIN_RHO) temp0 = m.temp;
        if (caliente(m.temp)) { acaba(FIN_TEMP); return; }
        ocupada = m.rho != SIN_RHO;
        s_dir = s_n = n0 = visto_n = corta = 0;
        por_leer = 2;
        if (lee(E_POT) != (int32_t)nivel_) { if (t > 1000u) acaba(FIN_RADIO); return; }      /* la ultima mirada, justo antes */
        if (!Voz_Empieza(tono, 2u)) {
            const uint32_t i = M_i;                      /* fuera de lo que la radio permite: se salta. Si hasta ahora dejaba, es otra cosa: se para */
            if (voz_fin != IC_TX_E_INHIBIT || (i && M_p[i - 1u].banda == M_p[i].banda && M_p[i - 1u].st == P_BIEN)) { acaba(FIN_TX); return; }
            M_p[i].st = P_NEGADA;
            M_Hecho(i);
            siguiente();
            return;
        }
        pasa(F_EMITE);
        return;
    }
    case F_EMITE: emite(); return;
    case F_DESCANSA: if (t < parado_tx) return; if (repite) { repite = 0; pasa(F_AFINA); } else siguiente(); return;
    case F_DEVUELVE:                                     /* hasta que la radio lo confirme */
        if (voz_estado == VOZ_EMITE || ic_tx_state() > 0) return;
        if (q < E_TX) {
            const uint32_t k = VUELTA[q];
            if (k == E_ACOP) v = quitado ? pon(k, 1) : 0;     /* el de la banda en la que se esta; el de la de antes, despues de volver */
            else v = si_estaba(k) && !era.v[k] ? 0 : pon(k, era.v[k]);
        } else if (q == E_TX) v = ic_radio_tune(era.hz);
        else if (q == E_TX + 1u) { v = era.v[E_ACOP] ? lee(E_ACOP) : 1; if (!v) { pon(E_ACOP, 1); v = -1; } else if (v > 0) v = 0; }
        else { v = lee(E_POT); v = v == era.v[E_POT] ? 0 : v == -2 ? -2 : -1; if (v == -1) pon(E_POT, era.v[E_POT]); }
        if (v) {
            if (++veces < 400u && t < 8000u) return;
            M_mal |= 1u << q;                            /* esto no ha habido manera: se dice, y la marca se queda */
        }
        q++;
        veces = 0;
        t0 = ahora;
        if (q > E_TX + 2u) { if (M_mal) { ic_log_u32("antena.mal", M_mal); tocada = 0; pasa(F_NADA); } else pasa(F_BORRA); }
        return;
    case F_BORRA:
        if (!q) { hilo_ok = 0; hilo_pide = 2; q = 1; return; }
        if (!hilo_ok && t < 5000u) return;
        tocada = 0;
        pasa(F_NADA);
        ic_log("antena.devuelto");
        return;
    default: return;
    }
}
/* la app se va: aqui ya no hay mas vueltas. La marca sigue en la SD si algo no entra */
void M_Cierra(void)
{
    corta = 1;
    Voz_Para();
    if (M_fase == F_NADA || !tocada) return;
    int mal = 0;
    for (uint32_t j = 0; j < E_TX; j++) {
        const uint32_t k = VUELTA[j];
        int r = -2;
        if ((si_estaba(k) && !era.v[k]) || (k == E_ACOP && !quitado)) continue;
        for (int i = 0; i < 20 && r; i++) r = pon(k, k == E_ACOP ? 1 : era.v[k]);
        mal |= r;
    }
    { int r = -2; for (int i = 0; i < 20 && r; i++) r = ic_radio_tune(era.hz); mal |= r; }
    if (era.v[E_ACOP]) { int r = -2; for (int i = 0; i < 20 && r; i++) r = pon(E_ACOP, 1); mal |= r; }
    if (!mal && lee(E_POT) == era.v[E_POT]) hilo_pide = 2;
    ic_log_u32("antena.cierra", (uint32_t)mal);
    M_fase = F_NADA;
}
#ifdef BANCO                                             /* tests/banco_antena.c: como recien encendida */
void Banco_Arranca(void) { memset(&era, 0, sizeof era); M_fase = tocada = hilo_pide = 0; M_fin = FIN_NO; if (marca_lee()) { M_fin = FIN_DEVUELTO; tocada = 1; q = veces = 0; M_fase = F_DEVUELVE; } }
#endif
