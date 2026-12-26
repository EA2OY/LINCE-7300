/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver balizas.h */
#include "balizas.h"
#include <math.h>
#include <string.h>

const Baliza bal[BAL_N] = {
    { "4U1UN", "NUEVA YORK", "NEW YORK", "FN30" }, { "VE8AT", "CANADA", "CANADA", "CP38" }, { "W6WX", "CALIFORNIA", "CALIFORNIA", "CM97" },
    { "KH6RS", "HAWAI", "HAWAII", "BL10" }, { "ZL6B", "N. ZELANDA", "N. ZEALAND", "RE78" }, { "VK6RBP", "AUSTRALIA", "AUSTRALIA", "OF87" },
    { "JA2IGY", "JAPON", "JAPAN", "PM84" }, { "RR9O", "SIBERIA", "SIBERIA", "NO14" }, { "VR2B", "HONG KONG", "HONG KONG", "OL72" },
    { "4S7B", "SRI LANKA", "SRI LANKA", "MJ96" }, { "ZS6DN", "SUDAFRICA", "S. AFRICA", "KG33" }, { "5Z4B", "KENIA", "KENYA", "KI88" },
    { "4X6TU", "ISRAEL", "ISRAEL", "KM72" }, { "OH2B", "FINLANDIA", "FINLAND", "KP20" }, { "CS3B", "MADEIRA", "MADEIRA", "IM12" },
    { "LU4AA", "ARGENTINA", "ARGENTINA", "GF05" }, { "OA4B", "PERU", "PERU", "FH17" }, { "YV5B", "VENEZUELA", "VENEZUELA", "FK60" } };
const uint32_t bal_hz[BAL_B] = { 14100000, 18110000, 21150000, 24930000, 28200000 };

#define BLK   240u                                       /* 20 ms a 12 kHz: 50 Hz de ancho */
#define TIRA  1024u                                      /* 20 s; potencia de dos */
#define BINS  5u                                         /* -40, -20, 0, 20 y 40 Hz: lo que se desvia la radio */
#define LARGO 280u                                       /* el indicativo mas largo, en trozos, con margen */

typedef struct { float a[TIRA][BINS], re[BINS], im[BINS], c[BINS], s[BINS], hz; float dc[BINS], ds[BINS]; uint32_t n, w; } Bal;

uint32_t Bal_Bytes(void) { return (uint32_t)sizeof(Bal); }
void Bal_Init(void *mem) { memset(mem, 0, sizeof(Bal)); }
uint32_t Bal_Ahora(const void *mem) { return ((const Bal *)mem)->w; }
uint32_t Bal_Toca(uint32_t seg, uint32_t banda) { return (seg / 10u + BAL_N - banda) % BAL_N; }

void Bal_Mete(void *mem, const int16_t *x, uint32_t n, float hz)
{
    Bal *const b = (Bal *)mem;
    if (b->hz != hz) {
        b->hz = hz;
        for (uint32_t k = 0; k < BINS; k++) {
            const float w = 6.2831853f * (hz + ((float)k - 2.0f) * 20.0f) / 12000.0f;
            b->dc[k] = cosf(w); b->ds[k] = -sinf(w);
            b->c[k] = 1.0f; b->s[k] = b->re[k] = b->im[k] = 0.0f;
        }
        b->n = 0;
    }
    for (uint32_t i = 0; i < n; i++) {
        const float v = (float)x[i];
        for (uint32_t k = 0; k < BINS; k++) {
            b->re[k] += v * b->c[k];
            b->im[k] += v * b->s[k];
            const float c = b->c[k] * b->dc[k] - b->s[k] * b->ds[k];
            b->s[k] = b->c[k] * b->ds[k] + b->s[k] * b->dc[k];
            b->c[k] = c;
        }
        if (++b->n < BLK)
            continue;
        b->n = 0;
        for (uint32_t k = 0; k < BINS; k++) {
            b->a[b->w % TIRA][k] = sqrtf(b->re[k] * b->re[k] + b->im[k] * b->im[k]);
            b->re[k] = b->im[k] = 0.0f;
            const float g = 1.0f / sqrtf(b->c[k] * b->c[k] + b->s[k] * b->s[k]);
            b->c[k] *= g; b->s[k] *= g;
        }
        b->w++;
    }
}

static const char *const letra[26] = { ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.",
    "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.." };
static const char *const numero[10] = { "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----." };

/* cuanto esta pulsado en cada trozo de 20 ms, de 0 a 1; devuelve cuantos trozos */
static uint32_t plantilla(const char *call, float ppm, float *p)
{
    const float punto = 60.0f / ppm;                     /* 1200 / ppm ms, en trozos de 20 */
    float t = 0.0f;
    memset(p, 0, LARGO * sizeof *p);
    for (; *call; call++) {
        const char *m = *call >= '0' && *call <= '9' ? numero[*call - '0'] : letra[*call - 'A'];
        for (; *m; m++) {
            const float fin = t + (*m == '-' ? 3.0f : 1.0f) * punto;
            for (uint32_t k = (uint32_t)t; k < LARGO && (float)k < fin; k++) {
                const float a = t > (float)k ? t : (float)k, z = fin < (float)(k + 1u) ? fin : (float)(k + 1u);
                p[k] += z - a;
            }
            t = fin + punto;
        }
        t += 2.0f * punto;
    }
    t -= 3.0f * punto;
    return (uint32_t)t + 1u < LARGO ? (uint32_t)t + 1u : LARGO;
}

/* el mejor parecido con ese indicativo en las columnas k0..k1; deja donde y con que velocidad */
static float busca(const Bal *b, uint32_t t0, uint32_t cual, uint32_t k0, uint32_t k1, float *p, int32_t *dm, uint32_t *km, float *vm)
{
    float mejor = 0.0f;
    for (uint32_t v = 0; v < 3u; v++) {                  /* 21, 22 y 23 palabras por minuto */
        const uint32_t n = plantilla(bal[cual].call, 21.0f + (float)v, p);
        float sp = 0.0f, spp = 0.0f;
        for (uint32_t i = 0; i < n; i++) { sp += p[i]; spp += p[i] * p[i]; }
        for (int32_t d = -75; d <= 100; d++) {           /* de 1,5 s antes a 2 s despues: el reloj de la radio */
            if ((int32_t)(b->w - t0) < d + (int32_t)n)
                break;
            for (uint32_t k = k0; k <= k1; k++) {
                float sa = 0.0f, saa = 0.0f, sap = 0.0f;
                for (uint32_t i = 0; i < n; i++) {
                    const float a = b->a[(t0 + (uint32_t)d + i) % TIRA][k];
                    sa += a; saa += a * a; sap += a * p[i];
                }
                const float q = (saa - sa * sa / (float)n) * (spp - sp * sp / (float)n);
                const float r = q > 0.0f ? (sap - sa * sp / (float)n) / sqrtf(q) : 0.0f;
                if (r > mejor) { mejor = r; *dm = d; *km = k; *vm = 21.0f + (float)v; }
            }
        }
    }
    return mejor;
}

int Bal_Mira(const void *mem, uint32_t t0, uint32_t cual, int32_t *db, int32_t *ms, float *parecido)
{
    const Bal *const b = (const Bal *)mem;
    static float p[LARGO];
    int32_t d = 0, dx;
    uint32_t k = 0, kx;
    float v = 22.0f, vx, on = 0.0f, off = 0.0f, no = 1e-9f, nf = 1e-9f;
    const float r = busca(b, t0, cual, 0, BINS - 1u, p, &d, &k, &v);
    *parecido = r;
    *ms = d * 20;
    *db = -40;
    if (r < 0.42f)
        return 0;
    const uint32_t n = plantilla(bal[cual].call, v, p);
    for (uint32_t i = 1; i + 1u < n; i++) {              /* sin los bordes: ahi cae parte de la raya */
        const float a = b->a[(t0 + (uint32_t)d + i) % TIRA][k];
        if (p[i] > 0.9f) { on += a * a; no += 1.0f; }
        else if (p[i - 1u] + p[i] + p[i + 1u] < 0.05f) { off += a * a; nf += 1.0f; }
    }
    on /= no; off /= nf;
    const float rel = off > 0.0f ? (on - off) / off : 1e6f;                         /* en 50 Hz */
    if (rel <= 1e-4f)
        return 0;
    *db = (int32_t)floorf(10.0f * log10f(rel) - 17.0f + 0.5f);
    if (rel > 10.0f && r < 0.75f)                        /* tan fuerte, tendria que parecerse mucho mas: es otra cosa */
        return 0;
    for (uint32_t i = 0; i < BAL_N; i++)                 /* y mas que ninguna otra */
        if (i != cual && busca(b, t0, i, k, k, p, &dx, &kx, &vx) >= r)
            return 0;
    return 1;
}
