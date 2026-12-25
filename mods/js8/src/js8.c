/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - JS8: trama, receptor y emisor (ver js8.h).
 *
 * El receptor: espectro de cada medio simbolo, busqueda de los tres grupos de sincronia y, por candidato, demodulacion en
 * fase de hasta tres simbolos seguidos (el metodo de mods/ft8/src/coh.c) y LDPC (el de mods/ft8/src/rx_ldpc.c). */
#pragma GCC optimize("O2")
#include <math.h>
#include <string.h>
#include "fft/kiss_fftr.h"
#include "js8.h"
#include "js8_tabla.inc"

#define PI2 6.2831853f
#define FS  8000
const Js8_Modo js8_modo[JS8_MODOS] = { { 1280, 15, 500 }, { 800, 10, 200 }, { 400, 6, 100 }, { 2560, 30, 500 } };
static const uint8_t cost[2][3][7] = { { { 4, 2, 5, 6, 1, 3, 0 }, { 4, 2, 5, 6, 1, 3, 0 }, { 4, 2, 5, 6, 1, 3, 0 } },
                                       { { 0, 6, 2, 3, 5, 4, 1 }, { 1, 5, 0, 2, 3, 6, 4 }, { 2, 5, 0, 6, 4, 1, 3 } } };

/* ---- la trama ---- */
static uint32_t crc12(const uint8_t *b)              /* 11 bytes, los 13 ultimos bits a cero */
{
    uint32_t r = 0;
    for (int i = 0; i < 88; i++) {
        r = r << 1 | (uint32_t)(b[i >> 3] >> (7 - (i & 7)) & 1);
        if (r & 0x1000u)
            r ^= 0x1C06u;
    }
    return (r & 0xFFFu) ^ 42u;
}

static void bits87(const Js8_Trama *t, uint8_t b[11])
{
    memcpy(b, t->b, 9);
    b[9] = (uint8_t)(t->tipo << 5);
    b[10] = 0;
    const uint32_t c = crc12(b);
    b[9] |= (uint8_t)(c >> 7);
    b[10] = (uint8_t)(c << 1);
}

void Js8_Tonos(const Js8_Trama *t, uint32_t modo, uint8_t tonos[JS8_NN])
{
    uint8_t b[11];
    bits87(t, b);
    memset(tonos, 0, JS8_NN);
    for (int g = 0; g < 3; g++)
        for (int k = 0; k < 7; k++)
            tonos[36 * g + k] = cost[modo != JS8_NORMAL][g][k];
    for (int i = 0; i < 87; i++) {
        uint32_t x = 0;
        for (int j = 0; j < 11; j++)
            x ^= js8_gen[i][j] & b[j];
        x ^= x >> 4; x ^= x >> 2; x ^= x >> 1;
        tonos[7 + i / 3] |= (uint8_t)((x & 1u) << (2 - i % 3));
        tonos[43 + i / 3] |= (uint8_t)((b[i >> 3] >> (7 - (i & 7)) & 1) << (2 - i % 3));
    }
}

/* ---- corrector de errores ---- */
static float th(float x)
{
    if (x < -4.97f) return -1.0f;
    if (x > 4.97f) return 1.0f;
    const float x2 = x * x;
    return x * (945.0f + x2 * (105.0f + x2)) / (945.0f + x2 * (420.0f + x2 * 15.0f));
}

static float ath(float x)
{
    const float x2 = x * x;
    return x * (945.0f + x2 * (-735.0f + x2 * 64.0f)) / (945.0f + x2 * (-1050.0f + x2 * 225.0f));
}

static int ldpc(float *llr, Js8_Trama *t)            /* 1: descifrada y con el CRC bien */
{
    static float msg[87][7];
    float sum[174], s1 = 0, s2 = 0;
    uint8_t bit[174], b[11];
    int ult = 87, atasco = 0;
    for (int n = 0; n < 174; n++) {
        s1 += llr[n];
        s2 += llr[n] * llr[n];
    }
    const float var = (s2 - s1 * s1 / 174.0f) / 174.0f;
    if (!(var > 0))
        return 0;
    const float g = sqrtf(24.0f / var);
    for (int n = 0; n < 174; n++)
        sum[n] = llr[n] *= g;
    memset(msg, 0, sizeof msg);
    for (int it = 0;; it++) {
        int mal = 0;
        for (int n = 0; n < 174; n++)
            bit[n] = sum[n] > 0;
        for (int m = 0; m < 87; m++) {
            int x = 0;
            for (int k = 0; k < js8_nr[m]; k++)
                x ^= bit[js8_nm[m][k]];
            mal += x;
        }
        if (!mal)
            break;
        atasco = mal < ult ? 0 : atasco + 1;
        ult = mal;
        if (it >= 25 || (atasco >= 5 && it >= 10 && mal > 15))
            return 0;
        float sig[174];
        memcpy(sig, llr, sizeof sig);
        for (int m = 0; m < 87; m++) {
            const int nr = js8_nr[m];
            float v[7], izq[7], p = 1.0f;
            for (int k = 0; k < nr; k++) {
                izq[k] = p;
                p *= v[k] = th((msg[m][k] - sum[js8_nm[m][k]]) * 0.5f);
            }
            p = 1.0f;
            for (int k = nr - 1; k >= 0; k--) {
                sig[js8_nm[m][k]] += msg[m][k] = -2.0f * ath(izq[k] * p);
                p *= v[k];
            }
        }
        memcpy(sum, sig, sizeof sum);
    }
    memset(b, 0, sizeof b);
    for (int i = 0; i < 87; i++)
        b[i >> 3] |= (uint8_t)(bit[87 + i] << (7 - (i & 7)));
    memcpy(t->b, b, 9);
    t->tipo = b[9] >> 5;
    const uint32_t c = (uint32_t)(b[9] & 0x1F) << 7 | b[10] >> 1;
    b[9] &= 0xE0;
    b[10] = 0;
    return crc12(b) == c;
}

/* ---- el espectro ---- */
#define FMIN  300
#define FMAX  2700
#define FMAX_N 5120                                  /* transformada mas larga: 2 simbolos del modo lento */
#define NBMAX 768                                    /* (FMAX - FMIN) / 3,125 */
#define MAGMAX (190 * 2 * NBMAX)                     /* el modo lento: 189 medios simbolos */
#define SPS   16
#define PAD   2
#define NZ    (SPS * (JS8_NN + 2 * PAD))
#define FFTMEM 90000u
typedef struct { float s; int16_t t, f; } Cand;      /* t en medios simbolos, f en medios tonos */
struct rx {
    float ventana[FMAX_N], entra[FMAX_N];
    kiss_fft_cpx sale[FMAX_N / 2 + 1];
    float z[NZ][2], tab[2 * SPS][2], cs[JS8_NN][8][2];
    Cand cand[JS8_CAND];
    uint32_t fft[FFTMEM / 4u];
    uint8_t mag[MAGMAX];
};
static struct rx *R;
static const int16_t *anillo;
static kiss_fftr_cfg cfg;
static uint32_t activo, modo_, m_fft = 99, de_;      /* de_: muestra donde empieza el turno */
static int nsps, nb, bin0, paso, pasos, antes;       /* paso: medios simbolos hechos; antes: muestras que se mira por delante */

uint32_t Js8_Bytes(void) { return sizeof(struct rx); }

void Js8_Init(void *mem, const int16_t *a)
{
    R = (struct rx *)mem;
    anillo = a;
    activo = 0;
    m_fft = 99;
    for (int i = 0; i < 2 * SPS; i++) {
        R->tab[i][0] = cosf(PI2 * (float)i / (2 * SPS));
        R->tab[i][1] = -sinf(PI2 * (float)i / (2 * SPS));
    }
}

/* cuanto se busca a cada lado de la hora, en ms */
static int margen(uint32_t m) { return m == JS8_TURBO ? 900 : m == JS8_RAPIDO ? 1500 : 2400; }

void Js8_Turno(uint32_t m, uint32_t de)
{
    size_t n = FFTMEM;
    nsps = js8_modo[m].nsps;
    if (m != m_fft) {
        m_fft = m;
        cfg = kiss_fftr_alloc(2 * nsps, 0, R->fft, &n);
        for (int i = 0; i < 2 * nsps; i++) {
            const float v = sinf(PI2 * 0.5f * (float)i / (float)(2 * nsps));
            R->ventana[i] = v * v / (32768.0f * (float)nsps);
        }
    }
    modo_ = m;
    bin0 = FMIN * nsps / FS;
    nb = (FMAX - FMIN) * nsps / FS;
    /* el primer medio simbolo mirado cae margen() antes de la hora buena */
    antes = (margen(m) - js8_modo[m].espera) * 8;
    pasos = 2 * JS8_NN + 2 * margen(m) * 8 / (nsps / 2) + 1;
    if (pasos > MAGMAX / (2 * nb))
        pasos = MAGMAX / (2 * nb);
    de_ = de;
    paso = 0;
    activo = cfg != 0;
}

void Js8_Nada(void) { activo = 0; }

/* cada paso es una transformada de dos simbolos, centrada en el simbolo que mide */
int Js8_Avanza(uint32_t wr)
{
    if (!activo)
        return 0;
    while (paso < pasos) {
        const uint32_t a = de_ - (uint32_t)antes + (uint32_t)(paso * nsps / 2) - (uint32_t)(nsps / 2);
        if ((int32_t)(wr - a) < 2 * nsps)
            return 0;
        for (int i = 0; i < 2 * nsps; i++)
            R->entra[i] = (float)anillo[(a + (uint32_t)i) % JS8_ANILLO] * R->ventana[i];
        kiss_fftr(cfg, R->entra, R->sale);
        uint8_t *o = R->mag + paso * 2 * nb;
        for (int f = 0; f < 2 * nb; f++) {
            const kiss_fft_cpx c = R->sale[2 * bin0 + f];
            const int v = (int)(20.0f * log10f(1E-12f + c.r * c.r + c.i * c.i) + 240.0f);     /* medios dB */
            o[f] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
        }
        paso++;
    }
    return 1;
}

/* ---- la busqueda: cuanto sobresalen los tonos de sincronia sobre los otros siete ---- */
static int busca(void)
{
    const int tmax = pasos - 2 * JS8_NN + 1, fmax = 2 * nb - 14;
    int n = 0;
    for (int f = 0; f < fmax; f++)
        for (int t = 0; t < tmax; t++) {
            int s = 0;
            for (int g = 0; g < 3; g++)
                for (int k = 0; k < 7; k++) {
                    const uint8_t *p = R->mag + (t + 2 * (36 * g + k)) * 2 * nb + f;
                    s += 8 * p[2 * cost[modo_ != JS8_NORMAL][g][k]] - (p[0] + p[2] + p[4] + p[6] + p[8] + p[10] + p[12] + p[14]);
                }
            const float x = (float)s / (7.0f * 21.0f);
            if (x < 3.0f)                            /* 1,5 dB de media */
                continue;
            int k, peor = 0;                         /* de los que caen al lado, solo el mejor */
            for (k = 0; k < n; k++) {
                const int df = R->cand[k].f - f, dt = R->cand[k].t - t;
                if (df <= 1 && df >= -1 && dt <= 2 && dt >= -2)
                    break;
                if (R->cand[k].s < R->cand[peor].s)
                    peor = k;
            }
            if (k == n && n < JS8_CAND)
                R->cand[n++].s = 0;
            else if (k == n)
                k = peor;
            if (R->cand[k].s < x) {
                R->cand[k].s = x;
                R->cand[k].f = (int16_t)f;
                R->cand[k].t = (int16_t)t;
            }
        }
    for (int i = 1; i < n; i++) {                    /* los mejores primero */
        const Cand c = R->cand[i];
        int k = i;
        for (; k && R->cand[k - 1].s < c.s; k--)
            R->cand[k] = R->cand[k - 1];
        R->cand[k] = c;
    }
    return n;
}

/* ---- un candidato, en fase ---- */
static void baja(float hz, uint32_t ini)             /* a banda base, centrado entre los 8 tonos, 16 muestras por simbolo */
{
    const int d = nsps / SPS;
    const float w = PI2 * (hz / FS + 3.5f / (float)nsps), cr = cosf(w), sr = -sinf(w);
    float c = 1.0f, s = 0.0f, a0 = 0, a1 = 0;
    uint32_t at = ini - (uint32_t)(PAD * nsps) - (uint32_t)(d / 2);
    for (int k = -1; k < NZ; k++) {
        float u0 = 0, u1 = 0, d0 = 0, d1 = 0;
        for (int i = 0; i < d; i++, at++) {
            const float v = (float)anillo[at % JS8_ANILLO], u = ((float)i + 0.5f) / (float)d, a = v * c, b = v * s, t = c * cr - s * sr;
            s = c * sr + s * cr;
            c = t;
            u0 += a * u;
            u1 += b * u;
            d0 += a * (1.0f - u);
            d1 += b * (1.0f - u);
        }
        const float g = 1.5f - 0.5f * (c * c + s * s);
        c *= g;
        s *= g;
        if (k >= 0) {
            R->z[k][0] = a0 + d0;
            R->z[k][1] = a1 + d1;
        }
        a0 = u0;
        a1 = u1;
    }
}

static void corr(int at, int tono, float *re, float *im)
{
    float r = 0, q = 0;
    const int inc = 2 * tono - 7;
    int p = 0;
    for (int i = 0; i < SPS; i++, p = (p + inc) & (2 * SPS - 1)) {
        if (at + i < 0 || at + i >= NZ)
            continue;
        const float *v = R->z[at + i], *t = R->tab[p];
        r += v[0] * t[0] - v[1] * t[1];
        q += v[0] * t[1] + v[1] * t[0];
    }
    *re = r;
    *im = q;
}

static int sabido(int s) { return s % 36 < 7 ? cost[modo_ != JS8_NORMAL][s / 36][s % 36] : -1; }

#define NF 25                                        /* +-0,6 tonos y +-10/16 de simbolo: el ruido puede dar por mejor la casilla de al lado */
#define DF(f) (-0.6f + 0.05f * (float)(f))
static float afina(int *off, int cerca)              /* cerca: solo +-0,3 tonos y +-6/16. Instante y frecuencia (en tonos) con la sincronia */
{
    float top = -1, df = 0, giro[NF][7][2];
    for (int f = 0; f < NF; f++)
        for (int k = 0; k < 7; k++) {
            giro[f][k][0] = cosf(-PI2 * DF(f) * (float)k);
            giro[f][k][1] = sinf(-PI2 * DF(f) * (float)k);
        }
    for (int t = cerca ? -6 : -10; t <= (cerca ? 6 : 10); t++) {
        float e[NF] = { 0 };
        for (int m = 0; m < 3; m++) {
            float r[7], q[7];
            for (int k = 0; k < 7; k++) {
                corr(t + (PAD + 36 * m + k) * SPS, cost[modo_ != JS8_NORMAL][m][k], &r[k], &q[k]);
                if (k & 1) {
                    r[k] = -r[k];
                    q[k] = -q[k];
                }
            }
            for (int f = 0; f < NF; f++) {
                float a = 0, b = 0;
                for (int k = 0; k < 7; k++) {
                    const float c = giro[f][k][0], s = giro[f][k][1];
                    a += r[k] * c - q[k] * s;
                    b += r[k] * s + q[k] * c;
                }
                e[f] += a * a + b * b;
            }
        }
        for (int f = cerca ? 6 : 0; f < (cerca ? NF - 6 : NF); f++)
            if (e[f] > top) {
                top = e[f];
                *off = t;
                df = DF(f);
            }
    }
    return df;
}

static void metricas(int g, float *llr)              /* los 174 bits, con grupos de g simbolos; en JS8 el tono es el numero, sin Gray */
{
    int bit = 0;
    for (int s0 = 0; s0 < JS8_NN; s0 += g) {
        const int n = JS8_NN - s0 < g ? JS8_NN - s0 : g;
        int kt[3], datos = 0;
        float mejor[9][2] = { { 0 } };
        for (int i = 0; i < n; i++)
            datos += (kt[i] = sabido(s0 + i)) < 0;
        if (!datos)
            continue;
        for (int c = 0; c < 1 << (3 * datos); c++) {
            float r = 0, q = 0;
            int sh = 3 * datos;
            for (int i = 0; i < n; i++) {
                int t = kt[i];
                if (t < 0)
                    t = c >> (sh -= 3) & 7;
                r += R->cs[s0 + i][t][0];
                q += R->cs[s0 + i][t][1];
            }
            const float a = r * r + q * q;
            for (int b = 0; b < 3 * datos; b++) {
                const int v = c >> (3 * datos - 1 - b) & 1;
                if (a > mejor[b][v])
                    mejor[b][v] = a;
            }
        }
        for (int b = 0; b < 3 * datos; b++)
            llr[bit++] = sqrtf(mejor[b][1]) - sqrtf(mejor[b][0]);
    }
}

/* 0: nada; -1: nada, pero se fue lejos del candidato y merece otra vuelta mirando solo cerca */
static int prueba(const Cand *c, Js8_Oida *o, int cerca)
{
    float hz = (float)(2 * bin0 + c->f) * 0.5f * (float)FS / (float)nsps;
    uint32_t ini = de_ - (uint32_t)antes + (uint32_t)(c->t * nsps / 2);
    baja(hz, ini);
    int off = 0, bien = 0;
    const float df = afina(&off, cerca), w = -PI2 * df / SPS, cr = cosf(w), sr = sinf(w);
    float a = 1.0f, b = 0.0f;
    hz += df * (float)FS / (float)nsps;
    ini += (uint32_t)(off * nsps / SPS);
    for (int k = 0; k < NZ; k++) {
        const float x = R->z[k][0], y = R->z[k][1], t = a * cr - b * sr;
        R->z[k][0] = x * a - y * b;
        R->z[k][1] = x * b + y * a;
        b = a * sr + b * cr;
        a = t;
    }
    for (int s = 0; s < JS8_NN; s++) {
        float p[8];
        int m = 0;
        for (int t = 0; t < 8; t++) {
            float *v = R->cs[s][t];
            corr(off + (PAD + s) * SPS, t, &v[0], &v[1]);
            p[t] = v[0] * v[0] + v[1] * v[1];
            if (s & 1) {                             /* medio ciclo por simbolo: el centro cae entre dos tonos */
                v[0] = -v[0];
                v[1] = -v[1];
            }
            if (p[t] > p[m])
                m = t;
        }
        bien += m == sabido(s);
    }
    const int nada = off > 6 || off < -6 || df > 0.32f || df < -0.32f ? -1 : 0;
    if (bien < 6)                                    /* al azar salen 3 de 21 */
        return nada;
    for (int g = 3; g; g--) {
        float llr[174];
        uint8_t tonos[JS8_NN];
        metricas(g, llr);
        if (!ldpc(llr, &o->t))
            continue;
        /* lo descifrado, contra lo oido: un acierto por casualidad del CRC no se parece */
        float s = 0, r = 0;
        int ig = 0;
        Js8_Tonos(&o->t, modo_, tonos);
        for (int i = 0; i < JS8_NN; i++) {
            float top = 0, p = 0;
            for (int t = 0; t < 8; t++) {
                const float *v = R->cs[i][t], e = v[0] * v[0] + v[1] * v[1];
                if (t == tonos[i])
                    s += p = e;
                else
                    r += e / 7.0f;
                if (e > top)
                    top = e;
            }
            ig += p >= top;
        }
        if (ig < 28)
            return nada;
        const float q = s / r - 1.0f, x = 10.0f * log10f((q > 0.01f ? q : 0.01f) * (float)FS / (float)nsps / 2500.0f);
        o->snr = (int16_t)(x < -30.0f ? -30.0f : x > 49.0f ? 49.0f : x + (x < 0 ? -0.5f : 0.5f));
        o->hz = hz;
        o->dt = (int16_t)((int32_t)(ini - de_) / 8 - js8_modo[modo_].espera);
        return 1;
    }
    return nada;
}

void Js8_Busca(const volatile uint32_t *wr, void (*sale)(const Js8_Oida *))
{
    if (!activo)
        return;
    activo = 0;
    memset(R->cand, 0, sizeof R->cand);
    const int n = busca();
    for (int i = 0; i < n; i++) {
        Js8_Oida o;
        /* su principio, sigue en el anillo? */
        if (!R->cand[i].s || *wr - (de_ - (uint32_t)antes + (uint32_t)(R->cand[i].t * nsps / 2 - 3 * nsps)) > JS8_ANILLO - 4096u)
            continue;
        int r = prueba(&R->cand[i], &o, 0);
        if (r < 0)
            r = prueba(&R->cand[i], &o, 1);
        if (r <= 0)
            continue;
        sale(&o);
        for (int k = i + 1; k < n; k++) {            /* los demas candidatos de la misma senal */
            const float d = (float)(2 * bin0 + R->cand[k].f) * 0.5f - o.hz * (float)nsps / FS;
            if (d < 1.0f && d > -1.0f)
                R->cand[k].s = 0;
        }
    }
}

/* ---- emision: FSK de fase continua, como JS8Call, con los extremos suavizados ---- */
static uint8_t sal[JS8_NN];
static uint32_t s_n, s_nsps;
static float s_hz, s_fase;

void Js8_Emite(const Js8_Trama *t, uint32_t m, float hz)
{
    Js8_Tonos(t, m, sal);
    s_nsps = js8_modo[m].nsps;
    s_hz = hz;
    s_n = 0;
    s_fase = 0;
}

int16_t Js8_Muestra(int *fin)
{
    const uint32_t n = s_n, total = JS8_NN * s_nsps, r = 80u;
    if (n >= total) {
        *fin = 1;
        return 0;
    }
    s_n++;
    s_fase += PI2 * (s_hz / FS + (float)sal[n / s_nsps] / (float)s_nsps);
    if (s_fase > PI2)
        s_fase -= PI2;
    float a = 16384.0f;
    if (n < r || n >= total - r)
        a *= 0.5f - 0.5f * cosf(0.5f * PI2 * (float)(n < r ? n : total - n) / (float)r);
    return (int16_t)(a * sinf(s_fase));
}
