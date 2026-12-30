/* Comun a los archivos de la app FT8 / FT4 / FT2. Base: mods/ft8 de JJ1BBY/ic_cfw_apps (MIT); cambios de EA2OY
 * (GPLv3): modo 0 FT8, 1 FT4, 2 FT2 donde antes habia un si/no de FT4 (ver README de la app). */
#ifndef FT8_SHARED_H
#define FT8_SHARED_H
#include <stdint.h>
#include "ic705.h"
#include "rx.h"
#include "trabajados.h"
#include "hueco.h"
#include "vigila.h"
/* EA2OY: mods/lq compila estos mismos archivos con LQ definido: LQ8 / LQ4 / LQ2, misma senal con otros grupos de Costas y otros mensajes */
#ifdef LQ
#define APP_N "LQ"
#define INF_MIN (-26)                    /* informes que admite el modo */
#define INF_MAX 5
#else
#define APP_N "FT8"
#define INF_MIN (-30)
#define INF_MAX 49
#endif

/* country: of the station that sends, from CTY.BIN (ctyfile.c); "" = none. flag: its flag's number + 1
 * (ft8_flag_pixels), 0 = none */
struct ft8_decode { uint16_t hz; int16_t snr; char text[36]; char country[23]; uint8_t flag; uint16_t ent; int32_t km; };   /* ent: 0xFFFF = no se sabe; km: -1 */
#define FT8_MAX_DECODES 24
/* dt_ms: retraso mediano de las senales del turno (0 = en hora).
 * parity: 0 = the slots at second 0/30 (FT8) or 0/15/30/45 (FT4), 1 = the others */
struct ft8_slot { uint32_t valid, n; struct ic_clock start; uint32_t parity, mode; int32_t dt_ms; struct ft8_decode d[FT8_MAX_DECODES]; };

/* ft8.c */
uint32_t ft8_rx_samples(void);           /* 8 kHz receive samples so far (clock) */
const struct ft8_slot *ft8_last_slot(void);      /* the worker (it writes the slot and draws it) */
/* the other tasks (touch, keys): line i of the slot shown and the slot's parity; 0 = no such line, or
 * the worker is just replacing the slot (nothing is done with the tap then) */
int ft8_slot_line(uint32_t i, struct ft8_decode *out, uint32_t *parity);
void *ft8_hash_if(void);                 /* ftx_callsign_hash_interface_t * */
int ft8_mode(void);                      /* M_FT8, M_FT4, M_FT2 */
void ft8_request_mode(int mode);
const char *ft8_mode_name(int mode);
int ft8_time_far(void);                  /* el reloj va mas de 3 s mal: hay que ponerlo a mano */
int32_t ft8_time_adj_ms(void);           /* correccion del reloj de los turnos */

/* ctyfile.c */
/* worker: the countries of the slot's CQ lines. card 0: from the callsigns remembered only (no file
 * call); returns the number of CQ lines that need the card. card 1: one of those from the card (and
 * the lines it answers); returns bit 0: a country was added, bit 1: more callsigns are left. */
uint32_t ft8_cty_fill(struct ft8_slot *s, int card);
const uint8_t *ft8_flag_pixels(uint32_t n);      /* 16 x 11, ic_gfx_image4's form; 0 = not kept */
const uint32_t *ft8_flag_palette(void);
int ft8_cty_ent(const char *call, uint32_t *ent);  /* hilo: 0 = no hay tabla de paises */

/* freq.c: the list of FT8 / FT4 frequencies, C:\IC-705\FT8FREQ.TXT */
struct ft8_freq { uint32_t hz; uint8_t mode; char name[11]; };
#define FT8_FREQ_MAX 48
#define FT8_FREQ_NEAR 500u                 /* Hz: the dial counts as on an entry this close to it */
#define FT8_FREQ_LINE_MAX 128u             /* bytes: a longer line of the file is left out */
uint32_t ft8_freq_parse(const char *text, uint32_t len, struct ft8_freq *out, uint32_t max);
int ft8_freq_find(const struct ft8_freq *t, uint32_t n, uint32_t hz);
uint32_t ft8_freq_load(void);            /* worker start */
int ft8_freq_at(uint32_t hz, const struct ft8_freq **e);    /* index or -1; any task */
int ft8_freq_auto_mode(void);
int ft8_freq_tiene(int mode);                /* la lista trae alguna de ese modo */
const struct ft8_freq *ft8_freq_of(int mode, uint32_t k);     /* the k-th entry of that mode, or 0; any task */

/* glue.c */
void ft8_alloc_record(int on);
void ft8_alloc_reuse(void);
void ft8_alloc_done(void);

/* tx.c */
void ft8_tx_prepare(void);
void ft8_tx_launch(int on);              /* FT8 started / stopped: the voice memory */
int ft8_slot_done(void);                 /* the slot before the present one is decoded and answered (or was not received) */
int ft8_tx_queue(const char *text, uint32_t parity);
void ft8_tx_unqueue(void);
void ft8_tx_slot(uint32_t parity, uint32_t mark);
void ft8_tx_retune(void);                /* a new exchange begins: look for a free place */
void ft8_tx_fija(int32_t hz);            /* on this very tone (Hound: the Fox's), until the next retune */
int32_t ft8_tx_tone(void);
void ft8_tx_heard(const struct ft8_slot *s);   /* worker: each decoded slot */
void ft8_tx_set_mode(int mode);
void ft8_tx_tick(void);
int ft8_tx_active(void);
int ft8_tx_enabled(void);
const char *ft8_tx_text(void);
void ft8_tx_cancel(void);
void ft8_tx_release(void);
void ft8_evlog_start(void);                /* evlog.c: FT8EVT.TXT on the SD card */
void ft8_evlog_poll(int now);

/* qso.c */
void ft8_qso_sent(void);
void ft8_qso_stop(void);
void ft8_qso_cq(int on);
int ft8_qso_running(void);
int ft8_qso_contacto(char his[12], uint32_t *hz);      /* 1: in a contact: with whom, and on what audio frequency he was heard */
void ft8_qso_pick(const char *call);
/* rcvd: 0 = he has not called us; "" = he called us with his grid; "-07" = with a report */
void ft8_qso_call(const char *call, const char *grid, uint32_t parity, int snr, uint32_t hz, const char *rcvd);
void ft8_qso_touched(void);              /* somebody is in front of the radio: the count of automatic transmissions starts again */
int ft8_qso_calling(void);               /* 1: calling CQ, waiting for an answer */
void ft8_qso_status(char *out);
void ft8_ui_logged(const char *call, int bien);  /* ui.c: any thread */
void ft8_qso_poll(void);
void ft8_qso_init(void);
void ft8_qso_slot(const struct ft8_slot *s);

/* log.c */
struct ft8_log_entry {
    char call[12], grid[5], sent[4], rcvd[4];
    struct ic_clock start;               /* the radio's clock (local) at the first report */
    uint32_t dial_hz, audio_hz, mode;
};
int ft8_log_qso(const struct ft8_log_entry *e);
void ft8_log_load(void);
void ft8_log_paises(void);               /* hilo, cuando no hay prisa: los paises del log, un indicativo cada vez */
int ft8_log_paises_ok(void);             /* 1: ya se sabe que paises estan trabajados */
void ft8_log_utc(const struct ic_clock *local, struct ic_clock *utc);

/* cfg.c: the settings that can be changed on the radio;
 * the build's values until the worker has read C:\IC-705\FT8.SET */
struct ft8_cfg {
    char mycall[12], mygrid[5];
    int32_t utc_offset, tx_hz, retries, max_tx, log, preset, mode, sync, tx_auto, cq_a, cq_turno, automatico, auto_dx, auto_max, auto_fallos, hound, ap;
};
extern struct ft8_cfg ft8_cfg;
#ifdef LQ
#define FT8_CFG_ITEMS 17                 /* sin HOUND ni ayuda (AP) */
#else
#define FT8_CFG_ITEMS 19
#endif
extern const char *const ft8_cq_a[];      /* "", "DX", "EU"... */
void ft8_cfg_load(void);                 /* worker start */
void ft8_cfg_poll(void);                 /* worker loop: save / default */
void ft8_cfg_edit(void);                 /* the settings page opens: a draft */
void ft8_cfg_save(void);
void ft8_cfg_default(void);
int ft8_cfg_busy(void);
const char *ft8_cfg_label(int i);
int ft8_cfg_is_text(int i);
int ft8_cfg_text_max(int i);
const char *ft8_cfg_text(int i);
int ft8_cfg_set_text(int i, const char *s);
void ft8_cfg_value(int i, char *out);
void ft8_cfg_step(int i, int dir);
void ft8_cfg_lang(uint32_t english);     /* any task: the language, saved by the worker */
extern volatile uint32_t ft8_lang_ask;

/* ui.c */
int ft8_ui_open(void);
int ft8_ui_launched(void);              /* started from the mode list */
void ft8_ui_dirty(void);
int ft8_ui_hold(uint32_t now);           /* worker: 1 = a line has just been selected, the list must stay for the second tap; now: samples at 8 kHz */
void ft8_ui_new_slot(void);             /* worker: another slot is shown from now on */
void ft8_ui_countries(void);            /* worker: countries were added to the slot shown */
int ft8_ui_idle(void);                  /* worker: nothing is waiting to be drawn */
void ft8_ui_preset_marker(int on);      /* worker: FT8PRE.INF written / removed */
void ft8_ui_preset_boot(void);          /* worker start: a marker left by a power cut */
void ft8_ui_tick(void);                 /* ui.tick: preset work asked for by the worker */
void ft8_ui_draw(void);
#endif
