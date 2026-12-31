/* FT8 module display and input, MIT.
 * Nothing is shown until FT8 is started from the radio's mode list (tap the
 * mode at the top left): while that list is open, an [FT8] button is drawn in
 * its empty top-right place; tapping it starts FT8 (and loads the preset of
 * the `preset` setting, as MENU > PRESET does), tapping it again stops it.
 * One overlay buffer for the whole screen. Band mode shows rows 150..261 over
 * the radio's main screen (transparent background, input not grabbed); a touch
 * on the band opens the panel: opaque, full screen, keys and touches grabbed
 * (not while the radio shows a menu of its own there: radio_busy).
 * In the panel a tap on a line selects it, a second tap works it (a CQ: answer
 * it; a station calling us: pick it), [CLOSE] or EXIT closes, [STOP TX]
 * stops the transmission, [MENU] opens the menu (band, callsign, grid,
 * language, settings, help). Only the worker thread draws (ft8_ui_draw); the
 * touch and key handlers change the state and ask for a redraw. */
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "../../comun/letra2_usa.h"
#include "ft8_shared.h"
#include "../../comun/datos.h"

/* the band: a header line and BAND_ROWS decode lines of 16, its bottom at row 262. With 6 rows it
 * covers only the empty lower part of the radio's main screen; with more (the build setting
 * band_rows, up to 12) it grows upwards over the radio's meter and frequency. */
#define BAND_ROWS ((uint32_t)IC_CFG_BAND_ROWS)
/* 4 more lines at the bottom: the font's size 14 reaches below its 16-pixel row, and the last row was cut
 * (seen on the radio 2026-12-03) */
#define BAND_H (16u * (BAND_ROWS + 1u) + 4u)
#define BAND_TOP (266u - BAND_H)
#define BAND_FREE_TOP 150u               /* from here down the radio's main screen is empty */
#define LIST_Y list_y
#define LIST_N list_n
#define BTN_Y btn_y
/* the plain layer's places; the colour layer's (the radio's title bar and
 * 43-pixel buttons) are set in ft8_ui_open */
static uint32_t list_y = 16u, list_n = 12u, btn_y = 232u, set_y = 20u;
#define GREEN 0xFF40FF40u

static volatile uint32_t panel, dirty = 1, selected = 0xFFu, ok, launched;
/* a receive-only build (qso and tx_test off, the default): the panel's CQ and STOP TX buttons are
 * shown as off (the plain form: not at all) and do nothing, and a second tap on a line or MULTI
 * works no station: nothing of the transmit side is asked for, and no log line says so */
#define TX_BUILD (IC_CFG_QSO || IC_CFG_TX_TEST)
static volatile uint32_t radio_busy;            /* the radio shows something under the band (on_flip) */
static uint32_t colour;                          /* the colour layer */
static uint32_t list_shown;                     /* the mode list was open at the last draw */
static volatile uint32_t panel_first;           /* the panel's list: the first decode shown (MULTI dial) */

/* the empty place at the right of the mode list's first row (480 x 272): the IC-705's; the IC-7300's
 * list (3 columns, its return button at x 390-466, y 220-262) has it above
 * the return button. The IC-7300 is told by having no DV (the SDK names no model). */
#define SLOT_X0 392u
#define SLOT_X1 470u
#define SLOT_Y0 166u
#define SLOT_Y1 208u
#define R73_X 390u                   /* the IC-7300: the return button, and the place above it */
#define R73_W 77u
#define R73_RET_Y 220u
#define R73_Y 171u
#define R73_H 43u
#define R73_FACE 400u                /* a face column of the return button without the arrow */
static int r7300(void) { return !ic_has("dv.read"); }

int ft8_ui_launched(void) { return (int)launched; }
static uint32_t touching, press_in_band, long_done;

int ft8_ui_open(void)
{
    ok = (uint32_t)ic_overlay_open(0, 272);
    if (ok) {
        ic_overlay_color(GREEN);
        ic_overlay_window(BAND_TOP, BAND_H);
        colour = ic_gfx_colors() == 256;
        if (colour) {
            list_y = 24u;
            list_n = 11u;
            btn_y = 226u;
            set_y = 24u;
        }
        ic_log_u32("ft8.colour", colour);
    }
    return (int)ok;
}

void ft8_ui_dirty(void) { dirty = 1; }

/* worker: the list is another one now. The cursor row is a line number: left where it was it would
 * mark, and a second tap would work, whatever station the new slot has on that line. */
/* the first tap on a line keeps the list as it is for 6 s: the second one must find it in its place (in FT2 there is a new
 * list every 3.75 s) */
static volatile uint32_t tapped;
int ft8_ui_hold(uint32_t now)
{
    static uint32_t since, on;
    if (tapped) {
        tapped = 0;
        since = now;
        on = 1;
    }
    if (on && (now - since > 48000u || selected == 0xFFu || !panel))
        on = 0;
    return (int)on;
}

void ft8_ui_new_slot(void)
{
    selected = 0xFFu;
    dirty = 1;
}

/* worker: countries came from the card after the list was shown. They are written into the picture
 * as it is (their places are empty), in a pass of their own: the rows are not drawn again. */
static uint32_t country_req, country_only;

void ft8_ui_countries(void)
{
    country_req = 1;
}

static char *put_u(char *p, uint32_t v, int width)
{
    char t[10];
    int n = 0;
    do { t[n++] = (char)('0' + v % 10u); v /= 10u; } while (v && n < 10);
    while (n < width) t[n++] = ' ';
    while (n) *p++ = t[--n];
    *p = 0;
    return p;
}

static char *put_s(char *p, int32_t v, int width)       /* signed, sign always shown */
{
    char t[12];
    int n = 0;
    uint32_t a = (uint32_t)(v < 0 ? -v : v);
    do { t[n++] = (char)('0' + a % 10u); a /= 10u; } while (a && n < 10);
    t[n++] = v < 0 ? '-' : '+';
    while (n < width) t[n++] = ' ';
    while (n) *p++ = t[--n];
    *p = 0;
    return p;
}

static char *put_2(char *p, uint32_t v)
{
    *p++ = (char)('0' + v / 10u % 10u);
    *p++ = (char)('0' + v % 10u);
    *p = 0;
    return p;
}

static char *put_time(char *p, const struct ic_clock *t)
{
    p = put_2(p, t->hour); *p++ = ':';
    p = put_2(p, t->min); *p++ = ':';
    return put_2(p, t->sec);
}

static void line_text(char *out, const struct ft8_decode *d)
{
    char *p = put_u(out, d->hz, 4);
    *p++ = ' ';
    p = put_s(p, d->snr, 3);
    *p++ = ' ';
    strncpy(p, d->text, 30);
    p[30] = 0;
}

static void header(char *line, const struct ft8_slot *s)
{
    char *p = line;
    if (!s->valid) {
        stpcpy(stpcpy(p, ft8_mode_name(ft8_mode())), T("  RECIBIENDO...", "  RECEIVING..."));      /* until the first slot is decoded */
        return;
    }
    p = stpcpy(p, ft8_mode_name((int)s->mode));
    *p++ = ' ';
    p = put_time(p, &s->start);
    /* el ajuste de hora en uso (sync.c), o que el reloj va demasiado mal para ajustarlo. La radio dibuja 31 letras como
     * mucho: con el ajuste a la vista sobra "DEC", y con SET CLOCK, tambien la cuenta */
    const int32_t j = ft8_time_adj_ms(), aj = (j + (j < 0 ? -50 : 50)) / 100;
    const int lejos = ft8_time_far(), corta = lejos || aj;
    if (!lejos)
        p = put_u(stpcpy(p, corta ? " " : "  "), s->n, 1);
    if (!corta)
        p = stpcpy(p, " DEC ");
    if (s->n) {                                  /* the signals' median lateness, seconds */
        int32_t t = (s->dt_ms + (s->dt_ms < 0 ? -50 : 50)) / 100, a = t < 0 ? -t : t;
        p = stpcpy(p, t < 0 ? " DT-" : " DT+");
        p = put_u(p, (uint32_t)a / 10u, 1);
        *p++ = '.';
        p = put_u(p, (uint32_t)a % 10u, 1);
    }
    if (lejos) {
        stpcpy(p, T(" PON HORA", " SET CLOCK"));
    } else if (aj) {
        const int32_t a = aj < 0 ? -aj : aj;
        p = stpcpy(p, aj < 0 ? " ADJ-" : " ADJ+");
        p = put_u(p, (uint32_t)a / 10u, 1);
        *p++ = '.';
        put_u(p, (uint32_t)a % 10u, 1);
    }
}

/* the operating frequency as the radio writes it: "7.074.00" (MHz . kHz . 10 Hz) */
static void freq_text(char *out, uint32_t hz)
{
    char *p = put_u(out, hz / 1000000u, 1);
    *p++ = '.';
    uint32_t k = hz / 1000u % 1000u, t = hz / 10u % 100u;
    *p++ = (char)('0' + k / 100u);
    *p++ = (char)('0' + k / 10u % 10u);
    *p++ = (char)('0' + k % 10u);
    *p++ = '.';
    *p++ = (char)('0' + t / 10u);
    *p++ = (char)('0' + t % 10u);
    *p = 0;
}

/* a band taller than the free part hides the radio's frequency: it is written in the band's header */
static uint32_t band_freq;                       /* the frequency shown there (10 Hz steps), 0 = not shown */
static uint32_t head_only;                       /* this draw: the frequency alone (nothing else changed) */
#define HEAD_FREQ_X 360u                         /* the frequency's place in the header: from here to the right */

/* the entry of C:\IC-705\FT8FREQ.TXT the dial is on (freq.c): its name in the header, right-aligned
 * (left of the frequency when that is shown); with the listed mode added when FT8 / FT4 is the other */
static int freq_idx = -2;                        /* -2: not looked yet, -1: the dial is on no entry */
static const struct ft8_freq *freq_e;

static int freq_label(char *out)
{
    const struct ft8_freq *e = freq_e;
    if (!e) {
        *out = 0;
        return 0;
    }
    char *p = stpcpy(out, e->name);
    if ((int)e->mode != ft8_mode() && ft8_freq_tiene(ft8_mode()))
        stpcpy(stpcpy(stpcpy(p, " ("), ft8_mode_name(e->mode)), ")");
    return 1;
}

/* The band's rows when the slot has more lines than rows (the user's choice, 2026-12-04): the CQ
 * lines first (those to us before them), then the others, each group as the slot has them (by audio frequency, ft8.c); the
 * first BAND_ROWS of that order. With more CQ lines than rows, those of the lowest frequencies.
 * The panel's list is the whole slot as it is. band_row[k] = the slot's line in the band's row k. */
static uint8_t band_row[12];

/* lo que se ensena (MENU, VER): todo, solo CQ, o solo los CQ de quien no se ha trabajado en esta banda y modo. Lo que es para
 * nosotros sale siempre. vis[]: las lineas del turno que se ven, en orden */
enum { V_TODO, V_CQ, V_NUEVOS, V_CUANTOS };
static volatile uint32_t ver;
static uint8_t vis[FT8_MAX_DECODES];
static volatile uint32_t nvis;

static const char *ver_nombre(void)
{
    return ver == V_CQ ? T("SOLO CQ", "CQ ONLY") : ver == V_NUEVOS ? T("CQ NUEVOS", "NEW CQ") : T("TODO", "ALL");
}

static int para_mi(const char *t)
{
    const size_t n = strlen(ft8_cfg.mycall);
    const char *const z = strchr(t, ';');
    if (z && n && !strncmp(z + 2, ft8_cfg.mycall, n) && z[n + 2u] == ' ')       /* A RR73; EA2OY <FOX> -08 */
        return 1;
    if (*t == '<')                                /* our call as a hash: "<JA9TEST> ..." */
        t++;
    return n && !strncmp(t, ft8_cfg.mycall, n) && (t[n] == ' ' || t[n] == '>');
}

static uint32_t trabajado(const struct ft8_decode *d)
{
    char call[12];
    return Tr_Emisor(d->text, call) ? Tr_Mira(call, Tr_Banda(ic_frequency_hz()), (uint32_t)ft8_mode()) : 0u;
}

static int vigilado(const struct ft8_decode *d)
{
    char call[12];
    return Tr_Emisor(d->text, call) ? Vi_Mira(call) : 0;
}

static int pais_nuevo(const struct ft8_decode *d)
{
    return d->ent != 0xFFFFu && ft8_log_paises_ok() && !Tr_PaisVisto(d->ent);
}

static void vista(const struct ft8_slot *s)
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < s->n && i < FT8_MAX_DECODES; i++) {
        const struct ft8_decode *const d = &s->d[i];
        const int cq = !strncmp(d->text, "CQ ", 3);
        const int vi = vigilado(d);
        if (vi < 0 && !para_mi(d->text))
            continue;
        if (ver == V_TODO || vi > 0 || para_mi(d->text) || (cq && (ver == V_CQ || !(trabajado(d) & TR_IGUAL))))
            vis[n++] = (uint8_t)i;
    }
    nvis = n;
}
static uint32_t band_n;

static void band_pick(const struct ft8_slot *s)
{
    uint32_t n = 0;
    uint8_t orden[FT8_MAX_DECODES];                /* para mi, vigilados, CQ nuevos, los demas CQ, el resto */
    for (uint32_t k = 0; k < nvis; k++) {
        const struct ft8_decode *const d = &s->d[vis[k]];
        orden[k] = para_mi(d->text) ? 0 : vigilado(d) > 0 ? 1 : strncmp(d->text, "CQ ", 3) ? 4 : trabajado(d) & TR_IGUAL ? 3 : 2;
    }
    for (uint32_t o = 0; o < 5u; o++)
        for (uint32_t k = 0; k < nvis && n < BAND_ROWS && n < sizeof band_row; k++)
            if (orden[k] == o)
                band_row[n++] = vis[k];
    band_n = n;
}

static void draw_band_plain(void)
{
    char line[48];
    const struct ft8_slot *s = ft8_last_slot();
    ic_overlay_background(0x00000000u);          /* transparent */
    ic_overlay_paint(0, BAND_TOP, 480, BAND_H, 0);
    header(line, s);
    ic_overlay_print(4, BAND_TOP, line, 2, 1);
    if (freq_label(line))
        ic_overlay_print(476u - 12u * (uint32_t)strlen(line), BAND_TOP, line, 2, 1);
    band_pick(s);
    for (uint32_t k = 0; k < band_n; k++) {
        line_text(line, &s->d[band_row[k]]);
        ic_overlay_print(4, BAND_TOP + (k + 1u) * 16u, line, 2, 1);
    }
    ic_overlay_window(BAND_TOP, BAND_H);
}

static void button(uint32_t x, uint32_t w, const char *label)
{
    ic_overlay_paint(x, BTN_Y, w, 36, 1);
    ic_overlay_print(x + (w - 12u * (uint32_t)strlen(label)) / 2u, BTN_Y + 10u, label, 2, 0);
}

static void draw_panel_plain(void)
{
    char line[48];
    const struct ft8_slot *s = ft8_last_slot();
    ic_overlay_background(0xFF000000u);          /* opaque black: hides the radio's screen */
    ic_overlay_clear();
    ic_overlay_paint(0, 0, 480, 16, 1);           /* header bar */
    header(line, s);
    ic_overlay_print(4, 0, line, 2, 0);
    if (freq_label(line))
        ic_overlay_print(476u - 12u * (uint32_t)strlen(line), 0, line, 2, 0);
    for (uint32_t k = panel_first; k < nvis && k < panel_first + LIST_N; k++) {
        const uint32_t i = vis[k], y = LIST_Y + (k - panel_first) * 16u;
        line_text(line, &s->d[i]);
        if (i == selected) {
            ic_overlay_paint(0, y, 480, 16, 1);
            ic_overlay_print(4, y, line, 2, 0);
        } else {
            ic_overlay_print(4, y, line, 2, 1);
        }
    }
    /* status: QSO stage, then what is being sent or queued (at most 79
     * characters: 80 small characters fit the width) */
    char status[96], *p = status;
    ft8_qso_status(p);                            /* at most 30 characters */
    p += strlen(p);
    if (!ft8_tx_enabled()) {
        stpcpy(p, "  (TX OFF)");
    } else if (*ft8_tx_text()) {
        p = stpcpy(p, ft8_tx_active() ? "  SENDING: " : "  NEXT: ");
        const char *t = ft8_tx_text();
        for (int i = 0; i < 39 && t[i]; i++)     /* bounded copy; strncpy would pad to the end */
            *p++ = t[i];
        *p = 0;
    }
    ic_overlay_print(4, LIST_Y + LIST_N * 16u + 4u, status, 1, 1);
    button(4, 84, "CLOSE");
    button(92, 84, ft8_mode_name(ft8_mode()));
    if (TX_BUILD) {
        button(180, 92, ft8_qso_running() ? "CQ OFF" : "CQ");
        button(276, 104, "STOP TX");
    }
    button(384, 92, "SET");
    ic_overlay_window(0, 272);
}

/* ---- the settings page and its keyboard ---- */
#define SET_Y set_y                      /* first item row */
#define SET_ROW 28u
#define SET_N 7u
static uint32_t set_pag;
static const uint8_t set_item[3][SET_N] = { { 0, 1, 2, 9, 8, 7, 6 }, { 10, 3, 11, 12, 4, 5, 18 }, { 13, 14, 15, 16, 17, 0xFF, 0xFF } };     /* la radio, transmitir, responder solo */
#define SET_MINUS_X 336u
#define SET_PLUS_X 408u
#define SET_BTN_W 64u

static volatile uint32_t page;           /* 0 panel, 1 settings, 2 keyboard, 3 menu, 4 bands, 5 help, 6 language */
/* EA2OY: la primera vez que se abre, y al elegir otro modo, la radio va a la frecuencia de ese modo mas cercana. Una
 * vez: despues el dial es de quien lo mueva */
static uint32_t fr_modo = 99, fr_pide;
static void frecuencia_sola(void)
{
    const struct ft8_freq *e, *m = 0;
    const uint32_t dial = ic_frequency_hz();
    uint32_t mejor = ~0u;
    if ((uint32_t)ft8_mode() != fr_modo) {
        fr_modo = (uint32_t)ft8_mode();
        fr_pide = 150;
    }
    if (!fr_pide || !dial || ft8_lang_ask)
        return;
    fr_pide--;
    for (uint32_t i = 0; mi_sola && (e = ft8_freq_of((int)fr_modo, i)); i++) {
        const uint32_t d = Fr_Lejos(dial, e->hz);
        if (d < mejor) {
            mejor = d;
            m = e;
        }
    }
    if (m && mejor > FT8_FREQ_NEAR && (ic_radio_mode(1, 0) || ic_radio_tune(m->hz)))
        return;                                   /* busy: again at the next tick */
    if (m && mejor > FT8_FREQ_NEAR)
        ic_log_u32("ft8.sola", m->hz);
    if (m || !mi_sola)
        fr_pide = 0;
}
static int band_err;                     /* the radio did not take the band: ic_radio_tune's answer */
static uint32_t kb_item;
static uint32_t kb_ask;                  /* the keyboard was opened by ask_call (1) or from the menu (2): OK saves; both ways lead to the panel or the menu */
#define KB_BACK (kb_ask == 1u ? 0u : kb_ask ? 3u : 1u)
static char kb_text[12];
static const char *const kb_rows[4] = { "1234567890", "QWERTYUIOP", "ASDFGHJKL/", "ZXCVBNM" };
#define KB_Y 64u
#define KB_KEY 44u
#define KB_H 36u

static void small_button(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *label)
{
    ic_overlay_paint(x, y, w, h, 1);
    ic_overlay_print(x + (w - 12u * (uint32_t)strlen(label)) / 2u, y + (h - 14u) / 2u, label, 2, 0);
}

static void draw_settings_plain(void)
{
    char v[16];
    ic_overlay_background(0xFF000000u);
    ic_overlay_clear();
    ic_overlay_paint(0, 0, 480, 16, 1);
    ic_overlay_print(4, 0, ft8_cfg_busy() ? APP_N " SETTINGS  SAVING..." : APP_N " SETTINGS", 2, 0);
    for (uint32_t k = 0; k < SET_N && set_item[set_pag][k] != 0xFF; k++) {
        const int i = set_item[set_pag][k];
        uint32_t y = SET_Y + k * SET_ROW;
        ic_overlay_print(4, y + 3u, ft8_cfg_label(i), 2, 1);
        ft8_cfg_value(i, v);
        if (ft8_cfg_is_text(i)) {
            ic_overlay_paint(200, y, 272, SET_ROW - 2u, 1);      /* the value is the button */
            ic_overlay_print(206, y + 3u, v, 2, 0);
        } else {
            ic_overlay_print(200, y + 3u, v, 2, 1);
            small_button(SET_MINUS_X, y, SET_BTN_W, SET_ROW - 2u, "-");
            small_button(SET_PLUS_X, y, SET_BTN_W, SET_ROW - 2u, "+");
        }
    }
    button(4, 112, "BACK");
    button(122, 112, "MORE");
    button(240, 112, "SAVE");
    button(358, 118, "DEFAULT");
    ic_overlay_window(0, 272);
}

static void draw_keyboard_plain(void)
{
    char t[2] = { 0, 0 };
    ic_overlay_background(0xFF000000u);
    ic_overlay_clear();
    ic_overlay_paint(0, 0, 480, 16, 1);
    ic_overlay_print(4, 0, ft8_cfg_label((int)kb_item), 2, 0);
    ic_overlay_print(8, 28, kb_text, 2, 1);
    ic_overlay_paint(8 + 12u * (uint32_t)strlen(kb_text), 44, 10, 2, 1);   /* the cursor */
    for (uint32_t r = 0; r < 4; r++)
        for (uint32_t k = 0; kb_rows[r][k]; k++) {
            t[0] = kb_rows[r][k];
            small_button(4 + k * (KB_KEY + 2u), KB_Y + r * (KB_H + 4u), KB_KEY, KB_H, t);
        }
    small_button(4 + 7u * (KB_KEY + 2u), KB_Y + 3u * (KB_H + 4u), 3u * KB_KEY + 4u, KB_H, "DEL");
    button(4, 144, "CANCEL");
    button(332, 144, "OK");
    ic_overlay_window(0, 272);
}

/* ---- the colour layer: the radio's parts and its own font. The radio's font is queued and drawn at the
 * display's next frames; a page is drawn again only when nothing is queued,
 * and a page with more strings than fit the queue is drawn in passes (the
 * shapes in the first, the rest of the text in the next ones). ---- */
#define TQ 28u                                  /* strings queued in one pass (the SDK queues 32) */
static uint32_t pass, nt, more;
static uint32_t ft8_draws;                      /* passes drawn so far (the emulator test: nothing is drawn without a reason) */

static uint32_t is_country;                     /* the string being queued is a row's country */

static int shapes(void) { return pass == 0 && !country_only; }

static void txt(int x, int y, const char *s, int size, uint32_t argb, int align)
{
    if (country_only && !is_country)
        return;                                 /* a pass that adds the countries: nothing else */
    uint32_t i = nt++;
    if (s && *s && i >= pass * TQ && i < (pass + 1u) * TQ)
        ic_text(x, y, s, size, size == 14 ? Col(argb) : argb, align);      /* 18: the buttons' names */
}

/* a button with its name (18) and an optional value under it (14) */
static void cbutton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, int style, int state,
                    const char *name, const char *value)
{
    if (shapes())
        ic_ui_button(x, y, w, h, style, state, 0, 0);
    uint32_t th = value ? 40u : 18u, ty = y + (h - th) / 2u;
    txt((int)(x + w / 2u), (int)ty, name, 18, state == IC_STATE_OFF ? IC_COL_TEXT_OFF : IC_COL_TEXT, IC_TEXT_CENTRE);
    txt((int)(x + w / 2u), (int)ty + 26, value, 14, IC_COL_TEXT_VALUE, IC_TEXT_CENTRE);
}

/* a message to us orange; a station worked on this band and mode grey; one from a new country yellow; a CQ light blue, the
 * rest white; black on the cursor row */
static uint32_t msg_colour(const struct ft8_decode *d, int sel)
{
    if (sel)
        return IC_COL_TEXT_ON_LIGHT;
    if (para_mi(d->text))
        return IC_COL_ORANGE;
    if (vigilado(d) > 0)
        return 0xFFFF7AE0u;                      /* rosa: vigilado (FT8VIG.TXT) */
    if (trabajado(d) & TR_IGUAL)
        return IC_COL_TEXT_SUB;
    if (pais_nuevo(d))
        return IC_COL_WARN;
    return strncmp(d->text, "CQ ", 3) ? IC_COL_TEXT : IC_COL_SELECT;
}

/* one decode in a 16-pixel row: Hz and SNR right-aligned, then the message; a CQ's country at the right.
 * The radio's font of size 14 draws its capitals in lines 4..15 of the box whose top is given (measured
 * in the emulator's picture): with the box at y + 1 the letters' last line lay under the row, outside
 * the cursor row's colour (black on black) and on the line under the list. Box top y - 2: lines 2..13. */
static void decode_row(uint32_t y, const struct ft8_decode *d, int sel, int right)
{
    char a[8], b[8];
    int ty = (int)y - 2;
    put_u(a, d->hz, 1);
    put_s(b, d->snr, 1);
    uint32_t sub = sel ? IC_COL_TEXT_ON_LIGHT : IC_COL_TEXT_SUB;
    txt(44, ty, a, 14, sub, IC_TEXT_RIGHT);
    txt(84, ty, b, 14, sub, IC_TEXT_RIGHT);
    const char *const dos = strchr(d->text, ';');     /* an expedition's double message, longer than a string of the radio's font: in two */
    if (dos) {
        char t[20];
        const uint32_t n = (uint32_t)(dos - d->text) + 1u;
        strncpy(t, d->text, sizeof t - 1u);
        t[n < sizeof t ? n : sizeof t - 1u] = 0;
        txt(96, ty, t, 14, msg_colour(d, sel), IC_TEXT_LEFT);
        txt(232, ty, dos + 2, 14, msg_colour(d, sel), IC_TEXT_LEFT);
    } else {
        txt(96, ty, d->text, 14, msg_colour(d, sel), IC_TEXT_LEFT);
    }
    if (d->km >= 0 && !dos && strlen(d->text) <= 19u) {     /* <OL900JAR> UR5EDX KN78: no room for the distance at all */
        char km[16];
        stpcpy(put_u(km, (uint32_t)d->km, 1), strlen(d->text) > 16u ? "" : " km");      /* a long message leaves no room for the unit */
        txt(326, ty, km, 14, sub, IC_TEXT_RIGHT);
    }
    /* the flag: 16 x 11 at the row's right end in a frame of 1, the country
     * name right-aligned left of it. Drawn in the first pass and in the pass that adds the countries
     * (the picture is drawn at once; the names are queued text) */
    const uint8_t *px = d->flag ? ft8_flag_pixels(d->flag) : 0;
    const uint32_t *pal = ft8_flag_palette();
    if (px && pal) {
        if (pass == 0u) {
            /* drawn here, a run of one colour at a time, with the SDK's fill: no SDK call of its own,
             * so the resident part (and the radio's DAT) stays as it is */
            uint32_t x0 = (uint32_t)right - 16u;
            ic_gfx_frame(x0 - 1u, y + 1u, 18, 13, 0, IC_COL_FRAME);
            for (uint32_t r = 0; r < 11u; r++)
                for (uint32_t c = 0, run = 0; c < 16u; c++) {
                    uint32_t k = r * 16u + c, v = px[k >> 1] >> (k & 1u ? 4 : 0) & 0xFu;
                    uint32_t next = c + 1u < 16u ? px[(k + 1u) >> 1] >> ((k + 1u) & 1u ? 4 : 0) & 0xFu : 16u;
                    run++;
                    if (next != v) {
                        ic_gfx_fill(x0 + c + 1u - run, y + 2u + r, run, 1, pal[v]);
                        run = 0;
                    }
                }
        }
        right -= 22;
    }
    is_country = 1;
    char pais[20], *const q = pais + (pais_nuevo(d) ? 1 : 0);     /* "*" in front: a new country, also without the colours */
    pais[0] = '*';
    strncpy(q, d->country, 16);                   /* what fits at the right of the distance */
    q[16] = 0;
    txt(right, ty, d->country[0] && !dos ? pais : "", 14, sel || q == pais ? sub : IC_COL_WARN, IC_TEXT_RIGHT);
    is_country = 0;
}

/* a contact just written to the card (or not): 8 s on the band and in the panel */
static char aviso[32];
static uint32_t aviso_mal;
static volatile uint32_t aviso_t;                 /* ui ticks left, 1600 a second */

void ft8_ui_logged(const char *call, int bien)
{
    stpcpy(stpcpy(aviso, bien ? T("GUARDADO: ", "LOGGED: ") : T("NO GUARDADO EN SD: ", "NOT SAVED ON SD: ")), call);
    aviso_mal = !bien;
    aviso_t = 8u * 1600u;
    dirty = 1;
}

static void draw_band_colour(void)
{
    char line[48];
    const struct ft8_slot *s = ft8_last_slot();
    if (shapes() && head_only) {                 /* the dial turned: the rows and the header's text stay as they are */
        ic_gfx_fill(HEAD_FREQ_X, BAND_TOP + 1u, 480u - HEAD_FREQ_X, 15, IC_COL_TITLE_BG);
    } else if (shapes()) {                       /* opaque, as the radio's scope (ui-style 6.7) */
        ic_gfx_fill(0, BAND_TOP, 480, BAND_H, IC_COL_BG);
        ic_gfx_fill(0, BAND_TOP, 480, 1, IC_COL_FRAME);
        ic_gfx_fill(0, BAND_TOP + 1u, 480, 15, IC_COL_TITLE_BG);
    }
    if (!head_only) {
        header(line, s);
        txt(6, (int)BAND_TOP - 1, line, 14, IC_COL_TEXT, IC_TEXT_LEFT);    /* letters in lines 3..14: inside the bar */
        if (aviso_t)
            stpcpy(line, aviso);
        else if (!freq_label(line))
            stpcpy(line, T("TOCA: MENU", "TOUCH: MENU"));
        txt(BAND_ROWS > 6u ? (int)HEAD_FREQ_X - 12 : 474, (int)BAND_TOP - 1, line, 14, !aviso_t ? IC_COL_TEXT_SUB : aviso_mal ? IC_COL_WARN : 0xFF5FE08Au, IC_TEXT_RIGHT);
    }
    if (BAND_ROWS > 6u) {
        if (shapes())                            /* not in the later passes: what is shown is the first pass's */
            band_freq = ic_frequency_hz() / 10u;
        freq_text(line, band_freq * 10u);
        txt(474, (int)BAND_TOP - 1, line, 14, IC_COL_TEXT, IC_TEXT_RIGHT);
    }
    if (head_only) {
        ic_overlay_window(BAND_TOP, BAND_H);
        return;
    }
    band_pick(s);                                /* (the same rows in the pass that adds the countries) */
    for (uint32_t k = 0; k < band_n; k++)
        decode_row(BAND_TOP + 16u + k * 16u, &s->d[band_row[k]], 0, 474);
    ic_overlay_window(BAND_TOP, BAND_H);
}

static void draw_panel_colour(void)
{
    char line[48], tx[48];
    const struct ft8_slot *s = ft8_last_slot();
    if (shapes()) {
        ic_ui_panel();
        ic_ui_title(0, 0);
    }
    header(line, s);
    txt(ver ? 106 : 240, 2, line, 14, IC_COL_TEXT, ver ? IC_TEXT_LEFT : IC_TEXT_CENTRE);
    if (ver)
        txt(6, 2, ver_nombre(), 14, IC_COL_WARN, IC_TEXT_LEFT);
    if (freq_label(line))
        txt(474, 2, line, 14, IC_COL_TEXT_SUB, IC_TEXT_RIGHT);
    for (uint32_t k = panel_first; k < nvis && k < panel_first + LIST_N; k++) {
        const uint32_t i = vis[k], y = LIST_Y + (k - panel_first) * 16u;
        if (shapes() && i == selected)
            ic_gfx_fill(0, y, 480, 16, IC_COL_SELECT);
        decode_row(y, &s->d[i], i == selected, 468);
    }
    if (shapes()) {
        ic_gfx_fill(0, LIST_Y + LIST_N * 16u + 1u, 480, 1, IC_COL_FRAME);
        if (nvis > LIST_N) {                      /* more than fit: the radio's scroll bar, MULTI turns */
            uint32_t h = LIST_N * 16u, len = h * LIST_N / nvis, at = h * panel_first / nvis;
            ic_gfx_fill(473, LIST_Y, 1, h, IC_COL_FRAME);
            ic_gfx_fill(474, LIST_Y, 5, h, IC_COL_BG);
            ic_gfx_fill(474, LIST_Y + at, 5, len < 8u ? 8u : len, IC_COL_SCROLL);
        }
    }
    ft8_qso_status(line);                         /* at most 30 characters */
    char *p = tx;
    *p = 0;
    if (!ft8_tx_enabled()) {
        stpcpy(p, T("SIN TX", "TX OFF"));
    } else if (*ft8_tx_text()) {
        p = stpcpy(p, ft8_tx_active() ? T("EMITE: ", "SENDING: ") : T("LUEGO: ", "NEXT: "));
        const char *t = ft8_tx_text();
        for (int i = 0; i < 37 && t[i]; i++)
            *p++ = t[i];
        *p = 0;
    }
    int y = (int)(LIST_Y + LIST_N * 16u) + 4;
    txt(6, y, aviso_t ? aviso : line, 14, !aviso_t ? IC_COL_TEXT_SUB : aviso_mal ? IC_COL_WARN : 0xFF5FE08Au, IC_TEXT_LEFT);
    txt(474, y, tx, 14, ft8_tx_active() ? IC_COL_ORANGE : IC_COL_TEXT_SUB, IC_TEXT_RIGHT);
    /* the buttons in the plain form's touch places (on_touch) */
    cbutton(4, BTN_Y, 84, 43, IC_BTN_DARK, IC_STATE_NORMAL, T("VOLVER", "BACK"), 0);
    cbutton(92, BTN_Y, 84, 43, IC_BTN_DARK, IC_STATE_NORMAL, ft8_mode_name(ft8_mode()), 0);
    cbutton(180, BTN_Y, 92, 43, IC_BTN_DARK,
            !TX_BUILD ? IC_STATE_OFF : ft8_qso_running() ? IC_STATE_ON_TEAL : IC_STATE_NORMAL,
            "CQ", ft8_qso_running() ? T("SI", "ON") : T("NO", "OFF"));
    cbutton(276, BTN_Y, 104, 43, IC_BTN_DARK,
            ft8_tx_active() ? IC_STATE_ON_ORANGE : *ft8_tx_text() || ft8_cfg.automatico ? IC_STATE_NORMAL : IC_STATE_OFF, T("PARAR TX", "STOP TX"), 0);
    cbutton(384, BTN_Y, 92, 43, IC_BTN_DARK, IC_STATE_NORMAL, "MENU", 0);
    ic_overlay_window(0, 272);
}

static void draw_settings_colour(void)
{
    char v[16];
    if (shapes()) {
        ic_ui_panel();
        ic_ui_title(0, 0);
    }
    txt(240, 2, T("AJUSTES DE " APP_N, APP_N " SETTINGS"), 14, IC_COL_TEXT, IC_TEXT_CENTRE);
    if (ft8_cfg_busy())
        txt(469, 2, T("GUARDANDO...", "SAVING..."), 14, IC_COL_TEXT, IC_TEXT_RIGHT);
    for (uint32_t k = 0; k < SET_N && set_item[set_pag][k] != 0xFF; k++) {
        const int i = set_item[set_pag][k];
        uint32_t y = SET_Y + k * SET_ROW;
        txt(6, (int)y + 7, ft8_cfg_label(i), 14, IC_COL_TEXT, IC_TEXT_LEFT);
        ft8_cfg_value(i, v);
        if (ft8_cfg_is_text(i)) {
            if (shapes())                         /* the value is the button */
                ic_ui_button(200, y + 1u, 272, SET_ROW - 2u, IC_BTN_GREY, IC_STATE_NORMAL, 0, 0);
            txt(206, (int)y + 7, v, 14, IC_COL_TEXT, IC_TEXT_LEFT);
        } else {
            txt(200, (int)y + 7, v, 14, IC_COL_TEXT, IC_TEXT_LEFT);
            if (shapes()) {                       /* - and + drawn, not queued */
                ic_ui_button(SET_MINUS_X, y + 1u, SET_BTN_W, SET_ROW - 2u, IC_BTN_GREY, IC_STATE_NORMAL, 0, 0);
                ic_ui_button(SET_PLUS_X, y + 1u, SET_BTN_W, SET_ROW - 2u, IC_BTN_GREY, IC_STATE_NORMAL, 0, 0);
                ic_gfx_fill(SET_MINUS_X + 26u, y + 13u, 12, 2, IC_COL_TEXT);
                ic_gfx_fill(SET_PLUS_X + 26u, y + 13u, 12, 2, IC_COL_TEXT);
                ic_gfx_fill(SET_PLUS_X + 31u, y + 8u, 2, 12, IC_COL_TEXT);
            }
        }
    }
    if (set_pag == 2u) {
        txt(6, 168, T("CONTESTA SI TE LLAMAN", "ANSWERS WHO CALLS YOU"), 14, IC_COL_TEXT_SUB, IC_TEXT_LEFT);
        txt(6, 185, T("Y A LOS CQ NUEVOS.", "AND THE NEW CQS."), 14, IC_COL_TEXT_SUB, IC_TEXT_LEFT);
        txt(6, 204, T("NO DEJES LA RADIO SOLA.", "STAY WITH THE RADIO."), 14, IC_COL_WARN, IC_TEXT_LEFT);
    }
    cbutton(4, BTN_Y, 112, 43, IC_BTN_DARK, IC_STATE_NORMAL, T("VOLVER", "BACK"), 0);
    cbutton(122, BTN_Y, 112, 43, IC_BTN_DARK, IC_STATE_NORMAL, set_pag == 2u ? T("MAS 3/3", "MORE 3/3") : set_pag ? T("MAS 2/3", "MORE 2/3") : T("MAS 1/3", "MORE 1/3"), 0);
    cbutton(240, BTN_Y, 112, 43, IC_BTN_DARK, IC_STATE_NORMAL, T("GUARDAR", "SAVE"), 0);
    cbutton(358, BTN_Y, 118, 43, IC_BTN_DARK, IC_STATE_NORMAL, T("DE FABRICA", "DEFAULT"), 0);
    ic_overlay_window(0, 272);
}

static void draw_keyboard_colour(void)
{
    char t[2] = { 0, 0 }, line[16];
    if (shapes()) {
        ic_ui_panel();
        ic_ui_title(0, 0);
        ic_gfx_frame(4, 28, 472, 32, 1, IC_COL_FRAME);
    }
    txt(240, 2, ft8_cfg_label((int)kb_item), 14, IC_COL_TEXT, IC_TEXT_CENTRE);
    strcpy(line, kb_text);
    strcat(line, "_");                            /* where the next letter goes */
    txt(12, 35, line, 18, IC_COL_TEXT, IC_TEXT_LEFT);
    for (uint32_t r = 0; r < 4; r++)
        for (uint32_t k = 0; kb_rows[r][k]; k++) {
            t[0] = kb_rows[r][k];
            cbutton(4 + k * (KB_KEY + 2u), KB_Y + r * (KB_H + 4u), KB_KEY, KB_H, IC_BTN_GREY, IC_STATE_NORMAL, t, 0);
        }
    cbutton(4 + 7u * (KB_KEY + 2u), KB_Y + 3u * (KB_H + 4u), 3u * KB_KEY + 4u, KB_H, IC_BTN_DARK, IC_STATE_NORMAL, T("BORRAR", "DEL"), 0);
    cbutton(4, BTN_Y, 144, 43, IC_BTN_DARK, IC_STATE_NORMAL, T("VOLVER", "BACK"), 0);
    cbutton(332, BTN_Y, 144, 43, IC_BTN_DARK, IC_STATE_NORMAL, "OK", 0);
    ic_overlay_window(0, 272);
}

/* ---- the menu, in the same places as in our other apps (comun/menu.inc) ---- */
#include "../../comun/ayuda.h"
#ifdef LQ
#include "../../lq/src/ayuda_txt.h"
#else
#include "ayuda_txt.h"
#endif
void Ay_Boton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *t) { cbutton(x, y, w, h, IC_BTN_DARK, IC_STATE_NORMAL, t, 0); }

#define BAND_MAX 15u

static void draw_menu_pages(void)
{
    char b[24];
    if (shapes()) {
        ic_ui_panel();
        ic_ui_title(0, 0);
    }
    txt(240, 2, page == 3 ? "MENU" : page == 5 ? "" : page == 4 ? T("ELIGE BANDA", "CHOOSE A BAND") : T("IDIOMA", "LANGUAGE"), 14, IC_COL_TEXT, IC_TEXT_CENTRE);
    if (page == 3) {
        const char *const t[6] = { T("BANDA", "BAND"), T("INDICATIVO", "CALLSIGN"), T("AYUDA", "HELP"), T("LOCATOR", "GRID"), T("IDIOMA", "LANGUAGE"), T("AJUSTES", "SETTINGS") };
        const char *const v[6] = { 0, ft8_cfg.mycall[0] ? ft8_cfg.mycall : "-", 0, ft8_cfg.mygrid[0] ? ft8_cfg.mygrid : "-", T("Y COLORES", "AND COLORS"), 0 };
        for (uint32_t i = 0; i < 6u; i++)
            cbutton(8u + 236u * (i & 1u), 26u + 64u * (i / 2u), 228, 58, IC_BTN_DARK, IC_STATE_NORMAL, t[i], v[i]);
        cbutton(168, BTN_Y, 144, 43, IC_BTN_DARK, ver ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, T("VER", "SHOW"), ver_nombre());
        cbutton(332, BTN_Y, 144, 43, IC_BTN_DARK, IC_STATE_NORMAL, T("CERRAR APP", "CLOSE APP"), 0);
    } else if (page == 4) {
        const struct ft8_freq *e;
        const uint32_t dial = ic_frequency_hz();
        for (uint32_t i = 0; i < BAND_MAX && (e = ft8_freq_of(ft8_mode(), i)); i++) {
            char *p = stpcpy(b, e->name);
            p = put_u(stpcpy(p, "  "), e->hz / 1000u, 1);
            if (e->hz % 1000u) {
                *p++ = '.';
                *p++ = (char)('0' + e->hz / 100u % 10u);
                *p = 0;
            }
            cbutton(8u + 157u * (i % 3u), 25u + 40u * (i / 3u), 150, 36, IC_BTN_DARK, dial + 500u > e->hz && dial < e->hz + 500u ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, b, 0);
        }
        if (!band_err)
            cbutton(168, BTN_Y, 308, 43, IC_BTN_DARK, mi_sola ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, T("FRECUENCIA AUTOMATICA", "AUTO FREQUENCY"), mi_sola ? T("SI", "ON") : "NO");
        else
            txt(170, (int)BTN_Y + 14, band_err == -2 ? T("ESTA TRANSMITIENDO", "TRANSMITTING NOW") : T("LA RADIO NO LO ADMITE", "REFUSED BY THE RADIO"), 14, IC_COL_WARN, IC_TEXT_LEFT);
    } else if (page == 5) {
        if (shapes())
            ic_gfx_text(8, 6, T("AYUDA", "HELP"), 2, IC_COL_TEXT_SUB);
        for (uint32_t i = 0; !Ay_Dibuja(i, shapes(), 1); i++) {}
    } else {
        if (!ft8_lang_ask) {
            cbutton(20, 166, 210, 52, IC_BTN_DARK, !mi_verde ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, T("COLOR NORMAL", "NORMAL COLOR"), 0);
            cbutton(250, 166, 210, 52, IC_BTN_DARK, mi_verde ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, T("TEXTO VERDE", "GREEN TEXT"), 0);
        }
        cbutton(20, 80, 210, 80, IC_BTN_DARK, idioma ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, "ENGLISH", 0);
        cbutton(250, 80, 210, 80, IC_BTN_DARK, !idioma ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, 0, 0);
        if (shapes())
            Ay_Espanol(250, 80, 210, 80);
    }
    if (page != 5 && (page != 6 || !ft8_lang_ask))
        cbutton(4, BTN_Y, 144, 43, IC_BTN_DARK, IC_STATE_NORMAL, T("VOLVER", "BACK"), 0);
    ic_overlay_window(0, 272);
}

static void close_panel(void);
void toggle_launch(void);

static void menu_touch(uint32_t x, uint32_t y)
{
    if (page == 5) {
        if (Ay_Toca(x, y) == AY_SALE)
            page = 3;
        return;
    }
    if (page == 6) {
        if (y >= 70u && y < 170u) {
            const int first = (int)ft8_lang_ask;
            ft8_cfg_lang(x < 240u);
            if (first)
                close_panel();
            else
                page = 3;
        } else if (y >= 170u && y < 218u && !ft8_lang_ask) {
            mi_verde = x >= 240u;
            ft8_cfg_lang(idioma);                        /* saved with the language */
        } else if (y >= BTN_Y && x < 148u && !ft8_lang_ask) {
            page = 3;
        }
        return;
    }
    if (y >= BTN_Y) {
        if (x < 148u) {
            page = page == 3 ? 0 : 3;
        } else if (page == 4 && !band_err) {
            mi_sola = !mi_sola;
            ft8_cfg_lang(idioma);                        /* saved with the language */
        } else if (page == 3 && x >= 168u && x < 312u) {
            ver = (ver + 1u) % V_CUANTOS;
            panel_first = 0;
            selected = 0xFFu;
        } else if (page == 3 && x >= 332u) {
            close_panel();
            toggle_launch();
        }
        return;
    }
    if (page == 3 && y >= 26u && y < 26u + 3u * 64u) {
        const uint32_t i = (y - 26u) / 64u * 2u + (x >= 240u);
        band_err = 0;
        if (i == 0) {
            page = 4;
        } else if (i == 2u) {
            page = 5;
            Ay_Abre();
        } else if (i == 4u) {
            page = 6;
        } else if (!ft8_cfg_busy()) {
            ft8_cfg_edit();
            if (i == 5u) {
                page = 1;
                set_pag = 0;
            } else {
                kb_item = i == 3u;
                Dat_Propone(kb_text);
                if (kb_item)
                    strcpy(kb_text, ft8_cfg_text(1));
                kb_ask = 2;
                page = 2;
            }
        }
    } else if (page == 4 && x >= 8u && y >= 25u) {
        const uint32_t c = (x - 8u) / 157u, i = (y - 25u) / 40u * 3u + (c > 2u ? 2u : c);
        const struct ft8_freq *e = i < BAND_MAX ? ft8_freq_of(ft8_mode(), i) : 0;
        if (!e)
            return;
        band_err = ic_radio_mode(1, 0);               /* USB */
        if (!band_err)
            band_err = ic_radio_tune(e->hz);
        ic_log_u32("ft8.band", (uint32_t)band_err);
        if (!band_err)
            page = 0;
    }
}

/* no callsign yet: the build has none, so that nobody transmits with another's. Asked for before the first
 * transmission; 1 = the keyboard is open and nothing is sent */
static int ask_call(void)
{
    if (ft8_cfg.mycall[0] || ft8_cfg_busy())
        return !ft8_cfg.mycall[0];
    ft8_cfg_edit();
    kb_item = 0;
    Dat_Propone(kb_text);                          /* the radio's own MY CALL, if it has one: the user has to say OK */
    kb_ask = 1;
    page = 2;
    dirty = 1;
    ic_log("ft8.ask_call");
    return 1;
}

/* a tap on the settings page */
static void settings_touch(uint32_t x, uint32_t y)
{
    if (ft8_cfg_busy())
        return;
    if (y >= BTN_Y) {
        if (x < 119u) {
            page = 3;                                  /* BACK: the draft is dropped */
        } else if (x < 237u) {
            set_pag = (set_pag + 1u) % 3u;
        } else if (x < 355u) {
            ft8_cfg_save();
            page = 0;
        } else {
            ft8_cfg_default();
            page = 0;
        }
        return;
    }
    if (y < SET_Y || y >= SET_Y + SET_N * SET_ROW)
        return;
    const int i = set_item[set_pag][(y - SET_Y) / SET_ROW];
    if (i == 0xFF)
        return;
    if (ft8_cfg_is_text(i)) {
        if (x >= 200u) {
            kb_item = (uint32_t)i;
            strcpy(kb_text, ft8_cfg_text(i));
            kb_ask = 0;
            page = 2;
        }
    } else if (x >= SET_MINUS_X && x < SET_MINUS_X + SET_BTN_W) {
        ft8_cfg_step(i, -1);
    } else if (x >= SET_PLUS_X && x < SET_PLUS_X + SET_BTN_W) {
        ft8_cfg_step(i, 1);
    }
}

/* a tap on the keyboard */
static void keyboard_touch(uint32_t x, uint32_t y)
{
    size_t n = strlen(kb_text);
    if (y >= BTN_Y) {
        if (x < 148u) {
            if (kb_ask && kb_item && strcmp(ft8_cfg_text(0), ft8_cfg.mycall))
                ft8_cfg_save();                        /* the call was new, the grid is left for later */
            page = KB_BACK;                            /* CANCEL */
        } else if (x >= 332u && !(kb_ask && !n && !kb_item)) {
            if (ft8_cfg_set_text((int)kb_item, kb_text)) {
                if (kb_ask && !kb_item && !ft8_cfg_text(1)[0]) {
                    kb_item = 1;                       /* and now the grid; BACK leaves it empty */
                    kb_text[0] = 0;
                    return;
                }
                page = KB_BACK;                        /* OK; a bad call or grid stays here */
                if (kb_ask)
                    ft8_cfg_save();
            }
        }
        return;
    }
    if (y < KB_Y || y >= KB_Y + 4u * (KB_H + 4u))
        return;
    uint32_t r = (y - KB_Y) / (KB_H + 4u), k = (x - 4u) / (KB_KEY + 2u);
    if (x < 4u)
        return;
    if (r == 3u && k >= 7u) {                          /* DEL */
        if (n)
            kb_text[n - 1] = 0;
        return;
    }
    if (k < strlen(kb_rows[r]) && n < (size_t)ft8_cfg_text_max((int)kb_item)) {
        kb_text[n] = kb_rows[r][k];
        kb_text[n + 1] = 0;
    }
}

void Ui_Bus(void)                                        /* en cada ui.tick: el teclado USB, por LINCE-BUS, con el teclado de la app abierto */
{
    if (page != 2u) return;
    const int k = ic_bus_key();
    if (!k) return;
    dirty = 1;
    const char c = (char)(k >= 'a' && k <= 'z' ? k - 32 : k);
    const size_t n = strlen(kb_text);
    if (k == IC_BUS_ENTER) keyboard_touch(400, BTN_Y + 4u);
    else if (k == IC_BUS_ESC) keyboard_touch(20, BTN_Y + 4u);
    else if (k == IC_BUS_BKSP) { if (n) kb_text[n - 1u] = 0; }
    else if (k > ' ' && k < 127 && n < (size_t)ft8_cfg_text_max((int)kb_item)) for (uint32_t r = 0; r < 4u; r++) if (strchr(kb_rows[r], c)) { kb_text[n] = c; kb_text[n + 1u] = 0; }
}

/* The [FT8] button, drawn on the radio's own screen layer so that it looks
 * like the others (on the radio: a light blue rounded button, white label):
 * the whole AM button is copied 100 pixels to the right, its label covered by
 * repeating the face column just inside its left end (so the face colour and
 * shading carry on without the text), and "FT8" written in white (light
 * green while FT8 runs). The radio redraws its list now and then, so this is
 * repeated while the list is open. */
#define AM_X 290u                    /* the AM button (480 x 272) */
#define AM_W 87u
#define BTN_TOP 164u
#define BTN_H 49u
#define FACE_COL 305u                /* a face column of AM without text */
#define LABEL_X0 306u                /* AM's label area (copied to +100) */
#define LABEL_W 58u

/* the [FT8] button in the radio's mode list: where the radio has presets (both radios since
 * 2026-12-20: the IC-7300's are a firmware update's) */
static int slot_ok(void)
{
    return ic_has("radio.preset");
}

static void draw_slot_button(void)
{
    if (r7300()) {                                 /* the return button copied up, its arrow covered */
        ic_screen_copy(R73_X, R73_RET_Y, R73_W, R73_H, R73_X, R73_Y);
        for (uint32_t x = R73_FACE + 2u; x < R73_X + R73_W - 4u; x++)
            ic_screen_copy(R73_FACE, R73_Y, 1, R73_H, x, R73_Y);
        ic_screen_print(R73_X + (R73_W - 34u) / 2u, R73_Y + (R73_H - 14u) / 2u, APP_N, 2,
                        launched ? 0x87F0u : 0xFFFFu);
        return;
    }
    ic_screen_copy(AM_X, BTN_TOP, AM_W, BTN_H, AM_X + 100u, BTN_TOP);
    for (uint32_t x = 0; x < LABEL_W; x++)
        ic_screen_copy(FACE_COL, BTN_TOP, 1, BTN_H, LABEL_X0 + 100u + x, BTN_TOP);
    uint32_t w = 3u * 6u * 2u - 2u;                /* "FT8" at scale 2 */
    ic_screen_print(LABEL_X0 + 100u + (LABEL_W - w) / 2u, 183u, APP_N, 2, launched ? 0x87F0u : 0xFFFFu);
}

/* worker: nothing is waiting to be drawn or queued */
int ft8_ui_idle(void)
{
    return !dirty && !more && !(colour && ic_text_pending());
}

/* worker thread */
void ft8_ui_draw(void)
{
    static uint32_t epoch_seen;
    if (!ok)                                      /* con la lista de apps aun en pantalla dice que no: se pide otra vez */
        ft8_ui_open();
    if (!ok || ic_launcher_open())
        return;
    if (ic_launcher_epoch() != epoch_seen) {      /* the list was shown over us: draw again */
        epoch_seen = ic_launcher_epoch();
        dirty = 1;
    }
    uint32_t list = (uint32_t)ic_ui_mode_list_open();
    if (list != list_shown) {
        list_shown = list;
        dirty = 1;
    }
    /* the MULTI dial turns the panel's list (the panel holds the input, so the radio does not
     * act on the dial); read on every pass, so that steps made elsewhere are not kept */
    int turn = ic_dial_delta(IC_DIAL_MULTI);
    if (dirty)
        vista(ft8_last_slot());
    uint32_t n = nvis, top = n > LIST_N ? n - LIST_N : 0u, pf = panel_first;
    if (panel && !page && turn) {
        int v = (int)pf + turn;
        pf = v < 0 ? 0u : (uint32_t)v;
    }
    if (pf > top)
        pf = top;                                 /* also after a slot with fewer lines */
    if (pf != panel_first) {
        panel_first = pf;
        dirty = 1;
    }
    /* the list of frequencies (freq.c): the entry the dial is on; a new one is shown, and with
     * auto_mode its mode is asked for (the worker switches between slots, as the panel's button) */
    if (launched) {
        const struct ft8_freq *e;
        frecuencia_sola();
        int fi = ft8_freq_at(ic_frequency_hz(), &e);
        if (fi != freq_idx) {
            freq_idx = fi;
            freq_e = e;
            dirty = 1;
            if (e && ft8_freq_auto_mode() && !fr_pide && (int)e->mode != ft8_mode() && ft8_freq_tiene(ft8_mode())) {
                ft8_request_mode(e->mode);
                ic_log_u32("ft8.freq_mode", e->mode);
            }
        }
    } else {
        freq_idx = -2;
        freq_e = 0;
    }
    uint32_t was_dirty = dirty;
    if (BAND_ROWS > 6u && colour && !panel && !list && launched && !radio_busy && !more && !ic_text_pending()
        && ic_frequency_hz() / 10u != band_freq)
        dirty = 1;                                /* the frequency in the band's header follows the dial */
    if (dirty)
        head_only = !was_dirty && band_freq != 0u;   /* nothing else changed: the header alone */
    /* countries to add: by a whole draw when one is due anyway (or on the plain layer, or when the
     * dial moved just now); on their own once the picture's text is all drawn */
    if (country_req && (was_dirty || !colour)) {
        country_req = 0;
        dirty = 1;
        head_only = 0;
    } else if (country_req && dirty) {
        head_only = 0;
        country_req = 0;
    }
    country_only = 0;
    if (country_req && !more) {
        if (colour && ic_text_pending())
            return;
        country_req = 0;
        /* only the band and the panel's list show countries; elsewhere the next whole draw has them */
        if ((panel && page) || (!panel && (list || !launched || radio_busy)))
            return;
        country_only = 1;
        dirty = 1;                                /* (taken as pass 0 below; nothing is painted) */
        head_only = 0;
    }
    if (!dirty && !more)
        return;
    if (colour && ic_text_pending())              /* the last page's text is still to be drawn */
        return;
    pass = dirty ? 0u : pass + 1u;
    dirty = 0;
    more = 0;
    nt = 0;
    ft8_draws++;
    if (panel) {
        if (page == 1)
            colour ? draw_settings_colour() : draw_settings_plain();
        else if (page == 2)
            colour ? draw_keyboard_colour() : draw_keyboard_plain();
        else if (page)
            draw_menu_pages();
        else
            colour ? draw_panel_colour() : draw_panel_plain();
        if (nt > (pass + 1u) * TQ)
            more = 1;                             /* the rest of the text in the next pass */
    } else if (list) {
        if (slot_ok())
            draw_slot_button();
        ic_overlay_show(0);                       /* the band would cover the list */
        return;
    } else if (launched && !radio_busy) {
        colour ? draw_band_colour() : draw_band_plain();
        if (nt > (pass + 1u) * TQ)
            more = 1;                             /* a tall band with countries: more strings than one pass */
    } else {
        ic_overlay_show(0);
        return;
    }
    ic_overlay_show(1);
}

/* display.flip (the display task): the radio is about to show the buffer
 * *next; while the mode list is open, the button goes into it first, so it is
 * never shown without the button (no flicker) */
void on_flip(const uint32_t *next)
{
    if (!ok || panel || !next || !*next)
        return;
    /* the band is shown only where the radio's screen is empty: on its main
     * screen without the scope. Black under the band in the buffer about to
     * be shown (RGB565, 960 bytes a line): a few points in each row of 24 */
    if (launched && !ic_ui_mode_list_open()) {
        const uint16_t *fb = (const uint16_t *)*next;
        const uint16_t bg = ic_screen_background(fb);   /* black, or the IC-7300's blue (display type B) */
        uint32_t busy = 0;
        /* only the part that is empty on the main screen: a taller band lies over the meter on purpose */
        for (uint32_t y = BAND_FREE_TOP + 4u; y < BAND_TOP + BAND_H && !busy; y += 24u)
            busy = (uint32_t)ic_screen_row_drawn(fb, y, bg);
        if (busy != radio_busy) {
            radio_busy = busy;
            dirty = 1;
        }
    }
    if (!ic_ui_mode_list_open() || !slot_ok())
        return;
    ic_screen_use(*next);
    draw_slot_button();
    ic_screen_use(0);
}

/* preset.record (task context, inside ic_preset_load below): the preset is
 * loaded as USB instead of USB-D. In a DATA mode the radio does not send the
 * voice memory's sound, which is how FT8 is sent (tried in
 * the emulator: no transmit audio with USB-D, all of it with USB). Only this
 * load is changed; the preset in the EEPROM stays as it is. */
static volatile uint32_t preset_patch;
static int preset_before = -1, preset_ours;   /* the preset in use before FT8 started; ours loaded */

void on_preset(uint8_t *record)
{
    if (preset_patch && record && record[1] != 0) {
        record[1] = 0;                            /* DATA off: USB */
        ic_log("ft8.preset_usb");
    }
}

/* A power cut while FT8 runs leaves the radio with FT8's settings (the radio
 * saves them, and the preset as in use): a marker on the SD card says which
 * preset was in use before (or none), and the next start puts that back. */
static const char PRESET_INF[] = "C:\\IC-705\\FT8PRE.INF";
static volatile int preset_fix = -2;               /* -2: nothing to do; else the preset to put back (-1 none) */

void ft8_ui_preset_marker(int on)                 /* worker */
{
    ic_file_delete(PRESET_INF);
    if (!on || !preset_ours)
        return;
    char c = (char)(preset_before < 0 ? 'N' : '1' + preset_before);
    int f = ic_file_open(PRESET_INF, 1);
    if (f >= 0) {
        ic_file_write(f, &c, 1);
        ic_file_close(f);
    }
}

void ft8_ui_preset_boot(void)                     /* worker, before FT8 can be started */
{
    char c = 0;
    if (!ic_has("radio.preset"))                  /* a radio without presets: nothing was loaded */
        return;
    int f = ic_file_open(PRESET_INF, 0);
    if (f < 0) {
        ic_log_u32("ft8.preset_inf_open", (uint32_t)f);  /* also when there is none (normal) */
        return;
    }
    int n = ic_file_read(f, &c, 1);
    ic_file_close(f);
    if (n == 1 && (c == 'N' || (c >= '1' && c <= '5'))) {
        preset_fix = c == 'N' ? -1 : c - '1';
        for (int i = 0; i < 100 && preset_fix != -2; i++)   /* done by ui.tick */
            ic_sleep_ms(20);
    }
    ic_file_delete(PRESET_INF);
}

/* the launcher's entry came before the module was ready (SD builds: it is
 * called right after the module is read in) */
static uint32_t launch_pending;
extern volatile uint32_t ft8_worker_ready;
void toggle_launch(void);

#include "../../comun/radio_lista.inc"

void ft8_ui_tick(void)                            /* ui.tick (task context) */
{
    Rl_Tick(launched);
    if (aviso_t && !--aviso_t)
        dirty = 1;
    if (launch_pending && ok && ft8_worker_ready && preset_fix == -2) {
        launch_pending = 0;
        toggle_launch();
    }
    if (launched && ft8_lang_ask && !panel && !radio_busy && colour && !ic_ui_mode_list_open() && !ic_launcher_open()) {
        page = 6;                                 /* the first time: the language */
        panel = 1;
        ic_input_grab(1);
        dirty = 1;
    }
    int b = preset_fix;
    if (b == -2 || launched)
        return;
    int r = ic_preset_unload();
    if (b >= 0)
        r = r * 16 + ic_preset_load(b);
    ic_log_u32("ft8.preset_back_boot", (uint32_t)r);
    preset_fix = -2;
}

/* the [FT8] button in the mode list (touch.event, task context) */
void toggle_launch(void)
{
    if (!launched) {
        /* loaded even when it is the one in use: it may be in use as USB-D */
        if (ft8_cfg.preset > 0 && ic_has("radio.preset")) {   /* without presets the mode is the user's */
            preset_before = ic_preset_active();
            preset_ours = 1;
            preset_patch = 1;
            int r = ic_preset_load(ft8_cfg.preset - 1);
            preset_patch = 0;
            ic_log_u32("ft8.preset_load", (uint32_t)r);
        }
        launched = 1;
        ic_log("ft8.started");
        if (ic_ui_mode_list_open())
            ic_touch_inject(430, 237, 3);         /* the list's return button: close the list */
    } else {
        launched = 0;
        if (preset_ours) {
            /* back to the settings from before FT8 (the radio kept them at the
             * load), and to the preset that was in use then, as it is stored */
            preset_ours = 0;
            int r = ic_preset_unload();
            if (preset_before >= 0)
                r = r * 16 + ic_preset_load(preset_before);
            ic_log_u32("ft8.preset_back", (uint32_t)r);
        }
        ft8_qso_stop();
        ft8_tx_unqueue();
        ic_log("ft8.stopped");
        if (ic_ui_mode_list_open())
            ic_touch_inject(430, 237, 3);
    }
    dirty = 1;
}

/* the common entry point (QUICK held, [launcher] in module.toml): the same as
 * the [FT8] button in the mode list (ui.tick, task context) */
void on_launch(void)
{
    if (ok && ft8_worker_ready && preset_fix == -2)
        toggle_launch();
    else
        launch_pending = 1;                       /* just read in: started when ready (ft8_ui_tick) */
}

/* [launcher] stop (SD builds): another module was chosen, this one is taken
 * out of RAM. Stopped as by the button (the preset back, no transmission);
 * the worker then finishes and returns (ft8.c). */
void on_stop(void)
{
    Rl_Cierra();
    launch_pending = 0;
    if (launched)
        toggle_launch();
    ic_log("ft8.stop_for_swap");
}

static void close_panel(void)
{
    panel = 0;
    page = 0;
    ic_input_grab(0);
    dirty = 1;
}

static void confirm(void);

/* touch.event */
void on_touch(void)
{
    uint32_t x, y;
    int t = ic_touch(&x, &y);
    int press = t && !touching;
    touching = (uint32_t)t;
    if (ic_launcher_open()) {                     /* the launcher's list has the touches */
        press_in_band = 0;
        return;
    }
    if (panel && !ic_input_grabbed()) {          /* released by EXIT twice (harness) */
        panel = 0;
        page = 0;                                 /* not the settings page (and its old draft) at the next opening */
        dirty = 1;
    }
    if (!ok)
        return;
    if (!panel && ic_ui_mode_list_open()) {
        if (press && slot_ok() && (r7300() ? x >= R73_X && x < R73_X + R73_W && y >= R73_Y && y < R73_Y + R73_H
                                           : x >= SLOT_X0 && x < SLOT_X1 && y >= SLOT_Y0 && y < SLOT_Y1))
            toggle_launch();
        press_in_band = 0;
        return;
    }
    if (!panel && !launched)
        return;
    if (!panel) {
        /* a touch inside the band opens the panel */
        int in_band = t && !radio_busy && y >= BAND_TOP && y < BAND_TOP + BAND_H;
        if (press) {
            press_in_band = (uint32_t)in_band;
            long_done = 0;
        }
        if (!in_band)
            press_in_band = 0;                    /* moved out of the band, or released */
        if (press_in_band && !long_done) {        /* EA2OY: a plain touch, as in our other apps (radio_busy tells the radio's menus) */
            long_done = 1;
            panel = 1;
            selected = 0xFFu;
            ic_input_grab(1);                     /* from now on the radio does not see the touch */
            ic_log("ft8.panel_open");
            dirty = 1;
        }
        return;
    }
    if (!press)
        return;
    ft8_qso_touched();
    if (page) {                                   /* the settings page or its keyboard */
        if (page == 1)
            settings_touch(x, y);
        else if (page != 2)
            menu_touch(x, y);
        else
            keyboard_touch(x, y);
        dirty = 1;
        return;
    }
    if (y >= LIST_Y && y < LIST_Y + LIST_N * 16u) {
        const uint32_t k = panel_first + (y - LIST_Y) / 16u;
        if (k < nvis) {
            const uint32_t i = vis[k];
            if (selected == i) {
                confirm();                        /* a second tap on the selected line */
            } else {
                selected = i;
                tapped = 1;
            }
        }
        dirty = 1;
    } else if (y >= BTN_Y) {
        if (x < 88u) {
            close_panel();
        } else if (x >= 92u && x < 176u) {           /* FT8 -> FT4 -> FT2 */
            ft8_request_mode((ft8_mode() + 1) % M_COUNT);
            selected = 0xFFu;
            dirty = 1;
        } else if (x >= 180u && x < 272u) {
            if (TX_BUILD && !ask_call()) {
                ft8_qso_cq(!ft8_qso_running());
                dirty = 1;
            }
        } else if (x >= 276u && x < 380u) {
            if (TX_BUILD) {
                ft8_tx_cancel();
                dirty = 1;
            }
        } else if (x >= 384u) {                       /* the menu */
            page = 3;
            dirty = 1;
        }
    }
}

/* the word `k` (0-based) of `t` into out[12]; number of words in t */
static int word(const char *t, int k, char *out)
{
    int n = 0;
    out[0] = 0;
    while (*t) {
        while (*t == ' ') t++;
        if (!*t) break;
        size_t len = 0;
        while (t[len] && t[len] != ' ') len++;
        if (n == k) {
            size_t c = 0;
            for (size_t i = 0; i < len && c < 11; i++)
                if (t[i] != '<' && t[i] != '>')
                    out[c++] = t[i];
            out[c] = 0;
        }
        n++;
        t += len;
    }
    return n;
}

static int grid4(const char *g)
{
    return strlen(g) == 4 && g[0] >= 'A' && g[0] <= 'R' && g[1] >= 'A' && g[1] <= 'R'
        && g[2] >= '0' && g[2] <= '9' && g[3] >= '0' && g[3] <= '9';
}

/* the selected line: a CQ -> answer it; a station calling us -> work it; any other -> call the station that sends it */
static void confirm(void)
{
    struct ft8_decode d;                          /* a copy: the worker may replace the slot meanwhile */
    uint32_t parity;
    if (!TX_BUILD || !ft8_slot_line(selected, &d, &parity))
        return;
    const char *t = d.text;
    if (!strncmp(t, "CQ ", 3)) {
        /* "CQ CALL [GRID]" or "CQ DX/POTA/... CALL [GRID]" */
        char last[12], call[12], grid[12];
        int n = word(t, 0, call);
        word(t, n - 1, last);
        if (grid4(last) && n >= 3) {
            word(t, n - 2, call);
            strcpy(grid, last);
        } else {
            strcpy(call, last);
            grid[0] = 0;
        }
        if (n < 2 || !call[0] || ask_call())
            return;
        ft8_qso_call(call, grid, parity, d.snr, d.hz, 0);
        ic_log("ft8.answer");
        ic_log(call);
        return;
    }
    char call[12], last[12];
    if (!Tr_Emisor(t, call) || !strcmp(call, ft8_cfg.mycall) || ask_call())
        return;
    word(t, word(t, 0, last) - 1, last);
    if (para_mi(t)) {
        if (ft8_qso_calling()) {                   /* one of those answering our CQ */
            ft8_qso_pick(call);
            ic_log("ft8.picked");
            ic_log(call);
            return;
        }
        const int inf = (last[0] == '-' || last[0] == '+') && strlen(last) == 3u;
        if (!inf && !grid4(last))
            return;                                /* RR73, 73, R-07: that contact is already on its way or over */
#ifdef LQ
        if (!inf)
            return;                                /* the report always comes, with or without the grid before it */
        char g[12];
        word(t, word(t, 0, g) - 2, g);
        ft8_qso_call(call, grid4(g) ? g : "", parity, d.snr, d.hz, last);
    } else if (last[0] == '-' || last[0] == '+') {
        char g[12];
        word(t, word(t, 0, g) - 2, g);
        ft8_qso_call(call, grid4(g) ? g : "", parity, d.snr, d.hz, 0);
#else
        ft8_qso_call(call, inf ? "" : last, parity, d.snr, d.hz, inf ? last : "");
#endif
    } else {
        ft8_qso_call(call, grid4(last) && strcmp(last, "RR73") ? last : "", parity, d.snr, d.hz, 0);
    }
    ic_log("ft8.answer");
    ic_log(call);
}

/* key.filter: while the panel is open, keys go to it */
static uint32_t prev_key;

uint32_t on_key(uint32_t k)
{
    uint32_t edge = k && k != prev_key;
    prev_key = k;
    if (!panel)
        return k;
    if (edge) {
        const uint32_t n = nvis;
        if (k == IC_KEY_EXIT) {
            if (page == 2)
                page = KB_BACK;                     /* the keyboard: cancel */
            else if (page == 5 && Ay_Atras() == AY_PINTA)
                page = 5;
            else if (page == 1 || page == 4 || page == 5 || (page == 6 && !ft8_lang_ask))
                page = 3;                           /* back to the menu, nothing saved */
            else if (page == 3)
                page = 0;
            else if (page == 6)
                ;                                   /* the first time a language has to be chosen */
            else
                close_panel();
            dirty = 1;
        } else if (page) {
            /* other keys do nothing on the settings pages */
        } else if (k == IC_KEY_AF && n) {           /* AF knob pressed: next line */
            uint32_t j = 0;
            while (j < n && vis[j] != selected)
                j++;
            j = j + 1u >= n ? 0u : j + 1u;             /* none yet: the first */
            selected = vis[j];
            tapped = 1;
            if (j < panel_first || j >= panel_first + LIST_N)
                panel_first = j < LIST_N ? 0u : j - LIST_N + 1u;
            dirty = 1;
        } else if (k == IC_KEY_MULTI) {             /* MULTI pressed: work the selected station */
            confirm();
            dirty = 1;
        }
    }
    return 0;
}
