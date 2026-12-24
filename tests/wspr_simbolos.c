/* SPDX-License-Identifier: GPL-3.0-only - emisor de prueba: el codificador de FENIX (wspr.c, sin tocar). INDICATIVO LOCATOR DBM */
#include <stdio.h>
#include <stdlib.h>
#include "wspr.h"
int main(int n, char **a)
{
    uint8_t s[162];
    if (n < 4 || !Wspr_Encode(a[1], a[2], atoi(a[3]), s)) return 1;
    for (int i = 0; i < 162; i++) putchar('0' + s[i]);
    return 0;
}
