/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - buscador de senales CW y reparto en canales. Ver cwmulti.h. */
#include "cwmulti.h"
#include "cw2.h"
#include <math.h>
#include <string.h>

#define NF      512u                /* 42,7 ms, 23,4 Hz por casilla */
#define BIN     (12000.0f / (float)NF)
#define LO      9u                  /* 211 Hz */
#define HI      130u                /* 3047 Hz */
#define EVERY   10u                 /* decision cada 0,43 s */
#define NVAR    (0.375f * (float)NF * 0.69f)   /* potencia de una casilla por varianza de ruido; 0,69: mediana / media */
#define SMOOTH  0.022f              /* media de unos 2 s */
#define ON      4.0f                /* veces el ruido medio para abrir un canal */
#define OFF     1.9f
#define QUIET   14u                 /* decisiones por debajo de OFF para cerrarlo (6 s, mas la media) */
#define LINE    72u
#define NEAR    12u                 /* el ruido se mide a +-280 Hz de cada casilla: vale con el filtro CW puesto */
#define HIST    65536u              /* 5,5 s de audio: lo que sono mientras se decidia abrir el canal */
#define HOP     120u                /* 10 ms */
#define NH      (HIST / HOP - 4u)

typedef struct {
    Cw2Ws   *dec;
    Cwm_View v;
    uint32_t quiet, born, freed, line_n, since;     /* since: muestra desde la que ese canal no ha oido */
    char     line[LINE + 12u];
    struct Cwm *up;
} Chan;

typedef struct Cwm {
    void   (*line)(uint32_t, int, int, const char *);
    float    win[NF], buf[NF], re[NF], im[NF], tw_c[NF / 2u], tw_s[NF / 2u];
    float    avg[HI + 1u], sq[HI + 1u], floor[HI + 1u];
    uint32_t fill, blocks, total, base, movido;         /* base, movido: bloque y muestra del ultimo cambio de frecuencia */
    float    hi[NH + 4u], hq[NH + 4u], he[NH];
    int16_t  hist[HIST];
    Chan     ch[CWM_CH];
} Cwm;

#define DEC_BYTES ((Cw2_Bytes() + 15u) & ~15u)
uint32_t Cwm_Bytes(void) { return (uint32_t)((sizeof(Cwm) + 15u) & ~15u) + CWM_CH * DEC_BYTES; }
const Cwm_View *Cwm_Get(const void *mem, uint32_t c) { return &((const Cwm *)mem)->ch[c % CWM_CH].v; }

static void end_line(Cwm *m, uint32_t c)
{
    Chan *h = &m->ch[c];
    while (h->line_n && h->line[h->line_n - 1u] == ' ')
        h->line_n--;
    h->line[h->line_n] = 0;
    if (h->line_n > 2u && m->line)
        m->line(c, h->v.hz, h->v.wpm, h->line);
    h->line_n = 0;
}

static void put(void *ctx, const char *s)
{
    Chan *h = (Chan *)ctx;
    const int space = s[0] == ' ';
    if (space && (!h->v.n || h->v.text[(h->v.n - 1u) % CWM_TEXT] == ' '))
        return;
    for (; *s; s++) {
        h->v.text[h->v.n % CWM_TEXT] = *s;
        h->v.n++;
        if (h->line_n < LINE + 8u)
            h->line[h->line_n++] = *s;
    }
    if ((space && h->line_n > LINE - 16u) || h->line_n >= LINE)
        end_line(h->up, (uint32_t)(h - h->up->ch));
}

void Cwm_Clear(void *mem)
{
    Cwm *m = (Cwm *)mem;
    for (uint32_t c = 0; c < CWM_CH; c++) {
        Chan *h = &m->ch[c];
        end_line(m, c);
        memset(&h->v, 0, sizeof h->v);
        h->quiet = h->born = h->freed = 0;
    }
}

void Cwm_Init(void *mem, void (*line)(uint32_t, int, int, const char *))
{
    Cwm *m = (Cwm *)mem;
    memset(m, 0, sizeof *m);
    m->line = line;
    for (uint32_t i = 0; i < NF; i++)
        m->win[i] = 0.5f - 0.5f * cosf(6.2831853f * (float)i / (float)NF);
    for (uint32_t i = 0; i < NF / 2u; i++) {
        m->tw_c[i] = cosf(6.2831853f * (float)i / (float)NF);
        m->tw_s[i] = -sinf(6.2831853f * (float)i / (float)NF);
    }
    for (uint32_t c = 0; c < CWM_CH; c++) {
        m->ch[c].dec = (Cw2Ws *)(void *)((uint8_t *)mem + ((sizeof(Cwm) + 15u) & ~15u) + c * DEC_BYTES);
        m->ch[c].up = m;
    }
}

static void fft(Cwm *m)
{
    float *re = m->re, *im = m->im;
    for (uint32_t i = 1, j = 0; i < NF; i++) {
        uint32_t b = NF >> 1;
        for (; j & b; b >>= 1)
            j ^= b;
        j |= b;
        if (i < j) {
            const float t = re[i];                /* la parte imaginaria es toda cero */
            re[i] = re[j];
            re[j] = t;
        }
    }
    memset(im, 0, NF * sizeof(float));
    for (uint32_t len = 2; len <= NF; len <<= 1)
        for (uint32_t i = 0; i < NF; i += len)
            for (uint32_t k = 0; k < len / 2u; k++) {
                const uint32_t t = k * (NF / len), a = i + k, b = a + len / 2u;
                const float x = re[b] * m->tw_c[t] - im[b] * m->tw_s[t], y = re[b] * m->tw_s[t] + im[b] * m->tw_c[t];
                re[b] = re[a] - x; im[b] = im[a] - y;
                re[a] += x; im[a] += y;
            }
}

static float median(const float *v, uint32_t n)
{
    float s[NEAR * 2u + 1u];
    for (uint32_t i = 0; i < n; i++) {
        float x = v[i];
        uint32_t j = i;
        for (; j && s[j - 1u] > x; j--)
            s[j] = s[j - 1u];
        s[j] = x;
    }
    return s[n / 2u];
}

static uint32_t bin_of(float hz)
{
    const uint32_t b = (uint32_t)(hz / BIN + 0.5f);
    return b < LO + 1u ? LO + 1u : b > HI - 1u ? HI - 1u : b;
}

static float power_at(const Cwm *m, float hz)
{
    const uint32_t b = bin_of(hz);
    float p = m->avg[b];
    if (m->avg[b - 1u] > p) p = m->avg[b - 1u];
    if (m->avg[b + 1u] > p) p = m->avg[b + 1u];
    return p;
}

static void release(Cwm *m, uint32_t c)
{
    Chan *h = &m->ch[c];
    Cw2_Flush(h->dec);
    end_line(m, c);
    h->v.active = 0;
    h->freed = m->blocks;
    h->since = m->total;
}

/* Mira hz en el audio guardado: si hay telegrafia (sube y baja), donde empieza; si no, UINT32_MAX. */
static uint32_t keyed_from(Cwm *m, float hz, uint32_t since)
{
    since = since < m->movido ? m->movido : since;
    uint32_t len = m->total < HIST ? m->total : HIST, n = 0, on = 0, edges = 0, first = UINT32_MAX;
    if (m->total - since < len)
        len = m->total - since;
    uint32_t at = m->total - len;
    if (len / HOP < 60u)
        return UINT32_MAX;
    const float w = 6.2831853f * hz / 12000.0f, cr = cosf(w), sr = sinf(w);
    float c = 1.0f, s = 0.0f, lo = 0.0f, hi = 0.0f;
    for (; n < NH + 4u && (n + 1u) * HOP <= len; n++) {
        float a = 0.0f, b = 0.0f;
        for (uint32_t i = 0; i < HOP; i++) {
            const float x = (float)m->hist[(at + n * HOP + i) % HIST];
            a += x * c; b += x * s;
            const float t = c * cr - s * sr;
            s = s * cr + c * sr;
            c = t;
        }
        const float k = 1.5f - 0.5f * (c * c + s * s);
        c *= k; s *= k;
        m->hi[n] = a; m->hq[n] = b;
    }
    n -= 4u;
    static const float win[5] = { 0.25f, 0.75f, 1.0f, 0.75f, 0.25f };      /* 50 ms: los vecinos no cuentan */
    for (uint32_t i = 0; i < n; i++) {
        float a = 0.0f, b = 0.0f;
        for (uint32_t j = 0; j < 5u; j++) { a += win[j] * m->hi[i + j]; b += win[j] * m->hq[i + j]; }
        m->he[i] = sqrtf(a * a + b * b);
        if (m->he[i] > hi) hi = m->he[i];
    }
    for (int it = 0; it < 8; it++) {
        const float mid = 0.5f * (lo + hi);
        float s0 = 0.0f, s1 = 0.0f;
        uint32_t n1 = 0;
        for (uint32_t i = 0; i < n; i++)
            if (m->he[i] > mid) { s1 += m->he[i]; n1++; } else s0 += m->he[i];
        if (!n1 || n1 == n) return UINT32_MAX;
        lo = s0 / (float)(n - n1);
        hi = s1 / (float)n1;
    }
    if (hi < 2.7f * lo)                      /* el ruido solo da 2,2 */
        return UINT32_MAX;
    for (uint32_t i = 0; i < n; i++) {
        const float f = (m->he[i] - lo) / (hi - lo);
        if (on ? f < 0.35f : f > 0.65f) {
            on = !on;
            edges++;
            if (first == UINT32_MAX) first = i;
        }
    }
    if (edges < 6u)
        return UINT32_MAX;
    return at + (first > 8u ? first - 8u : 0u) * HOP;
}

static void decide(Cwm *m)
{
    for (uint32_t b = LO; b <= HI; b++) {
        const uint32_t a = b < LO + NEAR ? LO : b + NEAR > HI ? HI - 2u * NEAR : b - NEAR;
        m->floor[b] = median(m->avg + a, 2u * NEAR + 1u);
        if (m->floor[b] <= 0.0f)
            return;
    }
    for (uint32_t c = 0; c < CWM_CH; c++) {
        Chan *h = &m->ch[c];
        if (!h->v.active)
            continue;
        const float hz = Cw2_ToneHz(h->dec);
        h->v.hz = (int32_t)(hz + 0.5f);
        h->v.wpm = (int32_t)(Cw2_Wpm(h->dec) + 0.5f);
        h->v.snr = (int32_t)Cw2_Snr(h->dec);
        Cw2_Noise(h->dec, m->floor[bin_of(hz)] / NVAR);
        h->quiet = power_at(m, hz) < OFF * m->floor[bin_of(hz)] ? h->quiet + 1u : 0u;
        int twin = 0;                         /* dos canales que han acabado en el mismo tono: sobra el nuevo */
        for (uint32_t k = 0; k < CWM_CH; k++)
            if (k != c && m->ch[k].v.active && m->ch[k].born <= h->born && (m->ch[k].born < h->born || k < c)
                && fabsf(Cw2_ToneHz(m->ch[k].dec) - hz) < 30.0f)
                twin = 1;
        if (twin || h->quiet >= QUIET || hz < 150.0f || hz > 3200.0f)
            release(m, c);
    }
    if (m->blocks - m->base < 40u)
        return;                               /* la media aun no vale */
    uint32_t bad[4] = { 0 };                  /* picos que no son telegrafia: ver el siguiente */
    for (uint32_t tries = 0, nb = 0; tries < CWM_CH; tries++) {
        uint32_t best = 0;
        for (uint32_t b = LO + 1u; b < HI; b++) {
            const float p = m->avg[b];
            if (p < ON * m->floor[b] || p < m->avg[b - 1u] || p < m->avg[b + 1u] || (best && p <= m->avg[best]))
                continue;
            if (m->sq[b] < 1.35f * p * p)
                continue;                     /* portadora fija: no hay telegrafia */
            int skip = 0;
            for (uint32_t k = b > LO + 9u ? b - 9u : LO; k <= HI && k <= b + 9u; k++)
                skip |= m->avg[k] > 300.0f * p;   /* chasquidos de una muy fuerte al lado */
            for (uint32_t c = 0; c < CWM_CH; c++)
                skip |= m->ch[c].v.active && fabsf(Cw2_ToneHz(m->ch[c].dec) - BIN * (float)b) < 60.0f;
            for (uint32_t k = 0; k < 4u; k++)
                skip |= bad[k] == b;
            if (!skip)
                best = b;
        }
        if (!best)
            return;
        const float a = sqrtf(m->avg[best - 1u]), p = sqrtf(m->avg[best]), z = sqrtf(m->avg[best + 1u]);
        const float den = a - 2.0f * p + z, hz = BIN * ((float)best + (den < 0.0f ? 0.5f * (a - z) / den : 0.0f));
        uint32_t pick = CWM_CH;
        for (uint32_t c = 0; c < CWM_CH; c++) {   /* el que tuvo ese tono; si no, uno virgen; si no, el que calla hace mas */
            const Chan *h = &m->ch[c];
            if (h->v.active)
                continue;
            if (h->v.n && fabsf((float)h->v.hz - hz) < 40.0f) {
                pick = c;
                break;
            }
            if (pick == CWM_CH || h->freed < m->ch[pick].freed)
                pick = c;
        }
        if (pick == CWM_CH)
            return;
        Chan *h = &m->ch[pick];
        const int same = h->v.n && fabsf((float)h->v.hz - hz) < 40.0f;
        const uint32_t from = keyed_from(m, hz, same ? h->since : 0u);
        if (from == UINT32_MAX) {
            if (nb == 4u)
                return;
            bad[nb++] = best;
            continue;
        }
        if (same)
            put(h, " ");
        else
            memset(&h->v, 0, sizeof h->v);
        h->v.hz = (int32_t)(hz + 0.5f);
        h->quiet = 0;
        h->born = m->blocks;
        Cw2_Lock(h->dec, hz, put, h);
        Cw2_Noise(h->dec, m->floor[best] / NVAR);
        h->v.active = 1;
        for (uint32_t a = from; a != m->total; ) {
            float x[HOP];
            uint32_t k = 0;
            while (k < HOP && a != m->total)
                x[k++] = (float)m->hist[a++ % HIST] * (1.0f / 32768.0f);
            Cw2_Feed(h->dec, x, (int)k);
        }
    }
}

void Cwm_Feed(void *mem, const float *x, uint32_t n)
{
    Cwm *m = (Cwm *)mem;
    uint32_t due = 0;
    for (uint32_t c = 0; c < CWM_CH; c++)
        if (m->ch[c].v.active)
            Cw2_Feed(m->ch[c].dec, x, (int)n);
    while (n--) {
        m->hist[m->total++ % HIST] = (int16_t)(*x * 32767.0f);
        m->buf[m->fill++] = *x++;
        if (m->fill < NF)
            continue;
        m->fill = 0;
        for (uint32_t i = 0; i < NF; i++)
            m->re[i] = m->buf[i] * m->win[i];
        fft(m);
        const uint32_t van = m->blocks - m->base;
        const float k = van < 45u ? 1.0f / (float)(van + 1u) : SMOOTH;
        for (uint32_t b = LO; b <= HI; b++) {
            const float p = m->re[b] * m->re[b] + m->im[b] * m->im[b];
            m->avg[b] += (p - m->avg[b]) * k;
            m->sq[b] += (p * p - m->sq[b]) * k;
        }
        if (++m->blocks % EVERY == 0)
            due = 1;
    }
    if (due)
        decide(m);
}

void Cwm_Mueve(void *mem, float hz)
{
    Cwm *m = (Cwm *)mem;
    for (uint32_t c = 0; c < CWM_CH; c++) {
        if (m->ch[c].v.active)
            release(m, c);
        m->ch[c].v.hz += (int32_t)hz;
    }
    m->base = m->blocks;
    m->movido = m->total;
}

void Cwm_Stop(void *mem)
{
    Cwm *m = (Cwm *)mem;
    for (uint32_t c = 0; c < CWM_CH; c++)
        if (m->ch[c].v.active)
            release(m, c);
}
