/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver ayuda.h. Se incluye en una fuente de cada app. */
#include "ayuda.h"
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "datos.h"
#define AY_ALTO 17u
#define AY_PIE  222u

static uint32_t ay_tema = 99u, ay_pag;                   /* 99: el indice */

/* una letra de fuera del ASCII: la de debajo y su acento. La letra es de 5 x 7, a doble tamano */
static char acento(uint32_t c, uint32_t *a)
{
    static const struct { uint8_t c; char l; uint8_t a; } A[] = {
        { 0xE1, 'a', 1 }, { 0xE9, 'e', 1 }, { 0xED, 'i', 2 }, { 0xF3, 'o', 1 }, { 0xFA, 'u', 1 }, { 0xF1, 'n', 3 }, { 0xFC, 'u', 4 },
        { 0xC1, 'A', 5 }, { 0xC9, 'E', 5 }, { 0xCD, 'I', 5 }, { 0xD3, 'O', 5 }, { 0xDA, 'U', 5 }, { 0xD1, 'N', 6 } };
    for (uint32_t i = 0; i < sizeof A / sizeof *A; i++)
        if (A[i].c == c) { *a = A[i].a; return A[i].l; }
    return '?';
}
static void punto(int x, int y, uint32_t w, uint32_t c) { if (x >= 0 && y >= 0) ic_gfx_fill((uint32_t)x, (uint32_t)y, w, 2, c); }
static void pon_acento(uint32_t a, int x, int y, uint32_t c)
{
    if (a == 2u) punto(x + 2, y, 6, IC_COL_BG);          /* la i pierde el punto */
    if (a <= 2u) { punto(x + 6, y - 1, 2, c); punto(x + 4, y + 1, 2, c); }
    else if (a == 3u) punto(x + 2, y, 6, c);
    else if (a == 4u) { punto(x + 2, y, 2, c); punto(x + 6, y, 2, c); }
    else if (a == 5u) punto(x + 4, y - 3, 4, c);
    else punto(x + 2, y - 3, 6, c);
}

/* las letras que bajan de la linea: en la fuente no bajan, y se leen mal */
static int que_baja(char l) { return l == 'g' ? 0 : l == 'p' ? 1 : l == 'q' ? 2 : l == 'y' ? 3 : l == 'j' ? 4 : -1; }
static void baja(int k, int x, int y, uint32_t c)
{
    static const uint8_t F[5][8] = { { 0, 15, 17, 17, 17, 15, 1, 14 }, { 0, 30, 17, 17, 17, 30, 16, 16 }, { 0, 15, 17, 17, 17, 15, 1, 1 },
                                     { 0, 17, 17, 17, 17, 15, 1, 14 }, { 2, 0, 6, 2, 2, 2, 18, 12 } };
    y += k == 4 ? 0 : 2;
    for (uint32_t f = 0; f < 8u; f++)
        for (uint32_t i = 0; i < 5u; i++)
            if (F[k][f] >> (4u - i) & 1u)
                ic_gfx_fill((uint32_t)x + 2u * i, (uint32_t)y + 2u * f, 2, f == 7u && k != 4 ? 1 : 2, c);
}

/* una linea de texto; las comillas ` cambian de color. Devuelve si sigue dentro de unas */
static uint32_t linea_ay(const char *s, uint32_t n, uint32_t tecla, int x, int y, uint32_t color, int ver)
{
    char b[AY_COL + 1u];
    uint32_t k = 0, col = 0, i = 0;
    for (;; i++) {
        const uint32_t fin = i >= n;
        if (fin || s[i] == '`') {
            b[k] = 0;
            if (k && ver)
                ic_gfx_text((uint32_t)x + 12u * (col - k), (uint32_t)y, b, 2, tecla ? 0xFF40C8E8u : color);
            k = 0;
            if (fin)
                return tecla;
            tecla ^= 1u;
            continue;
        }
        uint32_t a = 0;
        char l = s[i];
        if ((uint8_t)l >= 0xC0u && i + 1u < n) {
            l = acento(((uint32_t)(uint8_t)l & 3u) << 6 | ((uint8_t)s[i + 1u] & 63u), &a);
            i++;
        }
        const int bj = que_baja(l);
        if (col < AY_COL) { b[k++] = bj < 0 ? l : ' '; col++; }
        if (bj >= 0 && ver)
            baja(bj, x + 12 * (int)(col - 1u), y, tecla ? 0xFF40C8E8u : color);
        if (a && ver) {                                  /* la letra, ya; el acento, encima */
            b[k] = 0;
            ic_gfx_text((uint32_t)x + 12u * (col - k), (uint32_t)y, b, 2, tecla ? 0xFF40C8E8u : color);
            k = 0;
            pon_acento(a, x + 12 * (int)(col - 1u), y, tecla ? 0xFF40C8E8u : color);
        }
    }
}

#define AY_LIN 80u
static uint8_t ay_tipo[AY_LIN];                           /* de cada linea: 1 empieza parrafo, 2 es un titulo */

uint32_t Ay_Texto(const char *s, uint32_t desde, uint32_t cuantas, int x, int y, uint32_t color)
{
    uint32_t n = 0, tecla = 0, nuevo = 1;
    while (*s) {
        const uint32_t tit = *s == '#';
        if (n < AY_LIN)
            ay_tipo[n] = tit ? 3u : (uint8_t)nuevo;
        s += tit;
        uint32_t i = 0, ancho = 0, corte = 0;            /* cuanto cabe, sin partir palabras */
        for (; s[i] && s[i] != '\n'; i++) {
            if (s[i] == ' ')
                corte = i;
            if (s[i] == '`' || ((uint8_t)s[i] & 0xC0u) == 0x80u)
                continue;
            if (++ancho > AY_COL)
                break;
        }
        if (s[i] && s[i] != '\n' && corte)
            i = corte;
        const int ver = n >= desde && n < desde + cuantas;
        tecla = linea_ay(s, i, tecla, x, y + (int)(AY_ALTO * (n - desde)), tit ? 0xFFF0C030u : color, ver);
        s += i;
        nuevo = *s == '\n';
        if (*s)
            s++;
        n++;
    }
    return n;
}

static uint32_t cuantos(void) { uint32_t n = 0; while (ay_temas[n].t[0]) n++; return n; }
static const char *texto_ay(void) { return ay_temas[ay_tema].x[idioma & 1u]; }
/* cuantas paginas, y donde empieza una. Se corta entre parrafos si esta cerca, y nunca detras de un titulo */
static uint32_t paginas(uint32_t cual, uint32_t *desde, uint32_t *lineas)
{
    const uint32_t n = Ay_Texto(texto_ay(), 0, 0, 0, 0, 0);
    uint32_t p = 0;
    for (uint32_t a = 0, b; a < n; a = b, p++) {
        b = a + AY_FIL;
        if (b >= n) {
            b = n;
        } else {
            uint32_t c = b;
            while (c > b - 4u && !(ay_tipo[c] & 1u)) c--;
            if (ay_tipo[c] & 1u) b = c;
            while (b > a + 1u && ay_tipo[b - 1u] == 3u) b--;
        }
        if (p == cual) { *desde = a; *lineas = b - a; }
    }
    return p;
}

void Ay_Abre(void) { ay_tema = 99u; ay_pag = 0; }
void Ay_Tema_(uint32_t i) { ay_tema = i; ay_pag = 0; }
uint32_t Ay_Indice(void) { return ay_tema == 99u ? cuantos() : 0u; }

int Ay_Dibuja(uint32_t p, int formas, int botones)
{
    if (ay_tema == 99u) {
        const uint32_t n = cuantos();
        if (p < n) {
            if (botones) Ay_Boton(8u + 236u * (p & 1u), 26u + 38u * (p / 2u), 228, 34, ay_temas[p].t[idioma & 1u]);
            return 0;
        }
        if (botones) Ay_Boton(8, AY_PIE, 150, 46, T("VOLVER", "BACK"));
        return 1;
    }
    uint32_t desde = 0, lineas = 0;
    const uint32_t n = paginas(ay_pag, &desde, &lineas);
    if (p < lineas) {
        if (formas) Ay_Texto(texto_ay(), desde + p, 1, 8, (int)(28u + AY_ALTO * p), Col(IC_COL_TEXT));
        return 0;
    }
    if (formas) {
        const char *const t = ay_temas[ay_tema].t[idioma & 1u];
        ic_gfx_text(472u - ic_gfx_text_width(t, 2), 6, t, 2, 0xFFF0C030u);
        if (n > 1u) {
            const char b[4] = { (char)('1' + ay_pag), '/', (char)('0' + n), 0 };
            ic_gfx_text(222, AY_PIE + 16u, b, 2, IC_COL_TEXT_SUB);
        }
    }
    if (botones) {
        Ay_Boton(8, AY_PIE, 150, 46, ay_pag ? T("ANTERIOR", "PREVIOUS") : T("VOLVER", "BACK"));
        if (n > 1u) Ay_Boton(322, AY_PIE, 150, 46, ay_pag + 1u < n ? T("SIGUIENTE", "NEXT") : T("TEMAS", "TOPICS"));
    }
    return 1;
}

int Ay_Atras(void)
{
    if (ay_tema == 99u)
        return AY_SALE;
    if (ay_pag) ay_pag--; else ay_tema = 99u;
    return AY_PINTA;
}

int Ay_Toca(uint32_t x, uint32_t y)
{
    if (y >= AY_PIE - 2u) {
        if (x < 164u)
            return Ay_Atras();
        uint32_t d, l;
        const uint32_t n = ay_tema == 99u ? 1u : paginas(99, &d, &l);
        if (n < 2u || x < 316u)
            return AY_NADA;
        if (ay_pag + 1u < n) ay_pag++; else Ay_Abre();
        return AY_PINTA;
    }
    if (ay_tema != 99u || y < 26u)
        return AY_NADA;
    const uint32_t i = (y - 26u) / 38u * 2u + (x >= 240u);
    if (i >= cuantos())
        return AY_NADA;
    ay_tema = i;
    ay_pag = 0;
    return AY_PINTA;
}
