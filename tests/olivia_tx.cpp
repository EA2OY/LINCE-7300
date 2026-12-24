// SPDX-License-Identifier: GPL-3.0-only
// Emisor de referencia: el de fldigi (P. Jalocha, W1HKJ), sin tocar. olivia_tx TONOS ANCHO CONTESTIA TEXTO SALIDA (doble a 12 kHz)
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using std::string;
#include "pj_mfsk.h"
int main(int, char **a)
{
    MFSK_Transmitter<double> t;
    t.Default();
    t.Tones = atoi(a[1]); t.Bandwidth = atoi(a[2]); t.bContestia = atoi(a[3]);
    t.SampleRate = 8000; t.OutputSampleRate = 12000;
    t.FirstCarrierMultiplier = (1500.0 - t.Bandwidth / 2) / 500.0;
    if (t.Preset() < 0) return 1;
    for (const char *c = a[4]; *c; c++) t.PutChar(*c);
    t.Start(); t.Stop();
    std::vector<double> b(t.MaxOutputLen + 16);
    FILE *f = fopen(a[5], "wb");
    while (t.Running()) { int n = t.Output(b.data()); fwrite(b.data(), 8, n, f); }
    fclose(f);
}
