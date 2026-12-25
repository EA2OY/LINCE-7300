/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: el diccionario de JS8Call en la SD (ver dic.h) */
#include <string.h>
#include "ic705.h"
#include "dic.h"

#define N   262144u
#define POR 128u
#define BLO (N / POR)
#define CAB 20u
#define BMAX 1500u
typedef struct { uint32_t pos; uint8_t w[8]; } Dir;
static struct { Dir dir[BLO + 1u]; uint8_t b[BMAX]; } *D;
static uint32_t en = BLO, hay;                       /* el bloque que hay en memoria */

int Dic_Hay(void) { return (int)hay; }

int Dic_Abre(void)
{
    uint32_t c[5];
    if (!D && !(D = ic_alloc(sizeof *D)))
        return 0;
    hay = 0;
    if (!Dic_Lee(~0u, 0, 1))
        return 0;
    if (!Dic_Lee(0, c, CAB) || memcmp(c, "JS8D", 4) || c[1] != 1u || c[2] != N || c[3] != POR || c[4] != BLO)
        return 0;
    if (!D->dir[0].pos) {                            /* el indice se lee una vez */
        if (!Dic_Lee(CAB, D->dir, BLO * sizeof(Dir)) || D->dir[0].pos != CAB + BLO * sizeof(Dir) + 3u * N) {
            D->dir[0].pos = 0;
            return 0;
        }
        D->dir[BLO].pos = 0;
    }
    return (int)(hay = 1u);
}

void Dic_Cierra(void) { Dic_Lee(~0u, 0, 0); }

static int bloque(uint32_t k)
{
    if (k == en)
        return 1;
    const uint32_t a = D->dir[k].pos;
    uint32_t n = k + 1u < BLO ? D->dir[k + 1u].pos - a : 0u;
    en = BLO;
    if (n > BMAX)
        return 0;
    if (!n) {                                        /* el ultimo: hasta el final del archivo, a trozos */
        while (n < BMAX && Dic_Lee(a + n, D->b + n, 1))
            n++;
    } else if (!Dic_Lee(a, D->b, n)) {
        return 0;
    }
    en = k;
    return 1;
}

/* las palabras del bloque, una a una: w y su numero */
typedef struct { const uint8_t *p; uint8_t w[DIC_MAX + 1u]; uint32_t n, num; } Paso;
static int sigue(Paso *x)
{
    const uint32_t c = x->p[0], m = x->p[1];
    if (c > x->n || c + m > DIC_MAX || x->p + 5u + m > D->b + BMAX)
        return 0;                                    /* archivo danado */
    memcpy(x->w + c, x->p + 2, m);
    x->n = c + m;
    x->p += 2u + m;
    x->num = (uint32_t)x->p[0] | (uint32_t)x->p[1] << 8 | (uint32_t)x->p[2] << 16;
    x->p += 3;
    return 1;
}

int Dic_Palabra(uint32_t num, char out[DIC_MAX + 1])
{
    uint8_t q[3];
    if (!hay || num >= N || !Dic_Lee(CAB + BLO * sizeof(Dir) + 3u * num, q, 3))
        return 0;
    const uint32_t k = (uint32_t)q[0] | (uint32_t)q[1] << 8 | (uint32_t)q[2] << 16;
    if (k >= N || !bloque(k / POR))
        return 0;
    Paso x = { D->b, { 0 }, 0, 0 };
    for (uint32_t i = 0; i <= k % POR; i++)
        if (!sigue(&x))
            return 0;
    if (x.num != num)
        return 0;
    memcpy(out, x.w, x.n);
    out[x.n] = 0;
    return (int)x.n;
}

static int compara(const uint8_t *a, uint32_t na, const uint8_t *b, uint32_t nb)
{
    const int r = memcmp(a, b, na < nb ? na : nb);
    return r ? r : (int)na - (int)nb;
}

int Dic_Busca(const char *s, uint32_t n, uint32_t *num)
{
    const uint8_t *const u = (const uint8_t *)s;
    if (!hay)
        return 0;
    if (n > DIC_MAX)
        n = DIC_MAX;
    /* la ultima palabra que no pasa de s[0..n). Si no es su principio, la buscada es mas corta: lo que tengan en comun */
    while (n) {
        uint32_t a = 0, b = BLO;                     /* el ultimo bloque cuya primera palabra (sus 8 letras) no pasa de s */
        while (b - a > 1u) {
            const uint32_t m = (a + b) / 2u;
            uint32_t l = 0;
            while (l < 8u && D->dir[m].w[l])
                l++;
            if (compara(D->dir[m].w, l, u, n < 8u ? n : 8u) <= 0) a = m; else b = m;
        }
        Paso x, v;
        uint32_t hallado = 0, com = 0;
        for (;; a--) {                               /* con 8 letras iguales puede ser uno anterior */
            if (!bloque(a))
                return 0;
            x = (Paso){ D->b, { 0 }, 0, 0 };
            for (uint32_t i = 0; i < POR; i++) {
                if (!sigue(&x))
                    return 0;
                if (compara(x.w, x.n, u, n) > 0)
                    break;
                v = x;
                hallado = 1;
            }
            if (hallado || !a)
                break;
        }
        if (!hallado)
            return 0;
        while (com < v.n && com < n && v.w[com] == u[com])
            com++;
        if (com == v.n) {
            *num = v.num;
            return (int)v.n;
        }
        n = com;
    }
    return 0;
}
