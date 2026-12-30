/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: PANELES en el PC, con una radio de mentira: escribe las pantallas en PPM. ver_paneles ESTILO HOJA TX IDIOMA salida.ppm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../mods/comun/panel/panel.h"
volatile uint32_t idioma;
static int cuenta;
static uint32_t pal[4096], np = 1;
uint8_t L_color(uint32_t c) { for (uint32_t i = 0; i < np; i++) if (pal[i] == c) return (uint8_t)i; if (np < (hoja == 99 || cuenta ? 4000u : 253u)) { pal[np] = c; return (uint8_t)np++; }
    uint32_t b = 0, bd = ~0u; for (uint32_t i = 1; i < np; i++) { uint32_t d = 0; for (int s = 0; s < 24; s += 8) { int a = (int)(c >> s & 255) - (int)(pal[i] >> s & 255); d += (uint32_t)(a * a); } if (d < bd) bd = d, b = i; } return (uint8_t)b; }
uint32_t ahora_ms(void) { return R_ms; }
void Z_pon(int x, int y, int w, int h, int a, int g) { (void)a; (void)g; if (x < 0 || y < -6 || x + w > 481 || y + h > 273) printf("zona fuera %d %d %d %d\n", x, y, w, h); }
int ic_civ(const uint8_t *c, uint32_t n, uint8_t *a, uint32_t m) { (void)c; (void)n; (void)a; (void)m; return -3; }
int ic_scope(struct ic_scope *s) { (void)s; return 0; }
int ic_tx_state(void) { return 0; }
uint32_t ic_frequency_hz(void) { return 14074000; }
void ic_clock(struct ic_clock *c) { c->year = 2026; c->month = 12; c->day = 26; c->hour = 14; c->min = 32; }
void *ic_alloc(uint32_t n) { return calloc(1, n); }
void ic_log_u32(const char *l, uint32_t v) { (void)l; (void)v; }
static struct { int x, y, w, h; char s[40]; } tx_[200];
static int nt; static const char *donde = "";
static int mudo;
void Rev_no(const char *q, const char *s) { if (mudo) return; printf("REVISAR %s: %s: %s\n", donde, q, s); }
void Rev_txt(int x, int y, int w, int h, const char *s)
{
    if (!*s) return;
    { int b = 0; for (const char *q = s; *q; q++) if (strchr("gjpqy,", *q)) b = 1; const int hh = b ? h : h - (h > 20 ? h / 5 : 3);      /* lo que de verdad pinta: sin letras que bajen, menos */
      if (x < 0 || y < ly0 || x + w > LW || y + hh > ly1) Rev_no(x < 0 || x + w > LW ? "fuera de la pantalla" : "recortado por su zona", s); }
    for (int i = 0; i < nt; i++) if (x < tx_[i].x + tx_[i].w - 1 && tx_[i].x < x + w - 1 && y + 1 < tx_[i].y + tx_[i].h - 2 && tx_[i].y + 1 < y + h - 2) { if (!mudo) printf("%s <> ", tx_[i].s); Rev_no("se pisa", s); }
    if (nt < 200) { tx_[nt].x = x; tx_[nt].y = y; tx_[nt].w = w; tx_[nt].h = h; snprintf(tx_[nt++].s, 40, "%s", s); }
}
void Rev_caja(int x, int y, int w, int h)                /* lo que tapa una caja deja de contar */
{
    if (w < 6 || h < 1) return;
    for (int i = 0; i < nt; i++) if (w > 16 && h > 9) {   /* a medias: tapado */
        const int m = tx_[i].y + tx_[i].h / 2, a = tx_[i].x, b = a + tx_[i].w;
        if (m >= y && m < y + h && a < x + w - 3 && b > x + 3 && (a + 2 < x || b - 2 > x + w)) Rev_no("tapado a medias", tx_[i].s);
    }
    for (int i = 0; i < nt; i++) {
        const int m = tx_[i].y + tx_[i].h / 2;
        if (tx_[i].x + 2 >= x && tx_[i].x + tx_[i].w - 2 <= x + w && m >= y && m < y + h) tx_[i--] = tx_[--nt];
    }
}
int main(int c, char **v)
{
    (void)c;
    static char sal[1 << 16]; setvbuf(stdout, sal, _IOFBF, sizeof sal);      /* varios a la vez no mezclan sus lineas */
    X_vista = (uint32_t)atoi(v[1]) / 10u;
    hoja = (uint32_t)atoi(v[2]); cuenta = hoja == 99;    /* 0 a 18 hojas; 20 y mas, ventanas; 40 y mas, paginas de FUNC; 99, contar colores */
    if (hoja >= 40 && hoja < 50) { V_pag = hoja - 40; hoja = H_MENU; } else if (hoja >= 20 && hoja < 40) { ventana = hoja - 20; if (ventana >= V_NIV + 1) { V_pest = ventana - V_NIV; ventana = V_DSP; } hoja = H_NO; } const int tx = atoi(v[3]); idioma = (uint32_t)atoi(v[4]);
    lz = calloc(LW, LH); donde = v[5];
    R_abre(); R_paso(); R_hz = 14074000;
    static const int32_t V[P_N] = { [P_S] = 150, [P_PO] = 180, [P_ALC] = 70, [P_SWR] = 30, [P_VD] = 145, [P_MODO] = 1, [P_DATA] = 1, [P_FIL] = 2, [P_HZB] = 7074000, [P_ATT] = 0, [P_PRE] = 1, [P_AGC] = 2, [P_NB] = 1,
        [P_ANF] = 1, [P_RIT] = 1, [P_RITHZ] = -120, [P_AF] = 90, [P_RF] = 255, [P_SQL] = 0, [P_PWR] = 128, [P_MIC] = 128, [P_NBN] = 100, [P_NRN] = 70, [P_KEY] = 85, [P_ANCHO] = 28, [P_SPAN] = 25000, [P_SCOPE] = 1, [P_REF] = -550, [P_BK] = 1, [P_PBT1] = 160, [P_PBT2] = 110, [P_MN] = 0, [P_NPOS] = 90, [P_AGCT] = 8, [P_COMPN] = 128, [P_MONN] = 90, [P_VOXN] = 128, [P_AVOX] = 128, [P_PITCH] = 128, [P_BKD] = 128, [P_TONF] = 885, [P_TSQF] = 2541, [P_TONO] = 1,
        [P_PASO] = 6, [P_SCEN] = 2, [P_SBORDE] = 1, [P_BRILLO] = 200, [P_EQB] = 3, [P_EQT] = 8, [P_EQTB] = 5, [P_EQTT] = 6, [P_EQH] = 3, [P_EQL] = 20, [P_COM] = 90, [P_ID] = 120, [P_MODOB] = 0x20001, [P_VOX] = 1, [P_COMP] = 1, [P_MON] = 1, [P_TUNER] = 1, [P_TBC] = 30 };
    memcpy(P, V, sizeof V); const Estilo *e = Est_de(); P[P_TX] = tx; P[P_SPLIT] = tx; if (tx) { P[P_HZB] = 28888888; P[P_RITHZ] = -9999; P[P_OVF] = 1; P[P_MODO] = 8; P[P_FIL] = 3; P[P_LOCK] = 1; P[P_MODOB] = 0x30108; P[P_ATT] = 32; P[P_NR] = 1; e = Est_de(); }
    R_onda.low = 14049000; R_onda.high = 14099000; R_hay_onda = !(c > 6);
    for (int k = 0; k < 40; k++) { if (k < 39) mudo = 1; else mudo = 0;
        R_ms += 60; R_onda.seq++;
        for (int i = 0; i < 475; i++) {
            int n = 14 + rand() % 12;
            for (int j = 0; j < 14; j++) { const int x = 20 + j * 33 + (j * j * 7) % 19, d = abs(i - x), h = 30 + (j * 53) % 110; if ((j * 5 + k / 7) % 4 && d < 6) n += h * (6 - d) / 6; }
            if (i > 236 && i < 266) n += 20 + rand() % 45;
            R_onda.level[i] = (uint8_t)(n > 160 ? 160 : n);
        }
        for (int i = 0; i < 20; i++) {                   /* una voz de mentira: 300, 900 y 2100 Hz */
            static int m; int16_t a[36]; for (int j = 0; j < 36; j++, m++) a[j] = (int16_t)(3000 * sin(m * .03927) + 1500 * sin(m * .1178) + 700 * sin(m * .2749) + rand() % 200); X_audio(a); }
        for (int i = 0; i < e->nz; i++) { ly0 = e->z[i].y; ly1 = ly0 + e->z[i].h; e->z[i].pinta(); } ly0 = 0; ly1 = LH;
    }
    for (int i = 0; i < 8; i++) { static const uint32_t F[5] = { 7074000, 14074000, 3573000, 28500000, 145000 }; R_mem[i].estado = i == 2 ? 1 : i == 6 ? 0 : 2; R_mem[i].hz = F[i % 5]; R_mem[i].modo = (uint8_t)(i == 1 ? 8 : i); strcpy(R_mem[i].nombre, i == 3 ? "WWWWWWWWWW" : "FT8 20M"); }
    R_melige = 2; if (tx) { R_mguarda = 1; R_mconf = 4; } strcpy(R_tec, "14.07400"); R_barre = 3;
    if (hoja == 99) {                                    /* cuantos colores gasta todo junto */
        static const uint32_t VI[4] = { 0, 128, 4096, 2048 };      /* un panel con todas sus pantallas, con relieve y con cascada */
        for (int k = 0; k < 2; k++) {
            np = 1; L_olvida();
            for (int p = 0; p < 4; p++) for (int s = 0; s < 2; s++) { X_vista = VI[p] | (uint32_t)k; P[P_TX] = s; P[P_SPLIT] = 0; const Estilo *q = Est_de(); for (int i = 0; i < q->nz; i++) q->z[i].pinta(); }
            const Estilo *q = Est_de(); for (hoja = 1; hoja < H_N; hoja++) Hoja_pinta(q);
            for (ventana = 1; ventana < V_N; ventana++) V_pinta(q);
            printf("COLORES %s: %u\n", q->n, np);
            hoja = 99; ventana = 0;
        }
        return 0;
    }
    if (hoja) Hoja_pinta(e);
    if (ventana) { int x, y, w, h; V_x = 350; V_caja(e, &x, &y, &w, &h); if (y + h > 236 && e->n[0] != 'X') printf("ventana alta %d\n", y + h); if (y + h > 244) printf("ventana alta\n"); mudo = 1; Rev_caja(x, y, w, h); for (int i = 0; i < nt; i++) if (tx_[i].x < x + w && tx_[i].x + tx_[i].w > x && tx_[i].y < y + h && tx_[i].y + tx_[i].h > y) tx_[i--] = tx_[--nt]; mudo = 0; V_pinta(e); }
    FILE *f = fopen(v[5], "wb");
    fprintf(f, "P6 480 272 255\n");
    for (int i = 0; i < LW * LH; i++) { const uint32_t q = pal[lz[i]]; fputc((int)(q >> 16 & 255), f); fputc((int)(q >> 8 & 255), f); fputc((int)(q & 255), f); }
    fclose(f);
    printf("%s colores %u\n", v[5], np);
    return 0;
}
