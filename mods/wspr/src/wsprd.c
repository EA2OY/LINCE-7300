/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - receptor WSPR-2, escrito a partir de la descripcion del protocolo (K1JT) y del metodo que explica wsprd
 * (K9AN / K1JT, WSJT-X, GPLv3): espectro promedio -> candidatos -> sincronia gruesa en el espectrograma ->
 * ajuste fino coherente de hora, frecuencia y deriva -> descifrado secuencial de Fano (K = 32, tasa 1/2).
 *
 * 12 kHz real -> mezcla a 1500 Hz y 375 Hz complejos: un simbolo son 256 muestras y los tonos distan 375/256 Hz. */
#include "wsprd.h"
#include <math.h>
#include <string.h>

#define NS      44800u              /* 119,5 s a 375 Hz */
#define TAPS    320u
#define DEC     32u
#define NF      512u                /* 0,732 Hz por casilla: medio tono */
#define ROWS    ((NS - NF) / 128u + 1u)
#define BINS    320u                /* +-117 Hz */
#define SYM     162u
#define CAND    40u
#define MAXCYC  (81u * 8000u)

typedef struct { float f; int32_t lag; float drift, sync, snr; } Cand;
typedef struct { uint32_t enc; int32_t gamma, m[4], tm[2]; uint32_t i; } Node;
typedef struct {
    float    fir[TAPS], zi[2u * TAPS], zq[2u * TAPS];
    uint32_t zp, phase, cur, use, n[2];
    float    center, nc, ns, ncr, nsr;
    int16_t  iq[2][NS][2];              /* escala: amplitud del tono en unidades de la entrada */
    float    re[NF], im[NF], tw_c[NF / 2u], tw_s[NF / 2u];
    float    sp[BINS], sm[BINS];
    uint16_t amp[ROWS][BINS];
    Cand     c[CAND];
    float    soft[SYM];
    Node     node[82];
} Wsprd;

static const uint8_t sync_bits[SYM] = {
    1,1,0,0,0,0,0,0,1,0,0,0,1,1,1,0,0,0,1,0,0,1,0,1,1,1,1,0,0,0,0,0,0,0,1,0,0,1,0,1,0,0,0,0,0,0,1,0,1,1,0,0,1,1,
    0,1,0,0,0,1,1,0,1,0,0,0,0,1,1,0,1,0,1,0,1,0,1,0,0,1,0,0,1,0,1,1,0,0,0,1,1,0,1,0,1,0,0,0,1,0,0,0,0,0,1,0,0,1,
    0,0,1,1,1,0,1,1,0,0,1,1,0,1,0,0,0,1,1,1,0,0,0,0,0,1,0,1,0,0,1,1,0,0,0,0,0,0,0,1,1,0,1,0,1,1,0,0,0,1,1,0,0,0 };

uint32_t Wsprd_Bytes(void) { return (uint32_t)sizeof(Wsprd); }

uint32_t Wsprd_Fill(const void *mem) { return ((const Wsprd *)mem)->n[((const Wsprd *)mem)->cur]; }
int Wsprd_Full(const void *mem) { return Wsprd_Fill(mem) == NS; }

void Wsprd_Begin(void *mem, float center)
{
    Wsprd *w = (Wsprd *)mem;
    w->cur ^= 1u;
    w->n[w->cur] = w->phase = 0;
    w->center = center;
    w->nc = 1.0f;
    w->ns = 0.0f;
    w->ncr = cosf(6.2831853f * center / 12000.0f);
    w->nsr = -sinf(6.2831853f * center / 12000.0f);
}

void Wsprd_Init(void *mem)
{
    Wsprd *w = (Wsprd *)mem;
    float sum = 0.0f;
    memset(w, 0, sizeof *w);
    for (uint32_t k = 0; k < TAPS; k++) {                /* paso bajo 150 Hz */
        const float x = (float)k - (float)(TAPS - 1u) / 2.0f, a = 6.2831853f * 180.0f / 12000.0f * x;
        w->fir[k] = sinf(a) / x * (0.54f + 0.46f * cosf(6.2831853f * x / (float)TAPS));
        sum += w->fir[k];
    }
    for (uint32_t k = 0; k < TAPS; k++)
        w->fir[k] *= 2.0f / sum;
    for (uint32_t k = 0; k < NF / 2u; k++) {
        w->tw_c[k] = cosf(6.2831853f * (float)k / (float)NF);
        w->tw_s[k] = -sinf(6.2831853f * (float)k / (float)NF);
    }
}

static int16_t clip(float v) { return (int16_t)(v > 32767.0f ? 32767.0f : v < -32767.0f ? -32767.0f : v < 0.0f ? v - 0.5f : v + 0.5f); }

void Wsprd_Feed(void *mem, const int16_t *x, uint32_t n)
{
    Wsprd *w = (Wsprd *)mem;
    const uint32_t s = w->cur;
    while (n-- && w->n[s] < NS) {
        const float v = (float)*x++;
        w->zi[w->zp] = w->zi[w->zp + TAPS] = v * w->nc;                        /* el centro queda en cero */
        w->zq[w->zp] = w->zq[w->zp + TAPS] = v * w->ns;
        const float z = w->nc * w->ncr - w->ns * w->nsr;
        w->ns = w->ns * w->ncr + w->nc * w->nsr;
        w->nc = z;
        w->zp = (w->zp + 1u) % TAPS;
        if (++w->phase % DEC)
            continue;
        const float g = 1.5f - 0.5f * (w->nc * w->nc + w->ns * w->ns);
        w->nc *= g;
        w->ns *= g;
        float a = 0.0f, b = 0.0f;
        for (uint32_t k = 0; k < TAPS; k++) {
            a += w->fir[k] * w->zi[w->zp + k];
            b += w->fir[k] * w->zq[w->zp + k];
        }
        w->iq[s][w->n[s]][0] = clip(a);
        w->iq[s][w->n[s]++][1] = clip(b);
    }
}

static void fft(Wsprd *w)
{
    float *re = w->re, *im = w->im;
    for (uint32_t i = 1, j = 0; i < NF; i++) {
        uint32_t b = NF >> 1;
        for (; j & b; b >>= 1)
            j ^= b;
        j |= b;
        if (i < j) {
            const float t = re[i], u = im[i];
            re[i] = re[j]; im[i] = im[j];
            re[j] = t; im[j] = u;
        }
    }
    for (uint32_t len = 2; len <= NF; len <<= 1)
        for (uint32_t i = 0; i < NF; i += len)
            for (uint32_t k = 0; k < len / 2u; k++) {
                const uint32_t t = k * (NF / len), a = i + k, b = a + len / 2u;
                const float x = re[b] * w->tw_c[t] - im[b] * w->tw_s[t], y = re[b] * w->tw_s[t] + im[b] * w->tw_c[t];
                re[b] = re[a] - x; im[b] = im[a] - y;
                re[a] += x; im[a] += y;
            }
}

/* Energia de cada tono, coherente en un simbolo. f: centro de la senal (Hz desde 1500); drift: Hz en todo el mensaje.
 * Devuelve la sincronia (-1..1); si soft, deja ahi los bits blandos. */
static float demod(const Wsprd *w, float f, int32_t lag, float drift, float *soft)
{
    const float k = 6.2831853f / 375.0f;
    float ss = 0.0f, tot = 1e-20f;
    for (uint32_t s = 0; s < SYM; s++) {
        const float fs = f + drift * 0.5f * ((float)s - 81.0f) / 81.0f;
        float p[4];
        int32_t a = lag + (int32_t)(256u * s), from = a < 0 ? -a : 0, to = 256;
        if (a + to > (int32_t)NS)
            to = (int32_t)NS - a;
        for (uint32_t t = 0; t < 4u; t++) {
            const float dw = k * (fs + ((float)t - 1.5f) * 375.0f / 256.0f), cr = cosf(dw), sr = sinf(dw);
            float c = 1.0f, d = 0.0f, x = 0.0f, y = 0.0f;
            for (int32_t n = from; n < to; n++) {
                const float i = w->iq[w->use][a + n][0], q = w->iq[w->use][a + n][1];
                x += i * c + q * d;
                y += q * c - i * d;
                const float z = c * cr - d * sr;
                d = d * cr + c * sr;
                c = z;
            }
            p[t] = sqrtf(x * x + y * y);
        }
        const float v = p[1] + p[3] - p[0] - p[2];
        ss += sync_bits[s] ? v : -v;
        tot += p[0] + p[1] + p[2] + p[3];
        if (soft)
            soft[s] = sync_bits[s] ? p[3] - p[1] : p[2] - p[0];
    }
    return ss / tot;
}

static uint32_t parity(uint32_t x)
{
    x ^= x >> 16; x ^= x >> 8; x ^= x >> 4;
    return 0x6996u >> (x & 15u) & 1u;
}

static uint32_t branch(uint32_t enc) { return parity(enc & 0xF2D05351u) << 1 | parity(enc & 0xE4613C47u); }

static void arrive(Node *n, int tail)
{
    const uint32_t s = branch(n->enc);
    const int32_t a = n->m[s], b = n->m[3u ^ s];      /* cambiar el ultimo bit cambia los dos simbolos */
    n->i = 0;
    if (tail || a > b) {
        n->tm[0] = a; n->tm[1] = b;
    } else {
        n->tm[0] = b; n->tm[1] = a;
        n->enc++;
    }
}

static int fano(Wsprd *w, uint8_t msg[11])
{
    Node *const nd = w->node, *const last = nd + 80, *const tail = nd + 50, *n = nd;
    const int32_t delta = 60;
    int32_t t = 0;
    float bits[SYM], var = 1e-20f;
    for (uint32_t i = 0, p = 0; i < 256u; i++) {      /* deshace el orden de bits invertidos */
        uint32_t j = i;
        j = (j & 0xF0u) >> 4 | (j & 15u) << 4;
        j = (j & 0xCCu) >> 2 | (j & 0x33u) << 2;
        j = (j & 0xAAu) >> 1 | (j & 0x55u) << 1;
        if (j < SYM)
            bits[p++] = w->soft[j];
    }
    for (uint32_t i = 0; i < SYM; i++)
        var += bits[i] * bits[i];
    const float k = 1.7f / sqrtf(var / (float)SYM);
    for (uint32_t i = 0; i < 81u; i++) {
        int32_t m[2][2];
        for (uint32_t h = 0; h < 2u; h++) {
            const float l = k * bits[2u * i + h];     /* verosimilitud: log2(2 p / (p0 + p1)) - sesgo */
            const float e = l > 20.0f ? 20.0f : l < -20.0f ? -20.0f : l;
            m[h][1] = (int32_t)(20.0f * (1.0f - log2f(1.0f + expf(-e)) - 0.47f));
            m[h][0] = (int32_t)(20.0f * (1.0f - log2f(1.0f + expf(e)) - 0.47f));
        }
        for (uint32_t s = 0; s < 4u; s++)
            nd[i].m[s] = m[0][s >> 1] + m[1][s & 1u];
    }
    n->enc = 0;
    n->gamma = 0;
    arrive(n, 0);
    for (uint32_t c = 0; c < MAXCYC; c++) {
        const int32_t g = n->gamma + n->tm[n->i];
        if (g >= t) {
            if (n->gamma < t + delta)
                while (g >= t + delta)
                    t += delta;
            n[1].gamma = g;
            n[1].enc = n->enc << 1;
            if (n == last) {
                for (uint32_t b = 0; b < 10u; b++)
                    msg[b] = (uint8_t)nd[7u + 8u * b].enc;
                msg[10] = (uint8_t)(nd[80].enc << 7);
                return 1;
            }
            n++;
            arrive(n, n >= tail);
            continue;
        }
        for (;;) {
            if (n == nd || n[-1].gamma < t) {
                t -= delta;
                if (n->i) {
                    n->i = 0;
                    n->enc ^= 1u;
                }
                break;
            }
            if (--n < tail && n->i != 1u) {
                n->i = 1;
                n->enc ^= 1u;
                break;
            }
        }
    }
    return 0;
}

static char ch37(uint32_t n) { return n < 10u ? (char)('0' + n) : n < 36u ? (char)('A' + n - 10u) : ' '; }

int Wsprd_Unpack(const uint8_t *m, Wspr_Spot *s)
{
    uint32_t n1 = (uint32_t)m[0] << 20 | (uint32_t)m[1] << 12 | (uint32_t)m[2] << 4 | m[3] >> 4;
    const uint32_t n2 = (uint32_t)(m[3] & 15u) << 18 | (uint32_t)m[4] << 10 | (uint32_t)m[5] << 2 | m[6] >> 6;
    const int32_t type = (int32_t)(n2 & 127u) - 64;
    char c[7], *p = s->call;
    if (n1 >= 262177560u || !(n1 | n2))
        return 0;
    c[5] = ch37(n1 % 27u + 10u); n1 /= 27u;
    c[4] = ch37(n1 % 27u + 10u); n1 /= 27u;
    c[3] = ch37(n1 % 27u + 10u); n1 /= 27u;
    c[2] = ch37(n1 % 10u); n1 /= 10u;
    c[1] = ch37(n1 % 36u); n1 /= 36u;
    c[0] = ch37(n1);
    c[6] = 0;
    memset(s->call, 0, sizeof s->call);
    memset(s->grid, 0, sizeof s->grid);
    if (type < 0) {                                   /* tipo 3: indicativo resumido (15 bits) y locator de 6 */
        memcpy(s->call, "<...>", 5);
        s->grid[0] = c[5];
        memcpy(s->grid + 1, c, 5);
        s->dbm = (int8_t)(-type - 1);
        const char *g = s->grid;
        return g[0] >= 'A' && g[0] <= 'R' && g[1] >= 'A' && g[1] <= 'R' && g[2] >= '0' && g[2] <= '9' && g[3] >= '0' && g[3] <= '9'
            && g[4] >= 'A' && g[4] <= 'X' && g[5] >= 'A' && g[5] <= 'X' && s->dbm <= 60;
    }
    const int32_t u = type % 10;
    char call[7] = { 0 };
    uint32_t k = 0;
    for (uint32_t i = 0; i < 6u; i++)
        if (c[i] != ' ')
            call[k++] = c[i];
        else if (k && i > 0 && i < 5u && c[i + 1u] != ' ')
            return 0;                                 /* hueco en medio */
    if (k < 3u || type > 62)
        return 0;
    if (u == 0 || u == 3 || u == 7) {
        const uint32_t g = n2 >> 7;
        if (g >= 32400u)
            return 0;
        const uint32_t lo = 179u - g / 180u, la = g % 180u;
        s->grid[0] = (char)('A' + lo / 10u); s->grid[1] = (char)('A' + la / 10u);
        s->grid[2] = (char)('0' + lo % 10u); s->grid[3] = (char)('0' + la % 10u);
        s->dbm = (int8_t)type;
        memcpy(s->call, call, 7);
        return 1;
    }
    const int32_t add = u > 7 ? u - 7 : u > 3 ? u - 3 : u, dbm = type - add, v = dbm % 10;
    uint32_t n = (n2 >> 7) + 32768u * (uint32_t)(add - 1);
    if (dbm < 0 || (v != 0 && v != 3 && v != 7))
        return 0;
    s->dbm = (int8_t)dbm;
    if (n < 60000u) {
        if (n >= 37u * 37u * 37u)
            return 0;
        const char a[3] = { ch37(n / 1369u), ch37(n / 37u % 37u), ch37(n % 37u) };
        for (uint32_t i = 0; i < 3u; i++)
            if (a[i] != ' ')
                *p++ = a[i];
        *p++ = '/';
        memcpy(p, call, 7);
    } else {
        memcpy(p, call, k);
        p += k;
        *p++ = '/';
        n -= 60000u;
        if (n < 36u)
            *p++ = ch37(n);
        else if (n < 126u) {
            *p++ = (char)('0' + (n - 26u) / 10u);
            *p++ = (char)('0' + (n - 26u) % 10u);
        } else
            return 0;
        *p = 0;
    }
    return 1;
}

/* sincronia gruesa: hora (pasos de 128 muestras), frecuencia (+-1 casilla) y deriva (+-4 Hz) */
static void coarse(Wsprd *w, Cand *c, int32_t bin)
{
    c->sync = -1.0f;
    for (int32_t df = -1; df <= 1; df++)
        for (int32_t dr = -4; dr <= 4; dr++) {
            int32_t at[SYM];
            for (uint32_t s = 0; s < SYM; s++)
                at[s] = bin + df + (int32_t)lroundf((float)dr * 0.5f * ((float)s - 81.0f) / 81.0f / 0.732421875f);
            for (int32_t r0 = -7; r0 <= 17; r0++) {
                float ss = 0.0f, tot = 1.0f;
                for (uint32_t s = 0; s < SYM; s++) {
                    const int32_t r = r0 + 2 * (int32_t)s, b = at[s];
                    if (r < 0 || r >= (int32_t)ROWS || b < 3 || b + 3 >= (int32_t)BINS)
                        continue;
                    const uint16_t *a = w->amp[r];
                    const float v = (float)a[b - 1] + (float)a[b + 3] - (float)a[b - 3] - (float)a[b + 1];
                    ss += sync_bits[s] ? v : -v;
                    tot += (float)a[b - 1] + (float)a[b + 3] + (float)a[b - 3] + (float)a[b + 1];
                }
                if (ss / tot > c->sync) {
                    c->sync = ss / tot;
                    c->lag = r0 * 128 + 128;          /* el simbolo va en el centro de la ventana de 512 */
                    c->f = ((float)(bin + df) - (float)(BINS / 2u)) * 0.732421875f;
                    c->drift = (float)dr;
                }
            }
        }
}

uint32_t Wsprd_Decode(void *mem, Wspr_Spot *out, uint32_t max, int (*busy)(void))
{
    Wsprd *w = (Wsprd *)mem;
    uint32_t got = 0, nc = 0;
    w->use = w->cur;
    if (w->n[w->use] < NS * 9u / 10u)
        return 0;
    memset(w->iq[w->use] + w->n[w->use], 0, (NS - w->n[w->use]) * 4u);
    memset(w->sp, 0, sizeof w->sp);
    float top = 1e-12f;
    for (uint32_t pass = 0; pass < 2u; pass++)        /* 0: espectro medio; 1: guarda amplitudes con esa escala */
        for (uint32_t r = 0; r < ROWS; r++) {
            if (!(r & 15u) && busy && busy())
                return 0;
            for (uint32_t k = 0; k < NF; k++) {
                const float g = sinf(3.14159265f * ((float)k + 0.5f) / (float)NF);
                w->re[k] = w->iq[w->use][128u * r + k][0] * g;
                w->im[k] = w->iq[w->use][128u * r + k][1] * g;
            }
            fft(w);
            for (uint32_t b = 0; b < BINS; b++) {
                const uint32_t j = (b + NF - BINS / 2u) % NF;
                const float p = w->re[j] * w->re[j] + w->im[j] * w->im[j];
                if (!pass) {
                    w->sp[b] += p;
                    if (p > top) top = p;
                } else {
                    w->amp[r][b] = (uint16_t)(65000.0f * sqrtf(p / top));
                }
            }
        }
    /* espectro suavizado al ancho de la senal; el ruido es el percentil 30 */
    for (uint32_t b = 0; b < BINS; b++) {
        float s = 0.0f;
        for (int32_t k = -3; k <= 3; k++) {
            const int32_t j = (int32_t)b + k;
            s += w->sp[j < 0 ? 0 : j >= (int32_t)BINS ? (int32_t)BINS - 1 : j];
        }
        w->sm[b] = s;
    }
    float srt[BINS];
    for (uint32_t i = 0; i < BINS; i++) {
        uint32_t j = i;
        for (; j && srt[j - 1u] > w->sm[i]; j--)
            srt[j] = srt[j - 1u];
        srt[j] = w->sm[i];
    }
    const float noise = srt[BINS * 3u / 10u] + 1e-20f;
    for (uint32_t b = 6; b + 6u < BINS; b++) {
        const float v = w->sm[b];
        if (v < w->sm[b - 1u] || v <= w->sm[b + 1u] || v < 1.05f * noise)
            continue;
        uint32_t at = nc;
        while (at && w->c[at - 1u].snr < v)
            at--;
        if (at >= CAND)
            continue;
        if (nc < CAND)
            nc++;
        memmove(w->c + at + 1, w->c + at, (nc - 1u - at) * sizeof(Cand));
        w->c[at].snr = v;
        w->c[at].f = (float)b;
    }
    for (uint32_t k = 0; k < nc; k++) {
        Cand *c = &w->c[k];
        if (busy && busy())
            return got;
        coarse(w, c, (int32_t)c->f);
        if (c->sync < 0.07f)
            continue;
        /* fino: hora, frecuencia, deriva, y otra vez con pasos menores */
        static const float st[3][3] = { { 32.0f, 0.2f, 1.0f }, { 16.0f, 0.1f, 0.5f }, { 8.0f, 0.05f, 0.25f } };
        c->sync = -1.0f;
        for (uint32_t pass = 0; pass < 3u; pass++)
            for (uint32_t v = 0; v < 3u; v++) {
                const Cand b = *c;
                for (int32_t j = -2; j <= 2; j++) {
                    Cand t = b;
                    if (v == 0) t.lag += j * (int32_t)st[pass][0];
                    if (v == 1) t.f += (float)j * st[pass][1];
                    if (v == 2) t.drift += (float)j * st[pass][2];
                    t.sync = demod(w, t.f, t.lag, t.drift, 0);
                    if (t.sync > c->sync)
                        *c = t;
                    if (busy && busy())
                        return got;
                }
            }
        if (c->sync < 0.10f)
            continue;
        /* unas pocas horas alrededor: ganan los bits, no la sincronia */
        for (uint32_t j = 0; j < 5u; j++) {
            uint8_t msg[11];
            Wspr_Spot s;
            const int32_t lag = c->lag + (int32_t)((j + 1u) / 2u) * (j & 1u ? 12 : -12);
            demod(w, c->f, lag, c->drift, w->soft);
            if (busy && busy())
                return got;
            if (!fano(w, msg) || !Wsprd_Unpack(msg, &s))
                continue;
            const float r = c->snr / noise - 1.0f;    /* senal / ruido en 7 casillas -> 2500 Hz */
            s.snr = (int8_t)lroundf(10.0f * log10f(r > 1e-3f ? r : 1e-3f) + 10.0f * log10f(7.0f * 0.7324f / 2500.0f));
            s.drift = (int8_t)lroundf(c->drift);
            s.dt10 = (int16_t)lroundf(10.0f * ((float)lag / 375.0f - 1.0f));
            s.hz10 = (int32_t)lroundf(10.0f * (1500.0f + c->f));
            uint32_t d = 0;
            while (d < got && (strcmp(out[d].call, s.call) || strcmp(out[d].grid, s.grid)))
                d++;
            if (d == got && got < max)
                out[got++] = s;
            break;
        }
    }
    return got;
}

/* |suma coherente| de n puntos desde a, con la frecuencia f respecto al centro */
static float dtft(const Wsprd *w, uint32_t a, uint32_t n, float f)
{
    const float d = 6.2831853f * f / 375.0f, cr = cosf(d), sr = sinf(d);
    float x = 0.0f, y = 0.0f;
    for (uint32_t b = 0; b < n; b += 256u) {          /* por tramos: el fasor no acumula error */
        float c = cosf(d * (float)b), s = sinf(d * (float)b);
        for (uint32_t k = b; k < b + 256u && k < n; k++) {
            const float g = 0.5f - 0.5f * cosf(6.2831853f * (float)(k / 16u) / (float)(n / 16u));
            const float i = (float)w->iq[w->cur][a + k][0] * g, q = (float)w->iq[w->cur][a + k][1] * g;
            x += i * c + q * s;
            y += q * c - i * s;
            const float z = c * cr - s * sr;
            s = s * cr + c * sr;
            c = z;
        }
    }
    return sqrtf(x * x + y * y);
}

float Wsprd_Tone(void *mem, uint32_t n, float *ratio)
{
    Wsprd *w = (Wsprd *)mem;
    *ratio = 0.0f;
    if (n > 8192u) n = 8192u;
    if (w->n[w->cur] < n || n < NF)
        return 0.0f;
    const uint32_t a = w->n[w->cur] - n;
    memset(w->sp, 0, sizeof w->sp);
    for (uint32_t r = 0; r + NF <= n; r += NF / 2u) {
        for (uint32_t k = 0; k < NF; k++) {
            const float g = 0.5f - 0.5f * cosf(6.2831853f * (float)k / (float)NF);
            w->re[k] = (float)w->iq[w->cur][a + r + k][0] * g;
            w->im[k] = (float)w->iq[w->cur][a + r + k][1] * g;
        }
        fft(w);
        for (uint32_t b = 0; b < BINS; b++) {
            const uint32_t j = (b + NF - BINS / 2u) % NF;
            w->sp[b] += w->re[j] * w->re[j] + w->im[j] * w->im[j];
        }
    }
    uint32_t best = 0;
    float sum = 1e-9f;
    for (uint32_t b = 0; b < BINS; b++) {
        sum += w->sp[b];
        if (w->sp[b] > w->sp[best]) best = b;
    }
    float near = 0.0f;
    for (uint32_t b = best > 2u ? best - 2u : 0u; b <= best + 2u && b < BINS; b++)
        near += w->sp[b];
    *ratio = 10.0f * log10f(near / ((sum - near) / (float)BINS * 5.0f + 1e-9f));
    float f = ((float)best - (float)(BINS / 2u)) * 375.0f / (float)NF, top = -1.0f;
    for (float st = 187.5f / (float)n; st > 0.002f; st *= 0.4f) {     /* primero, rejilla que no se salta el pico */
        const int32_t m = top < 0.0f ? (int32_t)(0.8f / st) : 3;
        const float c = f;
        for (int32_t k = -m; k <= m; k++) {
            const float v = dtft(w, a, n, c + (float)k * st);
            if (v > top) { top = v; f = c + (float)k * st; }
        }
    }
    return w->center + f;
}
