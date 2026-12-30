/* SPDX-License-Identifier: GPL-3.0-only - LOGBOOK en el PC: referencias, linea rapida, ADIF (leer, escribir, cambiar, borrar), rumbos y sol
 * ziglang cc -O1 -Wall -Wextra -Ibase/ic_cfw_apps/sdk/include tests/test_logbook.c mods/logbook/src/linea.c -o test_logbook */
#include <stdio.h>
#include <stdlib.h>
#include "../mods/logbook/src/linea.h"
#include "../mods/comun/adif.inc"
#include "../mods/comun/geo.h"
static FILE *fh[2]; static int mal;
void *ic_alloc(uint32_t n) { return malloc(n); }
int ic_file_open(const char *p, int w) { const int i = fh[0] != 0; if (fh[i]) return -1; fh[i] = fopen(p, w == 0 ? "rb" : w == 1 ? "wbx" : "ab"); return fh[i] ? i : -1; }
int ic_file_read(int h, void *b, uint32_t n) { return (int)fread(b, 1, n, fh[h]); }
int ic_file_write(int h, const void *b, uint32_t n) { return (int)fwrite(b, 1, n, fh[h]); }
int ic_file_seek(int h, uint32_t o) { return fseek(fh[h], (long)o, SEEK_SET); }
int ic_file_close(int h) { fclose(fh[h]); fh[h] = 0; return 0; }
int ic_file_delete(const char *p) { return remove(p); }
int ic_file_rename(const char *a, const char *b) { return rename(a, b); }
#define D(c, ...) do { if (!(c)) { mal++; printf("MAL: " __VA_ARGS__); printf("\n"); } } while (0)
int main(int ac, char **av)
{
    const char *F = ac > 1 ? av[1] : "prueba.adi", *TM = "prueba.tmp";
    static const struct { const char *r; uint32_t p; } R[] = { { "ES-0123", 1 }, { "K-12345", 1 }, { "US-1356", 1 }, { "EA2/NV-001", 2 }, { "G/LD-001", 2 }, { "W7A/AP-012", 2 }, { "EAFF-0123", 3 }, { "KFF-1234", 3 }, { "ONFF-0001", 3 }, { "LLES-0045", 4 }, { "B/G-0001", 5 },
        { "EU-005", 6 }, { "AF-004", 6 }, { "DME-31201", 7 }, { "VGNA-001", 8 }, { "DCE-NA-002", 9 }, { "EA5TEST", 0 }, { "HOLA-", 0 }, { "ES-01", 0 }, { "-0123", 0 }, { "EA2/NV", 0 } };
    for (unsigned i = 0; i < sizeof R / sizeof *R; i++) D(Li_Programa(R[i].r) == R[i].p, "%s sale %s", R[i].r, PRO[Li_Programa(R[i].r)].n);
    Adi a; int h;
    memset(&a, 0, sizeof a); strcpy(a.rst_s, "59"); strcpy(a.rst_r, "59");
    D(Li_Rapida("ea5test 57 es-0123 IN80dk Juan Valencia", &a, &h) && !strcmp(a.call, "EA5TEST") && !strcmp(a.rst_s, "59") && !strcmp(a.rst_r, "57") && !strcmp(a.sig, "POTA") && !strcmp(a.ref, "ES-0123") && !strcmp(a.grid, "IN80DK") && !strcmp(a.nota, "Juan Valencia") && !h, "linea 1: %s %s %s %s %s %s", a.call, a.rst_s, a.rst_r, a.ref, a.grid, a.nota);
    D(Li_Rapida("DL1ABC/P 599 579 1032", &a, &h) && !strcmp(a.rst_s, "599") && !strcmp(a.rst_r, "579") && h && !strcmp(a.hora, "103200"), "linea 2: %s %s %s", a.rst_s, a.rst_r, a.hora);
    D(Li_Rapida("K1ABC -10 -07", &a, &h) && !strcmp(a.rst_s, "-10") && !strcmp(a.rst_r, "-07"), "linea 3: %s %s", a.rst_s, a.rst_r);
    D(!Li_Rapida("", &a, &h) && !Li_Rapida("EA", &a, &h), "linea vacia");
    D(Li_Tiene("ES-0123,ES-0456", "ES-0456") && !Li_Tiene("ES-0123,ES-0456", "ES-045") && !Li_Tiene("", "A"), "lista");
    remove(F); remove(TM);
    char b[900], t[60];
    int f = ic_file_open(F, 1); const char *cab = "LINCE 7300 <raro> \r\n<ADIF_VER:5>3.1.4 <EOH>\r\n"; ic_file_write(f, cab, strlen(cab));
    for (int i = 0; i < 700; i++) {                      /* bastante mas que el trozo que se lee cada vez */
        memset(&a, 0, sizeof a); sprintf(a.call, "EA%dA%c", i % 10, 'A' + i % 26); strcpy(a.modo, i & 1 ? "CW" : "SSB"); strcpy(a.fecha, "20261230"); sprintf(a.hora, "%02d%02d00", i / 60, i % 60); a.hz = i % 3 ? 14074000 + i : 27555000; strcpy(a.mi_sig, "POTA"); strcpy(a.mi_ref, "ES-0123"); strcpy(a.nota, "uno <dos:3> tres");
        uint32_t n = Adi_Escribe(b, sizeof b, &a); D(n == strlen(b), "largo %u", n);
        if (i == 5) { strcpy(b + n - 7, "<STX:3>015 <SRX:3>077 <EOR>\r\n"); n = strlen(b); }
        ic_file_write(f, b, n);
    }
    ic_file_close(f);
    Adi g[3]; int n = 0; D(Adi_Abre(F), "abre");
    while (Adi_Lee(&a)) { sprintf(t, "EA%dA%c", n % 10, 'A' + n % 26); D(!strcmp(a.call, t) && !strcmp(a.nota, "uno <dos:3> tres") && a.hz == (uint32_t)(n % 3 ? 14074000 + n : 27555000), "registro %d: %s %u %s", n, a.call, a.hz, a.nota); if (n == 5) g[0] = a; if (n == 300) g[1] = a; if (n == 699) g[2] = a; n++; }
    Adi_Cierra(); D(n == 700, "%d registros", n);
    D(Adi_Resto(F, g[0].ini, g[0].fin, b, sizeof b) && !strcmp(b, "<STX:3>015 <SRX:3>077 "), "resto: %s", b);
    D(Adi_Cambia(F, TM, g[2].ini, g[2].fin, 0), "borra el ultimo");
    strcpy(g[1].call, "F1CAMBIADO"); Adi_Escribe(b, sizeof b, &g[1]); D(Adi_Cambia(F, TM, g[1].ini, g[1].fin, b), "cambia");
    D(Adi_Cambia(F, TM, g[0].ini, g[0].fin, 0), "borra el sexto");
    n = 0; D(Adi_Abre(F), "abre"); while (Adi_Lee(&a)) { if (n == 299) D(!strcmp(a.call, "F1CAMBIADO"), "cambiado: %s", a.call); if (n == 5) D(!strcmp(a.call, "EA6AG"), "tras borrar: %s", a.call); n++; }
    Adi_Cierra(); D(n == 698, "quedan %d", n);
    D(!strcmp(Adi_NBanda(27555000), "11m") && Adi_Banda(27555000) != Adi_Banda(28400000), "11 m");
    Geo e, j; int km, az, s, p; char l[7];
    geo_loc("IN92at", &e); geo_a_loc(e, l); D(!strcmp(l, "IN92at"), "locator %s", l); geo_loc("PM95vq", &j); geo_ruta(e, j, &km, &az); printf("IN92at a PM95vq: %d km, %d\n", km, az); D(km > 10400 && km < 10700 && az > 28 && az < 36, "Tokio %d %d", km, az);
    Geo k = geo_lejos(e, (float)az, (float)km); D(fabsf(k.la - j.la) < 1.f && fabsf(k.lo - j.lo) < 1.f, "lejos %f %f", k.la, k.lo);
    Geo m = { 40.42f, -3.70f };                          /* Madrid, en minutos UTC: junio y diciembre, los de los almanaques; el 3-11, cuando la ecuacion del tiempo es mayor (16 min), calculado aparte a mano */
    static const int DD[3][6] = { { 6, 21, 285, 1189 }, { 12, 21, 454, 1011 }, { 11, 3, 406, 1030 } };
    for (int i = 0; i < 3; i++) { D(geo_orto(geo_dia(2026, DD[i][0], DD[i][1]), m, &s, &p), "sol"); printf("Madrid %d-%d: %d:%02d a %d:%02d\n", DD[i][1], DD[i][0], s / 60, s % 60, p / 60, p % 60); D(abs(s - DD[i][2]) <= 3 && abs(p - DD[i][3]) <= 3, "sale %d pone %d", s, p); }
    Geo no = { 75.f, 20.f }; D(!geo_orto(172, no, &s, &p) && s == 1 && !geo_orto(355, no, &s, &p) && s == 0, "polo");
    remove(F); puts(mal ? "RESULTADO: LOGBOOK FAIL" : "RESULTADO: LOGBOOK PASS"); return mal != 0;
}
