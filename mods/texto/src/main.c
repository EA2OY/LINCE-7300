/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - CW (seis a la vez), RTTY, PSK31 / PSK63, Olivia y Contestia para la IC-7300: enlaces con la radio, archivo y pantalla.
 *
 * on_audio corre en una interrupcion: solo enteros (48 kHz -> 12 kHz, media de 4) a un anillo.
 * El hilo descifra (cwmulti.c, teletipo.c, olivia.c) y escribe la SD; on_tick (hilo de pantalla de la radio) solo dibuja.
 */
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "cwmulti.h"
#include "olivia.h"
#include "olivia_tx.h"
#include "rsid.h"
#include "teletipo.h"
#include "../../comun/voz.h"
#include "../../comun/menu.h"
#include "../../comun/contacto.h"

#define RING    32768u              /* 2,7 s a 12 kHz; potencia de dos */
#define BLOCK   120u                /* 10 ms */
#define COLS    38u
#define LINES   64u                 /* historial; potencia de dos */
#define ROWS   vis_filas            /* 5, o 13 con la pantalla grande */
#define CWCOLS  34u
#define ROW_Y  vis_y
#define ROW_H   16u
#define CW_H    (vis_top ? 15u : 36u)
#define CARD    1024u
#define OLV0    (TTY_MODES + 1u)     /* 0: CW; 1-3: RTTY, PSK31, PSK63; de ahi en adelante, Olivia */
#define MODES   (OLV0 + OLV_MODES)

static int16_t *ring;
static volatile uint32_t wr;
static uint32_t rd, dec_n;
static int32_t dec_sum;
static char lines[LINES][COLS + 1u];
static volatile uint32_t line_n = 1, text_gen;
static uint32_t col;

volatile uint32_t tx_on, tx_ready, tx_mem_ok, tx_hidden, tx_mode, tx_saved, tx_lost, tx_file_err;
static volatile uint32_t tx_chars, ask_mode, new_mode, ask_clear, back;       /* back: lineas hacia atras desde el final */
static uint32_t cfg_log, cfg_center;
static volatile uint32_t lista, ask_elige, ask_mueve;                /* lista: RTTY y PSK, todas las estaciones; ask_elige: canal + 1 */
static volatile int32_t mueve_hz;

/* transmision: se edita tx_edit; al enviar pasa a tx_sale */
#define TXMAX 240u
static char tx_edit[TXMAX + 1u], tx_sale[TXMAX + 1u];
static volatile uint32_t tx_quiere, tx_eco, tx_seg;
static volatile int32_t tx_hz;                                       /* donde se oyo al ultimo; 0: el centro de siempre */
static uint32_t tx_len, quiere_tx;                                   /* quiere_tx: pulso TX y antes hay que poner el indicativo */
static void *dec;

/* RSID: 0 no, 1 al oirlo se pasa a ese modo, 2 ademas se emite antes de lo nuestro */
static const uint16_t rs_cod[MODES] = { 26, 39, 1, 2, 69, 70, 71, 72, 73, 75, 211, 55, 49 };
static void *rs_mem;
static volatile uint32_t rsid, ask_rsid, rs_aviso;                   /* rs_aviso: modo oido + 1 */
static volatile int32_t rs_hz;

/* CW: el manipulador de la radio, a trozos */
static uint32_t cw_de, cw_hasta, cw_t0, cw_dits, cw_para;
static int cw_h;                                                     /* la peticion en marcha, o 0 */
static uint32_t cw_sale;

static const char *nombre[MODES];
static const char *const clave[MODES] = { "CW", "RTTY", "PSK31", "PSK63", "OL8250", "OL16500", "OL321000", "OL8500", "OL161000", "OL4250", "OL642000", "CON4250", "CON8250" };
static const Olv_View *vista(void) { return tx_mode >= OLV0 ? Olv_Get(dec) : Tty_Get(dec); }
static uint32_t ver_lista(void) { return !tx_mode || (tx_mode < OLV0 && lista); }
static uint32_t saliendo(void) { return tx_quiere || cw_sale || voz_estado == VOZ_EMITE; }
static uint32_t emite(void) { return saliendo() || Con_Repite(); }        /* tambien entre un CQ repetido y el siguiente */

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
static uint32_t card_n, olv_open, viejo, sel_vista;

static void card_flush(void)
{
    /* El SDK lo lleva a \IC-7300 */
    const char *path = tx_mode >= OLV0 ? "C:\\IC-705\\OLIVIA.TXT" : tx_mode > TTY_RTTY + 1u ? "C:\\IC-705\\PSK.TXT" : tx_mode ? "C:\\IC-705\\RTTY.TXT" : "C:\\IC-705\\CW.TXT";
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
    p = put(p, T(" ppm  ", " wpm  "));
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
        stamp(vista()->hz);
        card_text(nombre[tx_mode]);
        card_put('\n');
        olv_open = 1;
        if (!viejo)
            show_char('\n');
        viejo = 0;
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

/* RTTY y PSK: la estacion elegida, letra a letra. Al cambiar de estacion llega primero lo ultimo que dijo la nueva */
static void on_tty(char c)
{
    if (sel_vista != Tty_Elegida(dec)) {
        sel_vista = Tty_Elegida(dec);
        olv_close();
    }
    if (Tty_Repite(dec)) {
        show_char(c);
        viejo = c != '\n';
        return;
    }
    on_olv(c);
}

/* y las demas, por lineas, solo al archivo */
static void on_tty_linea(uint32_t ch, int hz, const char *t)
{
    (void)ch;
    olv_close();
    stamp(hz);
    card_text(nombre[tx_mode]);
    card_text("  ");
    card_text(t);
    card_put('\n');
}

/* centro de lo que se emite: el de la estacion oida, si cabe en el paso de banda */
static uint32_t tx_donde(void)
{
    const int32_t half = tx_mode >= OLV0 ? olv_mode[tx_mode - OLV0].bw / 2 : 100, lo = 300 + half, hi = 2700 - half;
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
    stamp(tx_mode ? (int32_t)tx_donde() : (int32_t)ic_cw_pitch_hz());
    card_text(nombre[tx_mode]);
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
    else if (tx_mode < OLV0)
        Tty_Para(dec);
    olv_close();
    card_flush();
}

/* han avisado de un modo: se pasa a el, en el tono en que se ha oido. No a mitad de un contacto, ni con el menu o el teclado abiertos */
static void on_rsid(uint32_t k, int32_t hz)
{
    ic_log_u32("texto.rsid", k);
    ic_log_u32("texto.rsid_hz", (uint32_t)hz);
    if (Con_Su()[0] || Con_Repite() || Men_Abierto() || ask_mode)
        return;
    rs_hz = hz;
    rs_aviso = k + 1u;
}

static void enter_mode(void)
{
    const int hz = rs_hz ? (int)rs_hz : (int)cfg_center;
    rs_hz = 0;
    if (rs_mem)
        Rs_Init(rs_mem, rs_cod, MODES, on_rsid);
    tx_hz = 0;
    ask_elige = ask_mueve = sel_vista = viejo = 0;
    if (tx_mode >= OLV0)
        Olv_Init(dec, tx_mode - OLV0, hz, on_olv);
    else if (tx_mode)
        Tty_Init(dec, tx_mode - 1u, hz, on_tty, on_tty_linea);
    else
        Cwm_Init(dec, on_cw_line);
    if (tx_mode && hz != (int)cfg_center)
        tx_hz = hz;                           /* y ahi se contesta */
    rd = wr;
}

static void worker(void *arg)
{
    static float f[BLOCK];
    (void)arg;
    uint32_t was_on = 0, idle = 0;
    int16_t *const mem = (int16_t *)ic_alloc(RING * sizeof(int16_t));
    uint32_t pide = Cwm_Bytes() > Olv_Bytes() ? Cwm_Bytes() : Olv_Bytes();
    dec = ic_alloc(pide > Tty_Bytes() ? pide : Tty_Bytes());
    card = (char *)ic_alloc(CARD);
    rs_mem = ic_alloc(Rs_Bytes());            /* si no cabe, la app va sin RSID */
    tx_mem_ok = mem && card && dec;
    ic_settings_load();
    cfg_log = (uint32_t)ic_setting_int("log");
    cfg_center = (uint32_t)ic_setting_int("center");
    rsid = (uint32_t)ic_setting_int("rsid") % 3u;
    tx_mode = (uint32_t)ic_setting_int("mode") % MODES;
    Men_Carga();
    Con_Carga();
    nombre[0] = "CW";
    for (uint32_t i = 1; i < MODES; i++)
        nombre[i] = i < OLV0 ? tty_mode[i - 1u] : olv_mode[i - OLV0].name;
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
            Men_Hilo();
            Con_Hilo();
            if (tx_eco) {
                tx_eco = 0;
                eco();
            }
            if (voz_estado == VOZ_EMITE || cw_sale)      /* no oirse a si mismo */
                rd = wr;
            if (ask_rsid) {
                static const char *const v[3] = { "NO", "OIR", "OIRYTX" };
                ask_rsid = 0;
                if (rs_mem)
                    Rs_Init(rs_mem, rs_cod, MODES, on_rsid);
                ic_setting_set("rsid", v[rsid]);
                ic_log_u32("texto.ajustes", (uint32_t)ic_settings_save());
            }
            if (rs_aviso) {
                const uint32_t m = rs_aviso - 1u;
                rs_aviso = 0;
                if (m == tx_mode && m && m < OLV0) {         /* ya se estan leyendo todas las del paso de banda */
                    rs_hz = 0;
                } else if (!emite()) {
                    olv_close();
                    new_mode = m;
                    show_char('\n');
                    for (const char *p = "RSID: "; *p; p++)
                        show_char(*p);
                    for (const char *p = nombre[m]; *p; p++)
                        show_char(*p);
                    show_char('\n');
                    lista = 0;
                    ask_mode = 1;
                }
            }
            if (ask_mode) {
                ask_mode = 0;
                leave_mode();
                tx_mode = new_mode % MODES;
                enter_mode();
                ic_setting_set("mode", clave[tx_mode]);      /* la proxima vez, este */
                ic_log_u32("texto.ajustes", (uint32_t)ic_settings_save());
                text_gen++;
            }
            if (ask_mueve) {                  /* primero esto: los tonos que hay en la lista son los de antes */
                ask_mueve = 0;
                rd = wr;
                if (!tx_mode) {
                    Cwm_Mueve(dec, (float)mueve_hz);
                } else if (tx_mode < OLV0) {
                    Tty_Mueve(dec, (float)mueve_hz);
                    tx_hz = tx_hz ? tx_hz + mueve_hz : 0;
                }
            }
            if (ask_elige) {
                const uint32_t k = ask_elige - 1u;
                ask_elige = 0;
                if (tx_mode && tx_mode < OLV0) {
                    if (k != Tty_Elegida(dec)) {
                        memset(lines, 0, sizeof lines);
                        line_n = 1;
                        col = back = 0;
                    }
                    Tty_Elige(dec, k);
                    tx_hz = Tty_Get(dec)->hz;
                    text_gen++;
                }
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
                if (rs_mem && rsid)
                    Rs_Feed(rs_mem, f, BLOCK);
                if (tx_mode >= OLV0)
                    Olv_Feed(dec, f, BLOCK);
                else if (tx_mode)
                    Tty_Feed(dec, f, BLOCK);
                else
                    Cwm_Feed(dec, f, BLOCK);
            }
            if (tx_mode && vista()->sync)
                tx_hz = vista()->hz;
            if (tx_mode && olv_open && !vista()->sync)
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
void on_launch(void);
static uint32_t started, touching, ui_ok, shown, epoch, seen_gen, seen_back, ticks, row_i, bottom_due, frame_due = 1;
static struct { uint32_t n, hz, wpm, on; } seen[CWM_CH];

static void centra(int32_t hz), comprueba(void);
static uint32_t max_back(void)
{
    const uint32_t n = line_n < LINES - 1u ? line_n : LINES - 1u;
    return n > ROWS ? n - ROWS : 0u;
}

/* las estaciones de la lista: seis, en CW y en RTTY y PSK. Los dos anillos de letras son de 128 */
typedef struct { uint32_t active, n; int32_t hz, wpm; const char *text; } Fila;
_Static_assert(TTY_CH == CWM_CH && TTY_TEXT == CWM_TEXT, "la lista es la misma");
static Fila fila(uint32_t c)
{
    if (tx_mode) {
        const Tty_Can *t = Tty_Canal(dec, c);
        return (Fila){ t->v.sync, t->n, t->v.hz, 0, t->text };
    }
    const Cwm_View *v = Cwm_Get(dec, c);
    return (Fila){ v->active, v->n, v->hz, v->wpm, v->text };
}
static int32_t centro(void) { return tx_mode ? (int32_t)cfg_center : (int32_t)ic_cw_pitch_hz(); }

/* lo ultimo que ha dicho; con la pantalla grande, el renglon 0 es lo anterior al 1 y se corta siempre en el mismo sitio */
static void cw_trozo(const Fila *v, uint32_t cual, char b[CWCOLS + 1u])
{
    const uint32_t n = v->n;
    uint32_t k = n < CWCOLS ? n : CWCOLS, desde = n - k;
    if (!vis_top) {
        const uint32_t bajo = n > CWCOLS ? (n - 1u) / CWCOLS * CWCOLS : 0u;
        desde = cual ? bajo : bajo - (bajo ? CWCOLS : 0u);
        k = cual ? n - bajo : bajo ? CWCOLS : 0u;
    }
    for (uint32_t i = 0; i < k; i++)
        b[i] = v->text[(desde + i) % CWM_TEXT];
    b[k] = 0;
}

/* una estacion por fila: tono y velocidad en pequeno, y lo ultimo que ha dicho */
static void cw_row(uint32_t c)
{
    const Fila f = fila(c), *const v = &f;
    const uint32_t y = ROW_Y + CW_H * c, n = v->n;
    char b[CWCOLS + 1u];
    ic_gfx_fill(0, y, 480, CW_H, IC_COL_BG);
    if (!n && !v->active)
        return;
    if (!vis_top) {                                      /* pantalla grande: dos renglones por estacion */
        cw_trozo(v, 0, b);
        ic_gfx_text(68, y, b, 2, Col(v->active ? IC_COL_TEXT : IC_COL_TEXT_SUB));
    }
    cw_trozo(v, 1, b);
    ic_gfx_text(68, vis_top ? y : y + 17u, b, 2, Col(v->active ? IC_COL_TEXT : IC_COL_TEXT_SUB));
    char *p = putn(b, v->hz);
    p = put(p, "Hz");
    *p = 0;
    const int32_t lejos = v->hz - centro();
    ic_gfx_text(2, y + 3u, b, 1, Col(lejos > -20 && lejos < 20 ? 0xFF00C050u : IC_COL_TEXT_SUB));      /* verde: en su sitio */
    p = putn(b, v->wpm);
    *p = 0;
    if (v->wpm)
        ic_gfx_text(46, y + 3u, b, 1, Col(IC_COL_TEXT_SUB));
}

static int cw_changed(uint32_t c)
{
    const Fila f = fila(c), *const v = &f;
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
        ic_gfx_text(4, ROW_Y + ROW_H * i + 1u, t, 2, Col(IC_COL_TEXT));
    }
}

static uint32_t bottom_seen;          /* 0: repintarlo todo */
static char status_seen[40];

static void bottom(void)
{
    char b[48], *p = b;
    const uint32_t una = !ver_lista(), up = back < max_back(), down = back != 0u, sale = emite(),
                   now = 1u | up << 1 | down << 2 | tx_mem_ok << 3 | tx_mode << 4 | sale << 8 | una << 9;
    if (now != bottom_seen) {
        bottom_seen = now;
        status_seen[0] = 0;
        Bar_Dibuja(tx_mem_ok ? nombre[tx_mode] : 0, !tx_mem_ok ? 0 : sale ? T("PARA", "STOP") : "TX", sale, una ? (int)up : -1, una ? (int)down : -1);
        if (!tx_mem_ok)
            Bar_Estado(T("SIN MEMORIA", "NO MEMORY"), IC_COL_WARN);
        return;
    }
    if (!tx_mem_ok)
        return;
    uint32_t live = 0;
    const char *const mal = Voz_Texto();
    if (cw_sale || voz_estado == VOZ_EMITE) {
        live = 1;
        p = put(p, "TX ");
        p = putn(p, (int32_t)((cw_sale ? cw_de : tx_mode >= OLV0 ? Otx_Letras() : Ttx_Letras()) * 100u / (tx_len ? tx_len : 1u)));
        p = put(p, "%");
    } else if (tx_quiere) {
        p = put(p, T("PREPARA SD", "PREPARING SD"));
    } else if (Con_Repite()) {
        Con_Estado(p);
        p += strlen(p);
        live = 1;
    } else if (tx_file_err) {
        p = put(p, T("SD NO GUARDA", "SD NOT SAVING"));
    } else if (mal[0] && !(!ver_lista() && vista()->sync)) {
        p = put(p, mal);
    } else if (!ver_lista()) {
        const Olv_View *v = vista();
        live = v->sync;
        p = put(p, live ? "" : T("BUSCANDO", "SEARCHING"));
        if (live) {
            p = putn(p, v->hz);
            p = put(p, "Hz Q");
            p = putn(p, v->snr10 > 999 ? 99 : v->snr10 / (tx_mode < OLV0 ? 1 : 10));
        }
    } else {
        for (uint32_t c = 0; c < CWM_CH; c++)
            live += fila(c).active;
        p = putn(p, (int32_t)live);
        p = put(p, live == 1u ? T(" ESTACION", " STATION") : T(" ESTACIONES", " STATIONS"));
    }
    *p = 0;
    if (!strcmp(b, status_seen))
        return;
    strcpy(status_seen, b);
    Bar_Estado(b, tx_file_err || mal[0] ? IC_COL_WARN : live ? IC_COL_TEXT : IC_COL_TEXT_SUB);
}

/* ---- el menu ---- */
static const char *const ay_es[] = {
    "ARRIBA SALE EL TEXTO RECIBIDO. SE", "GUARDA EN LA SD, CARPETA IC-7300.",
    "BOTON DE LA IZQUIERDA: ELEGIR MODO.", "MENU, BANDA: CAMBIA LA FRECUENCIA.",
    "TX: SE ABRE EL TECLADO, ESCRIBE Y", "PULSA ENVIAR. PARA: CORTA LA EMISION.",
    "RTTY, PSK Y OLIVIA: RADIO EN USB.", "PSK: SI EL ALC SE MUEVE, BAJA POTENCIA.",
    "CW: RADIO EN CW Y CON BK-IN PUESTO.", "TOCA UN INDICATIVO: TEXTOS PARA EL.", "TOCA LOS HZ: LISTA DE ESTACIONES.", 0 };
static const char *const ay_en[] = {
    "RECEIVED TEXT IS SHOWN ABOVE AND SAVED", "ON THE SD CARD, FOLDER IC-7300.",
    "LEFT BUTTON: CHOOSE THE MODE.", "MENU, BAND: CHANGES THE FREQUENCY.",
    "TX: OPENS THE KEYBOARD. TYPE AND PRESS", "SEND. STOP: ENDS THE TRANSMISSION.",
    "RTTY, PSK AND OLIVIA: RADIO IN USB.", "PSK: IF ALC MOVES, LOWER THE POWER.",
    "CW: RADIO IN CW WITH BK-IN ON.", "TOUCH A CALLSIGN: TEXTS FOR IT.", "TOUCH THE HZ: LIST OF STATIONS.", 0 };
const Men_App men_app = { { ay_es, ay_en }, 1, 1 };

static const Men_Banda b_cw[] = { { "80 M", 3560000, MEN_CW }, { "40 M", 7030000, MEN_CW }, { "30 M", 10116000, MEN_CW }, { "20 M", 14060000, MEN_CW },
    { "17 M", 18086000, MEN_CW }, { "15 M", 21060000, MEN_CW }, { "12 M", 24906000, MEN_CW }, { "10 M", 28060000, MEN_CW } },
    b_rtty[] = { { "80 M", 3590000, MEN_USB }, { "40 M", 7045000, MEN_USB }, { "30 M", 10145000, MEN_USB }, { "20 M", 14085000, MEN_USB },
    { "17 M", 18105000, MEN_USB }, { "15 M", 21085000, MEN_USB }, { "12 M", 24925000, MEN_USB }, { "10 M", 28085000, MEN_USB } },
    b_psk[] = { { "160 M", 1838000, MEN_USB }, { "80 M", 3580000, MEN_USB }, { "40 M", 7040000, MEN_USB }, { "30 M", 10142000, MEN_USB }, { "20 M", 14070000, MEN_USB },
    { "17 M", 18100000, MEN_USB }, { "15 M", 21070000, MEN_USB }, { "12 M", 24920000, MEN_USB }, { "10 M", 28120000, MEN_USB } },
    b_olv[] = { { "80 M", 3581500, MEN_USB }, { "40 M", 7038500, MEN_USB }, { "30 M", 10141500, MEN_USB }, { "20 M", 14071500, MEN_USB }, { "20 M DX", 14106000, MEN_USB },
    { "17 M", 18101500, MEN_USB }, { "15 M", 21071500, MEN_USB }, { "12 M", 24921500, MEN_USB }, { "10 M", 28121500, MEN_USB } };
#define CUANTAS(t) (uint32_t)(sizeof t / sizeof *t)
uint32_t Men_Bandas(const Men_Banda **b)
{
    if (tx_mode >= OLV0) { *b = b_olv; return CUANTAS(b_olv); }
    if (tx_mode > 1u) { *b = b_psk; return CUANTAS(b_psk); }
    if (tx_mode) { *b = b_rtty; return CUANTAS(b_rtty); }
    *b = b_cw;
    return CUANTAS(b_cw);
}
uint32_t Men_Modos(const char *const **n) { *n = nombre; return MODES; }
uint32_t Men_ModoActual(void) { return tx_mode; }
const char *Men_Extra(uint32_t k)
{
    return !k ? T("BORRAR TEXTO", "CLEAR TEXT") : rsid == 2u ? T("RSID: OIR Y TX", "RSID: RX + TX") : rsid ? T("RSID: OIR", "RSID: RX") : T("RSID: NO", "RSID: OFF");
}

/* ---- teclado y transmision (hilo de pantalla) ---- */
static char titulo[64];

/* lo que se puede mandar: el manipulador de la radio y el codigo Baudot no tienen todos los signos */
static int vale(char c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
        return 1;
    return strchr(tx_mode ? "-'$!&#()\"/:;?,." : "/?.-,:'()=+\"@", c) != 0;
}

static void abre(void)
{
    quiere_tx = 1;
    if (Men_Pide())
        return;
    quiere_tx = 0;
    char *p = put(titulo, "TX ");
    p = put(p, nombre[tx_mode]);
    p = put(p, "  ");
    if (tx_mode) {
        p = putn(p, (int32_t)tx_donde());
        p = put(p, " Hz  DE ");
    } else {
        p = putn(p, (int32_t)ic_cw_wpm());
        p = put(p, T(" PPM  DE ", " WPM  DE "));
    }
    p = put(p, mi_call);
    if (Con_Su()[0]) {
        p = put(p, T("  A ", "  TO "));
        p = put(p, Con_Su());
    }
    *p = 0;
    Tec_Abre(titulo, tx_edit, TXMAX, T("ENVIAR", "SEND"), idioma ? con_boton_en : con_boton_es);
    if (tx_mode <= 1u)
        tec_vale = vale;
}

/* lo que se emite, con el RSID delante si se ha pedido */
static uint32_t rs_sale;
static int16_t muestra(int *fin)
{
    if (rs_sale) {
        int f = 0;
        const int16_t y = Rs_Muestra(&f);
        rs_sale = !f;
        return y;
    }
    return tx_mode >= OLV0 ? Otx_Muestra(fin) : Ttx_Muestra(fin);
}

static void envia(void)
{
    Con_Recorta(tx_edit);
    strcpy(tx_sale, tx_edit);
    Con_Enviado(tx_edit);
    tx_edit[0] = 0;
    tx_len = (uint32_t)strlen(tx_sale);
    if (!tx_mode) {
        cw_de = cw_hasta = cw_para = 0;
        cw_h = 0;
        voz_fin = 0;
        cw_sale = 1;
        return;
    }
    tx_seg = (tx_mode >= OLV0 ? Otx_Init(tx_mode - OLV0, (int32_t)tx_donde(), tx_sale) : Ttx_Init(tx_mode - 1u, (int32_t)tx_donde(), tx_sale)) / 8000u + 3u;
    rs_sale = rsid == 2u;
    if (rs_sale)
        tx_seg += (Rs_Emite(rs_cod[tx_mode], (int32_t)tx_donde()) + 7999u) / 8000u;
    tx_quiere = 1;
    Voz_Pide((tx_seg + 59u) / 60u * 60u);         /* de minuto en minuto: no rehacer el archivo cada vez */
}

/* ---- para contacto.inc ---- */
static const char *modo_adif(char sub[20])
{
    if (!tx_mode)
        return "CW";
    if (tx_mode == 1u)
        return "RTTY";
    if (tx_mode < OLV0) {
        strcpy(sub, clave[tx_mode]);                         /* PSK31, PSK63 */
        return "PSK";
    }
    if (!strncmp(nombre[tx_mode], "CON", 3))
        return "CONTESTI";
    strcpy(sub, "OLIVIA ");
    strcat(sub, nombre[tx_mode] + 3);
    return "OLIVIA";
}
static uint32_t hz_adif(void) { return (ic_tx_frequency_hz() ? ic_tx_frequency_hz() : ic_frequency_hz()) + (tx_mode ? tx_donde() : 0u); }
const Con_App con_app = { 0, "599", "C:\\IC-705\\TEXTOS.TXT", abre, envia, tx_edit, modo_adif, hz_adif };

/* lo que ha tocado en el menu o en el teclado */
static void del_menu(int r)
{
    if (Con_Menu(r))
        return;
    if (r >= MEN_TEC + TEC_MACRO) {
        Con_Macro((uint32_t)(r - MEN_TEC - TEC_MACRO));
    } else if (r == MEN_TEC + TEC_VOLVER) {
        Men_Cierra();
    } else if (r == MEN_TEC + TEC_OK) {
        if (tx_edit[0] && !emite()) {
            envia();
            Men_Cierra();
        }
    } else if (r == MEN_MODO && !emite()) {
        new_mode = men_valor;
        ask_mode = 1;
    } else if (r == MEN_EXTRA) {
        ask_clear = 1;
    } else if (r == MEN_EXTRA2) {
        rsid = (rsid + 1u) % 3u;
        ask_rsid = 1;
        Men_Abre(MP_MENU);                               /* se ve lo que ha quedado */
    } else if (r == MEN_APAGA) {
        on_launch();
    } else if (r == MEN_DATOS && quiere_tx) {
        abre();
    }
    if (!Men_Abierto())
        quiere_tx = 0;
}

/* puntos que dura un trozo en morse: para saber si la radio lo ha emitido entero */
static uint32_t puntos(const char *s, uint32_t n)
{
    static const char *const m[36] = { "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----.",
        ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.." };
    uint32_t d = 0;
    for (uint32_t i = 0; i < n; i++) {
        const char c = s[i], *q = c >= '0' && c <= '9' ? m[c - '0'] : c >= 'A' && c <= 'Z' ? m[c - 'A' + 10] : c == ' ' ? "" : "-..-.";
        d += c == ' ' ? 4u : 2u;
        for (; *q; q++)
            d += *q == '-' ? 4u : 2u;
    }
    return d;
}

static uint32_t reloj(void)                       /* segundos del dia */
{
    struct ic_clock t;
    ic_clock(&t);
    return t.hour * 3600u + t.min * 60u + t.sec;
}

static void cw_tick(void)
{
    if (!cw_sale)
        return;
    if (cw_h > 0) {
        if (cw_para || !tx_on)
            ic_tx_end(cw_h);
        const int st = ic_tx_state_of(cw_h);
        if (st == IC_TX_WAITING || st == IC_TX_ON)
            return;
        cw_h = 0;
        const uint32_t dura = (reloj() + 86400u - cw_t0) % 86400u + 2u, wpm = ic_cw_wpm();
        /* si la radio ha callado mucho antes de tiempo, la ha parado el operador: no seguir con el resto */
        const uint32_t cortada = wpm && dura * wpm * 10u < cw_dits * 9u;
        ic_log_u32("texto.cw_fin", (uint32_t)st);
        if (st != IC_TX_DONE || cw_para || cortada || !tx_on) {
            voz_fin = st == IC_TX_DONE && cortada && !cw_para ? IC_TX_E_STOPPED : st;
            cw_sale = 0;
            return;
        }
        cw_de = cw_hasta;
    }
    if (cw_para || !tx_on || cw_de >= tx_len) {
        cw_sale = 0;
        return;
    }
    if (ic_tx_state())                            /* entre trozo y trozo, que la radio acabe de volver a recepcion */
        return;
    /* un trozo: que quepa en 90 s a esta velocidad, y que acabe en un espacio */
    static char trozo[IC_TX_TEXT_MAX + 1];
    const uint32_t wpm = ic_cw_wpm() ? ic_cw_wpm() : 6u, max = 60u * wpm;       /* 72 s en puntos de 1,2 / wpm s */
    uint32_t n = 0, corte = 0;
    while (cw_de + n < tx_len && n < IC_TX_TEXT_MAX && puntos(tx_sale + cw_de, n + 1u) <= max)
        if (tx_sale[cw_de + n++] == ' ')
            corte = n;
    if (cw_de + n < tx_len && corte)
        n = corte;
    memcpy(trozo, tx_sale + cw_de, n);
    trozo[n] = 0;
    cw_dits = puntos(trozo, n);
    cw_hasta = cw_de + n;
    cw_t0 = reloj();
    const struct ic_tx_req r = { IC_TX_CW, 0, 0, IC_TX_CW_MAX_MS, 2000u, trozo };
    cw_h = ic_tx_request(&r);
    if (cw_h <= 0) {
        ic_log_u32("texto.cw_no", (uint32_t)cw_h);
        voz_fin = cw_h;
        cw_h = 0;
        cw_sale = 0;
    } else if (!cw_de) {
        ic_log("texto.cw_emite");
        tx_eco = 1;
    }
}

static void emision(void)
{
    Voz_Tick();
    cw_tick();
    Con_Tick(wr / 12000u, saliendo(), voz_fin && voz_fin != IC_TX_DONE);
    if (!tx_quiere)
        return;
    if (!tx_on || voz_estado == VOZ_NADA) {
        tx_quiere = 0;
    } else if (voz_estado == VOZ_LISTA) {
        tx_quiere = 0;
        if (Voz_Empieza(muestra, tx_seg))
            tx_eco = 1;
    }
}

uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    const uint32_t edge = k && k != prev;
    prev = k;
    if (!tx_on || !Men_Abierto())
        return k;
    if (edge && k == IC_KEY_EXIT)
        Men_Exit();
    return 0;
}

void on_tick(void)
{
    static uint32_t mode_seen, rows_due;
    emision();
    comprueba();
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
    if (Men_Pantalla(tx_on, &shown, &frame_due))
        return;
    if (!tx_on || tx_hidden) {
        if (shown)
            ic_overlay_show(0);
        shown = 0;
        frame_due = 1;
        return;
    }
    if (ic_text_pending())                    /* los rotulos los escribe la radio un poco despues: antes de repintar, que acabe */
        return;
    if (Vis_Cambia(emite())) {
        if (back > max_back())
            back = max_back();
        frame_due = 1;
    }
    if (frame_due || mode_seen != (tx_mode | ver_lista() << 8)) {
        frame_due = 0;
        mode_seen = tx_mode | ver_lista() << 8;
        Vis_Marco();
        rows_due = 0xFFFFu;
        bottom_seen = 0;
        bottom();
        Vis_Ensena();
        shown = 1;
        return;
    }
    if (Vis_Cabeza())
        return;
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
    if (!ver_lista()) {
        if (text_gen != seen_gen || back != seen_back) {
            seen_gen = text_gen;
            seen_back = back;
            rows_due = 0xFFFFu;
        }
    } else {
        for (uint32_t c = 0; c < CWM_CH; c++)
            if (cw_changed(c))
                rows_due |= 1u << c;
    }
    const uint32_t n = ver_lista() ? CWM_CH : ROWS;
    for (uint32_t k = 0; k < n; k++) {        /* una fila por vez, por turno */
        row_i = (row_i + 1u) % n;
        if (rows_due >> row_i & 1u) {
            rows_due &= ~(1u << row_i);
            if (ver_lista())
                cw_row(row_i);
            else
                text_row(row_i);
            return;
        }
    }
}

/* tocar los Hz de una estacion: la radio se mueve hasta que suena en el centro (en CW, en el tono de la radio, y asi se la
 * llama en su misma frecuencia). El SDK no dice si el tono sube o baja al mover el dial (depende del modo y de un ajuste
 * de la radio): se prueba, y si la estacion aparece al otro lado, se cambia y se recuerda. */
static int32_t lado[2] = { -1, 1 };                      /* CW: por debajo, como sale la radio de fabrica. RTTY y PSK: USB */
static uint32_t cen_quedan, cen_dial, cen_t;
static int32_t cen_d;

static int lleva(int32_t d, uint32_t desde)
{
    const uint32_t hz = desde + (uint32_t)(lado[tx_mode != 0u] * d);
    if (ic_radio_tune(hz))
        return 0;
    cen_dial = hz;
    ic_log_u32("texto.centra", hz);
    return 1;
}

static void centra(int32_t hz)
{
    const int32_t d = hz - centro();
    if (emite() || ask_mueve || (d < 10 && d > -10) || !lleva(d, ic_frequency_hz()))
        return;
    cen_d = d;
    cen_quedan = d > 60 || d < -60 ? 20u : 0u;           /* mas cerca no se distingue un lado del otro */
    cen_t = reloj();
    mueve_hz = -d;
    ask_mueve = 1;
}

static void comprueba(void)                              /* una vez por segundo */
{
    if (!cen_quedan || cen_t == reloj())
        return;
    cen_t = reloj();
    cen_quedan--;
    if (ic_frequency_hz() != cen_dial || !tx_on || emite() || tx_mode >= OLV0) {
        cen_quedan = 0;
        return;
    }
    if (ask_mueve || ask_mode)
        return;
    uint32_t mal = 0;
    for (uint32_t c = 0; c < CWM_CH; c++) {
        const Fila f = fila(c);
        const int32_t a = f.hz - centro(), b = a - 2 * cen_d;
        if (f.active && a > -30 && a < 30) {
            cen_quedan = 0;
            return;
        }
        mal |= f.active && b > -30 && b < 30;
    }
    if (mal) {
        lado[tx_mode != 0u] = -lado[tx_mode != 0u];
        cen_quedan = 0;
        if (lleva(2 * cen_d, cen_dial)) {
            mueve_hz = 0;
            ask_mueve = 1;
        }
    }
}

/* un toque en lo recibido: si hay un indicativo cerca, es el corresponsal, y salen los textos para contestarle */
static int toca_texto(uint32_t x, uint32_t y)
{
    char b[COLS + 1u];
    if (!ver_lista()) {
        const uint32_t i = (y - ROW_Y) / ROW_H, n = line_n, k = back, first = n > ROWS + k ? n - ROWS - k : 0u;
        for (uint32_t d = 0; d < 3u; d++) {                  /* esa linea, y si no, la de encima o la de debajo */
            const uint32_t l = d == 1u ? i - 1u : i + (d >> 1);
            if (l >= ROWS || first + l >= n)
                continue;
            memcpy(b, lines[(first + l) % LINES], COLS + 1u);
            b[COLS] = 0;
            if (Con_Toca(b, x < 4u ? 0u : (x - 4u) / 12u))
                return 1;
        }
        return 0;
    }
    const uint32_t c = (y - ROW_Y) / CW_H;
    if (c >= CWM_CH)
        return 0;
    const Fila f = fila(c), *const v = &f;
    const uint32_t n = v->n;
    if (!n && !v->active)
        return 0;
    if (x < 66u) {
        centra(v->hz);
        return 0;
    }
    if (tx_mode) {
        ask_elige = c + 1u;
        lista = 0;
        return 0;
    }
    cw_trozo(v, vis_top || (y - ROW_Y) % CW_H >= 17u, b);
    return Con_Toca(b, x < 68u ? 0u : (x - 68u) / 12u);
}

void on_touch(void)
{
    uint32_t x, y;
    const int t = ic_touch(&x, &y);
    const int press = t && !touching;
    touching = (uint32_t)t;
    Vis_Dedo(t && tx_on && !tx_hidden && shown && !ic_launcher_open());
    if (Men_Abierto()) {
        if (press && shown && !ic_launcher_open())
            del_menu(Men_Toca(x, y));
        return;
    }
    if (!press || !tx_on || tx_hidden || ic_launcher_open() || ic_ui_mode_list_open())
        return;
    if (Vis_Toca(y))
        return;
    const uint32_t m = max_back();
    switch (Bar_Toca(x, y)) {
    case BAR_NADA:
        if (y >= ROW_Y && tx_mem_ok && !saliendo() && toca_texto(x, y))
            Con_Para();
        return;
    case BAR_MODO:
        if (!emite() && tx_mem_ok)
            Men_Abre(MP_MODOS);
        break;
    case BAR_ESTADO:                                     /* una estacion, o la lista de todas */
        lista = tx_mode && tx_mode < OLV0 ? !lista : lista;
        break;
    case BAR_TX:
        if (!tx_mem_ok)
            break;
        if (emite()) {
            Con_Para();
            tx_quiere = 0;
            cw_para = 1;
            Voz_Para();
        } else {
            abre();
        }
        break;
    case BAR_UP:
        if (tx_mode)
            back = back + ROWS - 1u < m ? back + ROWS - 1u : m;
        break;
    case BAR_DOWN:
        back = back > ROWS - 1u ? back - (ROWS - 1u) : 0u;
        break;
    default:
        Men_Abre(MP_MENU);
    }
    bottom_due = 1;
}

/* La radio dibuja algo suyo en esa zona (menus, espectro): nos apartamos. */
void on_flip(const uint32_t *next)
{
    if (!tx_on || Men_Abierto() || !next || !*next || ic_ui_mode_list_open())
        return;
    const uint16_t *fb = (const uint16_t *)*next;
    const uint16_t bg = ic_screen_background(fb);
    uint32_t busy = 0;
    for (uint32_t y = VIS_LIBRE; y < 272u && !busy; y += 24u)
        busy = (uint32_t)ic_screen_row_drawn(fb, y, bg);
    tx_hidden = busy;
}

void on_launch(void)
{
    tx_on = !tx_on;
    Con_Para();
    ic_log(tx_on ? "texto.on" : "texto.off");
}

void on_stop(void)
{
    Con_Para();
    tx_on = 0;
    cw_para = 1;
    Voz_Para();
    ic_input_grab(0);
    ic_log("texto.stop");
}
