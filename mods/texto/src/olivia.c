/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - receptor Olivia y Contestia.
 *
 * La senal (Pawel Jalocha, SP9VRC): 2^b tonos separados un baudio, codigo Gray, simbolos de coseno alzado de dos
 * periodos. Bloques de 64 simbolos (Contestia 32) que llevan b letras; cada letra es una funcion de Walsh con
 * signo, revuelta con un codigo fijo y repartida en diagonal entre los bits de los simbolos.
 *
 * Aqui: 12 kHz -> 8 kHz, un espectro cada cuarto de simbolo, bits blandos para cada desvio de frecuencia (+-8
 * tonos, de medio en medio), y en cada paso se descifra el bloque que acaba ahi con todos los desvios. La pareja
 * instante / desvio con mejor calidad media es la sincronia; no hace falta sintonizar ni nada antes del texto. */
#include "olivia.h"
#include <math.h>
#include <string.h>

const Olv_Mode olv_mode[OLV_MODES] = {
    { "OL 8/250", 3, 0, 250 }, { "OL 16/500", 4, 0, 500 }, { "OL 32/1000", 5, 0, 1000 }, { "OL 8/500", 3, 0, 500 },
    { "OL 16/1000", 4, 0, 1000 }, { "OL 4/250", 2, 0, 250 }, { "OL 64/2000", 6, 0, 2000 }, { "CON 4/250", 2, 1, 250 },
    { "CON 8/250", 3, 1, 250 },
};

#define SUB     4u
#define OFFS    33u                 /* -8 .. +8 tonos */
#define MAXB    6u
#define MAXP    (64u * SUB)
#define MAXN    1024u
#define TAPS    48u
#define LOCK    3.9f                /* calidad media para dar texto */
#define ONE     3.6f                /* y la del bloque suelto: el ruido se queda por debajo casi siempre */

typedef struct {
    void   (*put)(char);
    Olv_View v;
    uint32_t bits, tones, N, syms, phases, con, first;       /* first: casilla (medio tono) del tono 0 sin desvio */
    /* 12 -> 8 kHz */
    float    fir[2u * TAPS], z[TAPS * 2u];
    uint32_t zp, frac;
    float    in[MAXN];
    uint32_t w, fresh;
    float    win[MAXN], tw_c[MAXN / 2u], tw_s[MAXN / 2u], re[MAXN], im[MAXN];
    int8_t   soft[MAXP][OFFS][MAXB];
    float    q[MAXP][OFFS];
    uint8_t  text[2][MAXP][OFFS][MAXB];
    float    text_q[2][MAXP][OFFS];
    uint32_t t, blocks, last_t, have_last;
} Olv;

uint32_t Olv_Bytes(void) { return (uint32_t)sizeof(Olv); }
const Olv_View *Olv_Get(const void *mem) { return &((const Olv *)mem)->v; }

void Olv_Init(void *mem, uint32_t mode, int center, void (*put)(char))
{
    Olv *o = (Olv *)mem;
    const Olv_Mode *k = &olv_mode[mode % OLV_MODES];
    memset(o, 0, sizeof *o);
    o->put = put;
    o->bits = k->bits;
    o->con = k->con;
    o->tones = 1u << o->bits;
    o->N = 16000u * o->tones / k->bw;
    o->syms = o->con ? 32u : 64u;
    o->phases = o->syms * SUB;
    const float bin = 8000.0f / (float)o->N;
    o->first = (uint32_t)(((float)center - (float)k->bw / 2.0f) / bin + 1.5f);
    for (uint32_t i = 0; i < o->N; i++)
        o->win[i] = 0.5f - 0.5f * cosf(6.2831853f * (float)i / (float)o->N);
    for (uint32_t i = 0; i < o->N / 2u; i++) {
        o->tw_c[i] = cosf(6.2831853f * (float)i / (float)o->N);
        o->tw_s[i] = -sinf(6.2831853f * (float)i / (float)o->N);
    }
    for (uint32_t i = 0; i < 2u * TAPS; i++) {               /* paso bajo a 24 kHz, corte 3,6 kHz */
        const float x = (float)i - (float)(2u * TAPS - 1u) / 2.0f, a = 6.2831853f * 3600.0f / 24000.0f * x;
        o->fir[i] = 2.0f * sinf(a) / (3.14159265f * x) * (0.54f + 0.46f * cosf(6.2831853f * x / (float)(2u * TAPS)));
    }
}

static void fft(Olv *o)
{
    float *re = o->re, *im = o->im;
    const uint32_t N = o->N;
    for (uint32_t i = 1, j = 0; i < N; i++) {
        uint32_t b = N >> 1;
        for (; j & b; b >>= 1)
            j ^= b;
        j |= b;
        if (i < j) {
            const float t = re[i];
            re[i] = re[j];
            re[j] = t;
        }
    }
    memset(im, 0, N * sizeof(float));
    for (uint32_t len = 2; len <= N; len <<= 1)
        for (uint32_t i = 0; i < N; i += len)
            for (uint32_t k = 0; k < len / 2u; k++) {
                const uint32_t t = k * (N / len), a = i + k, b = a + len / 2u;
                const float x = re[b] * o->tw_c[t] - im[b] * o->tw_s[t], y = re[b] * o->tw_s[t] + im[b] * o->tw_c[t];
                re[b] = re[a] - x; im[b] = im[a] - y;
                re[a] += x; im[a] += y;
            }
}

/* los b bits blandos de un simbolo para cada desvio, +-127 */
static void soften(Olv *o, int8_t out[OFFS][MAXB])
{
    for (uint32_t f = 0; f < OFFS; f++) {
        float e[MAXB] = { 0 }, sum = 1e-20f;
        const int32_t at = (int32_t)(o->first + f) - 16;
        for (uint32_t k = 0; k < o->tones; k++) {
            const int32_t b = at + 2 * (int32_t)k;
            if (b < 1 || b >= (int32_t)o->N / 2)
                continue;
            float p = o->re[b] * o->re[b] + o->im[b] * o->im[b];
            p *= p;
            sum += p;
            uint32_t g = k;                                  /* el tono k es el Gray de g */
            g ^= g >> 4; g ^= g >> 2; g ^= g >> 1;
            for (uint32_t i = 0; i < o->bits; i++)
                e[i] += g >> i & 1u ? -p : p;
        }
        for (uint32_t i = 0; i < o->bits; i++)
            out[f][i] = (int8_t)(127.0f * e[i] / sum);
    }
}

/* descifra el bloque cuyo ultimo simbolo es el del paso t; devuelve la calidad: pico entre ruido */
static float block(const Olv *o, uint32_t t, uint32_t f, uint8_t *txt)
{
    const uint64_t code = o->con ? 0xEDB88320ull : 0xE257E6D0291574ECull;
    const uint32_t n = o->syms, sh = o->con ? 5u : 13u;
    float sig = 0.0f, noise = 0.0f;
    for (uint32_t c = 0; c < o->bits; c++) {
        int32_t h[64];
        for (uint32_t s = 0; s < n; s++) {
            const int32_t v = o->soft[(t + SUB * (s + 1u)) % o->phases][f][(c + s) % o->bits];
            h[s] = code >> ((c * sh + s) & (n - 1u)) & 1u ? -v : v;
        }
        for (uint32_t st = 1; st < n; st *= 2u)
            for (uint32_t p = 0; p < n; p += 2u * st)
                for (uint32_t i = p; i < p + st; i++) {
                    const int32_t a = h[i], b = h[i + st];
                    h[i] = a + b;
                    h[i + st] = b - a;
                }
        uint32_t best = 0;
        float sq = 0.0f;
        for (uint32_t i = 0; i < n; i++) {
            sq += (float)h[i] * (float)h[i];
            if ((h[i] < 0 ? -h[i] : h[i]) > (h[best] < 0 ? -h[best] : h[best]))
                best = i;
        }
        const float p = (float)(h[best] < 0 ? -h[best] : h[best]);
        sig += p;
        noise += (sq - p * p) / (float)(n - 1u);
        uint8_t ch = (uint8_t)(best + (h[best] < 0 ? n : 0u));
        if (o->con)
            ch = ch == 0 ? 0 : ch == 59 ? ' ' : ch == 60 ? '\r' : ch == 61 ? 8 : (uint8_t)(ch + 32u);
        txt[c] = ch;
    }
    sig /= (float)o->bits;
    noise = sqrtf(noise / (float)o->bits) + 20.0f;           /* +20: con senal perfecta no hay ruido entre el que dividir */
    return sig / noise;
}

static void emit(Olv *o, uint32_t t, uint32_t f)
{
    const uint8_t *c = o->text[t / o->phases & 1u][t % o->phases][f];
    for (uint32_t i = 0; i < o->bits; i++)
        if ((c[i] >= ' ' && c[i] < 127) || c[i] == '\n' || c[i] == '\r' || c[i] == 8)
            o->put((char)c[i]);
}

static void step(Olv *o)
{
    const uint32_t N = o->N, P = o->phases, ph = o->t % P;
    for (uint32_t i = 0; i < N; i++)
        o->re[i] = o->in[(o->w + i) & (N - 1u)] * o->win[i];
    fft(o);
    soften(o, o->soft[ph]);
    for (uint32_t f = 0; f < OFFS; f++) {
        const float q = block(o, o->t, f, o->text[o->t / P & 1u][ph][f]);
        o->text_q[o->t / P & 1u][ph][f] = q;
        o->q[ph][f] += (q - o->q[ph][f]) * (o->t < 2u * P ? 0.7f : 0.35f);
    }
    if (o->t >= P + P / 2u) {
        /* medio bloque despues del mejor instante ya se sabe que era el mejor */
        const uint32_t back = o->t - P / 2u, bp = back % P;
        uint32_t bf = 0;
        for (uint32_t f = 1; f < OFFS; f++)
            if (o->q[bp][f] > o->q[bp][bf])
                bf = f;
        const float q = o->q[bp][bf];
        int top = q >= LOCK;
        for (uint32_t p = 0; p < P && top; p++)
            for (uint32_t f = 0; f < OFFS; f++)
                if (o->q[p][f] > q)
                    top = 0;
        if (top && (!o->have_last || back - o->last_t > P / 2u)) {
            o->v.hz = (int32_t)(((float)(o->first + bf) - 16.0f + (float)(o->tones - 1u)) * 8000.0f / (float)N + 0.5f);      /* antes del texto: se anota con el */
            if (back >= P && (!o->have_last || back - o->last_t > P + P / 2u) && o->text_q[(back - P) / P & 1u][bp][bf] > LOCK
                && (back - P) / P + 2u > o->t / P + (ph >= bp))
                emit(o, back - P, bf);                       /* el bloque anterior, si aun esta guardado */
            if (o->text_q[back / P & 1u][bp][bf] > ONE)
                emit(o, back, bf);
            o->last_t = back;
            o->have_last = 1;
            o->v.sync = 1;
            o->v.snr10 = (int32_t)(10.0f * o->text_q[back / P & 1u][bp][bf]);
        }
    }
    if (o->have_last && o->t - o->last_t > 2u * P)
        o->v.sync = 0;
    o->t++;
}

void Olv_Feed(void *mem, const float *x, uint32_t n)
{
    Olv *o = (Olv *)mem;
    while (n--) {
        o->z[o->zp] = o->z[o->zp + TAPS] = *x++;
        o->zp = (o->zp + 1u) % TAPS;
        /* a 24 kHz cada entrada son dos puntos; sale uno de cada tres */
        for (uint32_t h = 0; h < 2u; h++) {
            if (++o->frac < 3u)
                continue;
            o->frac = 0;
            float y = 0.0f;
            for (uint32_t i = 0; i < TAPS; i++)
                y += o->fir[2u * i + h] * o->z[o->zp + TAPS - 1u - i];
            o->in[o->w] = y;
            o->w = (o->w + 1u) & (o->N - 1u);
            if (++o->fresh == o->N / 2u / SUB) {
                o->fresh = 0;
                step(o);
            }
        }
    }
}
