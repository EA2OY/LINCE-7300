// SPDX-License-Identifier: GPL-3.0-only - EA2OY: la otra estacion de las pruebas de LQ, con la biblioteca oficial lq_lib.
//   genera M TEXTO HZ salida.s16 (8 kHz)      descifra M entrada.s16 (8 kHz; da "hz dt texto")
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "lq/lq.h"
using namespace lq;
int main(int argc, char **argv)
{
    const Protocol P[4] = { Protocol::LQ8, Protocol::LQ4, Protocol::LQ2, Protocol::LQ16 }; const Protocol p = P[atoi(argv[2])];
    if (std::string(argv[1]) == "genera") {
        Message m; std::vector<float> a;
        if (!parse_message(argv[3], m) || !message_to_audio(m, p, (float)atof(argv[4]), 8000.0f, a)) return 1;
        FILE *f = fopen(argv[5], "wb"); for (float x : a) { short s = (short)(x * 23000.0f); fwrite(&s, 2, 1, f); } fclose(f); return 0;
    }
    std::vector<float> a; FILE *f = fopen(argv[3], "rb"); short s; while (fread(&s, 2, 1, f) == 1) a.push_back(s / 32768.0f); fclose(f);
    while (a.size() < 8000u * (p == Protocol::LQ16 ? 30u : 15u)) a.push_back(0);
    int n = 0;
    for (float hz = 1500; argc > 4 && n < 1; n++) { hz = (float)atof(argv[4]); Message m; if (audio_to_message(a, hz, 8000.0f, p, m)) printf("%g 0 %s\n", hz, format_message(m).c_str()); }
    return 0;
}
