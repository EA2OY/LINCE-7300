/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: teclado a pantalla completa y datos de la estacion.
 * Se incluye en una fuente de cada app. */
#include "teclado.h"
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"

#define TX0 4u
#define TPX 47u
#define TW  44u
#define TY0 50u
#define TPY 37u
#define TH  34u
#define LIN 38u

static const char *const filas[4] = { "1234567890", "QWERTYUIOP", "ASDFGHJKL/", "ZXCVBNM.-?" };
volatile uint32_t tec_abierto;
static const char *t_tit, *t_ok, *const *t_mac;
static char *t_txt;
static uint32_t t_max, t_paso;
static volatile uint32_t t_nuevo;

void Tec_Abre(const char *titulo, char *texto, uint32_t max, const char *ok, const char *const *macros)
{
    t_tit = titulo; t_txt = texto; t_max = max; t_ok = ok; t_mac = macros;
    t_paso = 0;
    tec_abierto = 1;
}

void Tec_Cierra(void) { tec_abierto = 0; }

static void texto(void)
{
    char b[LIN + 1u];
    const uint32_t n = (uint32_t)strlen(t_txt), total = n + 1u, lineas = (total + LIN - 1u) / LIN, de = lineas > 2u ? (lineas - 2u) * LIN : 0u;
    ic_gfx_fill(0, 12, 480, 37, IC_COL_BG);
    for (uint32_t l = 0; l < 2u; l++) {
        uint32_t k = 0;
        for (; k < LIN && de + l * LIN + k < total; k++)
            b[k] = de + l * LIN + k == n ? '_' : t_txt[de + l * LIN + k];
        b[k] = 0;
        ic_gfx_text(8, 14u + 18u * l, b, 2, IC_COL_TEXT);
    }
}

int Tec_Dibuja(uint32_t repinta)
{
    char t[2] = { 0, 0 };
    if (repinta)
        t_paso = 0;
    if (t_paso < 4u) {                                   /* una fila por vez: no parar la pantalla de la radio */
        if (!t_paso) {
            ic_gfx_fill(0, 0, 480, 272, IC_COL_BG);
            ic_gfx_text(8, 2, t_tit, 1, IC_COL_TEXT_SUB);
        }
        for (uint32_t k = 0; k < 10u; k++) {
            t[0] = filas[t_paso][k];
            ic_ui_button(TX0 + TPX * k, TY0 + TPY * t_paso, TW, TH, IC_BTN_GREY, IC_STATE_NORMAL, t, 0);
        }
        t_paso++;
        return 0;
    }
    if (t_paso == 4u) {
        ic_ui_button(TX0, TY0 + TPY * 4u, 326, TH, IC_BTN_GREY, IC_STATE_NORMAL, "ESPACIO", 0);
        ic_ui_button(TX0 + TPX * 7u, TY0 + TPY * 4u, 138, TH, IC_BTN_GREY, IC_STATE_NORMAL, "BORRAR", 0);
        ic_ui_button(4, 236, 84, TH, IC_BTN_DARK, IC_STATE_NORMAL, "VOLVER", 0);
        for (uint32_t i = 0; t_mac && i < TEC_MACROS; i++)
            ic_ui_button(92u + 72u * i, 236, 68, TH, IC_BTN_DARK, IC_STATE_NORMAL, t_mac[i], 0);
        ic_ui_button(384, 236, 92, TH, IC_BTN_DARK, IC_STATE_ON_TEAL, t_ok, 0);
        texto();
        t_nuevo = 0;
        t_paso++;
        return 1;
    }
    if (t_nuevo) {
        t_nuevo = 0;
        texto();
    }
    return 1;
}

void Tec_Pon(const char *s)
{
    uint32_t n = (uint32_t)strlen(t_txt);
    while (*s && n < t_max)
        t_txt[n++] = *s++;
    t_txt[n] = 0;
    t_nuevo = 1;
}

int Tec_Toca(uint32_t x, uint32_t y)
{
    if (y >= 235u) {
        if (x < 90u)
            return TEC_VOLVER;
        if (x >= 382u)
            return TEC_OK;
        const uint32_t i = (x - 90u) / 72u;
        return t_mac && i < TEC_MACROS ? TEC_MACRO + (int)i : TEC_NADA;
    }
    if (y < TY0 || x < TX0)
        return TEC_NADA;
    const uint32_t f = (y - TY0) / TPY, k = (x - TX0) / TPX;
    char s[2] = { 0, 0 };
    if (f == 4u && k >= 7u) {
        const uint32_t n = (uint32_t)strlen(t_txt);
        if (n)
            t_txt[n - 1u] = 0;
        t_nuevo = 1;
    } else if (f == 4u) {
        Tec_Pon(" ");
    } else if (f < 4u && k < 10u) {
        s[0] = filas[f][k];
        Tec_Pon(s);
    }
    return TEC_NADA;
}

void Dat_Lee(const char *clave, char *out, uint32_t size)
{
    char b[64], l[64];
    const uint32_t c = (uint32_t)strlen(clave);
    uint32_t k = 0;
    int n = 0;
    strncpy(out, ic_setting_str(clave), size - 1u);
    out[size - 1u] = 0;
    if (out[0])
        return;
    const int f = ic_file_open("C:\\IC-705\\FT8.SET", 0);
    if (f < 0)
        return;
    do {                                                 /* linea a linea: el archivo de FT8 pasa de 500 bytes */
        n = ic_file_read(f, b, sizeof b);
        for (int i = 0; i < (n > 0 ? n : 1); i++) {
            const char x = n > 0 ? b[i] : '\n';
            if (x != '\n' && x != '\r') {
                if (k + 1u < sizeof l)
                    l[k++] = x;
                continue;
            }
            l[k] = 0;
            k = 0;
            if (!strncmp(l, clave, c) && l[c] == '=') {
                strncpy(out, l + c + 1u, size - 1u);
                n = 0;
                break;
            }
        }
    } while (n > 0);
    ic_file_close(f);
}

int Dat_Indicativo(const char *s)
{
    uint32_t n = 0, num = 0, bien = 0;                   /* bien: una letra justo despues de una cifra. EA2 esta a medias */
    for (; s[n]; n++) {
        const uint32_t cifra = s[n] >= '0' && s[n] <= '9', letra = s[n] >= 'A' && s[n] <= 'Z';
        if (!cifra && !letra && s[n] != '/')
            return 0;
        bien |= letra && num;
        num = cifra;
    }
    return n >= 3u && n <= 11u && bien;
}

int Dat_Locator(const char *s)
{
    return strlen(s) >= 4u && s[0] >= 'A' && s[0] <= 'R' && s[1] >= 'A' && s[1] <= 'R' && s[2] >= '0' && s[2] <= '9' && s[3] >= '0' && s[3] <= '9';
}
