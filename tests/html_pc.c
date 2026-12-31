/* SPDX-License-Identifier: GPL-3.0-only - prueba en el PC del lector de HTML: html_pc lee < pagina | junta BASE REL | loco < pagina (miles de roturas) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../mods/navegador/src/html.h"
static Pagina p; static uint8_t t[300000];
static uint32_t suma(void) { uint32_t s = 0; for (uint32_t i = 0; i < p.n;) { const uint8_t c = p.d[i++]; if (c < 32) { if (!c || c >= M_N || i + M_LARGO[c] > p.n) { printf("MARCA MAL %u en %u\n", c, i); exit(2); } if ((c == M_ENLACE || c == M_FOTO) && (uint32_t)(p.d[i] | p.d[i + 1] << 8) >= p.n_enl) { puts("ENLACE MAL"); exit(2); } if (c == M_CAMPO && p.d[i] >= p.n_cam) { puts("CAMPO MAL"); exit(2); } i += M_LARGO[c]; } s++; } return s; }
int main(int c, char **v)
{
    if (c > 3 && !strcmp(v[1], "junta")) { char o[361]; puts(Ht_Junta(v[2], v[3], o, sizeof o) ? o : "NO"); return 0; }
    uint8_t *h = malloc(1 << 20); uint32_t n = (uint32_t)fread(h, 1, 1 << 20, stdin);
    if (c > 2) n = n < (uint32_t)atoi(v[2]) ? n : (uint32_t)atoi(v[2]);
    p.d = t; p.cabe = sizeof t;
    if (!strcmp(v[1], "loco")) {
        srand(7);
        for (int k = 0; k < 3000; k++) {
            const uint32_t m = 1 + (uint32_t)(rand() * 32768u + rand()) % (n < 9000 ? n : 9000), de = n > m ? (uint32_t)(rand() * 32768u + rand()) % (n - m) : 0;
            uint8_t *q = malloc(m); memcpy(q, h + de, m);
            for (int j = rand() % 30; j; j--) q[(uint32_t)rand() % m] = (uint8_t)"<>&\"'=/ #;!-\n\xC3\xE2xa"[rand() % 18];
            p.cabe = rand() % 4 ? sizeof t : 200; Ht_Lee(&p, q, m, "x"); suma(); free(q);
        }
        puts("RESULTADO: PASS"); return 0;
    }
    Ht_Lee(&p, h, n, c > 3 ? v[3] : ""); suma();
    printf("== %s | %u de %u, %u enlaces, %u campos, contenido %d ancla %d\n", p.titulo, p.n, n, p.n_enl, p.n_cam, (int)p.contenido, (int)p.ancla);
    for (uint32_t i = 0; i < p.n;) { const uint8_t q = p.d[i++]; if (q >= 32) { putchar(q); continue; } switch (q) { case M_LINEA: puts(""); break; case M_PARRAFO: puts("\n"); break; case M_ENLACE: printf("["); break; case M_FIN_E: printf("]"); break; case M_FOTO: printf("[foto:"); break; case M_PUNTO: printf("* "); break; case M_CELDA: printf(" | "); break; case M_CAMPO: printf("{%s=%s}", p.cam[p.d[i]].nombre, p.cam[p.d[i]].valor); break; case M_RAYA: puts("-----"); break; case M_ESTILO: if (p.d[i] & 1) printf("**"); if (p.d[i] >> 3 & 7) printf("#%d ", p.d[i] >> 3 & 7); } i += M_LARGO[q]; }
    return 0;
}
