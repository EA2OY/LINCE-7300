/* SPDX-License-Identifier: GPL-3.0-or-later
 * EA2OY: JTTY en el PC. vectores: los de la especificacion; texto: ida y vuelta; curva: sensibilidad; ruido: falsos; varias: a la vez;
 * tonos "texto": los de cada trama; onda "texto" hz salida.s16; oye archivo.s16 (8 kHz).   Se compila con tests/compilar_jtty.sh */
#include "../mods/jtty/src/jtty.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static int16_t anillo[JT_ANILLO];
static volatile uint32_t wr;
static char ult[64][100]; static float ult_hz[64]; static int ult_snr[64], n_ult, habla;
static void sale(const Jt_Msg *m)
{
    if (!m->acabado) return;
    if (habla) printf("%7.2f s  %6.1f Hz %4d dB %s%s\n", m->ini / 8000.0, m->hz, m->snr, m->text, m->hueco ? "  [hueco]" : "");
    if (n_ult < 64) { strcpy(ult[n_ult], m->text); ult_hz[n_ult] = m->hz; ult_snr[n_ult++] = m->snr; }
}
static float gauss(void) { static float g; static int h; if (h) { h = 0; return g; } float u, v, s; do { u = 2.0f * rand() / RAND_MAX - 1; v = 2.0f * rand() / RAND_MAX - 1; s = u * u + v * v; } while (s >= 1 || s == 0); s = sqrtf(-2 * logf(s) / s); g = v * s; h = 1; return u * s; }
static void mete(const float *x, int n) { for (int i = 0; i < n; i++) { float v = x[i]; anillo[wr % JT_ANILLO] = (int16_t)(v > 32000 ? 32000 : v < -32000 ? -32000 : v); wr++; if (wr % 256 == 0) for (int k = 0; k < 3; k++) Jt_Vuelta(&wr); } }
static int suma(float *x, int n, int de, const char *t, float hz, float snr, float sig)      /* la potencia media de la senal contra el ruido en 2500 Hz */
{
    jtty_payload_t p[JTTY_MAX_FRAMES]; int k = jtty_pack_text(t, p, 0, 0), fin = 0; Jt_Emite(p, (uint32_t)k, hz);
    const float a = sig * sqrtf(2.0f * powf(10, snr / 10) * 2500.0f / 4000.0f) / 14000.0f;
    for (int i = de; i < n; i++) { float v = (float)Jt_Muestra(&fin); if (fin) break; x[i] += a * v; }
    return k;
}
int main(int argc, char **v)
{
    static float x[8000 * 60]; int mal = 0; const char *q = argc > 1 ? v[1] : "texto";
    Jt_Init(calloc(1, Jt_Bytes()), anillo, sale); srand(7);
    if (!strcmp(q, "vectores")) {
        static const struct { const char *t; unsigned long long h; } g[] = { { "CQ K1ABC CQ", 0x026F78D41 }, { "599 123", 0x20007B009 }, { "599 CA", 0x2001BA019 }, { "599 05 NWT", 0x00B790D29 }, { "1D EMA", 0x082C58029 }, { "599 156 1749", 0x204E42D39 }, { "AGN?", 0x49 }, { "FN42", 0x04A198049 }, { "HELLO", 0x11395558D } };
        for (unsigned i = 0; i < sizeof g / sizeof *g; i++) { jtty_atom_t a; int ok = jtty_source_decode(g[i].h, &a) && !strcmp(a.text, g[i].t) && a.eom; printf("%-14s %s\n", g[i].t, ok ? "bien" : "MAL"); mal += !ok; }
        jtty_payload_t p[16]; static const struct { const char *t; int n; } c[] = { { "CQ EA2OY CQ", 1 }, { "WB9XYZ TU CQ KA1ABC CQ", 2 }, { "WB9XYZ 599 123", 2 }, { "599 FN42", 1 }, { "599 001", 1 }, { "599 05", 2 }, { "599 BRUCE", 2 }, { "EA2OY", 1 } };
        for (unsigned i = 0; i < sizeof c / sizeof *c; i++) { int n = jtty_pack_text(c[i].t, p, 0, 0); printf("%-24s %d tramas %s\n", c[i].t, n, n == c[i].n ? "bien" : "MAL"); mal += n != c[i].n; }
        for (int i = 0; i < 20000; i++) { char t[81], nn[81], m[81] = ""; int l = 1 + rand() % 80; for (int k = 0; k < l; k++) t[k] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ +-./?     599 CQ TU"[rand() % 57]; t[l] = 0; int n = jtty_pack_text(t, p, nn, 81); for (int k = 0; k < n; k++) { jtty_atom_t a; if (!jtty_source_decode(p[k], &a) || a.eom != (k == n - 1)) mal++; jtty_source_append(m, &a); } if (n > 16 || strcmp(m, nn)) mal++; }
    } else if (!strcmp(q, "tonos")) { jtty_payload_t p[16]; int n = jtty_pack_text(v[2], p, 0, 0); for (int i = 0; i < n; i++) { uint8_t t[JTTY_NSYM]; jtty_frame_tones(p[i], t); for (int k = 0; k < JTTY_NSYM; k++) putchar('0' + t[k]); puts(""); } return 0;
    } else if (!strcmp(q, "onda")) { jtty_payload_t p[16]; int n = jtty_pack_text(v[2], p, 0, 0), fin = 0; Jt_Emite(p, (uint32_t)n, (float)atof(v[3])); FILE *f = fopen(v[4], "wb"); while (!fin) { int16_t s = Jt_Muestra(&fin); fwrite(&s, 2, 1, f); } fclose(f); return 0;
    } else if (!strcmp(q, "oye")) { FILE *f = fopen(v[2], "rb"); int16_t s[256]; int n; habla = 1; while ((n = (int)fread(s, 2, 256, f)) > 0) { for (int i = 0; i < n; i++) x[i] = s[i]; mete(x, n); } memset(x, 0, sizeof x); for (int i = 0; i < 8000 * 6; i++) x[i] = gauss(); mete(x, 8000 * 6); return 0;
    } else if (!strcmp(q, "curva")) {
        for (int s = -4; s >= -14; s--) { int ok = 0, tr = 0, falso = 0; clock_t c = clock();
            for (int k = 0; k < 40; k++) { n_ult = 0; for (int i = 0; i < 8000 * 8; i++) x[i] = 500 * gauss(); suma(x, 8000 * 8, 4000 + rand() % 2000, "EA1ABC 599 123", 300.0f + rand() % 2200, (float)s, 500); mete(x, 8000 * 8); int si = 0; for (int i = 0; i < n_ult; i++) if (!strcmp(ult[i], "EA1ABC 599 123")) si = 1; else if (strstr(ult[i], "EA1ABC") || strstr(ult[i], "599 123")) tr++; else falso++; ok += si; }
            printf("%4d dB: %3d %% enteros, %d a medias, %d falsos   (%.1f ms por s)\n", s, ok * 100 / 40, tr, falso, 1000.0 * (clock() - c) / CLOCKS_PER_SEC / 320); if (s >= -8 && ok < 38) mal++; }
    } else if (!strcmp(q, "ruido")) { habla = 1; for (int k = 0; k < 60; k++) { for (int i = 0; i < 8000 * 30; i++) x[i] = 500 * gauss(); mete(x, 8000 * 30); } printf("falsos en 30 minutos: %d\n", n_ult); mal = n_ult > 3;
    } else if (!strcmp(q, "varias")) {
        static const char *t[8] = { "CQ EA1ABC CQ", "DL1AAA TU CQ G4XYZ CQ", "F5XYZ 599 IN91", "TEST DE LINCE 7300 CON UN TEXTO LARGO, COMO DE TECLADO: 73!", "TU NOW K1ABC 599 045", "1D EMA", "EA2OY AGN?", "HELLO WORLD" };
        for (int i = 0; i < 8000 * 32; i++) x[i] = 300 * gauss(); int n = 0;
        for (int i = 0; i < 8; i++) n += suma(x, 8000 * 32, 3000 + 1777 * i, t[i], 350.0f + 290 * i, i & 1 ? 3 : -4, 300);
        habla = 1; clock_t c = clock(); mete(x, 8000 * 32); printf("%d tramas en 32 s; %.1f ms por s\n", n, 1000.0 * (clock() - c) / CLOCKS_PER_SEC / 32);
        for (int i = 0; i < 8; i++) { int si = 0; for (int k = 0; k < n_ult; k++) si |= !strcmp(ult[k], t[i]) && fabsf(ult_hz[k] - 350 - 290 * i) < 3; if (!si) { mal++; printf("FALTA %s\n", t[i]); } }
        if (n_ult != 8) mal++;
    }
    printf("RESULTADO: jtty %s %s\n", q, mal ? "FAIL" : "PASS"); return mal != 0;
}
