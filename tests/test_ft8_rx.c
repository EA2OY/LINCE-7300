/* Banco de recepcion FT8 / FT4 / FT2 en el PC (EA2OY, GPLv3).
 *   test_ft8_rx tabla          compara tonos y constantes con las de Decodium 4 (FT2)
 *   test_ft8_rx curva M SNR N [retraso_ms] [osr]   porcentaje descifrado con y sin la parte coherente
 *   test_ft8_rx ruido M N      falsos descifrados en N turnos de solo ruido
 * La senal FT4/FT2 se genera con las formulas de generate_ft2_ft4_wave de Decodium (GPLv3), portadas aqui:
 * no usa el modulador de la app. SNR en 2500 Hz, como WSJT-X. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common/monitor.h"
#include "ft8/constants.h"
#include "ft8/encode.h"
#include "ft8/message.h"
#include "../mods/ft8/src/rx.h"
#include "../mods/ft8/src/ft8_snr.h"
void *ic_alloc(uint32_t n) { return calloc(1, n); }
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static unsigned long long rs = 88172645463325252ull;
static double uni(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return ((rs >> 11) + 0.5) / 9007199254740992.0; }
static double gauss(void) { return sqrt(-2 * log(uni())) * cos(2 * M_PI * uni()); }
static double pulse(double bt, double t) { double k = M_PI * sqrt(2 / log(2)) * bt; return 0.5 * (erf(k * (t + 0.5)) - erf(k * (t - 0.5))); }

/* Decodium: 103 tonos (sin rampas), pulso de 3 simbolos, una rampa a cada lado */
static int wave(uint32_t mode, const uint8_t *tones, double f0, double *w)
{
    int nsps = (int)rx_nsps(mode), nsym = mode ? 103 : 79, pad = mode ? 1 : 0;
    const uint8_t *t = mode ? tones + 1 : tones;
    int n = (nsym + 2) * nsps;
    double *d = calloc((size_t)n, sizeof *d), phi = 0;
    for (int j = 0; j < nsym; j++)
        for (int i = 0; i < 3 * nsps; i++)
            d[j * nsps + i] += 2 * M_PI / nsps * pulse(mode ? 1.0 : 2.0, (i + 1 - 1.5 * nsps) / nsps) * t[j];
    for (int i = 0; i < n; i++) {
        w[i] = sin(phi);
        phi = fmod(phi + d[i] + 2 * M_PI * f0 / RX_FS, 2 * M_PI);
        double g = i < nsps ? 0.5 * (1 - cos(M_PI * i / nsps)) : i >= n - nsps ? 0.5 * (1 + cos(M_PI * (i - (n - nsps)) / nsps)) : 1;
        w[i] *= pad ? g : (i >= nsps && i < n - nsps);
    }
    free(d);
    return n;
}

static monitor_t mon;
static int cap;
static void setup(uint32_t mode, int osr)
{
    rx_set_mode(mode);
    monitor_config_t c = { 300.0f, 2700.0f, RX_FS, osr, 2, mode ? FTX_PROTOCOL_FT4 : FTX_PROTOCOL_FT8 };
    monitor_init(&mon, &c);
    cap = mon.wf.max_blocks * mon.block_size;
}

static int listar;
static double sdb, sdb2;                        /* error de la medida de SNR */
static double verdad;
static ftx_candidate_t cand[100];
static float work[RX_COH_FLOATS], frame[1280];
static int ncand;
/* 1 = mensaje bueno con ft8_lib, 2 = solo con la parte coherente, 0 = nada; *bad = descifrados falsos */
static int receive(uint32_t mode, int osr, const int16_t *x, const uint8_t *want, int *bad, float *hz, int *at)
{
    monitor_reset(&mon);
    memset(mon.last_frame, 0, (size_t)mon.nfft * sizeof(float));
    for (int b = 0; b < mon.wf.max_blocks; b++) {
        for (int i = 0; i < mon.block_size; i++)
            frame[i] = x[b * mon.block_size + i] / 32768.0f;
        monitor_process(&mon, frame);
    }
    ncand = ftx_find_candidates(&mon.wf, 100, cand, getenv("UMBRAL") ? atoi(getenv("UMBRAL")) : 8);
    int got = 0;
    for (int pass = 1; pass <= 2; pass++)
        for (int i = 0; i < ncand; i++) {
            ftx_message_t m;
            ftx_decode_status_t st;
            float f = (mon.min_bin + cand[i].freq_offset + (float)cand[i].freq_sub / 2) * RX_FS / mon.block_size;
            int s = rx_start(mode, osr, 2, &cand[i]);
            if (!(pass == 1 ? ftx_decode_candidate(&mon.wf, &cand[i], 25, &m, &st)
                            : rx_coh_decode(x, cap, mon.block_size, &f, &s, work, 25, &m, &st)))
                continue;
            if (listar) {
                char text[FTX_MAX_MESSAGE_LENGTH];
                ftx_message_offsets_t o;
                if (ftx_message_decode(&m, 0, text, &o) == FTX_MESSAGE_RC_OK)
                    printf("%.0f %d %s\n", f, s / 8, text);
                return pass;
            }
            if (want && !memcmp(m.payload, want, 9)) {
                if (!got) {
                    got = pass;
                    uint8_t tn[FT4_NN];
                    if (mode) ft4_encode(m.payload, tn); else ft8_encode(m.payload, tn);
                    double e = ft8_snr(&mon.wf, &cand[i], tn, ft8_noise_power(&mon.wf), mode == M_FT2 ? SNR_OFFSET_FT2 : mode ? SNR_OFFSET_FT4 : SNR_OFFSET) - verdad;
                    sdb += e;
                    sdb2 += e * e;
                    *hz = f;
                    *at = s;
                }
            } else
                ++*bad;
        }
    return got;
}

/* Decodium-4.0-Core-Shannon dff682c, Modulator/FtxMessageEncoder.cpp, map_ft2_ft4_tones */
static const int icos4[4][4] = { { 0, 1, 3, 2 }, { 1, 0, 2, 3 }, { 2, 3, 1, 0 }, { 3, 2, 0, 1 } };
static const int rvec[77] = {
#include "decodium_rvec.inc"
};

static int tabla(void)
{
    int bad = 0;
    for (int m = 0; m < 4; m++)
        for (int k = 0; k < 4; k++)
            bad += icos4[m][k] != kFT4_Costas_pattern[m][k];
    for (int i = 0; i < 77; i++)
        bad += rvec[i] != (kFT4_XOR_sequence[i / 8] >> (7 - i % 8) & 1);
    ftx_message_t msg;
    ftx_message_init(&msg);
    ftx_message_encode(&msg, 0, "CQ EA2OY IN91");
    uint8_t t[FT4_NN];
    ft4_encode(msg.payload, t);
    for (int m = 0; m < 4; m++)
        for (int k = 0; k < 4; k++)
            bad += t[1 + 33 * m + k] != icos4[m][k];
    printf("constantes frente a Decodium: %d diferencias\n%s\n", bad, bad ? "FAIL" : "PASS");
    return bad != 0;
}

/* mensaje doble de una expedicion (0.1): "K1ABC RR73; W9XYZ <KH7Z> -08" = c28 c28 h10 r5, n3 = 1, i3 = 0 */
static int doble(ftx_message_t *m, const char *texto)
{
    char a[14], b[14], z[14], t[40];
    int db;
    if (sscanf(texto, "%13s RR73; %13s <%13[^>]> %d", a, b, z, &db) != 4) return 0;
    ftx_message_t s;
    ftx_message_init(&s);
    sprintf(t, "%s %s RR73", a, b);
    if (ftx_message_encode(&s, 0, t) != FTX_MESSAGE_RC_OK) return 0;
    unsigned long long n58 = 0;
    for (int i = 0, fin = 0; i < 11; i++) {
        const char *al = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/";
        fin |= !z[i];
        n58 = n58 * 38 + (fin ? 0 : (unsigned)(strchr(al, z[i]) - al));
    }
    const unsigned h10 = (unsigned)((47055833459ull * n58) >> 42 & 0x3fffff) >> 12, r = (unsigned)(db + 30) / 2;
    memset(m, 0, sizeof *m);
    for (int i = 0; i < 77; i++) {
        int j = i < 28 ? i : i + 1, v = i < 56 ? s.payload[j / 8] >> (7 - j % 8) & 1 : i < 66 ? h10 >> (65 - i) & 1 : i < 71 ? r >> (70 - i) & 1 : i == 73;
        m->payload[i / 8] |= (uint8_t)(v << (7 - i % 8));
    }
    return 1;
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "tabla"))
        return tabla();
    uint32_t mode = (uint32_t)atoi(argv[2]);
    if (!strcmp(argv[1], "genera")) {              /* genera M TEXTO HZ archivo.s16 : la senal sola, a 8 kHz */
        ftx_message_t msg;
        ftx_message_init(&msg);
        if (strchr(argv[3], ';') ? !doble(&msg, argv[3]) : ftx_message_encode(&msg, 0, argv[3]) != FTX_MESSAGE_RC_OK)
            return 1;
        uint8_t t[FT4_NN];
        if (mode) ft4_encode(msg.payload, t); else ft8_encode(msg.payload, t);
        double *w = calloc(121000, sizeof *w);
        int n = wave(mode, t, atof(argv[4]), w), from = mode ? 0 : 1280;
        FILE *f = fopen(argv[5], "wb");
        for (int i = from; i < n - from; i++) {
            int16_t v = (int16_t)(8000 * w[i]);
            fwrite(&v, 2, 1, f);
        }
        return fclose(f);
    }
    if (!strcmp(argv[1], "descifra")) {            /* descifra M archivo.s16 : un turno a 8 kHz */
        int16_t *x = calloc(121000, sizeof *x);
        FILE *f = fopen(argv[3], "rb");
        fread(x, 2, 120000, f);
        fclose(f);
        setup(mode, 2);
        for (int i = 0; i < cap; i++)
            x[i] += (int16_t)(20 * gauss());
        int bad = 0, s;
        float hz;
        listar = 1;
        receive(mode, 2, x, 0, &bad, &hz, &s);
        return 0;
    }
    int noise = !strcmp(argv[1], "ruido"), osr = argc > 6 ? atoi(argv[6]) : 2;
    double snr = noise ? 0 : atof(argv[3]);
    /* AP=1: solo CQ; 2: CQ y para EA2OY; 3: ademas, en contacto con EA1ABC. MSJ: 0 el de siempre, 1 CQ, 2 de EA1ABC para EA2OY */
    static rx_ap_t aps[4];
    const int nap = getenv("AP") ? atoi(getenv("AP")) : 0, msj = getenv("MSJ") ? atoi(getenv("MSJ")) : 0;
    extern float rx_ap_mal;
    if (getenv("MAL")) rx_ap_mal = atof(getenv("MAL"));
    if (nap && (!rx_ap_texto(&aps[0], "CQ K1ABC FN42", 29, 0) || !rx_ap_texto(&aps[1], "EA2OY K1ABC FN42", 29, 0) || !rx_ap_texto(&aps[2], "EA2OY EA1ABC RR73", 58, 0))) return 2;
    if (nap == 3) { rx_ap_t t = aps[0]; aps[0] = aps[2]; aps[2] = t; }
    rx_ap = aps; rx_ap_n = nap;
    int n = atoi(argv[noise ? 3 : 4]), delay = argc > 5 ? atoi(argv[5]) : 500;
    ft8_snr_init();
    verdad = snr;
    setup(mode, osr);
    int16_t *x = calloc(121000, sizeof *x);
    double *w = calloc(121000, sizeof *w), sd = 1000, amp = sqrt(2 * pow(10, snr / 10) * 2500 * sd * sd / 4000);
    int a = 0, c = 0, bad = 0;
    double ef = 0, et = 0;
    rs ^= (unsigned long long)(int)(snr * 10 + 1000) * 7919u + (unsigned)delay;
    for (int k = 0; k < n; k++) {
        ftx_message_t msg;
        ftx_message_init(&msg);
        char text[40];
        sprintf(text, "EA2OY EA%d%c%c%c -%02d", k % 9 + 1, 'A' + k % 26, 'A' + k / 26 % 26, 'A' + k * 7 % 26, k % 20 + 1);
        if (msj == 1) sprintf(text, "CQ EA%d%c%c%c IN%02d", k % 9 + 1, 'A' + k % 26, 'A' + k / 26 % 26, 'A' + k * 7 % 26, k % 90 + 10);
        if (msj == 2) sprintf(text, "EA2OY EA1ABC -%02d", k % 20 + 1);
        ftx_message_encode(&msg, 0, text);
        uint8_t t[FT4_NN];
        if (mode) ft4_encode(msg.payload, t); else ft8_encode(msg.payload, t);
        double f0 = 400 + uni() * 2000, frac = uni() * rx_nsps(mode);
        int len = noise ? 0 : wave(mode, t, f0, w), at = delay * 8 + (int)frac - (int)rx_nsps(mode) / 2;
        if (!mode) at -= 1280;                 /* wave() deja un simbolo de silencio delante en FT8 */
        for (int i = 0; i < cap; i++) {
            double v = sd * gauss() + (i >= at && i < at + len ? amp * w[i - at] : 0);
            x[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        float hz = 0;
        int s = 0, r = receive(mode, osr, x, noise ? 0 : msg.payload, &bad, &hz, &s);
        a += r == 1;
        c += r == 2;
        if (r) {
            ef += fabs(hz - f0);
            et += abs(s - (mode ? at : at + 1280)) / 8.0;
        }
    }
    static const char *const nm[] = { "FT8", "FT4", "FT2" };
    printf("%s %+5.1f dB  retraso %4d ms: ft8_lib %3d %%  con coherente %3d %%  falsos %d  error medio %.1f Hz %.1f ms  candidatos %d  SNR medida %+.1f dB (dispersion %.1f)\n",
           nm[mode], snr, delay, 100 * a / n, 100 * (a + c) / n, bad, a + c ? ef / (a + c) : 0, a + c ? et / (a + c) : 0, ncand,
           a + c ? sdb / (a + c) : 0, a + c ? sqrt(sdb2 / (a + c) - pow(sdb / (a + c), 2)) : 0);
    return 0;
}
