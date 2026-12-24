// SPDX-License-Identifier: GPL-3.0-only
// Receptor de referencia: el de fldigi (P. Jalocha, W1HKJ), sin tocar. olivia_rx TONOS ANCHO CONTESTIA entrada (s16 a 8 kHz)
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using std::string;
#include "pj_mfsk.h"
int main(int, char **a)
{
    MFSK_Receiver<double> r;
    r.Default();
    r.Tones = atoi(a[1]); r.Bandwidth = atoi(a[2]); r.bContestia = atoi(a[3]);
    r.SampleRate = 8000; r.InputSampleRate = 8000; r.SyncMargin = 8; r.SyncIntegLen = 4; r.SyncThreshold = 3.0;
    r.FirstCarrierMultiplier = (1500.0 - r.Bandwidth / 2) / 500.0;
    if (r.Preset() < 0) return 1;
    FILE *f = fopen(a[4], "rb"); short s[512]; double x[512]; size_t n;
    std::vector<short> todo; while ((n = fread(s, 2, 512, f)) > 0) todo.insert(todo.end(), s, s + n);
    todo.insert(todo.end(), 8000 * 20, 0);
    for (size_t i = 0; i + 512 <= todo.size(); i += 512) {
        for (int k = 0; k < 512; k++) x[k] = todo[i + k] / 32768.0;
        r.Process(x, 512); uint8_t c;
        while (r.GetChar(c) > 0) if (c) putchar(c);
    }
    r.Flush(); uint8_t c; while (r.GetChar(c) > 0) if (c) putchar(c);
}
