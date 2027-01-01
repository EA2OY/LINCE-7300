/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: URL y lector de respuestas VOACAP (fetchBandConditions.pl de ohb.hamclock.app). Sin %f ni sscanf/strtof */
#ifndef VOA_PROTO_H
#define VOA_PROTO_H
#include <math.h>
#include <stdint.h>
#include <string.h>

#define VOA_N_POT  7u
#define VOA_N_ANT  6u
#define VOA_N_MODO 7u
#define VOA_N_BAN  9u

static const uint16_t VOA_POT_W[VOA_N_POT] = { 5, 10, 25, 50, 100, 500, 1000 };
static const uint16_t VOA_ANT_ID[VOA_N_ANT] = { 1047, 1046, 1048, 1052, 1068, 0 };
static const char *const VOA_ANT_ES[VOA_N_ANT] = { "Dipolo", "Vertical", "Yagi", "L invertida", "V inclinada", "Isotrópica" };
static const char *const VOA_ANT_EN[VOA_N_ANT] = { "Dipole", "Vertical", "Yagi", "Inverted L", "Sloper", "Isotropic" };
static const uint8_t VOA_MODO_ID[VOA_N_MODO] = { 38, 19, 13, 17, 22, 3, 49 };
static const char *const VOA_MODO_NOM[VOA_N_MODO] = { "SSB", "CW", "FT8", "FT4", "RTTY", "WSPR", "AM" };
static const char *const VOA_BANDAS[VOA_N_BAN] = { "80m", "60m", "40m", "30m", "20m", "17m", "15m", "12m", "10m" };

static inline char *voa_add_s(char *p, char *lim, const char *s)
{
    if (!p) return 0;
    while (*s) {
        if (p >= lim) return 0;
        *p++ = *s++;
    }
    return p;
}

static inline char *voa_add_u(char *p, char *lim, uint32_t v)
{
    char t[12];
    uint32_t k = 0;
    if (!p) return 0;
    do { t[k++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    if ((uint32_t)(lim - p) < k) return 0;
    while (k) *p++ = t[--k];
    return p;
}

static inline char *voa_add_deg(char *p, char *lim, float deg)
{
    if (!p) return 0;
    if (deg > 180.f) deg = 180.f;
    if (deg < -180.f) deg = -180.f;
    const long c = lroundf(deg * 100.f);
    uint32_t u;
    if (c < 0) {
        if (p >= lim) return 0;
        *p++ = '-';
        u = (uint32_t)(-c);
    } else {
        u = (uint32_t)c;
    }
    p = voa_add_u(p, lim, u / 100u);
    if (!p || lim - p < 3) return 0;
    *p++ = '.';
    *p++ = (char)('0' + (u / 10u) % 10u);
    *p++ = (char)('0' + u % 10u);
    return p;
}

/* Construye la URL GET para ohb.hamclock.app; devuelve su longitud o 0 si no cabe */
static inline uint32_t voa_url(char *out, uint32_t cap, int year, int month, float tx_lat, float tx_lng,
    float rx_lat, float rx_lng, int utc, int path, uint32_t pow_w, uint32_t mode_id, uint32_t ant_id, int ant_az)
{
    if (!out || cap < 2u) return 0;
    char *lim = out + cap - 1u;
    char *p = out;
    if (year < 1970) year = 2026;
    if (month < 1) month = 1; else if (month > 12) month = 12;
    utc = ((utc % 24) + 24) % 24;
    path = path ? 1 : 0;
    ant_az = ((ant_az % 360) + 360) % 360;

    p = voa_add_s(p, lim, "http://ohb.hamclock.app/ham/HamClock/fetchBandConditions.pl?YEAR=");
    p = voa_add_u(p, lim, (uint32_t)year);
    p = voa_add_s(p, lim, "&MONTH=");
    p = voa_add_u(p, lim, (uint32_t)month);
    p = voa_add_s(p, lim, "&TXLAT=");
    p = voa_add_deg(p, lim, tx_lat);
    p = voa_add_s(p, lim, "&TXLNG=");
    p = voa_add_deg(p, lim, tx_lng);
    p = voa_add_s(p, lim, "&RXLAT=");
    p = voa_add_deg(p, lim, rx_lat);
    p = voa_add_s(p, lim, "&RXLNG=");
    p = voa_add_deg(p, lim, rx_lng);
    p = voa_add_s(p, lim, "&UTC=");
    p = voa_add_u(p, lim, (uint32_t)utc);
    p = voa_add_s(p, lim, "&PATH=");
    p = voa_add_u(p, lim, (uint32_t)path);
    p = voa_add_s(p, lim, "&POW=");
    p = voa_add_u(p, lim, pow_w);
    p = voa_add_s(p, lim, "&MODE=");
    p = voa_add_u(p, lim, mode_id);
    p = voa_add_s(p, lim, "&TOA=3.0");
    if (ant_id) {
        p = voa_add_s(p, lim, "&ANTDEDXCONTROL=1&ANTDEINDEX=");
        p = voa_add_u(p, lim, ant_id);
        p = voa_add_s(p, lim, "&ANTDEAZ=");
        p = voa_add_u(p, lim, (uint32_t)ant_az);
    }
    if (!p) { out[0] = 0; return 0; }
    *p = 0;
    return (uint32_t)(p - out);
}

/* Lee un numero 0.00..1.00 en entero 0..100 (saturado). Devuelve 1 si vale */
static inline int voa_parse_pct(const char **pp, const char *fin, uint8_t *out)
{
    const char *p = *pp;
    int neg = 0, hay = 0;
    uint32_t ent = 0, d1 = 0, d2 = 0, d3 = 0;
    while (p < fin && (*p == ' ' || *p == '\t')) p++;
    if (p < fin && (*p == '-' || *p == '+')) { neg = *p == '-'; p++; }
    while (p < fin && *p >= '0' && *p <= '9') {
        hay = 1;
        if (ent < 1000u) ent = ent * 10u + (uint32_t)(*p - '0');
        p++;
    }
    if (p < fin && *p == '.') {
        p++;
        uint32_t nd = 0;
        while (p < fin && *p >= '0' && *p <= '9') {
            hay = 1;
            const uint32_t d = (uint32_t)(*p - '0');
            if (nd == 0u) d1 = d;
            else if (nd == 1u) d2 = d;
            else if (nd == 2u) d3 = d;
            nd++;
            p++;
        }
    }
    if (!hay) return 0;
    while (p < fin && (*p == ' ' || *p == '\t')) p++;
    uint32_t v = 0;
    if (!neg) {
        v = ent * 100u + d1 * 10u + d2 + (d3 >= 5u ? 1u : 0u);
        if (v > 100u) v = 100u;
    }
    *out = (uint8_t)v;
    *pp = p;
    return 1;
}

static inline int voa_parse_9(const char *p, const char *fin, uint8_t out[VOA_N_BAN])
{
    uint8_t tmp[VOA_N_BAN];
    for (uint32_t i = 0; i < VOA_N_BAN; i++) {
        if (!voa_parse_pct(&p, fin, &tmp[i])) return 0;
        if (i + 1u < VOA_N_BAN) {
            if (p >= fin || *p != ',') return 0;
            p++;
        }
    }
    while (p < fin && (*p == ' ' || *p == '\t')) p++;
    if (p != fin) return 0;
    memcpy(out, tmp, VOA_N_BAN);
    return 1;
}

/* Parsea las 26 lineas de fetchBandConditions.pl: linea 1 = hora 0, linea 2 = metadatos (S=<ssn>),
 * lineas 3..26 = horas 1..23 y 0. Devuelve 1 si obtuvo al menos linea 1 y horas 1..23. */
static inline int voa_parse(const char *txt, uint32_t len, uint8_t rel[24][VOA_N_BAN], int *ssn)
{
    memset(rel, 0, 24u * VOA_N_BAN);
    if (ssn) *ssn = 0;
    if (!txt || !len) return 0;

    const char *p = txt, *const end = txt + len;
    uint32_t line = 0, mask = 0;
    int l0_ok = 0;

    while (p < end) {
        const char *l0 = p;
        while (p < end && *p != '\n' && *p != '\r') p++;
        const char *l1 = p;
        while (p < end && (*p == '\r' || *p == '\n')) {
            const char c = *p++;
            if (c == '\n') break;
            if (c == '\r' && p < end && *p == '\n') { p++; break; }
        }
        if (l0 == l1 && line >= 2u) continue;

        if (line == 0u) {
            if (voa_parse_9(l0, l1, rel[0])) { l0_ok = 1; mask |= 1u; }
        } else if (line == 1u) {
            for (const char *q = l0; q + 2 < l1; q++) {
                if (q[0] == 'S' && q[1] == '=' && q[2] >= '0' && q[2] <= '9') {
                    int v = 0;
                    q += 2;
                    while (q < l1 && *q >= '0' && *q <= '9' && v < 10000) v = v * 10 + (*q++ - '0');
                    if (ssn) *ssn = v;
                    break;
                }
            }
        } else {
            const char *q = l0;
            while (q < l1 && (*q == ' ' || *q == '\t')) q++;
            if (q < l1 && *q >= '0' && *q <= '9') {
                uint32_t h = 0;
                while (q < l1 && *q >= '0' && *q <= '9' && h < 100u) h = h * 10u + (uint32_t)(*q++ - '0');
                if (h < 24u && q < l1 && (*q == ' ' || *q == '\t')) {
                    while (q < l1 && (*q == ' ' || *q == '\t')) q++;
                    if (voa_parse_9(q, l1, rel[h])) mask |= 1u << h;
                }
            }
        }
        line++;
    }
    return l0_ok && (mask & 0x00FFFFFFu) == 0x00FFFFFFu;
}

/* Mejor banda en h_ahora y mejor (hora, banda) del dia */
static inline void voa_mejor(const uint8_t rel[24][VOA_N_BAN], int h_ahora,
    int *b_ahora, int *p_ahora, int *h_mejor, int *b_mejor, int *p_mejor)
{
    const int h = ((h_ahora % 24) + 24) % 24;
    int ba = 0, pa = -1, hm = h, bm = 0, pm = -1;
    for (int b = 0; b < (int)VOA_N_BAN; b++) {
        if ((int)rel[h][b] > pa) { pa = rel[h][b]; ba = b; }
    }
    for (int hh = 0; hh < 24; hh++) {
        for (int b = 0; b < (int)VOA_N_BAN; b++) {
            if ((int)rel[hh][b] > pm) { pm = rel[hh][b]; hm = hh; bm = b; }
        }
    }
    if (b_ahora) *b_ahora = ba;
    if (p_ahora) *p_ahora = pa < 0 ? 0 : pa;
    if (h_mejor) *h_mejor = hm;
    if (b_mejor) *b_mejor = bm;
    if (p_mejor) *p_mejor = pm < 0 ? 0 : pm;
}

#endif
