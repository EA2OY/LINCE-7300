/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - memoria de trabajados, lector ADIF, distancia y buscador de hueco de FT8, sin radio.
 *   zig cc -I mods/ft8/src tests/test_trabajados.c mods/ft8/src/trabajados.c mods/ft8/src/hueco.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "trabajados.h"
#include "hueco.h"
static int mal;
static void debe(int c, const char *t) { if (!c) { mal++; printf("MAL: %s\n", t); } }
static Adif ad;
static int lee(const char *s, size_t n) { int k = 0; memset(&ad, 0, sizeof ad); for (size_t i = 0; i < n; i++) if (Adif_Byte(&ad, s[i])) { k++; if (ad.call[0]) Tr_Apunta(ad.call, Adif_Banda(&ad), Adif_Modo(&ad)); Adif_Otro(&ad); } return k; }
static uint32_t rnd(void) { static uint32_t x = 1; x = x * 1664525u + 1013904223u; return x >> 8; }
static void nombre(char *b, int i) { sprintf(b, "%c%c%d%c%c%c", 'A' + i % 26, 'A' + i / 26 % 26, i % 10, 'A' + i / 260 % 26, 'A' + i / 6760 % 26, 'A' + i / 7 % 26); }
int main(void)
{
    void *m = malloc(TR_BYTES); char b[400], c[12];
    Tr_Apunta("EA1ABC", 5, 0); debe(!Tr_Mira("EA1ABC", 5, 0), "sin memoria no falla"); Tr_Memoria(m);
    const char *log = "de otro programa <EOH>\r\n<call:6>ea1abc <BAND:3>20M <MODE:3>FT8 <EOR>\n<CALL:5>K1ABC<FREQ:8>7.047500<MODE:4>MFSK<SUBMODE:3>FT4<eor>"
        "<CALL:6:S>DL1AAA <BAND:3:E>40m <MODE:2>CW <NOTES:12>hola <EOR> x <EOR>\n<CALL:8>F/EA2OYX<MODE:3>FT8<EOR>";
    debe(lee(log, strlen(log)) == 4, "cuatro registros");
    debe(Tr_Mira("EA1ABC", 5, 0) == 7 && Tr_Mira("EA1ABC", 5, 1) == 3 && Tr_Mira("EA1ABC", 3, 0) == 1, "por banda y modo");
    debe(Tr_Mira("EA1ABC/P", 5, 0) == 7 && Tr_Mira("EA1ABC/QRP", 5, 0) == 7 && !Tr_Mira("F/EA1ABC", 5, 0), "portables");
    debe(Tr_Mira("K1ABC", 3, 1) == 7, "banda por la frecuencia, FT4 por SUBMODE"); debe(Tr_Mira("DL1AAA", 3, 0) == 3, "CW no cuenta como FT8");
    debe(Tr_Mira("F/EA2OYX", 5, 0) == 1, "sin banda"); debe(!Tr_Mira("G4XYZ", 5, 0), "desconocida");
    Tr_Memoria(m); for (int i = 0; i < 5000; i++) { nombre(b, i); Tr_Apunta(b, i % 14, i % 3); }
    int fallos = 0; for (int i = 0; i < 5000; i++) { nombre(b, i); fallos += Tr_Mira(b, i % 14, i % 3) != 7; }
    printf("5000 estaciones: %u guardadas, %d perdidas\n", (unsigned)Tr_Cuantos(), fallos); debe(!fallos, "caben 5000");
    for (int i = 0; i < 40000; i++) { nombre(b, i); Tr_Apunta(b, 1, 0); }
    fallos = 0; for (int i = 39000; i < 40000; i++) { nombre(b, i); fallos += Tr_Mira(b, 1, 0) != 7; } debe(!fallos, "llena: las ultimas estan");
    for (int v = 0; v < 300000; v++) { size_t n = strlen(log); memcpy(b, log, n); for (int k = 0; k < 6; k++) b[rnd() % n] = "<>:9A\0 \xff"[rnd() % 8]; lee(b, n); }
    debe(1, "rotos"); lee("<CALL:99999999999>x<CALL:5>K9ZZZ<EOR>", 37); debe(Tr_Mira("K9ZZZ", 0, 0) == 1, "un largo imposible no tapa lo que sigue");
    debe(Tr_PaisPendiente("K9ZZZ") && !Tr_PaisPendiente("K9ZZZ") && !Tr_PaisPendiente("NO1NO"), "pais, una vez"); Tr_Pais(300); debe(Tr_PaisVisto(300) && !Tr_PaisVisto(301) && !Tr_PaisVisto(0xFFFF), "paises");
    static const char *const e[][2] = { { "CQ EA1ABC IN73", "EA1ABC" }, { "CQ DX EA1ABC IN73", "EA1ABC" }, { "CQ POTA EA1ABC/P", "EA1ABC/P" }, { "EA2OY K1ABC -07", "K1ABC" }, { "EA2OY K1ABC RR73", "K1ABC" },
        { "<EA2OY> PJ4/K1ABC RR73", "PJ4/K1ABC" }, { "<...> PJ4/K1ABC 73", "PJ4/K1ABC" }, { "EA2OY <...> IN73", "" }, { "TNX BOB 73 GL", "" }, { "CQ", "" }, { "", "" }, { "HOLA K1ABC", "" }, { "CQ EA1ABC", "EA1ABC" } };
    for (unsigned i = 0; i < sizeof e / sizeof e[0]; i++) { Tr_Emisor(e[i][0], c); debe(!strcmp(c, e[i][1]), e[i][0]); }
    debe(Tr_Distancia("IN91", "RR73") == -1 && Tr_Distancia("", "IN91") == -1 && Tr_Distancia("IN91", "IN91") < 5, "distancia rara");
    int d = Tr_Distancia("IN91", "FN42"); printf("IN91-FN42 %d km\n", d); debe(d > 5600 && d < 5720, "IN91-FN42"); d = Tr_Distancia("IN91", "PM95"); printf("IN91-PM95 %d km\n", d); debe(d > 10300 && d < 10600, "IN91-PM95");
    /* hueco */
    uint8_t n[HU_CELDAS]; for (unsigned i = 0; i < HU_CELDAS; i++) n[i] = i < 6 ? 0 : 100 + i % 3;
    Hu_Borra(); debe(Hu_Busca(0, 50, 1500) == 1500 && Hu_Ocupadas(0) == 0xFF, "sin oir nada, el del ajuste");
    Hu_Oye(0, n); debe(Hu_Busca(0, 50, 1500) == 1500, "banda vacia, el del ajuste"); Hu_Senal(0, 1480, 50); int h = Hu_Busca(0, 50, 1500); printf("junto a 1480: %d\n", h); debe(h >= 1555 || h <= 1405, "se aparta"); debe(Hu_Busca(1, 50, 1500) == 1500, "la otra paridad no estorba");
    for (int f = 400; f < 2400; f += 60) if (f < 880 || f > 1000) Hu_Senal(0, f, 50); h = Hu_Busca(0, 50, 1500); printf("solo un hueco: %d\n", h); debe(h >= 900 && h <= 975, "el unico hueco");
    n[20] = 140; Hu_Oye(1, n); h = Hu_Busca(1, 50, 1010); debe(h >= 1070 || h <= 930, "senal sin descifrar"); debe(Hu_Ocupadas(1) == 1, "ocupadas"); debe(Hu_Busca(1, 170, 2500) + 170 <= HU_MAX, "no se sale");
    printf("RESULTADO: trabajados %s\n", mal ? "FAIL" : "PASS"); return mal != 0;
}
