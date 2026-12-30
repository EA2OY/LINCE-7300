/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver linea.h. Las formas de las referencias, de cada programa */
#include <string.h>
#include "linea.h"
const Programa PRO[N_PRO] = { { "", 0 }, { "POTA", 10 }, { "SOTA", 4 }, { "WWFF", 44 }, { "LLOTA", 10 }, { "WWBOTA", 25 }, { "IOTA", 0 }, { "DME", 0 }, { "DVGE", 0 }, { "DCE", 0 }, { "OTRO", 0 } };
void Li_Mayus(char *t) { for (; *t; t++) if (*t >= 'a' && *t <= 'z') *t = (char)(*t - 32); }
static int cifra(char c) { return c >= '0' && c <= '9'; }
static int letra(char c) { return c >= 'A' && c <= 'Z'; }
static int cifras(const char *s, int lo, int hi) { int n = 0; while (cifra(s[n])) n++; return n >= lo && n <= hi && !s[n]; }
uint32_t Li_Programa(const char *r)
{
    const char *const g = strchr(r, '-'), *const b = strchr(r, '/');
    const int a = g ? (int)(g - r) : 0;
    if (!g) return 0;
    if (!strncmp(r, "DME-", 4) && cifras(g + 1, 5, 5)) return 7;
    if (!strncmp(r, "DCE-", 4)) return 9;
    if (!strncmp(r, "VG", 2) && letra(r[2]) && cifras(g + 1, 3, 3)) return 8;      /* VGNA-001, VGB-012 */
    if (!strncmp(r, "B/", 2)) return 5;                  /* B/G-0001 */
    if (b && b < g && g - b == 3 && letra(b[1]) && letra(b[2]) && cifras(g + 1, 3, 3)) return 2;      /* EA2/NV-001 */
    if (b) return 0;
    if (a >= 3 && r[a - 1] == 'F' && r[a - 2] == 'F' && cifras(g + 1, 4, 4)) return 3;      /* EAFF-0123 */
    if (a == 2 && letra(r[0]) && letra(r[1]) && cifras(g + 1, 3, 3)) {      /* EU-005 */
        static const char C[7][3] = { "EU", "NA", "SA", "AF", "AS", "OC", "AN" };
        for (int i = 0; i < 7; i++) if (r[0] == C[i][0] && r[1] == C[i][1]) return 6;
    }
    if (!strncmp(r, "LL", 2) && a >= 3 && a <= 4 && cifras(g + 1, 4, 5)) return 4;      /* LLES-0045 */
    if (a >= 1 && a <= 2 && cifras(g + 1, 4, 5)) return 1;      /* ES-0123, K-12345 */
    return 0;
}
int Li_Tiene(const char *l, const char *ref)
{
    const uint32_t n = (uint32_t)strlen(ref);
    for (; n && *l;) { const char *f = strchr(l, ','); const uint32_t k = f ? (uint32_t)(f - l) : (uint32_t)strlen(l); if (k == n && !strncmp(l, ref, n)) return 1; if (!f) break; l = f + 1; while (*l == ' ') l++; }
    return 0;
}
int Li_Rapida(const char *t, Adi *a, int *hora)
{
    char w[24], o[24];
    uint32_t van = 0, rst = 0;
    *hora = 0;
    a->nota[0] = 0;
    while (*t) {
        uint32_t n = 0;
        while (*t == ' ') t++;
        while (*t && *t != ' ') { if (n < 23u) o[n++] = *t; t++; }
        o[n] = 0;
        if (!n) break;
        strcpy(w, o);
        Li_Mayus(w);
        const int neg = w[0] == '-' || w[0] == '+';
        if (!van++) { if (n > 15u) return 0; strcpy(a->call, w); continue; }
        if (cifras(w + neg, 2, 3)) {                     /* uno: el que me da. Dos: el que doy y el que me da */
            if (++rst == 2u) strcpy(a->rst_s, a->rst_r);
            if (rst <= 2u) strcpy(a->rst_r, w);
            continue;
        }
        if (n == 4u && cifras(w, 4, 4) && w[0] <= '2' && w[2] <= '5' && (w[0] < '2' || w[1] <= '3')) { strcpy(a->hora, w); strcat(a->hora, "00"); *hora = 1; continue; }
        const uint32_t p = Li_Programa(w);
        if (p && n < sizeof a->ref) { strcpy(a->ref, w); strcpy(a->sig, PRO[p].n); continue; }
        if ((n == 4u || n == 6u) && w[0] <= 'R' && letra(w[0]) && letra(w[1]) && w[1] <= 'R' && cifra(w[2]) && cifra(w[3]) && (n == 4u || (letra(w[4]) && letra(w[5]) && w[4] <= 'X' && w[5] <= 'X'))) { strcpy(a->grid, w); continue; }
        const uint32_t k = (uint32_t)strlen(a->nota);
        if (k + n + 2u < sizeof a->nota) { if (k) strcat(a->nota, " "); strcat(a->nota, o); }
    }
    return van != 0 && strlen(a->call) >= 3u;
}
