/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - JS8 para la IC-7300: turnos, mensajes, archivo y pantalla.
 *
 * on_audio corre en una interrupcion: solo enteros (48 kHz -> 8 kHz, media de 6) a un anillo de 32 s.
 * on_tick (hilo de pantalla) lleva la cuenta de los turnos, empieza cada transmision en el suyo y dibuja.
 * El hilo de la app descifra, junta las tramas en mensajes, prepara las que se van a emitir y escribe la SD. */
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "js8.h"
#include "dic.h"
#include "texto.h"
#include "../../ft8/src/sync.h"
#include "../../comun/voz.h"
#include "../../comun/menu.h"
#include "../../comun/contacto.h"
#include "oidas.h"

#define COLS   38u
#define TCOLS  34u                  /* las cuatro primeras, para el SNR */
#define ROWS   vis_filas            /* 5, o 13 con la pantalla grande */
#define ROW_Y  vis_y
#define ROW_H  17u
#define MSGS   24u
#define LARGO  320u
#define TXMAX  200u
#define VOZ_S  30u                  /* la transmision mas larga: 0,5 + 25,3 s, y lo que tarde la radio */
#define CERCA  10                   /* Hz: las tramas de un mensaje, en el mismo sitio */

static int16_t *anillo;
static volatile uint32_t wr;
static uint32_t dec_n, cfg_log, cfg_hora;
static int32_t dec_sum;

/* ---- los mensajes. Los escribe el hilo; la pantalla solo lee: txt acaba siempre en 0 ---- */
typedef struct {
    char txt[LARGO + 1u];
    float hz;
    int16_t snr;
    uint8_t propio, abierto, para_mi, suma;
    uint16_t cuerpo;                /* donde empieza lo que cubre la suma de comprobacion */
    uint32_t turno;                 /* el ultimo en que se le oyo */
} Msg;
static Msg *msgs;
static volatile uint32_t msg_n, text_gen;

volatile uint32_t js_on, js_ready, js_mem_ok, js_hidden, js_modo, js_tramas, js_oidas, js_lost, js_file_err, js_dic, js_decode_ms;
static volatile uint32_t ask_mode, new_mode, ask_clear, back;

/* ---- los turnos ---- */
static volatile uint32_t hay_hora, proximo, turno_seq, turno_de, emitido;     /* proximo: muestra del siguiente; emitido: el que gasta nuestra transmision */
static volatile int32_t ajuste, ajuste_uso, turno_aj;                /* ms: el que manda sync.c, el de proximo y el del turno en marcha */
static struct sync hora;
static uint32_t paso(void) { return js8_modo[js_modo].turno * 8000u; }

/* ---- la emision ---- */
static char tx_edit[TXMAX + 1u], tx_sale[TXMAX + 1u];
static Js8_Trama tx_t[TXT_TRAMAS];
static volatile uint32_t tx_pide, tx_n, tx_i, tx_lista, tx_no, tx_apunta, tx_para;     /* tx_no: 1 no se puede escribir, 2 falta el diccionario */
static volatile uint32_t tx_ini;
static float tx_hz;
static uint32_t quiere_tx;
static char con[12];                                                 /* la estacion tocada */
static uint32_t saliendo(void) { return tx_pide || tx_n || voz_estado == VOZ_EMITE; }
static uint32_t emite(void) { return saliendo() || Con_Repite(); }        /* tambien entre un CQ repetido y el siguiente */

static const char *const clave[JS8_MODOS] = { "NORMAL", "FAST", "TURBO", "SLOW" };
static const char *const nombre[2][JS8_MODOS] = { { "NORMAL 15S", "RAPIDO 10S", "TURBO 6S", "LENTO 30S" }, { "NORMAL 15S", "FAST 10S", "TURBO 6S", "SLOW 30S" } };
static const char *const corto[2][JS8_MODOS] = { { "NORMAL", "RAPIDO", "TURBO", "LENTO" }, { "NORMAL", "FAST", "TURBO", "SLOW" } };
static const uint8_t ancho[JS8_MODOS] = { 50, 80, 160, 25 };         /* Hz */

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

/* el diccionario trae letras con acento (Latin-1); la radio y el archivo, sin el */
static char limpia(char c)
{
    static const char t[] = "AAAAAAACEEEEIIIIDNOOOOOXOUUUUYPS";
    const uint8_t u = (uint8_t)c;
    return u >= 32u && u < 127u ? c : u >= 0xC0u ? t[u & 31u] : u == 0xA1u ? '!' : u == 0xBFu ? '?' : ' ';
}

/* ---- tarjeta ---- */
/* "2026-12-24 05:12  7078.00 kHz  1234 Hz  -12 dB  NORMAL  EA1ABC: ..." */
static void guarda(const Msg *m)
{
    static const char path[] = "C:\\IC-705\\JS8.TXT";
    static char b[LARGO + 120u];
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
    p = put(p, corto[idioma & 1u][js_modo]); p = put(p, "  ");
    for (const char *s = m->txt; *s; s++)
        *p++ = limpia(*s);
    p = put(p, "\r\n");
    int h = ic_file_open(path, 2), ok = 0;
    if (h < 0)
        h = ic_file_open(path, 1);
    if (h >= 0) {
        ok = ic_file_write(h, b, (uint32_t)(p - b)) == (int)(p - b);
        ok = ic_file_close(h) == 0 && ok;
    }
    if (!ok)
        ic_log_u32("js8.file_err", (uint32_t)h);
    js_file_err = !ok;
}

/* ---- el diccionario: un archivo abierto solo mientras se usa ---- */
static int dic_h = -1;
static uint32_t dic_pos;

int Dic_Lee(uint32_t pos, void *b, uint32_t n)
{
    if (pos == ~0u) {
        if (dic_h >= 0)
            ic_file_close(dic_h);
        dic_h = n ? ic_file_open("C:\\IC-705\\JS8.BIN", 0) : -1;
        dic_pos = 0;
        return dic_h >= 0;
    }
    if (dic_h < 0 || (pos != dic_pos && ic_file_seek(dic_h, pos) < 0))
        return 0;
    uint32_t k = 0;
    while (k < n) {
        const int r = ic_file_read(dic_h, (uint8_t *)b + k, n - k);
        if (r <= 0)
            break;
        k += (uint32_t)r;
    }
    dic_pos = k == n ? pos + n : ~0u;
    return k == n;
}

static uint32_t dic_abierto;
static void dic_pon(uint32_t on)
{
    if (on && !dic_abierto)
        js_dic = (uint32_t)Dic_Abre();
    else if (!on && dic_abierto)
        Dic_Cierra();
    dic_abierto = on;
}

/* ---- de tramas a mensajes ---- */
#define OIDOS 32u
static struct { float hz; uint32_t turno; } oidos[OIDOS];            /* quien ocupa que, para elegir donde llamar */
static uint32_t oidos_n;
static uint32_t ids[OIDOS], n_ids, turno_rx;                         /* turno_rx: el que se esta descifrando */
static int16_t dts[OIDOS];

static int nuestro(const char *s)                                    /* "EA1ABC: EA2OY ..." */
{
    const uint32_t n = (uint32_t)strlen(mi_call);
    const char *p = strchr(s, ':');
    if (!n || !p || p[1] != ' ' || strncmp(p + 2, mi_call, n))
        return 0;
    const char c = p[2u + n];
    return !((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || c == '/');
}

static void cierra(Msg *m, int entero)
{
    uint32_t n = (uint32_t)strlen(m->txt);
    m->abierto = 0;
    if (m->suma && n > m->cuerpo) {                                  /* " ABC" al final: la comprobacion */
        char c[4];
        const uint32_t k = n >= m->cuerpo + 4u ? n - 4u : 0u;
        if (k)
            Txt_Suma(m->txt + m->cuerpo, k - m->cuerpo, c);
        if (k && m->txt[k] == ' ' && !strcmp(m->txt + k + 1u, c))
            memset(m->txt + k, 0, 4);
        else if (n + 4u <= LARGO)
            strcpy(m->txt + n, " [?]");                              /* ha llegado con algun fallo, o sin el final */
    }
    guarda(m);
    Oid_Mensaje(m->txt, m->snr, entero);
    text_gen++;
}

static Msg *nuevo(float hz, int snr, uint32_t propio)
{
    Msg *const m = &msgs[msg_n % MSGS];
    if (msg_n >= MSGS && m->abierto)
        cierra(m, 0);
    memset(m, 0, sizeof *m);
    m->hz = hz;
    m->snr = (int16_t)snr;
    m->propio = (uint8_t)propio;
    msg_n++;
    return m;
}

static void oida(const Js8_Oida *o)
{
    static Txt_Leida l;
    Msg *m = 0;
    if (o->t.tipo & JS8_DATOS || (o->t.b[0] & 0xC0) == 0xC0)
        dic_pon(1);
    if (!Txt_Lee(&o->t, &l))
        return;
    js_tramas++;
    js_oidas++;
    oidos[oidos_n % OIDOS].hz = o->hz;
    oidos[oidos_n % OIDOS].turno = turno_rx;
    oidos_n++;
    if (l.de[0])
        Oid_Oida(l.de, l.txt, o->snr, o->hz);
    if (l.de[0] && n_ids < OIDOS) {
        char q[16];
        strcpy(put(q, "A "), l.de);
        ids[n_ids] = Sync_Id(q);
        dts[n_ids++] = o->dt;
    }
    for (uint32_t i = msg_n; i-- && i + MSGS >= msg_n; ) {
        Msg *const x = &msgs[i % MSGS];
        if (x->abierto && x->hz - o->hz < CERCA && o->hz - x->hz < CERCA) {
            m = x;
            break;
        }
    }
    if (m && m->turno == turno_rx)
        return;                                                      /* la misma, dos veces */
    if (m && o->t.tipo & JS8_PRIMERA) {
        cierra(m, 0);
        m = 0;
    }
    if (m && strlen(m->txt) + 6u + strlen(l.txt) > LARGO) {          /* un mensaje larguisimo: sigue en otro */
        cierra(m, 0);
        m = 0;
    }
    if (!m) {
        m = nuevo(o->hz, o->snr, 0);
        m->abierto = 1;
        if (!(o->t.tipo & JS8_PRIMERA))
            strcpy(m->txt, "...");                                   /* empezado */
    } else if (turno_rx - m->turno > 1u) {
        strcat(m->txt, "[...]");                                     /* falta un trozo */
    }
    m->turno = turno_rx;
    m->hz = o->hz;
    m->snr = o->snr;
    strcat(m->txt, l.txt);
    if (l.suma) {
        m->suma = 1;
        m->cuerpo = (uint16_t)strlen(m->txt);
    }
    if (nuestro(m->txt))
        m->para_mi = 1;
    if (o->t.tipo & JS8_ULTIMA)
        cierra(m, 1);
    text_gen++;
}

/* los que se han quedado sin acabar */
static void caduca(uint32_t todos)
{
    for (uint32_t i = 0; i < MSGS; i++)
        if (msgs[i].abierto && (todos || turno_seq - msgs[i].turno > 3u))
            cierra(&msgs[i], 0);
}

/* ---- donde se llama: el hueco mas cercano al sitio de costumbre ---- */
static float hueco(const char *s)
{
    uint32_t h = 7;
    for (const char *p = mi_call; *p; p++)
        h = h * 31u + (uint8_t)*p;
    const int baliza = !strncmp(s, "HB", 2) && (!s[2] || s[2] == ' '), lo = baliza ? 500 : 1000, hi = baliza ? 1000 - ancho[js_modo] : 2400;
    const int quiere = baliza ? 500 + (int)(h % 14u) * 25 : 1200 + (int)(h % 25u) * 25;       /* cada uno en el suyo: no todos en 1500 */
    for (int d = 0; d < 1500; d += 25)
        for (int k = 0; k < 2; k++) {
            const int f = k ? quiere - d : quiere + d;
            uint32_t libre = f >= lo && f <= hi;
            for (uint32_t i = 0; i < OIDOS && libre; i++)
                if (oidos[i].hz > 0 && turno_seq - oidos[i].turno < 6u && oidos[i].hz - (float)f < (float)(ancho[js_modo] + 10u) && (float)f - oidos[i].hz < (float)(ancho[js_modo] + 10u))
                    libre = 0;
            if (libre)
                return (float)f;
        }
    return (float)quiere;
}

/* de lo escrito a las tramas. En el hilo: el diccionario esta en la SD */
static void prepara_tx(void)
{
    dic_pon(1);
    const uint32_t n = Txt_Tramas(mi_call, mi_grid, tx_sale, js_modo, tx_t, TXT_TRAMAS);
    dic_pon(0);
    ic_log_u32("js8.tramas", n);
    if (!n)
        tx_no = js_dic ? 1u : 2u;
    if (n && !tx_para) {
        tx_hz = hueco(tx_sale);
        tx_i = 0;
        Voz_Pide(VOZ_S);
        tx_n = n;
    }
    tx_pide = 0;
}

/* ---- audio ---- */
void on_audio(const int16_t *x)
{
    int16_t *const r = anillo;
    if (!r || !js_on)
        return;
    uint32_t w = wr, k = dec_n;
    int32_t sum = dec_sum;
    for (uint32_t i = 0; i < IC_AUDIO_RX_BLOCK; i++) {
        sum += x[i];
        if (++k == 6u) {
            r[w++ % JS8_ANILLO] = (int16_t)(sum / 6);
            sum = 0;
            k = 0;
        }
    }
    dec_sum = sum;
    dec_n = k;
    wr = w;
}

/* ---- el hilo ---- */
static void vuelta_hora(uint32_t fuera)
{
    if (!cfg_hora)
        return;
    const int32_t era = hora.adj;
    ajuste = Sync_Slot(&hora, 0, fuera ? 0 : turno_aj, ids, dts, n_ids, (int)emite());
    if (hora.adj != era)
        ic_log_u32("js8.hora_ms", (uint32_t)hora.adj);
}

static void descifra(void)
{
    const uint32_t t0 = wr;
    n_ids = js_oidas = 0;
    Js8_Busca(&wr, oida);
    dic_pon(0);
    vuelta_hora(0);
    js_decode_ms = (wr - t0) / 8u;
    ic_log_u32("js8.turno_ms", js_decode_ms);
    caduca(0);
    text_gen++;
}

static void worker(void *arg)
{
    (void)arg;
    uint32_t was_on = 0, visto = 0, oye = 0;
    int16_t *const mem = (int16_t *)ic_alloc(JS8_ANILLO * sizeof(int16_t));
    void *const rx = ic_alloc(Js8_Bytes());
    msgs = (Msg *)ic_alloc(MSGS * sizeof(Msg));
    ic_settings_load();
    cfg_log = (uint32_t)ic_setting_int("log");
    cfg_hora = (uint32_t)ic_setting_int("time_sync");
    js_modo = (uint32_t)ic_setting_int("mode") % JS8_MODOS;
    Men_Carga();
    Con_Carga();
    Oid_Carga();
    dic_pon(1);                                                      /* tambien reserva su memoria */
    dic_pon(0);
    js_mem_ok = mem && rx && msgs;
    if (js_mem_ok) {
        Js8_Init(rx, mem);
        anillo = mem;
    } else {
        ic_log("js8.no_memory");
    }
    ic_log_u32("js8.dic", js_dic);
    js_ready = 1;
    ic_log("js8.ready");
    for (;;) {
        const uint32_t on = js_on && js_mem_ok;
        if (ic_module_stopping() || (!on && was_on)) {
            if (was_on)
                caduca(1);
            Js8_Nada();
            oye = 0;
            Voz_Cierra();
            tx_n = tx_pide = 0;
            if (ic_module_stopping()) {
                ic_log("js8.worker_done");
                return;
            }
        }
        if (on && !was_on)
            visto = turno_seq;
        was_on = on;
        if (on) {
            Voz_Hilo();
            Men_Hilo();
            Con_Hilo();
            if (tx_apunta) {                                         /* lo que acaba de salir al aire */
                Msg *const m = nuevo(tx_hz, 0, 1);
                strcpy(m->txt, tx_sale);
                tx_apunta = 0;
                guarda(m);
                text_gen++;
            }
            if (ask_mode) {
                ask_mode = 0;
                caduca(1);
                Js8_Nada();
                oye = 0;
                js_modo = new_mode % JS8_MODOS;
                hay_hora = 0;
                visto = turno_seq;
                memset(oidos, 0, sizeof oidos);
                ic_setting_set("mode", clave[js_modo]);              /* la proxima vez, esta */
                ic_log_u32("js8.ajustes", (uint32_t)ic_settings_save());
                text_gen++;
            }
            if (ask_clear) {
                ask_clear = 0;
                caduca(1);
                back = 0;
                msg_n = 0;
                memset(msgs, 0, MSGS * sizeof(Msg));
                text_gen++;
            }
            if (tx_pide)
                prepara_tx();
            if (oye && Js8_Avanza(wr)) {                             /* acaba un poco despues de empezar el turno siguiente */
                oye = 0;
                descifra();
            }
            if (!oye && turno_seq != visto) {
                if (turno_seq - visto > 1u)
                    js_lost++;                                       /* el descifrado se alargo un turno entero */
                visto = turno_rx = turno_seq;
                if (turno_seq != emitido) {
                    Js8_Turno(js_modo, turno_de);
                    oye = 1;
                } else {
                    caduca(0);
                }
            }
        }
        ic_sleep_ms(20);
    }
}

/* ---- los turnos (hilo de pantalla) ---- */
static void reloj(void)
{
    static uint8_t seg = 0xFF;
    struct ic_clock c;
    ic_clock(&c);
    const uint32_t ahora = wr, p = paso();
    if (c.sec != seg) {
        const uint32_t salto = seg == 0xFFu;
        seg = c.sec;
        /* transmitiendo no: en el emulador el reloj se retrasa entonces */
        if (!salto && c.sec < 60u && c.sec % js8_modo[js_modo].turno == 0 && voz_estado != VOZ_EMITE) {
            const uint32_t en = ahora + (uint32_t)(ajuste * 8);
            if (!hay_hora) {
                proximo = en;
                hay_hora = 1;
            } else {
                int32_t e = (int32_t)(en - proximo) % (int32_t)p;    /* al limite mas cercano */
                e = e > (int32_t)(p / 2u) ? e - (int32_t)p : e < -(int32_t)(p / 2u) ? e + (int32_t)p : e;
                if (e > 80 || e < -80)                               /* menos de 10 ms es lo que baila esta cuenta */
                    proximo += (uint32_t)e;
            }
            ajuste_uso = ajuste;
        }
    }
    if (!hay_hora || (int32_t)(ahora - proximo) < 0)
        return;
    while (ahora - proximo >= p)                                     /* uno muy pasado */
        proximo += p;
    turno_de = proximo;
    turno_aj = ajuste_uso;
    proximo += p;
    if (voz_estado == VOZ_EMITE)
        emitido = turno_seq + 1u;
    turno_seq++;
}

/* ---- transmitir (hilo de pantalla): una trama por turno ---- */
static int16_t fuente(int *fin) { return (int32_t)(wr - tx_ini) < 0 ? 0 : Js8_Muestra(fin); }

static void corta(void)
{
    tx_n = 0;
    Voz_Para();
}

static void emision(void)
{
    static uint32_t salia;
    Voz_Tick();
    if (salia && voz_estado != VOZ_EMITE) {                          /* ha acabado una */
        salia = 0;
        if (voz_fin != IC_TX_DONE || tx_i >= tx_n)
            tx_n = 0;
    }
    if ((tx_para && !tx_pide) || (tx_n && !js_on)) {              /* si aun se prepara, lo mira prepara_tx */
        tx_para = 0;
        corta();
    }
    if (!tx_n || salia || voz_estado == VOZ_PREPARA || !hay_hora)
        return;
    if (voz_estado == VOZ_NADA) {
        tx_n = 0;
        return;
    }
    /* se pide medio segundo antes de que empiece la senal: la radio pasa a transmitir en silencio */
    const uint32_t ini = proximo + js8_modo[js_modo].espera * 8u, ahora = wr;
    if ((int32_t)(ahora - (ini - 4000u)) < 0 || (int32_t)(ahora - ini) > 0)
        return;
    tx_ini = ini;
    Js8_Emite(&tx_t[tx_i], js_modo, tx_hz);
    if (!Voz_Empieza(fuente, VOZ_S)) {
        tx_n = 0;
        return;
    }
    salia = 1;
    if (!tx_i++)
        tx_apunta = 1;
}

/* ---- pantalla ---- */
void on_launch(void);
static uint32_t started, touching, ui_ok, shown, epoch, seen_gen, seen_back, ticks, row_i, bottom_due, frame_due = 1;
static uint8_t fila_msg[VIS_MAX];                                       /* 1 + mensaje de cada fila; 0: ninguna */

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
        t += filas(&msgs[i % MSGS]);
    return t;
}

static uint32_t max_back(void)
{
    const uint32_t t = js_mem_ok ? total() : 0u;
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
            b[k] = limpia(s[k]);
        b[k] = 0;
        ic_gfx_text(52, y + 1u, b, 2, Col(m->propio ? IC_COL_SELECT : m->para_mi ? IC_COL_WARN : m->abierto ? IC_COL_TEXT_SUB : IC_COL_TEXT));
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
    const uint32_t up = back < max_back(), down = back != 0u, sale = emite(),
                   now = 1u | up << 1 | down << 2 | js_mem_ok << 3 | js_modo << 4 | sale << 8;
    if (now != bottom_seen) {
        bottom_seen = now;
        status_seen[0] = 0;
        Bar_Dibuja(js_mem_ok ? corto[idioma & 1u][js_modo] : 0, !js_mem_ok ? 0 : sale ? T("PARA", "STOP") : "TX", sale, (int)up, (int)down);
        if (!js_mem_ok)
            Bar_Estado(T("SIN MEMORIA", "NO MEMORY"), IC_COL_WARN);
        return;
    }
    if (!js_mem_ok)
        return;
    uint32_t color = IC_COL_TEXT_SUB;
    const char *const mal = Voz_Texto();
    const uint32_t resta = hay_hora ? (uint32_t)((int32_t)(proximo - wr) > 0 ? proximo - wr : 0u) / 8000u : 0u;
    if (tx_n && voz_estado == VOZ_EMITE) {
        color = IC_COL_TEXT;
        p = put(p, "TX "); p = putn(p, (int32_t)tx_i); p = put(p, T(" DE ", " OF ")); p = putn(p, (int32_t)tx_n);
    } else if (tx_pide || voz_estado == VOZ_PREPARA) {
        p = put(p, T("PREPARA SD", "PREPARING SD"));
    } else if (tx_n && hay_hora) {
        color = IC_COL_TEXT;
        p = put(p, T("TX EN ", "TX IN ")); p = putn(p, (int32_t)resta + 1); p = put(p, " S");
    } else if (Con_Repite()) {
        color = IC_COL_TEXT;
        Con_Estado(p);
        p += strlen(p);
    } else {
        const char *const q = js_file_err ? T("SD NO GUARDA", "SD NOT SAVING") : tx_no == 1u ? T("NO PUEDO ENVIAR", "CANNOT SEND") : mal[0] ? mal
            : !js_dic ? T("FALTA JS8.BIN", "NO JS8.BIN") : hora.far ? T("RELOJ MAL", "CLOCK IS OFF") : !hay_hora ? T("ESPERA TURNO", "WAITING SLOT") : 0;
        if (q) {
            color = hay_hora || js_file_err || tx_no || mal[0] || !js_dic ? IC_COL_WARN : IC_COL_TEXT_SUB;
            p = put(p, q);
        } else {
            if (oid_auto || oid_nuevos)
                color = IC_COL_WARN;
            if (oid_auto)
                p = put(p, "AUTO ");
            p = putn(p, (int32_t)resta + 1); p = put(p, " S  ");
            if (oid_nuevos) {
                p = putn(p, (int32_t)oid_nuevos); p = put(p, " MSG");
            } else if (!oid_auto) {
                p = putn(p, (int32_t)js_oidas); p = put(p, T(" OIDAS", " HEARD"));
            }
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
    "MENSAJES ESCRITOS, COMO JS8CALL.", "RADIO EN USB Y RELOJ EN HORA.",
    "TOCA UN MENSAJE PARA CONTESTAR.", "AMARILLO: ES PARA TI. AZUL: LO TUYO.",
    "TX: TECLADO, ESCRIBE Y PULSA ENVIAR.", "UN MENSAJE LARGO OCUPA VARIOS TURNOS.",
    "TEXTOS: CQ, HB, SNR, 73 Y LOS TUYOS.", "SOLO SE OYEN LOS QUE USAN TU MISMA", "VELOCIDAD. LO NORMAL ES NORMAL 15S.",
    "OIDAS Y BUZON, EN MENU. AUTO: CONTESTA", "SOLO A LO QUE TE PREGUNTEN.", 0 };
static const char *const ay_en[] = {
    "TYPED MESSAGES, COMPATIBLE WITH JS8CALL", "RADIO IN USB AND ITS CLOCK ON TIME.",
    "TOUCH A MESSAGE TO ANSWER IT.", "YELLOW: IT IS FOR YOU. BLUE: YOURS.",
    "TX: KEYBOARD, TYPE AND PRESS SEND.", "A LONG MESSAGE TAKES SEVERAL SLOTS.",
    "TEXTS: CQ, HB, SNR, 73 AND YOUR OWN.", "ONLY STATIONS AT YOUR SPEED ARE HEARD.", "MOST PEOPLE USE NORMAL 15S.",
    "HEARD LIST AND INBOX: IN MENU. AUTO:", "ANSWERS BY ITSELF WHAT YOU ARE ASKED.", 0 };
const Men_App men_app = { { ay_es, ay_en }, 2, 1 };

static const Men_Banda bandas[] = { { "160 M", 1842000, MEN_USB }, { "80 M", 3578000, MEN_USB }, { "40 M", 7078000, MEN_USB }, { "30 M", 10130000, MEN_USB },
    { "20 M", 14078000, MEN_USB }, { "17 M", 18104000, MEN_USB }, { "15 M", 21078000, MEN_USB }, { "12 M", 24922000, MEN_USB }, { "10 M", 28078000, MEN_USB }, { "6 M", 50318000, MEN_USB } };
uint32_t Men_Bandas(const Men_Banda **b) { *b = bandas; return sizeof bandas / sizeof *bandas; }
uint32_t Men_Modos(const char *const **n) { *n = nombre[idioma & 1u]; return JS8_MODOS; }
uint32_t Men_ModoActual(void) { return js_modo; }
const char *Men_Extra(uint32_t k) { return !k ? T("OIDAS Y BUZON", "HEARD, INBOX") : 0; }

/* ---- teclado (hilo de pantalla) ---- */
static char titulo[48];
static uint32_t con_nuevo;                                           /* recien tocada: el mensaje empieza por su indicativo */

static void abre(void)
{
    quiere_tx = 1;
    if (Men_Pide())
        return;
    quiere_tx = 0;
    char *p = put(titulo, "TX JS8 ");
    p = put(p, nombre[idioma & 1u][js_modo]);
    p = put(p, "  DE ");
    p = put(p, mi_call);
    if (con[0]) {
        p = put(p, T("  PARA ", "  TO "));
        p = put(p, con);
    }
    *p = 0;
    Tec_Abre(titulo, tx_edit, TXMAX, T("ENVIAR", "SEND"), idioma ? con_boton_en : con_boton_es);
    if (con_nuevo) {
        con_nuevo = 0;
        tx_edit[0] = 0;
        Tec_Pon(con);
        Tec_Pon(" ");
    }
}

/* contestar al mensaje de esa fila */
static void responde(uint32_t r)
{
    if (r >= ROWS || !fila_msg[r])
        return;
    const Msg *const m = &msgs[fila_msg[r] - 1u];
    const char *const p = strchr(m->txt, ':');
    const uint32_t n = p ? (uint32_t)(p - m->txt) : 0u;
    char q[12];
    int comp;
    if (m->propio || !n || n >= sizeof q)
        return;
    memcpy(q, m->txt, n);
    q[n] = 0;
    if (!Txt_Indicativo(q, n, &comp))
        return;
    strcpy(con, q);
    con_nuevo = 1;
    *putsnr(q, m->snr) = 0;
    Con_Pon(con, q);
    Con_Para();
    abre();
}

static void envia(void)
{
    Con_Recorta(tx_edit);
    strcpy(tx_sale, tx_edit);
    Con_Enviado(tx_edit);
    tx_edit[0] = 0;
    con[0] = 0;
    tx_no = tx_para = 0;
    voz_fin = 0;
    back = 0;
    tx_pide = 1;
}

/* ---- para oidas.inc ---- */
uint32_t Js_Seg(void) { return wr / 8000u; }
const char *Js_Ultimo(void) { return tx_sale; }
void Js_Borra(void) { ask_clear = 1; }

static void manda(const char *t)
{
    strcpy(tx_sale, t);
    tx_no = tx_para = 0;
    voz_fin = 0;
    back = 0;
    tx_pide = 1;
}

static void informe(const char *call, int snr)
{
    char q[4] = "";
    if (snr < 99)
        *putsnr(q, snr) = 0;
    Con_Pon(call, q);
}

int Js_Manda(const char *call, const char *t, int snr)
{
    if (emite() || Men_Pide())
        return 0;
    informe(call, snr);
    Con_Enviado(t);
    manda(t);
    Men_Cierra();
    return 1;
}

void Js_Escribe(const char *call, const char *sigue, int snr)
{
    if (saliendo())
        return;
    strcpy(con, call);
    con_nuevo = 1;
    informe(call, snr);
    Con_Para();
    Men_Cierra();
    abre();
    if (Men_Abierto() && !men_pag)                       /* si falta el indicativo, lo pide antes */
        Tec_Pon(sigue);
    Men_Repinta();
}

/* ---- para contacto.inc: tu indicativo lo pone el propio JS8, y el informe es la senal en dB ---- */
static const char *const textos[2][12][2] = {
    { { "CQ", "CQ CQ CQ <MYLOC>" }, { "HB", "HB <MYLOC>" }, { "SNR", "<CALL> SNR <RST>" }, { "SNR?", "<CALL> SNR?" }, { "INFORME", "<CALL> OP <MYNAME> QTH <MYQTH> <MYLOC>" },
      { "ESTACION", "<CALL> RIG ICOM IC-7300" }, { "REPITE", "<CALL> AGN?" }, { "73", "<CALL> 73" }, { "EJERCICIO", "@ALLCALL EJERCICIO <MYLOC> ESTO ES UN SIMULACRO" },
      { "LIBRE 1", "" }, { "LIBRE 2", "" }, { "LIBRE 3", "" } },
    { { "CQ", "CQ CQ CQ <MYLOC>" }, { "HB", "HB <MYLOC>" }, { "SNR", "<CALL> SNR <RST>" }, { "SNR?", "<CALL> SNR?" }, { "REPORT", "<CALL> OP <MYNAME> QTH <MYQTH> <MYLOC>" },
      { "STATION", "<CALL> RIG ICOM IC-7300" }, { "AGAIN", "<CALL> AGN?" }, { "73", "<CALL> 73" }, { "EXERCISE", "@ALLCALL EXERCISE <MYLOC> THIS IS A DRILL" },
      { "FREE 1", "" }, { "FREE 2", "" }, { "FREE 3", "" } } };
static const char *modo_adif(char sub[20]) { strcpy(sub, "JS8"); return "MFSK"; }
static uint32_t hz_adif(void) { return (ic_tx_frequency_hz() ? ic_tx_frequency_hz() : ic_frequency_hz()) + (uint32_t)tx_hz; }
const Con_App con_app = { textos, "", "C:\\IC-705\\TEXTJS8.TXT", abre, envia, tx_edit, modo_adif, hz_adif };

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
    } else if (r == MEN_MODO && !emite()) {
        new_mode = men_valor;
        ask_mode = 1;
    } else if (r == MEN_EXTRA) {
        Men_Abre(MP_OIDAS);
    } else if (r == MEN_APAGA) {
        on_launch();
    } else if (r == MEN_DATOS && quiere_tx) {
        abre();
    }
    if (!Men_Abierto()) {
        quiere_tx = con_nuevo = 0;
        con[0] = 0;
    }
}

uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    const uint32_t edge = k && k != prev;
    prev = k;
    if (!js_on || !Men_Abierto())
        return k;
    if (edge && k == IC_KEY_EXIT)
        Men_Exit();
    return 0;
}

void on_tick(void)
{
    static uint32_t mode_seen, rows_due;
    if (js_ready && js_mem_ok) {
        emision();                                                   /* antes que reloj(): la primera hora buena puede ser justo el principio del turno */
        if (js_on)
            reloj();
        else
            hay_hora = 0;
        const char *const aut = js_on && !saliendo() ? Oid_Respuesta(wr / 8000u) : 0;
        if (aut)
            manda(aut);
        Con_Tick(wr / 8000u, saliendo(), tx_no || (voz_fin && voz_fin != IC_TX_DONE));
    }
    if (!started) {
        started = 1;
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
        ic_log_u32("js8.thread", ic_thread_start(worker, 0, 16384));
    }
    if (!js_ready || !ui_ok || ic_launcher_open())
        return;
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        frame_due = 1;
    }
    if (Men_Pantalla(js_on, &shown, &frame_due))
        return;
    if (!js_on || js_hidden) {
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
    if (frame_due || mode_seen != js_modo) {
        frame_due = 0;
        mode_seen = js_modo;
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
    if (!js_mem_ok)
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
    Vis_Dedo(t && js_on && !js_hidden && shown && !ic_launcher_open());
    if (press)
        Oid_Toque();
    if (Men_Abierto()) {
        if (press && shown && !ic_launcher_open())
            del_menu(Men_Toca(x, y));
        return;
    }
    if (!press || !js_on || js_hidden || !shown || ic_launcher_open() || ic_ui_mode_list_open())
        return;
    if (Vis_Toca(y))
        return;
    const uint32_t m = max_back();
    switch (Bar_Toca(x, y)) {
    case BAR_NADA:
        if (y >= ROW_Y && js_mem_ok && !saliendo())
            responde((y - ROW_Y) / ROW_H);
        return;
    case BAR_MODO:
        if (!emite() && js_mem_ok)
            Men_Abre(MP_MODOS);
        break;
    case BAR_ESTADO:
        tx_no = 0;
        break;
    case BAR_TX:
        if (!js_mem_ok)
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
    if (!js_on || Men_Abierto() || !next || !*next || ic_ui_mode_list_open())
        return;
    const uint16_t *fb = (const uint16_t *)*next;
    const uint16_t bg = ic_screen_background(fb);
    uint32_t busy = 0;
    for (uint32_t y = VIS_LIBRE; y < 272u && !busy; y += 24u)
        busy = (uint32_t)ic_screen_row_drawn(fb, y, bg);
    js_hidden = busy;
}

void on_launch(void)
{
    js_on = !js_on;
    oid_auto = 0;
    Con_Para();
    ic_log(js_on ? "js8.on" : "js8.off");
}

void on_stop(void)
{
    Con_Para();
    js_on = 0;
    tx_para = 1;
    Voz_Para();
    ic_input_grab(0);
    ic_log("js8.stop");
}
