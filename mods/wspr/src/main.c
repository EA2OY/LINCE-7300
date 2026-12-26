/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - receptor WSPR y medida del error de frecuencia para la IC-7300: enlaces con la radio, archivo y pantalla.
 *
 * on_audio corre en una interrupcion: solo enteros (48 kHz -> 12 kHz, media de 4) a un anillo.
 * El hilo guarda cada turno par de dos minutos, lo descifra mientras guarda el siguiente, y escribe la SD.
 * on_tick (hilo de pantalla de la radio) solo dibuja.
 */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "wsprd.h"
#include "wspr_tx.h"
#include "balizas.h"
#include "../../comun/voz.h"
#include "../../comun/menu.h"

#define RING    32768u              /* 2,7 s a 12 kHz; potencia de dos */
#define BLOCK   120u
#define SPOTS   32u                 /* historial; potencia de dos */
#define NEW     24u                 /* por turno */
#define ROWS   vis_filas            /* 5, o 13 con la pantalla grande */
#define COLS    38u
#define ROW_Y  vis_y
#define ROW_H   17u
#define TONE_N  4096u               /* 10,9 s por medida */

static int16_t *ring;
static volatile uint32_t wr;
static uint32_t rd, dec_n;
static int32_t dec_sum;

enum { ST_WAIT, ST_LISTEN };
volatile uint32_t ws_on, ws_ready, ws_mem_ok, ws_hidden, ws_cal, ws_state, ws_busy, ws_total, ws_turns, ws_lost, ws_file_err, ws_decode_ms;
static volatile uint32_t ask_mode, ask_clear, back, spot_n, gen, sec_in;
static struct { Wspr_Spot s; uint8_t hour, min; int32_t km; } spots[SPOTS];
static uint32_t cfg_log;
static uint8_t *dec;

/* transmision. ws_tx: activada; empieza en el minuto par siguiente y luego en parte de los turnos */
#define TX_SEG 114u
volatile uint32_t ws_tx, ws_tx_n;
static volatile uint32_t ws_pag;
static volatile int32_t tx_dbm = 37, tx_pct = 20, tx_hz = 1500;
static uint8_t tx_sim[162];

/* calibracion: emisoras patron (Hz de portadora) */
static const uint32_t refs[] = { 2500000, 3330000, 4996000, 5000000, 7850000, 9996000, 10000000, 14670000, 14996000, 15000000,
                                 20000000, 25000000 };
volatile uint32_t cal_ref, cal_n;
volatile int32_t cal_mhz, cal_ppb, cal_db, cal_ok;      /* cal_mhz: error en milihercios */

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


static uint32_t len(const char *s) { uint32_t n = 0; while (s[n]) n++; return n; }

static char *pad(char *p, const char *start, uint32_t w)
{
    while ((uint32_t)(p - start) < w)
        *p++ = ' ';
    return p;
}

/* centro del cuadro, en grados; 0 si no vale */
static int where(const char *g, float *lat, float *lon)
{
    const uint32_t a = (uint32_t)(g[0] & ~32) - 'A', b = (uint32_t)(g[1] & ~32) - 'A';
    if (len(g) < 4u || a > 17u || b > 17u || g[2] < '0' || g[2] > '9' || g[3] < '0' || g[3] > '9')
        return 0;
    *lon = (float)a * 20.0f + (float)(g[2] - '0') * 2.0f - 179.0f;
    *lat = (float)b * 10.0f + (float)(g[3] - '0') - 89.5f;
    return 1;
}

static int32_t distance(const char *g)
{
    float a, b, c, d;
    const float r = 0.017453293f;
    if (!where(mi_grid, &a, &b) || !where(g, &c, &d))
        return -1;
    float z = sinf(a * r) * sinf(c * r) + cosf(a * r) * cosf(c * r) * cosf((b - d) * r);
    z = z > 1.0f ? 1.0f : z < -1.0f ? -1.0f : z;
    return (int32_t)(6371.0f * acosf(z) + 0.5f);
}

/* ---- tarjeta ---- */
static void save_en(const char *path, const char *b, uint32_t n)
{
    if (!cfg_log)
        return;
    int h = ic_file_open(path, 2);
    if (h < 0)
        h = ic_file_open(path, 1);
    int ok = 0;                               /* el aviso cambia al final: la pantalla lo lee mientras se escribe */
    if (h >= 0) {
        ok = ic_file_write(h, b, n) == (int)n;
        ic_file_close(h);
    }
    if (!ok)
        ic_log_u32("wspr.file_err", (uint32_t)h);
    ws_file_err = !ok;
}

static void save(const char *b, uint32_t n) { save_en("C:\\IC-705\\WSPR.TXT", b, n); }

/* ---- audio ---- */
void on_audio(const int16_t *x)
{
    int16_t *const r = ring;
    if (!r || !ws_on)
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

static const Men_Banda b_wspr[] = { { "160 M", 1836600, MEN_USB }, { "80 M", 3568600, MEN_USB }, { "60 M", 5364700, MEN_USB }, { "40 M", 7038600, MEN_USB },
    { "30 M", 10138700, MEN_USB }, { "20 M", 14095600, MEN_USB }, { "17 M", 18104600, MEN_USB }, { "15 M", 21094600, MEN_USB }, { "12 M", 24924600, MEN_USB },
    { "10 M", 28124600, MEN_USB }, { "6 M", 50293000, MEN_USB } },
    b_cal[] = { { "RWM 5", 4995000, MEN_USB }, { "RWM 10", 9995000, MEN_USB }, { "RWM 15", 14995000, MEN_USB }, { "WWV 5", 4999000, MEN_USB },
    { "WWV 10", 9999000, MEN_USB }, { "WWV 15", 14999000, MEN_USB }, { "WWV 20", 19999000, MEN_USB }, { "WWV 25", 24999000, MEN_USB } },
    b_bal[] = { { "20 M", 14099000, MEN_USB }, { "17 M", 18109000, MEN_USB }, { "15 M", 21149000, MEN_USB }, { "12 M", 24929000, MEN_USB }, { "10 M", 28199000, MEN_USB } };
static volatile uint32_t ask_save;
#include "balizas_ui.inc"

/* ---- turnos ---- */
static uint32_t slot_seen, begun;
static struct { struct ic_clock t; uint32_t hz; } turn;          /* hora y dial al empezar el turno */

static void calla(uint32_t slot)              /* turno de transmision: ni guardarse a si mismo ni medio turno */
{
    rd = wr;
    ws_state = ST_WAIT;
    slot_seen = slot;
}

/* pasa el anillo al turno y empieza otro en cada minuto par; tambien mientras se descifra */
static void pump(void)
{
    struct ic_clock t;
    ic_clock(&t);
    sec_in = (t.min & 1u) * 60u + t.sec;
    const uint32_t slot = (t.day * 24u + t.hour) * 30u + t.min / 2u;
    if (voz_estado == VOZ_EMITE) {
        calla(slot);
        return;
    }
    if (wr - rd > RING - 1024u) {
        rd = wr - RING / 2u;
        ws_lost++;
    }
    while (wr - rd >= BLOCK) {
        const uint32_t at = rd % RING, k = RING - at < BLOCK ? RING - at : BLOCK;
        Wsprd_Feed(dec, ring + at, k);
        rd += k;
    }
    if (slot != slot_seen && sec_in < 3u) {      /* a mitad de turno no se empieza: faltaria el principio */
        slot_seen = slot;
        Wsprd_Begin(dec, 1500.0f);
        turn.t = t;
        turn.hz = ic_frequency_hz();
        ws_state = ST_LISTEN;
        begun++;
    }
}

static int busy(void)
{
    pump();
    return !ws_on || ask_mode || ws_cal || begun > 1u || ic_module_stopping();   /* begun > 1: tocaria pisar lo que se descifra */
}

static uint32_t turns_at(void) { return wr / 9u; }

static void decode(void)
{
    static Wspr_Spot s[NEW];
    static char b[64u * NEW];
    const struct ic_clock t = turn.t;         /* copia: durante el descifrado puede empezar otro */
    const uint32_t f = turn.hz, t0 = turns_at();
    begun = 0;
    ws_busy = 1;
    const uint32_t n = Wsprd_Decode(dec, s, NEW, busy);
    ws_busy = 0;
    ws_decode_ms = (turns_at() - t0) * 3u / 4u;     /* bloques de audio de 0,75 ms */
    ic_log_u32("wspr.decode_ms", ws_decode_ms);
    ws_turns++;
    char *p = b;
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t hz = f + (uint32_t)(s[i].hz10 + 5) / 10u;
        const uint32_t k = spot_n % SPOTS;
        spots[k].s = s[i];
        spots[k].hour = t.hour;
        spots[k].min = t.min;
        spots[k].km = distance(s[i].grid);
        spot_n++;
        res_apunta(f, &s[i], spots[k].km);
        p = putn(p, t.year); *p++ = '-'; p = put2(p, t.month); *p++ = '-'; p = put2(p, t.day); *p++ = ' ';
        p = put2(p, t.hour); *p++ = ':'; p = put2(p, t.min); *p++ = ' ';
        p = putn(p, s[i].snr); *p++ = ' ';
        p = putn(p, (int32_t)(hz / 1000000u)); *p++ = '.';
        for (uint32_t d = 100000u; d; d /= 10u)
            *p++ = (char)('0' + hz / d % 10u);
        *p++ = ' '; p = put(p, s[i].call); *p++ = ' '; p = put(p, s[i].grid); *p++ = ' ';
        p = putn(p, s[i].dbm); *p++ = ' '; p = putn(p, s[i].drift); *p++ = ' ';
        p = putn(p, spots[k].km); p = put(p, "\r\n");
    }
    ws_total += n;
    gen++;
    if (n)
        save(b, (uint32_t)(p - b));
}

static uint32_t dial;                 /* 0: empezar de nuevo */

static void calibrate(void)
{
    const uint32_t f = ic_frequency_hz();
    if (f != dial || Wsprd_Full(dec)) {
        uint32_t best = 0;
        dial = f;
        for (uint32_t i = 0; i < sizeof refs / sizeof refs[0]; i++) {
            const uint32_t d = refs[i] > f ? refs[i] - f : f - refs[i];
            if (d >= 400u && d <= 2600u)
                best = refs[i];
        }
        cal_ref = best;
        cal_ok = 0;
        if (best)
            Wsprd_Begin(dec, (float)(best > f ? best - f : f - best));
        gen++;
        rd = wr;
        cal_n = 0;
    }
    while (wr - rd >= BLOCK) {
        const uint32_t at = rd % RING, k = RING - at < BLOCK ? RING - at : BLOCK;
        if (cal_ref)
            Wsprd_Feed(dec, ring + at, k);
        rd += k;
    }
    if (cal_ref && Wsprd_Fill(dec) >= TONE_N + cal_n * 1125u) {       /* una medida cada 3 s */
        float db;
        const float a = Wsprd_Tone(dec, TONE_N, &db), want = (float)(cal_ref > f ? cal_ref - f : f - cal_ref);
        /* lo que la radio cree que recibe menos lo que es: positivo, la radio marca de mas */
        const float e = cal_ref > f ? a - want : want - a;
        cal_mhz = (int32_t)(e * 1000.0f + (e < 0.0f ? -0.5f : 0.5f));
        cal_ppb = (int32_t)(e * 1e9f / (float)cal_ref);
        cal_db = (int32_t)db;
        cal_ok = db >= 12.0f;
        cal_n++;
        gen++;
    }
}

static void worker(void *arg)
{
    (void)arg;
    uint32_t was_on = 0;
    int16_t *const mem = (int16_t *)ic_alloc(RING * sizeof(int16_t));
    dec = (uint8_t *)ic_alloc(Wsprd_Bytes());
    bal_mem = ic_alloc(Bal_Bytes());
    ws_mem_ok = mem && dec && bal_mem;
    ic_settings_load();
    cfg_log = (uint32_t)ic_setting_int("log");
    Men_Carga();
    tx_dbm = Wtx_Dbm(ic_setting_int("dbm"));
    tx_pct = ic_setting_int("tx_pct");
    tx_hz = ic_setting_int("tx_hz");
    hop_rx = (uint32_t)ic_setting_int("bandas_rx") & 2047u;
    hop_tx = (uint32_t)ic_setting_int("bandas_tx") & 2047u;
    men_propia = &w_pag;
    bal_limpia();
    if (tx_hz < 1410 || tx_hz > 1590) {           /* cada uno en su sitio: no todos en 1500 */
        uint32_t h = 7;
        for (const char *p = mi_call; *p; p++)
            h = h * 31u + (uint8_t)*p;
        tx_hz = 1410 + (int32_t)(h % 19u) * 10;
    }
    if (ws_mem_ok) {
        Wsprd_Init(dec);
        Bal_Init(bal_mem);
        ring = mem;
    } else {
        ic_log("wspr.no_memory");
    }
    ws_ready = 1;
    ic_log("wspr.ready");
    for (;;) {
        const uint32_t on = ws_on && ws_mem_ok;
        if (ic_module_stopping()) {
            Voz_Cierra();
            ic_log("wspr.worker_done");
            return;
        }
        if ((on && !was_on) || ask_mode) {
            if (ask_mode)
                ws_cal = ask_mode - 1u;
            ask_mode = 0;
            slot_seen = 0xFFFFFFFFu;
            ws_state = ST_WAIT;
            Wsprd_Begin(dec, 1500.0f);
            rd = wr;
            cal_ref = 0;
            dial = 0;
            gen++;
        }
        if (!on && was_on)
            Voz_Cierra();
        was_on = on;
        if (on) {
            Voz_Hilo();
            Men_Hilo();
            if (ask_save && men_pag < MP_PROPIA) {
                char b[12], *p;
                ask_save = 0;
                p = putn(b, tx_dbm); *p = 0; ic_setting_set("dbm", b);
                p = putn(b, tx_pct); *p = 0; ic_setting_set("tx_pct", b);
                p = putn(b, tx_hz); *p = 0; ic_setting_set("tx_hz", b);
                p = putn(b, (int32_t)hop_rx); *p = 0; ic_setting_set("bandas_rx", b);
                p = putn(b, (int32_t)hop_tx); *p = 0; ic_setting_set("bandas_tx", b);
                ic_log_u32("wspr.ajustes", (uint32_t)ic_settings_save());
            }
            if (ask_clear) {
                ask_clear = 0;
                if (ws_cal == 2u)
                    bal_limpia();
                else
                    memset(res, 0, sizeof res);
                spot_n = back = 0;
                gen++;
            }
            if (ws_cal == 2u) {
                balizas();
            } else if (ws_cal) {
                calibrate();
            } else {
                pump();
                hop_hilo();
                if (ws_state == ST_LISTEN && Wsprd_Full(dec)) {
                    ws_state = ST_WAIT;
                    decode();
                }
            }
        }
        ic_sleep_ms(20);
    }
}

/* ---- pantalla ---- */
static uint32_t started, touching, ui_ok, shown, epoch, seen_gen, seen_back, ticks, frame_due = 1, bottom_due, rows_due, row_i;

static uint32_t max_back(void)
{
    const uint32_t n = spot_n < SPOTS ? spot_n : SPOTS;
    return n > ROWS ? n - ROWS : 0u;
}

/* "0512 -21 EA2OY  IN91 37  1234km" */
static void spot_row(uint32_t i)
{
    char b[64], *p = b;
    ic_gfx_fill(0, ROW_Y + ROW_H * i, 480, ROW_H, IC_COL_BG);
    if (i + back >= spot_n || i + back >= SPOTS)
        return;
    const uint32_t k = (spot_n - 1u - i - back) % SPOTS;      /* lo ultimo, arriba */
    const Wspr_Spot *s = &spots[k].s;
    p = put2(p, spots[k].hour); p = put2(p, spots[k].min); *p++ = ' ';
    p = putn(p, s->snr); p = pad(p, b, 9);
    p = put(p, s->call); p = pad(p, b, 19);
    if (p[-1] != ' ') *p++ = ' ';
    p = put(p, s->grid); p = pad(p, b, 26);
    p = putn(p, s->dbm); p = pad(p, b, 29);
    if (spots[k].km >= 0) {
        p = putn(p, spots[k].km);
        p = put(p, "km");
    }
    b[COLS] = 0;
    *p = 0;
    ic_gfx_text(4, ROW_Y + ROW_H * i + 1u, b, 2, Col(IC_COL_TEXT));
}

static void cal_view(void)
{
    char b[64], *p = b;
    ic_gfx_fill(0, ROW_Y, 480, BAR_Y - 1u - ROW_Y, IC_COL_BG);
    if (!cal_ref) {
        ic_gfx_text(4, ROW_Y + 6u, T("ELIGE UNA EMISORA PATRON EN MENU, BANDA", "CHOOSE A TIME STATION IN MENU, BAND"), 2, Col(IC_COL_TEXT));
        ic_gfx_text(4, ROW_Y + 30u, "RWM: MOSCU / MOSCOW   WWV: USA", 2, Col(IC_COL_TEXT_SUB));
        ic_gfx_text(4, ROW_Y + 54u, T("O PON USB 1 kHz POR DEBAJO DE OTRA", "OR TUNE 1 kHz BELOW ANY OTHER, USB"), 2, Col(IC_COL_TEXT_SUB));
        return;
    }
    p = put(p, T("PATRON ", "STANDARD "));
    p = putn(p, (int32_t)(cal_ref / 1000u));
    p = put(p, " kHz");
    *p = 0;
    ic_gfx_text(4, ROW_Y + 2u, b, 2, Col(IC_COL_TEXT_SUB));
    if (!cal_n) {
        ic_gfx_text(4, ROW_Y + 28u, T("MIDIENDO...", "MEASURING..."), 2, Col(IC_COL_TEXT_SUB));
        return;
    }
    if (!cal_ok) {
        ic_gfx_text(4, ROW_Y + 28u, T("NO SE OYE LA PORTADORA", "CARRIER NOT HEARD"), 2, Col(IC_COL_WARN));
        return;
    }
    const uint32_t e = (uint32_t)(cal_mhz < 0 ? -cal_mhz : cal_mhz) + 5u, q = (uint32_t)(cal_ppb < 0 ? -cal_ppb : cal_ppb) + 5u;
    p = put(b, cal_mhz < 0 ? "-" : "+");
    p = putn(p, (int32_t)(e / 1000u)); *p++ = '.'; p = put2(p, e / 10u % 100u); p = put(p, " Hz");
    *p = 0;
    ic_gfx_text(4, ROW_Y + 19u, b, 4, Col(IC_COL_TEXT));
    p = put(b, cal_ppb < 0 ? "-" : "+");
    p = putn(p, (int32_t)(q / 1000u)); *p++ = '.'; p = put2(p, q / 10u % 100u); p = put(p, " ppm");
    *p = 0;
    ic_gfx_text(320, ROW_Y + 19u, b, 2, Col(IC_COL_TEXT_SUB));
    p = putn(b, cal_db); p = put(p, " dB");
    *p = 0;
    ic_gfx_text(320, ROW_Y + 36u, b, 2, Col(IC_COL_TEXT_SUB));
    ic_gfx_text(4, ROW_Y + 53u, e < 30u ? T("LA RADIO ESTA AJUSTADA", "THE RADIO IS ON FREQUENCY") : cal_mhz > 0 ? T("LA RADIO MARCA DE MAS. SE CORRIGE EN", "THE RADIO READS HIGH. ADJUST IT IN")
                : T("LA RADIO MARCA DE MENOS. SE CORRIGE EN", "THE RADIO READS LOW. ADJUST IT IN"), 2,
                Col(IC_COL_TEXT));
    if (e >= 30u)
        ic_gfx_text(4, ROW_Y + 71u, "SET > FUNCTION > REF ADJUST", 2, Col(IC_COL_TEXT_SUB));
}

/* ---- pagina de transmision ---- */
#define PAG_H 22u
static uint32_t quiere_tx;

static char *vatios(char *p, int32_t dbm)
{
    static const uint8_t base[3] = { 1, 2, 5 };
    uint32_t mw = base[dbm % 10 == 3 ? 1 : dbm % 10 == 7 ? 2 : 0];
    for (int32_t i = dbm / 10; i; i--)
        mw *= 10u;
    if (mw >= 1000u) {
        p = putn(p, (int32_t)(mw / 1000u));
        return put(p, " W");
    }
    p = putn(p, (int32_t)mw);
    return put(p, " mW");
}

static void pagina(void)
{
    char b[48], *p;
    ic_gfx_fill(0, ROW_Y, 480, BAR_Y - 1u - ROW_Y, IC_COL_BG);
    p = put(b, mi_call[0] ? mi_call : T("SIN INDICATIVO", "NO CALLSIGN")); *p++ = ' ';
    p = put(p, mi_grid[0] ? mi_grid : T("SIN LOCATOR", "NO GRID")); *p = 0;
    ic_gfx_text(4, ROW_Y + 4u, b, 2, Col(Dat_Indicativo(mi_call) && Dat_Locator(mi_grid) ? IC_COL_TEXT : IC_COL_WARN));
    ic_ui_button(364, ROW_Y, 112, PAG_H - 2u, IC_BTN_DARK, IC_STATE_NORMAL, T("CAMBIAR", "CHANGE"), 0);
    p = put(b, T("ANUNCIA ", "ANNOUNCES ")); p = putn(p, tx_dbm); p = put(p, " dBm = "); p = vatios(p, tx_dbm); *p = 0;
    ic_gfx_text(4, ROW_Y + PAG_H + 4u, b, 2, Col(IC_COL_TEXT));
    p = put(b, T("EMITE EL ", "TRANSMITS ")); p = putn(p, tx_pct); p = put(p, T("% DEL TIEMPO", "% OF THE TIME")); *p = 0;
    ic_gfx_text(4, ROW_Y + 2u * PAG_H + 4u, b, 2, Col(IC_COL_TEXT));
    p = put(b, T("TONO ", "TONE ")); p = putn(p, tx_hz); p = put(p, " Hz"); *p = 0;
    ic_gfx_text(4, ROW_Y + 3u * PAG_H + 4u, b, 2, Col(IC_COL_TEXT));
    for (uint32_t i = 1; i < 4u; i++) {
        ic_ui_button(364, ROW_Y + i * PAG_H, 54, PAG_H - 2u, IC_BTN_DARK, IC_STATE_NORMAL, "-", 0);
        ic_ui_button(422, ROW_Y + i * PAG_H, 54, PAG_H - 2u, IC_BTN_DARK, IC_STATE_NORMAL, "+", 0);
    }
}

static void activa(void)
{
    quiere_tx = 1;
    if (Men_Pide())
        return;
    quiere_tx = 0;
    if (!Wtx_Codifica(mi_call, mi_grid, tx_dbm, tx_sim)) {
        voz_fin = 1001;                       /* EA2OY/P no cabe en un mensaje normal */
    } else if (hop_rx && !(hop_rx & hop_tx)) {
        voz_fin = 1002;                       /* salta de banda y ninguna es para transmitir */
    } else {
        ws_tx = 1;
        Voz_Pide(120u);
    }
}

/* ---- el menu ---- */
static const char *const ay_es[] = {
    "RECIBE BALIZAS WSPR: QUIEN SE OYE, CON", "QUE FUERZA Y A QUE DISTANCIA.",
    "MENU, BANDA: CAMBIA LA FRECUENCIA.", "OYE EN MINUTOS PARES, Y DOS MINUTOS",
    "DESPUES SALE LA LISTA. EL RELOJ DE LA", "RADIO TIENE QUE IR EN HORA (1 S).",
    "TX: PAGINA DE LA BALIZA. ACTIVAR LA", "PONE EN MARCHA; EMPIEZA EN MINUTO PAR.",
    "BASTAN 5 W O MENOS: BAJA LA POTENCIA.", "BOTON IZQUIERDO: CALIBRAR LA FRECUENCIA", "O BALIZAS: QUE BANDAS ESTAN ABIERTAS.", 0 };
static const char *const ay_en[] = {
    "RECEIVES WSPR BEACONS: WHO IS HEARD,", "HOW STRONG AND HOW FAR AWAY.",
    "MENU, BAND: CHANGES THE FREQUENCY.", "LISTENS FROM EVEN MINUTES. THE LIST", "COMES TWO MINUTES LATER. THE RADIO",
    "CLOCK MUST BE RIGHT WITHIN 1 SECOND.", "TX: BEACON PAGE. START TURNS IT ON;", "IT BEGINS AT THE NEXT EVEN MINUTE.",
    "5 W OR LESS IS PLENTY: LOWER POWER.", "LEFT BUTTON: CALIBRATE THE FREQUENCY OR", "BEACONS: WHICH BANDS ARE OPEN NOW.", 0 };
static const char *nombres[3] = { "WSPR", "CALIBRAR", "BALIZAS" };
const Men_App men_app = { { ay_es, ay_en }, 2, 1 };
uint32_t Men_Bandas(const Men_Banda **b)
{
    *b = ws_cal == 2u ? b_bal : ws_cal ? b_cal : b_wspr;
    return ws_cal == 2u ? BAL_B : ws_cal ? (uint32_t)(sizeof b_cal / sizeof *b_cal) : (uint32_t)(sizeof b_wspr / sizeof *b_wspr);
}
uint32_t Men_Modos(const char *const **n) { *n = nombres; return 3; }
uint32_t Men_ModoActual(void) { return ws_cal; }
const char *Men_Extra(uint32_t k) { return k || ws_cal == 1u ? 0 : ws_cal ? T("BORRAR CUADRO", "CLEAR CHART") : T("SALTOS Y RESUMEN", "BAND HOPPING"); }
void on_launch(void);

static void del_menu(int r)
{
    if (r == MEN_MODO && men_valor != ws_cal && voz_estado != VOZ_EMITE) {
        ws_tx = 0;
        ws_pag = 0;
        ask_mode = 1u + men_valor;
    } else if (r == MEN_EXTRA) {
        if (ws_cal)
            ask_clear = 1;
        else
            Men_Abre(MP_SALTOS);
    } else if (r == MEN_APAGA) {
        on_launch();
    } else if (r == MEN_DATOS) {
        nombres[1] = T("CALIBRAR", "CALIBRATE");
        nombres[2] = T("BALIZAS", "BEACONS");
        if (voz_estado != VOZ_EMITE)
            ws_tx = 0;                        /* otro indicativo: otra baliza */
        gen++;
        if (quiere_tx && !Men_Abierto())
            activa();
    }
    if (!Men_Abierto())
        quiere_tx = 0;
}

static void toca_pagina(uint32_t x, uint32_t y)
{
    if (y < ROW_Y || x < 362u)
        return;
    const uint32_t i = (y - ROW_Y) / PAG_H;
    const int32_t d = x < 420u ? -1 : 1;
    if (voz_estado == VOZ_EMITE || i > 3u)
        return;
    if (i == 0) {
        ws_tx = 0;
        Men_Abre(MP_CALL);
        return;
    }
    if (i == 1u) {
        int32_t v = tx_dbm + d;
        while (v > 0 && v < 60 && Wtx_Dbm(v) != v)
            v += d;
        tx_dbm = Wtx_Dbm(v);
        if (ws_tx)
            Wtx_Codifica(mi_call, mi_grid, tx_dbm, tx_sim);
    } else if (i == 2u) {
        const int32_t v = tx_pct + 10 * d;
        tx_pct = v < 10 ? 10 : v > 50 ? 50 : v;
    } else {
        const int32_t v = tx_hz + 10 * d;
        tx_hz = v < 1410 ? 1410 : v > 1590 ? 1590 : v;
    }
    gen++;
}

/* en cada cambio de turno se decide si toca emitir. Nunca dos turnos seguidos: hay que oir tambien */
static void emision(void)
{
    static uint32_t visto = 0xFFFFFFFFu, antes, azar = 1, primera;
    struct ic_clock t;
    Voz_Tick();
    ic_clock(&t);
    const uint32_t slot = (t.day * 24u + t.hour) * 30u + t.min / 2u, s = (t.min & 1u) * 60u + t.sec;
    if (!ws_tx || !ws_on || ws_cal) {
        ws_tx = 0;
        primera = 1;
        visto = slot;
        return;
    }
    if (voz_estado == VOZ_NADA) {             /* no se pudo preparar */
        ws_tx = 0;
        return;
    }
    if (slot == visto || voz_estado == VOZ_EMITE)
        return;
    visto = slot;
    azar = azar * 1103515245u + 12345u + wr;
    const uint32_t toca = primera || (!antes && (tx_pct >= 50 || (azar >> 8) % 100u < (uint32_t)tx_pct * 100u / (100u - (uint32_t)tx_pct)));
    antes = 0;
    if (!toca || voz_estado != VOZ_LISTA || s > 1u || !hop_puede())      /* tarde: el siguiente */
        return;
    Wtx_Init(tx_sim, (float)tx_hz, s ? 0u : 8000u - VOZ_PRE);
    if (Voz_Empieza(Wtx_Muestra, TX_SEG)) {
        antes = 1;
        primera = 0;
        ws_tx_n++;
        gen++;
    } else {
        ws_tx = 0;                            /* la radio no quiere: que se vea por que */
    }
}

uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    const uint32_t edge = k && k != prev;
    prev = k;
    if (!ws_on || !Men_Abierto())
        return k;
    if (edge && k == IC_KEY_EXIT)
        Men_Exit();
    return 0;
}

static uint32_t bottom_seen;          /* 0: repintarlo todo */
static char status_seen[40];

static void bottom(void)
{
    char b[48], *p = b;
    const uint32_t up = back != 0u, down = back < max_back(), emite = voz_estado == VOZ_EMITE,
                   now = 1u | ws_cal << 1 | up << 3 | down << 4 | ws_mem_ok << 5 | ws_pag << 6 | ws_tx << 7 | emite << 8 | bal_salta << 9;
    if (now != bottom_seen) {
        bottom_seen = now;
        status_seen[0] = 0;
        const uint32_t si = ws_tx || emite;
        if (!ws_mem_ok) {
            Bar_Dibuja(0, 0, 0, -1, -1);
            Bar_Estado(T("SIN MEMORIA", "NO MEMORY"), IC_COL_WARN);
        } else if (ws_pag) {
            Bar_Dibuja(T("VOLVER", "BACK"), 0, 0, -1, -1);
            ic_ui_button(286, BAR_Y, 126, BAR_H, IC_BTN_DARK, si ? IC_STATE_ON_ORANGE : IC_STATE_ON_TEAL, si ? T("PARAR", "STOP") : T("ACTIVAR", "START"), 0);
        } else {
            nombres[1] = T("CALIBRAR", "CALIBRATE");
            nombres[2] = T("BALIZAS", "BEACONS");
            Bar_Dibuja(nombres[ws_cal % 3u], ws_cal == 2u ? "AUTO" : ws_cal ? 0 : "TX", ws_cal == 2u ? bal_salta : si, ws_cal ? -1 : (int)up, ws_cal ? -1 : (int)down);
        }
        return;
    }
    if (ws_cal == 2u && ws_mem_ok) {
        p = put(p, T("OIDAS ", "HEARD "));
        p = putn(p, (int32_t)(bal_n % 1000u));
        *p++ = ' '; *p++ = ' ';
        p = putn(p, (int32_t)(sec_in / 60u)); *p++ = ':'; p = put2(p, sec_in % 60u);
        *p = 0;
        if (strcmp(b, status_seen)) {
            strcpy(status_seen, b);
            Bar_Estado(b, IC_COL_TEXT);
        }
        return;
    }
    if (ws_cal || !ws_mem_ok)
        return;
    const char *const mal = voz_fin == 1002 ? T("SIN BANDA TX", "NO TX BAND") : voz_fin == 1001 ? T("CALL MUY LARGO", "CALL TOO LONG") : Voz_Texto();
    if (emite) {
        p = put(p, "TX ");
        p = putn(p, (int32_t)(sec_in / 60u)); *p++ = ':'; p = put2(p, sec_in % 60u);
    } else if (voz_estado == VOZ_PREPARA) {
        p = put(p, T("PREPARA SD", "PREPARING SD"));
    } else if (mal[0]) {
        p = put(p, mal);
    } else if (ws_file_err) {
        p = put(p, T("SD NO GUARDA", "SD NOT SAVING"));
    } else if (ws_pag) {
        p = put(p, ws_tx ? T("ACTIVADA", "ARMED") : T("TX PARADA", "TX OFF"));
    } else {
        const uint32_t s = ws_state == ST_LISTEN || ws_busy ? sec_in : 120u - sec_in;
        p = put(p, ws_busy ? T("DESCIFRA ", "DECODING ") : ws_state == ST_LISTEN ? T("OYE ", "RX ") : T("ESPERA ", "WAIT "));
        p = putn(p, (int32_t)(s / 60u)); *p++ = ':'; p = put2(p, s % 60u);
        if (!ws_busy) {
            *p++ = ' ';
            p = putn(p, (int32_t)(ws_total % 1000u));
        }
    }
    *p = 0;
    if (!strcmp(b, status_seen))
        return;
    strcpy(status_seen, b);
    Bar_Estado(b, ws_file_err || mal[0] ? IC_COL_WARN : ws_state == ST_LISTEN ? IC_COL_TEXT : IC_COL_TEXT_SUB);
}

void on_tick(void)
{
    static uint32_t cal_seen;
    if (ws_on)
        sintoniza();
    emision();
    if (!started) {
        started = 1;
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
        ic_log_u32("wspr.thread", ic_thread_start(worker, 0, 12288));
    }
    if (!ws_ready || !ui_ok || ic_launcher_open())
        return;
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        frame_due = 1;
    }
    if (Men_Pantalla(ws_on, &shown, &frame_due))
        return;
    if (!ws_on || ws_hidden) {
        if (shown)
            ic_overlay_show(0);
        shown = 0;
        frame_due = 1;
        return;
    }
    if (ic_text_pending())                    /* los rotulos los escribe la radio un poco despues: antes de repintar, que acabe */
        return;
    if (Vis_Cambia(ws_cal || ws_pag || voz_estado == VOZ_EMITE)) {
        if (back > max_back())
            back = max_back();
        frame_due = 1;
    }
    if (frame_due || cal_seen != (ws_cal | ws_pag << 2)) {
        frame_due = 0;
        cal_seen = ws_cal | ws_pag << 2;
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
    if (gen != seen_gen || back != seen_back) {
        seen_gen = gen;
        seen_back = back;
        rows_due = 0xFFFFu;
    }
    if (bottom_due) {
        bottom_due = 0;
        bottom();
    } else if (ws_cal || ws_pag) {
        if (rows_due) {
            rows_due = 0;
            if (ws_pag)
                pagina();
            else if (ws_cal == 2u)
                bal_view();
            else
                cal_view();
        }
    } else if (rows_due) {
        row_i = (row_i + 1u) % ROWS;
        if (rows_due >> row_i & 1u)
            spot_row(row_i);
        rows_due &= ~(1u << row_i);
        rows_due &= (1u << ROWS) - 1u;
    }
}

void on_touch(void)
{
    uint32_t x, y;
    const int t = ic_touch(&x, &y);
    const int press = t && !touching;
    touching = (uint32_t)t;
    Vis_Dedo(t && ws_on && !ws_hidden && shown && !ic_launcher_open());
    if (Men_Abierto()) {
        if (press && shown && !ic_launcher_open())
            del_menu(Men_Toca(x, y));
        return;
    }
    if (!press || !ws_on || ws_hidden || ic_launcher_open() || ic_ui_mode_list_open())
        return;
    if (Vis_Toca(y))
        return;
    const int q = Bar_Toca(x, y);
    const uint32_t m = max_back();
    if (q == BAR_MENU) {
        Men_Abre(MP_MENU);
    } else if (!ws_mem_ok) {
        return;
    } else if (q == BAR_NADA) {
        if (ws_pag)
            toca_pagina(x, y);
        else if (ws_cal == 2u)
            bal_toca(x, y);
        return;
    } else if (ws_pag) {
        if (q == BAR_MODO) {
            ws_pag = 0;
            ask_save = 1;
            gen++;
        } else if (q != BAR_ESTADO) {
            if (ws_tx || voz_estado == VOZ_EMITE) {
                ws_tx = 0;
                Voz_Para();
            } else {
                activa();
            }
        }
    } else if (q == BAR_MODO) {
        if (voz_estado != VOZ_EMITE)
            Men_Abre(MP_MODOS);
    } else if (ws_cal == 2u && q == BAR_TX) {
        bal_salta ^= 1u;
    } else if (!ws_cal && q == BAR_TX) {
        ws_pag = 1;
        gen++;
    } else if (!ws_cal && q == BAR_UP) {
        back = back > ROWS - 1u ? back - (ROWS - 1u) : 0u;
    } else if (!ws_cal && q == BAR_DOWN) {
        back = back + ROWS - 1u < m ? back + ROWS - 1u : m;
    }
    bottom_due = 1;
}

/* La radio dibuja algo suyo en esa zona (menus, espectro): nos apartamos. */
void on_flip(const uint32_t *next)
{
    if (!ws_on || Men_Abierto() || !next || !*next || ic_ui_mode_list_open())
        return;
    const uint16_t *fb = (const uint16_t *)*next;
    const uint16_t bg = ic_screen_background(fb);
    uint32_t busy = 0;
    for (uint32_t y = VIS_LIBRE; y < 272u && !busy; y += 24u)
        busy = (uint32_t)ic_screen_row_drawn(fb, y, bg);
    ws_hidden = busy;
}

void on_launch(void)
{
    ws_on = !ws_on;
    ic_log(ws_on ? "wspr.on" : "wspr.off");
}

void on_stop(void)
{
    ws_on = ws_tx = 0;
    Voz_Para();
    ic_input_grab(0);
    ic_log("wspr.stop");
}
