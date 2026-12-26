/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (c) 2026 Kris SP2KMO - OpenX6100: el metodo y buena parte del codigo son de jtty_demod.c, jtty_fec.c y jtty_rx.c.
 * EA2OY, 2026: a 8 kHz, con el espectro calculado una sola vez segun llega el audio, sin malloc ni numeros complejos de C, y con
 * menos trabajo por candidato, para el procesador de la IC-7300.
 *
 * 1. Espectro: ventanas de un simbolo cada cuarto de simbolo, casillas de medio tono, cada una sobre su propio ruido.
 * 2. Sincronia: los 13 simbolos conocidos, contra los otros tres tonos. De mejor a peor.
 * 3. Cada candidato se baja a 1000 Hz, se afina en tiempo y frecuencia, y la energia de los cuatro tonos va al corrector (Viterbi
 *    circular con lista). Solo vale si cuadran el CRC, la gramatica entera y la energia. */
#pragma GCC optimize("O2")
#include <math.h>
#include <string.h>
#include "fft/kiss_fftr.h"
#include "jtty.h"

#define PI2    6.2831853f
#define NS     JTTY_NSPS
#define HOP    (NS / 4)
#define NFFT   (2 * NS)
#define HZ_BIN ((float)JTTY_RATE / NFFT)
#define BIN0   12                                        /* 187 Hz */
#define NF     176                                       /* hasta 2920 Hz */
#define NC     384u                                      /* columnas guardadas: 3 s */
#define NH     256u                                      /* las que cuentan para el ruido: 2 s */
#define COLF   (4u * (JTTY_NSYM - 1u))                   /* de la primera a la ultima ventana de una trama */
#define PASO   32u                                       /* columnas entre busquedas: un cuarto de segundo */
#define PICOS  10
#define DEC    8
#define SPS    (NS / DEC)                                /* 32 */
#define TAPS   81
#define MARG   (NS / 2)
#define NY     ((JTTY_FRAME_SAMPLES + 2 * MARG) / DEC)
#define NDT    (MARG / DEC)                              /* 16 */
#define RECI   32u
#define LISTA  32
#define TRAMA  ((uint32_t)JTTY_FRAME_SAMPLES)

typedef struct { uint32_t col; int f; float s; } Pico;
typedef struct { uint32_t ini; float hz, q, snr; jtty_payload_t p; } Oida;
typedef struct { uint32_t ini; float hz, snr, sync, q; int rango; jtty_payload_t p; jtty_atom_t a; } Trama;
static struct Rx {
    float spec[NC][NF], piso[NF], tmp[NC > NF ? NC : NF];
    float marca[PASO + 8][NF];
    float fir[TAPS], mez[JTTY_FRAME_SAMPLES + 2 * MARG + TAPS][2], y[NY + 1][2];
    float rot[JTTY_TONES][SPS][2], rot0[JTTY_TONES][SPS][2], e[JTTY_NSYM][JTTY_TONES];
    uint8_t dec[JTTY_NDATA][JTTY_NSTATES], tono[JTTY_NSTATES][2];
    float pm[2][JTTY_NSTATES];
    float in[NFFT];
    kiss_fft_cpx sal[NS + 1];
    Oida reci[RECI];
    Jt_Msg m[JT_SLOTS];
    double fft[1200];                                    /* kiss_fftr_alloc: 8 bytes de alineacion */
} *R;
static const int16_t *anillo;
static void (*sale_)(const Jt_Msg *);
static kiss_fftr_cfg cfg;
static uint32_t cols, busca_de, desde, n_reci, ids;      /* cols: columnas hechas; desde: muestra de la columna 0 */
volatile uint32_t jt_tarde;

uint32_t Jt_Bytes(void) { return sizeof *R; }

static uint32_t muestra(uint32_t col) { return desde + col * HOP; }

void Jt_Init(void *mem, const int16_t *a, void (*sale)(const Jt_Msg *))
{
    R = (struct Rx *)mem;
    anillo = a;
    sale_ = sale;
    size_t n = sizeof R->fft;
    cfg = kiss_fftr_alloc(NFFT, 0, R->fft, &n);
    for (int i = 0; i < TAPS; i++) {                     /* paso bajo de 180 Hz, Blackman */
        const float m = (float)i - (TAPS - 1) * 0.5f, fc = 180.0f / JTTY_RATE, x = (float)i / (TAPS - 1);
        const float h = m == 0.0f ? 2.0f * fc : sinf(PI2 * fc * m) / (0.5f * PI2 * m);
        R->fir[i] = h * (0.42f - 0.5f * cosf(PI2 * x) + 0.08f * cosf(2.0f * PI2 * x));
    }
    for (unsigned s = 0; s < JTTY_NSTATES; s++) {
        R->tono[s][0] = jtty_branch_tone(s, 0);
        R->tono[s][1] = jtty_branch_tone(s, 1);
    }
    for (int k = 0; k < JTTY_TONES; k++)
        for (int i = 0; i < SPS; i++) {
            const float w = -PI2 * ((float)k - 1.5f) * JTTY_BAUD * (float)(i * DEC) / JTTY_RATE;
            R->rot0[k][i][0] = cosf(w);
            R->rot0[k][i][1] = sinf(w);
        }
}

static void cierra(Jt_Msg *m)
{
    uint32_t n = (uint32_t)strlen(m->text);
    while (n && m->text[n - 1u] == ' ')
        m->text[--n] = 0;
    m->acabado = 1;
    m->abierto = 0;
    sale_(m);
}

void Jt_Olvida(uint32_t wr)
{
    if (!R)
        return;
    for (int i = 0; i < JT_SLOTS; i++)
        if (R->m[i].abierto) {
            R->m[i].hueco = 1;
            cierra(&R->m[i]);
        }
    desde = wr;
    cols = busca_de = n_reci = 0;
}

/* ---- espectro ---- */
static void columna(uint32_t c)
{
    const uint32_t s = muestra(c);
    float *const o = R->spec[c % NC];
    memset(R->in, 0, sizeof R->in);
    for (uint32_t i = 0; i < NS; i++)
        R->in[i] = (float)anillo[(s + i) % JT_ANILLO];
    kiss_fftr(cfg, R->in, R->sal);
    for (int f = 0; f < NF; f++) {
        const kiss_fft_cpx v = R->sal[BIN0 + f];
        o[f] = v.r * v.r + v.i * v.i;
    }
}

static float el_k(float *v, int n, int k)                /* el k-esimo de menor a mayor; desordena v */
{
    int lo = 0, hi = n - 1;
    while (lo < hi) {
        const float p = v[(lo + hi) / 2];
        int i = lo, j = hi;
        while (i <= j) {
            while (v[i] < p) i++;
            while (v[j] > p) j--;
            if (i <= j) {
                const float t = v[i];
                v[i++] = v[j];
                v[j--] = t;
            }
        }
        if (k <= j) hi = j;
        else if (k >= i) lo = i;
        else break;
    }
    return v[k];
}

/* ---- un candidato ---- */
#define NY1 (((JTTY_NSYNC + 1) * NS) / DEC)               /* lo justo para la sincronia */
/* a 1000 Hz, centrado en los cuatro tonos. En dos partes: la segunda, solo si la sincronia convence */
static void baja(uint32_t ini, float hz, int parte)
{
    static float a, b;
    const uint32_t de = ini - MARG - TAPS / 2;
    const float w = -PI2 * hz / JTTY_RATE, cw = cosf(w), sw = sinf(w);
    const uint32_t n0 = parte ? NY1 * DEC + TAPS : 0u, n = parte ? JTTY_FRAME_SAMPLES + 2 * MARG + TAPS : NY1 * DEC + TAPS;
    if (!parte) {
        a = 1.0f;
        b = 0.0f;
    }
    for (uint32_t i = n0; i < n; i++) {
        const float x = (float)anillo[(de + i) % JT_ANILLO], t = a * cw - b * sw;
        R->mez[i][0] = x * a;
        R->mez[i][1] = x * b;
        b = a * sw + b * cw;
        a = t;
        if ((i & 1023u) == 1023u) {
            const float g = 1.0f / sqrtf(a * a + b * b);
            a *= g;
            b *= g;
        }
    }
    for (int m = parte ? NY1 : 0; m < (parte ? NY : NY1); m++) {
        const float (*p)[2] = (const float (*)[2])&R->mez[m * DEC];
        float r = 0, q = 0;
        for (int j = 0; j < TAPS; j++) {
            r += p[j][0] * R->fir[j];
            q += p[j][1] * R->fir[j];
        }
        R->y[m][0] = r;
        R->y[m][1] = q;
    }
}

static void gira(float df)                               /* los cuatro tonos, desviados df */
{
    for (int i = 0; i < SPS; i++) {
        const float w = -PI2 * df * (float)(i * DEC) / JTTY_RATE, c = cosf(w), s = sinf(w);
        for (int k = 0; k < JTTY_TONES; k++) {
            const float x = R->rot0[k][i][0], y = R->rot0[k][i][1];
            R->rot[k][i][0] = x * c - y * s;
            R->rot[k][i][1] = x * s + y * c;
        }
    }
}

static float energia(int m0, int k)
{
    const float (*y)[2] = (const float (*)[2])&R->y[m0], (*r)[2] = (const float (*)[2])R->rot[k];
    float a = 0, b = 0;
    for (int i = 0; i < SPS; i++) {
        a += y[i][0] * r[i][0] - y[i][1] * r[i][1];
        b += y[i][0] * r[i][1] + y[i][1] * r[i][0];
    }
    return a * a + b * b;
}

static float sincronia(int dt)
{
    float si = 0, todo = 0;
    for (int j = 0; j < JTTY_NSYNC; j++)
        for (int k = 0; k < JTTY_TONES; k++) {
            const float e = energia(NDT + dt + j * SPS, k);
            todo += e;
            if (k == jtty_sync[j])
                si += e;
        }
    return todo > 0 ? si / todo : 0;
}

static float afina(int *dt, float *df)                   /* primero a saltos de 4 Hz y 4 ms, luego de 1 */
{
    float mejor = -1.0f;
    int t0 = 0;
    float f0 = 0;
    for (int f = -8; f <= 8; f += 4) {
        gira((float)f);
        for (int t = -8; t <= 8; t += 4) {               /* el candidato ya esta a menos de un cuarto de simbolo */
            const float r = sincronia(t);
            if (r > mejor) {
                mejor = r;
                t0 = t;
                f0 = (float)f;
            }
        }
    }
    *dt = t0;
    *df = f0;
    if (mejor < 0.38f)                                   /* al azar sale 0,25 */
        return mejor;
    for (int v = 0; v < 2; v++) {                        /* el tiempo con esa frecuencia, la frecuencia con ese tiempo, y otra vez */
        const int t1 = *dt;
        gira(*df);
        for (int t = t1 - 3; t <= t1 + 3; t++) {
            const float r = t < -NDT || t > NDT ? 0 : sincronia(t);
            if (r > mejor) {
                mejor = r;
                *dt = t;
            }
        }
        const float f1 = *df;
        for (int f = -3; f <= 3; f++) {
            if (!f)
                continue;
            gira(f1 + (float)f);
            const float r = sincronia(*dt);
            if (r > mejor) {
                mejor = r;
                *df = f1 + (float)f;
            }
        }
        if (*dt == t1 && *df == f1)
            break;
    }
    return mejor;
}

/* ---- corrector ---- */
static void viterbi(float met[JTTY_NDATA][JTTY_TONES])   /* de pm[0] a pm[0] */
{
    float *a = R->pm[0], *b = R->pm[1];
    for (int t = 0; t < JTTY_NDATA; t++) {
        const float *const m = met[t];
        uint8_t *const d = R->dec[t];
        for (unsigned n = 0; n < JTTY_NSTATES; n++) {
            const float x = a[n >> 1] + m[R->tono[n][0]], y = a[n >> 1 | JTTY_NSTATES / 2] + m[R->tono[n][1]];
            d[n] = y > x;
            b[n] = y > x ? y : x;
        }
        float *const c = a;
        a = b;
        b = c;
    }
    if (a != R->pm[0])
        memcpy(R->pm[0], a, sizeof R->pm[0]);
}

static int corrige(float met[JTTY_NDATA][JTTY_TONES], int lista, Trama *d)
{
    unsigned cand[LISTA];
    float cpm[LISTA];
    struct { jtty_payload_t p; float m; int ok; } via[LISTA];
    int n = 0, nv = 0;
    float *const pm = R->pm[0];
    memset(pm, 0, sizeof R->pm[0]);
    for (int v = 0; v < 2; v++) {                        /* dos vueltas: que estados pueden ser el del principio y el final */
        float top = -1e30f;
        viterbi(met);
        for (unsigned s = 0; s < JTTY_NSTATES; s++)
            top = pm[s] > top ? pm[s] : top;
        for (unsigned s = 0; s < JTTY_NSTATES; s++)
            pm[s] -= top;
    }
    for (unsigned s = 0; s < JTTY_NSTATES; s++) {
        if (n == lista && pm[s] <= cpm[n - 1])
            continue;
        int i = n < lista ? n++ : n - 1;
        for (; i && cpm[i - 1] < pm[s]; i--) {
            cand[i] = cand[i - 1];
            cpm[i] = cpm[i - 1];
        }
        cand[i] = s;
        cpm[i] = pm[s];
    }
    for (int c = 0; c < n; c++) {
        uint8_t info[JTTY_INFO_BITS];
        jtty_payload_t p;
        for (unsigned s = 0; s < JTTY_NSTATES; s++)
            pm[s] = -1e30f;
        pm[cand[c]] = 0;
        viterbi(met);
        const float m = pm[cand[c]];
        unsigned s = cand[c];
        for (int t = JTTY_NDATA - 1; t >= 0; t--) {
            info[t] = (uint8_t)(s & 1u);
            s = s >> 1 | (unsigned)R->dec[t][s] << (JTTY_NU - 1);
        }
        const int ok = jtty_info_payload(info, &p);
        if (!c && ok && jtty_source_decode(p, &d->a)) {  /* el mejor, y cuadra todo: no hace falta mirar mas */
            d->p = p;
            d->rango = 0;
            return 1;
        }
        int i = 0;
        while (i < nv && (via[i].p != p || via[i].ok != ok))
            i++;
        if (i < nv)
            continue;
        for (i = nv++; i && via[i - 1].m < m; i--)
            via[i] = via[i - 1];
        via[i].p = p;
        via[i].m = m;
        via[i].ok = ok;
    }
    for (int i = 0; i < nv; i++)
        if (via[i].ok && jtty_source_decode(via[i].p, &d->a)) {
            d->p = via[i].p;
            d->rango = i;
            return 1;
        }
    return 0;
}

/* esperada: donde debe estar la trama siguiente de un mensaje. Los umbrales son los de SP2KMO, medidos con miles de tramas */
static int prueba(uint32_t ini, float hz, int esperada, Trama *d)
{
    int dt;
    float df, met[JTTY_NDATA][JTTY_TONES], todo = 0, alto = 0, si = 0;
    uint8_t tonos[JTTY_NSYM];
    baja(ini, hz + 1.5f * JTTY_BAUD, 0);
    d->sync = afina(&dt, &df);
    if (!esperada && d->sync < 0.45f)
        return 0;
    baja(ini, hz + 1.5f * JTTY_BAUD, 1);
    gira(df);
    for (int s = 0; s < JTTY_NSYM; s++) {
        float top = 0;
        for (int k = 0; k < JTTY_TONES; k++) {
            const float e = R->e[s][k] = energia(NDT + dt + s * SPS, k);
            todo += e;
            top = e > top ? e : top;
        }
        alto += top;
    }
    const float ruido = (todo - alto) / (3.0f * JTTY_NSYM);
    /* la energia de lo que se descifre no puede pasar de la del tono mas fuerte de cada simbolo; al azar, 0,52 del total */
    if (ruido <= 0 || alto < (esperada ? 0.50f : 0.56f) * todo)
        return 0;
    for (int t = 0; t < JTTY_NDATA; t++)
        for (int k = 0; k < JTTY_TONES; k++)
            met[t][k] = R->e[JTTY_NSYNC + t][k] / ruido;
    if (!corrige(met, esperada ? LISTA : 8, d))
        return 0;
    jtty_frame_tones(d->p, tonos);
    for (int s = 0; s < JTTY_NSYM; s++)
        si += R->e[s][tonos[s]];
    d->q = si / todo;
    const float sen = alto / JTTY_NSYM / ruido - 1.0f;
    d->snr = 10.0f * log10f(sen > 1e-3f ? sen : 1e-3f) - 19.03f;         /* en 2500 Hz */
    d->ini = ini + (uint32_t)(dt * DEC);
    d->hz = hz + df;
    if (d->q < 0.50f)
        return 0;
    return !d->rango || d->q >= (esperada ? 0.55f : 0.58f);
}

/* ---- mensajes ---- */
static uint32_t lejos(uint32_t a, uint32_t b) { return (int32_t)(a - b) < 0 ? b - a : a - b; }

/* 1: ya la teniamos, o es un eco de otra mas fuerte (a la vez y pegada, o la misma en otro sitio) */
static int repetida(const Trama *d)
{
    for (uint32_t i = 0; i < n_reci; i++) {
        const Oida *const r = &R->reci[i];
        const uint32_t t = lejos(d->ini, r->ini);
        const float df = fabsf(d->hz - r->hz);
        if ((t < NS / 2 && df < JTTY_BAUD / 2) || (d->p == r->p && t < 2 * NS && r->snr >= d->snr))
            return 1;
        if (t < TRAMA - NS && ((df < JTTY_BW_HZ && r->q > d->q) || (df < 2.0f * JTTY_BW_HZ && r->snr - d->snr >= 10.0f)))
            return 1;
    }
    return 0;
}

static void toma(const Trama *d)
{
    Jt_Msg *m = 0;
    uint32_t falta = 0;
    if (repetida(d))
        return;
    if (n_reci == RECI)
        memmove(R->reci, R->reci + 1, sizeof(Oida) * --n_reci);
    R->reci[n_reci++] = (Oida){ d->ini, d->hz, d->q, d->snr, d->p };
    for (int i = 0; i < JT_SLOTS && !m; i++) {
        Jt_Msg *const c = &R->m[i];
        if (!c->abierto || fabsf(c->hz - d->hz) > JTTY_BAUD / 2)
            continue;
        for (falta = 0; falta < 2u && !m; falta++)
            if (lejos(c->sigue + falta * TRAMA, d->ini) < NS / 2)
                m = c;
        falta -= m != 0;
    }
    if (!m) {
        falta = 0;
        m = &R->m[0];
        for (int i = 0; i < JT_SLOTS; i++) {             /* uno libre, o el mas antiguo */
            if (!R->m[i].abierto) {
                m = &R->m[i];
                break;
            }
            if ((int32_t)(R->m[i].ini - m->ini) < 0)
                m = &R->m[i];
        }
        if (m->abierto)
            cierra(m);
        memset(m, 0, sizeof *m);
        m->abierto = 1;
        m->id = ++ids;
        m->ini = d->ini;
        m->hz = d->hz;
    }
    if (falta) {
        if (strlen(m->text) + 4u <= JTTY_MSG_MAX)
            strcat(m->text, "... ");
        m->hueco = 1;
    }
    jtty_source_append(m->text, &d->a);
    m->snr = (int16_t)(d->snr + (d->snr < 0 ? -0.5f : 0.5f));
    m->tramas++;
    m->sigue = d->ini + TRAMA;
    m->mirada = 0;
    if (d->a.eom)
        cierra(m);
    else
        sale_(m);
}

/* ---- buscar ---- */
static void busca(uint32_t de, uint32_t n, int top_c)    /* principios de trama en las columnas de..de+n-1 */
{
    Pico pico[PICOS];
    int np = 0;
    const uint32_t ult = de + n - 1u + COLF, h = ult + 1u < NH ? ult + 1u : NH;
    for (int f = de < 2u * PASO ? 0 : (int)(de / PASO & 1u); f < NF; f += de < 2u * PASO ? 1 : 2) {      /* el ruido: el percentil 40, que las senales casi no tocan. Cada vez, la mitad de las casillas */
        for (uint32_t c = 0; c < h; c++)
            R->tmp[c] = R->spec[(ult - c) % NC][f];
        const float p = el_k(R->tmp, (int)h, (int)(h * 2u / 5u)) / 0.51f;
        R->piso[f] = p > 1e-6f ? 1.0f / p : 0;
    }
    /* la nota de cada sitio, con dos columnas de mas a cada lado para saber si es la mejor de su alrededor */
    const uint32_t a = de < 2u ? 0u : de - 2u, nm = de + n + 2u - a;
    for (uint32_t t = 0; t < nm; t++) {
        float *const o = R->marca[t];
        memset(o, 0, sizeof R->marca[t]);
        if (a + t + COLF > cols - 1u)
            continue;
        for (int j = 0; j < JTTY_NSYNC; j++) {
            const float *const s = R->spec[(a + t + 4u * (uint32_t)j) % NC];
            const int b = 2 * jtty_sync[j];
            for (int f = 0; f < NF - 6; f++) {
                const float si = s[f + b] * R->piso[f + b];
                o[f] += (4.0f * si - s[f] * R->piso[f] - s[f + 2] * R->piso[f + 2] - s[f + 4] * R->piso[f + 4] - s[f + 6] * R->piso[f + 6]) / 3.0f;
            }
        }
    }
    for (uint32_t t = de - a; t < de - a + n; t++)
        for (int f = 1; f < NF - 7; f++) {
            const float v = R->marca[t][f];
            int top = v > 1.2f * JTTY_NSYNC;
            for (uint32_t t2 = t < 2u ? 0u : t - 2u; top && t2 <= t + 2u && t2 < nm; t2++)
                top = R->marca[t2][f - 1] <= v && R->marca[t2][f] <= v && R->marca[t2][f + 1] <= v;
            if (!top || (np == PICOS && v <= pico[np - 1].s))
                continue;
            int i = np < PICOS ? np++ : np - 1;
            for (; i && pico[i - 1].s < v; i--)
                pico[i] = pico[i - 1];
            pico[i] = (Pico){ a + t, f, v };
        }
    for (int i = 0; i < np && top_c; i++) {
        const uint32_t ini = muestra(pico[i].col);
        const float hz = (float)(BIN0 + pico[i].f) * HZ_BIN;
        int ya = 0;
        for (uint32_t k = 0; k < n_reci && !ya; k++) {   /* dentro de una trama ya leida: es ella misma */
            const Oida *const r = &R->reci[k];
            ya = lejos(ini, r->ini) < TRAMA - NS && fabsf(hz - r->hz) < JTTY_BW_HZ && r->q > 0.7f;
        }
        Trama d;
        if (ya)
            continue;
        top_c--;
        if (prueba(ini, hz, 0, &d))
            toma(&d);
    }
}

void Jt_Vuelta(const volatile uint32_t *wr)
{
    if (!R)
        return;
    if (*wr - muestra(cols) > JT_ANILLO - 4096u) {       /* no da tiempo: seguir desde ahora */
        jt_tarde++;
        Jt_Olvida(*wr);
        return;
    }
    for (uint32_t k = 0; k < 24u && *wr - muestra(cols) >= NS && (int32_t)(*wr - muestra(cols)) >= NS; k++)
        columna(cols++);
    /* medio simbolo de mas al final, para afinar; y dos columnas, para comparar con las de al lado */
    if (cols < COLF + 4u || cols - COLF - 4u < busca_de + PASO)
        return;
    busca(busca_de, PASO, *wr - muestra(cols) > 12000u ? 2 : PICOS);      /* con segundo y medio de retraso, solo lo mas claro */
    busca_de += PASO;
    const uint32_t hecho = muestra(busca_de);
    for (int i = 0; i < JT_SLOTS; i++) {
        Jt_Msg *const m = &R->m[i];
        Trama d;
        if (!m->abierto)
            continue;
        if (!m->mirada && (int32_t)(hecho - m->sigue) > NS / 2) {        /* la siguiente no ha salido en la busqueda: mirar en su sitio */
            m->mirada = 1;
            if (prueba(m->sigue, m->hz, 1, &d))
                toma(&d);
        }
        if (m->abierto && (int32_t)(hecho - m->sigue) > (int32_t)TRAMA + NS) {
            m->hueco = 1;
            cierra(m);
        }
    }
}

/* ---- emision: 4-GFSK de fase continua, BT = 2, con los extremos suavizados ---- */
#define RAMPA (NS / 8)
static uint8_t sal[JTTY_MAX_FRAMES * JTTY_NSYM];
static float curva[2 * NS + 1];                          /* el pulso de un simbolo, desde su centro hacia un lado */
static uint32_t s_n, s_tot;
static float s_hz, s_fase;

uint32_t Jt_Emite(const jtty_payload_t *p, uint32_t n, float hz)
{
    const float k = 0.5f * PI2 * sqrtf(2.0f / 0.69314718f) * 2.0f;
    for (int i = 0; i <= 2 * NS; i++) {
        const float t = (float)i / NS;
        curva[i] = 0.5f * (erff(k * (t + 0.5f)) - erff(k * (t - 0.5f)));
    }
    for (uint32_t i = 0; i < n; i++)
        jtty_frame_tones(p[i], sal + i * JTTY_NSYM);
    s_n = 0;
    s_tot = n * JTTY_NSYM;
    s_hz = hz;
    s_fase = 0;
    return s_tot * NS + 2 * RAMPA;
}

int16_t Jt_Muestra(int *fin)
{
    const int32_t t = (int32_t)s_n - RAMPA, total = (int32_t)(s_tot * NS), s = t < 0 ? -1 : t / NS;
    if (t >= total + RAMPA) {
        *fin = 1;
        return 0;
    }
    s_n++;
    float f = 0, a = 14000.0f;
    for (int32_t j = s - 1; j <= s + 1; j++) {
        const int32_t d = t - j * NS - NS / 2, x = d < 0 ? -d : d;
        if (x <= 2 * NS)
            f += curva[x] * (float)sal[j < 0 ? 0 : j >= (int32_t)s_tot ? (int32_t)s_tot - 1 : j];
    }
    s_fase += PI2 * (s_hz + JTTY_BAUD * f) / JTTY_RATE;
    if (s_fase > PI2)
        s_fase -= PI2;
    const int32_t b = t + RAMPA < total + RAMPA - t ? t + RAMPA : total + RAMPA - t;
    if (b < RAMPA)
        a *= 0.5f - 0.5f * cosf(0.5f * PI2 * (float)b / RAMPA);
    return (int16_t)(a * sinf(s_fase));
}
