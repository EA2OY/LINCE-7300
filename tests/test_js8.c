/* SPDX-License-Identifier: GPL-3.0-only - JS8 en el PC: tramas, onda y receptor de la app. Lo maneja test_js8.py */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "js8.h"
#include "texto.h"
#include "dic.h"
static FILE *dic;
static const char *dicf = "mods/js8/JS8.BIN";
void *ic_alloc(uint32_t n) { return calloc(1, n); }
int Dic_Lee(uint32_t pos, void *b, uint32_t n)
{
    if (pos == ~0u) { if (n) return (dic = fopen(dicf, "rb")) != 0; if (dic) fclose(dic); dic = 0; return 1; }
    fseek(dic, (long)pos, SEEK_SET);
    return fread(b, 1, n, dic) == n;
}
static uint32_t modo;
static void imprime(const Js8_Trama *t) { for (int i = 0; i < 9; i++) printf("%02x", t->b[i]); printf(" %d", t->tipo); }
static void sale(const Js8_Oida *o)
{
    Txt_Leida l; const int v = Txt_Lee(&o->t, &l);
    imprime(&o->t); printf(" %.1f %d %d %d|%s\n", o->hz, o->snr, o->dt, v, l.txt);
}
int main(int c, char **a)
{
    char s[1000];
    if (!strcmp(a[1], "sin")) { dicf = "no-existe"; a++; c--; }
    Dic_Abre();
    if (!strcmp(a[1], "cod")) {                      /* cod MODO YO LOC < lineas */
        while (fgets(s, sizeof s, stdin)) {
            static Js8_Trama t[TXT_TRAMAS]; s[strcspn(s, "\r\n")] = 0;
            const uint32_t n = Txt_Tramas(a[3], a[4], s, (uint32_t)atoi(a[2]), t, TXT_TRAMAS);
            for (uint32_t i = 0; i < n; i++) { if (i) printf(","); imprime(&t[i]); }
            printf("\n");
        }
    } else if (!strcmp(a[1], "lee")) {               /* tramas "hex tipo" por lineas */
        while (fgets(s, sizeof s, stdin)) {
            Js8_Trama t; Txt_Leida l; unsigned x;
            for (int i = 0; i < 9; i++) { sscanf(s + 2 * i, "%2x", &x); t.b[i] = (uint8_t)x; }
            t.tipo = (uint8_t)atoi(s + 19); printf("%d|%s\n", Txt_Lee(&t, &l), l.txt);
        }
    } else if (!strcmp(a[1], "tonos")) {             /* tonos MODO < tramas */
        while (fgets(s, sizeof s, stdin)) {
            Js8_Trama t; unsigned x; uint8_t o[JS8_NN];
            for (int i = 0; i < 9; i++) { sscanf(s + 2 * i, "%2x", &x); t.b[i] = (uint8_t)x; }
            t.tipo = (uint8_t)atoi(s + 19); Js8_Tonos(&t, (uint32_t)atoi(a[2]), o);
            for (int i = 0; i < JS8_NN; i++) putchar('0' + o[i]); printf("\n");
        }
    } else if (!strcmp(a[1], "tx")) {                /* tx MODO HZ archivo < una trama : 8 kHz */
        Js8_Trama t; unsigned x; int fin = 0; FILE *f = fopen(a[4], "wb"); if (!fgets(s, sizeof s, stdin)) return 1;
        for (int i = 0; i < 9; i++) { sscanf(s + 2 * i, "%2x", &x); t.b[i] = (uint8_t)x; }
        t.tipo = (uint8_t)atoi(s + 19); Js8_Emite(&t, (uint32_t)atoi(a[2]), (float)atof(a[3]));
        for (;;) { const int16_t v = Js8_Muestra(&fin); if (fin) break; fwrite(&v, 2, 1, f); }
        fclose(f);
    } else {                                         /* rx MODO archivo...: 8 kHz; cada archivo, un turno desde su principio. rxp: con 3 s de antes */
        const uint32_t previo = a[1][2] == 'p' ? 24000u : 0u;
        static int16_t an[JS8_ANILLO]; void *m = calloc(1, Js8_Bytes()); uint32_t wr = 100000;
        modo = (uint32_t)atoi(a[2]); Js8_Init(m, an);
        for (int k = 3; k < c; k++) {
            FILE *f = fopen(a[k], "rb"); int16_t v; const uint32_t de = wr + previo; uint32_t n = 0;
            if (!f) return 1;
            Js8_Turno(modo, de);
            while (n < js8_modo[modo].turno * 8000u + 24000u + previo) { if (fread(&v, 2, 1, f) != 1) v = 0; an[wr++ % JS8_ANILLO] = v; n++; if (!(n % 800u) && Js8_Avanza(wr)) break; }
            fclose(f); printf("# %s\n", a[k]);
            if (!Js8_Avanza(wr)) printf("no acaba\n");
            Js8_Busca(&wr, sale);
        }
    }
    Dic_Cierra();
    return 0;
}
