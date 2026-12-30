/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: los medidores al transmitir, por CI-V, y como se pintan. Mt_Tick, desde ui.tick */
#ifndef MEDTX_H
#define MEDTX_H
#include "marco/marco.h"
static volatile int32_t mt_po, mt_alc, mt_roe, mt_tx;    /* 0..255; mt_tx: la radio transmite, la mande quien la mande */
static void Mt_Tick(uint32_t ms)
{
    static uint32_t u, k;
    static const uint8_t C[4][2] = { { 0x1C, 0 }, { 0x15, 0x11 }, { 0x15, 0x13 }, { 0x15, 0x12 } };
    uint8_t a[8];
    if (ms - u < 60u) return;
    u = ms;
    k = mt_tx ? (k + 1u) % 4u : 0;
    const int n = ic_civ(C[k], 2, a, sizeof a);
    if (!k) { if (n >= 3) { mt_tx = a[2]; if (!mt_tx) mt_po = mt_alc = mt_roe = 0; } return; }
    if (n < 4) return;
    const int32_t v = (a[2] >> 4) * 1000 + (a[2] & 15) * 100 + (a[3] >> 4) * 10 + (a[3] & 15);
    if (k == 1u) mt_po = v; else if (k == 2u) mt_alc = v; else mt_roe = v;
}
static void mt_barra(int x, int y, int w, const char *t, const char *v, int32_t n, int32_t max, uint32_t c)
{
    L_txt(x, y, t, 0, CG); L_dcha(x + w, y, v, 0, c);
    L_redonda(x, y + 15, w, 9, CP2, CP, CRA);
    if (n > max) n = max;
    if (n > 0) L_caja(x + 2, y + 17, (int)((w - 4) * n / max), 5, c);
}
static void Mt_Pinta(int x, int y, int w)                /* tres barras en w: potencia, ALC y ROE */
{
    char b[12], *p;
    const int h = (w - 24) / 3;
    const int32_t po = mt_po <= 143 ? mt_po * 50 / 143 : 50 + (mt_po - 143) * 50 / 70;
    P_s(P_n(b, (uint32_t)(po > 100 ? 100 : po)), " %");
    mt_barra(x, y, h, T("POT.", "PWR"), b, po, 100, CC);
    mt_barra(x + h + 12, y, h, "ALC", mt_alc > 120 ? T("ALTO", "HIGH") : "OK", mt_alc, 240, mt_alc > 120 ? CRO : CV);
    const int32_t r = mt_roe <= 48 ? 100 + mt_roe * 50 / 48 : mt_roe <= 80 ? 150 + (mt_roe - 48) * 50 / 32 : mt_roe <= 120 ? 200 + (mt_roe - 80) * 100 / 40 : 300 + (mt_roe - 120) * 3;
    if (mt_roe >= 240) P_s(b, "> 6"); else { p = P_n(b, (uint32_t)r / 100u); *p++ = '.'; P_n(p, (uint32_t)r / 10u % 10u); }
    mt_barra(x + 2 * (h + 12), y, h, T("ROE", "SWR"), b, mt_roe, 160, mt_roe > 120 ? CRO : mt_roe > 80 ? CAM : CV);
}
#endif
