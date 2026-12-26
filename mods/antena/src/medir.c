/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - ANTENA: medir. Es lo unico de la app que transmite.
 *
 * Cada punto es un golpe corto de tono por la memoria de voz de la radio, en USB-D o LSB-D: portadora fija, con las comprobaciones de la
 * propia radio. El tono dura lo justo para leer los medidores y nunca mas de TONO_MAX; el cargador lo corta por su cuenta a los 2 s.
 * Antes de tocar nada se apunta en la SD como estaba la radio (ANTENA.TMP). La potencia se pone, se lee de vuelta, y si no es la
 * pedida no se emite. Al acabar, o al volver a abrir la app tras un corte de luz, todo queda como estaba. */
#include <string.h>
#include "antena.h"
#define PRE       (VOZ_PRE + 80u)                        /* muestras (8 kHz) hasta que el tono esta entero */
#define TONO_MAX  4800u                                  /* 0,6 s */
#define ASIENTA   640u                                   /* desde que hay directa hasta la primera lectura: 80 ms */
#define LEE       960u                                   /* y leyendo, 120 ms */
#define TEMP_MAX  128u                                   /* medio medidor de temperatura */
#define S_OCUPADA 120                                    /* S9 */
static const char F_MARCA[] = "C:\\IC-705\\ANTENA.TMP";
const uint8_t VATIOS[4] = { 5, 10, 20, 30 };
const uint16_t CORTES[4] = { 300, 500, 1000, 0 };
Cfg cfg = { 1, 2, 1, 1, 2, 0, 3, 0, 0xFB, 0x07, 0, 0 };
Punto M_p[N_PUN];
volatile uint32_t M_fase, M_fin, M_i, M_n, M_aire, M_tope, M_mal;
uint32_t M_temp, M_vd, M_po, M_dir, M_ref, M_w;
static struct { uint32_t hz; int32_t v[6]; } era;        /* como estaba la radio: potencia, modo (modo, DATA, filtro), SPLIT, XIT, acoplador, emitiendo */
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
enum { E_POT, E_MODO, E_SPLIT, E_XIT, E_ACOP, E_TX };
static int32_t lee(uint32_t k)                           /* -1 no; -2 ocupada */
{
    static const uint8_t C[6][3] = { { 2, 0x14, 0x0A }, { 2, 0x26, 0 }, { 1, 0x0F, 0 }, { 2, 0x21, 2 }, { 2, 0x1C, 1 }, { 2, 0x1C, 0 } };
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
    return ic_civ(c, n, 0, 0);
}
static int vale(uint32_t k, int32_t v)
{
    if (k == E_POT) return v <= 255;
    if (k == E_MODO) return (v & 255) <= 0x17 && (v >> 8 & 255) <= 1 && (v >> 16 & 255) >= 1 && (v >> 16 & 255) <= 3;
    return v <= (k == E_ACOP ? 2 : 1);
}
#define USB_D(v) (1 | 1 << 8 | ((v) & 0xFF0000))         /* el filtro, el que habia */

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
    memcpy(b + 8, era.v, 20);                            /* sin E_TX */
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
static uint32_t s_dir, s_rho, s_n, n0, visto_n, por_leer, parado_tx, listo_t;
static void pasa(uint32_t f) { M_fase = f; q = veces = 0; t0 = ahora; }
static void acaba(uint32_t por)
{
    if (M_fin == FIN_NO) { M_fin = por; ic_log_u32("antena.fin", por); }
    pasa(tocada ? F_DEVUELVE : F_BORRA);
}
int M_Empieza(uint32_t n)
{
    if (M_fase != F_NADA || !n || n > N_PUN || !Dat_Indicativo(mi_call) || voz_estado == VOZ_EMITE || ic_tx_state() > 0) return 0;
    for (uint32_t i = 0; i < n; i++) { if (M_p[i].hz < 100000u || M_p[i].hz > 74700000u) return 0; M_p[i].st = P_NADA; M_p[i].rho = SIN_RHO; }
    M_n = n;
    M_i = M_aire = altas = tocada = para = M_mal = 0;
    M_tope = CORTES[cfg.corte & 3u];
    anterior = SIN_RHO;
    M_fin = FIN_NO;
    pasa(F_LEE);
    ic_log_u32("antena.puntos", n);
    return 1;
}
void M_Para(void) { if (M_fase && M_fase < F_DEVUELVE) { para = 1; corta = 1; Voz_Para(); } }
/* el primer golpe, siempre con 5 W; si vuelve mucho, no se pasa de 10 */
static uint32_t vatios(void)
{
    const uint32_t w = M_vatios(), i = M_i;
    if (anterior == SIN_RHO || (i && M_p[i].banda != M_p[i - 1u].banda)) return 5;
    return roe(anterior) > 300u && w > 10u ? 10u : w;
}
static void siguiente(void) { M_i++; pasa(F_AFINA); }
static void medido(void)                                 /* acabo el golpe */
{
    Punto *const p = &M_p[M_i];
    M_aire += voz_n > VOZ_PRE ? (voz_n - VOZ_PRE) / 8u : 0u;
    parado_tx = voz_n / 4u;                              /* descansa el doble de lo que ha estado en el aire */
    if (parado_tx < 250u) parado_tx = 250u;
    if (para) { acaba(FIN_PARADO); return; }
    if (M_fin != FIN_NO) { acaba(M_fin); return; }
    if (voz_fin < 0 || voz_fin == IC_TX_CANCELLED) { acaba(FIN_TX); return; }
    if (s_n < 3u) { acaba(FIN_SINPOT); return; }
    M_dir = s_dir / s_n;
    p->rho = (uint16_t)(s_rho / s_n);
    p->st = P_BIEN;
    anterior = p->rho;
    altas = M_tope && roe(p->rho) >= M_tope ? altas + 1u : 0u;
    M_Hecho(M_i);
    if (altas >= 2u && M_i + 1u < M_n) { acaba(FIN_ROE); return; }
    pasa(F_DESCANSA);
}
static void emite(void)
{
    if (voz_estado != VOZ_EMITE) { medido(); return; }
    if (ahora - t0 > 4000u) { corta = 1; Voz_Para(); if (M_fin == FIN_NO) M_fin = FIN_TIEMPO; }
    if (voz_n < PRE || corta) return;
    struct ic_meter m = { 0 };
    if (!ic_meter(&m)) { M_fin = FIN_RADIO; corta = 1; return; }
    if (m.temp >= TEMP_MAX) { M_fin = FIN_TEMP; corta = 1; return; }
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
    if (k != visto_n) { visto_n = k; s_dir += m.forward; s_rho += m.rho; s_n++; M_ref = m.reflected; M_temp = m.temp; }
    if (k >= n0 + ASIENTA + LEE && s_n >= 3u) corta = 1;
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
        const int32_t que[5] = { 13, USB_D(era.v[E_MODO]), 0, 0, 0 };
        if (q >= 5u) { Voz_Pide(2u); listo_t = 0; pasa(F_VOZ); return; }
        if ((q == E_SPLIT || q == E_XIT) && !era.v[q]) { q++; return; }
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
            uint32_t bien = 0, no = 0;
            for (uint32_t i = 0; i < M_n; i++) { bien += M_p[i].st == P_BIEN; no += M_p[i].st == P_NEGADA; }
            acaba(!bien && no ? FIN_TX : FIN_BIEN);
            return;
        }
        if (!q) {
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
            const int32_t quiero = USB_D(era.v[E_MODO]) - (int32_t)en_lsb(M_p[M_i].hz);
            if (v < 0 || (v & 0xFFFF) != (quiero & 0xFFFF)) { if (v != -2 && v >= 0) pon(E_MODO, quiero); if (t > 3000u) acaba(FIN_RADIO); return; }
            q = 2;
        }
        v = lee(E_POT);
        if (v != (int32_t)nivel_) { if (v >= 0) pon(E_POT, (int32_t)nivel_); if (t > 3000u) acaba(FIN_RADIO); return; }
        pasa(F_ESCUCHA);
        return;
    case F_ESCUCHA:
        if (!cfg.escucha) { pasa(F_PIDE); return; }
        if (t < 60u + 40u * q) return;
        v = civ_num(0x15, 0x02);
        if (v == -2 && t < 2000u) return;
        if (v < 0) { if (t > 1500u) acaba(FIN_RADIO); return; }
        if (v > S_OCUPADA) { M_p[M_i].st = P_OCUPADA; M_Hecho(M_i); siguiente(); return; }
        if (++q >= 3u) pasa(F_PIDE);
        return;
    case F_PIDE: {
        struct ic_meter m = { 0 };
        if (!ic_meter(&m)) { acaba(FIN_RADIO); return; }
        if (m.temp >= TEMP_MAX) { acaba(FIN_TEMP); return; }
        ocupada = m.rho != SIN_RHO;
        s_dir = s_rho = s_n = n0 = visto_n = corta = 0;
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
    case F_DESCANSA: if (t >= parado_tx) siguiente(); return;
    case F_DEVUELVE:                                     /* hasta que la radio lo confirme */
        if (voz_estado == VOZ_EMITE || ic_tx_state() > 0) return;
        if (q < 5u) {
            v = (q == E_SPLIT || q == E_XIT || (q == E_ACOP && !era.v[q])) && !era.v[q] ? 0 : q == E_ACOP && era.v[q] > 1 ? pon(q, 1) : pon(q, era.v[q]);
        } else if (q == 5u) v = ic_radio_tune(era.hz);
        else { v = lee(E_POT); v = v == era.v[E_POT] ? 0 : v == -2 ? -2 : -1; if (v == -1) pon(E_POT, era.v[E_POT]); }
        if (v) {
            if (++veces < 400u && t < 8000u) return;
            M_mal |= 1u << q;                            /* esto no ha habido manera: se dice, y la marca se queda */
        }
        q++;
        veces = 0;
        t0 = ahora;
        if (q > 6u) { if (M_mal) { ic_log_u32("antena.mal", M_mal); tocada = 0; pasa(F_NADA); } else pasa(F_BORRA); }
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
    for (uint32_t k = 0; k < 5u; k++) {
        int r = -2;
        if ((k == E_SPLIT || k == E_XIT || k == E_ACOP) && !era.v[k]) continue;
        for (int i = 0; i < 20 && r; i++) r = pon(k, k == E_ACOP ? 1 : era.v[k]);
        mal |= r;
    }
    mal |= ic_radio_tune(era.hz);
    if (!mal && lee(E_POT) == era.v[E_POT]) hilo_pide = 2;
    ic_log_u32("antena.cierra", (uint32_t)mal);
    M_fase = F_NADA;
}
#ifdef BANCO                                             /* tests/banco_antena.c: como recien encendida */
void Banco_Arranca(void) { memset(&era, 0, sizeof era); M_fase = tocada = hilo_pide = 0; M_fin = FIN_NO; if (marca_lee()) { M_fin = FIN_DEVUELTO; tocada = 1; q = veces = 0; M_fase = F_DEVUELVE; } }
#endif
