/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - EMULA: la memoria y el cartucho. El que no cabe entero se queda en la tarjeta y se leen sus paginas segun hacen falta. */
#include "emu.h"
uint8_t *em_px;
int em_w = 256, em_h = 240, em_npal, em_pinta = 1, em_mudo, em_ntsc = 1, em_region, em_seis = 1, em_zapper, em_zx, em_zy, em_zt;
void *md_al;
uint32_t *em_pal, em_bot2, em_botones, em_fps100 = 6000;
volatile int em_pal_n;
char em_ext[6];
uint32_t rom_tam, rom_salta, rom_paginas;
int rom_entera, rom_smd, rom_error;
uint8_t **rom_tabla;
int (*rom_archivo)(uint32_t, uint8_t *, uint32_t);
void (*rom_avance)(uint32_t, uint32_t);

#define N_(a) ((a) >> 3 & 1u) | ((a) >> 2 & 1u) << 8 | ((a) >> 1 & 1u) << 16 | ((a) & 1u) << 24
#define V_(a) ((a) & 1u) | ((a) >> 1 & 1u) << 8 | ((a) >> 2 & 1u) << 16 | ((a) >> 3 & 1u) << 24
#define Q_(F) F(0u), F(1u), F(2u), F(3u), F(4u), F(5u), F(6u), F(7u), F(8u), F(9u), F(10u), F(11u), F(12u), F(13u), F(14u), F(15u)
const uint32_t N4[32] = { Q_(N_), Q_(V_) };

static struct { uint8_t *p; uint32_t n, u; } ar[2];
void Ar_Monta(void *a, uint32_t na, void *b, uint32_t nb) { ar[0].p = a; ar[0].n = na; ar[1].p = b; ar[1].n = nb; Ar_Vacia(); }
void Ar_Vacia(void) { ar[0].u = ar[1].u = 0; rom_tabla = 0; rom_paginas = 0; rom_entera = rom_smd = rom_error = 0; rom_salta = 0; }
static uint8_t *pide(uint32_t n)
{
    n = (n + 31u) & ~31u;
    for (uint32_t i = 2; i--;) if (ar[i].n - ar[i].u >= n) { uint8_t *const p = ar[i].p + ar[i].u; ar[i].u += n; return p; }      /* primero el pequeno */
    return 0;
}
void *Ar_Pide(uint32_t n) { void *const p = pide(n); if (p) memset(p, 0, n); return p; }
uint32_t Ar_Queda(void) { return ar[0].n - ar[0].u + ar[1].n - ar[1].u; }

static uint16_t *hueco, *dentro;                         /* pagina -> hueco + 1; hueco -> pagina + 1 */
static uint32_t *vista, nh, turno, reloj;
static uint8_t **hp;
static int trozo(uint32_t n, uint8_t *d)                 /* una pagina, con lo que falte a FF */
{
    const uint32_t a = n * PG, q = a >= rom_tam ? 0u : rom_tam - a < PG ? rom_tam - a : PG;
    if (q < PG) memset(d + q, 0xFF, PG - q);
    if (!q) return 1;
    if (!rom_smd) return rom_archivo(rom_salta + a, d, q);
    /* .SMD: por bloques de 16 KB, primero los impares y luego los pares */
    const uint32_t b = rom_salta + (n >> 1) * 2u * PG + (n & 1u) * (PG / 2u);
    static uint8_t t[512];
    for (uint32_t m = 0; m < 2u; m++) for (uint32_t i = 0; i < PG / 2u; i += sizeof t) {
        if (!rom_archivo(b + m * PG + i, t, sizeof t)) return 0;
        for (uint32_t k = 0; k < sizeof t; k++) d[2u * (i + k) + (m ? 0u : 1u)] = t[k];
    }
    return 1;
}
int Rom_Trozo(uint32_t a, uint8_t *d, uint32_t n)
{
    if (!rom_smd) return rom_archivo(rom_salta + a, d, n);
    static uint8_t t[512];
    if (a || n > 512u) return 0;
    for (uint32_t m = 0; m < 2u; m++) { if (!rom_archivo(rom_salta + m * PG, t, n / 2u)) return 0; for (uint32_t k = 0; k < n / 2u; k++) d[2u * k + (m ? 0u : 1u)] = t[k]; }
    return 1;
}
int Rom_Prepara(void)
{
    rom_paginas = (rom_tam + PG - 1u) / PG;
    if (!rom_paginas) return 0;
    rom_tabla = Ar_Pide(rom_paginas * sizeof *rom_tabla);
    hueco = Ar_Pide(rom_paginas * 2u);
    const uint32_t mh = rom_paginas < 180u ? rom_paginas : 180u;      /* en memoria no caben mas */
    dentro = Ar_Pide(mh * 2u); vista = Ar_Pide(mh * 4u); hp = Ar_Pide(mh * sizeof *hp);
    if (!rom_tabla || !hueco || !dentro || !vista || !hp) return 0;
    for (nh = 0; nh < mh; nh++) if (!(hp[nh] = pide(PG))) break;
    rom_entera = nh == rom_paginas;
    turno = reloj = 0; rom_error = 0;
    if (nh < 24u && !rom_entera) return 0;
    for (uint32_t i = 0; i < nh; i++) {                  /* de entrada, las primeras */
        if (!trozo(i, hp[i])) return 0;
        hueco[i] = dentro[i] = (uint16_t)(i + 1u); rom_tabla[i] = hp[i];
        if (rom_avance && !(i & 7u)) rom_avance(i, nh);
    }
    return 1;
}
uint8_t *Pg(uint32_t n)
{
    if (n >= rom_paginas) n %= rom_paginas;
    uint8_t *p = rom_tabla[n];
    if (p) return p;
    uint32_t h = hueco[n];
    if (h) h--;                                          /* sigue ahi: solo estaba apartada */
    else {
        uint32_t viejo = 0xFFFFFFFFu;
        h = 0;
        for (uint32_t i = 0; i < nh; i++) {              /* la que lleva mas sin usarse */
            const uint32_t q = dentro[i] - 1u, e = reloj - vista[i];
            if (rom_tabla[q] != hp[i]) { if (viejo == 0xFFFFFFFFu || e > viejo) { viejo = e; h = i; } }
        }
        if (viejo == 0xFFFFFFFFu) { h = turno++ % nh; }
        const uint32_t q = dentro[h] - 1u;
        if (rom_tabla[q] == hp[h]) rom_tabla[q] = 0;
        hueco[q] = 0;
        if (!trozo(n, hp[h])) { rom_error = 1; memset(hp[h], 0xFF, PG); }
        dentro[h] = (uint16_t)(n + 1u); hueco[n] = (uint16_t)(h + 1u);
    }
    vista[h] = reloj;
    return rom_tabla[n] = hp[h];
}
void Rom_Descansa(void)                                  /* se apartan unas pocas: la que se use vuelve sola, y las otras quedan como viejas */
{
    if (rom_entera || !rom_tabla) return;
    reloj++;
    for (uint32_t k = 0; k < nh / 16u + 1u; k++) { const uint32_t i = turno++ % nh, q = dentro[i] - 1u; if (rom_tabla[q] == hp[i]) { rom_tabla[q] = 0; vista[i] = reloj; } }
}
