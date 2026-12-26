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
#include "dsc.h"
#include "filtros.h"
#include "../../comun/menu.h"

#define RING    16384u              /* 1,36 s a 12 kHz; potencia de dos */
#define BLOCK   120u                /* 10 ms */
#define COLS    38u
#define LINES   64u                 /* historial; potencia de dos */
#define ROWS   vis_filas            /* 5, o 13 con la pantalla grande */
#define ROW_Y  vis_y
#define ROW_H   17u
#define CARD    1024u

static int16_t *ring;
static volatile uint32_t wr;
static uint32_t rd, dec_n;
static int32_t dec_sum;

/* Lineas de texto: solo escribe el hilo; line_n cuenta las terminadas mas la actual. */
static char lines[LINES][COLS + 1u];
static volatile uint32_t line_n = 1, text_gen;
static uint32_t col, lcol[LINES];          /* lcol: el color de cada linea */
static uint32_t color = IC_COL_TEXT;

volatile uint32_t nv_on, nv_ready, nv_mem_ok, nv_hidden, nv_chars, nv_msgs, nv_errs, nv_locked, nv_saved, nv_lost, nv_canal, nv_llamadas, nv_repes, nv_ocultos;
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
        {
            lcol[(line_n - 1u) % LINES] = color;
            lines[(line_n - 1u) % LINES][col++] = c;
        }
    }
    nv_chars++;
    text_gen++;
}

/* ---- tarjeta ---- */
static char *card;
static uint32_t card_n, cfg_log = 1, centro = 1700;
static const char *card_path;

static void card_flush(void)
{
    /* El SDK lo lleva a \IC-7300. Sin subcarpeta: el SDK no puede crearlas (abrir daria -5). */
    if (!card_n)
        return;
    int h = ic_file_open(card_path, 2);
    if (h < 0)
        h = ic_file_open(card_path, 1);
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
    if (!cfg_log)
        return;
    if (card_n + 2u > CARD)
        card_flush();
    if (c == '\n')
        card[card_n++] = '\r';
    card[card_n++] = c;
}

static void card_text(const char *s) { while (*s) card_put(*s++); }

static void card_cabeza(const char *path, uint32_t hz)   /* "=== fecha  frecuencia ===" */
{
    char b[64], *p = b;
    struct ic_clock t;
    card_flush();
    card_path = path;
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
    p = putn(p, (int32_t)(hz / 1000u));
    *p++ = '.';
    *p++ = (char)('0' + hz / 100u % 10u);
    p = put(p, " kHz ===\n");
    *p = 0;
    card_text(b);
}

/* ---- avisos ya recibidos enteros: no repetirlos en 72 horas ----
 * No basta la cabecera (dos estaciones lejanas comparten letra): tambien tiene que coincidir el principio del texto. */
#define VISTOS 64u
#define VT     24u
typedef struct { char cab[5], banda, t[VT + 1u]; uint32_t min; } Visto;
static Visto *vistos;
static uint32_t visto_n;
static const char VIS[] = "C:\\IC-705\\NAVTEX.VIS";

static uint32_t minutos(void)                            /* desde el ano 2000; meses de 31 dias: solo se restan */
{
    struct ic_clock t;
    ic_clock(&t);
    return ((((uint32_t)t.year - 2000u) * 12u + t.month) * 31u + t.day) * 1440u + t.hour * 60u + t.min;
}

static char banda_de(void)
{
    const uint32_t k = (ic_frequency_hz() + centro + 500u) / 1000u;
    return k == 518u ? '5' : k == 490u ? '4' : 'H';
}

static void vistos_lee(void)                             /* lineas "EA47 5 14567890 TEXTO" */
{
    char b[64], l[48];
    uint32_t n = 0;
    const int h = ic_file_open(VIS, 0);
    if (h < 0)
        return;
    for (int r; (r = ic_file_read(h, b, sizeof b)) > 0; )
        for (int i = 0; i < r; i++) {
            if (b[i] != '\n') {
                if (n + 1u < sizeof l && b[i] != '\r')
                    l[n++] = b[i];
                continue;
            }
            l[n] = 0;
            Visto *const v = &vistos[visto_n % VISTOS];
            if (n > 8u && l[4] == ' ' && l[6] == ' ') {
                uint32_t k = 7;
                memset(v, 0, sizeof *v);
                memcpy(v->cab, l, 4);
                v->banda = l[5];
                while (l[k] >= '0' && l[k] <= '9')
                    v->min = v->min * 10u + (uint32_t)(l[k++] - '0');
                if (l[k] == ' ')
                    strncpy(v->t, l + k + 1u, VT);
                visto_n++;
            }
            n = 0;
        }
    ic_file_close(h);
    ic_log_u32("navtex.vistos", visto_n);
}

static void vistos_guarda(void)
{
    char b[48];
    ic_file_delete(VIS);
    const int h = ic_file_open(VIS, 1);
    if (h < 0)
        return;
    for (uint32_t i = visto_n > VISTOS ? visto_n - VISTOS : 0u; i < visto_n; i++) {
        const Visto *const v = &vistos[i % VISTOS];
        char *p = put(b, v->cab);
        *p++ = ' '; *p++ = v->banda; *p++ = ' ';
        p = putn(p, (int32_t)v->min);
        *p++ = ' ';
        p = put(p, v->t);
        p = put(p, "\r\n");
        ic_file_write(h, b, (uint32_t)(p - b));
    }
    ic_file_close(h);
}

static Visto *visto_ya(const char *cab)
{
    const uint32_t m = minutos();
    const char k = banda_de();
    for (uint32_t i = 0; i < VISTOS && i < visto_n; i++)
        if (!memcmp(vistos[i].cab, cab, 4) && vistos[i].banda == k && m - vistos[i].min < 72u * 60u)
            return &vistos[i];
    return 0;
}

/* ---- el mensaje: de ZCZC a NNNN ---- */
enum { M_FUERA, M_CABEZA, M_TEXTO, M_DUDA, M_SUELTO };   /* M_DUDA: parece repetido; M_SUELTO: sin principio */
static uint32_t m_calla;
static uint32_t m_est, m_mudo, m_n, m_err, m_cab_n, m_t_n, m_buf_n, ended;      /* m_mudo: no ensenarlo */
static char m_cab[5], m_t[VT + 1u], m_buf[96], tail4[4];

static const char *tipo_de(char t)
{
    switch (t) {
    case 'A': return T("AVISO A LOS NAVEGANTES", "NAVIGATIONAL WARNING");
    case 'B': return T("AVISO DE TEMPORAL", "METEOROLOGICAL WARNING");
    case 'C': return T("HIELOS", "ICE REPORT");
    case 'D': return T("BUSQUEDA Y SALVAMENTO", "SEARCH AND RESCUE");
    case 'E': return T("PRONOSTICO DEL TIEMPO", "WEATHER FORECAST");
    case 'F': return T("SERVICIO DE PRACTICOS", "PILOT SERVICE");
    case 'G': return "AIS";
    case 'H': return "LORAN";
    case 'J': return T("NAVEGACION POR SATELITE", "SATELLITE NAVIGATION");
    case 'K': return T("OTRAS AYUDAS A LA NAVEGACION", "OTHER NAVIGATION AIDS");
    case 'L': return T("AVISO A LOS NAVEGANTES", "NAVIGATIONAL WARNING");
    case 'V': case 'W': case 'X': case 'Y': return T("SERVICIO ESPECIAL", "SPECIAL SERVICE");
    case 'Z': return T("NO HAY MENSAJES", "NO MESSAGES ON HAND");
    default:  return 0;
    }
}

static void show_text(const char *s) { while (*s) show_char(*s++); }

static void msg_fin(uint32_t entero)
{
    if (m_est == M_TEXTO || m_est == M_SUELTO || m_est == M_CABEZA || m_est == M_DUDA) {
        if (!entero)
            card_text(T("\n(INCOMPLETO)", "\n(INCOMPLETE)"));
        card_put('\n');
        card_flush();
    }
    if (entero && m_est == M_TEXTO && m_cab_n == 4u && m_n >= 20u && m_err * 25u <= m_n) {      /* bien recibido: hasta un 4 % de fallos */
        Visto *v = visto_ya(m_cab);
        if (!v)
            v = &vistos[visto_n++ % VISTOS];
        memset(v, 0, sizeof *v);
        strcpy(v->cab, m_cab);
        v->banda = banda_de();
        v->min = minutos();
        strcpy(v->t, m_t);
        vistos_guarda();
    }
    if (m_mudo || m_est == M_CABEZA)
        show_char('\n');
    m_est = M_FUERA;
    m_mudo = m_buf_n = m_cab_n = 0;
    color = IC_COL_TEXT;
}

static void msg_empieza(void)
{
    if (m_est != M_FUERA)
        msg_fin(0);                                      /* el anterior no llego a su final */
    m_mudo = m_buf_n = m_cab_n = m_n = m_err = m_t_n = 0;
    memset(m_cab, 0, sizeof m_cab);
    memset(m_t, 0, sizeof m_t);
    card_cabeza("C:\\IC-705\\NAVTEX.TXT", ic_frequency_hz());
    card_text("ZCZC");
    m_est = M_CABEZA;
}

/* la linea que explica el aviso, y el color de lo que sigue */
static void msg_titulo(const char *que)
{
    const char *const t = tipo_de(m_cab[1]);
    color = m_cab[1] == 'D' ? IC_COL_ORANGE : strchr("ABL", m_cab[1]) ? 0xFFFFC020u : IC_COL_TEXT;
    show_char(' ');
    show_text(m_cab);
    if (t) {
        show_char(' ');
        show_text(que ? que : t);
    }
    if (!que)
        show_char('\n');
}

static void msg_buf(uint32_t ver)                        /* suelta lo que estaba en espera */
{
    for (uint32_t i = 0; ver && i < m_buf_n; i++)
        show_char(m_buf[i]);
    m_buf_n = 0;
}

static void msg_char(char c)
{
    memmove(tail4, tail4 + 1, 3);
    tail4[3] = c;
    const uint32_t fin = !memcmp(tail4, "NNNN", 4), ini = !memcmp(tail4, "ZCZC", 4);
    if (m_calla) {                                       /* repetido: hasta su NNNN o el siguiente ZCZC */
        m_calla = !fin && !ini;
        if (!ini)
            return;
        show_text("ZCZ");
    }
    if (ini) {
        ended = 0;
        if (!m_mudo || m_est == M_FUERA)
            show_char(c);
        msg_empieza();
        return;
    }
    if (fin)
        ended = 1;
    if (m_est == M_FUERA) {
        show_char(c);
        if (ended)
            return;
        m_buf[m_buf_n++] = c;                            /* mensaje cogido a medias: si se lee bien, tambien vale */
        m_err += c == '*';
        if (m_buf_n < 60u)
            return;
        if (m_err <= 3u) {
            card_cabeza("C:\\IC-705\\NAVTEX.TXT", ic_frequency_hz());
            card_text(T("(SIN PRINCIPIO) ", "(NO BEGINNING) "));
            for (uint32_t i = 0; i < m_buf_n; i++)
                card_put(m_buf[i]);
            m_est = M_SUELTO;
        }
        m_buf_n = m_err = 0;
        return;
    }
    card_put(c);
    if (m_est == M_CABEZA) {
        const int vale = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '*';
        if (vale)
            m_cab[m_cab_n++] = c;
        if (m_cab_n < 4u && (vale || (c == ' ' && !m_cab_n)))
            return;
        m_est = M_TEXTO;
        if (m_cab_n < 4u) {                              /* cabecera rara: ensenarlo tal cual */
            show_char(' ');
            show_text(m_cab);
            show_char(c);
            return;
        }
        ic_log(m_cab);
        const uint32_t urge = m_cab[1] == 'D' || !strcmp(m_cab + 2, "00");      /* esos, siempre */
        if (!urge && visto_ya(m_cab))
            m_est = M_DUDA;
        else if (!urge && Fil_Oculto(m_cab[0], m_cab[1])) {
            msg_titulo(T("OCULTO", "HIDDEN"));
            color = IC_COL_TEXT_SUB;
            nv_ocultos++;
            m_mudo = 1;
        } else {
            msg_titulo(0);
        }
        return;
    }
    m_n++;
    m_err += c == '*';
    if (m_t_n < VT && (uint8_t)c > ' ')
        m_t[m_t_n++] = c;
    if (m_est == M_DUDA) {
        m_buf[m_buf_n++] = c;
        if (m_t_n < VT && m_buf_n < sizeof m_buf && !fin)
            return;
        const Visto *const v = visto_ya(m_cab);
        uint32_t mal = 0;
        for (uint32_t i = 0; v && i < VT; i++)
            mal += v->t[i] != m_t[i];
        m_est = M_TEXTO;
        if (v && mal <= 6u) {
            msg_titulo(T("REPETIDO", "REPEATED"));
            show_char('\n');
            color = IC_COL_TEXT;
            nv_repes++;
            m_mudo = 1;
            m_buf_n = card_n = 0;                        /* ya esta en la SD */
            m_est = M_FUERA;
            m_cab_n = 0;
            ended = 1;                                   /* callar hasta el proximo ZCZC */
            m_calla = !fin;
        } else if (Fil_Oculto(m_cab[0], m_cab[1])) {
            msg_titulo(T("OCULTO", "HIDDEN"));
            nv_ocultos++;
            m_mudo = 1;
            m_buf_n = 0;
        } else {
            msg_titulo(0);
            msg_buf(1);
        }
    } else if (!m_mudo) {
        show_char(c);
    }
    if (fin)
        msg_fin(1);
}

/* ---- DSC ---- */
static dsc_decoder_t *dsc;
static const uint32_t dsc_hz[6] = { 2187500, 4207500, 6312000, 8414500, 12577000, 16804500 };
static uint32_t dsc_canal(void)                          /* el canal DSC en el que esta la radio, o 0: NAVTEX */
{
    const uint32_t f = ic_frequency_hz() + centro;
    for (uint32_t i = 0; i < 6u; i++)
        if (f + 200u > dsc_hz[i] && f < dsc_hz[i] + 200u)
            return dsc_hz[i];
    return 0;
}

static void dsc_llega(const dsc_message_t *m, void *u)
{
    static const uint32_t colores[4] = { IC_COL_TEXT_SUB, IC_COL_TEXT, 0xFFFFC020u, IC_COL_ORANGE };
    static char l[DSC_LINEAS][39];
    char b[8];
    uint32_t clase;
    struct ic_clock t;
    (void)u;
    const uint32_t n = Dsc_Texto(m, idioma, nv_canal, l, &clase);
    ic_clock(&t);
    char *p = put2(b, t.hour);
    *p++ = ':';
    p = put2(p, t.min);
    *p++ = ' ';
    *p = 0;
    card_cabeza("C:\\IC-705\\DSC.TXT", nv_canal);
    color = colores[clase];
    show_char('\n');
    show_text(b);
    for (uint32_t i = 0; i < n; i++) {
        show_text(l[i]);
        show_char('\n');
        card_text(l[i]);
        card_put('\n');
    }
    color = IC_COL_TEXT;
    card_text("M.493:");                                 /* los caracteres, por si hay que mirarla con calma */
    for (int i = 0; i < m->n; i++) {
        card_put(' ');
        if (m->sym[i] < 0)
            card_put('?');
        else
            card_text((*putn(b, m->sym[i]) = 0, b));
    }
    card_put('\n');
    card_flush();
    nv_llamadas++;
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
            msg_char(b[i]);
        }
    while (DigiText_GetStatus(&code, &v))
        if (code == NAVTEX_EVT_SYNC) {
            ended = m_calla;
            if (!v && m_est != M_FUERA)
                msg_fin(0);                   /* senal perdida: guarda lo recibido */
            if (!v)
                m_buf_n = m_err = m_calla = 0;
        }
}

static void worker(void *arg)
{
    (void)arg;
    uint32_t was_on = 0;
    float f[BLOCK];
    int16_t *const mem = (int16_t *)ic_alloc(RING * sizeof(int16_t));
    card = (char *)ic_alloc(CARD);
    vistos = (Visto *)ic_alloc(VISTOS * sizeof(Visto));
    void *const mdsc = ic_alloc(dsc_decoder_bytes());
    nv_mem_ok = mem && card && vistos && mdsc;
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
    Fil_Carga();
    if (nv_mem_ok) {
        memset(vistos, 0, VISTOS * sizeof(Visto));
        vistos_lee();
    }
    nv_ready = 1;
    ic_log("navtex.ready");
    for (;;) {
        const uint32_t on = nv_on && nv_mem_ok;
        if (ic_module_stopping()) {
            if (nv_mem_ok && m_est != M_FUERA)
                msg_fin(0);
            ic_log("navtex.worker_done");
            return;
        }
        if (on && !was_on) {
            rd = wr;
            ended = nv_errs = m_calla = 0;
            nv_canal = dsc_canal();
            if (nv_canal)
                dsc = dsc_decoder_init(mdsc, (float)centro, dsc_llega, 0);
            Navtex_Init();
        }
        if (!on && was_on && m_est != M_FUERA)
            msg_fin(0);
        was_on = on;
        if (on) {
            Men_Hilo();
            Fil_Hilo();
            const uint32_t c = dsc_canal();
            if (c != nv_canal) {              /* de NAVTEX a DSC, al reves, o a otro canal */
                if (m_est != M_FUERA)
                    msg_fin(0);
                m_calla = ended = m_buf_n = nv_locked = 0;
                nv_canal = c;
                rd = wr;
                if (c)
                    dsc = dsc_decoder_init(mdsc, (float)centro, dsc_llega, 0);
                else
                    Navtex_Init();
                ic_log_u32("navtex.canal", c);
            }
        }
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
                if (nv_canal) {
                    dsc_decoder_process(dsc, f, (int)BLOCK);
                    continue;
                }
                Navtex_IsrRx12k(f, (int)BLOCK);
                Navtex_Step(1000);
                drain();
            }
            nv_locked = 0;
            if (!nv_canal)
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
static uint32_t started, touching, ui_ok, shown, dirty = D_ALL, epoch, seen_gen, seen_back, ticks, rows_due;

static uint32_t max_back(void)
{
    const uint32_t n = line_n < LINES - 1u ? line_n : LINES - 1u;
    return n > ROWS ? n - ROWS : 0u;
}

static uint32_t bottom_seen;          /* 0: repintarlo todo; asi los botones no parpadean */

static void frame(void)
{
    bottom_seen = 0;
    Vis_Marco();
    if (shown)                                           /* al cambiar de tamano */
        Vis_Ensena();
    rows_due = 0xFFFFu;
}

static void rows(void)
{
    const uint32_t n = line_n, b = back;
    const uint32_t first = n > ROWS + b ? n - ROWS - b : 0u;
    for (uint32_t i = 0, k = 0; i < ROWS && k < 5u; i++) {              /* cinco por vez */
        if (!(rows_due >> i & 1u))
            continue;
        rows_due &= ~(1u << i);
        k++;
        ic_gfx_fill(0, ROW_Y + ROW_H * i, 480, ROW_H, IC_COL_BG);
        if (first + i < n) {
            char t[COLS + 1u];
            memcpy(t, lines[(first + i) % LINES], COLS);
            t[COLS] = 0;
            ic_gfx_text(4, ROW_Y + ROW_H * i + 1u, t, 2, Col(lcol[(first + i) % LINES]));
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
    if (nv_canal) {
        p = put(p, "DSC ");
        p = putn(p, (int32_t)(nv_canal / 1000u));
        *p++ = '.';
        *p++ = (char)('0' + nv_canal / 100u % 10u);
        p = put(p, "  ");
        p = putn(p, (int32_t)nv_llamadas);
        p = put(p, T(" LLAMADAS", " CALLS"));
        *p = 0;
        goto escribe;
    }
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
escribe:
    b[28] = 0;
    if (!strcmp(b, status_seen))
        return;
    strcpy(status_seen, b);
    ic_gfx_fill(0, BAR_Y, 344, BAR_H, IC_COL_BG);
    ic_gfx_text(4, BAR_Y + 7u, b, 2, Col(nv_locked || nv_canal ? IC_COL_TEXT : IC_COL_TEXT_SUB));
}

/* ---- el menu ---- */
static const char *const ay_es[] = {
    "NAVTEX: AVISOS A LOS BARCOS. 518 kHz EN", "INGLES; 490, EN EL IDIOMA DEL PAIS.",
    "CADA ESTACION EMITE DIEZ MINUTOS CADA", "CUATRO HORAS. DE NOCHE SE OYEN MAS.",
    "NARANJA: SALVAMENTO. AMARILLO: TEMPORAL", "O PELIGRO. LO REPETIDO NO SE REPITE.",
    "DSC: LLAMADAS DE BARCOS Y COSTERAS, Y", "DE SOCORRO. CASI TODAS SON PRUEBAS.",
    "SE GUARDAN EN NAVTEX.TXT Y DSC.TXT.", "SOLO PARA ESCUCHAR: NO SUSTITUYE AL", "EQUIPO DE SEGURIDAD DE UN BARCO.", 0 };
static const char *const ay_en[] = {
    "NAVTEX: SAFETY MESSAGES FOR SHIPS. 518", "kHz IN ENGLISH; 490, LOCAL LANGUAGE.",
    "EACH STATION SENDS FOR TEN MINUTES", "EVERY FOUR HOURS. BEST AT NIGHT.",
    "ORANGE: RESCUE. YELLOW: GALE OR DANGER.", "REPEATED MESSAGES ARE SHOWN ONCE.",
    "DSC: CALLS FROM SHIPS AND COASTS, ALSO", "DISTRESS. MOST OF THEM ARE TESTS.",
    "SAVED IN NAVTEX.TXT AND DSC.TXT.", "FOR LISTENING ONLY: IT DOES NOT REPLACE", "THE SAFETY EQUIPMENT OF A SHIP.", 0 };
const Men_App men_app = { { ay_es, ay_en }, 0, 1 };
uint32_t Men_Bandas(const Men_Banda **b)          /* el dial es la frecuencia de la emisora menos el tono central */
{
    static Men_Banda t[9] = { { "NAVTEX 518", 518000, MEN_USB }, { "NAVTEX 490", 490000, MEN_USB }, { "NAVTEX 4209", 4209500, MEN_USB },
        { "DSC 2187", 0, MEN_USB }, { "DSC 4207", 0, MEN_USB }, { "DSC 6312", 0, MEN_USB }, { "DSC 8414", 0, MEN_USB }, { "DSC 12577", 0, MEN_USB }, { "DSC 16804", 0, MEN_USB } };
    static const uint32_t f[3] = { 518000, 490000, 4209500 };
    for (uint32_t i = 0; i < 9u; i++)
        t[i].hz = (i < 3u ? f[i] : dsc_hz[i - 3u]) - centro;
    *b = t;
    return 9;
}
uint32_t Men_Modos(const char *const **n) { *n = 0; return 0; }
uint32_t Men_ModoActual(void) { return 0; }
const char *Men_Extra(uint32_t k) { return k ? T("FILTROS", "FILTERS") : T("BORRAR TEXTO", "CLEAR TEXT"); }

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
        ic_log_u32("navtex.thread", ic_thread_start(worker, 0, 16384));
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
        rows_due = 0xFFFFu;
    }
    if (++ticks >= 30u) {
        ticks = 0;
        dirty |= D_BOTTOM;
    }
    if (ic_text_pending())                    /* los rotulos los escribe la radio un poco despues: antes de repintar, que acabe */
        return;
    if (Vis_Cambia(0)) {
        if (back > max_back())
            back = max_back();
        dirty = D_ALL;
    }
    if (dirty & D_FRAME) {
        frame();
        dirty = D_ROWS | D_BOTTOM;
    } else if (Vis_Cabeza()) {
        return;
    } else if (dirty & D_ROWS) {
        rows();
        rows_due &= (1u << ROWS) - 1u;
        if (!rows_due)
            dirty &= ~D_ROWS;
    } else if (dirty & D_BOTTOM) {
        bottom();
        dirty &= ~D_BOTTOM;
    }
    if (!shown && !dirty) {
        Vis_Ensena();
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
    Vis_Dedo(t && nv_on && !nv_hidden && shown && !ic_launcher_open());
    if (Men_Abierto()) {
        const int k = press && shown && !ic_launcher_open() ? Men_Toca(x, y) : MEN_NADA;
        if (k == MEN_EXTRA)
            ask_clear = 1;
        else if (k == MEN_EXTRA2)
            Fil_Abre();
        else if (k == MEN_APAGA)
            on_launch();
        return;
    }
    if (!press || !nv_on || nv_hidden || ic_launcher_open() || ic_ui_mode_list_open())
        return;
    if (Vis_Toca(y))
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
    for (uint32_t y = VIS_LIBRE; y < 272u && !busy; y += 24u)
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
