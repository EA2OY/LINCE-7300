/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: el modem de APRS en el PC. test_aprs BAUDIOS < audio (16 bits, 8 kHz): las tramas, en hexadecimal. test_aprs tx BAUDIOS: una trama de aprs_tx.c a la salida */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "../mods/aprs/src/modem.h"
#include "../mods/aprs/src/aprs_tx.h"
static void sale(const uint8_t *b, uint32_t n, int c) { for (uint32_t i = 0; i < n; i++) printf("%02x", b[i]); printf(" %d\n", c); }
int main(int a, char **v)
{
    static int16_t x[800];
#ifdef _WIN32
    _setmode(0, _O_BINARY); _setmode(1, _O_BINARY);
#endif
    if (a > 2) {
        static struct aprs_mod m;
        uint8_t f[200];
        const struct aprs_tx_station s = { "EA1AAA-7", "WIDE1-1", '/', '>', 0, "" };
        const uint32_t n = aprs_tx_frame(&s, ">PRUEBA DE LINCE", 16, f, 200);
        aprs_mod_start(&m, f, n, 400, 10000, 0, (uint32_t)atoi(v[2]));
        memset(x, 0, sizeof x); fwrite(x, 2, 800, stdout);
        while (aprs_mod_samples(&m, x, 800)) fwrite(x, 2, 800, stdout);
        memset(x, 0, sizeof x); fwrite(x, 2, 800, stdout);
        return 0;
    }
    Pk_Empieza((uint32_t)atoi(v[1]), sale);
    for (size_t n; (n = fread(x, 2, 800, stdin)) > 0;) Pk_Mete(x, (uint32_t)n);
    fprintf(stderr, "%u buenas %u malas\n", pk_buenas, pk_malas);
    return 0;
}
