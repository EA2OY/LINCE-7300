/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver psg.h */
#pragma GCC optimize("O2")
#include "psg.h"
void Psg_Reinicia(Psg *p) { Psg z = { .r = { 0, 15, 0, 15, 0, 15, 0, 15 }, .lfsr = 0x8000, .pan = 0xFF }; *p = z; }
void Psg_Escribe(Psg *p, uint8_t v)
{
    if (v & 0x80u) { p->cual = v >> 4 & 7u; const uint32_t r = p->cual; p->r[r] = (uint16_t)((r & 1u) || r == 6u ? v & 15u : (p->r[r] & 0x3F0u) | (v & 15u)); if (r == 6u) p->lfsr = 0x8000; }
    else { const uint32_t r = p->cual; p->r[r] = (uint16_t)((r & 1u) || r == 6u ? v & 15u : (p->r[r] & 15u) | (v & 63u) << 4); if (r == 6u) p->lfsr = 0x8000; }
}
int32_t Psg_Muestra(Psg *p, int32_t n)
{
    static const int16_t V[16] = { 2600, 2065, 1640, 1303, 1035, 822, 653, 519, 412, 327, 260, 206, 164, 130, 103, 0 };
    int32_t s = 0;
    for (int i = 0; i < 4; i++) {
        const int32_t v = V[p->r[2 * i + 1] & 15u];
        int32_t per = i < 3 ? p->r[2 * i] : (p->r[6] & 3u) == 3u ? p->r[4] : 16 << (p->r[6] & 3u);
        if (i == 3) per *= 2;
        if (!per) per = 1;
        if (i < 3 && per < 4) { if (v && (p->pan >> i | p->pan >> (i + 4)) & 1u) s += v * n; continue; }      /* muy agudo: queda como continua, y asi suenan las voces */
        int32_t q = n, a = 0;
        while (q > 0) {
            if (p->cnt[i] <= 0) {
                p->cnt[i] = per; 
                if (i < 3) p->sal[i] ^= 1u;
                else { const uint32_t l = p->lfsr, b = p->r[6] & 4u ? (l ^ l >> 3) & 1u : l & 1u; p->lfsr = (uint16_t)(l >> 1 | b << 15); p->sal[3] = p->lfsr & 1u; }
            }
            const int32_t k = p->cnt[i] < q ? p->cnt[i] : q;
            a += p->sal[i] ? k : -k;
            p->cnt[i] -= k; q -= k;
        }
        if ((p->pan >> i | p->pan >> (i + 4)) & 1u) s += a * v;
    }
    return s / n;
}
