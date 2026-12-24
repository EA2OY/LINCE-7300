/* SPDX-License-Identifier: GPL-3.0-only
 * Prueba en PC de la app NAVTEX completa (main.c) con un SDK simulado: audio de 48 kHz en bloques
 * de 36 muestras, hilo, pantalla, tactil y tarjeta SD. No sustituye al emulador ni a la radio. */
#define main navtex_unit_main
#include "test_navtex.c"
#undef main
#include "ic705.h"
#include "ic705_ui.h"

void on_audio(const int16_t *x); void on_tick(void); void on_touch(void);
void on_launch(void); void on_stop(void);
extern volatile uint32_t nv_msgs, nv_errs, nv_saved, nv_lost, nv_mem_ok;

static int16_t *pcm; static size_t pcm_n, pcm_at;
static void (*thread_fn)(void *);
static char card_buf[16384], screen_buf[65536], logs[4096]; static size_t card_len, screen_len;
static int file_made, stopping, card_missing, touch_on, stall_at; static uint32_t tx, ty; static unsigned sleeps, shows;

uint32_t ic_thread_start(void (*fn)(void *), void *a, uint32_t s) { (void)a; (void)s; thread_fn = fn; return 1; }
void *ic_alloc(uint32_t n) { return calloc(1, n); }
void ic_log(const char *s) { strncat(logs, s, sizeof logs - strlen(logs) - 2); strcat(logs, "\n"); }
void ic_log_u32(const char *s, uint32_t v) { (void)v; ic_log(s); }
int ic_settings_load(void) { return 0; }
int32_t ic_setting_int(const char *k) { return !strcmp(k, "center") ? 1700 : 1; }
int ic_module_stopping(void) { return stopping; }
int ic_launcher_open(void) { return 0; }
uint32_t ic_launcher_epoch(void) { return 0; }
int ic_ui_mode_list_open(void) { return 0; }
uint32_t ic_frequency_hz(void) { return 516300; }
void ic_clock(struct ic_clock *c) { memset(c, 0, sizeof *c); c->year = 2026; c->month = 12; c->day = 23; c->hour = 22; c->min = 5; }
int ic_file_open(const char *p, int w) {
    const char raiz[] = "C:\\IC-705\\";
    if (card_missing || strncmp(p, raiz, sizeof raiz - 1)) return -1;
    if (strchr(p + sizeof raiz - 1, '\\')) return -5;      /* como la radio: la subcarpeta no existe */
    if (strcmp(p + sizeof raiz - 1, "NAVTEX.TXT")) return -1;
    if (w == 2 && !file_made) return -2;
    if (w == 1) { if (file_made) return -3; file_made = 1; }
    return 1;
}
int ic_file_write(int h, const void *b, uint32_t n) { (void)h; memcpy(card_buf + card_len, b, n); card_len += n; return (int)n; }
int ic_file_close(int h) { (void)h; return 0; }
int ic_overlay_open(uint32_t t, uint32_t h) { (void)t; (void)h; return 1; }
void ic_overlay_show(int on) { shows += on != 0; }
void ic_overlay_window(uint32_t t, uint32_t h) { (void)t; (void)h; }
void ic_gfx_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c) { (void)c; if (x + w > 480 || y + h > 272) { printf("FAIL: dibujo fuera\n"); exit(1); } }
void ic_gfx_tri(int a, int b, int c, int d, int e, int f, uint32_t g) { (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g; }
uint32_t ic_gfx_text(uint32_t x, uint32_t y, const char *s, int k, uint32_t c) {
    (void)y; (void)c;
    if (x + strlen(s) * 6 * (unsigned)k > 480) { printf("FAIL: texto fuera: %s\n", s); exit(1); }
    size_t n = strlen(s);
    if (screen_len + n + 2 > sizeof screen_buf) { memmove(screen_buf, screen_buf + 32768, screen_len - 32768); screen_len -= 32768; }
    memcpy(screen_buf + screen_len, s, n); screen_len += n; screen_buf[screen_len++] = '\n'; screen_buf[screen_len] = 0;
    return x;
}
void ic_ui_button(uint32_t x, uint32_t y, uint32_t w, uint32_t h, int s, int st, const char *a, const char *b) { (void)s;(void)st;(void)a;(void)b; if (x + w > 480 || y + h > 272) { printf("FAIL: boton fuera\n"); exit(1); } }
int ic_touch(uint32_t *x, uint32_t *y) { *x = tx; *y = ty; return touch_on; }
uint16_t ic_test_unused;

static void feed(unsigned blocks) {
    int16_t b[36];
    while (blocks--) {
        for (int i = 0; i < 36; i++) b[i] = pcm_at < pcm_n ? pcm[pcm_at++] : 0;
        on_audio(b);
    }
}
/* El "hilo" cede aqui: pasan 20 ms (27 bloques de 0,75 ms) y la pantalla da una vuelta. */
void ic_sleep_ms(uint32_t ms) {
    (void)ms;
    feed(++sleeps == (unsigned)stall_at ? 2700 : 27);
    for (int i = 0; i < 4; i++) on_tick();
    if (sleeps % 50 == 0) { touch_on = 1; tx = 430; ty = 255; on_touch(); touch_on = 0; on_touch(); }
    if (sleeps % 50 == 25) { touch_on = 1; tx = 460; on_touch(); touch_on = 0; on_touch(); }
    if (pcm_at >= pcm_n) stopping = 1;
}

int main(int argc, char **argv) {
    const char *msg = "ZCZC EA47\n231200 UTC DEC\nAVISO DE TEMPORAL EN CANTABRICO. VIENTO NW 35 KT, MAR GRUESA.\nPRECAUCION\nNNNN\n";
    const char *mode = argc > 1 ? argv[1] : "normal";
    uint8_t slots[2048]; int ns = build_sitor_slots(slots, 2048, msg, 18);
    size_t cap = (size_t)ns * 7 * SPB + 4096; float *f = malloc(cap * sizeof *f);
    tu_seed(7); size_t n = synth_fsk(f, cap, slots, ns, 1720.0, 170.0, 0, 12.0, -1, -1);
    pcm_n = (n + 12000) * 4; pcm = calloc(pcm_n, 2);
    for (size_t i = 0; i < (n - 1) * 4; i++) { double a = (i % 4) / 4.0; double v = f[i / 4] * (1 - a) + f[i / 4 + 1] * a; v *= 12000; pcm[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
    if (!strcmp(mode, "sin-sd")) card_missing = 1;
    if (!strcmp(mode, "atasco")) stall_at = 400;
    on_tick(); on_launch(); thread_fn(0); on_stop();
    card_buf[card_len] = 0;
    int bad = !nv_mem_ok || !shows || !strstr(logs, "navtex.worker_done");
    if (!strcmp(mode, "normal")) {
        const char *want = "\r\n=== 2026-12-23 22:05  dial 516.3 kHz ===\r\nZCZC EA47\r\n231200 UTC DEC\r\nAVISO DE TEMPORAL EN CANTABRICO. VIENTO NW 35 KT, MAR GRUESA.\r\nPRECAUCION\r\nNNNN\r\n";
        bad |= strcmp(card_buf, want) != 0 || nv_msgs != 1 || nv_errs || nv_saved != 1 || nv_lost;
        bad |= !strstr(screen_buf, "PRECAUCION") || !strstr(screen_buf, "VIENTO NW") || !strstr(screen_buf, "SYNC ");
    } else if (card_missing) bad |= card_len != 0 || !strstr(logs, "navtex.file_err") || nv_msgs != 1;
    else bad |= nv_lost != 1;
    printf("APP %-7s msg=%u err=%u sd=%u perdidas=%u: %s\n", mode, nv_msgs, nv_errs, nv_saved, nv_lost, bad ? "FAIL" : "PASS");
    if (bad) printf("--- SD\n%s\n--- log\n%s\n--- pantalla\n%.1500s\n", card_buf, logs, screen_buf);
    return bad;
}
