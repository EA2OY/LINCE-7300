/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver red.h */
#include <string.h>
#include "ic705.h"
#include "red.h"
extern volatile uint32_t ahora;
uint32_t red_hay; uint8_t red_ip[4]; int8_t red_rssi;
volatile uint32_t red_n, red_tot;
void (*red_llega)(int, const uint8_t *, uint32_t);
enum { Q_NADA, Q_ESTADO, Q_PIDE, Q_LEE, Q_ABRE, Q_CIERRA, Q_MANDA, Q_RECIBE, Q_ORDEN, Q_NADIE };
static uint32_t rq, rq_i, rq_n;                          /* lo preguntado: que, de cual y cuantos octetos */
static struct { uint32_t va, me, cabe, ur, id, mal, desde, baja; char u[RED_URL]; uint8_t *b; void (*fin)(int, uint32_t); } rh;      /* va: 1 mandar la direccion, 2 leer; baja: el aparato aun la esta bajando */
static struct { uint32_t st, puerto, cuando, sale; char host[40], out[120]; uint8_t cierra; } rt[2];
static struct { uint32_t o, n, ms, hay; uint8_t d[64]; void (*da)(int, const uint8_t *); } ro;
static uint32_t re_ms, re_mal, turno;

void Red_Empieza(void) { rq = 0; re_ms = re_mal = 0; red_hay = 0; rh.va = 0; ro.hay = 0; memset(rt, 0, sizeof rt); red_n = red_tot = 0; }
void Red_Fuera(void)
{
    uint8_t x[68];
    for (int i = 0; i < 2; i++) if (rt[i].st) {
        const uint8_t c = (uint8_t)i;
        for (int k = 0; k < 60; k++) { ic_red_got(x, sizeof x); if (ic_red_ask(0x56, &c, 1, 200, 60)) break; ic_sleep_ms(5); }
        for (int k = 0; k < 50 && ic_red_got(x, sizeof x) == -1; k++) ic_sleep_ms(5);
        rt[i].st = 0;
    }
    rh.va = 0;
}
int Red_Va(void) { return rh.va != 0; }
void Red_Para(void) { rh.va = 0; if (rq == Q_PIDE || rq == Q_LEE) rq = Q_NADIE; }
int Red_Pide(const char *url, uint32_t me, uint8_t *b, uint32_t cabe, void (*fin)(int, uint32_t))
{
    if (rh.va || strlen(url) >= sizeof rh.u) return 0;
    strcpy(rh.u, url); rh.me = me; rh.b = b; rh.cabe = cabe; rh.fin = fin; rh.ur = rh.mal = 0; rh.id = (rh.id + 1u) & 255u; rh.desde = ahora;
    red_n = red_tot = 0; rh.va = 1;
    return 1;
}
static void acaba(int e) { void (*const f)(int, uint32_t) = rh.fin; const uint32_t n = red_n; rh.va = 0; if (f) f(e, n); }
char *Red_Url(char *b, const char *s)
{
    static const char H[] = "0123456789ABCDEF";
    for (; *s; s++) {
        const uint8_t c = (uint8_t)*s;
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' || c == '.') *b++ = (char)c;
        else { *b++ = '%'; *b++ = H[c >> 4]; *b++ = H[c & 15u]; }
    }
    *b = 0;
    return b;
}
void Red_Abre(int i, const char *host, uint32_t puerto) { memset(&rt[i], 0, sizeof rt[i]); strncpy(rt[i].host, host, sizeof rt[i].host - 1u); rt[i].puerto = puerto; rt[i].st = RT_ABRE; }
void Red_Cierra(int i) { if (rt[i].st) rt[i].cierra = 1; }
int Red_Estado(int i) { return (int)rt[i].st; }
int Red_Manda(int i, const char *s) { const uint32_t n = (uint32_t)strlen(s); if (rt[i].st != RT_BIEN || rt[i].sale || n >= sizeof rt[i].out) return 0; memcpy(rt[i].out, s, n); rt[i].sale = n; return 1; }
int Red_Orden(uint32_t o, const void *d, uint32_t n, uint32_t ms, void (*da)(int, const uint8_t *))
{
    if (ro.hay || n > 64u) return 0;
    ro.o = o; ro.n = n; ro.ms = ms; ro.da = da;
    if (n) memcpy(ro.d, d, n);
    ro.hay = 1;
    return 1;
}
static void pide(uint32_t q, uint32_t o, const void *d, uint32_t n, uint32_t ms, uint32_t otra) { if (ic_red_ask(o, d, n, ms, otra)) rq = q; }
static void contesta(int n, const uint8_t *a)            /* a[0]: 0 bien, 1 no hay Internet, 2 error, 4 no hay mas, 0x80 espera */
{
    const uint32_t q = rq, i = rq_i;
    const int e = n > 0 ? a[0] : -1;
    rq = Q_NADA;
    if (q == Q_ESTADO) {
        if (n < 7) { if (++re_mal > 2u) red_hay = RED_NO; re_ms = ahora - 4000u; return; }
        re_mal = 0; red_hay = a[1] & 2u ? RED_BIEN : RED_SIN; red_rssi = (int8_t)a[2]; memcpy(red_ip, a + 3, 4);
    } else if (q == Q_PIDE) {
        if (e == 1) { acaba(0); return; }
        if (n < 1 || (e && e != 0x80)) { rh.ur = 0; if (++rh.mal > 6u) acaba(0); return; }      /* se ha perdido algo: la direccion, desde el principio */
        rh.ur += rq_n;
        if (!rh.u[rh.ur]) { rh.va = 2; rh.mal = 0; rh.desde = ahora; rh.baja = 1; }
    } else if (q == Q_LEE) {
        if (n < 1) { if (++rh.mal > 12u) acaba(0); return; }
        rh.mal = 0;
        if (e == 0x80) { rh.baja = 1; if (ahora - rh.desde > 40000u) acaba(0); return; }
        rh.baja = 0;
        if (n < 7) { acaba(0); return; }
        const int http = a[1] | a[2] << 8;
        red_tot = a[3] | (uint32_t)a[4] << 8 | (uint32_t)a[5] << 16;
        if (e == 4) { acaba(http ? http : 200); return; }
        if (e) { acaba(0); return; }
        uint32_t k = (uint32_t)n - 7u;
        if (k > rh.cabe - red_n) k = rh.cabe - red_n;
        memcpy(rh.b + red_n, a + 7, k); red_n += k;
        if (red_n >= red_tot || red_n >= rh.cabe) acaba(http ? http : 200);
    } else if (q == Q_ABRE) { if (rt[i].st == RT_ABRE) { rt[i].st = e ? RT_MAL : RT_BIEN; rt[i].cuando = ahora; } }
    else if (q == Q_CIERRA) { if (rt[i].cierra) { rt[i].cierra = 0; rt[i].st = 0; } }
    else if (q == Q_MANDA) {
        if (e || n < 2) { rt[i].st = RT_MAL; rt[i].sale = 0; return; }
        const uint32_t k = a[1] < rt[i].sale ? a[1] : rt[i].sale;
        memmove(rt[i].out, rt[i].out + k, rt[i].sale - k); rt[i].sale -= k;
    } else if (q == Q_RECIBE) {
        if (n < 3) { rt[i].cuando = ahora; return; }
        if (e == 4 || e == 2) { rt[i].st = RT_MAL; return; }
        rt[i].cuando = a[1] | a[2] ? ahora - 1000u : ahora;
        if (n > 3 && red_llega) red_llega((int)i, a + 3, (uint32_t)n - 3u);
    } else if (q == Q_ORDEN) { void (*const f)(int, const uint8_t *) = ro.da; ro.hay = 0; if (f) f(n, a); }
}
void Red_Paso(void)
{
    static uint32_t espera;
    uint8_t d[64], a[68];
    if (rq) { const int n = ic_red_got(a, sizeof a); if (n == -1) return; contesta(n, a); }
    if (!ic_red_state()) { red_hay = RED_NO; if (rh.va && ahora - rh.desde > 8000u) acaba(0); if (ro.hay) { rq = Q_ORDEN; contesta(-2, a); } return; }
    if (ro.hay) { pide(Q_ORDEN, ro.o, ro.d, ro.n, ro.ms, 0); return; }
    if (!re_ms || (int32_t)(ahora - re_ms) > 5000) { pide(Q_ESTADO, 0x50, 0, 0, 500, 150); if (rq) re_ms = ahora | 1u; return; }
    for (uint32_t i = 0; i < 2u; i++) {
        d[0] = (uint8_t)i; rq_i = i;
        if (rt[i].cierra) { pide(Q_CIERRA, 0x56, d, 1, 400, 150); return; }
        if (rt[i].st == RT_ABRE) { const uint32_t n = (uint32_t)strlen(rt[i].host); d[1] = (uint8_t)rt[i].puerto; d[2] = (uint8_t)(rt[i].puerto >> 8); memcpy(d + 3, rt[i].host, n); pide(Q_ABRE, 0x53, d, 3u + n, 12000, 0); return; }
        if (rt[i].sale) { const uint32_t n = rt[i].sale < 50u ? rt[i].sale : 50u; memcpy(d + 1, rt[i].out, n); pide(Q_MANDA, 0x54, d, 1u + n, 1500, 0); return; }
    }
    turno++;
    for (uint32_t k = 0; k < 3u; k++) {                  /* por turnos: lo que llega y la pagina */
        const uint32_t i = (turno + k) % 3u;
        if (i < 2u) { if (rt[i].st == RT_BIEN && ahora - rt[i].cuando > 250u) { d[0] = (uint8_t)i; d[1] = 56; rq_i = i; pide(Q_RECIBE, 0x55, d, 2, 400, 0); return; } }
        else if (rh.va == 1u) {
            const uint32_t q = (uint32_t)strlen(rh.u + rh.ur), n = q < 54u ? q : 54u;
            d[0] = (uint8_t)rh.id; d[1] = (uint8_t)rh.me; d[2] = 0; d[3] = (uint8_t)(rh.ur / 54u | (q <= 54u ? 0x80u : 0u)); memcpy(d + 4, rh.u + rh.ur, n);
            rq_n = n; pide(Q_PIDE, 0x51, d, 4u + n, 400, 0); return;
        } else if (rh.va == 2u && (!rh.baja || ahora - espera >= 150u)) {
            d[0] = (uint8_t)rh.id; for (int j = 0; j < 4; j++) d[1 + j] = (uint8_t)(red_n >> 8 * j);
            d[5] = 56; espera = ahora; pide(Q_LEE, 0x52, d, 6, 400, 150); return;
        }
    }
}
const char *Red_Halla(const char *t, const char *p) { for (; *t; t++) { uint32_t k = 0; while (p[k] && t[k] == p[k]) k++; if (!p[k]) return t; } return 0; }
/* ---- la hora de Internet: se guarda detras del numero de puertos, en BUS.TXT ---- */
static const char RUTA_BUS[] = "C:\\IC-705\\MODS\\BUS.TXT";
void Red_Hora(int si)
{
    char t[4] = "3"; int f = ic_file_open(RUTA_BUS, 0);
    if (f >= 0) { ic_file_read(f, t, 1); ic_file_close(f); }
    if (t[0] < '0' || t[0] > '3') t[0] = '3';
    t[1] = si ? 's' : 'n';
    ic_file_delete(RUTA_BUS); f = ic_file_open(RUTA_BUS, 1); if (f >= 0) { ic_file_write(f, t, 2); ic_file_close(f); }
    ic_red_clock(si);
}

