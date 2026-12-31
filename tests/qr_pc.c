/* SPDX-License-Identifier: GPL-3.0-only - prueba en el PC de los QR: escribe el dibujo; tests/test_qr.py lo lee con OpenCV */
#include <stdio.h>
#include "../mods/linceweb/src/qr.h"
int main(int c, char **v) { const int n = c > 1 ? Qr_Haz(v[1]) : 0; for (int y = 0; y < n; y++) { for (int x = 0; x < n; x++) putchar(qr_m[y][x] ? '#' : '.'); putchar('\n'); } return n ? 0 : 1; }
