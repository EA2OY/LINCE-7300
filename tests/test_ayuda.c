/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: los textos de ayuda de una app (-DAPP="ruta de ayuda_txt.h"): paginas, frases largas y letras que no hay */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint32_t escritas, raras;
#define IC705_H
#define IC705_UI_H
#define IC_COL_BG 0u
#define IC_COL_TEXT 1u
#include "../mods/comun/letra2.h"
#define IC_COL_TEXT_SUB 2u
static void ic_gfx_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c) { (void)c; if (x + w > 480u || y + h > 272u) { puts("MAL: fuera de la pantalla"); raras++; } }
static uint32_t ic_gfx_text_width(const char *s, int k) { return (uint32_t)strlen(s) * 6u * (uint32_t)k - (uint32_t)k; }
static uint32_t ic_gfx_text(uint32_t x, uint32_t y, const char *s, int k, uint32_t c)
{
    (void)c;
    if (x + ic_gfx_text_width(s, k) > 480u || y + 7u * (uint32_t)k > 272u) { printf("MAL: no cabe \"%s\"\n", s); raras++; }
    for (; *s; s++, escritas++)
        if (((uint8_t)*s < 32u || (uint8_t)*s > 126u) && !memchr(l2_raras, *s, sizeof l2_raras)) { printf("MAL: letra %d\n", (uint8_t)*s); raras++; }
    return x;
}
#define LETRA2_USA                                      /* aqui se mide; la letra da igual */
#include "../mods/comun/ayuda.inc"
#include APP
volatile uint32_t idioma;
uint32_t Col(uint32_t c) { return c; }
void Ay_Boton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *t) { if (strlen(t) > 20u) { printf("MAL: boton largo %s\n", t); raras++; } (void)x; (void)y; (void)w; (void)h; }
int main(void)
{
    uint32_t bytes = 0;
    if (cuantos() > 10u) { puts("MAL: mas de diez temas"); raras++; }
    for (idioma = 0; idioma < 2u; idioma++)
        for (uint32_t i = 0; ay_temas[i].t[0]; i++) {
            const char *const x = ay_temas[i].x[idioma];
            Ay_Abre();
            for (uint32_t p = 0; !Ay_Dibuja(p, 1, 1); p++) {}
            Ay_Toca(20u + 236u * (i & 1u), 30u + 38u * (i / 2u));
            uint32_t n = 1;
            for (;; n++) {
                for (uint32_t p = 0; !Ay_Dibuja(p, 1, 1); p++) {}
                if (Ay_Toca(400, 240) == AY_NADA) Ay_Toca(20, 240);
                if (Ay_Indice()) break;
            }
            bytes += (uint32_t)strlen(x) + 1u;
            if (Ay_Texto(x, 0, 0, 0, 0, 0) > AY_LIN || n > 9u) { puts("MAL: tema largo"); raras++; }
            uint32_t pal = 0, comillas = 0;                      /* 20 palabras por frase, como en STE */
            for (const char *s = x, *f = x;; s++) {
                comillas += *s == '`';
                if (*s == ' ') pal++;
                if (!*s || *s == '\n' || ((*s == '.' || *s == ':') && s[1] == ' ')) {
                    if (pal > 20u) { printf("larga (%u): %.*s\n", pal, (int)(s - f), f); }
                    pal = 0;
                    f = s + 1;
                    if (!*s) break;
                }
            }
            if (comillas & 1u) { printf("MAL: comillas sin cerrar en %s\n", ay_temas[i].t[idioma]); raras++; }
            printf("%s %u  ", ay_temas[i].t[idioma], n);
        }
    printf("\n%u bytes, %s\n", bytes, raras ? "MAL" : "OK");
    return raras != 0;
}
