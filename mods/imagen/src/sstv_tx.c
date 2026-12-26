/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - emisor SSTV. Usa las mismas tablas de tiempos que el receptor (sstv_modes.c).
 * La frecuencia se mira cuatro veces por muestra, a su hora exacta dentro de la linea: los bordes no se acumulan. */
#include "sstv_tx.h"
#include "sstv_modes.h"
#include "sstv.h"
#include "fskid.h"
#include <math.h>

#define CAB 910.0f                                /* cabecera VIS, ms: 300 + 10 + 300 + 10 x 30 */

static const Sstv_ModeDef_t *m;
static const uint8_t *pix;
static uint32_t n_, total, linea, fila0, alto, fase;
static float t_, antes, hueco;                    /* t_: ms dentro de la parte; antes: ms de la linea anteriores a su pulso */
static uint32_t parte;                            /* 0 cabecera, 1 pulso inicial (Scottie), 2 lineas, 3 FSKID */
const char *stx_fskid = "";
const uint8_t *(*stx_capa)(uint32_t x, uint32_t y);

static float dura(const Sstv_ModeDef_t *d)
{
    return CAB + (d->first_ms > 0.0f ? d->sync_ms : 0.0f) + (float)d->periods * d->period_ms;
}

uint32_t Stx_Dura(uint32_t modo) { return (uint32_t)((dura(&Sstv_Modes[modo]) + Fsk_Dura(stx_fskid)) * 8.0f) + 1u; }

uint32_t Stx_Init(uint32_t modo, const uint8_t *rgb, uint32_t filas)
{
    m = &Sstv_Modes[modo];
    pix = rgb;
    n_ = linea = fase = parte = 0;
    t_ = 0.0f;
    hueco = m->first_ms > 0.0f ? m->sync_ms : 0.0f;
    antes = m->first_ms > 0.0f ? m->first_ms - m->sync_ms : 0.0f;
    /* 240 lineas: se quitan 8 de arriba y 8 de abajo, sin deformar; una de 240 recibida, entera */
    alto = m->lines == 240u ? 240u : STX_H;
    fila0 = m->lines == 240u && filas > 240u ? 8u : 0u;
    total = Stx_Dura(modo);
    return total;
}

static const uint8_t *punto(uint32_t y, float u)
{
    uint32_t x = (uint32_t)(u * (float)STX_W);
    y = fila0 + y * alto / m->lines;
    if (x >= STX_W)
        x = STX_W - 1u;
    if (y >= STX_H)
        y = STX_H - 1u;
    const uint8_t *const c = stx_capa ? stx_capa(x, y) : 0;
    return c ? c : pix + 3u * (y * STX_W + x);
}

static float luz(const uint8_t *p) { return 16.0f + 0.256788f * p[0] + 0.504129f * p[1] + 0.097906f * p[2]; }
static float rojo(const uint8_t *p) { return 128.0f + 0.439216f * p[0] - 0.367788f * p[1] - 0.071427f * p[2]; }
static float azul(const uint8_t *p) { return 128.0f - 0.148223f * p[0] - 0.290993f * p[1] + 0.439216f * p[2]; }

static float color(uint32_t canal, float u)
{
    static const uint8_t comp[3] = { 1, 2, 0 };   /* SK_RGB: canal 0 verde, 1 azul, 2 rojo */
    if (m->kind == SK_RGB)
        return punto(linea, u)[comp[canal]];
    if (m->kind == SK_ROBOT72) {
        const uint8_t *p = punto(linea, u);
        return canal == 0 ? luz(p) : canal == 1u ? rojo(p) : azul(p);
    }
    const uint32_t y = m->kind == SK_PD ? 2u * linea : linea & ~1u;          /* el color es de la pareja de lineas */
    if (m->kind == SK_PD) {
        if (canal == 0 || canal == 3u)
            return luz(punto(y + (canal == 3u), u));
        canal--;
    } else {
        if (canal == 0)
            return luz(punto(linea, u));
        canal = linea & 1u;
    }
    const uint8_t *a = punto(y, u), *b = punto(y + 1u, u);
    return canal ? 0.5f * (azul(a) + azul(b)) : 0.5f * (rojo(a) + rojo(b));
}

static float cabecera(float t)
{
    if (t < 610.0f)
        return t >= 300.0f && t < 310.0f ? 1200.0f : 1900.0f;
    const uint32_t k = (uint32_t)((t - 610.0f) / 30.0f);
    uint32_t v = m->vis & 127u, par = v;
    par ^= par >> 4; par ^= par >> 2; par ^= par >> 1;
    v |= (par & 1u) << 7;
    return k == 0 || k >= 9u ? 1200.0f : v >> (k - 1u) & 1u ? 1100.0f : 1300.0f;
}

static float dentro(float t)                      /* t: ms desde el pulso de la linea; puede ser negativo (Scottie) */
{
    if (t >= 0.0f && t < m->sync_ms)
        return 1200.0f;
    for (uint32_t i = 0; i < m->nscan; i++) {
        const float u = (t - m->scan[i].off_ms) / m->scan[i].len_ms;
        if (u >= 0.0f && u < 1.0f) {
            float v = color(m->scan[i].chan, u);
            v = v < 0.0f ? 0.0f : v > 255.0f ? 255.0f : v;
            return 1500.0f + v * (800.0f / 255.0f);
        }
    }
    if (m->kind == SK_ROBOT36 && t >= 100.0f)
        return t >= 104.5f ? 1900.0f : linea & 1u ? 2300.0f : 1500.0f;
    if (m->kind == SK_ROBOT72 && t >= 150.0f)
        return (t >= 154.5f && t < 156.0f) || t >= 229.5f ? 1900.0f : t >= 225.0f ? 2300.0f : 1500.0f;
    return 1500.0f;
}

static float ahora(void)
{
    if (parte == 0 && t_ >= CAB) {
        t_ -= CAB;
        parte = hueco > 0.0f ? 1u : 2u;
    }
    if (parte == 1u && t_ >= hueco) {
        t_ -= hueco;
        parte = 2u;
    }
    if (parte == 2u && t_ >= m->period_ms) {
        t_ -= m->period_ms;
        if (++linea >= m->periods)
            parte = 3u;
    }
    if (parte == 3u)
        return stx_fskid[0] ? Fsk_Nota(stx_fskid, t_) : 1500.0f;
    if (parte == 0)
        return cabecera(t_);
    if (parte == 1u)
        return 1200.0f;
    return linea < m->periods ? dentro(t_ - antes) : 1500.0f;
}

int16_t Stx_Muestra(int *fin)
{
    if (n_ >= total) {
        *fin = 1;
        return 0;
    }
    float f = 0.0f;
    for (int i = 0; i < 4; i++) {
        f += ahora();
        t_ += 0.03125f;
    }
    fase += (uint32_t)(f * 134217.728f);          /* f / 4 x 2^32 / 8000 */
    n_++;
    return (int16_t)(16000.0f * sinf(1.4629180792e-9f * (float)(int32_t)fase));
}
