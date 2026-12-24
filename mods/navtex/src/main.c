/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - NAVTEX para la IC-7300: enlaces con la radio, hilo de trabajo y pantalla.
 *
 * on_audio corre en una interrupcion: solo enteros (48 kHz -> 12 kHz, media de 4) a un anillo.
 * El hilo pasa ese audio al decodificador de FENIX (navtex.c), guarda el texto y escribe la SD.
 * on_tick (hilo de pantalla de la radio) solo dibuja.
 */
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "navtex.h"
#include "digitext.h"
#include "../../comun/menu.h"

#define RING    16384u              /* 1,36 s a 12 kHz; potencia de dos */
#define BLOCK   120u                /* 10 ms */
#define COLS    38u
#define LINES   64u                 /* historial; potencia de dos */
#define ROWS    5u
#define TOP     152u
#define ROW_Y   155u
#define ROW_H   17u
#define CARD    1024u

static int16_t *ring;
static volatile uint32_t wr;
static uint32_t rd, dec_n;
static int32_t dec_sum;

/* Lineas de texto: solo escribe el hilo; line_n cuenta las terminadas mas la actual. */
static char lines[LINES][COLS + 1u];
static volatile uint32_t line_n = 1, text_gen;
static uint32_t col;

volatile uint32_t nv_on, nv_ready, nv_mem_ok, nv_hidden, nv_chars, nv_msgs, nv_errs, nv_locked, nv_saved, nv_lost;
static volatile int32_t nv_snr, nv_off;
static volatile uint32_t ask_clear, back;    /* back: lineas hacia atras desde el final */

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
    nv_chars++;
    text_gen++;
}

/* ---- tarjeta: solo los mensajes entre ZCZC y NNNN ---- */
static char *card;
static uint32_t card_n, in_msg, ended, cfg_log = 1, centro = 1700;
static char tail4[4];

static void card_flush(void)
{
    /* El SDK lo lleva a \IC-7300. Sin subcarpeta: el SDK no puede crearlas (abrir daria -5). */
    static const char path[] = "C:\\IC-705\\NAVTEX.TXT";
    if (!card_n)
        return;
    int h = ic_file_open(path, 2);
    if (h < 0)
        h = ic_file_open(path, 1);
    if (h >= 0) {
        if (ic_file_write(h, card, card_n) == (int)card_n)
            nv_saved++;
        ic_file_close(h);
    } else {
        ic_log_u32("navtex.file_err", (uint32_t)h);
    }
    card_n = 0;
}

static void card_put(char c)
{
    if (card_n + 2u > CARD)
        card_flush();
    if (c == '\n')
        card[card_n++] = '\r';
    card[card_n++] = c;
}

static void card_text(const char *s) { while (*s) card_put(*s++); }

static void card_end(void)
{
    if (in_msg) {
        card_put('\n');
        card_flush();
    }
    in_msg = 0;
}

static void card_char(char c)
{
    memmove(tail4, tail4 + 1, 3);
    tail4[3] = c;
    if (!memcmp(tail4, "NNNN", 4))
        ended = 1;
    else if (!memcmp(tail4, "ZCZC", 4))
        ended = 0;
    if (!cfg_log)
        return;
    if (!memcmp(tail4, "ZCZC", 4)) {
        char b[64], *p = b;
        struct ic_clock t;
        card_end();
        ic_clock(&t);
        p = put(p, "\n=== ");
        p = putn(p, t.year);
        *p++ = '-';
        p = put2(p, t.month);
        *p++ = '-';
        p = put2(p, t.day);
        *p++ = ' ';
        p = put2(p, t.hour);
        *p++ = ':';
        p = put2(p, t.min);
        p = put(p, "  dial ");
        p = putn(p, (int32_t)(ic_frequency_hz() / 1000u));
        *p++ = '.';
        *p++ = (char)('0' + ic_frequency_hz() / 100u % 10u);
        p = put(p, " kHz ===\nZCZC");
        *p = 0;
        in_msg = 1;
        card_text(b);
    } else if (in_msg) {
        card_put(c);
        if (!memcmp(tail4, "NNNN", 4))
            card_end();
    }
}

/* ---- audio ---- */
void on_audio(const int16_t *x)
{
    int16_t *const r = ring;
    if (!r || !nv_on)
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

static void drain(void)
{
    char b[32];
    int n;
    uint8_t code;
    int16_t v;
    while ((n = DigiText_Get(b, (int)sizeof b)) > 0)
        for (int i = 0; i < n; i++) {
            if (b[i] == '*') {                /* caracter irrecuperable */
                if (ended)
                    continue;                 /* tras NNNN la emisora calla: es solo ruido */
                nv_errs++;
            }
            show_char(b[i]);
            card_char(b[i]);
        }
    while (DigiText_GetStatus(&code, &v))
        if (code == NAVTEX_EVT_SYNC) {
            ended = 0;
            if (!v)
                card_end();                   /* senal perdida: guarda lo recibido */
        }
}

static void worker(void *arg)
{
    (void)arg;
    uint32_t was_on = 0;
    float f[BLOCK];
    int16_t *const mem = (int16_t *)ic_alloc(RING * sizeof(int16_t));
    card = (char *)ic_alloc(CARD);
    nv_mem_ok = mem && card;
    if (!nv_mem_ok)
        ic_log("navtex.no_memory");
    else
        ring = mem;
    ic_settings_load();
    cfg_log = (uint32_t)ic_setting_int("log");
    centro = (uint32_t)ic_setting_int("center");
    Navtex_SetCenterHz((float)centro);
    Navtex_Init();
    Men_Carga();
    nv_ready = 1;
    ic_log("navtex.ready");
    for (;;) {
        const uint32_t on = nv_on && nv_mem_ok;
        if (ic_module_stopping()) {
            if (nv_mem_ok)
                card_end();
            ic_log("navtex.worker_done");
            return;
        }
        if (on && !was_on) {
            rd = wr;
            ended = nv_errs = 0;
            Navtex_Init();
        }
        if (!on && was_on)
            card_end();
        was_on = on;
        if (on)
            Men_Hilo();
        if (ask_clear) {
            ask_clear = 0;
            back = 0;
            memset(lines, 0, sizeof lines);
            line_n = 1;
            col = 0;
            text_gen++;
        }
        if (on) {
            if (wr - rd > RING - 1024u) {     /* la SD tardo demasiado: se pierde audio */
                rd = wr - RING / 2u;
                nv_lost++;
            }
            while (wr - rd >= BLOCK) {
                for (uint32_t i = 0; i < BLOCK; i++)
                    f[i] = (float)ring[(rd + i) % RING] * (1.0f / 32768.0f);
                rd += BLOCK;
                Navtex_IsrRx12k(f, (int)BLOCK);
                Navtex_Step(1000);
                drain();
            }
            nv_locked = Navtex_IsLocked();
            nv_msgs = Navtex_MsgCount();
            nv_snr = (int32_t)Navtex_Snr();
            nv_off = Navtex_TuningOffsetHz();
        }
        ic_sleep_ms(20);
    }
}

/* ---- pantalla ---- */
enum { D_FRAME = 1u, D_ROWS = 2u, D_BOTTOM = 4u, D_ALL = 7u };
static uint32_t started, touching, ui_ok, shown, dirty = D_ALL, epoch, seen_gen, seen_back, ticks;

static uint32_t max_back(void)
{
    const uint32_t n = line_n < LINES - 1u ? line_n : LINES - 1u;
    return n > ROWS ? n - ROWS : 0u;
}

static uint32_t bottom_seen;          /* 0: repintarlo todo; asi los botones no parpadean */

static void frame(void)
{
    bottom_seen = 0;
    ic_gfx_fill(0, TOP, 480, 120, IC_COL_BG);
    ic_gfx_fill(0, TOP, 480, 1, IC_COL_FRAME);
}

static void rows(void)
{
    const uint32_t n = line_n, b = back;
    const uint32_t first = n > ROWS + b ? n - ROWS - b : 0u;
    for (uint32_t i = 0; i < ROWS; i++) {
        ic_gfx_fill(0, ROW_Y + ROW_H * i, 480, ROW_H, IC_COL_BG);
        if (first + i < n) {
            char t[COLS + 1u];
            memcpy(t, lines[(first + i) % LINES], COLS);
            t[COLS] = 0;
            ic_gfx_text(4, ROW_Y + ROW_H * i + 1u, t, 2, IC_COL_TEXT);
        }
    }
}

static char status_seen[48];

static void bottom(void)
{
    char b[48], *p = b;
    const uint32_t now = 1u | (back < max_back()) << 1 | (back != 0u) << 2 | nv_mem_ok << 3;
    if (now != bottom_seen) {
        bottom_seen = now;
        status_seen[0] = 0;
        Bar_Dibuja(0, 0, 0, nv_mem_ok ? back < max_back() : -1, nv_mem_ok ? back != 0u : -1);
        if (!nv_mem_ok)
            Bar_Estado(T("SIN MEMORIA", "NO MEMORY"), IC_COL_WARN);
    }
    if (!nv_mem_ok)
        return;
    p = put(p, nv_locked ? "SYNC " : "---- ");
    p = putn(p, nv_snr);
    p = put(p, "dB ");
    if (nv_off >= 0)
        *p++ = '+';
    p = putn(p, nv_off);
    p = put(p, T("Hz MSJ ", "Hz MSG "));
    p = putn(p, (int32_t)nv_msgs);
    p = put(p, " ERR ");
    p = putn(p, (int32_t)nv_errs);
    *p = 0;
    b[28] = 0;
    if (!strcmp(b, status_seen))
        return;
    strcpy(status_seen, b);
    ic_gfx_fill(0, BAR_Y, 344, BAR_H, IC_COL_BG);
    ic_gfx_text(4, BAR_Y + 7u, b, 2, nv_locked ? IC_COL_TEXT : IC_COL_TEXT_SUB);
}

/* ---- el menu ---- */
static const char *const ay_es[] = {
    "NAVTEX: AVISOS A LOS BARCOS, TIEMPO Y", "SEGURIDAD EN LA MAR.",
    "MENU, BANDA: 518 kHz EN INGLES; 490", "kHz, EN EL IDIOMA DE CADA PAIS.",
    "CADA ESTACION EMITE DIEZ MINUTOS CADA", "CUATRO HORAS. DE NOCHE SE OYEN MAS.",
    "LOS MENSAJES SE GUARDAN SOLOS EN LA", "SD: IC-7300, NAVTEX.TXT.", "LAS FLECHAS SUBEN Y BAJAN EL TEXTO.", 0 };
static const char *const ay_en[] = {
    "NAVTEX: WEATHER AND SAFETY MESSAGES", "FOR SHIPS.",
    "MENU, BAND: 518 kHz IS IN ENGLISH; 490", "kHz IN THE LANGUAGE OF EACH COUNTRY.",
    "EACH STATION SENDS FOR TEN MINUTES", "EVERY FOUR HOURS. BEST AT NIGHT.",
    "MESSAGES ARE SAVED ON THE SD CARD:", "IC-7300, NAVTEX.TXT.", "THE ARROWS SCROLL THE TEXT.", 0 };
const Men_App men_app = { { ay_es, ay_en }, 0 };
uint32_t Men_Bandas(const Men_Banda **b)          /* el dial es la frecuencia de la emisora menos el tono central */
{
    static Men_Banda t[3] = { { "518 kHz", 518000, MEN_USB }, { "490 kHz", 490000, MEN_USB }, { "4209.5 kHz", 4209500, MEN_USB } };
    static const uint32_t f[3] = { 518000, 490000, 4209500 };
    for (uint32_t i = 0; i < 3u; i++)
        t[i].hz = f[i] - centro;
    *b = t;
    return 3;
}
uint32_t Men_Modos(const char *const **n) { *n = 0; return 0; }
uint32_t Men_ModoActual(void) { return 0; }
const char *Men_Extra(uint32_t k) { return k ? 0 : T("BORRAR TEXTO", "CLEAR TEXT"); }

uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    const uint32_t edge = k && k != prev;
    prev = k;
    if (!nv_on || !Men_Abierto())
        return k;
    if (edge && k == IC_KEY_EXIT)
        Men_Exit();
    return 0;
}

void on_tick(void)
{
    if (!started) {
        started = 1;
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
        ic_log_u32("navtex.thread", ic_thread_start(worker, 0, 8192));
    }
    if (!nv_ready || !ui_ok || ic_launcher_open())
        return;
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        dirty = D_ALL;
    }
    static uint32_t repinta;
    if (Men_Pantalla(nv_on, &shown, &repinta))
        return;
    if (repinta) {
        repinta = 0;
        dirty = D_ALL;
    }
    if (!nv_on || nv_hidden) {
        if (shown) {
            ic_overlay_show(0);
            shown = 0;
        }
        dirty = D_ALL;
        return;
    }
    if (text_gen != seen_gen || back != seen_back) {
        seen_gen = text_gen;
        seen_back = back;
        dirty |= D_ROWS;
    }
    if (++ticks >= 30u) {
        ticks = 0;
        dirty |= D_BOTTOM;
    }
    if (ic_text_pending())                    /* los rotulos los escribe la radio un poco despues: antes de repintar, que acabe */
        return;
    if (dirty & D_FRAME) {
        frame();
        dirty = D_ROWS | D_BOTTOM;
    } else if (dirty & D_ROWS) {
        rows();
        dirty &= ~D_ROWS;
    } else if (dirty & D_BOTTOM) {
        bottom();
        dirty &= ~D_BOTTOM;
    }
    if (!shown && !dirty) {
        ic_overlay_window(TOP, 120);
        ic_overlay_show(1);
        shown = 1;
    }
}

void on_launch(void);

void on_touch(void)
{
    uint32_t x, y;
    const int t = ic_touch(&x, &y);
    const int press = t && !touching;
    touching = (uint32_t)t;
    if (Men_Abierto()) {
        const int k = press && shown && !ic_launcher_open() ? Men_Toca(x, y) : MEN_NADA;
        if (k == MEN_EXTRA)
            ask_clear = 1;
        else if (k == MEN_APAGA)
            on_launch();
        return;
    }
    if (!press || !nv_on || nv_hidden || ic_launcher_open() || ic_ui_mode_list_open())
        return;
    const uint32_t m = max_back();
    switch (Bar_Toca(x, y)) {
    case BAR_UP: back = back + ROWS - 1u < m ? back + ROWS - 1u : m; break;
    case BAR_DOWN: back = back > ROWS - 1u ? back - (ROWS - 1u) : 0u; break;
    case BAR_MENU: Men_Abre(MP_MENU); break;
    default: return;
    }
    dirty |= D_BOTTOM;
}

/* La radio dibuja algo suyo en esa zona (menus, espectro): nos apartamos. */
void on_flip(const uint32_t *next)
{
    if (!nv_on || Men_Abierto() || !next || !*next || ic_ui_mode_list_open())
        return;
    const uint16_t *fb = (const uint16_t *)*next;
    const uint16_t bg = ic_screen_background(fb);
    uint32_t busy = 0;
    for (uint32_t y = TOP + 4u; y < 272u && !busy; y += 24u)
        busy = (uint32_t)ic_screen_row_drawn(fb, y, bg);
    nv_hidden = busy;
}

void on_launch(void)
{
    nv_on = !nv_on;
    ic_log(nv_on ? "navtex.on" : "navtex.off");
}

void on_stop(void)
{
    nv_on = 0;
    ic_input_grab(0);
    ic_log("navtex.stop");
}
