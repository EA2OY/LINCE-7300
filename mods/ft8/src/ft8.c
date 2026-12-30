/* FT8 / FT4 / FT2 receive. Base: mods/ft8 of JJ1BBY/ic_cfw_apps (MIT). Changes by EA2OY (GPLv3): FT2,
 * coherent decoding from the audio (coh.c), slot times in quarter seconds, slot clock set by the signals heard.
 * audio.rx (interrupt): 48 kHz -> 8 kHz (mean of 6) into a ring.
 * worker thread: one block per symbol (FT8 0.16 s, FT4 0.048 s, FT2 0.024 s) -> ft8_lib
 * monitor (waterfall); after a slot (15 s / 7.5 s / 3.75 s), find candidates, decode,
 * hand the list to the QSO logic and the display.
 * The mode can be switched at run time (panel [MODE]): the monitor is set up
 * again in the memory of the FT8 set-up (glue.c), which is the larger one. */
#include "../../comun/datos.h"
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "common/monitor.h"
#include "ft8/decode.h"
#include "ft8/message.h"
#include "ft8/encode.h"
#include "ft8/constants.h"
#include "ft8_snr.h"
#include "ft8_hash.h"
#include "ft8_shared.h"
#include "sync.h"

#define RATE 8000
#define RING 16384u                       /* about 2 s at 8 kHz: decoding runs up to 1 s into the next slot */

/* the ring (16 KB) comes from the module heap (ic_alloc) when the worker
 * starts, so that the module area keeps room for the QSO build (the firmware's
 * heap has only some 8 KB above its reserve once the monitor has its blocks);
 * until then audio.rx drops the samples */
static int16_t *volatile ring;
static volatile uint32_t wr, rd;          /* sample counters */
static volatile uint32_t synced;         /* (defined below: the slot clock) */
static uint32_t started;

/* slot boundaries from the radio's clock (ui.tick): the sample counter at
 * the moment the second became a multiple of 15 */
static volatile uint32_t slot_seq, slot_mark;
static struct ic_clock slot_clock;        /* written by ui.tick at each boundary */
static volatile uint32_t slot_parity;     /* 0: second 0/30 (FT8), 0/15/30/45 (FT4); 1: the others */
static uint32_t run_parity;
static struct ic_clock run_clock;         /* the slot being processed (worker's copy) */
static uint8_t last_sec = 0xFF;

__attribute__((target("general-regs-only")))
void on_audio(const int16_t *s)
{
    int16_t *const r = ring;
    if (!r)
        return;
    uint32_t w = wr;
    for (int i = 0; i < IC_AUDIO_RX_BLOCK; i += 6) {
        int32_t sum = s[i] + s[i + 1] + s[i + 2] + s[i + 3] + s[i + 4] + s[i + 5];
        r[w % RING] = (int16_t)(sum / 6);
        w++;
    }
    wr = w;
}

uint32_t ft8_rx_samples(void)
{
    return wr;
}

/* callsign hash table for messages that refer to hashed callsigns (hash.c) */
static void *calls;                     /* its memory, from the heap (worker start) */

static void save_hash(const char *callsign, uint32_t hash)
{
    ft8_hash_save(callsign, hash);
}

static bool lookup_hash(ftx_callsign_hash_type_t type, uint32_t hash, char *callsign)
{
    int shift = type == FTX_CALLSIGN_HASH_10_BITS ? 12 : type == FTX_CALLSIGN_HASH_12_BITS ? 10 : 0;
    return ft8_hash_find(hash, shift, callsign) != 0;
}

static ftx_callsign_hash_interface_t hash_if = { lookup_hash, save_hash };

void *ft8_hash_if(void)
{
    return &hash_if;
}

/* ---- the last decoded slot (shown by ui.c) ---- */
static struct ft8_slot last, *work;      /* work: from the heap (worker start) */
static uint32_t overlay_ok;
/* `last` is written by the worker only, and the worker also draws it (ft8_ui_draw), so a draw never
 * sees half a list. The touch and key handlers run in other tasks and can come in the middle of the
 * copy: they take a line through ft8_slot_line, which gives a whole line of one slot or nothing
 * (last_seq is odd while `last` is being written, and changes with every write). */
static volatile uint32_t last_seq;

const struct ft8_slot *ft8_last_slot(void)
{
    return &last;
}

int ft8_slot_line(uint32_t i, struct ft8_decode *out, uint32_t *parity)
{
    uint32_t q = last_seq;
    if ((q & 1u) || i >= last.n || i >= FT8_MAX_DECODES)
        return 0;
    *out = last.d[i];
    *parity = last.parity;
    return last_seq == q;
}

static uint32_t pub_wait, empties;             /* a list waits (ft8_ui_hold); slots without anybody since the list shown */
static uint32_t cty_ask, cty_added, cty_wait;  /* countries still to be read from the card for `last` */

/* the worker's loop, after the draw: one callsign from the card, once the list's text is all queued
 * (or after a second, when nothing is being shown) */
static void cty_step(void)
{
    if (!cty_ask || pub_wait || !(ft8_ui_idle() || ++cty_wait > 50u))
        return;
    uint32_t r = ft8_cty_fill(work, 1);
    cty_added |= r & 1u;
    if (r & 2u)
        return;                                 /* more callsigns: the next pass */
    cty_ask = 0;
    if (cty_added) {
        last_seq++;
        for (uint32_t i = 0; i < work->n; i++) {    /* the same lines: only the countries (and flags) are new */
            memcpy(last.d[i].country, work->d[i].country, sizeof last.d[i].country);
            last.d[i].flag = work->d[i].flag;
            last.d[i].ent = work->d[i].ent;
        }
        last_seq++;
        for (uint32_t i = 0; ft8_log_paises_ok() && i < work->n; i++)
            if (work->d[i].ent != 0xFFFFu && !Tr_PaisVisto(work->d[i].ent)) {
                ft8_ui_dirty();                     /* a new country colours its line too: draw it all */
                return;
            }
        ft8_ui_countries();
    }
}

static monitor_t mon;
/* from the heap at the worker's start, after the monitor */
static float *frame;                       /* one block: FT8 1280 samples, FT4 384 */
static ftx_candidate_t *cand;              /* 100 */
static ftx_message_t *seen;                /* 32 */
static volatile uint32_t mode, req_mode;        /* current / requested mode (M_FT8, M_FT4, M_FT2) */
static int16_t *raw;                       /* the slot's audio at 8 kHz, for coh.c */
#define RAW_MAX (NSPS_MAX * 94u)
static float *coh_work;
static uint32_t run_mark;                  /* the sample the slot being processed starts at */
static volatile int32_t time_adj;          /* samples the slots start after (+) the radio's clock */
static volatile int32_t used_adj, slot_adj;    /* the one the boundaries follow; that of the last boundary */
static int32_t run_adj;                    /* that of the slot being processed */

const char *ft8_mode_name(int m)
{
    static const char n[M_COUNT][5] =
#ifdef LQ
        { "LQ8", "LQ4", "LQ2", "LQ16" };
#else
        { "FT8", "FT4", "FT2" };
#endif
    return n[m >= 0 && m < M_COUNT ? m : 0];
}

int32_t ft8_time_adj_ms(void)
{
    return time_adj / 8;
}
static uint32_t slots, decoded_total;

/* ---- diagnostics on the radio (build setting diag): one line per event appended to
 * C:\IC-705\FT8DIAG.TXT. T = seconds since the module started (ui.tick, 1600 a second). ---- */
#if IC_CFG_DIAG
static uint32_t dg_overruns, dg_cand, dg_dec;

static char *dg_num(char *p, uint32_t v)
{
    char t[10];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *p++ = t[--n];
    return p;
}

static void diag(const char *tag, const char *const *names, const uint32_t *vals, int n)
{
    char b[200], *p = b;
    uint32_t t = ic_tick_count();
    *p++ = 'T';
    *p++ = '=';
    p = dg_num(p, t / 1600u);
    *p++ = '.';
    p = dg_num(p, t % 1600u / 160u);
    *p++ = ' ';
    while (*tag)
        *p++ = *tag++;
    for (int i = 0; i < n && p < b + 170; i++) {
        *p++ = ' ';
        for (const char *s = names[i]; *s; s++)
            *p++ = *s;
        *p++ = '=';
        p = dg_num(p, vals[i]);
    }
    *p++ = '\r';
    *p++ = '\n';
    static const char path[] = "C:\\IC-705\\" APP_N "DIAG.TXT";
    int h = ic_file_open(path, 2);
    if (h < 0)
        h = ic_file_open(path, 1);
    if (h >= 0) {
        ic_file_write(h, b, (uint32_t)(p - b));
        ic_file_close(h);
    }
}
#define DIAG(tag, ...) do { static const char *const dn_[] = { DIAG_NAMES }; const uint32_t dv_[] = { __VA_ARGS__ }; \
    diag(tag, dn_, dv_, (int)(sizeof dv_ / sizeof dv_[0])); } while (0)
#endif

static int nseen;
static int16_t dts[32];                    /* lateness of the signals, ms */
static uint32_t ids[32];                   /* and who sends them (sync.c) */

/* an expedition's double message (i3 0, n3 1: "K1ABC RR73; W9XYZ <KH1/KH7Z> -08"), which ft8_lib does not write: its two calls are
 * those of a standard message, then come ten bits of the Fox's hash and five of the report */
static int zorro(const ftx_message_t *m, char *out)
{
#ifdef LQ
    (void)m; (void)out;
    return 0;
#else
    const uint8_t *const b = m->payload;
#define BIT(i) (b[(i) >> 3] >> (7 - ((i) & 7)) & 1u)
    if (BIT(74) | BIT(75) | BIT(76) | BIT(71) | BIT(72) | !BIT(73))
        return 0;
    ftx_message_t s;
    ftx_message_init(&s);
    memset(s.payload, 0, sizeof s.payload);
    uint32_t h = 0, r = 0;
    const uint32_t cola = 32403u << 3 | 1u;                  /* RR73, and the type */
    for (uint32_t i = 0; i < 77u; i++) {
        const uint32_t v = i < 28u ? BIT(i) : i == 28u || i == 57u || i == 58u ? 0u : i < 57u ? BIT(i - 1u) : cola >> (76u - i) & 1u;
        s.payload[i >> 3] |= (uint8_t)(v << (7u - (i & 7u)));
    }
    for (uint32_t i = 56; i < 66u; i++)
        h = h << 1 | BIT(i);
    for (uint32_t i = 66; i < 71u; i++)
        r = r << 1 | BIT(i);
#undef BIT
    char t[FTX_MAX_MESSAGE_LENGTH], c[14] = "";
    ftx_message_offsets_t o;
    if (ftx_message_decode(&s, &hash_if, t, &o) != FTX_MESSAGE_RC_OK)
        return 0;
    char *const e = strchr(t, ' '), *const f = e ? strchr(e + 1, ' ') : 0;
    if (!f || strchr(t, '<') || !strcmp(t, "CQ") || (uint32_t)(e - t) > 7u || (uint32_t)(f - e) > 8u)
        return 0;
    *e = *f = 0;
    const int db = 2 * (int)r - 30, a = db < 0 ? -db : db;
    /* the whole has to fit in FTX_MAX_MESSAGE_LENGTH: two calls, 14 signs, the Fox */
    const int sabe = hash_if.lookup_hash(FTX_CALLSIGN_HASH_10_BITS, h, c) && strlen(t) + strlen(e + 1) + strlen(c) + 14u < FTX_MAX_MESSAGE_LENGTH;
    char *p = stpcpy(stpcpy(stpcpy(out, t), " RR73; "), e + 1);
    p = stpcpy(p, sabe ? " <" : " <...");
    if (sabe)
        p = stpcpy(p, c);
    p = stpcpy(p, "> ");
    *p++ = db < 0 ? '-' : '+';
    *p++ = (char)('0' + a / 10);
    *p++ = (char)('0' + a % 10);
    *p = 0;
    return 1;
#endif
}

/* one decoded message: into the list, unless it is there already; 0 = already there */
static int take(const ftx_message_t *msg, const ftx_candidate_t *c, float hz, int start, float noise)
{
    static const float offset[M_COUNT] = { SNR_OFFSET, SNR_OFFSET_FT4, SNR_OFFSET_FT2,
#ifdef LQ
        SNR_OFFSET - 3.0f                        /* tonos a la mitad: a cada uno le toca la mitad del ruido */
#endif
    };
    for (int k = 0; k < nseen; k++)
        if (seen[k].hash == msg->hash && !memcmp(seen[k].payload, msg->payload, sizeof msg->payload))
            return 0;
    if (nseen >= 32)
        return 0;
    char text[FTX_MAX_MESSAGE_LENGTH];
    ftx_message_offsets_t off;
    if (!zorro(msg, text) && ftx_message_decode(msg, &hash_if, text, &off) != FTX_MESSAGE_RC_OK)
        return 0;                              /* a type that is not shown, or noise that passed the CRC */
    dts[nseen] = (int16_t)(start / 8 - 500);
    ids[nseen] = Sync_Id(text);
    seen[nseen++] = *msg;
    ic_log_u32("ft8.hz", (uint32_t)(hz + 0.5f));
    ic_log(text);
    ic_bus_say(text);
    if (work->n < FT8_MAX_DECODES) {
        struct ft8_decode *d = &work->d[work->n++];
        d->hz = (uint16_t)(hz + 0.5f);
        uint8_t tones[FT4_NN];                 /* the longer of the two */
        if (rx_es4(mode))
            ft4_encode(msg->payload, tones);
        else
            ft8_encode(msg->payload, tones);
        d->snr = (int16_t)ft8_snr(&mon.wf, c, tones, noise, offset[mode]);
        strncpy(d->text, text, sizeof d->text - 1);
        d->text[sizeof d->text - 1] = 0;
        d->country[0] = 0;
        d->flag = 0;
        d->ent = 0xFFFFu;
        d->km = -1;
        const char *g = strrchr(text, ' ');         /* the grid is the last word */
        if (g)
            d->km = Tr_Distancia(ft8_cfg.mygrid, g + 1);
    }
    decoded_total++;
    return 1;
}

/* the median lateness of the slot's signals (shown), and what they say of the slot clock (sync.c: how exactly the
 * IC-7300's own clock runs is not known, and it is set by hand to the second). The radio's clock is not touched. */
static struct sync tsync;

static void lateness(void)
{
    const int32_t was = tsync.adj;
    if (!ic_setting_int("time_sync")) {
        if (was || time_adj)
            ic_log("ft8.time_sync_off");
        Sync_Reset(&tsync);
        time_adj = 0;
    } else {
        time_adj = Sync_Slot(&tsync, mode, run_adj / 8, ids, dts, (uint32_t)nseen, ft8_qso_running()) * 8;
        if (tsync.adj != was)
            ic_log_u32("ft8.time_adj_ms", (uint32_t)tsync.adj);
    }
    work->dt_ms = 0;
    if (!nseen)
        return;
    for (int i = 1; i < nseen; i++) {
        int16_t v = dts[i];
        int k = i;
        for (; k && dts[k - 1] > v; k--)
            dts[k] = dts[k - 1];
        dts[k] = v;
    }
    work->dt_ms = dts[nseen / 2];
}

int ft8_time_far(void)
{
    return tsync.far;
}

/* what is on the air in this slot, in steps of 50 Hz: where there is room for us (hueco.c) */
static void occupied(void)
{
    static uint32_t dial;
    uint32_t sum[HU_CELDAS] = { 0 }, cnt[HU_CELDAS] = { 0 };
    uint8_t lev[HU_CELDAS];
    const uint32_t f = ic_frequency_hz(), sub = (uint32_t)mon.wf.freq_osr, bins = (uint32_t)mon.wf.num_bins;
    if (f > dial + 500u || dial > f + 500u)
    {
        Hu_Borra();                                /* another band */
        empties = 99u;
    }
    dial = f;
    for (uint32_t s = 0; s < sub; s++)
        for (uint32_t b = 0; b < bins; b++) {
            const uint32_t c = (uint32_t)(((float)(mon.min_bin + (int)b) + (float)s / (float)sub) / mon.symbol_period) / 50u;
            if (c >= HU_CELDAS)
                break;
            const uint8_t *m = mon.wf.mag + s * bins + b;
            for (int k = 0; k < mon.wf.num_blocks; k++, m += mon.wf.block_stride)
                sum[c] += *m;
            cnt[c] += (uint32_t)mon.wf.num_blocks;
        }
    for (uint32_t c = 0; c < HU_CELDAS; c++)
        lev[c] = (uint8_t)(cnt[c] ? sum[c] / cnt[c] : 0u);
    Hu_Oye(run_parity, lev);
    for (uint32_t i = 0; i < work->n; i++)
        Hu_Senal(run_parity, work->d[i].hz, mode == M_FT2 ? 170 : mode == M_FT4 ? 90 : mode == M_LQ16 ? 25 : 50);
}

/* the list on the screen. An empty slot does not take the last one away, for three slots: half of the slots may well be empty,
 * or ours */
static void publish(void)
{
    pub_wait = 0;
    if (!work->n && last.valid && last.n && empties < 3u) {
        empties++;
        return;
    }
    empties = 0;
    last_seq++;
    last = *work;                               /* one copy: the display never sees a half list */
    last_seq++;
    ft8_ui_new_slot();
}

static void decode_slot(void)
{
    nseen = 0;
    work->n = 0;
    work->start = run_clock;
    work->parity = run_parity;
    work->mode = mode;
    work->valid = 1;
    int n = ftx_find_candidates(&mon.wf, 100, cand, 8);
    float noise = ft8_noise_power(&mon.wf);
    ic_log_u32("ft8.candidates", (uint32_t)n);
#if IC_CFG_DIAG
    dg_cand = (uint32_t)n;
#endif
    /* first ft8_lib's way for all the candidates (fast), then coh.c for the rest, the best first, while
     * there is time left to answer in the next slot */
    /* what is known beforehand (AP): in a contact, that he writes to us, near where he was; else a CQ or something for us. In FT4 and
     * FT2 it would cost as much time as all the rest: there, only while we are calling or in a contact */
    static rx_ap_t ap[3];
    char his[12], t[40];
    uint32_t his_hz = 0;
    int ap_c = 0, ap_n = 0;
    const int suyo = ft8_cfg.ap && ft8_cfg.mycall[0] && ft8_qso_contacto(his, &his_hz);
    if (suyo) {
        stpcpy(stpcpy(stpcpy(stpcpy(t, ft8_cfg.mycall), " "), his), " RR73");
        ap_c = rx_ap_texto(&ap[0], t, 58, &hash_if);
    }
    if (ft8_cfg.ap && (!rx_es4(mode) || ft8_qso_running())) {
        if (ft8_cfg.mycall[0]) {
            stpcpy(stpcpy(t, ft8_cfg.mycall), " K1ABC FN42");
            ap_n = rx_ap_texto(&ap[1], t, 29, 0);
        }
        if (!rx_es4(mode))
            ap_n += rx_ap_texto(&ap[1 + ap_n], "CQ K1ABC FN42", 29, 0);
    }
    uint32_t end = run_mark + rx_slot_q(mode) * 2000u, got[4] = { 0, 0, 0, 0 };
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < n; i++) {
            ftx_message_t msg;
            ftx_decode_status_t st;
            float hz = (mon.min_bin + cand[i].freq_offset + (float)cand[i].freq_sub / mon.wf.freq_osr) / mon.symbol_period;
            int start = rx_start(mode, mon.wf.time_osr, mon.wf.freq_osr, &cand[i]);
            if (!pass) {
                if (!ftx_decode_candidate(&mon.wf, &cand[i], 25, &msg, &st))
                    continue;
            } else {
                if (got[i >> 5] >> (i & 31) & 1u)
                    continue;
                if ((int32_t)(wr - end) > (int32_t)(mode == M_FT2 ? 4800u : mode == M_FT4 ? 5600u : 8000u)) {
                    ic_log_u32("ft8.coh_cut", (uint32_t)(n - i));
                    break;
                }
                const int alli = ap_c && hz < (float)his_hz + 20.0f && hz > (float)his_hz - 20.0f;
                rx_ap = alli ? ap : ap + 1;
                rx_ap_n = alli ? 1 + ap_n : ap_n;
                if (!rx_coh_decode(raw, mon.wf.num_blocks * mon.block_size, mon.block_size, &hz, &start, coh_work, 25, &msg, &st))
                    continue;
            }
            take(&msg, &cand[i], hz, start, noise);
            /* the other candidates of the same signal need no second look */
            for (int k = 0; k < n; k++) {
                int df = cand[k].freq_offset - cand[i].freq_offset, dt = cand[k].time_offset - cand[i].time_offset;
                if (df <= 1 && df >= -1 && dt <= 2 && dt >= -2)
                    got[k >> 5] |= 1u << (k & 31);
            }
        }
    lateness();
    ic_log_u32("ft8.decode_ms", (wr - run_mark - (uint32_t)(mon.wf.num_blocks * mon.block_size)) / 8u);
    ic_log_u32("ft8.decoded", (uint32_t)nseen);
#if IC_CFG_DIAG
    dg_dec = (uint32_t)nseen;
#endif
    /* by audio frequency: a station that calls again is near the same row in the next slot (the
     * decoder finds them in the order of their sync scores, which changes from slot to slot) */
    for (uint32_t i = 1; i < work->n; i++) {
        struct ft8_decode d = work->d[i];
        uint32_t k = i;
        for (; k && work->d[k - 1].hz > d.hz; k--)
            work->d[k] = work->d[k - 1];
        work->d[k] = d;
    }
    /* the list goes up at once, with the countries that are remembered; those that need the card
     * (ctyfile.c) are read afterwards, one callsign a pass of the worker's loop, and added to the
     * picture: the card holds back neither the list nor the next slot's samples */
    occupied();
    cty_ask = ft8_cty_fill(work, 0) ? 1u : 0u;
    cty_added = cty_wait = 0;
    ft8_tx_heard(work);                        /* a station near our audio frequency (tx.c) */
    ft8_qso_slot(work);                        /* decide what to send next */
    if (ft8_ui_hold(wr))
        pub_wait = 1;
    else
        publish();
}

static void synced_reset(void);

static int monitor_ok(void)
{
    return mon.wf.mag && mon.window && mon.last_frame && mon.fft_cfg;
}

/* FT8: 300..2700 Hz, the passband of the 2.4 kHz filter (FIL2 of the FT8
 * preset); the waterfall is then 71 KB and fits next to the FFT work.
 * FT4: two time steps per symbol (with one, signals that start half a symbol
 * off the block grid were not decoded at all, tests/test_ft8_snr.py). On the IC-7300 there is room for
 * two in FT8 as well (time_osr), 142 KB. */
static void setup_monitor(uint32_t m)
{
    rx_set_mode(m);
    monitor_config_t cfg = { 300.0f, rx_es4(m) ? 2650.0f : 2700.0f, RATE, rx_es4(m) ? 2 : IC_CFG_TIME_OSR, 2,
                             rx_es4(m) ? FTX_PROTOCOL_FT4 : FTX_PROTOCOL_FT8 };
    monitor_init(&mon, &cfg);
    ft8_alloc_done();
}

/* the slot that ended at the last boundary: 1 = nothing more is coming from it */
static volatile uint32_t receiving;             /* the slot_seq being received or decoded, 0 = none */
int ft8_slot_done(void)
{
    uint32_t r = receiving;
    return !r || r == slot_seq;
}

int ft8_mode(void)
{
    return (int)mode;
}

/* the UI: switch the mode (done by the worker, between slots) */
void ft8_request_mode(int m)
{
    if (m >= 0 && m < M_COUNT)
        req_mode = (uint32_t)m;
}

volatile uint32_t ft8_worker_ready;               /* set up: the launcher's entry may act (ui.c) */

static void worker(void *arg)
{
    (void)arg;
    /* the display buffer must come from the uncached heap: take it first */
    overlay_ok = (uint32_t)ft8_ui_open();
    ft8_evlog_start();                         /* the events to FT8EVT.TXT from here on */
    ft8_cfg_load();                            /* the settings file on the SD card */
    ft8_freq_load();                           /* the list of FT8 / FT4 frequencies (freq.c) */
    ft8_ui_preset_boot();                      /* FT8 was running at a power cut: settings back */
    /* always FT8 (LQ16) first: its blocks are the larger ones, and the others reuse them */
    ft8_alloc_record(1);
    setup_monitor(M_LARGO);
    ft8_alloc_record(0);
    if (monitor_ok() && ft8_cfg.mode != M_LARGO) {
        ft8_alloc_reuse();
        setup_monitor((uint32_t)ft8_cfg.mode);
    }
    mode = req_mode = (uint32_t)ft8_cfg.mode;
    if (!monitor_ok()) {
        ic_log("ft8.no_memory");
        if (overlay_ok) {
            ic_overlay_print(4, 150, "FT8: NOT ENOUGH MEMORY", 2, 1);
            ic_overlay_window(150, 112);
            ic_overlay_show(1);
        }
        for (;;) {
            ft8_evlog_poll(0);
            ic_sleep_ms(1000);
        }
    }
    frame = ic_alloc(NSPS_MAX * sizeof *frame);
    cand = ic_alloc(100u * sizeof *cand);
    seen = ic_alloc(32u * sizeof *seen);
    work = ic_alloc(sizeof *work);
    calls = ic_alloc(ft8_hash_bytes());
    raw = ic_alloc(RAW_MAX * sizeof *raw);
    coh_work = ic_alloc(RX_COH_FLOATS * sizeof *coh_work);
    int16_t *rg = ic_alloc(RING * sizeof *rg);
    ring = rg;
    ft8_hash_init(calls);
    ft8_hash_keep(ft8_cfg.mycall);              /* our own callsign is never pushed out of the table */
    if (!frame || !cand || !seen || !work || !calls || !rg || !raw || !coh_work || !ft8_snr_init()) {
        ic_log("ft8.no_memory_buffers");
        for (;;) {
            ft8_evlog_poll(0);
            ic_sleep_ms(1000);
        }
    }
    ic_log_u32("ft8.block", (uint32_t)mon.block_size);
    ic_log_u32("ft8.wf_bytes", (uint32_t)(mon.wf.max_blocks * mon.wf.time_osr * mon.wf.freq_osr * mon.wf.num_bins));
    ic_log_u32("ft8.heap_left", ic_alloc_left());
    ic_log_u32("ft8.overlay", overlay_ok);
    ft8_qso_init();
    Tr_Memoria(ic_alloc(TR_BYTES));
    ft8_log_load();
    Vi_Carga();
    ft8_tx_prepare();
    ft8_tx_set_mode((int)mode);
    ft8_ui_dirty();
    uint32_t seen_seq = slot_seq, running = 0, was_launched = 0;
    ft8_worker_ready = 1;
#if IC_CFG_DIAG
    uint32_t dg_hb = ic_tick_count(), dg_t0 = 0, dg_busy = 0;
    {
        struct ic_clock c0;
        ic_clock(&c0);
#define DIAG_NAMES "block", "maxblocks", "wfbytes", "heapleft", "overlay", "hour", "min", "sec"
        DIAG("START", (uint32_t)mon.block_size, (uint32_t)mon.wf.max_blocks,
             (uint32_t)(mon.wf.max_blocks * mon.wf.time_osr * mon.wf.freq_osr * mon.wf.num_bins), ic_alloc_left(),
             overlay_ok, c0.hour, c0.min, c0.sec);
#undef DIAG_NAMES
    }
#endif
    for (;;) {
#if IC_CFG_DIAG
        if (ic_tick_count() - dg_hb >= 5u * 1600u) {          /* every 5 s: is anything moving? */
            struct ic_clock c1;
            ic_clock(&c1);
            dg_hb = ic_tick_count();
#define DIAG_NAMES "launched", "running", "blocks", "backlog", "wr", "seq", "synced", "slots", "overruns", "busy_ms", "min", "sec"
            DIAG("HB", (uint32_t)ft8_ui_launched(), running, (uint32_t)mon.wf.num_blocks, wr - rd, wr, slot_seq, synced,
                 slots, dg_overruns, dg_busy * 10u / 16u, c1.min, c1.sec);
#undef DIAG_NAMES
            dg_busy = 0;
        }
        dg_t0 = ic_tick_count();
#endif
        uint32_t now_launched = (uint32_t)ft8_ui_launched();
        if (now_launched != was_launched) {           /* the voice memory: put aside / back (file work) */
            was_launched = now_launched;
            ft8_tx_launch((int)now_launched);
            ft8_ui_preset_marker((int)now_launched);
            ft8_ui_dirty();
        }
        /* taken out of RAM (SD builds): stopped above, the
         * voice memory back, nothing being sent: this thread is done */
        if (ic_module_stopping() && !now_launched && !ft8_tx_active()) {
            ic_log("ft8.worker_done");
            ft8_evlog_poll(1);
            return;
        }
        if (req_mode != mode && !ft8_tx_active()) {    /* switch the mode */
            ft8_qso_stop();
            ft8_tx_unqueue();
            ft8_alloc_reuse();
            uint32_t m = req_mode;
            setup_monitor(m);
            mode = m;
            ft8_tx_set_mode((int)mode);
            Hu_Borra();
            last_seq++;
            last.n = 0;
            last.valid = 0;
            pub_wait = empties = 0;
            last_seq++;
            cty_ask = 0;
            running = 0;
            synced_reset();
            seen_seq = slot_seq;
            ic_log_u32("ft8.mode", mode);
            ft8_ui_dirty();
        }
        /* first finish the slot being processed: its last block is complete
         * only just before the next boundary (FT4: 59,904 of 60,000 samples,
         * 12 ms; the loop wakes every 20 ms), so the new slot must not throw
         * it away */
        while (running && wr - rd >= (uint32_t)mon.block_size) {
            if (wr - rd > RING) {                          /* fell behind: skip */
                rd = wr - (uint32_t)mon.block_size;
                ic_log("ft8.overrun");
#if IC_CFG_DIAG
                dg_overruns++;
#endif
            }
            int16_t *rw = raw + mon.wf.num_blocks * mon.block_size;
            for (int i = 0; i < mon.block_size; i++) {
                rw[i] = ring[(rd + (uint32_t)i) % RING];
                frame[i] = rw[i] * (1.0f / 32768.0f);
            }
            rd += (uint32_t)mon.block_size;
            monitor_process(&mon, frame);
            if (mon.wf.num_blocks >= mon.wf.max_blocks) {
                slots++;
                ic_log_u32("ft8.slot", slots);
#if IC_CFG_DIAG
                uint32_t dg_d0 = ic_tick_count();
                dg_cand = dg_dec = 0;
#endif
                decode_slot();
#if IC_CFG_DIAG
#define DIAG_NAMES "n", "candidates", "decoded", "decode_ms", "overruns", "backlog"
                DIAG("SLOT", slots, dg_cand, dg_dec, (ic_tick_count() - dg_d0) * 10u / 16u, dg_overruns, wr - rd);
#undef DIAG_NAMES
#endif
                running = 0;                       /* wait for the next boundary */
                receiving = 0;
            }
        }
        if (slot_seq != seen_seq) {                /* a slot starts: from its first sample */
            seen_seq = slot_seq;
            uint32_t mark = slot_mark;
#if IC_CFG_DIAG
#define DIAG_NAMES "seq", "hour", "min", "sec", "parity", "mark", "wr", "launched"
            DIAG("BOUNDARY", slot_seq, slot_clock.hour, slot_clock.min, slot_clock.sec, slot_parity, mark, wr,
                 (uint32_t)ft8_ui_launched());
#undef DIAG_NAMES
#endif
            run_clock = slot_clock;
            run_parity = slot_parity;
            run_mark = mark;
            run_adj = slot_adj;
            rd = (wr - mark < RING - 2u * (uint32_t)mon.block_size) ? mark : wr;
            monitor_reset(&mon);
            running = 1;
            receiving = seen_seq;
        }
        if (running && !ft8_ui_launched())           /* not started: no decoding */
            running = 0;
        /* our own transmission: nothing to hear in this slot, and decoding it
         * (silence: up to 100 false candidates) would take long enough that
         * the start of the next slot falls out of the ring */
        if (running && ft8_tx_active()) {
            running = 0;
            ic_log("ft8.skip_tx_slot");
        }
        if (!running)
            receiving = 0;
        ft8_cfg_poll();
        ft8_qso_poll();
        ft8_ui_draw();
        if (!ft8_ui_hold(wr) && pub_wait)
            publish();
        cty_step();
        if (!ft8_tx_active()) {                    /* not while sending: the radio reads the voice file then */
            if (now_launched && !cty_ask && ft8_ui_idle())
                ft8_log_paises();
            ft8_evlog_poll(0);
        }
#if IC_CFG_DIAG
        dg_busy += ic_tick_count() - dg_t0;        /* the pass without its sleep */
#endif
        ic_sleep_ms(20);
    }
}

/* Slot boundaries. They are counted from the receive samples (8 kHz: FT8 120000, FT4 60000, FT2 30000) and
 * held to the radio's clock, plus the correction found from the signals (time_adj), at every second that is
 * a multiple of 15: a boundary of all three modes. Not while transmitting (the clock was seen to fall behind
 * then, in the emulator). Times inside the minute are kept in quarters of a second. */
static uint32_t next_mark, next_q;

static void synced_reset(void)
{
    synced = 0;                                /* wait for the clock's next boundary */
}

static void boundary(const struct ic_clock *c, uint32_t q, uint32_t mark)
{
    uint32_t step = rx_slot_q(mode);
    slot_mark = mark;
    slot_clock = *c;
    slot_clock.sec = (uint8_t)(q / 4u);
    slot_parity = (q / step) & 1u;
    slot_seq++;
    slot_adj = used_adj;
    next_mark = mark + step * 2000u;
    next_q = (q + step) % 240u;
    synced = 1;
    ft8_tx_slot(slot_parity, mark);
}

/* one minute later (+1) or earlier (-1), inside the day */
static void minute(struct ic_clock *t, int d)
{
    int m = t->hour * 60 + t->min + d;
    m = (m + 1440) % 1440;
    t->hour = (uint8_t)(m / 60);
    t->min = (uint8_t)(m % 60);
}

void Ui_Bus(void);
void on_tick(void)
{
    Dat_Bus();
    Ui_Bus();
    struct ic_clock c;
    ic_clock(&c);
    uint32_t now = wr;
    if (c.sec != last_sec) {
        if (last_sec != 0xFF && c.sec % (mode == M_LQ16 ? 30u : 15u) == 0 && c.sec < 60u && !ft8_tx_active()) {
            uint32_t q = c.sec * 4u, step = rx_slot_q(mode);
            uint32_t at = now + (uint32_t)time_adj;       /* where this boundary really is */
            if (!synced) {
                next_mark = at;
                next_q = q;
                synced = 1;
            } else {
                uint32_t want = next_q == q ? at : next_q == (q + step) % 240u ? at + step * 2000u : 0u;
                int32_t e = (int32_t)(want - next_mark);
                if (next_q != q && next_q != (q + step) % 240u)
                    synced = 0;                          /* the clock was set: again from its next boundary */
                else if (e > 80 || e < -80)              /* 10 ms: less is the tick's own jitter */
                    next_mark = want;
            }
            used_adj = (int32_t)(at - now);
        }
        last_sec = c.sec;
    }
    if (synced && (int32_t)(now - next_mark) >= 0) {
        while (now - next_mark >= rx_slot_q(mode) * 2000u) {   /* a boundary long past (a late correction) */
            next_mark += rx_slot_q(mode) * 2000u;
            next_q = (next_q + rx_slot_q(mode)) % 240u;
        }
        /* the minute as the clock has it now, seen from the boundary's side of second 0 */
        struct ic_clock t = c;
        if (next_q < 60u && c.sec >= 45u)
            minute(&t, 1);
        else if (next_q >= 180u && c.sec < 15u)
            minute(&t, -1);
        boundary(&t, next_q, next_mark);
    }
    ft8_tx_tick();
    ft8_ui_tick();
    if (!started) {
        started = 1;
        /* 32 KB: monitor_process (ft8_lib) keeps two FFT-sized arrays on the stack,
         * about 20 KB for FT8 (LQ16: 40); 16 KB overflowed */
        ic_log_u32("ft8.thread", ic_thread_start(worker, 0, 12288u + NSPS_MAX * 16u));
    }
}
