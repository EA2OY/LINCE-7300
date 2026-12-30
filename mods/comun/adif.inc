/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver adif.h */
#include <string.h>
#include "ic705.h"
#include "adif.h"
#define AD_B 4096u
static uint8_t *ad_b;
static int ad_f = -1;
static uint32_t ad_n, ad_i, ad_base;
int Adi_Abre(const char *ruta)
{
    if (!ad_b && !(ad_b = ic_alloc(AD_B))) return 0;
    ad_n = ad_i = ad_base = 0;
    ad_f = ic_file_open(ruta, 0);
    return ad_f >= 0;
}
void Adi_Cierra(void) { if (ad_f >= 0) ic_file_close(ad_f); ad_f = -1; }
static int ad_c(void)
{
    if (ad_i >= ad_n) {
        ad_base += ad_n; ad_i = ad_n = 0;
        const int k = ic_file_read(ad_f, ad_b, AD_B);
        if (k <= 0) return -1;
        ad_n = (uint32_t)k;
    }
    return ad_b[ad_i++];
}
uint32_t Adi_Tam(void) { return ad_base + ad_i; }
static const struct { const char *n; uint16_t en; uint8_t k; } C[] = {
#define CC_(t, m) { t, (uint16_t)__builtin_offsetof(Adi, m), sizeof ((Adi *)0)->m }
    CC_("CALL", call), CC_("MODE", modo), CC_("SUBMODE", sub), CC_("QSO_DATE", fecha), CC_("TIME_ON", hora), CC_("RST_SENT", rst_s), CC_("RST_RCVD", rst_r), CC_("GRIDSQUARE", grid), CC_("SIG", sig),
    CC_("SIG_INFO", ref), CC_("MY_SIG", mi_sig), CC_("MY_SIG_INFO", mi_ref), CC_("STATION_CALLSIGN", mi_call), CC_("MY_GRIDSQUARE", mi_grid), CC_("NAME", nombre), CC_("COMMENT", nota) };
#define N_C (sizeof C / sizeof *C)
int Adi_Lee(Adi *a)
{
    int c;
    memset(a, 0, sizeof *a);
    a->ini = ~0u;
    while ((c = ad_c()) >= 0) {
        if (c != '<') continue;
        const uint32_t en = Adi_Tam() - 1u;
        char n[20], v[48];
        uint32_t k = 0, largo = 0, hay = 0;
        while ((c = ad_c()) >= 0 && c != ':' && c != '>') if (k < 19u) n[k++] = (char)(c >= 'a' && c <= 'z' ? c - 32 : c);
        n[k] = 0;
        if (c == ':') while ((c = ad_c()) >= '0' && c <= '9') { largo = largo * 10u + (uint32_t)(c - '0'); hay = 1; }
        while (c >= 0 && c != '>') c = ad_c();
        if (c < 0) return 0;
        if (!hay) {
            if (!strcmp(n, "EOH")) { memset(a, 0, sizeof *a); a->ini = ~0u; }
            if (!strcmp(n, "EOR")) { if (a->ini == ~0u) continue; a->fin = Adi_Tam(); return 1; }
            continue;
        }
        if (a->ini == ~0u) a->ini = en;
        for (k = 0; largo; largo--) { c = ad_c(); if (c < 0) return 0; if (k < 47u) v[k++] = (char)c; }
        v[k] = 0;
        if (!strcmp(n, "FREQ")) {
            uint32_t mhz = 0, dec = 0, p = 100000u;
            const char *q = v;
            for (; *q >= '0' && *q <= '9'; q++) mhz = mhz * 10u + (uint32_t)(*q - '0');
            if (*q == '.' || *q == ',') for (q++; *q >= '0' && *q <= '9'; q++, p /= 10u) dec += (uint32_t)(*q - '0') * p;
            a->hz = mhz * 1000000u + dec;
        } else for (uint32_t i = 0; i < N_C; i++) if (!strcmp(n, C[i].n)) { strncpy((char *)a + C[i].en, v, C[i].k - 1u); break; }
    }
    return 0;
}
static const struct { uint32_t lo, hi; char n[5]; } BA[] = { { 1800, 2000, "160m" }, { 3500, 4000, "80m" }, { 5000, 5500, "60m" }, { 7000, 7300, "40m" }, { 10100, 10150, "30m" }, { 14000, 14350, "20m" }, { 18068, 18168, "17m" },
    { 21000, 21450, "15m" }, { 24890, 24990, "12m" }, { 25600, 27999, "11m" }, { 28000, 29700, "10m" }, { 50000, 54000, "6m" }, { 70000, 70500, "4m" }, { 144000, 148000, "2m" }, { 430000, 440000, "70cm" } };
uint32_t Adi_Banda(uint32_t hz) { hz /= 1000u; for (uint32_t i = 0; i < sizeof BA / sizeof *BA; i++) if (hz >= BA[i].lo && hz <= BA[i].hi) return i + 1u; return 100u + hz / 1000u; }
const char *Adi_NBanda(uint32_t hz) { const uint32_t i = Adi_Banda(hz); return i < 100u ? BA[i - 1u].n : ""; }
int Adi_Grupo(const char *m)
{
    return !strcmp(m, "CW") ? 0 : !strcmp(m, "SSB") || !strcmp(m, "AM") || !strcmp(m, "FM") || !strcmp(m, "USB") || !strcmp(m, "LSB") || !strcmp(m, "DIGITALVOICE") ? 1 : 2;
}
static char *ad_e, *ad_fin;
static void pon(const char *n, const char *v)
{
    const uint32_t k = (uint32_t)strlen(v), m = (uint32_t)strlen(n);
    if (!k || !ad_e) return;
    if (ad_e + k + m + 8u >= ad_fin) { ad_e = 0; return; }
    *ad_e++ = '<'; memcpy(ad_e, n, m); ad_e += m; *ad_e++ = ':';
    if (k > 99u) *ad_e++ = (char)('0' + k / 100u);
    if (k > 9u) *ad_e++ = (char)('0' + k / 10u % 10u);
    *ad_e++ = (char)('0' + k % 10u); *ad_e++ = '>'; memcpy(ad_e, v, k); ad_e += k; *ad_e++ = ' ';
}
uint32_t Adi_Escribe(char *b, uint32_t cabe, const Adi *a)
{
    char f[16];
    ad_e = b; ad_fin = b + cabe;
    pon("CALL", a->call); pon("QSO_DATE", a->fecha); pon("TIME_ON", a->hora);
    if (a->hz) {
        uint32_t k = 0, m = a->hz / 1000000u, d = m >= 100u ? 100u : m >= 10u ? 10u : 1u, r = a->hz % 1000000u;
        for (; d; d /= 10u) f[k++] = (char)('0' + m / d % 10u);
        f[k++] = '.';
        for (d = 100000u; d; d /= 10u) f[k++] = (char)('0' + r / d % 10u);
        f[k] = 0;
        const char *const n = Adi_NBanda(a->hz);
        if (strcmp(n, "11m")) pon("BAND", n);
        pon("FREQ", f);
    }
    pon("MODE", a->modo); pon("SUBMODE", a->sub); pon("RST_SENT", a->rst_s); pon("RST_RCVD", a->rst_r); pon("GRIDSQUARE", a->grid); pon("NAME", a->nombre); pon("COMMENT", a->nota);
    pon("SIG", a->sig); pon("SIG_INFO", a->ref);
    if (a->ref[0]) { if (!strcmp(a->sig, "POTA")) pon("POTA_REF", a->ref); else if (!strcmp(a->sig, "SOTA")) pon("SOTA_REF", a->ref); else if (!strcmp(a->sig, "WWFF")) pon("WWFF_REF", a->ref); }
    pon("STATION_CALLSIGN", a->mi_call); pon("MY_GRIDSQUARE", a->mi_grid); pon("MY_SIG", a->mi_sig); pon("MY_SIG_INFO", a->mi_ref);
    if (a->mi_ref[0]) { if (!strcmp(a->mi_sig, "POTA")) pon("MY_POTA_REF", a->mi_ref); else if (!strcmp(a->mi_sig, "SOTA")) pon("MY_SOTA_REF", a->mi_ref); else if (!strcmp(a->mi_sig, "WWFF")) pon("MY_WWFF_REF", a->mi_ref); }
    if (!ad_e || ad_e + 8 > ad_fin) return 0;
    memcpy(ad_e, "<EOR>\r\n", 8);
    return (uint32_t)(ad_e - b) + 7u;
}
uint32_t Adi_Resto(const char *ruta, uint32_t ini, uint32_t fin, char *b, uint32_t cabe)
{
    static const char *const OT[] = { "FREQ", "BAND", "POTA_REF", "SOTA_REF", "WWFF_REF", "MY_POTA_REF", "MY_SOTA_REF", "MY_WWFF_REF", "EOR" };
    uint32_t n = 0, i = 0;
    b[0] = 0;
    if (!Adi_Abre(ruta)) return 0;
    const uint32_t k = fin - ini > AD_B ? AD_B : fin - ini;
    const int ok = ic_file_seek(ad_f, ini) >= 0 && ic_file_read(ad_f, ad_b, k) == (int)k;
    Adi_Cierra();
    if (!ok) return 0;
    while (i < k) {
        if (ad_b[i] != '<') { i++; continue; }
        const uint32_t en = i++;
        char t[20];
        uint32_t m = 0, l = 0, es = 0;
        while (i < k && ad_b[i] != ':' && ad_b[i] != '>') { const char c = (char)ad_b[i++]; if (m < 19u) t[m++] = (char)(c >= 'a' && c <= 'z' ? c - 32 : c); }
        t[m] = 0;
        if (i < k && ad_b[i] == ':') for (i++; i < k && ad_b[i] >= '0' && ad_b[i] <= '9'; i++) l = l * 10u + ad_b[i] - '0';
        while (i < k && ad_b[i] != '>') i++;
        i += 1u + l;
        for (uint32_t q = 0; q < N_C; q++) es |= !strcmp(t, C[q].n);
        for (uint32_t q = 0; q < sizeof OT / sizeof *OT; q++) es |= !strcmp(t, OT[q]);
        if (es || i > k || n + (i - en) + 2u > cabe) continue;
        memcpy(b + n, ad_b + en, i - en); n += i - en; b[n++] = ' '; b[n] = 0;
    }
    return n;
}
int Adi_Cambia(const char *ruta, const char *tmp, uint32_t ini, uint32_t fin, const char *nuevo)
{
    if (!ad_b && !(ad_b = ic_alloc(AD_B))) return 0;
    ic_file_delete(tmp);
    const int o = ic_file_open(ruta, 0), d = o < 0 ? -1 : ic_file_open(tmp, 1);
    int ok = d >= 0, k = 1;
    uint32_t p = 0;
    while (ok && p < ini && k > 0) {                     /* lo de antes */
        const uint32_t n = ini - p > AD_B ? AD_B : ini - p;
        k = ic_file_read(o, ad_b, n);
        ok = k > 0 && ic_file_write(d, ad_b, (uint32_t)k) == k;
        p += k > 0 ? (uint32_t)k : 0u;
    }
    if (ok && nuevo) { const uint32_t n = (uint32_t)strlen(nuevo); ok = ic_file_write(d, nuevo, n) == (int)n; }
    ok = ok && ic_file_seek(o, fin) >= 0;
    for (int prim = 1; ok; prim = 0) {
        k = ic_file_read(o, ad_b, AD_B);
        if (k <= 0) { ok = k == 0; break; }
        int s = 0;
        if (prim) while (s < k && s < 2 && (ad_b[s] == '\r' || ad_b[s] == '\n')) s++;      /* el salto de linea se va con el registro */
        ok = k == s || ic_file_write(d, ad_b + s, (uint32_t)(k - s)) == k - s;
    }
    if (o >= 0) ic_file_close(o);
    if (d >= 0) ok = ic_file_close(d) == 0 && ok;
    if (!ok) { ic_file_delete(tmp); return 0; }
    return ic_file_delete(ruta) == 0 && ic_file_rename(tmp, ruta) == 0;
}
