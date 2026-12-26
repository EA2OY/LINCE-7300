/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: FSKID de ida y vuelta, con ruido y sin nada.
 *   cc -O2 tests/test_fskid.c mods/imagen/src/fskid.c -lm && ./a.out */
#include "../mods/imagen/src/fskid.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static float ruido(void) { float s = 0; for (int i = 0; i < 12; i++) s += (float)rand() / RAND_MAX; return s - 6.0f; }
static int prueba(const char *call, float amp, float sig, float desvio, char *out)
{
    static float x[12000 * 8];
    double f = 0; const float d = Fsk_Dura(call); int n = 0;
    for (int i = 0; i < 12000 * 7; i++) {
        const float t = (i - 6000) / 12.0f;
        f += 6.283185307 * ((t >= 0 && t < d ? Fsk_Nota(call, t) : 1500.0f) + desvio) / 12000.0;
        x[n++] = (d > 0 ? amp * sinf((float)fmod(f, 6.283185307)) : 0) + sig * ruido();
    }
    Fsk_Empieza();
    out[0] = 0;
    for (int i = 0; i + 120 <= n; i += 120) if (Fsk_Oye(x + i, 120, out)) return 1;
    return 0;
}
int main(void)
{
    const char *c[] = { "EA2OY", "F/EA2OY/P", "G4ABC", "VK9/K1ABC", "3D2AG", "W1AW" };
    char o[FSK_MAX + 1]; int mal = 0;
    for (float sig = 0.0f; sig < 2.1f; sig += 0.5f) {
        int ok = 0, tot = 0;
        for (int i = 0; i < 6; i++) for (int d = -40; d <= 40; d += 20) { tot++; ok += prueba(c[i], 0.5f, 0.5f * sig, (float)d, o) && !strcmp(o, c[i]); }
        printf("ruido %.1f: %d de %d\n", sig, ok, tot);
        if (sig < 0.6f && ok != tot) mal++;
    }
    int falsos = 0;
    for (int i = 0; i < 300; i++) if (prueba("", 0, 0.3f, 0, o)) { falsos++; printf("falso: %s\n", o); }
    printf("falsos con ruido solo: %d en 35 minutos\nRESULTADO: fskid %s\n", falsos, mal || falsos > 1 ? "FAIL" : "PASS");
    return mal || falsos > 1;
}
