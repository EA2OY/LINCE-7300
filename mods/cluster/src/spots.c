/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver spots.h */
#include <string.h>
#include "spots.h"
const char SP_BANDA[13][5] = { "160", "80", "60", "40", "30", "20", "17", "15", "12", "11", "10", "6", "+" };
static const struct { uint32_t a, b, cw; } BA[12] = {    /* kHz; cw: hasta donde es telegrafia */
    { 1800, 2000, 1838 }, { 3500, 4000, 3570 }, { 5250, 5450, 5354 }, { 7000, 7300, 7040 }, { 10100, 10150, 10130 }, { 14000, 14350, 14070 },
    { 18068, 18168, 18095 }, { 21000, 21450, 21070 }, { 24890, 24990, 24915 }, { 26500, 27999, 0 }, { 28000, 29700, 28070 }, { 50000, 54000, 50100 } };
static const uint32_t FT8[] = { 1840, 3573, 5357, 7074, 10136, 14074, 18100, 21074, 24915, 28074, 50313, 50323 }, FT4[] = { 3575000, 7047500, 10140000, 14080000, 18104000, 21140000, 24919000, 28180000, 50318000 };
int Sp_Banda(uint32_t hz) { for (int i = 0; i < 12; i++) if (hz / 1000u >= BA[i].a && hz / 1000u <= BA[i].b) return i; return 12; }
static uint32_t ft_dial(uint32_t hz, int cuatro)         /* el dial de FT8 o FT4 en el que cae, o 0 */
{
    if (!cuatro) { for (uint32_t i = 0; i < sizeof FT8 / sizeof *FT8; i++) if (hz >= FT8[i] * 1000u && hz < FT8[i] * 1000u + 3000u) return FT8[i] * 1000u; }
    else for (uint32_t i = 0; i < sizeof FT4 / sizeof *FT4; i++) if (hz >= FT4[i] && hz < FT4[i] + 3000u) return FT4[i];
    return 0;
}
static char may(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
static int letra(char c) { c = may(c); return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); }
static int palabra(const char *t, const char *p)         /* p, suelta, en t */
{
    const uint32_t n = (uint32_t)strlen(p);
    for (uint32_t i = 0; t[i]; i++) {
        if (i && letra(t[i - 1u])) continue;
        uint32_t k = 0;
        while (k < n && may(t[i + k]) == p[k]) k++;
        if (k == n && !letra(t[i + n])) return 1;
    }
    return 0;
}
static const struct { const char p[8], m[6]; uint8_t g; } MD[] = { { "FT8", "FT8", 2 }, { "FT4", "FT4", 2 }, { "FT2", "FT2", 2 }, { "JS8", "JS8", 2 }, { "CW", "CW", 0 }, { "WPM", "CW", 0 }, { "RTTY", "RTTY", 2 }, { "PSK31", "PSK", 2 }, { "PSK63", "PSK", 2 }, { "PSK", "PSK", 2 }, { "BPSK", "PSK", 2 },
    { "OLIVIA", "OLIVI", 2 }, { "SSTV", "SSTV", 2 }, { "DIGI", "DIGI", 2 }, { "DATA", "DIGI", 2 }, { "MSK144", "MSK", 2 }, { "Q65", "Q65", 2 }, { "SSB", "SSB", 1 }, { "USB", "SSB", 1 }, { "LSB", "SSB", 1 }, { "PHONE", "SSB", 1 }, { "FM", "FM", 1 }, { "AM", "AM", 1 } };
void Sp_Modo(Spot *s)
{
    for (int v = 0; v < 2; v++) for (uint32_t i = 0; i < sizeof MD / sizeof *MD; i++) if (palabra(v ? s->nota : s->modo, MD[i].p)) { strcpy(s->modo, MD[i].m); s->gr = MD[i].g; return; }
    if (ft_dial(s->hz, 0)) { strcpy(s->modo, "FT8"); s->gr = 2; return; }
    if (ft_dial(s->hz, 1)) { strcpy(s->modo, "FT4"); s->gr = 2; return; }
    const int b = Sp_Banda(s->hz);
    if (b < 12 && s->hz / 1000u < BA[b].cw) { strcpy(s->modo, "CW"); s->gr = 0; } else { strcpy(s->modo, "SSB"); s->gr = 1; }
}
uint32_t Sp_Dial(const Spot *s, int *modo, int *data)
{
    const int baja = s->hz < 10000000u && Sp_Banda(s->hz) != 2;      /* en 60 m, USB */
    *data = 0;
    if (!strcmp(s->modo, "CW")) { *modo = 3; return s->hz; }
    if (!strcmp(s->modo, "RTTY")) { *modo = 4; return s->hz; }
    if (!strcmp(s->modo, "FM")) { *modo = 5; return s->hz; }
    if (!strcmp(s->modo, "AM")) { *modo = 2; return s->hz; }
    if (!strcmp(s->modo, "SSTV") || s->gr == MO_FONIA) { *modo = baja ? 0 : 1; return s->hz; }
    *modo = 1; *data = 1;
    const uint32_t d = !strcmp(s->modo, "FT4") ? ft_dial(s->hz, 1) : !strcmp(s->modo, "FT8") ? ft_dial(s->hz, 0) : 0;
    return d ? d : s->hz;
}
static void copia(char *o, const char *a, uint32_t n, uint32_t cabe)      /* limpio: sin acentos raros ni huecos de sobra */
{
    uint32_t k = 0;
    for (uint32_t i = 0; i < n && k + 1u < cabe; i++) { const uint8_t c = (uint8_t)a[i]; if (c < 32u || c > 126u) continue; if (c == ' ' && (!k || o[k - 1u] == ' ')) continue; o[k++] = (char)c; }
    while (k && o[k - 1u] == ' ') k--;
    o[k] = 0;
}
static uint32_t khz(const char *p, const char *fin)      /* 14025.05 kHz, en Hz */
{
    uint32_t v = 0, d = 0, m = 100;
    while (p < fin && *p == ' ') p++;
    while (p < fin && *p >= '0' && *p <= '9') { if (v > 400000u) return 0; v = v * 10u + (uint32_t)(*p++ - '0'); }
    if (p < fin && *p == '.') { p++; while (p < fin && *p >= '0' && *p <= '9') { d += m * (uint32_t)(*p++ - '0'); m /= 10u; } }
    return v * 1000u + d;
}
static int vale(Spot *s)
{
    int cifra = 0; uint32_t n = 0;
    for (; s->call[n]; n++) { s->call[n] = may(s->call[n]); if (s->call[n] >= '0' && s->call[n] <= '9') cifra = 1; else if (!letra(s->call[n]) && s->call[n] != '/' && s->call[n] != '-') return 0; }
    if (n < 3u || !cifra || s->hz < 100000u) return 0;
    for (n = 0; s->de[n]; n++) if (s->de[n] == '-') s->de[n] = 0;
    Sp_Modo(s);
    return 1;
}
int Sp_Linea(const char *l, Spot *s)                     /* DX de EA1ABC:     14025.0  K1JT         CQ TEST            0512Z */
{
    memset(s, 0, sizeof *s); s->min = -1;
    while (*l && (uint8_t)*l < 33u) l++;
    if (strncmp(l, "DX de ", 6)) return 0;
    const char *p = l + 6, *q = p;
    while (*q && *q != ':' && *q != ' ') q++;
    copia(s->de, p, (uint32_t)(q - p), sizeof s->de);
    while (*q == ':' || *q == ' ') q++;
    p = q; while (*q && *q != ' ') q++;
    s->hz = khz(p, q);
    while (*q == ' ') q++;
    p = q; while (*q && *q != ' ') q++;
    copia(s->call, p, (uint32_t)(q - p), sizeof s->call);
    const char *fin = q + strlen(q);
    for (const char *r = q; r[0]; r++) if (r[0] == ' ' && r[1] >= '0' && r[1] <= '2' && r[2] >= '0' && r[2] <= '9' && r[3] >= '0' && r[3] <= '5' && r[4] >= '0' && r[4] <= '9' && r[5] == 'Z')
        { s->min = (int16_t)(((r[1] - '0') * 10 + r[2] - '0') * 60 + (r[3] - '0') * 10 + r[4] - '0'); fin = r; }
    copia(s->nota, q, (uint32_t)(fin - q), sizeof s->nota);
    return vale(s);
}
/* ---- JSON: lo justo. Un campo de un objeto, sin entrar en los de dentro ---- */
static int campo(const char *o, const char *fin, const char *k, char *b, uint32_t cabe)
{
    const uint32_t n = (uint32_t)strlen(k);
    int h = 0;
    b[0] = 0;
    for (const char *p = o; p < fin; p++) {
        if (*p == '{' || *p == '[') h++;
        else if (*p == '}' || *p == ']') h--;
        else if (*p == '"') {
            const char *a = ++p;
            while (p < fin && *p != '"') p += *p == '\\' ? 2 : 1;
            if (p >= fin) return 0;
            if (h != 1 || (uint32_t)(p - a) != n || memcmp(a, k, n)) continue;
            const char *v = p + 1;
            while (v < fin && (*v == ' ' || *v == '\n' || *v == '\r')) v++;
            if (*v != ':') continue;
            v++;
            while (v < fin && (*v == ' ' || *v == '\n' || *v == '\r')) v++;
            const char *w = v;
            if (*v == '"') { w = ++v; while (w < fin && *w != '"') w += *w == '\\' ? 2 : 1; if (w > fin) w = fin; }
            else { while (w < fin && *w != ',' && *w != '}' && *w != '\n') w++; if (!strncmp(v, "null", 4)) return 0; }
            copia(b, v, (uint32_t)(w - v), cabe);
            return b[0] != 0;
        }
    }
    return 0;
}
static int hhmm(const char *t)                           /* 2026-12-31T05:16:18, o con un espacio */
{
    for (; *t; t++) if (t[0] == ':' && t[-1] >= '0') return ((t[-2] - '0') * 10 + t[-1] - '0') * 60 + (t[1] - '0') * 10 + t[2] - '0';
    return -1;
}
void Sp_Json(const char *t, uint32_t n, int cual, void (*da)(Spot *))
{
    static const char *const K[4][7] = {                 /* call, frecuencia, modo, referencia, nota, quien, hora */
        { "activator", "frequency", "mode", "reference", "name", "spotter", "spotTime" }, { "activator", "frequency_khz", "mode", "reference", "reference_name", "spotter", "spot_time_formatted" },
        { "dx_call", "frequency", "", "", "info", "de_call", "time" }, { "dx_call", "freq", "mode", "sig_refs", "comment", "de_call", "time_iso" } };
    const char *const fin = t + n, *a = 0;
    int h = 0;
    for (const char *p = t; p < fin; p++) {
        if (*p == '"') { p++; while (p < fin && *p != '"') p += *p == '\\' ? 2 : 1; continue; }
        if (*p == '{') { if (!h++) a = p; }
        else if (*p == '}' && h && !--h) {
            Spot s; char b[24];
            memset(&s, 0, sizeof s);
            campo(a, p + 1, K[cual][0], s.call, sizeof s.call); campo(a, p + 1, K[cual][1], b, sizeof b); s.hz = khz(b, b + strlen(b));
            if (cual == J_HOLE) { uint32_t v = 0; for (const char *q = b; *q >= '0' && *q <= '9'; q++) v = v * 10u + (uint32_t)(*q - '0'); s.hz = v; }      /* en Hz */
            if (K[cual][2][0]) campo(a, p + 1, K[cual][2], s.modo, sizeof s.modo);
            if (cual == J_HOLE) {                        /* "sig_refs": [{"id": "EA1/CR-001", ... */
                const char *q = a;
                for (; q < p - 12; q++) if (!memcmp(q, "\"sig_refs\"", 10)) break;
                if (q < p - 12) for (; q < p - 5 && *q != ']'; q++) if (!memcmp(q, "\"id\"", 4)) { q += 4; while (q < p && *q != '"') q++; const char *w = ++q; while (w < p && *w != '"') w++; copia(s.ref, q, (uint32_t)(w - q), sizeof s.ref); break; }
            } else if (K[cual][3][0]) campo(a, p + 1, K[cual][3], s.ref, sizeof s.ref);
            campo(a, p + 1, K[cual][4], s.nota, sizeof s.nota); campo(a, p + 1, K[cual][5], s.de, sizeof s.de);
            campo(a, p + 1, K[cual][6], b, sizeof b); s.min = (int16_t)hhmm(b);
            if (vale(&s)) da(&s);
        }
    }
}
