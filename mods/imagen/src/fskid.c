/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver fskid.h. El formato, comprobado con los fuentes de MMSSTV y de slowrx. */
#include "fskid.h"
#include <math.h>
#include <string.h>
#define VEN  144u                                        /* 12 ms, medio bit: aguanta que la radio este 60 Hz fuera de sitio */
#define PASO 33u                                         /* ocho miradas por bit; cada una lleva su propia lectura */
static float zc[2][VEN], zs[2][VEN], sc[2], ss[2];
static uint32_t zp, np, turno, ang[2];
static struct { uint32_t reg, bits, n, x; char t[FSK_MAX + 1u]; uint8_t dentro; } f[8];

void Fsk_Empieza(void)
{
    memset(zc, 0, sizeof zc);
    memset(zs, 0, sizeof zs);
    memset(f, 0, sizeof f);
    sc[0] = sc[1] = ss[0] = ss[1] = 0.0f;
    zp = np = turno = ang[0] = ang[1] = 0;
}

static int vale(const char *t, uint32_t n)               /* un indicativo: letras, cifras y /, con al menos una letra y una cifra */
{
    uint32_t l = 0, c = 0;
    for (uint32_t i = 0; i < n; i++) {
        if (t[i] >= 'A' && t[i] <= 'Z') l++;
        else if (t[i] >= '0' && t[i] <= '9') c++;
        else if (t[i] != '/' && t[i] != '-') return 0;
    }
    return n >= 3u && l && c;
}

static int un_bit(uint32_t k, uint32_t b, char *out)
{
    f[k].reg = (f[k].reg >> 1 | b << 11) & 0xFFFu;       /* las dos ultimas letras de 6 bits */
    if (!f[k].dentro) {
        if (f[k].reg != (0x20u | 0x2Au << 6))            /* el tono de espera y su bit de arranque hacen de 20 */
            return 0;
        f[k].dentro = 1;
        f[k].bits = f[k].n = f[k].x = 0;
        return 0;
    }
    if (++f[k].bits < 6u)
        return 0;
    f[k].bits = 0;
    const uint32_t c = f[k].reg >> 6;
    if (f[k].dentro == 2u) {                             /* la suma */
        f[k].dentro = 0;
        f[k].t[f[k].n] = 0;
        if (c != f[k].x || !vale(f[k].t, f[k].n))
            return 0;
        strcpy(out, f[k].t);
        return 1;
    }
    if (c == 1u) {
        f[k].dentro = 2;
    } else if (f[k].n == FSK_MAX) {
        f[k].dentro = 0;
    } else {
        f[k].x ^= c;
        f[k].t[f[k].n++] = (char)(c + 32u);
    }
    return 0;
}

int Fsk_Oye(const float *x, uint32_t n, char out[FSK_MAX + 1u])
{
    static const uint32_t inc[2] = { 680034441u, 751616987u };      /* 1900 y 2100 Hz: f / 12000 x 2^32 */
    for (uint32_t i = 0; i < n; i++) {
        for (uint32_t k = 0; k < 2u; k++) {
            const float a = 1.4629180792e-9f * (float)(int32_t)ang[k], c = x[i] * cosf(a), s = x[i] * sinf(a);
            ang[k] += inc[k];
            sc[k] += c - zc[k][zp];
            ss[k] += s - zs[k][zp];
            zc[k][zp] = c;
            zs[k][zp] = s;
        }
        zp = zp + 1u == VEN ? 0u : zp + 1u;
        if (++np < PASO)
            continue;
        np = 0;
        turno = (turno + 1u) & 7u;
        if (un_bit(turno, sc[0] * sc[0] + ss[0] * ss[0] > sc[1] * sc[1] + ss[1] * ss[1], out))
            return 1;
    }
    return 0;
}

float Fsk_Dura(const char *call) { return call[0] ? 122.0f + 132.0f * (float)(strlen(call) + 3u) + 100.0f : 0.0f; }

float Fsk_Nota(const char *call, float t)
{
    const uint32_t n = (uint32_t)strlen(call);
    if (t < 100.0f)
        return 2100.0f;
    if (t < 122.0f)
        return 1900.0f;
    const uint32_t b = (uint32_t)((t - 122.0f) / 22.0f), k = b / 6u;
    if (k >= n + 3u)
        return 1500.0f;
    uint32_t c = 0x2Au;
    if (k == n + 1u) {
        c = 1u;
    } else if (k == n + 2u) {
        c = 0;
        for (uint32_t i = 0; i < n; i++)
            c ^= (uint32_t)(call[i] - 32) & 63u;
    } else if (k) {
        c = (uint32_t)(call[k - 1u] - 32) & 63u;
    }
    return c >> (b % 6u) & 1u ? 1900.0f : 2100.0f;
}
