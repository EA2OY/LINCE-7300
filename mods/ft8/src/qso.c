/* FT8 QSO, both as the station calling CQ and as the one answering a CQ,
 * MIT.
 * Calling CQ: we transmit in even slots (second 0/30) and listen in odd ones.
 * After each odd slot's decode:
 *   CQ:     replies to us ("MYCALL HIS GRID" or "MYCALL HIS -NN") -> pick one
 *           (the user's pick if any, else a new station, then the strongest),
 *           send "HIS MYCALL -NN" -> REPORT. No reply -> CQ again.
 *   REPORT: "MYCALL HIS R-NN" -> send "HIS MYCALL RR73", log it -> RR73.
 *           Nothing new from him -> repeat the report, at most `retries`
 *           times, then give up -> CQ.
 *   RR73:   he repeats R-NN -> RR73 once more; otherwise -> CQ.
 * Answering a CQ (the user picks a "CQ ..." line): we transmit in the slots
 * of the other parity than his. After each of his slots:
 *   CALL:   "MYCALL HIS -NN" -> send "HIS MYCALL R-NN" -> R-REPORT.
 *           Nothing -> call again, at most `retries` times, then stop.
 *   R-REPORT: "MYCALL HIS RR73" (or RRR, 73) -> send "HIS MYCALL 73", log it,
 *           stop. He repeats -NN -> R-NN again. Nothing -> repeat, at most
 *           `retries` times, then stop.
 * More than `max_tx` transmissions in a row stop everything (no forgotten
 * transmitter). Only the worker thread runs this; the UI sets requests. */
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ft8/message.h"
#include "ft8_shared.h"
#include "../../comun/datos.h"

enum { Q_OFF, Q_CQ, Q_REPORT, Q_RR73, Q_CALL, Q_RREPORT };
static const char *const state_name[] = { "IDLE", "CQ", "REPORT", APP_N[0] == 'F' ? "RR73" : "73", "CALL", "R-REPORT" };

static uint32_t state, tries, txcount, rr73_again;
static uint32_t my_parity;                 /* the slots we transmit in: 0 = second 0/30, 1 = 15/45 */
/* a CQ the user chose to answer (set by the UI, taken by the worker) */
static volatile uint32_t req_call;
static struct { char call[12], grid[5], rcvd[4]; uint32_t parity, hz, to_us; int snr; } call_req;
static char his[12], his_rpt[4];
static struct ft8_log_entry entry;         /* the QSO being made */
static volatile uint32_t req_cq, req_stop;
static char picked[12];
static volatile uint32_t pick_valid;
static uint32_t alone;                     /* he called us while we were not calling CQ: when it is over, stop */

#ifdef LQ
#define NTOK 5
#else
#define NTOK 4
#endif
static int split(const char *text, char tok[NTOK][14])
{
    int n = 0;
    const char *p = text;
    while (*p && n < NTOK) {
        while (*p == ' ') p++;
        if (!*p) break;
        int k = 0;
        while (*p && *p != ' ' && k < 13) {            /* <CALL> (a hashed call we know): drop the brackets */
            if (*p != '<' && *p != '>')
                tok[n][k++] = *p;
            p++;
        }
        tok[n][k] = 0;
        while (*p && *p != ' ') p++;
        n++;
    }
    return n;
}

static int is_grid(const char *t)             /* RR73 has the form of one, and never is */
{
    return strlen(t) == 4 && strcmp(t, "RR73") && t[0] >= 'A' && t[0] <= 'R' && t[1] >= 'A' && t[1] <= 'R'
        && t[2] >= '0' && t[2] <= '9' && t[3] >= '0' && t[3] <= '9';
}

static int is_report(const char *t)          /* -NN or +NN */
{
    return (t[0] == '-' || t[0] == '+') && t[1] >= '0' && t[1] <= '9' && t[2] >= '0' && t[2] <= '9' && !t[3];
}

static int is_worked(const char *call)       /* on this band and in this mode */
{
    return (Tr_Mira(call, Tr_Banda(ic_frequency_hz()), (uint32_t)ft8_mode()) & TR_IGUAL) != 0;
}

static void worked(void)
{
    Tr_Apunta(his, Tr_Banda(entry.dial_hz), entry.mode);
}

static void fmt_report(char *out, int snr)
{
    if (snr > INF_MAX) snr = INF_MAX;
    if (snr < INF_MIN) snr = INF_MIN;
    out[0] = snr < 0 ? '-' : '+';
    int a = snr < 0 ? -snr : snr;
    out[1] = (char)('0' + a / 10);
    out[2] = (char)('0' + a % 10);
    out[3] = 0;
}

static void send(const char *a, const char *b, const char *c)
{
    char msg[40];
    char *p = stpcpy(msg, a);
    *p++ = ' ';
    p = stpcpy(p, b);
    if (c && *c) {
        *p++ = ' ';
        stpcpy(p, c);
    }
    ft8_tx_queue(msg, my_parity);
}

/* what a station that calls sends: its grid (LQ: and the report) */
static void llama(void)
{
#ifdef LQ
    char g[10], *p = stpcpy(g, ft8_cfg.mygrid);
    if (p > g)
        *p++ = ' ';
    stpcpy(p, entry.sent);
    send(his, ft8_cfg.mycall, g);
#else
    send(his, ft8_cfg.mycall, ft8_cfg.mygrid);
#endif
}

static void send_cq(void)
{
    char cq[8] = "CQ";
    if (ft8_cfg.cq_a) {
        cq[2] = ' ';
        strcpy(cq + 3, ft8_cq_a[ft8_cfg.cq_a]);
    }
    send(cq, ft8_cfg.mycall, ft8_cfg.mygrid);
}

/* our report to who has called us (LQ: with the R, it is also our 73) */
static void informe(void)
{
    char r[5] = "R";
    strcpy(r + 1, his_rpt);
    send(his, ft8_cfg.mycall, r + (APP_N[0] == 'F'));
}

/* the slots to call CQ in: the user's choice, or those with fewer stations */
static uint32_t cq_parity(void)
{
    if (ft8_cfg.cq_turno)
        return (uint32_t)ft8_cfg.cq_turno - 1u;
    const uint32_t a = Hu_Ocupadas(0), b = Hu_Ocupadas(1);
    return a != 0xFFu && b < a;
}

static void go(uint32_t s)
{
    state = s;
    tries = 0;
    ft8_ui_dirty();
}

/* transmissions without anybody touching the radio: the automatic answers have a limit of their own, or none (0) */
static uint32_t limit(void) { return (uint32_t)(ft8_cfg.automatico && alone ? ft8_cfg.auto_max : ft8_cfg.max_tx); }

static char *num(char *p, uint32_t v)       /* at least two digits */
{
    if (v >= 100u)
        *p++ = (char)('0' + v / 100u % 10u);
    *p++ = (char)('0' + v / 10u % 10u);
    *p++ = (char)('0' + v % 10u);
    return p;
}

/* a transmission has started (tx.c) */
void ft8_qso_sent(void)
{
    ++txcount;
    if (limit() && txcount > limit()) {
        ic_log("ft8.tx_limit");
        req_stop = 1;
    }
}

void ft8_qso_stop(void)
{
    req_stop = 1;
}

void ft8_qso_cq(int on)
{
    if (on)
        req_cq = 1;
    else
        req_stop = 1;
}

static uint32_t automatic;                 /* call_req comes from auto_slot, not from the user */
void ft8_qso_touched(void)
{
    if (ft8_cfg.automatico)
        txcount = 0;
}

/* the UI: call the station `call` heard in a slot of `parity` (a CQ, one that ends another contact, or one that called us) */
void ft8_qso_call(const char *call, const char *grid, uint32_t parity, int snr, uint32_t hz, const char *rcvd)
{
    if (req_call)
        return;
    strncpy(call_req.call, call, sizeof call_req.call - 1);
    call_req.call[sizeof call_req.call - 1] = 0;
    strncpy(call_req.grid, grid, sizeof call_req.grid - 1);
    call_req.grid[sizeof call_req.grid - 1] = 0;
    call_req.parity = parity & 1u;
    call_req.snr = snr;
    call_req.hz = hz;
    call_req.to_us = rcvd != 0;
    call_req.rcvd[0] = 0;
    if (rcvd && strlen(rcvd) < sizeof call_req.rcvd)
        strcpy(call_req.rcvd, rcvd);
    req_call = 1;
}

int ft8_qso_running(void)
{
    return state != Q_OFF;
}

int ft8_qso_contacto(char h[12], uint32_t *hz)
{
    if (state == Q_OFF || state == Q_CQ)
        return 0;
    strcpy(h, his);
    *hz = entry.audio_hz;
    return 1;
}

int ft8_qso_calling(void) { return state == Q_CQ; }

/* the user picked a station that called us (UI) */
void ft8_qso_pick(const char *call)
{
    strncpy(picked, call, sizeof picked - 1);
    picked[sizeof picked - 1] = 0;
    pick_valid = 1;
}

static void anota(void)                          /* and say so on the screen */
{
    const int bien = ft8_log_qso(&entry);
    if (ft8_cfg.log)
        ft8_ui_logged(entry.call, bien);
}

void ft8_qso_status(char *out)
{
    char *p = stpcpy(out, state == Q_OFF && !ft8_cfg.mycall[0] ? T("FALTA TU INDICATIVO", "SET YOUR CALLSIGN") : state == Q_OFF ? ft8_cfg.automatico ? ft8_cfg.auto_max ? T("AUTOMATICO: BUSCANDO", "AUTO: LOOKING FOR A CQ") : T("AUTOMATICO SIN TOPE: BUSCANDO", "AUTO, NO LIMIT: LOOKING") : ft8_cfg.hound ? T("HOUND: TOCA AL DX", "HOUND: TOUCH THE DX") : T("OYENDO", "LISTENING") : state_name[state]);
    if (state == Q_REPORT || state == Q_RR73 || state == Q_CALL || state == Q_RREPORT) {
        *p++ = ' ';
        p = stpcpy(p, his);
    }
    if (state != Q_OFF) {
        const uint32_t hz = (uint32_t)ft8_tx_tone();
        *p++ = ' ';
        if (hz >= 1000u)
            *p++ = (char)('0' + hz / 1000u % 10u);
        for (uint32_t d = 100u; d; d /= 10u)
            *p++ = (char)('0' + hz / d % 10u);
        p = stpcpy(p, "Hz ");
        p = num(p, txcount);
        if (limit()) {
            *p++ = '/';
            p = num(p, limit());
        }
        *p = 0;
    }
}

/* worker start: put our own call into the callsign hash table, so that
 * messages to a non-standard call (sent hashed, e.g. "<JA9TEST> ...") decode
 * with the call instead of "<...>" */
void ft8_qso_init(void)
{
    if (!ft8_cfg.mycall[0])
        return;
    ftx_message_t msg;
    ftx_message_init(&msg);
    char text[40];
    char *p = stpcpy(text, "CQ ");
    p = stpcpy(p, ft8_cfg.mycall);
    if (ft8_cfg.mygrid[0]) {
        *p++ = ' ';
        stpcpy(p, ft8_cfg.mygrid);
    }
    ftx_message_encode(&msg, (ftx_callsign_hash_interface_t *)ft8_hash_if(), text);
}

/* the worker's loop: requests from the UI */
void ft8_qso_poll(void)
{
    if (req_stop) {
        req_stop = 0;
        req_cq = 0;
        ft8_cfg.automatico = 0;                 /* STOP TX, the limit, another mode or band: also the automatic answers */
        ft8_tx_release();                       /* drops the queue; [STOP TX] held queueing until here */
        go(Q_OFF);
        txcount = 0;
        return;
    }
    if (req_cq) {
        req_cq = 0;
        if (!IC_CFG_QSO || !ft8_cfg.mycall[0]) {
            ic_log("ft8.no_callsign");
            return;
        }
        txcount = 0;
        my_parity = cq_parity();
        alone = 0;
        ft8_tx_retune();
        go(Q_CQ);
        send_cq();
    }
    if (req_call) {
        if (!IC_CFG_QSO || !ft8_cfg.mycall[0]) {
            req_call = 0;
            ic_log("ft8.no_callsign");
            return;
        }
        ft8_tx_unqueue();
        strcpy(his, call_req.call);
        fmt_report(his_rpt, call_req.snr);
        memset(&entry, 0, sizeof entry);
        strcpy(entry.call, his);
        strcpy(entry.grid, call_req.grid);
        strcpy(entry.sent, his_rpt);
        ic_clock(&entry.start);
        entry.dial_hz = ic_tx_frequency_hz() ? ic_tx_frequency_hz() : ic_frequency_hz();   /* con SPLIT, donde se emite */
        entry.audio_hz = call_req.hz;
        entry.mode = (uint32_t)ft8_mode();
        my_parity = call_req.parity ^ 1u;
        req_call = 0;
        if (!automatic)
            txcount = 0;
        automatic = 0;
        ft8_tx_retune();
        alone = 1;
        if (call_req.to_us) {                      /* he has called us: straight to the report */
            char r[5] = "R";
            strcpy(r + 1, his_rpt);
            strcpy(entry.rcvd, call_req.rcvd);
#ifdef LQ
            go(Q_REPORT);
            tries = 1;
            send(his, ft8_cfg.mycall, r);
#else
            go(call_req.rcvd[0] ? Q_RREPORT : Q_REPORT);
            tries = 1;
            send(his, ft8_cfg.mycall, call_req.rcvd[0] ? r : his_rpt);
#endif
        } else {
            go(Q_CALL);
            tries = 1;
            llama();
        }
        ic_log("ft8.calling");
        ic_log(his);
    }
}

/* answering a CQ: what did he send us in his slot? */
static void answer_slot(const struct ft8_slot *s)
{
#ifdef LQ
    /* "MYCALL HIS R-NN" is the report and his 73: logged, and "HIS MYCALL 73" goes out, once more if he repeats it (Q_RR73).
     * He may answer two at once: "A R-NN B R-NN HIS" */
    char tk[NTOK][14];
    for (uint32_t i = 0; i < s->n; i++) {
        const int n = split(s->d[i].text, tk);
        const char *r = 0;
        if (n == 3 && !strcmp(tk[0], ft8_cfg.mycall) && !strcmp(tk[1], his))
            r = tk[2];
        else if (n == 5 && !strcmp(tk[4], his))
            r = !strcmp(tk[0], ft8_cfg.mycall) ? tk[1] : !strcmp(tk[2], ft8_cfg.mycall) ? tk[3] : 0;
        if (!r || r[0] != 'R' || !is_report(r + 1))
            continue;
        strcpy(entry.rcvd, r + 1);
        send(his, ft8_cfg.mycall, "73");
        worked();
        ic_log("ft8.qso_logged");
        ic_log(his);
        anota();
        rr73_again = 0;
        go(Q_RR73);
        return;
    }
    if (++tries > (uint32_t)ft8_cfg.retries) {
        ic_log("ft8.qso_gave_up");
        go(Q_OFF);
        return;
    }
    llama();
#else
    char tok[4][14], rcvd[4] = "";
    int got_rpt = -1, got_end = 0, fox = 0;
    for (uint32_t i = 0; i < s->n; i++) {
        char a[12], b[12], z[12], inf[4];
        if (Tr_Zorro(s->d[i].text, a, b, z, inf)) {          /* an expedition: it ends with one and gives another his report */
            if (strcmp(z, his) && !(ft8_cfg.hound && !strcmp(z, "...")))        /* "...": its call is not known, or does not fit */
                continue;
            if (!strcmp(a, ft8_cfg.mycall))
                got_end = fox = 1;
            if (!strcmp(b, ft8_cfg.mycall)) {
                got_rpt = (int)i;
                strcpy(rcvd, inf);
            }
            continue;
        }
        int n = split(s->d[i].text, tok);
        if (n != 3 || strcmp(tok[0], ft8_cfg.mycall) || strcmp(tok[1], his))
            continue;
        if (is_report(tok[2])) {
            got_rpt = (int)i;
            strcpy(rcvd, tok[2]);
        } else if (!strcmp(tok[2], "RR73") || !strcmp(tok[2], "RRR") || !strcmp(tok[2], "73")) {
            got_end = 1;
        }
    }
    if (got_end && state == Q_RREPORT) {
        if (!fox && !ft8_cfg.hound)              /* a Fox does not wait for our 73 */
            send(his, ft8_cfg.mycall, "73");
        worked();
        ic_log("ft8.qso_logged");
        ic_log(his);
        anota();
        go(Q_OFF);
        return;
    }
    if (got_rpt >= 0) {
        strcpy(entry.rcvd, rcvd);
        entry.audio_hz = s->d[got_rpt].hz;
        fmt_report(his_rpt, s->d[got_rpt].snr);   /* his signal now */
        strcpy(entry.sent, his_rpt);
        char r[5] = "R";
        strcpy(r + 1, his_rpt);
        if (state == Q_CALL) {
            go(Q_RREPORT);
            tries = 1;
        } else if (++tries > (uint32_t)ft8_cfg.retries) {
            ic_log("ft8.qso_gave_up");
            go(Q_OFF);
            return;
        }
        if (ft8_cfg.hound)
            ft8_tx_fija((int32_t)entry.audio_hz);            /* the Fox listens for the answer where he gave the report */
        send(his, ft8_cfg.mycall, r);
        return;
    }
    if (ft8_cfg.hound && state == Q_CALL) {                  /* a Fox has a queue: call until the limit of transmissions */
        send(his, ft8_cfg.mycall, ft8_cfg.mygrid);
        return;
    }
    if (++tries > (uint32_t)ft8_cfg.retries) {
        ic_log("ft8.qso_gave_up");
        go(Q_OFF);
        return;
    }
    if (state == Q_CALL) {
        send(his, ft8_cfg.mycall, ft8_cfg.mygrid);
    } else {
        char r[5] = "R";
        strcpy(r + 1, entry.sent);
        if (ft8_cfg.hound && tries == 3u)        /* not heard there twice: 300 Hz away, as WSJT-X does */
            ft8_tx_fija((int32_t)entry.audio_hz + (entry.audio_hz < 600u ? 300 : -300));
        send(his, ft8_cfg.mycall, r);
    }
#endif
}

/* AUTO ANSWER (EA2OY): nothing going on, and the user wants the app to look for contacts. First who calls us, then the CQ of a
 * station not worked on this band and mode: a new country before the others, then the strongest. Who does not answer is left
 * alone for a while. A CQ for somebody (CQ DX, CQ NA...) is not for us to judge: those are left to the user, except the ones
 * that only say what the station is (POTA, SOTA...), or all of them if the user says so (auto_dx). */
#define TRIED 48u
static struct { char call[12]; uint32_t at, fails; } tried[TRIED];
static uint32_t ntried, slots_seen;

static int tried_lately(const char *call)
{
    for (uint32_t i = 0; i < TRIED; i++)
        if (tried[i].call[0] && !strcmp(tried[i].call, call))
            return slots_seen - tried[i].at < 40u || tried[i].fails >= (uint32_t)ft8_cfg.auto_fallos;      /* the second: until the app is closed */
    return 0;
}

#ifdef LQ                                    /* "MYCALL HIS GRID -NN", or without the grid */
#define LLAMADA(n, t) (((n) == 3 || ((n) == 4 && is_grid((t)[2]))) && is_report((t)[(n) - 1]))
#else
#define LLAMADA(n, t) ((n) == 3 && (is_grid((t)[2]) || is_report((t)[2])))
#endif
static void auto_slot(const struct ft8_slot *s)
{
    static const char *const open_cq[] = { "POTA", "SOTA", "WWFF", "IOTA", "TEST", "QRP" };
    char tok[NTOK][14], call[12];
    int best = -1, best_pts = -1000;
    for (uint32_t i = 0; i < s->n; i++) {
        const struct ft8_decode *const d = &s->d[i];
        const int n = split(d->text, tok);
        int pts = d->snr;
        if (!Tr_Emisor(d->text, call) || !strcmp(call, ft8_cfg.mycall))
            continue;
        const int vi = Vi_Mira(call);
        if (vi < 0)
            continue;                            /* the user does not want to see it */
        if (vi)
            pts += 300;
        if (LLAMADA(n, tok) && !strcmp(tok[0], ft8_cfg.mycall)) {
            pts += 1000;
        } else if (!strcmp(tok[0], "CQ") && !is_worked(call) && !tried_lately(call)) {
            if (strcmp(tok[1], call) && !ft8_cfg.auto_dx) {
                uint32_t k = 0;
                while (k < sizeof open_cq / sizeof open_cq[0] && strcmp(tok[1], open_cq[k]))
                    k++;
                if (k == sizeof open_cq / sizeof open_cq[0])
                    continue;
            }
            if (d->ent != 0xFFFFu && ft8_log_paises_ok() && !Tr_PaisVisto(d->ent))
                pts += 200;
        } else {
            continue;
        }
        if (pts > best_pts) {
            best_pts = pts;
            best = (int)i;
        }
    }
    if (best < 0)
        return;
    const struct ft8_decode *const d = &s->d[best];
    const int n = split(d->text, tok);
    const char *const w = tok[n - 1];
    Tr_Emisor(d->text, call);
    uint32_t k = 0;
    while (k < TRIED && strcmp(tried[k].call, call))
        k++;
    if (k == TRIED) {
        k = ntried;
        ntried = (ntried + 1u) % TRIED;
        strcpy(tried[k].call, call);
        tried[k].fails = 0;
    }
    tried[k].at = slots_seen;
    tried[k].fails++;                           /* until it answers and the contact ends: then it is a worked one */
    automatic = 1;
    ft8_qso_call(call, is_grid(w) ? w : n == 4 && is_grid(tok[2]) ? tok[2] : "", s->parity, d->snr, d->hz, strcmp(tok[0], ft8_cfg.mycall) ? 0 : is_report(w) ? w : "");
    ic_log("ft8.auto");
}

/* the worker, after every decoded slot */
void ft8_qso_slot(const struct ft8_slot *s)
{
    uint32_t parity = s->parity;
    if (!IC_CFG_QSO) {
        if (IC_CFG_TX_TEST && parity == 1u)
            ft8_tx_queue("IC705 TX TEST", 0);
        return;
    }
    slots_seen++;
    if (state == Q_OFF && ft8_cfg.automatico && ft8_cfg.mycall[0] && !req_stop && !req_cq && !req_call && !*ft8_tx_text())
        auto_slot(s);
    if (parity == my_parity || state == Q_OFF)  /* our own transmit slot, or idle */
        return;
    if (state == Q_CALL || state == Q_RREPORT) {
        answer_slot(s);
        return;
    }
    char tok[NTOK][14];
    if (state == Q_CQ) {
        int best = -1, best_new = 0, best_snr = -99;
        for (uint32_t i = 0; i < s->n; i++) {
            int n = split(s->d[i].text, tok);
            if (!LLAMADA(n, tok) || strcmp(tok[0], ft8_cfg.mycall) || tok[1][0] == '.')
                continue;
            /* above, '.': "<...>", a call that is not known yet cannot be answered */
            if (pick_valid && !strcmp(tok[1], picked)) {
                best = (int)i;
                break;
            }
            const int vi = Vi_Mira(tok[1]);
            if (vi < 0)
                continue;
            int nw = !is_worked(tok[1]) + 2 * vi;
            if (best < 0 || nw > best_new || (nw == best_new && s->d[i].snr > best_snr)) {
                best = (int)i; best_new = nw; best_snr = s->d[i].snr;
            }
        }
        pick_valid = 0;
        if (best < 0) {
            send_cq();
            return;
        }
        const int n = split(s->d[best].text, tok);
        strncpy(his, tok[1], sizeof his - 1);
        fmt_report(his_rpt, s->d[best].snr);
        memset(&entry, 0, sizeof entry);
        strcpy(entry.call, his);
        if (is_grid(tok[2]))
            strcpy(entry.grid, tok[2]);
        else
            strcpy(entry.rcvd, tok[2]);          /* he answered with a report already */
        if (n == 4)
            strcpy(entry.rcvd, tok[3]);
        strcpy(entry.sent, his_rpt);
        ic_clock(&entry.start);
        entry.dial_hz = ic_tx_frequency_hz() ? ic_tx_frequency_hz() : ic_frequency_hz();   /* con SPLIT, donde se emite */
        entry.audio_hz = s->d[best].hz;
        entry.mode = s->mode;
        go(Q_REPORT);
        tries = 1;
        informe();
        return;
    }
    /* REPORT or RR73: what did he send us? */
    int got_r = 0, heard = 0;
    for (uint32_t i = 0; i < s->n; i++) {
        int n = split(s->d[i].text, tok);
        if (n < 2 || strcmp(tok[0], ft8_cfg.mycall) || strcmp(tok[1], his))
            continue;
        heard = 1;
#ifdef LQ
        if (n == 3 && (state == Q_REPORT ? !strcmp(tok[2], "73") : tok[2][0] == 'R' && is_report(tok[2] + 1)))
            got_r = 1;                           /* REPORT: his 73, the end. RR73: his report again, he has not heard our 73 */
#else
        if (n == 3 && tok[2][0] == 'R' && is_report(tok[2] + 1)) {
            got_r = 1;
            strcpy(entry.rcvd, tok[2] + 1);
        }
#endif
    }
    if (state == Q_REPORT) {
        if (got_r) {
#ifndef LQ
            send(his, ft8_cfg.mycall, "RR73");
#endif
            worked();
            ic_log("ft8.qso_logged");
            ic_log(his);
#ifdef LQ
            const uint32_t solo = alone;         /* nothing more to send to him: the next CQ, or stop */
            go(solo ? Q_OFF : Q_CQ);
            if (!solo)
                send_cq();
            anota();
            return;
#endif
            anota();                 /* after queueing: the card may be slow */
            rr73_again = 0;
            go(Q_RR73);
            return;
        }
        (void)heard;
        if (++tries > (uint32_t)ft8_cfg.retries) {
            ic_log("ft8.qso_gave_up");
            if (alone) {
                go(Q_OFF);
                return;
            }
            go(Q_CQ);
            send_cq();
            return;
        }
        informe();
        return;
    }
    /* Q_RR73 */
    if (got_r && !rr73_again) {
        rr73_again = APP_N[0] == 'F';          /* LQ: as many times as he repeats his report */
        send(his, ft8_cfg.mycall, APP_N[0] == 'F' ? "RR73" : "73");
        return;
    }
    if (alone) {
        go(Q_OFF);
        return;
    }
    go(Q_CQ);
    send_cq();
}
