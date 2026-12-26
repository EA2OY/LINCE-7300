/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - busca un hueco libre: cuanto sobresale cada trozo de 50 Hz de lo normal en la banda, por separado en los turnos pares y en los
 * impares (los que emiten a la vez que nosotros son los de nuestra paridad). */
#include "hueco.h"
#include <string.h>

static uint8_t sobra[2][HU_CELDAS];                      /* medios dB por encima de la mediana */
static uint8_t oido[2];
int32_t hu_desde = HU_MIN;

void Hu_Borra(void) { memset(sobra, 0, sizeof sobra); oido[0] = oido[1] = 0; }

void Hu_Oye(uint32_t p, const uint8_t n[HU_CELDAS])
{
    uint8_t o[HU_CELDAS];
    uint32_t k = 0;
    p &= 1u;
    for (uint32_t i = HU_MIN / 50; i < HU_MAX / 50 + 4u && i < HU_CELDAS; i++)
        if (n[i]) {                                      /* ordenadas, para la mediana */
            uint32_t j = k++;
            for (; j && o[j - 1u] > n[i]; j--)
                o[j] = o[j - 1u];
            o[j] = n[i];
        }
    const uint32_t med = k ? o[k / 2u] : 0u;
    for (uint32_t i = 0; i < HU_CELDAS; i++)
        sobra[p][i] = (uint8_t)(n[i] > med + 3u ? n[i] - med - 3u : 0u);         /* 1,5 dB: lo que baila el ruido */
    oido[p] = 1;
}

void Hu_Senal(uint32_t p, int32_t hz, int32_t ancho)
{
    p &= 1u;
    for (int32_t c = hz / 50; c <= (hz + ancho) / 50; c++)
        if (c >= 0 && c < (int32_t)HU_CELDAS && sobra[p][c] < 100u)
            sobra[p][c] = 100u;
}

uint32_t Hu_Ocupadas(uint32_t p)
{
    uint32_t n = 0;
    p &= 1u;
    if (!oido[p])
        return 0xFFu;
    for (uint32_t i = HU_MIN / 50; i < HU_MAX / 50 + 4u && i < HU_CELDAS; i++)
        n += sobra[p][i] >= 6u;
    return n;
}

int32_t Hu_Busca(uint32_t p, int32_t ancho, int32_t cerca)
{
    int32_t mejor = cerca, dist = 1 << 20;
    uint32_t coste = ~0u;
    p &= 1u;
    if (cerca < hu_desde) cerca = hu_desde;
    if (cerca > HU_MAX - ancho) cerca = HU_MAX - ancho;
    if (!oido[p])
        return cerca;
    for (int32_t f = hu_desde; f + ancho <= HU_MAX; f += 25) {
        uint32_t c = 0;
        for (int32_t k = (f - 25) / 50; k <= (f + ancho + 25) / 50; k++)         /* con 25 Hz de aire a cada lado */
            if (k >= 0 && k < (int32_t)HU_CELDAS && sobra[p][k] > c)
                c = sobra[p][k];
        const int32_t d = f > cerca ? f - cerca : cerca - f;
        if (c < coste || (c == coste && d < dist)) {
            coste = c; dist = d; mejor = f;
        }
    }
    return mejor;
}
