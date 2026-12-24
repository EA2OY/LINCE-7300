/* Corrector de errores (LDPC 174,91, suma-producto) de FT8 / FT4 / FT2. EA2OY, GPLv3.
 * El mismo metodo que bp_decode de ft8_lib (MIT, de donde vienen las aproximaciones de tanh y atanh), con dos cambios
 * para que quepa en el tiempo de FT2: los productos de cada ecuacion se hacen una vez, no por cada bit, y se abandona
 * un candidato que no mejora (la regla de WSJT-X), que es casi siempre ruido. */
#pragma GCC optimize("O2")
#include "ft8/constants.h"
#include "rx.h"

static float th(float x)
{
    if (x < -4.97f)
        return -1.0f;
    if (x > 4.97f)
        return 1.0f;
    float x2 = x * x;
    return x * (945.0f + x2 * (105.0f + x2)) / (945.0f + x2 * (420.0f + x2 * 15.0f));
}

static float ath(float x)
{
    float x2 = x * x;
    return x * (945.0f + x2 * (-735.0f + x2 * 64.0f)) / (945.0f + x2 * (-1050.0f + x2 * 225.0f));
}

void rx_ldpc(const float llr[], int max_iters, uint8_t plain[], int *ok)
{
    static float msg[FTX_LDPC_M][7];             /* de la ecuacion m al bit de su posicion k */
    float sum[FTX_LDPC_N];                       /* cada bit: lo recibido mas sus tres mensajes */
    int best = FTX_LDPC_M, last = FTX_LDPC_M, stuck = 0;
    for (int m = 0; m < FTX_LDPC_M; m++)
        for (int k = 0; k < 7; k++)
            msg[m][k] = 0;
    for (int n = 0; n < FTX_LDPC_N; n++)
        sum[n] = llr[n];
    for (int it = 0; it < max_iters; it++) {
        int ones = 0, bad = 0;
        for (int n = 0; n < FTX_LDPC_N; n++)
            ones += plain[n] = sum[n] > 0;
        if (!ones)
            break;                               /* todo ceros: no es un mensaje */
        for (int m = 0; m < FTX_LDPC_M; m++) {
            int x = 0;
            for (int k = 0; k < kFTX_LDPC_Num_rows[m]; k++)
                x ^= plain[kFTX_LDPC_Nm[m][k] - 1];
            bad += x;
        }
        if (bad < best)
            best = bad;
        if (!bad)
            break;
        stuck = bad < last ? 0 : stuck + 1;
        last = bad;
        if (stuck >= 5 && it >= 10 && bad > 15)
            break;
        float next[FTX_LDPC_N];
        for (int n = 0; n < FTX_LDPC_N; n++)
            next[n] = llr[n];
        for (int m = 0; m < FTX_LDPC_M; m++) {
            int nr = kFTX_LDPC_Num_rows[m];
            float t[7], pre = 1.0f, left[7];
            for (int k = 0; k < nr; k++) {
                left[k] = pre;
                pre *= t[k] = th((msg[m][k] - sum[kFTX_LDPC_Nm[m][k] - 1]) * 0.5f);
            }
            float right = 1.0f;
            for (int k = nr - 1; k >= 0; k--) {
                next[kFTX_LDPC_Nm[m][k] - 1] += msg[m][k] = -2.0f * ath(left[k] * right);
                right *= t[k];
            }
        }
        for (int n = 0; n < FTX_LDPC_N; n++)
            sum[n] = next[n];
    }
    *ok = best;
}
