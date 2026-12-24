/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - emisor Olivia y Contestia (formato de Pawel Jalocha, SP9VRC; ver olivia.c).
 * Cada bloque lleva b letras: funciones de Walsh con signo, revueltas con el codigo fijo y repartidas en diagonal.
 * Cada simbolo es un tono con ventana de coseno alzado de dos periodos; se suman el que acaba y el que empieza. */
#include "olivia_tx.h"
#include "olivia.h"
#include <math.h>

static const char *txt;
static uint32_t bits, syms, con, sep, first, nblk, ntxt, blk, sym, at, seed, letras;
static uint8_t tono[64];
static uint32_t inc[2], fase[2];                  /* [0] el simbolo que acaba, [1] el que empieza */

static void bloque(void)
{
    const uint64_t code = con ? 0xEDB88320ull : 0xE257E6D0291574ECull;
    const uint32_t sh = con ? 5u : 13u;
    uint8_t g[64] = { 0 };
    for (uint32_t c = 0; c < bits; c++) {
        uint32_t ch = blk * bits + c < ntxt ? (uint8_t)txt[blk * bits + c] & 127u : 0u;
        if (con) {                                /* 6 bits: solo mayusculas */
            if (ch >= 'a' && ch <= 'z')
                ch -= 32u;
            ch = ch == ' ' ? 59u : ch == '\r' || ch == '\n' ? 60u : ch == 8u ? 61u : ch >= 33u && ch < 91u ? ch - 32u : 0u;
        }
        const uint32_t w = ch & (syms - 1u), neg = ch >= syms;
        for (uint32_t s = 0; s < syms; s++) {
            uint32_t v = ~s & w;                  /* fila w de la transformada de olivia.c: signo - por cada bit de w a 1 y de s a 0 */
            v ^= v >> 4; v ^= v >> 2; v ^= v >> 1;
            v = (v & 1u) ^ neg ^ (uint32_t)(code >> ((c * sh + s) & (syms - 1u)) & 1u);
            g[s] |= (uint8_t)(v << (c + s) % bits);
        }
    }
    for (uint32_t s = 0; s < syms; s++)
        tono[s] = (uint8_t)(g[s] ^ g[s] >> 1);
}

uint32_t Otx_Init(uint32_t modo, int32_t centro, const char *t)
{
    const Olv_Mode *m = &olv_mode[modo % OLV_MODES];
    bits = m->bits;
    con = m->con;
    syms = con ? 32u : 64u;
    sep = 8000u * (1u << bits) / m->bw;           /* muestras por simbolo */
    first = (uint32_t)(centro - (int32_t)m->bw / 2) + m->bw / (2u << bits);
    txt = t;
    for (ntxt = 0; t[ntxt]; ntxt++) { }
    nblk = (ntxt + bits - 1u) / bits;
    blk = sym = at = letras = 0;
    seed = 1u;
    inc[0] = inc[1] = fase[0] = fase[1] = 0;
    if (nblk)
        bloque();
    return (nblk * syms + 1u) * sep;
}

uint32_t Otx_Letras(void) { return letras < ntxt ? letras : ntxt; }

int16_t Otx_Muestra(int *fin)
{
    const uint32_t bw_tono = 8000u / sep;         /* un baudio */
    if (!at) {                                    /* empieza un simbolo; tras el ultimo, solo acaba el anterior */
        inc[0] = inc[1];
        fase[0] = fase[1];
        inc[1] = 0;
        if (blk < nblk) {
            const uint32_t hz2 = 2u * first + 2u * bw_tono * tono[sym] + (8000u % sep ? 2u * (8000u % sep) * tono[sym] / sep : 0u);
            inc[1] = (uint32_t)(((uint64_t)hz2 << 32) / 16000u);
            seed = seed * 1103515245u + 12345u;   /* +-90 grados al azar respecto al anterior: sin rayas fijas */
            fase[1] = fase[0] + (seed >> 30 & 1u ? 0x40000000u : 0xC0000000u);
        }
    }
    const float w = 0.5f + 0.5f * cosf(3.14159265f * (float)at / (float)sep);      /* baja; el nuevo sube con 1 - w */
    float y = 0.0f;
    if (inc[0])
        y += w * sinf(1.4629180792e-9f * (float)(int32_t)fase[0]);
    if (inc[1])
        y += (1.0f - w) * sinf(1.4629180792e-9f * (float)(int32_t)fase[1]);
    fase[0] += inc[0];
    fase[1] += inc[1];
    if (++at == sep) {
        at = 0;
        if (blk >= nblk) {
            *fin = 1;
        } else if (++sym == syms) {
            sym = 0;
            blk++;
            letras += bits;
            if (blk < nblk)
                bloque();
        }
    }
    return (int16_t)(16000.0f * y);
}
