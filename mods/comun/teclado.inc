/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: teclado a pantalla completa.
 * Se incluye en una fuente de cada app. */
#include "teclado.h"
#include "datos.h"
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "letra2_usa.h"

#define TX0 4u
#define TPX 47u
#define TW  44u
#define TY0 50u
#define TPY 37u
#define TH  34u
#define LIN 38u

static const char *const filas[2][4] = { { "1234567890", "QWERTYUIOP", "ASDFGHJKL/", "ZXCVBNM.-?" }, { "1234567890", ",:;!'\"()+=", "@&$#%*~<>^", "[]{}|/'.-?" } };
volatile uint32_t tec_abierto;
int (*tec_vale)(char c);
static const char *t_tit, *t_ok, *const *t_mac;
static char *t_txt;
static uint32_t t_max, t_paso, t_pos, t_de;              /* t_pos: el cursor; t_de: la primera letra a la vista */
static volatile uint32_t t_nuevo, t_signos, t_filas;     /* t_filas: hay que dibujar otra vez las teclas */

void Tec_Abre(const char *titulo, char *texto, uint32_t max, const char *ok, const char *const *macros)
{
    t_tit = titulo; t_txt = texto; t_max = max; t_ok = ok; t_mac = macros;
    t_paso = t_signos = t_filas = t_de = 0;
    t_pos = (uint32_t)strlen(texto);
    tec_vale = 0;
    tec_abierto = 1;
}

void Tec_Cierra(void) { tec_abierto = 0; }

static void texto(void)
{
    char b[LIN + 1u];
    const uint32_t n = (uint32_t)strlen(t_txt), chica = t_max < LIN, y = chica ? 28u : 14u;      /* chica: una linea */
    if (t_pos > n)
        t_pos = n;
    if (chica)
        t_de = 0;
    else if (t_pos < t_de)
        t_de = t_pos / LIN * LIN;
    else if (t_pos >= t_de + 2u * LIN)
        t_de = (t_pos / LIN - 1u) * LIN;
    ic_gfx_fill(0, chica ? 24 : 12, 480, chica ? 25 : 37, IC_COL_BG);
    for (uint32_t l = 0; l < (chica ? 1u : 2u); l++) {
        uint32_t k = 0;
        for (; k < LIN && t_de + l * LIN + k < n; k++)
            b[k] = t_txt[t_de + l * LIN + k];
        b[k] = 0;
        if (k)
            ic_gfx_text(8, y + 18u * l, b, 2, IC_COL_TEXT);
    }
    const uint32_t c = t_pos - t_de;
    ic_gfx_fill(8u + 12u * (c % LIN), y + 18u * (c / LIN) + 15u, 11, 2, IC_COL_ORANGE);
}

/* un boton con la letra suave: la cola de textos de la radio no da para tantas teclas seguidas */
static void boton_t(uint32_t x, uint32_t y, uint32_t w, uint32_t h, int estilo, int estado, const char *s)
{
    ic_ui_button(x, y, w, h, estilo, estado, 0, 0);
    const uint32_t an = s ? ic_gfx_text_width(s, 2) : 0u;
    if (an) ic_gfx_text(x + (w > an ? (w - an) / 2u : 0u), y + (h - 14u) / 2u, s, 2, estado == IC_STATE_OFF ? 0xFF707070u : 0xFFF4F4F4u);
}

static void fila(uint32_t f)
{
    char t[2] = { 0, 0 };
    for (uint32_t k = 0; k < 10u; k++) {
        t[0] = filas[t_signos][f][k];
        boton_t(TX0 + TPX * k, TY0 + TPY * f, TW, TH, IC_BTN_GREY, tec_vale && !tec_vale(t[0]) ? IC_STATE_OFF : IC_STATE_NORMAL, t);
    }
}

int Tec_Dibuja(uint32_t repinta)
{
    if (repinta)
        t_paso = 0;
    if (t_paso < 4u) {                                   /* una fila por vez: no parar la pantalla de la radio */
        if (!t_paso) {
            ic_gfx_fill(0, 0, 480, 272, IC_COL_BG);
            ic_gfx_text(8, t_max < LIN ? 5 : 2, t_tit, t_max < LIN ? 2 : 1, IC_COL_TEXT_SUB);
        }
        fila(t_paso++);
        return 0;
    }
    if (t_paso == 4u) {
        const uint32_t y = TY0 + TPY * 4u;
        boton_t(TX0, y, 138, TH, IC_BTN_GREY, IC_STATE_NORMAL, T("ESPACIO", "SPACE"));
        ic_ui_button(TX0 + TPX * 3u, y, TW, TH, IC_BTN_GREY, IC_STATE_NORMAL, 0, 0);
        ic_ui_button(TX0 + TPX * 4u, y, TW, TH, IC_BTN_GREY, IC_STATE_NORMAL, 0, 0);
        const int xi = (int)(TX0 + TPX * 3u), xd = (int)(TX0 + TPX * 4u), ym = (int)y + 17;
        ic_gfx_tri(xi + 15, ym, xi + 27, ym - 7, xi + 27, ym + 7, IC_COL_TEXT);
        ic_gfx_tri(xd + 29, ym, xd + 17, ym - 7, xd + 17, ym + 7, IC_COL_TEXT);
        boton_t(TX0 + TPX * 5u, y, 91, TH, IC_BTN_GREY, t_signos ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, t_signos ? "ABC" : T("SIGNOS", "SYMBOLS"));
        boton_t(TX0 + TPX * 7u, y, 138, TH, IC_BTN_GREY, IC_STATE_NORMAL, T("BORRAR", "DELETE"));
        boton_t(4, 236, 76, TH, IC_BTN_DARK, IC_STATE_NORMAL, T("VOLVER", "BACK"));
        for (uint32_t i = 0; t_mac && i < TEC_MACROS; i++)
            boton_t(84u + 78u * i, 236, 75, TH, IC_BTN_DARK, IC_STATE_NORMAL, t_mac[i]);
        boton_t(398, 236, 78, TH, IC_BTN_DARK, IC_STATE_ON_TEAL, t_ok);
        texto();
        t_nuevo = 0;
        t_paso++;
        return 1;
    }
    if (t_filas) {                                       /* letras o signos: solo cambian las teclas */
        if (ic_text_pending())
            return 1;
        fila(4u - t_filas);
        if (!--t_filas)
            boton_t(TX0 + TPX * 5u, TY0 + TPY * 4u, 91, TH, IC_BTN_GREY, t_signos ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, t_signos ? "ABC" : T("SIGNOS", "SYMBOLS"));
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
    if (t_pos > n)
        t_pos = n;
    for (; *s && n < t_max; s++) {
        if (tec_vale && *s != ' ' && !tec_vale(*s))
            continue;
        memmove(t_txt + t_pos + 1u, t_txt + t_pos, n - t_pos + 1u);
        t_txt[t_pos++] = *s;
        n++;
    }
    t_nuevo = 1;
}

int Tec_Toca(uint32_t x, uint32_t y)
{
    if (y >= 235u) {
        if (x < 82u)
            return TEC_VOLVER;
        if (x >= 396u)
            return TEC_OK;
        const uint32_t i = (x - 82u) / 78u;
        return t_mac && i < TEC_MACROS ? TEC_MACRO + (int)i : TEC_NADA;
    }
    const uint32_t n = (uint32_t)strlen(t_txt);
    if (y < TY0) {                                       /* en el texto: el cursor, ahi */
        const uint32_t l = t_max >= LIN && y >= 31u, k = x < 8u ? 0u : (x - 8u) / 12u;
        const uint32_t p = t_de + l * LIN + (k < LIN ? k : LIN - 1u);
        t_pos = p < n ? p : n;
        t_nuevo = 1;
        return TEC_NADA;
    }
    if (x < TX0)
        return TEC_NADA;
    const uint32_t f = (y - TY0) / TPY, k = (x - TX0) / TPX;
    char s[2] = { 0, 0 };
    if (f == 4u && k >= 7u) {
        if (t_pos > n)
            t_pos = n;
        if (t_pos) {
            memmove(t_txt + t_pos - 1u, t_txt + t_pos, n - t_pos + 1u);
            t_pos--;
        }
        t_nuevo = 1;
    } else if (f == 4u && k >= 5u) {
        t_signos ^= 1u;
        t_filas = 4u;
    } else if (f == 4u && k >= 3u) {
        if (k == 3u && t_pos)
            t_pos--;
        else if (k == 4u && t_pos < n)
            t_pos++;
        t_nuevo = 1;
    } else if (f == 4u) {
        Tec_Pon(" ");
    } else if (f < 4u && k < 10u) {
        s[0] = filas[t_signos][f][k];
        Tec_Pon(s);
    }
    return TEC_NADA;
}

/* ---- el teclado USB (LINCE-BUS): cada tecla hace lo mismo que el dedo en la suya ---- */
void (*tec_fuera)(int k);
static void t_bus(int k)
{
    if (k >= 'a' && k <= 'z') k -= 32;
    if (!tec_abierto) { if (tec_fuera) tec_fuera(k); return; }
    if (k == IC_BUS_ENTER) ic_bus_tap(440, 255);
    else if (k == IC_BUS_BKSP) Tec_Toca(TX0 + 8u * TPX, TY0 + 4u * TPY);
    else if (k == IC_BUS_LEFT || k == IC_BUS_RIGHT) Tec_Toca(TX0 + (k == IC_BUS_LEFT ? 3u : 4u) * TPX, TY0 + 4u * TPY);
    else if (k == IC_BUS_HOME) { t_pos = 0; t_nuevo = 1; }
    else if (k == IC_BUS_END) { t_pos = (uint32_t)strlen(t_txt); t_nuevo = 1; }
    else if (k == IC_BUS_DEL) { const uint32_t n = (uint32_t)strlen(t_txt); if (t_pos < n) memmove(t_txt + t_pos, t_txt + t_pos + 1u, n - t_pos); t_nuevo = 1; }
    else if (k >= ' ' && k < 127) { const char s[2] = { (char)k, 0 }; Tec_Pon(s); }
}
void Tec_Bus(uint32_t abierta)
{
    char t[64];
    if (!abierta) return;
    Dat_Bus();
    const int k = ic_bus_key();
    if (k) { t_bus(k); return; }
    if (ic_bus_told(t, sizeof t)) for (const char *p = t; *p; p++) t_bus(*p);      /* desde el ordenador: se escribe; transmitir, con ENTER */
}
