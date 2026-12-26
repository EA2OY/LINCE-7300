/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: RSID, lo que emite la app contra su propio receptor, con ruido.
 *   zig cc -O2 tests/test_rsid.c mods/texto/src/rsid.c -o rsid.exe && rsid.exe */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../mods/texto/src/rsid.h"
static const uint16_t cod[] = { 26, 39, 1, 2, 69, 70, 71, 72, 73, 75, 211, 55, 49 };
#define NC (sizeof cod / sizeof *cod)
static unsigned long long rs = 88172645463325252ull;
static double uni(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return ((rs >> 11) + 0.5) / 9007199254740992.0; }
static double gauss(void) { return sqrt(-2 * log(uni())) * cos(6.283185307 * uni()); }
/* ruido como el que da la radio en banda lateral: hasta 2,7 kHz, con la misma densidad */
static double ruido(void)
{
    static double z[63], c[63]; static int p;
    if (!c[31]) for (int i = 0; i < 63; i++) { const double t = i - 31; c[i] = (t ? sin(2 * 3.14159265 * 0.225 * t) / (3.14159265 * t) : 0.45) * (0.54 + 0.46 * cos(3.14159265 * t / 32)); }
    z[p = (p + 1) % 63] = gauss();
    double y = 0; for (int i = 0; i < 63; i++) y += c[i] * z[(p + i) % 63];
    return y;
}
static int veces, cual; static int32_t donde;
static void oye(uint32_t k, int32_t hz) { veces++; cual = (int)k; donde = hz; }
int main(int na, char **a)
{
    if (na > 1) {                                        /* rsid emite CODIGO HZ x.s16 | rsid lee x.s16, a 8 kHz */
        static int16_t s[2400000]; static float y[120]; int n = 0, fin = 0;
        FILE *f = fopen(a[na - 1], a[1][0] == 'e' ? "wb" : "rb");
        if (!f) return 2;
        if (a[1][0] == 'e') { Rs_Emite((uint16_t)atoi(a[2]), atoi(a[3])); while (!fin) s[n++] = Rs_Muestra(&fin); fwrite(s, 2, (size_t)n, f); return fclose(f); }
        n = (int)fread(s, 2, 2400000, f); fclose(f);
        void *r = malloc(Rs_Bytes()); Rs_Init(r, cod, NC, oye);
        for (int i = 0, v = 0; i < n - 160; i += 80) {
            for (int j = 0; j < 120; j++) { const int q = i + j * 2 / 3; y[j] = (float)(s[q] + (s[q + 1] - s[q]) * (j * 2 % 3) / 3.0 + 200 * ruido()) / 32768.0f; }
            Rs_Feed(r, y, 120); if (veces > v) { v = veces; printf("%d %d\n", cod[cual], donde); }
        }
        return 0;
    }
    static float x[40000]; static double e[20000];
    void *m = malloc(Rs_Bytes()); int fallo = 0;
    for (int snr = -8; snr >= -18; snr -= 2) {
        int bien = 0, mal = 0;
        for (int k = 0; k < 104; k++) {
            const int hz = 400 + (int)(uni() * 2100); int fin = 0, n = 0, van = 0;
            const uint32_t largo = Rs_Emite(cod[k % NC], hz);
            while (!fin && n < 20000) e[n++] = Rs_Muestra(&fin) / 16000.0;
            if ((uint32_t)n != largo) { fallo = 1; printf("MAL largo %d %u\n", n, (unsigned)largo); }
            const double de = uni() * 3000, amp = sqrt(2 * pow(10, snr / 10.0) * 2500 / 6000);
            for (int i = 0; i < 40000; i++) {
                const double t = i / 1.5 - de; const int j = (int)floor(t);
                x[i] = (float)(0.05 * (ruido() + (j >= 0 && j < n - 1 ? amp * (e[j] + (e[j + 1] - e[j]) * (t - j)) : 0)));
            }
            Rs_Init(m, cod, NC, oye); veces = 0;
            for (int i = 0; i + 120 <= 40000; i += 120) { Rs_Feed(m, x + i, 120); if (veces > van) { van = veces; if (cual == k % (int)NC && abs(donde - hz) <= 6) bien++; else mal++; } }
        }
        printf("SNR %d dB: %d de 104, mal %d\n", snr, bien, mal); if (mal || (snr >= -12 && bien < 97)) fallo = 1;
    }
    Rs_Init(m, cod, NC, oye); veces = 0;
    for (int i = 0; i < 6000 * 10; i++) { for (int j = 0; j < 120; j++) x[j] = (float)(0.05 * ruido()); Rs_Feed(m, x, 120); }
    printf("ruido 10 min: %d falsos\n", veces); fallo |= veces;
    printf("RESULTADO: RSID %s\n", fallo ? "FAIL" : "PASS"); return fallo;
}
