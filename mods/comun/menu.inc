/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: el menu de las apps. Se incluye en una fuente de cada app. */
#include "menu.h"
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "letra2_usa.h"
#include "ayuda.inc"

#define PIE   222u
#define PIE_H 46u

volatile uint32_t men_pag, men_valor;
static volatile uint32_t m_guarda, m_paso, m_elegir;     /* m_elegir: aun no se sabe el idioma */
static volatile uint32_t m_refresca;
const Men_Propia *men_propia;
static uint32_t m_on, m_lista, m_vista, m_apertura;      /* m_vista: lo que hay dibujado */
static int m_error;
static char kb[12];

static volatile uint32_t f_pide, f_lista;                /* f_pide: vueltas que quedan para intentarlo */
static const Men_Banda *volatile f_antes;                /* las del modo que habia: hasta que no sean otras, no se mueve */
void Men_Carga(void) { m_elegir = !Dat_Carga(); f_lista = 1; }
#ifndef FR_CERCA
#define FR_CERCA 60u                                     /* Hz: mas cerca de una de las suyas, no se toca */
#endif
#ifndef FR_SOLAS
#define FR_SOLAS 99u                                     /* solo va a las primeras de la lista */
#endif
static void frecuencia(uint32_t on)                      /* ui.tick. La primera vez que se abre la app, y al elegir otro modo (no si cambia solo, por RSID); despues, el dial es de quien lo mueva */
{
    static uint32_t vez, espera;
    const Men_Banda *b;
    if (!on || !f_lista || m_elegir) return;
    if (!vez && ++espera > 50u) { vez = 1; f_pide = 150; }      /* un respiro: que la app lea su ultimo modo */
    if (!f_pide) return;
    f_pide--;
    if (!mi_sola) { f_pide = 0; return; }
    const uint32_t n = Men_Bandas(&b), dial = ic_frequency_hz();
    uint32_t mejor = ~0u, k = 0;
    if (!dial || b == f_antes) return;
    for (uint32_t i = 0; i < n; i++) { const uint32_t d = Fr_Lejos(dial, b[i].hz); if (d <= FR_CERCA) { f_pide = 0; return; } if (i < FR_SOLAS && d < mejor) { mejor = d; k = i; } }
    if (mejor == ~0u) { f_pide = 0; return; }
    if (ic_radio_mode(b[k].modo, 0) || ic_radio_tune(b[k].hz)) return;      /* ocupada: otra vez en la vuelta siguiente */
    f_pide = 0;
    ic_log_u32("menu.sola", b[k].hz);
}

void Men_Hilo(void)
{
    if (!m_guarda)
        return;
    m_guarda = 0;
    Dat_Guarda();
}

void Men_Abre(uint32_t pag)
{
    if (pag == MP_CALL) {
        Dat_Propone(kb);
        Tec_Abre(T("TU INDICATIVO", "YOUR CALLSIGN"), kb, 11, "OK", 0);
    } else if (pag == MP_GRID) {
        strcpy(kb, mi_grid);
        Tec_Abre(T("TU LOCATOR, CUATRO LETRAS (IN91)", "YOUR GRID, FOUR CHARACTERS (IN91)"), kb, 4, "OK", 0);
    } else {
        Tec_Cierra();
        if (pag == MP_AYUDA)
            Ay_Abre();
    }
    m_error = 0;
    men_pag = pag;
    m_apertura++;
}

void Men_Repinta(void) { m_refresca = 1; }

void Men_Cierra(void)
{
    Tec_Cierra();
    men_pag = MP_NADA;
}

int Men_Pide(void)
{
    if (!Dat_Indicativo(mi_call))
        Men_Abre(MP_CALL);
    else if (men_app.pide >= 2u && !Dat_Locator(mi_grid))
        Men_Abre(MP_GRID);
    else
        return 0;
    return 1;
}

int Men_Abierto(void) { return men_pag || tec_abierto; }

static void boton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t puesto, const char *t, const char *v)
{
    ic_ui_button(x, y, w, h, IC_BTN_DARK, puesto ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, t, v);
}

void Ay_Boton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *t) { boton(x, y, w, h, 0, t, 0); }

static char *khz(char *p, uint32_t hz)
{
    char b[10];
    uint32_t n = 0, k = hz / 1000u;
    do { b[n++] = (char)('0' + k % 10u); k /= 10u; } while (k);
    while (n)
        *p++ = b[--n];
    *p++ = '.';
    *p++ = (char)('0' + hz / 100u % 10u);
    *p = 0;
    return p;
}

static uint32_t alto_banda(void) { const Men_Banda *b; return Men_Bandas(&b) > 9u ? 48u : 63u; }

/* los seis botones del menu; 0 si ese no hace falta en esta app */
static int casilla(uint32_t i, const char **t, const char **v)
{
    const Men_Banda *b;
    *v = 0;
    switch (i) {
    case 0: *t = T("BANDA", "BAND"); return Men_Bandas(&b) != 0;
    case 1: *t = T("INDICATIVO", "CALLSIGN"); *v = mi_call[0] ? mi_call : "-"; return men_app.pide >= 1u;
    case 2: *t = T("AYUDA", "HELP"); return 1;
    case 3:
        if (men_app.pide < 2u)
            return (*t = Men_Extra(1)) != 0;
        *t = T("LOCATOR", "GRID");
        *v = mi_grid[0] ? mi_grid : "-";
        return 1;
    case 4: *t = T("IDIOMA", "LANGUAGE"); *v = men_app.vista ? T("Y PANTALLA", "AND SCREEN") : 0; return 1;
    default: return (*t = Men_Extra(0)) != 0;
    }
}

/* un trozo por vez, con la capa oculta; 1 cuando ya esta */
static int dibuja(uint32_t repinta)
{
    const char *t, *v;
    const Men_Banda *b;
    const char *const *nom;
    const uint32_t p = men_pag;
    if (repinta)
        m_paso = 0;
    if (m_paso == 99u)
        return 1;
    if (!m_paso++) {
        static const char *const tit[2][6] = { { "", "MENU", "ELIGE BANDA", "ELIGE MODO", "AYUDA", "IDIOMA" },
                                               { "", "MENU", "CHOOSE A BAND", "CHOOSE A MODE", "HELP", "LANGUAGE" } };
        ic_gfx_fill(0, 0, 480, 272, IC_COL_BG);
        if (p < MP_PROPIA)
            ic_gfx_text(8, 6, tit[idioma & 1u][p < 6u ? p : 0u], 2, IC_COL_TEXT_SUB);
        return 0;
    }
    const uint32_t i = m_paso - 2u;
    if (p >= MP_PROPIA) {
        if (men_propia && !men_propia->dibuja(p, i))
            return 0;
        m_paso = 99u;
        return 1;
    }
    if (p == MP_MENU && i < 6u) {
        if (casilla(i, &t, &v))
            boton(8u + 236u * (i & 1u), 30u + 62u * (i / 2u), 228, 56, 0, t, v);
        return 0;
    }
    if (p == MP_BANDAS && i < Men_Bandas(&b)) {
        char f[16];
        khz(f, b[i].hz);
        const uint32_t d = ic_frequency_hz();
        boton(8u + 157u * (i % 3u), 28u + alto_banda() * (i / 3u), 150, alto_banda() - 4u, d + 500u > b[i].hz && d < b[i].hz + 500u, b[i].n, f);
        return 0;
    }
    if (p == MP_MODOS && i < Men_Modos(&nom)) {
        boton(8u + 157u * (i % 3u), 28u + 38u * (i / 3u), 150, 34, i == Men_ModoActual(), nom[i], 0);
        return 0;
    }
    if (p == MP_AYUDA) {
        if (!Ay_Dibuja(i, 1, 1))
            return 0;
        m_paso = 99u;
        return 1;
    }
    if (p == MP_IDIOMA && men_app.vista && !m_elegir) {
        boton(20, 32, 210, 54, idioma, "ENGLISH", 0);
        boton(250, 32, 210, 54, !idioma, 0, 0);
        Ay_Espanol(250, 32, 210, 54);
        boton(20, 94, 210, 54, !mi_grande, T("PANTALLA NORMAL", "NORMAL SCREEN"), 0);
        boton(250, 94, 210, 54, mi_grande, T("PANTALLA GRANDE", "BIG SCREEN"), 0);
        boton(20, 156, 210, 54, !mi_verde, T("COLOR NORMAL", "NORMAL COLOR"), 0);
        boton(250, 156, 210, 54, mi_verde, T("TEXTO VERDE", "GREEN TEXT"), 0);
    } else if (p == MP_IDIOMA) {
        boton(20, 80, 210, 80, idioma, "ENGLISH", 0);
        boton(250, 80, 210, 80, !idioma, 0, 0);
        Ay_Espanol(250, 80, 210, 80);
    }
    if (p != MP_IDIOMA || !m_elegir)
        boton(8, PIE, 150, PIE_H, 0, T("VOLVER", "BACK"), 0);
    if (p == MP_MENU)
        boton(322, PIE, 150, PIE_H, 0, T("CERRAR APP", "CLOSE APP"), 0);
    if (p == MP_BANDAS && !m_error)
        boton(168, PIE, 304, PIE_H, mi_sola, T("FRECUENCIA AUTOMATICA", "AUTO FREQUENCY"), mi_sola ? T("SI", "ON") : "NO");
    if (m_error)
        ic_gfx_text(170, PIE + 16u, m_error == -2 ? T("ESTA TRANSMITIENDO", "TRANSMITTING NOW") : T("LA RADIO NO LO ADMITE", "REFUSED BY THE RADIO"), 2, IC_COL_WARN);
    m_paso = 99u;
    return 1;
}

int Men_Pantalla(uint32_t on, uint32_t *shown, uint32_t *repinta)
{
    frecuencia(on);
    if (on && m_elegir && !Men_Abierto())
        Men_Abre(MP_IDIOMA);
    if (m_on && (!Men_Abierto() || !on || !ic_input_grabbed())) {
        Men_Cierra();
        ic_input_grab(0);
        m_on = 0;
        ic_overlay_show(0);
        *shown = 0;
        *repinta = 1;
        return 0;
    }
    if (!on || !Men_Abierto())
        return 0;
    if (!m_on) {
        ic_input_grab(1);
        m_on = 1;
        m_lista = 0;
    }
    if (m_refresca) {
        m_refresca = 0;
        m_apertura++;
    }
    if (m_vista != m_apertura) {
        m_vista = m_apertura;
        m_lista = 0;
    }
    if (!m_lista && ic_text_pending())       /* los rotulos de lo anterior saldrian encima */
        return 1;
    if (!m_lista) {
        if (*shown)
            ic_overlay_show(0);
        *shown = 0;
        m_lista = 1;
        if (tec_abierto) Tec_Dibuja(1); else dibuja(1);
    } else if ((tec_abierto ? Tec_Dibuja(0) : dibuja(0)) && !*shown) {
        ic_overlay_window(0, 272);
        ic_overlay_show(1);
        *shown = 1;
    }
    return 1;
}

/* que boton de una rejilla de tres columnas */
static uint32_t rejilla(uint32_t x, uint32_t y, uint32_t alto)
{
    return x < 8u || y < 28u ? 99u : (y - 28u) / alto * 3u + ((x - 8u) / 157u > 2u ? 2u : (x - 8u) / 157u);
}

int Men_Toca(uint32_t x, uint32_t y)
{
    const Men_Banda *b;
    const char *t, *v, *const *nom;
    const uint32_t p = men_pag;
    if (tec_abierto) {
        const int r = Tec_Toca(x, y);
        if (p != MP_CALL && p != MP_GRID)
            return r == TEC_NADA ? MEN_NADA : MEN_TEC + r;
        if (r == TEC_VOLVER) {
            Men_Cierra();
        } else if (r == TEC_OK && p == MP_CALL && Dat_Indicativo(kb)) {
            strcpy(mi_call, kb);
            m_guarda = 1;
            if (men_app.pide >= 2u && !mi_grid[0])
                Men_Abre(MP_GRID);
            else
                Men_Cierra();
            return MEN_DATOS;
        } else if (r == TEC_OK && p == MP_GRID && Dat_Locator(kb)) {
            strcpy(mi_grid, kb);
            m_guarda = 1;
            Men_Cierra();
            return MEN_DATOS;
        }
        return MEN_NADA;
    }
    if (p >= MP_PROPIA)
        return men_propia ? men_propia->toca(p, x, y) : MEN_NADA;
    if (p == MP_AYUDA) {
        const int r = Ay_Toca(x, y);
        if (r == AY_SALE) Men_Abre(MP_MENU); else if (r == AY_PINTA) Men_Repinta();
        return MEN_NADA;
    }
    if (p == MP_IDIOMA && men_app.vista && !m_elegir && y >= 90u && y < 214u) {
        if (y < 152u) mi_grande = x >= 240u; else mi_verde = x >= 240u;
        m_guarda = 1;
        Men_Repinta();
        return MEN_NADA;
    }
    if (p == MP_IDIOMA) {
        if (y >= (men_app.vista && !m_elegir ? 28u : 70u) && y < 170u) {
            idioma = x < 240u;
            m_elegir = 0;
            m_guarda = 1;
            Men_Cierra();
            return MEN_DATOS;
        }
        if (y >= PIE && x < 160u && !m_elegir)
            Men_Abre(MP_MENU);
        return MEN_NADA;
    }
    if (y >= PIE) {
        if (x < 160u) {
            Men_Exit();
        } else if (p == MP_BANDAS && !m_error) {
            mi_sola = !mi_sola;
            m_guarda = 1;
            Men_Repinta();
        } else if (p == MP_MENU && x >= 320u) {
            Men_Cierra();
            return MEN_APAGA;
        }
        return MEN_NADA;
    }
    if (p == MP_MENU && y >= 28u) {
        const uint32_t i = (y - 28u) / 62u * 2u + (x >= 240u);
        static const uint8_t a[5] = { MP_BANDAS, MP_CALL, MP_AYUDA, MP_GRID, MP_IDIOMA };
        if (i > 5u || !casilla(i, &t, &v))
            return MEN_NADA;
        if (i < 5u && !(i == 3u && men_app.pide < 2u)) {
            Men_Abre(a[i]);
            return MEN_NADA;
        }
        Men_Cierra();
        return i == 3u ? MEN_EXTRA2 : MEN_EXTRA;
    }
    if (p == MP_BANDAS) {
        const uint32_t i = rejilla(x, y, alto_banda());
        if (i >= Men_Bandas(&b))
            return MEN_NADA;
        int r = ic_radio_mode(b[i].modo, 0);             /* antes que la frecuencia: en CW la radio mueve el dial */
        if (!r)
            r = ic_radio_tune(b[i].hz);
        ic_log_u32("menu.banda", (uint32_t)r);
        if (!r) {
            Men_Cierra();
        } else {
            Men_Abre(MP_BANDAS);
            m_error = r;
        }
    } else if (p == MP_MODOS) {
        const uint32_t i = rejilla(x, y, 38);
        if (i < Men_Modos(&nom)) {
            Men_Bandas(&b);
            f_antes = b;
            f_pide = 150;
            men_valor = i;
            Men_Cierra();
            return MEN_MODO;
        }
    }
    return MEN_NADA;
}

void Men_Exit(void)
{
    const uint32_t p = men_pag;
    if (p >= MP_PROPIA && men_propia) {
        men_propia->atras(p);
        return;
    }
    if (p == MP_AYUDA && Ay_Atras() == AY_PINTA) {
        Men_Repinta();
        return;
    }
    if (p == MP_BANDAS || p == MP_AYUDA || (p == MP_IDIOMA && !m_elegir))
        Men_Abre(MP_MENU);
    else if (p != MP_IDIOMA)
        Men_Cierra();
}

/* ---- la zona de la app ---- */
volatile uint32_t vis_top = 152, vis_y = 155, vis_filas = 5;
static uint32_t vis_hz, vis_min;

int Vis_Cambia(uint32_t normal)
{
    const uint32_t g = mi_grande && !normal;
    if (g == !vis_top)
        return 0;
    vis_top = g ? 0u : 152u;
    vis_y = g ? 20u : 155u;
    vis_filas = g ? VIS_MAX : 5u;
    return 1;
}

void Vis_Marco(void)
{
    ic_gfx_fill(0, vis_top, 480, 272u - vis_top, IC_COL_BG);
    ic_gfx_fill(0, vis_top ? vis_top : 18u, 480, 1, IC_COL_FRAME);
    vis_hz = 0;
}

void Vis_Ensena(void)
{
    ic_overlay_window(vis_top, 272u - vis_top);
    ic_overlay_show(1);
}

int Vis_Cabeza(void)
{
    struct ic_clock t;
    char b[16], *p;
    if (vis_top)
        return 0;
    const uint32_t hz = ic_frequency_hz();
    ic_clock(&t);
    if (hz == vis_hz && t.min == vis_min)
        return 0;
    vis_hz = hz;
    vis_min = t.min;
    khz(b, hz / 1000u * 1000u);
    p = b + strlen(b) - 1u;                              /* "14074." y las tres ultimas cifras */
    *p++ = (char)('0' + hz / 100u % 10u);
    *p++ = (char)('0' + hz / 10u % 10u);
    strcpy(p, " kHz");
    ic_gfx_fill(0, 0, 480, 18, IC_COL_BG);
    ic_gfx_text(4, 1, b, 2, Col(IC_COL_TEXT));
    p = b;
    *p++ = (char)('0' + t.hour / 10u); *p++ = (char)('0' + t.hour % 10u); *p++ = ':';
    *p++ = (char)('0' + t.min / 10u); *p++ = (char)('0' + t.min % 10u); *p = 0;
    ic_gfx_text(416, 1, b, 2, Col(IC_COL_TEXT_SUB));
    return 1;
}

/* solo mientras el dedo esta puesto: asi el dial y las teclas siguen siendo de la radio */
void Vis_Dedo(uint32_t abajo)
{
    static uint32_t mio;
    if (abajo && !vis_top && !Men_Abierto()) {
        ic_input_grab(1);
        mio = 1;
    } else if (mio && !abajo) {
        mio = 0;
        if (!Men_Abierto() && !m_on)
            ic_input_grab(0);
    }
}

int Vis_Toca(uint32_t y)
{
    if (vis_top || y >= 19u)
        return 0;
    mi_grande = 0;
    m_guarda = 1;
    return 1;
}

/* ---- la fila de abajo ---- */
void Bar_Dibuja(const char *modo, const char *tx, uint32_t sale, int up, int down)
{
    const uint32_t y = BAR_Y, h = BAR_H;
    ic_gfx_fill(0, y - 3u, 480, 272u - (y - 3u), IC_COL_BG);   /* el borde de un boton encendido sobresale 3 puntos */
    if (modo)
        ic_ui_button(4, y, 104, h, IC_BTN_DARK, IC_STATE_NORMAL, modo, 0);
    if (tx)
        ic_ui_button(286, y, 56, h, IC_BTN_DARK, sale ? IC_STATE_ON_ORANGE : IC_STATE_NORMAL, tx, 0);
    if (up >= 0) {
        ic_ui_button(346, y, 32, h, IC_BTN_DARK, up ? IC_STATE_NORMAL : IC_STATE_OFF, 0, 0);
        ic_gfx_tri(355, (int)y + 18, 369, (int)y + 18, 362, (int)y + 8, up ? IC_COL_TEXT : IC_COL_TEXT_OFF);
    }
    if (down >= 0) {
        ic_ui_button(380, y, 32, h, IC_BTN_DARK, down ? IC_STATE_NORMAL : IC_STATE_OFF, 0, 0);
        ic_gfx_tri(389, (int)y + 8, 403, (int)y + 8, 396, (int)y + 18, down ? IC_COL_TEXT : IC_COL_TEXT_OFF);
    }
    ic_ui_button(414, y, 62, h, IC_BTN_DARK, IC_STATE_NORMAL, "MENU", 0);
}

void Bar_Estado(const char *t, uint32_t color)
{
    ic_gfx_fill(BAR_EX, BAR_Y, BAR_EW, BAR_H, IC_COL_BG);
    ic_gfx_text(BAR_EX, BAR_Y + 7u, t, 2, Col(color));
}

int Bar_Toca(uint32_t x, uint32_t y)
{
    if (y < BAR_Y - 4u)
        return BAR_NADA;
    return x < 110u ? BAR_MODO : x < 284u ? BAR_ESTADO : x < 344u ? BAR_TX : x < 379u ? BAR_UP : x < 413u ? BAR_DOWN : BAR_MENU;
}
