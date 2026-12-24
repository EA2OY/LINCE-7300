/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - CW (seis a la vez), Olivia y Contestia para la IC-7300: enlaces con la radio, archivo y pantalla.
 *
 * on_audio corre en una interrupcion: solo enteros (48 kHz -> 12 kHz, media de 4) a un anillo.
 * El hilo descifra (cwmulti.c, olivia.c) y escribe la SD; on_tick (hilo de pantalla de la radio) solo dibuja.
 */
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "cwmulti.h"
#include "olivia.h"
#include "olivia_tx.h"
#include "../../comun/voz.h"
#include "../../comun/teclado.h"

#define RING    32768u              /* 2,7 s a 12 kHz; potencia de dos */
#define BLOCK   120u                /* 10 ms */
#define COLS    38u
#define LINES   64u                 /* historial; potencia de dos */
#define ROWS    5u
#define CWCOLS  34u
#define TOP     152u
#define ROW_Y   155u
#define ROW_H   16u
#define CW_H    15u
#define BOT_Y   248u
#define CARD    1024u
#define MODES   (OLV_MODES + 1u)    /* 0: CW */

static int16_t *ring;
static volatile uint32_t wr;
static uint32_t rd, dec_n;
static int32_t dec_sum;
static char lines[LINES][COLS + 1u];
static volatile uint32_t line_n = 1, text_gen;
static uint32_t col;

volatile uint32_t tx_on, tx_ready, tx_mem_ok, tx_hidden, tx_mode, tx_saved, tx_lost, tx_file_err;
static volatile uint32_t tx_chars, ask_mode, ask_clear, back;       /* back: lineas hacia atras desde el final */
static uint32_t cfg_log, cfg_center;

/* transmision: se edita tx_edit; al enviar pasa a tx_sale */
#define TXMAX 240u
static char tx_edit[TXMAX + 1u], tx_sale[TXMAX + 1u], my_call[12];
static volatile uint32_t tx_quiere, tx_eco, ask_save, tx_seg;
static volatile int32_t tx_hz;                                       /* donde se oyo al ultimo; 0: el centro de siempre */
static uint32_t tx_len, pide_call;
static void *dec;

/* ---- texto ---- */
static char *put(char *p, const char *s) { while (*s) *p++ = *s++; return p; }

static char *put2(char *p, uint32_t v)
{
    *p++ = (char)('0' + v / 10u % 10u);
    *p++ = (char)('0' + v % 10u);
    return p;
}

static char *putn(char *p, int32_t v)
{
    char b[12];
    uint32_t n = 0, u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
    if (v < 0)
        *p++ = '-';
    do { b[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (n)
        *p++ = b[--n];
    return p;
}

static void new_line(void)
{
    memset(lines[line_n % LINES], 0, COLS + 1u);
    line_n++;
    col = 0;
    if (back && back < LINES - ROWS - 1u)
        back++;                               /* el usuario lee atras: no mover su vista */
}

static void show_char(char c)
{
    if (c == '\n') {
        if (col)
            new_line();
    } else if ((uint8_t)c >= 32u) {
        if (col == COLS) {                    /* parte la linea por el ultimo espacio */
            char *old = lines[(line_n - 1u) % LINES], tail[COLS + 1u];
            uint32_t k = COLS, n = 0;
            while (c != ' ' && k > COLS / 2u && old[k - 1u] != ' ')
                k--;
            if (c != ' ' && k > COLS / 2u) {
                n = COLS - k;
                memcpy(tail, old + k, n);
                memset(old + k, 0, n);
            }
            new_line();
            memcpy(lines[(line_n - 1u) % LINES], tail, n);
            col = n;
        }
        if (col || c != ' ')
            lines[(line_n - 1u) % LINES][col++] = c;
    }
    tx_chars++;
    text_gen++;
}

/* ---- tarjeta ---- */
static char *card;
static uint32_t card_n, olv_open;

static void card_flush(void)
{
    /* El SDK lo lleva a \IC-7300 */
    const char *path = tx_mode ? "C:\\IC-705\\OLIVIA.TXT" : "C:\\IC-705\\CW.TXT";
    if (!card_n)
        return;
    int h = ic_file_open(path, 2);
    if (h < 0)
        h = ic_file_open(path, 1);
    int ok = 0;                               /* el aviso cambia al final: la pantalla lo lee mientras se escribe */
    if (h >= 0) {
        ok = ic_file_write(h, card, card_n) == (int)card_n;
        ic_file_close(h);
    }
    if (ok) {
        tx_saved++;
        ic_log("texto.saved");
    } else {
        ic_log_u32("texto.file_err", (uint32_t)h);
    }
    tx_file_err = !ok;
    card_n = 0;
}

static void card_put(char c)
{
    if (!cfg_log)
        return;
    if (card_n + 2u > CARD)
        card_flush();
    if (c == '\n')
        card[card_n++] = '\r';
    card[card_n++] = c;
}

static void card_text(const char *s) { while (*s) card_put(*s++); }

/* "2026-12-24 05:12  14070.95 kHz" y el tono en audio */
static void stamp(int32_t audio)
{
    char b[48], *p = b;
    struct ic_clock t;
    ic_clock(&t);
    p = putn(p, t.year); *p++ = '-';
    p = put2(p, t.month); *p++ = '-';
    p = put2(p, t.day); *p++ = ' ';
    p = put2(p, t.hour); *p++ = ':';
    p = put2(p, t.min); p = put(p, "  dial ");
    p = putn(p, (int32_t)(ic_frequency_hz() / 1000u)); *p++ = '.';
    p = put2(p, ic_frequency_hz() / 10u % 100u); p = put(p, " kHz  ");
    p = putn(p, audio); p = put(p, " Hz  ");
    *p = 0;
    card_text(b);
}

static void on_cw_line(uint32_t ch, int hz, int wpm, const char *text)
{
    char b[16], *p;
    (void)ch;
    stamp(hz);
    p = putn(b, wpm);
    p = put(p, " ppm  ");
    *p = 0;
    card_text(b);
    card_text(text);
    card_put('\n');
}

static void olv_close(void)
{
    if (olv_open) {
        card_put('\n');
        card_flush();
    }
    olv_open = 0;
}

static void on_olv(char c)
{
    if (!olv_open) {
        stamp(Olv_Get(dec)->hz);
        card_text(olv_mode[tx_mode - 1u].name);
        card_put('\n');
        olv_open = 1;
        show_char('\n');
    }
    if (c == 8) {                             /* borrado del corresponsal */
        if (col)
            lines[(line_n - 1u) % LINES][--col] = 0;
        text_gen++;
        c = '<';
    } else if (c != '\r') {
        show_char(c);
    }
    if (c != '\r')
        card_put(c);
}

/* centro de lo que se emite: el de la estacion oida, si cabe en el paso de banda */
static uint32_t tx_donde(void)
{
    const int32_t half = olv_mode[(tx_mode ? tx_mode : 1u) - 1u].bw / 2, lo = 300 + half, hi = 2700 - half;
    const int32_t hz = tx_hz ? tx_hz : (int32_t)cfg_center;
    return (uint32_t)(lo > hi ? 1500 : hz < lo ? lo : hz > hi ? hi : hz);
}

/* ---- audio ---- */
void on_audio(const int16_t *x)
{
    int16_t *const r = ring;
    if (!r || !tx_on)
        return;
    uint32_t w = wr, k = dec_n;
    int32_t sum = dec_sum;
    for (uint32_t i = 0; i < IC_AUDIO_RX_BLOCK; i++) {
        sum += x[i];
        if (++k == 4u) {
            r[w++ % RING] = (int16_t)(sum / 4);
            sum = 0;
            k = 0;
        }
    }
    dec_sum = sum;
    dec_n = k;
    wr = w;
}

/* lo que acabamos de empezar a emitir, al historial y a la SD */
static void eco(void)
{
    olv_close();
    show_char('\n');
    stamp((int32_t)tx_donde());
    card_text(olv_mode[tx_mode - 1u].name);
    card_text(" TX ");
    for (const char *p = "TX: "; *p; p++)
        show_char(*p);
    for (const char *p = tx_sale; *p; p++)
        show_char(*p);
    card_text(tx_sale);
    card_put('\n');
    show_char('\n');
    card_flush();
}

static void leave_mode(void)
{
    if (!tx_mode)
        Cwm_Stop(dec);
    olv_close();
    card_flush();
}

static void enter_mode(void)
{
    tx_hz = 0;
    if (tx_mode)
        Olv_Init(dec, tx_mode - 1u, (int)cfg_center, on_olv);
    else
        Cwm_Init(dec, on_cw_line);
    rd = wr;
}

static void worker(void *arg)
{
    static float f[BLOCK];
    (void)arg;
    uint32_t was_on = 0, idle = 0;
    int16_t *const mem = (int16_t *)ic_alloc(RING * sizeof(int16_t));
    dec = ic_alloc(Cwm_Bytes() > Olv_Bytes() ? Cwm_Bytes() : Olv_Bytes());
    card = (char *)ic_alloc(CARD);
    tx_mem_ok = mem && card && dec;
    ic_settings_load();
    cfg_log = (uint32_t)ic_setting_int("log");
    cfg_center = (uint32_t)ic_setting_int("center");
    tx_mode = (uint32_t)ic_setting_int("mode") % MODES;
    Dat_Lee("mycall", my_call, sizeof my_call);
    if (tx_mem_ok) {
        enter_mode();
        ring = mem;
    } else {
        ic_log("texto.no_memory");
    }
    tx_ready = 1;
    ic_log("texto.ready");
    for (;;) {
        const uint32_t on = tx_on && tx_mem_ok;
        if (ic_module_stopping()) {
            if (tx_mem_ok && was_on)
                leave_mode();
            Voz_Cierra();
            ic_log("texto.worker_done");
            return;
        }
        if (on && !was_on)
            enter_mode();
        if (!on && was_on) {
            leave_mode();
            Voz_Cierra();
        }
        was_on = on;
        if (on) {
            Voz_Hilo();
            if (ask_save) {
                ask_save = 0;
                ic_setting_set("mycall", my_call);
                ic_log_u32("texto.ajustes", (uint32_t)ic_settings_save());
            }
            if (tx_eco) {
                tx_eco = 0;
                eco();
            }
            if (voz_estado == VOZ_EMITE)      /* no oirse a si mismo */
                rd = wr;
            if (ask_mode) {
                ask_mode = 0;
                leave_mode();
                tx_mode = (tx_mode + 1u) % MODES;
                enter_mode();
                text_gen++;
            }
            if (ask_clear) {
                ask_clear = 0;
                back = 0;
                tx_hz = 0;
                memset(lines, 0, sizeof lines);
                line_n = 1;
                col = 0;
                if (!tx_mode)
                    Cwm_Clear(dec);
                text_gen++;
            }
            if (wr - rd > RING - 1024u) {     /* la SD tardo demasiado: se pierde audio */
                rd = wr - RING / 2u;
                tx_lost++;
            }
            while (wr - rd >= BLOCK && tx_on && !ask_mode && !ic_module_stopping()) {
                for (uint32_t i = 0; i < BLOCK; i++)
                    f[i] = (float)ring[(rd + i) % RING] * (1.0f / 32768.0f);
                rd += BLOCK;
                if (tx_mode)
                    Olv_Feed(dec, f, BLOCK);
                else
                    Cwm_Feed(dec, f, BLOCK);
            }
            if (tx_mode && Olv_Get(dec)->sync)
                tx_hz = Olv_Get(dec)->hz;
            if (tx_mode && olv_open && !Olv_Get(dec)->sync)
                olv_close();
            if (++idle >= 1000u) {            /* cada 20 s, a la tarjeta lo que haya */
                idle = 0;
                card_flush();
            }
        }
        ic_sleep_ms(20);
    }
}

/* ---- pantalla ---- */
static uint32_t started, touching, ui_ok, shown, epoch, seen_gen, seen_back, ticks, row_i, bottom_due, frame_due = 1;
static struct { uint32_t n, hz, wpm, on; } seen[CWM_CH];

static uint32_t max_back(void)
{
    const uint32_t n = line_n < LINES - 1u ? line_n : LINES - 1u;
    return n > ROWS ? n - ROWS : 0u;
}

/* una estacion por fila: tono y velocidad en pequeno, y lo ultimo que ha dicho */
static void cw_row(uint32_t c)
{
    const Cwm_View *v = Cwm_Get(dec, c);
    const uint32_t y = ROW_Y + CW_H * c, n = v->n;
    char b[CWCOLS + 1u];
    ic_gfx_fill(0, y, 480, CW_H, IC_COL_BG);
    if (!n && !v->active)
        return;
    uint32_t k = n < CWCOLS ? n : CWCOLS;
    for (uint32_t i = 0; i < k; i++)
        b[i] = v->text[(n - k + i) % CWM_TEXT];
    b[k] = 0;
    ic_gfx_text(68, y, b, 2, v->active ? IC_COL_TEXT : IC_COL_TEXT_SUB);
    char *p = putn(b, v->hz);
    p = put(p, "Hz");
    *p = 0;
    ic_gfx_text(2, y + 3u, b, 1, IC_COL_TEXT_SUB);
    p = putn(b, v->wpm);
    *p = 0;
    if (v->wpm)
        ic_gfx_text(46, y + 3u, b, 1, IC_COL_TEXT_SUB);
}

static int cw_changed(uint32_t c)
{
    const Cwm_View *v = Cwm_Get(dec, c);
    if (seen[c].n == v->n && seen[c].on == v->active && seen[c].wpm == (uint32_t)v->wpm && seen[c].hz / 8u == (uint32_t)v->hz / 8u)
        return 0;
    seen[c].n = v->n;
    seen[c].on = v->active;
    seen[c].wpm = (uint32_t)v->wpm;
    seen[c].hz = (uint32_t)v->hz;
    return 1;
}

static void text_row(uint32_t i)
{
    const uint32_t n = line_n, b = back, first = n > ROWS + b ? n - ROWS - b : 0u;
    ic_gfx_fill(0, ROW_Y + ROW_H * i, 480, ROW_H, IC_COL_BG);
    if (first + i < n) {
        char t[COLS + 1u];
        memcpy(t, lines[(first + i) % LINES], COLS);
        t[COLS] = 0;
        ic_gfx_text(4, ROW_Y + ROW_H * i + 1u, t, 2, IC_COL_TEXT);
    }
}

static uint32_t bottom_seen;          /* 0: repintarlo todo */
static char status_seen[40];

static void bottom(void)
{
    char b[48], *p = b;
    const uint32_t up = back < max_back(), down = back != 0u, sale = tx_quiere || voz_estado == VOZ_EMITE,
                   now = 1u | up << 1 | down << 2 | tx_mem_ok << 3 | tx_mode << 4 | sale << 8;
    if (now != bottom_seen) {
        bottom_seen = now;
        status_seen[0] = 0;
        ic_gfx_fill(0, BOT_Y - 1u, 480, 272u - (BOT_Y - 1u), IC_COL_BG);
        if (!tx_mem_ok) {
            ic_gfx_text(4, BOT_Y + 5u, "SIN MEMORIA", 2, IC_COL_WARN);
            return;
        }
        ic_ui_button(4, BOT_Y, 118, 23, IC_BTN_DARK, IC_STATE_NORMAL, tx_mode ? olv_mode[tx_mode - 1u].name : "CW", 0);
        ic_ui_button(364, BOT_Y, 48, 23, IC_BTN_DARK, IC_STATE_NORMAL, "CLR", 0);
        if (tx_mode) {
            ic_ui_button(296, BOT_Y, 64, 23, IC_BTN_DARK, sale ? IC_STATE_ON_ORANGE : IC_STATE_NORMAL, sale ? "PARA" : "TX", 0);
            ic_ui_button(416, BOT_Y, 28, 23, IC_BTN_DARK, up ? IC_STATE_NORMAL : IC_STATE_OFF, 0, 0);
            ic_gfx_tri(424, (int)BOT_Y + 15, 436, (int)BOT_Y + 15, 430, (int)BOT_Y + 6, up ? IC_COL_TEXT : IC_COL_TEXT_OFF);
            ic_ui_button(448, BOT_Y, 28, 23, IC_BTN_DARK, down ? IC_STATE_NORMAL : IC_STATE_OFF, 0, 0);
            ic_gfx_tri(456, (int)BOT_Y + 7, 468, (int)BOT_Y + 7, 462, (int)BOT_Y + 16, down ? IC_COL_TEXT : IC_COL_TEXT_OFF);
        }
        return;
    }
    if (!tx_mem_ok)
        return;
    uint32_t live = 0;
    const char *const mal = tx_mode ? Voz_Texto() : "";
    if (tx_mode && voz_estado == VOZ_EMITE) {
        live = 1;
        p = put(p, "TX ");
        p = putn(p, (int32_t)(Otx_Letras() * 100u / (tx_len ? tx_len : 1u)));
        p = put(p, "%");
    } else if (tx_mode && tx_quiere) {
        p = put(p, "PREPARA SD");
    } else if (tx_file_err) {
        p = put(p, "SD NO GUARDA");
    } else if (mal[0] && !Olv_Get(dec)->sync) {
        p = put(p, mal);
    } else if (tx_mode) {
        const Olv_View *v = Olv_Get(dec);
        live = v->sync;
        p = put(p, live ? "" : "----");
        if (live) {
            p = putn(p, v->hz);
            p = put(p, "Hz Q");
            p = putn(p, v->snr10 > 999 ? 99 : v->snr10 / 10);
        }
    } else {
        for (uint32_t c = 0; c < CWM_CH; c++)
            live += Cwm_Get(dec, c)->active;
        p = putn(p, (int32_t)live);
        p = put(p, live == 1u ? " ESTACION" : " ESTACIONES");
    }
    *p = 0;
    if (!strcmp(b, status_seen))
        return;
    strcpy(status_seen, b);
    ic_gfx_fill(126, BOT_Y, tx_mode ? 168 : 236, 23, IC_COL_BG);
    ic_gfx_text(tx_mode ? 126 : 130, BOT_Y + 5u, b, 2, tx_file_err || mal[0] ? IC_COL_WARN : live ? IC_COL_TEXT : IC_COL_TEXT_SUB);
}

/* ---- teclado y transmision (hilo de pantalla) ---- */
static uint32_t kb_on, kb_lista;
static char titulo[40], kb_call[12];          /* aparte: uno a medio escribir no vale hasta el OK */

static void abre(void)
{
    static const char *const macros[TEC_MACROS] = { "CQ", "DE", "RST", "73" };
    pide_call = !Dat_Indicativo(my_call);
    if (pide_call) {
        strcpy(kb_call, my_call);
        Tec_Abre("TU INDICATIVO", kb_call, 11, "OK", 0);
        return;
    }
    char *p = put(titulo, "TX ");
    p = put(p, olv_mode[tx_mode - 1u].name);
    p = put(p, "  ");
    p = putn(p, (int32_t)tx_donde());
    p = put(p, " Hz  DE ");
    p = put(p, my_call);
    *p = 0;
    Tec_Abre(titulo, tx_edit, TXMAX, "ENVIAR", macros);
}

static void macro(uint32_t i)
{
    if (i == 0) {
        Tec_Pon("CQ CQ CQ DE "); Tec_Pon(my_call); Tec_Pon(" "); Tec_Pon(my_call); Tec_Pon(" "); Tec_Pon(my_call); Tec_Pon(" PSE K ");
    } else if (i == 1u) {
        Tec_Pon(" DE "); Tec_Pon(my_call); Tec_Pon(" ");
    } else if (i == 2u) {
        Tec_Pon(" UR RST 599 599 ");
    } else {
        Tec_Pon(" TNX QSO 73 DE "); Tec_Pon(my_call); Tec_Pon(" SK ");
    }
}

static void tecla_tactil(uint32_t x, uint32_t y)
{
    const int r = Tec_Toca(x, y);
    if (r >= TEC_MACRO) {
        macro((uint32_t)(r - TEC_MACRO));
    } else if (r == TEC_VOLVER) {
        Tec_Cierra();
    } else if (r == TEC_OK && pide_call) {
        if (Dat_Indicativo(kb_call)) {
            strcpy(my_call, kb_call);
            ask_save = 1;
            abre();
            kb_lista = 0;
        }
    } else if (r == TEC_OK && tx_edit[0] && voz_estado != VOZ_EMITE && tx_mode) {
        strcpy(tx_sale, tx_edit);
        tx_edit[0] = 0;
        tx_len = (uint32_t)strlen(tx_sale);
        tx_seg = Otx_Init(tx_mode - 1u, (int32_t)tx_donde(), tx_sale) / 8000u + 3u;
        tx_quiere = 1;
        Voz_Pide((tx_seg + 59u) / 60u * 60u);     /* de minuto en minuto: no rehacer el archivo cada vez */
        Tec_Cierra();
    }
}

/* 1: el teclado ocupa la pantalla */
static int teclado(void)
{
    if (kb_on && (!tec_abierto || !tx_on || !ic_input_grabbed())) {
        Tec_Cierra();
        ic_input_grab(0);
        kb_on = 0;
        ic_overlay_show(0);
        shown = 0;
        frame_due = 1;
        return 0;
    }
    if (!tec_abierto)
        return 0;
    if (!kb_on) {
        ic_input_grab(1);
        kb_on = 1;
        kb_lista = 0;
    }
    if (!kb_lista) {
        if (shown)
            ic_overlay_show(0);
        shown = 0;
        kb_lista = 1;
        Tec_Dibuja(1);
    } else if (Tec_Dibuja(0) && !shown) {
        ic_overlay_window(0, 272);
        ic_overlay_show(1);
        shown = 1;
    }
    return 1;
}

static void emision(void)
{
    Voz_Tick();
    if (!tx_quiere)
        return;
    if (!tx_on || voz_estado == VOZ_NADA) {
        tx_quiere = 0;
    } else if (voz_estado == VOZ_LISTA) {
        tx_quiere = 0;
        if (Voz_Empieza(Otx_Muestra, tx_seg))
            tx_eco = 1;
    }
}

uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    const uint32_t edge = k && k != prev;
    prev = k;
    if (!tx_on || !kb_on)
        return k;
    if (edge && k == IC_KEY_EXIT)
        Tec_Cierra();
    return 0;
}

void on_tick(void)
{
    static uint32_t mode_seen, rows_due;
    emision();
    if (!started) {
        started = 1;
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
        ic_log_u32("texto.thread", ic_thread_start(worker, 0, 12288));
    }
    if (!tx_ready || !ui_ok || ic_launcher_open())
        return;
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        frame_due = 1;
    }
    if (teclado())
        return;
    if (!tx_on || tx_hidden) {
        if (shown)
            ic_overlay_show(0);
        shown = 0;
        frame_due = 1;
        return;
    }
    if (frame_due || mode_seen != tx_mode) {
        frame_due = 0;
        mode_seen = tx_mode;
        ic_gfx_fill(0, TOP, 480, 120, IC_COL_BG);
        ic_gfx_fill(0, TOP, 480, 1, IC_COL_FRAME);
        rows_due = 0xFFu;
        bottom_seen = 0;
        bottom();
        ic_overlay_window(TOP, 120);
        ic_overlay_show(1);
        shown = 1;
        return;
    }
    if (++ticks >= 30u) {
        ticks = 0;
        bottom_due = 1;
    }
    if (bottom_due) {
        bottom_due = 0;
        bottom();
        return;
    }
    if (!tx_mem_ok)
        return;
    if (tx_mode) {
        if (text_gen != seen_gen || back != seen_back) {
            seen_gen = text_gen;
            seen_back = back;
            rows_due = 0xFFu;
        }
    } else {
        for (uint32_t c = 0; c < CWM_CH; c++)
            if (cw_changed(c))
                rows_due |= 1u << c;
    }
    const uint32_t n = tx_mode ? ROWS : CWM_CH;
    for (uint32_t k = 0; k < n; k++) {        /* una fila por vez, por turno */
        row_i = (row_i + 1u) % n;
        if (rows_due >> row_i & 1u) {
            rows_due &= ~(1u << row_i);
            if (tx_mode)
                text_row(row_i);
            else
                cw_row(row_i);
            return;
        }
    }
}

void on_touch(void)
{
    uint32_t x, y;
    const int t = ic_touch(&x, &y);
    const int press = t && !touching;
    touching = (uint32_t)t;
    if (kb_on) {
        if (press && shown && !ic_launcher_open())
            tecla_tactil(x, y);
        return;
    }
    if (!press || !tx_on || tx_hidden || ic_launcher_open() || ic_ui_mode_list_open() || y < BOT_Y - 2u)
        return;
    const uint32_t sale = tx_quiere || voz_estado == VOZ_EMITE;
    if (x < 124u) {
        if (!sale)
            ask_mode = 1;
    } else if (tx_mode && tx_mem_ok && x >= 294u && x < 362u) {
        if (sale) {
            tx_quiere = 0;
            Voz_Para();
        } else {
            abre();
        }
    } else if (x >= 362u && x < 414u) {
        ask_clear = 1;
    } else if (tx_mode && x >= 414u && x < 446u) {
        const uint32_t m = max_back();
        back = back + ROWS - 1u < m ? back + ROWS - 1u : m;
    } else if (tx_mode && x >= 446u) {
        back = back > ROWS - 1u ? back - (ROWS - 1u) : 0u;
    }
    bottom_due = 1;
}

/* La radio dibuja algo suyo en esa zona (menus, espectro): nos apartamos. */
void on_flip(const uint32_t *next)
{
    if (!tx_on || kb_on || !next || !*next || ic_ui_mode_list_open())
        return;
    const uint16_t *fb = (const uint16_t *)*next;
    const uint16_t bg = ic_screen_background(fb);
    uint32_t busy = 0;
    for (uint32_t y = TOP + 4u; y < 272u && !busy; y += 24u)
        busy = (uint32_t)ic_screen_row_drawn(fb, y, bg);
    tx_hidden = busy;
}

void on_launch(void)
{
    tx_on = !tx_on;
    ic_log(tx_on ? "texto.on" : "texto.off");
}

void on_stop(void)
{
    tx_on = 0;
    Voz_Para();
    ic_input_grab(0);
    ic_log("texto.stop");
}
