/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: el YM2610 de EMULA NEO, con notas y muestras de las que se sabe el resultado. Lo compila tests/test_ym2610.py */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../mods/emula/src/emu.h"
#include "../mods/neogeo/src/ym2610.h"
static uint8_t rom[PG * 16]; static uint8_t *tab[16]; uint8_t **rom_tabla = tab; uint8_t *Pg(uint32_t n) { return tab[n] = rom + n * PG; }
static Ym2610 y; static int mal; static double s[16000];
static void w(int b, int r, int v) { Yo_Escribe(&y, (uint32_t)b * 2u, (uint8_t)r); Yo_Escribe(&y, (uint32_t)b * 2u + 1u, (uint8_t)v); }
static double hz(int n, double *amp)                     /* la frecuencia mas fuerte, afinando alrededor */
{
    double mf = 0, mp = 0;
    for (double paso = 1, a = 60, b = 3900; paso > 0.02; paso /= 8) {
        mp = 0;
        for (double f = a; f <= b; f += paso) { double c = 0, d = 0; for (int i = 0; i < n; i++) { const double h = 0.5 - 0.5 * cos(2 * M_PI * i / n); c += h * s[i] * cos(2 * M_PI * f * i / 8000); d += h * s[i] * sin(2 * M_PI * f * i / 8000); } const double p = c * c + d * d; if (p > mp) { mp = p; mf = f; } }
        a = mf - paso; b = mf + paso;
    }
    *amp = sqrt(mp) * 4 / n; return mf;
}
static void saca(int n) { for (int i = 0; i < 400; i++) Yo_Muestra(&y); for (int i = 0; i < n; i++) s[i] = Yo_Muestra(&y); }
static void nota(const char *q, double f, double tol, double a0, double a1) { double a; const double h = hz(4000, &a); const int ok = fabs(h - f) < tol && a >= a0 && a <= a1; if (!ok) mal++; printf("%s %s: %.2f Hz (debe %.2f), amplitud %.0f\n", ok ? "bien" : "MAL", q, h, f, a); }
static void debe(int v, const char *t) { if (!v) mal++; printf("%s %s\n", v ? "bien" : "MAL", t); }
static const int P[49] = { 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552 };
static void mete(uint8_t *d, int i, int n) { d[i / 2] |= (uint8_t)(i & 1 ? n : n << 4); }
int main(void)
{
    ym_va = 0; ym_vb = PG * 4; ym_na = PG * 4; ym_nb = PG * 8;
    { static const int I[8] = { -1, -1, -1, -1, 2, 5, 7, 9 }; int v = 0, st = 0;      /* A: 500 Hz a 18518 por segundo, desde 100 */
      for (int i = 0; i < 40000; i++) { const double q = 1500 * sin(2 * M_PI * 500 * i / 18518.5); int mj = 0; double me = 1e9; for (int n = 0; n < 16; n++) { int e = (2 * (n & 7) + 1) * P[st] / 8; e = v + (n & 8 ? -e : e); if (e > 2047 || e < -2048) continue; if (fabs(e - q) < me) { me = fabs(e - q); mj = n; } }
          const int e = (2 * (mj & 7) + 1) * P[st] / 8; v += mj & 8 ? -e : e; st += I[mj & 7]; if (st < 0) st = 0; if (st > 48) st = 48; mete(rom + 256, i, mj); } }
    { static const int G[8] = { 57, 57, 57, 57, 77, 102, 128, 153 }; int v = 0, st = 127;      /* B: 440 Hz a 16000 por segundo */
      for (int i = 0; i < 60000; i++) { const double q = 20000 * sin(2 * M_PI * 440 * i / 16000); int mj = 0; double me = 1e9; for (int n = 0; n < 16; n++) { int e = (2 * (n & 7) + 1) * st / 8; e = v + (n & 8 ? -e : e); if (fabs(e - q) < me) { me = fabs(e - q); mj = n; } }
          const int e = (2 * (mj & 7) + 1) * st / 8; v += mj & 8 ? -e : e; st = st * G[mj & 7] / 64; if (st < 127) st = 127; if (st > 24576) st = 24576; mete(rom + PG * 4, i, mj); } }
    Yo_Reinicia(&y); w(0, 0, 284 & 255); w(0, 1, 1); w(0, 7, 0x3E); w(0, 8, 15); saca(4000); nota("tono, periodo 284", 125000.0 / 284, 0.6, 1000, 6000);
    Yo_Reinicia(&y); w(0, 0, 142); w(0, 7, 0x3E); w(0, 8, 9); saca(4000); nota("tono, volumen 9", 125000.0 / 142, 0.9, 100, 900);
    Yo_Reinicia(&y); w(0, 7, 0x3F); w(0, 8, 16); w(0, 11, 71); w(0, 12, 0); w(0, 13, 8); saca(4000);      /* 2 MHz / 256 / 71 */
    nota("envolvente en sierra", 2e6 / 256 / 71, 0.5, 100, 6000);
    Yo_Reinicia(&y); w(0, 0x31 + 12, 1); w(0, 0x51 + 12, 31); w(0, 0x81 + 12, 15); w(0, 0x41, 127); w(0, 0x45, 127); w(0, 0x49, 127); w(0, 0x4D, 0); w(0, 0x3D, 1); w(0, 0x5D, 31); w(0, 0x8D, 15); w(0, 0xB1, 7); w(0, 0xB5, 0xC0);
    w(0, 0xA5, 4 << 3 | 1038 >> 8); w(0, 0xA1, 1038 & 255); w(0, 0x28, 0xF1); saca(4000); nota("FM, La 4", 1038.0 * 8 * 55555.556 / 1048576, 0.6, 2000, 9000);
    Yo_Reinicia(&y); w(1, 0x10, 1); w(1, 0x18, 0); w(1, 0x20, 60); w(1, 0x28, 0); w(1, 8, 0xDF); w(1, 1, 63); w(1, 0, 1); saca(4000); nota("muestra A", 500, 0.6, 9000, 12500); debe(!(Yo_Lee(&y, 2) & 1), "la A aun no ha acabado"); for (int i = 0; i < 12000; i++) Yo_Muestra(&y); debe(Yo_Lee(&y, 2) & 1, "la A avisa al acabar");
    Yo_Reinicia(&y); w(1, 0x10, 1); w(1, 0x20, 60); w(1, 8, 0xD7); w(1, 1, 63); w(1, 0, 1); saca(4000); nota("muestra A, 6 dB menos", 500, 0.6, 4500, 6250);
    { const int d = (int)(16000 / 55555.556 * 65536 + 0.5); Yo_Reinicia(&y); w(0, 0x12, 0); w(0, 0x14, 100); w(0, 0x19, d & 255); w(0, 0x1A, d >> 8); w(0, 0x1B, 255); w(0, 0x11, 0xC0); w(0, 0x10, 0x80); saca(4000); nota("muestra B", 440, 0.5, 8500, 10800);
      const int e = d / 4; Yo_Reinicia(&y); w(0, 0x14, 100); w(0, 0x19, e & 255); w(0, 0x1A, e >> 8); w(0, 0x1B, 255); w(0, 0x11, 0xC0); w(0, 0x10, 0x90); saca(4000); nota("muestra B, dos octavas abajo", 110, 0.5, 8500, 10800); }
    Yo_Reinicia(&y); w(0, 0x24, (1024 - 100) >> 2); w(0, 0x25, 0); w(0, 0x26, 256 - 10); w(0, 0x27, 0x0F);
    { int a = 0, b = 0; for (int i = 0; i < 55556 / 7; i++) { Ym_Linea(&y.fm, 7 * 256); const int e = Yo_Lee(&y, 0); if (e & 1) { a++; w(0, 0x27, 0x1F); } if (e & 2) { b++; w(0, 0x27, 0x2F); } } printf("relojes por segundo: A %d (debe 555), B %d (debe 347)\n", a, b); debe(abs(a - 555) < 3 && abs(b - 347) < 3, "relojes"); }
    printf("RESULTADO: %s\n", mal ? "FAIL" : "PASS"); return mal != 0;
}
