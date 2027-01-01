/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: pruebas en PC de voa_proto.h (URL, lector y mejor banda) */
#include <stdio.h>
#include <string.h>
#include "../mods/voacap/src/voa_proto.h"

static int fallos;
#define DEBE(c, msg) do { if (!(c)) { printf("FAIL: %s (linea %d)\n", msg, __LINE__); fallos++; } } while (0)

/* Respuesta real de 26 lineas de ohb.hamclock.app/ham/HamClock/fetchBandConditions.pl */
static const char RESP_REAL[] =
    "0.00,0.00,0.00,0.15,0.04,0.00,0.00,0.00,0.00\r\n"
    "100W,SSB,TOA>3,SP,S=74\r\n"
    "1 0.00,0.00,0.00,0.07,0.02,0.00,0.00,0.00,0.00\r\n"
    "2 0.00,0.00,0.00,0.03,0.00,0.00,0.00,0.00,0.00\r\n"
    "3 0.00,0.00,0.00,0.04,0.00,0.00,0.00,0.00,0.00\r\n"
    "4 0.00,0.00,0.00,0.05,0.00,0.00,0.00,0.00,0.00\r\n"
    "5 0.00,0.00,0.00,0.05,0.00,0.00,0.00,0.00,0.00\r\n"
    "6 0.00,0.00,0.00,0.03,0.00,0.00,0.00,0.00,0.00\r\n"
    "7 0.00,0.00,0.00,0.00,0.16,0.00,0.00,0.00,0.00\r\n"
    "8 0.00,0.00,0.00,0.00,0.07,0.79,0.27,0.12,0.01\r\n"
    "9 0.00,0.00,0.00,0.00,0.08,0.23,0.08,0.00,0.00\r\n"
    "10 0.00,0.00,0.00,0.00,0.15,0.04,0.00,0.00,0.00\r\n"
    "11 0.00,0.00,0.00,0.00,0.14,0.01,0.00,0.00,0.00\r\n"
    "12 0.00,0.00,0.00,0.03,0.03,0.00,0.00,0.00,0.00\r\n"
    "13 0.00,0.00,0.00,0.08,0.06,0.00,0.00,0.00,0.00\r\n"
    "14 0.00,0.00,0.00,0.13,0.09,0.00,0.00,0.00,0.00\r\n"
    "15 0.00,0.00,0.00,0.23,0.13,0.01,0.00,0.00,0.00\r\n"
    "16 0.01,0.00,0.03,0.29,0.17,0.02,0.00,0.00,0.00\r\n"
    "17 0.00,0.00,0.01,0.34,0.23,0.02,0.00,0.00,0.00\r\n"
    "18 0.00,0.00,0.01,0.36,0.24,0.02,0.00,0.00,0.00\r\n"
    "19 0.00,0.00,0.02,0.40,0.15,0.00,0.00,0.00,0.00\r\n"
    "20 0.00,0.00,0.02,0.37,0.08,0.00,0.00,0.00,0.00\r\n"
    "21 0.00,0.00,0.02,0.35,0.02,0.00,0.00,0.00,0.00\r\n"
    "22 0.00,0.00,0.01,0.32,0.03,0.00,0.00,0.00,0.00\r\n"
    "23 0.00,0.00,0.00,0.26,0.06,0.00,0.00,0.00,0.00\r\n"
    "0 0.00,0.00,0.00,0.15,0.04,0.00,0.00,0.00,0.00\r\n";

int main(void)
{
    char u[360];

    /* 1. voa_url con antena y coordenadas negativas */
    uint32_t n = voa_url(u, sizeof u, 2026, 12, -34.60f, -58.38f, 36.40f, 138.38f, 8, 0,
        VOA_POT_W[3], VOA_MODO_ID[2], VOA_ANT_ID[2], 41);
    DEBE(n > 0u && n < 360u, "url con antena cabe en 360");
    DEBE(strcmp(u, "http://ohb.hamclock.app/ham/HamClock/fetchBandConditions.pl?"
        "YEAR=2026&MONTH=12&TXLAT=-34.60&TXLNG=-58.38&RXLAT=36.40&RXLNG=138.38"
        "&UTC=8&PATH=0&POW=50&MODE=13&TOA=3.0&ANTDEDXCONTROL=1&ANTDEINDEX=1048&ANTDEAZ=41") == 0,
        "url exacta con antena Yagi y FT8");

    /* 2. voa_url sin antena (Isotropica = 0) y camino largo */
    n = voa_url(u, sizeof u, 2026, 6, 40.50f, -3.00f, -39.03f, 174.47f, 23, 1,
        VOA_POT_W[4], VOA_MODO_ID[0], VOA_ANT_ID[5], 221);
    DEBE(n > 0u && n < 360u, "url isotropica cabe en 360");
    DEBE(strstr(u, "ANTDEDXCONTROL") == 0, "isotropica no manda ANTDEDXCONTROL");
    DEBE(strstr(u, "&PATH=1&POW=100&MODE=38&TOA=3.0") != 0, "camino largo 100W SSB");

    /* 3. voa_url limite de bufer */
    DEBE(voa_url(u, 40, 2026, 12, 0.f, 0.f, 0.f, 0.f, 0, 0, 100, 38, 1047, 0) == 0u, "bufer pequeno devuelve 0");

    /* 4. voa_parse respuesta real de 26 lineas */
    uint8_t rel[24][VOA_N_BAN];
    int ssn = -1;
    int ok = voa_parse(RESP_REAL, (uint32_t)strlen(RESP_REAL), rel, &ssn);
    DEBE(ok == 1, "parse respuesta real 26 lineas");
    DEBE(ssn == 74, "SSN = 74");
    DEBE(rel[0][3] == 15 && rel[0][4] == 4, "hora 0: 30m=15, 20m=4");
    DEBE(rel[8][5] == 79 && rel[8][6] == 27 && rel[8][7] == 12 && rel[8][8] == 1, "hora 8: 17m=79, 15m=27, 12m=12, 10m=1");
    DEBE(rel[19][3] == 40 && rel[23][3] == 26, "horas 19 y 23");

    /* 5. voa_mejor */
    int ba, pa, hm, bm, pm;
    voa_mejor(rel, 8, &ba, &pa, &hm, &bm, &pm);
    DEBE(ba == 5 && pa == 79, "mejor a las 08Z es 17m 79%");
    DEBE(hm == 8 && bm == 5 && pm == 79, "mejor del dia es 08Z 17m 79%");

    voa_mejor(rel, 2, &ba, &pa, &hm, &bm, &pm);
    DEBE(ba == 3 && pa == 3, "a las 02Z mejor es 30m 3%");
    DEBE(hm == 8 && bm == 5 && pm == 79, "mejor del dia sigue siendo 08Z 17m 79%");

    /* 6. Sin linea 26 (solo linea 1 + horas 1..23) sigue siendo valida */
    const char *fin23 = strstr(RESP_REAL, "\r\n0 ");
    DEBE(fin23 != 0, "encontrada linea 26");
    ok = voa_parse(RESP_REAL, (uint32_t)(fin23 - RESP_REAL), rel, &ssn);
    DEBE(ok == 1 && rel[0][3] == 15 && rel[23][3] == 26 && ssn == 74, "valida con linea 1 y horas 1..23");

    /* 7. Saturacion 0..100 */
    char sat[2048];
    char *p = sat;
    p += sprintf(p, "-0.25,1.35,1.00,0.996,0.004,0.5,0,1,0.79\n50W,FT8,TOA>3,SP,S=125\n");
    for (int h = 1; h < 24; h++)
        p += sprintf(p, "%d 0.00,0.00,0.00,0.00,0.00,0.00,0.00,0.00,0.00\n", h);
    ok = voa_parse(sat, (uint32_t)strlen(sat), rel, &ssn);
    DEBE(ok == 1 && ssn == 125, "parse saturacion");
    DEBE(rel[0][0] == 0 && rel[0][1] == 100 && rel[0][2] == 100 && rel[0][3] == 100 && rel[0][4] == 0 && rel[0][5] == 50 && rel[0][6] == 0 && rel[0][7] == 100 && rel[0][8] == 79,
        "saturacion y redondeo 0..100");

    /* 8. Respuestas truncadas, vacias y corruptas */
    DEBE(voa_parse("", 0, rel, &ssn) == 0, "vacia -> 0");
    DEBE(voa_parse(0, 10, rel, &ssn) == 0, "NULL -> 0");
    DEBE(voa_parse(RESP_REAL, 200, rel, &ssn) == 0, "truncada -> 0");
    DEBE(voa_parse("<html>502 Bad Gateway</html>\n", 29, rel, &ssn) == 0, "HTML de error -> 0");

    printf("test_voacap: %s (%d fallos)\n", fallos ? "FAIL" : "OK", fallos);
    return fallos != 0;
}
