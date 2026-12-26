/* SPDX-License-Identifier: GPL-3.0-or-later
 * EA2OY - JTTY para la IC-7300: mensajes, archivo, emision y pantalla.
 *
 * on_audio corre en una interrupcion: solo enteros (48 kHz -> 8 kHz, media de 6) a un anillo de 8 s.
 * No hay turnos: el hilo de la app busca tramas cada cuarto de segundo (jt_rx.c), y se transmite en cuanto la radio esta lista. */
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "jtty.h"
#include "../../comun/voz.h"
#include "../../comun/menu.h"
#include "../../comun/contacto.h"

#define COLS   38u
#define TCOLS  34u                  /* las cuatro primeras, para el SNR */
#define ROWS   vis_filas            /* 5, o 13 con la pantalla grande */
#define ROW_Y  vis_y
#define ROW_H  17u
#define MSGS   40u
#define VOZ_S  34u                  /* la mas larga: 16 tramas, 30,2 s, y lo que tarde la radio */

static int16_t *anillo;
static volatile uint32_t wr;
static uint32_t dec_n, cfg_log;
static int32_t dec_sum;

/* ---- los mensajes. Los escribe el hilo; la pantalla solo lee: txt acaba siempre en 0 ---- */
typedef struct {
    char txt[JTTY_MSG_MAX + 1u];
    float hz;
    int16_t snr;
    uint8_t propio, abierto, para_mi, cq;
    uint32_t id;                    /* el del receptor */
    uint32_t seg;                   /* cuando se oyo */
} Msg;
static Msg *msgs;
static volatile uint32_t msg_n, text_gen;

volatile uint32_t jt_on, jt_ready, jt_mem_ok, jt_hidden, jt_leidos, jt_file_err, jt_ocupa, jt_tope;
static volatile uint32_t ask_clear, back, ver;                       /* ver: 0 todo, 1 solo CQ y lo mio */

/* ---- la emision ---- */
static char tx_edit[JTTY_MSG_MAX + 1u], tx_sale[JTTY_MSG_MAX + 1u];
static jtty_payload_t tx_t[JTTY_MAX_FRAMES];
static volatile uint32_t tx_pide, tx_n, tx_apunta, tx_para, tx_acaba, tx_seg;       /* tx_acaba: ya no se emite, olvidar lo oido mientras */
static float tx_hz, tx_fijo;                                         /* tx_fijo: donde esta la estacion tocada; 0: buscar hueco */
static uint32_t quiere_tx;
static uint32_t saliendo(void) { return tx_pide || tx_n || voz_estado == VOZ_EMITE; }
static uint32_t emite(void) { return saliendo() || Con_Repite(); }        /* tambien entre un CQ repetido y el siguiente */

static const char *const nombre[2][2] = { { "TODO", "CQ Y PARA MI" }, { "ALL", "CQ AND MINE" } };
static const char *const corto[2][2] = { { "TODO", "CQ Y YO" }, { "ALL", "CQ+MINE" } };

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

static char *putsnr(char *p, int v)
{
    *p++ = v < 0 ? '-' : '+';
    return put2(p, (uint32_t)(v < 0 ? -v : v));
}

/* ---- tarjeta ---- */
/* "2026-12-24 05:12  7078.00 kHz  1234 Hz  -12 dB  CQ EA1ABC CQ" */
static void guarda(const Msg *m)
{
    static const char path[] = "C:\\IC-705\\JTTY.TXT";
    static char b[JTTY_MSG_MAX + 100u];
    struct ic_clock t;
    char *p = b;
    if (!cfg_log)
        return;
    ic_clock(&t);
    p = putn(p, t.year); *p++ = '-';
    p = put2(p, t.month); *p++ = '-';
    p = put2(p, t.day); *p++ = ' ';
    p = put2(p, t.hour); *p++ = ':';
    p = put2(p, t.min); p = put(p, "  ");
    p = putn(p, (int32_t)(ic_frequency_hz() / 1000u)); *p++ = '.';
    p = put2(p, ic_frequency_hz() / 10u % 100u); p = put(p, " kHz  ");
    p = putn(p, (int32_t)(m->hz + 0.5f)); p = put(p, " Hz  ");
    if (m->propio) {
        p = put(p, "TX  ");
    } else {
        p = putsnr(p, m->snr);
        p = put(p, " dB  ");
    }
    p = put(p, m->txt);
    p = put(p, "\r\n");
    int h = ic_file_open(path, 2), ok = 0;
    if (h < 0)
        h = ic_file_open(path, 1);
    if (h >= 0) {
        ok = ic_file_write(h, b, (uint32_t)(p - b)) == (int)(p - b);
        ok = ic_file_close(h) == 0 && ok;
    }
    if (!ok)
        ic_log_u32("jtty.file_err", (uint32_t)h);
    jt_file_err = !ok;
}

/* ---- los mensajes ---- */
static int lleva(const char *s, const char *q)                       /* la palabra q, entera */
{
    const uint32_t n = (uint32_t)strlen(q);
    while (n && *s) {
        if (!strncmp(s, q, n) && (!s[n] || s[n] == ' '))
            return 1;
        while (*s && *s != ' ') s++;
        while (*s == ' ') s++;
    }
    return 0;
}

static Msg *nuevo(void)
{
    Msg *const m = &msgs[msg_n % MSGS];
    memset(m, 0, sizeof *m);
    m->seg = wr / 8000u;
    msg_n++;
    return m;
}

static void oido(const Jt_Msg *j)                                    /* del receptor: cada trama, y al acabar */
{
    Msg *m = 0;
    for (uint32_t i = msg_n; i-- && i + MSGS >= msg_n && !m; )
        if (msgs[i % MSGS].id == j->id)
            m = &msgs[i % MSGS];
    if (!m) {
        m = nuevo();
        m->id = j->id;
        jt_leidos++;
    }
    const uint32_t era = m->abierto || !m->txt[0];
    strcpy(m->txt, j->text);
    m->hz = j->hz;
    m->snr = j->snr;
    m->abierto = !j->acabado;
    m->para_mi = (uint8_t)lleva(m->txt, mi_call);
    m->cq = (uint8_t)lleva(m->txt, "CQ");
    if (j->acabado && era) {
        if (j->hueco && strlen(m->txt) + 4u <= JTTY_MSG_MAX)
            strcat(m->txt, " [?]");                                  /* le falta un trozo */
        guarda(m);
    }
    text_gen++;
}

/* donde llamar: el sitio libre mas cercano al de costumbre de cada uno */
static float hueco(void)
{
    uint32_t h = 7;
    for (const char *p = mi_call; *p; p++)
        h = h * 31u + (uint8_t)*p;
    const int quiere = 1000 + (int)(h % 11u) * 100;
    for (int d = 0; d < 1500; d += 50)
        for (int k = 0; k < 2; k++) {
            const int f = k ? quiere - d : quiere + d;
            uint32_t libre = f >= 500 && f <= 2400;
            for (uint32_t i = 0; i < MSGS && libre; i++) {
                const float e = msgs[i].hz - (float)f;
                if (msgs[i].txt[0] && !msgs[i].propio && wr / 8000u - msgs[i].seg < 90u && e < 160.0f && e > -160.0f)
                    libre = 0;
            }
            if (libre)
                return (float)f;
        }
    return (float)quiere;
}

/* ---- audio ---- */
void on_audio(const int16_t *x)
{
    int16_t *const r = anillo;
    if (!r || !jt_on)
        return;
    uint32_t w = wr, k = dec_n;
    int32_t sum = dec_sum;
    for (uint32_t i = 0; i < IC_AUDIO_RX_BLOCK; i++) {
        sum += x[i];
        if (++k == 6u) {
            r[w++ % JT_ANILLO] = (int16_t)(sum / 6);
            sum = 0;
            k = 0;
        }
    }
    dec_sum = sum;
    dec_n = k;
    wr = w;
}

/* ---- el hilo ---- */
static void worker(void *arg)
{
    (void)arg;
    uint32_t was_on = 0;
    int16_t *const mem = (int16_t *)ic_alloc(JT_ANILLO * sizeof(int16_t));
    void *const rx = ic_alloc(Jt_Bytes());
    msgs = (Msg *)ic_alloc(MSGS * sizeof(Msg));
    ic_settings_load();
    cfg_log = (uint32_t)ic_setting_int("log");
    Men_Carga();
    Con_Carga();
    jt_mem_ok = mem && rx && msgs;
    if (jt_mem_ok) {
        memset(rx, 0, Jt_Bytes());
        memset(msgs, 0, MSGS * sizeof(Msg));
        Jt_Init(rx, mem, oido);
        anillo = mem;
    } else {
        ic_log("jtty.no_memory");
    }
    jt_ready = 1;
    ic_log("jtty.ready");
    for (;;) {
        const uint32_t on = jt_on && jt_mem_ok;
        if (ic_module_stopping() || (!on && was_on)) {
            if (was_on)
                Jt_Olvida(wr);                                       /* cierra y guarda los que estaban a medias */
            Voz_Cierra();
            tx_n = tx_pide = 0;
            if (ic_module_stopping()) {
                ic_log("jtty.worker_done");
                return;
            }
        }
        if (on && !was_on)
            Jt_Olvida(wr);
        was_on = on;
        if (on) {
            static uint32_t dial;
            Voz_Hilo();
            Men_Hilo();
            Con_Hilo();
            if (tx_apunta) {                                         /* lo que acaba de salir al aire */
                Msg *const m = nuevo();
                m->hz = tx_hz;
                m->propio = 1;
                strcpy(m->txt, tx_sale);
                tx_apunta = 0;
                guarda(m);
                text_gen++;
            }
            if (ask_clear) {
                ask_clear = 0;
                Jt_Olvida(wr);
                back = 0;
                msg_n = 0;
                memset(msgs, 0, MSGS * sizeof(Msg));
                text_gen++;
            }
            if (tx_pide) {
                const uint32_t n = (uint32_t)jtty_pack_text(tx_sale, tx_t, tx_sale, sizeof tx_sale);
                ic_log_u32("jtty.tramas", n);
                if (n && !tx_para) {
                    tx_hz = tx_fijo > 0 ? tx_fijo : hueco();
                    Voz_Pide(VOZ_S);
                    tx_n = n;
                }
                tx_pide = 0;
            }
            if (ic_frequency_hz() != dial || tx_acaba) {             /* lo de otra frecuencia, o lo nuestro, no se mezcla */
                dial = ic_frequency_hz();
                tx_acaba = 0;
                Jt_Olvida(wr);
            }
            if (voz_estado != VOZ_EMITE) {
                static uint32_t t0, van;
                const uint32_t a = wr;
                Jt_Vuelta(&wr);
                van += wr - a;
                if (wr - t0 >= 32000u) {                             /* cuanto trabaja, en tanto por ciento, cada 4 s */
                    jt_ocupa = van / ((wr - t0) / 100u);
                    if (jt_ocupa > jt_tope && wr - t0 < 48000u)
                        jt_tope = jt_ocupa;
                    t0 = wr;
                    van = 0;
                }
            }
        }
        ic_sleep_ms(20);
    }
}

/* ---- transmitir (hilo de pantalla) ---- */
static int16_t fuente(int *fin) { return Jt_Muestra(fin); }

static void emision(void)
{
    static uint32_t salia;
    Voz_Tick();
    if (salia && voz_estado != VOZ_EMITE) {
        salia = 0;
        tx_n = 0;
        tx_acaba = 1;
    }
    if ((tx_para && !tx_pide) || (tx_n && !jt_on)) {                 /* si aun se prepara, lo mira el hilo */
        tx_para = 0;
        tx_n = 0;
        Voz_Para();
    }
    if (!tx_n || salia || voz_estado == VOZ_PREPARA)
        return;
    if (voz_estado == VOZ_NADA) {
        tx_n = 0;
        return;
    }
    const uint32_t s = Jt_Emite(tx_t, tx_n, tx_hz) / 8000u + 1u;
    if (!Voz_Empieza(fuente, VOZ_S)) {
        tx_n = 0;
        return;
    }
    tx_seg = s;
    salia = 1;
    tx_apunta = 1;
}

/* ---- pantalla ---- */
void on_launch(void);
static uint32_t started, touching, ui_ok, shown, epoch, seen_gen, seen_back, ticks, row_i, bottom_due, frame_due = 1;
static uint8_t fila_msg[VIS_MAX];                                       /* 1 + mensaje de cada fila; 0: ninguna */
static uint8_t fila_de[VIS_MAX];                                        /* desde que letra */

static uint32_t se_ve(const Msg *m) { return !ver || m->propio || m->para_mi || m->cq; }

/* el trozo de s que va en una fila: letras; *sig: donde empieza la siguiente */
static uint32_t corte(const char *s, uint32_t *sig)
{
    uint32_t n = 0, esp = 0;
    while (s[n] && n < TCOLS) {
        if (s[n] == ' ')
            esp = n;
        n++;
    }
    if (s[n] && s[n] != ' ' && esp > TCOLS / 2u)
        n = esp;
    *sig = n;
    while (s[*sig] == ' ')
        ++*sig;
    return n;
}

static uint32_t filas(const Msg *m)
{
    uint32_t n = 0, sig;
    for (const char *s = m->txt; *s && n < 20u; s += sig, n++)
        corte(s, &sig);
    return n ? n : 1u;
}

static uint32_t total(void)
{
    const uint32_t n = msg_n;
    uint32_t t = 0;
    for (uint32_t i = n > MSGS ? n - MSGS : 0u; i < n; i++)
        t += se_ve(&msgs[i % MSGS]) ? filas(&msgs[i % MSGS]) : 0u;
    return t;
}

static uint32_t max_back(void)
{
    const uint32_t t = jt_mem_ok ? total() : 0u;
    return t > ROWS ? t - ROWS : 0u;
}

static void fila(uint32_t r)
{
    const uint32_t n = msg_n, y = ROW_Y + ROW_H * r;
    uint32_t queda = (ROWS - 1u - r) + back, sig;                    /* cuantas filas hay por debajo de esta */
    const uint32_t t = total();
    char b[COLS + 1u];
    ic_gfx_fill(0, y, 480, ROW_H, IC_COL_BG);
    fila_msg[r] = 0;
    if (t < ROWS) {                                                  /* pocas: desde arriba */
        if (r >= t)
            return;
        queda = t - 1u - r;
    }
    for (uint32_t i = n; i-- && i + MSGS >= n; ) {
        const Msg *const m = &msgs[i % MSGS];
        if (!se_ve(m))
            continue;
        const uint32_t f = filas(m);
        if (queda >= f) {
            queda -= f;
            continue;
        }
        const char *s = m->txt;
        uint32_t k = f - 1u - queda, l = 0;
        const uint32_t primera = !k;
        for (; k; k--) {
            corte(s, &sig);
            s += sig;
        }
        l = corte(s, &sig);
        for (k = 0; k < l && s[k]; k++)
            b[k] = s[k];
        b[k] = 0;
        ic_gfx_text(52, y + 1u, b, 2, Col(m->propio ? IC_COL_SELECT : m->para_mi ? IC_COL_WARN : m->abierto ? IC_COL_TEXT_SUB : IC_COL_TEXT));
        fila_de[r] = (uint8_t)(s - m->txt);
        if (primera) {
            if (m->propio)
                strcpy(b, "TX");
            else
                *putsnr(b, m->snr) = 0;
            ic_gfx_text(4, y + 1u, b, 2, Col(IC_COL_TEXT_SUB));
        }
        fila_msg[r] = (uint8_t)(1u + i % MSGS);
        return;
    }
}

static uint32_t bottom_seen;          /* 0: repintarlo todo */
static char status_seen[40];

static void bottom(void)
{
    char b[48], *p = b;
    const uint32_t up = back < max_back(), down = back != 0u, sale = emite(), now = 1u | up << 1 | down << 2 | jt_mem_ok << 3 | ver << 4 | sale << 8;
    if (now != bottom_seen) {
        bottom_seen = now;
        status_seen[0] = 0;
        Bar_Dibuja(jt_mem_ok ? corto[idioma & 1u][ver] : 0, !jt_mem_ok ? 0 : sale ? T("PARA", "STOP") : "TX", sale, (int)up, (int)down);
        if (!jt_mem_ok)
            Bar_Estado(T("SIN MEMORIA", "NO MEMORY"), IC_COL_WARN);
        return;
    }
    if (!jt_mem_ok)
        return;
    uint32_t color = IC_COL_TEXT_SUB, abiertos = 0;
    const char *const mal = Voz_Texto();
    for (uint32_t i = 0; i < MSGS; i++)
        abiertos += msgs[i].abierto;
    if (tx_n && voz_estado == VOZ_EMITE) {
        color = IC_COL_TEXT;
        p = put(p, "TX "); p = putn(p, (int32_t)(voz_n / 8000u)); p = put(p, T(" DE ", " OF ")); p = putn(p, (int32_t)tx_seg); p = put(p, " S");
    } else if (tx_pide || tx_n || voz_estado == VOZ_PREPARA) {
        p = put(p, T("PREPARA SD", "PREPARING SD"));
    } else if (Con_Repite()) {
        color = IC_COL_TEXT;
        Con_Estado(p);
        p += strlen(p);
    } else {
        const char *const q = jt_file_err ? T("SD NO GUARDA", "SD NOT SAVING") : mal[0] ? mal : jt_tarde > 2u ? T("VA JUSTA", "TOO SLOW") : 0;
        if (q) {
            color = IC_COL_WARN;
            p = put(p, q);
        } else if (abiertos) {
            p = put(p, T("OYENDO ", "HEARING ")); p = putn(p, (int32_t)abiertos);
        } else {
            p = putn(p, (int32_t)jt_leidos); p = put(p, T(" LEIDOS", " READ"));
        }
    }
    *p = 0;
    if (!strcmp(b, status_seen))
        return;
    strcpy(status_seen, b);
    Bar_Estado(b, color);
}

/* ---- el menu ---- */
static const char *const ay_es[] = {
    "TEXTO DE TECLADO CON SENAL DEBIL.", "EL MODO NUEVO DE WSJT-X (3.2).", "RADIO EN USB. NO HACE FALTA EL RELOJ.",
    "TOCA UN INDICATIVO PARA CONTESTAR.", "AMARILLO: ES PARA TI. AZUL: LO TUYO.", "TX: TECLADO, ESCRIBE Y PULSA ENVIAR.",
    "HASTA 80 LETRAS: 5 CADA 2 SEGUNDOS;", "INDICATIVOS Y CONTROLES, DE UNA VEZ.", "PRIMER BOTON: VER TODO, O SOLO CQ Y YO.",
    "14090 Y 7090 KHZ SON PROVISIONALES.", 0 };
static const char *const ay_en[] = {
    "KEYBOARD TEXT WITH WEAK SIGNALS.", "THE NEW WSJT-X MODE (3.2).", "RADIO IN USB. NO CLOCK IS NEEDED.",
    "TOUCH A CALLSIGN TO ANSWER IT.", "YELLOW: IT IS FOR YOU. BLUE: YOURS.", "TX: KEYBOARD, TYPE AND PRESS SEND.",
    "UP TO 80 LETTERS: 5 EVERY 2 SECONDS;", "CALLSIGNS AND REPORTS GO IN ONE GO.", "FIRST BUTTON: SEE ALL, OR CQ AND MINE.",
    "14090 AND 7090 KHZ ARE PROVISIONAL.", 0 };
const Men_App men_app = { { ay_es, ay_en }, 1, 1 };

/* las dos de WSJT-X; de las demas aun no hay acuerdo: donde el RTTY, y cada uno se mueve */
static const Men_Banda bandas[] = { { "80 M", 3590000, MEN_USB }, { "40 M", 7090000, MEN_USB }, { "20 M", 14090000, MEN_USB }, { "15 M", 21090000, MEN_USB }, { "10 M", 28090000, MEN_USB } };
uint32_t Men_Bandas(const Men_Banda **b) { *b = bandas; return sizeof bandas / sizeof *bandas; }
uint32_t Men_Modos(const char *const **n) { *n = nombre[idioma & 1u]; return 2; }
uint32_t Men_ModoActual(void) { return ver; }
const char *Men_Extra(uint32_t k) { return !k ? T("BORRAR LISTA", "CLEAR LIST") : 0; }

/* ---- teclado (hilo de pantalla) ---- */
static char titulo[48];

static int vale(char c) { return c && strchr("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ +-./?!\"#$%,&*()_'=[]{}<>|:;", c) != 0; }

static void abre(void)
{
    quiere_tx = 1;
    if (Men_Pide())
        return;
    quiere_tx = 0;
    char *p = put(titulo, "TX JTTY  DE ");
    p = put(p, mi_call);
    if (Con_Su()[0]) {
        p = put(p, T("  PARA ", "  TO "));
        p = put(p, Con_Su());
    }
    *p = 0;
    Tec_Abre(titulo, tx_edit, JTTY_MSG_MAX, T("ENVIAR", "SEND"), idioma ? con_boton_en : con_boton_es);
    tec_vale = vale;
}

static void envia(void)
{
    Con_Recorta(tx_edit);
    strcpy(tx_sale, tx_edit);
    Con_Enviado(tx_edit);
    if (!strncmp(tx_edit, "CQ ", 3))
        tx_fijo = 0;                                                 /* llamar, en un sitio libre */
    tx_edit[0] = 0;
    tx_para = 0;
    voz_fin = 0;
    back = 0;
    tx_pide = 1;
}

/* contestar: el indicativo que haya donde se ha tocado, y en su frecuencia */
static void responde(uint32_t r, uint32_t x)
{
    if (r >= ROWS || !fila_msg[r])
        return;
    const Msg *const m = &msgs[fila_msg[r] - 1u];
    char b[TCOLS + 1u];
    uint32_t sig;
    if (m->propio)
        return;
    const uint32_t n = corte(m->txt + fila_de[r], &sig);
    memcpy(b, m->txt + fila_de[r], n);
    b[n] = 0;
    if (Con_Toca(b, x < 52u ? 0u : (x - 52u) / 12u)) {
        Con_Para();
        tx_fijo = m->hz;
    }
}

/* ---- para contacto.inc: los mensajes que JTTY manda en una o dos tramas (las teclas F1 a F8 de WSJT-X) ---- */
static const char *const textos[2][12][2] = {
    { { "CQ", "CQ <MYCALL> CQ" }, { "CONTROL", "<CALL> 599 <NR>" }, { "TU Y CQ", "<CALL> TU CQ <MYCALL> CQ" }, { "YO", "<MYCALL>" }, { "SU INDIC", "<CALL>" },
      { "REPITE", "<CALL> AGN?" }, { "CON LOC", "<CALL> 599 <MYLOC>" }, { "NOMBRE", "<CALL> OP <MYNAME> QTH <MYQTH>" }, { "73", "<CALL> TU 73 DE <MYCALL>" },
      { "EJERCICIO", "EJERCICIO DE <MYCALL> <MYLOC> ESTO ES UN SIMULACRO" }, { "LIBRE 1", "" }, { "LIBRE 2", "" } },
    { { "CQ", "CQ <MYCALL> CQ" }, { "REPORT", "<CALL> 599 <NR>" }, { "TU, CQ", "<CALL> TU CQ <MYCALL> CQ" }, { "ME", "<MYCALL>" }, { "HIS CALL", "<CALL>" },
      { "AGAIN", "<CALL> AGN?" }, { "GRID", "<CALL> 599 <MYLOC>" }, { "NAME", "<CALL> OP <MYNAME> QTH <MYQTH>" }, { "73", "<CALL> TU 73 DE <MYCALL>" },
      { "EXERCISE", "EXERCISE DE <MYCALL> <MYLOC> THIS IS A DRILL" }, { "FREE 1", "" }, { "FREE 2", "" } } };
static const char *modo_adif(char sub[20]) { sub[0] = 0; return "JTTY"; }
static uint32_t hz_adif(void) { return (ic_tx_frequency_hz() ? ic_tx_frequency_hz() : ic_frequency_hz()) + (uint32_t)tx_hz; }
const Con_App con_app = { textos, "599", "C:\\IC-705\\TEXTJTTY.TXT", abre, envia, tx_edit, modo_adif, hz_adif };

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
        uint32_t algo = 0;
        for (const char *p = tx_edit; *p; p++)
            algo |= *p != ' ';
        if (algo && !emite()) {
            envia();
            Men_Cierra();
        }
    } else if (r == MEN_MODO) {
        ver = men_valor & 1u;
        back = 0;
        text_gen++;
    } else if (r == MEN_EXTRA) {
        ask_clear = 1;
    } else if (r == MEN_APAGA) {
        on_launch();
    } else if (r == MEN_DATOS && quiere_tx) {
        abre();
    }
    if (!Men_Abierto())
        quiere_tx = 0;
}

uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    const uint32_t edge = k && k != prev;
    prev = k;
    if (!jt_on || !Men_Abierto())
        return k;
    if (edge && k == IC_KEY_EXIT)
        Men_Exit();
    return 0;
}

void on_tick(void)
{
    static uint32_t mode_seen, rows_due;
    if (jt_ready && jt_mem_ok) {
        emision();
        Con_Tick(wr / 8000u, saliendo(), voz_fin && voz_fin != IC_TX_DONE);
    }
    if (!started) {
        started = 1;
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
        ic_log_u32("jtty.thread", ic_thread_start(worker, 0, 16384));
    }
    if (!jt_ready || !ui_ok || ic_launcher_open())
        return;
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        frame_due = 1;
    }
    if (Men_Pantalla(jt_on, &shown, &frame_due))
        return;
    if (!jt_on || jt_hidden) {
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
    if (frame_due || mode_seen != ver) {
        frame_due = 0;
        mode_seen = ver;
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
    if (!jt_mem_ok)
        return;
    if (text_gen != seen_gen || back != seen_back) {
        seen_gen = text_gen;
        if (back > max_back())
            back = max_back();
        seen_back = back;
        rows_due = 0xFFFFu;
    }
    for (uint32_t k = 0; k < ROWS; k++) {     /* una fila por vez, por turno */
        row_i = (row_i + 1u) % ROWS;
        if (rows_due >> row_i & 1u) {
            rows_due &= ~(1u << row_i);
            fila(row_i);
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
    Vis_Dedo(t && jt_on && !jt_hidden && shown && !ic_launcher_open());
    if (Men_Abierto()) {
        if (press && shown && !ic_launcher_open())
            del_menu(Men_Toca(x, y));
        return;
    }
    if (!press || !jt_on || jt_hidden || !shown || ic_launcher_open() || ic_ui_mode_list_open())
        return;
    if (Vis_Toca(y))
        return;
    const uint32_t m = max_back();
    switch (Bar_Toca(x, y)) {
    case BAR_NADA:
        if (y >= ROW_Y && jt_mem_ok && !saliendo())
            responde((y - ROW_Y) / ROW_H, x);
        return;
    case BAR_MODO:
        if (jt_mem_ok)
            Men_Abre(MP_MODOS);
        break;
    case BAR_ESTADO:
        jt_tarde = 0;
        break;
    case BAR_TX:
        if (!jt_mem_ok)
            break;
        if (emite()) {
            Con_Para();
            tx_para = saliendo();
        } else {
            abre();
        }
        break;
    case BAR_UP:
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
    if (!jt_on || Men_Abierto() || !next || !*next || ic_ui_mode_list_open())
        return;
    const uint16_t *fb = (const uint16_t *)*next;
    const uint16_t bg = ic_screen_background(fb);
    uint32_t busy = 0;
    for (uint32_t y = VIS_LIBRE; y < 272u && !busy; y += 24u)
        busy = (uint32_t)ic_screen_row_drawn(fb, y, bg);
    jt_hidden = busy;
}

void on_launch(void)
{
    jt_on = !jt_on;
    Con_Para();
    ic_log(jt_on ? "jtty.on" : "jtty.off");
}

void on_stop(void)
{
    Con_Para();
    jt_on = 0;
    tx_para = 1;
    Voz_Para();
    ic_input_grab(0);
    ic_log("jtty.stop");
}
