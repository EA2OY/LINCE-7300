/* Decodificacion coherente de FT8 / FT4 / FT2 (EA2OY, GPLv3).
 * El decodificador de ft8_lib mira la potencia de cada simbolo por separado. Los tres modos son GFSK con indice
 * 1: respecto a la portadora, la fase es la misma al empezar cada simbolo, y varios simbolos seguidos se
 * pueden sumar en fase. Aqui se toma el audio del candidato, se afinan su frecuencia y su instante con los
 * grupos de Costas y se prueban todas las combinaciones de 4, 2 y 1 simbolos (FT8: 3, 2 y 1) (tecnica conocida de
 * WSJT-X; el codigo es propio). Los simbolos de sincronia, ya conocidos, acotan las combinaciones. */
#pragma GCC optimize("O2")
#include <math.h>
#include "ft8/constants.h"
#include "rx.h"

#define SPS 16                                  /* muestras complejas por simbolo tras diezmar */
#define NS 103                                  /* simbolos sin las dos rampas (FT8: 79) */
#define PAD 2                                   /* simbolos de margen a cada lado */
#define NZ (SPS * (105 + 2 * PAD))
#define TWO_PI 6.2831853f

const rx_ap_t *rx_ap;
int rx_ap_n;

static float (*z)[2];                           /* la senal, centrada entre los 4 tonos */
static float tab[SPS * 2][2];                   /* e^(-j pi k / 16) : medios ciclos por simbolo */

/* la trama: tonos, bits por simbolo, simbolos, grupos de Costas (cuantos, largo, cada cuanto), rampa inicial */
static struct frame { int nt, nb, ns, sg, sl, sp, lead; } fr;
static const struct frame FR8 = { 8, 3, 79, 3, 7, 36, 0 }, FR4 = { 4, 2, 103, 4, 4, 33, 1 };

static int costas(int m, int k)
{
    return fr.nt == 8 ? kFT8_Costas_pattern[k] : kFT4_Costas_pattern[m][k];
}

static int known(int s)                         /* tono de un simbolo de sincronia, o -1 */
{
    int m = s / fr.sp, k = s % fr.sp;
    return k < fr.sl ? costas(m, k) : -1;
}

/* el audio baja a banda base (centro entre los tonos) y a 16 muestras por simbolo */
static void down(const int16_t *x, int n, int nsps, float hz, int start)
{
    const int d = nsps / SPS;
    const float w = TWO_PI * (hz * nsps / RX_FS + 0.5f * (float)(fr.nt - 1)) / (float)nsps;
    const float cr = cosf(w), sr = -sinf(w);
    float c = 1.0f, s = 0.0f, acc[2][2] = { { 0, 0 }, { 0, 0 } };
    int at = start - PAD * nsps - d / 2;
    /* filtro triangular de 2 d muestras: dos cajas con pesos que suben y bajan */
    for (int k = -1; k < NZ; k++) {
        float up[2] = { 0, 0 }, dn[2] = { 0, 0 };
        for (int i = 0; i < d; i++, at++) {
            float v = at >= 0 && at < n ? (float)x[at] : 0.0f, u = ((float)i + 0.5f) / (float)d;
            float a = v * c, b = v * s, t = c * cr - s * sr;
            s = c * sr + s * cr;
            c = t;
            up[0] += a * u;
            up[1] += b * u;
            dn[0] += a * (1.0f - u);
            dn[1] += b * (1.0f - u);
        }
        float g = 1.5f - 0.5f * (c * c + s * s);      /* el oscilador no pierde amplitud */
        c *= g;
        s *= g;
        if (k >= 0) {
            z[k][0] = acc[0][0] + dn[0];
            z[k][1] = acc[0][1] + dn[1];
        }
        acc[0][0] = up[0];
        acc[0][1] = up[1];
    }
}

/* correlacion de un simbolo con un tono; df en ciclos por simbolo ya aplicado por el llamante */
static void corr(int at, int tone, float *re, float *im)
{
    float r = 0, q = 0;
    int step = 2 * tone - (fr.nt - 1);            /* medios ciclos por simbolo: ... -3, -1, 1, 3 ... */
    int p = 0;
    for (int i = 0; i < SPS; i++, p = (p + step) & (2 * SPS - 1)) {
        if (at + i < 0 || at + i >= NZ)
            continue;
        const float *v = z[at + i], *t = tab[p];
        r += v[0] * t[0] - v[1] * t[1];
        q += v[0] * t[1] + v[1] * t[0];
    }
    *re = r;
    *im = q;
}

/* energia de los grupos de Costas para un desplazamiento de tiempo, con 9 errores de frecuencia */
static void sync_at(int off, float *e, int nf, float df0, float dfs)
{
    for (int f = 0; f < nf; f++)
        e[f] = 0;
    for (int m = 0; m < fr.sg; m++) {
        float r[7], q[7];
        for (int k = 0; k < fr.sl; k++) {
            corr(off + (PAD + fr.lead + fr.sp * m + k) * SPS, costas(m, k), &r[k], &q[k]);
            if (k & 1) {                          /* medio ciclo por simbolo: el centro esta entre tonos */
                r[k] = -r[k];
                q[k] = -q[k];
            }
        }
        for (int f = 0; f < nf; f++) {
            float w = -TWO_PI * (df0 + dfs * (float)f), a = 0, b = 0;
            for (int k = 0; k < fr.sl; k++) {
                float c = cosf(w * (float)k), s = sinf(w * (float)k);
                a += r[k] * c - q[k] * s;
                b += r[k] * s + q[k] * c;
            }
            e[f] += a * a + b * b;
        }
    }
}

static float cs[NS][8][2];

/* metricas de los 174 bits con grupos de g simbolos */
static void metrics(int g, float *llr)
{
    int bit = 0;
    const int nb = fr.nb;
    const uint8_t *gray = nb == 3 ? kFT8_Gray_map : kFT4_Gray_map;
    for (int s0 = 0; s0 < fr.ns; s0 += g) {
        int n = fr.ns - s0 < g ? fr.ns - s0 : g, data = 0, kt[4];
        for (int i = 0; i < n; i++) {
            kt[i] = known(s0 + i);
            data += kt[i] < 0;
        }
        if (!data)
            continue;
        float best[9][2];
        for (int b = 0; b < nb * data; b++)
            best[b][0] = best[b][1] = 0;
        for (int c = 0; c < 1 << (nb * data); c++) {
            float r = 0, q = 0;
            int sh = nb * data;
            for (int i = 0; i < n; i++) {
                int t = kt[i];
                if (t < 0) {
                    sh -= nb;
                    t = gray[(c >> sh) & (fr.nt - 1)];
                }
                r += cs[s0 + i][t][0];
                q += cs[s0 + i][t][1];
            }
            float a = r * r + q * q;
            for (int b = 0; b < nb * data; b++) {
                int v = (c >> (nb * data - 1 - b)) & 1;
                if (a > best[b][v])
                    best[b][v] = a;
            }
        }
        for (int b = 0; b < nb * data; b++)
            llr[bit++] = sqrtf(best[b][1]) - sqrtf(best[b][0]);
    }
}

bool rx_coh_decode(const int16_t *x, int n, int nsps, float *hz, int *start, float *work, int max_iterations,
                   ftx_message_t *message, ftx_decode_status_t *status)
{
    static int ready;
    fr = nsps >= 1280 ? FR8 : FR4;
    z = (float (*)[2])work;
    if (!ready) {
        for (int i = 0; i < 2 * SPS; i++) {
            tab[i][0] = cosf(TWO_PI * (float)i / (2 * SPS));
            tab[i][1] = -sinf(TWO_PI * (float)i / (2 * SPS));
        }
        ready = 1;
    }
    down(x, n, nsps, *hz, *start);
    /* +-5/16 de simbolo y +-0,3 de tono alrededor del candidato */
    enum { NF = 13 };
    float e[NF], top = -1, df = 0;
    int off = 0;
    for (int t = -5; t <= 5; t++) {
        sync_at(t, e, NF, -0.3f, 0.05f);
        for (int f = 0; f < NF; f++)
            if (e[f] > top) {
                top = e[f];
                off = t;
                df = -0.3f + 0.05f * (float)f;
            }
    }
    const float tone = (float)RX_FS / (float)nsps;
    *hz += df * tone;
    *start += off * nsps / SPS;
    {                                            /* la correccion de frecuencia, sobre lo ya diezmado */
        const float w = -TWO_PI * df / SPS, cr = cosf(w), sr = sinf(w);
        float c = 1.0f, s = 0.0f;
        for (int k = 0; k < NZ; k++) {
            float a = z[k][0], b = z[k][1], t = c * cr - s * sr;
            z[k][0] = a * c - b * s;
            z[k][1] = a * s + b * c;
            s = c * sr + s * cr;
            c = t;
        }
    }
    int good = 0;
    for (int s = 0; s < fr.ns; s++) {
        float a[8];
        for (int t = 0; t < fr.nt; t++) {
            corr(off + (PAD + fr.lead + s) * SPS, t, &cs[s][t][0], &cs[s][t][1]);
            a[t] = cs[s][t][0] * cs[s][t][0] + cs[s][t][1] * cs[s][t][1];
            if (s & 1) {
                cs[s][t][0] = -cs[s][t][0];
                cs[s][t][1] = -cs[s][t][1];
            }
        }
        int k = known(s);
        if (k >= 0) {
            int b = 0;
            for (int t = 1; t < fr.nt; t++)
                if (a[t] > a[b])
                    b = t;
            good += b == k;
        }
    }
    if (good < 7)                                /* al azar salen 4 de 16 (FT8: 3 de 21): aqui no hay senal */
        return false;
    for (int g = fr.nt == 8 ? 3 : 4; g; g = g == 4 ? 2 : g - 1) {
        float llr[FTX_LDPC_N];
        metrics(g, llr);
        if (rx_decode_llr(fr.nt == 4, llr, max_iterations, message, status))
            return true;
    }
    for (int k = 0; k < rx_ap_n; k++)            /* y sabiendo parte del mensaje */
        for (int g = fr.nt == 8 ? 3 : 4; g; g = g > 2 ? 1 : 0) {
            float llr[FTX_LDPC_N];
            metrics(g, llr);
            if (rx_decode_ap(fr.nt == 4, llr, &rx_ap[k], max_iterations, message, status))
                return true;
        }
    return false;
}

void rx_set_mode(uint32_t mode)
{
    rx_symbol = mode == M_FT2 ? 0.024f : mode == M_LQ16 ? 0.32f : 0;
    /* FT2: se deja de escuchar en 3,45 s para tener tiempo de contestar. Decodium empieza entre 0,3 y 1,15 s
     * del turno; a la senal mas tardia le faltan unos simbolos del final, que el LDPC repone */
    rx_capture = mode == M_FT2 ? 3.45f : mode == M_LQ16 ? 28.2f : 0;     /* LQ16: 88 simbolos; sobra tiempo para descifrar */
    rx_t_min = mode == M_FT2 ? -12 : mode == M_LQ16 ? -5 : -10;
    rx_t_max = mode == M_FT2 ? 58 : mode == M_FT4 ? 30 : mode == M_LQ16 ? 10 : 20;
}

int rx_start(uint32_t mode, int time_osr, int freq_osr, const ftx_candidate_t *c)
{
    int n = (int)rx_nsps(mode);
    return c->time_offset * n + (c->time_sub + 1) * n / time_osr - (n * freq_osr + n) / 2;
}
