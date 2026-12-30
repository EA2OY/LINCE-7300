/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: los mensajes de LQ en el PC. Por la entrada, lineas: "C texto" (da los 77 bits en hexadecimal),
 * "L hexadecimal" (da el texto), "A indicativo" (lo recuerda) */
#include <stdio.h>
#include <string.h>
#include "../mods/lq/src/lq_msg.h"
int main(void)
{
    char l[200], t[LQ_TXT];
    uint8_t p[10];
    while (fgets(l, sizeof l, stdin)) {
        l[strcspn(l, "\r\n")] = 0;
        if (*l == 'A') { Lq_Apunta(l + 2); puts("-"); }
        if (*l == 'C') { if (!Lq_Cifra(l + 2, p)) puts("NO"); else { for (int i = 0; i < 10; i++) printf("%02X", p[i]); puts(""); } }
        if (*l == 'L') { for (int i = 0; i < 10; i++) { unsigned v; sscanf(l + 2 + 2 * i, "%2x", &v); p[i] = (uint8_t)v; } puts(Lq_Lee(p, t) ? t : "NO"); }
    }
    return 0;
}
