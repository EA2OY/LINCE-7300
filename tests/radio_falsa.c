/* SPDX-License-Identifier: GPL-3.0-only
 * Una radio falsa para maltratar una app en el PC: toques y teclas al azar, SD que falla, lanzador que se abre,
 * aperturas y cierres, saltos de audio. Comprueba lo que se dibuja, los archivos y la memoria.
 *   radio_falsa SEMILLA VUELTAS [audio.raw s16 12 kHz]     (se compila con -fsanitize=undefined y el main.c de la app) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
void on_audio(const int16_t *x); void on_tick(void); void on_touch(void); void on_flip(const uint32_t *n);
void on_launch(void); void on_stop(void);
#ifdef CON_TECLAS
uint32_t on_key(uint32_t k);
#endif
#ifdef CON_SONIDO
void on_flip(const uint32_t *n) { (void)n; }
#endif
#ifdef SIN_TX
void on_tx(int16_t *s) { (void)s; }
#endif
static uint32_t rotulos; static uint64_t rs; static uint32_t calma = 1; static uint32_t rnd(uint32_t n) { rs = rs * 6364136223846793005ull + 1442695040888963407ull; return (uint32_t)(rs >> 33) % n; }
static void (*fn)(void *); static uint32_t vueltas, n, stopping, launcher, epoch, tdown, tx, ty, grab, sd_mala, abiertos, errores, open_ops, frames, now_ms, sync, lento;
static int16_t *au; static size_t au_n, au_at; static uint16_t fb[480 * 272];
static struct { char name[96]; uint8_t *d; uint32_t len, pos; int used, mode; } f[64]; static int slot[2] = { -1, -1 };
static struct { uint8_t *p; uint32_t n; } al[16]; static uint32_t al_n;
#define MAL(...) do { if (errores++ < 12) { printf("MAL: " __VA_ARGS__); puts(""); } } while (0)
uint32_t ic_thread_start(void (*g)(void *), void *a, uint32_t s) { (void)a; (void)s; fn = g; return 1; }
void *ic_alloc(uint32_t k) { uint8_t *p = malloc(k + 128); memset(p, 0xA5, k + 128); p += 64; memset(p, 0, k); al[al_n].p = p; al[al_n++].n = k; return p; }
void ic_log(const char *s) { (void)s; } void ic_log_u32(const char *s, uint32_t v) { (void)s; (void)v; }
int ic_settings_load(void) { return 0; } int ic_settings_save(void) { return 1; }
int ic_setting_set(const char *k, const char *t) { if (!k || !t || strlen(t) > 31) MAL("ajuste"); return 1; }
#ifndef MODOS
#define MODOS 4
#endif
int32_t ic_setting_int(const char *k) { return !strcmp(k, "center") ? 1500 : !strcmp(k, "mode") ? (int32_t)rnd(MODOS) : 1; }
const char *ic_setting_str(const char *k) { return rnd(3) ? strcmp(k, "mycall") ? "IN91" : "EA2OY" : ""; }
int ic_module_stopping(void) { return (int)stopping; }
int ic_launcher_open(void) { return (int)launcher; } uint32_t ic_launcher_epoch(void) { return epoch; } int ic_ui_mode_list_open(void) { return 0; }
/* transmitir: la memoria de voz y las peticiones, con negativas, PTT del operador y limite de tiempo */
void on_tx(int16_t *s); static int find(const char *p); static uint32_t txs, tx_h = 1, tx_fin, tx_ms, tx_max, tx_ch, tx_n, tx_ok, tx_neg; static int tx_ult = 3; static uint8_t tabla[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
static char vruta[] = "C:\\IC-705\\VoiceTx\\voicetx0.wav"; static uint32_t vlargo(uint32_t c) { vruta[25] = (char)('1' + c); int i = find(vruta); return i < 0 ? 0 : f[i].len; }
int ic_voice_tx_rescan(void) { for (uint32_t c = 0; c < 8; c++) tabla[c] = vlargo(c) < 45; return rnd(4) != 0; } int ic_voice_tx_memory(uint32_t c) { return tabla[c]; } int ic_voice_tx_busy(void) { return txs == 2; }
static uint32_t cw, cw_wpm = 20, cw_trozos, dial = 14100000;
int ic_tx_state(void) { return txs == 2; } uint32_t ic_cw_wpm(void) { return cw_wpm; } int ic_cw_breakin(void) { return 1; } int ic_cw_busy(void) { return cw && txs == 2; } uint32_t ic_cw_pitch_hz(void) { return 600; }
int ic_my_call(char o[9]) { strcpy(o, rnd(2) ? "EA2OY" : ""); return (int)strlen(o); }
int ic_radio_tune(uint32_t hz) { if (hz < 30000 || hz > 74800000) MAL("frecuencia %u", hz); if (txs == 2) return -2; if (!rnd(5)) return -3; dial = hz; return 0; }
int ic_radio_mode(int m, int f2) { if ((m != 0 && m != 1 && m != 3) || f2) MAL("modo %d", m); return txs == 2 ? -2 : 0; }
int ic_tx_request(const struct ic_tx_req *r) { cw = r->kind == IC_TX_CW; if (cw) { const uint32_t k = r->text ? (uint32_t)strlen(r->text) : 0; if (!k || k > IC_TX_TEXT_MAX || !r->max_ms || r->max_ms > IC_TX_CW_MAX_MS) MAL("peticion CW %u", k); if (txs) return IC_TX_E_OTHER; if (!rnd(5)) { tx_neg++; return IC_TX_E_MODE; } txs = 1; tx_max = r->max_ms; tx_fin = 0; tx_ms = now_ms; cw_trozos++; return (int)++tx_h; }
    if (r->kind != IC_TX_VOICE || r->channel > 7 || !r->max_ms || r->max_ms > IC_TX_VOICE_MAX_MS) MAL("peticion %u %u", r->channel, r->max_ms); if (txs) return IC_TX_E_OTHER; if (tabla[r->channel]) { MAL("memoria vacia"); return IC_TX_E_EMPTY; }
    if (!rnd(6)) { tx_neg++; return rnd(2) ? IC_TX_E_INHIBIT : IC_TX_E_OTHER; } if (vlargo(r->channel) < 44u + 16u * (r->max_ms > 3000u ? r->max_ms - 3000u : 0u)) MAL("la memoria es corta: %u para %u ms", vlargo(r->channel), r->max_ms); txs = 1; tx_max = r->max_ms; tx_ch = r->channel; tx_fin = 0; tx_ms = now_ms; tx_n = 0; return (int)++tx_h; }
int ic_tx_state_of(int h) { return (uint32_t)h != tx_h ? 0 : txs ? (int)txs : tx_ult; } void ic_tx_end(int h) { if ((uint32_t)h == tx_h) tx_fin = 1; }
static void emisora(uint32_t ms) { static uint32_t deuda; if (!txs) return; if (txs == 1) { if (tx_fin) { txs = 0; tx_ult = IC_TX_CANCELLED; } else { txs = 2; tx_ms = now_ms; } return; }
    if (cw) { if (tx_fin || now_ms - tx_ms > 8000u + rnd(60000)) { tx_ult = IC_TX_DONE; txs = 0; tx_ok++; } return; }
    for (deuda += ms * 8; deuda >= 6 && txs == 2; deuda -= 6) { int16_t s[6]; on_tx(s); tx_n += 6; for (int i = 0; i < 6; i++) if (s[i] > 17000 || s[i] < -17000) MAL("satura %d", s[i]); }
    if (tx_fin || now_ms - tx_ms > tx_max || !rnd(30000)) { tx_ult = tx_fin || now_ms - tx_ms <= tx_max ? IC_TX_DONE : IC_TX_E_TIMEOUT; if (tx_ult < 0) MAL("se paso del tiempo: %u ms", tx_max); txs = 0; tx_ok++; } }
uint32_t ic_frequency_hz(void) { return dial; } uint32_t ic_tx_frequency_hz(void) { return dial; }
void ic_clock(struct ic_clock *c) { uint32_t s = now_ms / 1000 + 5 * 3600 + 110; c->year = 2026; c->month = 12; c->day = (uint8_t)(24 + s / 86400 % 7); c->hour = (uint8_t)(s / 3600 % 24); c->min = (uint8_t)(s / 60 % 60); c->sec = (uint8_t)(s % 60); }
int ic_touch(uint32_t *x, uint32_t *y) { *x = tx; *y = ty; return (int)tdown; }
void ic_input_grab(int on) { grab = (uint32_t)on; } int ic_input_grabbed(void) { return (int)grab; }
int ic_overlay_open(uint32_t t, uint32_t h) { if (t + h > 272) MAL("capa"); return 1; } void ic_overlay_show(int on) { (void)on; } void ic_overlay_window(uint32_t t, uint32_t h) { if (t + h > 272) MAL("ventana %u %u", t, h); }
void ic_gfx_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t c) { (void)c; if (x > 480 || y > 272 || w > 480 || h > 272 || x + w > 480 || y + h > 272) MAL("relleno %u %u %u %u", x, y, w, h); }
uint32_t ic_gfx_text_width(const char *s, int k) { return (uint32_t)(strlen(s) * 6 * (unsigned)k); }
uint32_t ic_gfx_text(uint32_t x, uint32_t y, const char *s, int k, uint32_t c) { (void)c; if (x + ic_gfx_text_width(s, k) - (uint32_t)k > 480 || y + 7u * (uint32_t)k > 272) MAL("texto fuera: x %u y %u '%s'", x, y, s); for (const char *p = s; *p; p++) if ((uint8_t)*p < 32 || (uint8_t)*p > 126) MAL("caracter %d", *p); return x; }
int ic_gfx_copy(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint8_t *b, int put) { static uint8_t px[272][480]; if (x + w > 480 || y + h > 272) { MAL("copia %u %u %u %u", x, y, w, h); return 0; } for (uint32_t j = 0; j < h; j++) if (put) memcpy(&px[y + j][x], b + j * w, w); else memcpy(b + j * w, &px[y + j][x], w); return 1; }
void ic_gfx_tri(int a, int b, int c, int d, int e, int g, uint32_t h) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)g; (void)h; }
#ifdef CON_SONIDO                                        /* JUEGOS y MORSE: el sonido, el dial y el resto del dibujo */
void on_play(int16_t *s); static uint32_t snd, snd_vox, snd_n, snd_no;
int ic_sound_start(const char *p) { const int i = find(p); if (i < 0) { MAL("suena un archivo que no esta"); return -2; } if (f[i].len != 44 + 4800000u) MAL("WAV de %u bytes", f[i].len); if (snd_vox) { snd_no++; return -4; } if (snd == 1) return -3; if (!rnd(6)) return -5; snd = 1; snd_n++; return 1; }
void ic_sound_stop(void) { snd = 0; } int ic_sound_state(void) { return snd == 1; }
int ic_dial_delta(int w) { (void)w; return rnd(9) ? 0 : (int)rnd(9) - 4; }
static void altavoz(uint32_t ms) { static uint32_t d; if (!rnd(3000 * calma)) snd_vox ^= 1; if (snd_vox || !rnd(4000)) snd = 0; if (snd != 1) return; for (d += ms * 8; d >= 6; d -= 6) { int16_t s[8] = { 1, 1, 1, 1, 1, 1, 77, 77 }; on_play(s); if (s[6] != 77 || s[7] != 77) MAL("escribe de mas"); } }
void ic_gfx_circle(int x, int y, int r, uint32_t c, int l) { (void)c; (void)l; if (r < 0 || x - r < 0 || y - r < 0 || x + r > 480 || y + r > 272) MAL("disco %d %d %d", x, y, r); }
void ic_gfx_line(int a, int b, int c, int d, uint32_t e) { (void)e; if (a < 0 || b < 0 || c < 0 || d < 0 || a > 479 || c > 479 || b > 271 || d > 271) MAL("linea %d %d %d %d", a, b, c, d); }
void ic_gfx_rrect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t c, uint32_t d, uint32_t e) { (void)r; (void)c; (void)d; (void)e; if (x + w > 480 || y + h > 272) MAL("caja %u %u %u %u", x, y, w, h); }
#endif
#ifdef CON_CIV                                           /* PANELES: una radio que contesta bien, mal, tarde o basura */
void on_flip(const uint32_t *n_) { (void)n_; } uint32_t ic_alloc_left(void) { return 1000000; }
static uint32_t civ_n, civ_cambia; extern int32_t P[]; extern volatile uint32_t hoja;
uint32_t ic_gfx_color(uint32_t c) { static uint32_t p[256], u = 3; for (uint32_t i = 3; i < u; i++) if (p[i] == c) return i; if (launcher && rnd(2)) return 0; if (u < 256) { p[u] = c; return u++; } return 3 + rnd(253); }
int ic_meter(struct ic_meter *m) { m->forward = (uint16_t)(txs == 2 ? 100 + rnd(200) : rnd(9)); m->reflected = (uint16_t)rnd(rnd(5) ? 90 : 1024); m->rho = m->forward > 20 ? (uint16_t)rnd(rnd(9) ? 2600 : 4097) : 0xFFFF; m->temp = (uint16_t)(rnd(90000) ? rnd(60) : 200); return rnd(5000) != 0; }
int ic_scope(struct ic_scope *q) { static uint32_t sq; if (!rnd(9)) return 0; if (!rnd(6)) sq++; q->seq = sq; q->low = (int32_t)dial - (int32_t)rnd(600000); q->high = rnd(50) ? q->low + 5000 + (int32_t)rnd(1000000) : q->low - (int32_t)rnd(9); for (int i = 0; i < 475; i++) q->level[i] = (uint8_t)rnd(rnd(99) ? 161 : 256); return 1; }
int ic_civ(const uint8_t *q, uint32_t k, uint8_t *o, uint32_t m) {
    static const uint8_t L[] = { 0x14, 0x15, 0x16, 0x1A, 0x1B, 0x1C, 0x21, 0x27 }; civ_n++;
    if (!k || k > 32) MAL("orden de %u", k);
    if (q[0] == 0x17 || q[0] == 0x18 || q[0] == 0x28 || q[0] == 0x0B || (q[0] == 0x1C && k > 2 && (q[1] != 1 || q[2] > 1)) || (q[0] == 0x1A && k > 4 && q[1] != 3 && q[1] != 4 && q[1] != 5)) MAL("orden prohibida %02x %02x", q[0], q[1]);
    if (q[0] == 0x1A && q[1] == 5 && (q[2] || !q[3] || q[3] > 0x20)) MAL("menu %02x%02x", q[2], q[3]);
    if (q[0] == 5) { uint32_t h = 0; for (int i = 5; i; i--) h = h * 100 + (q[i] >> 4) * 10u + (q[i] & 15u); if (h < 30000 || h > 74800000) MAL("frecuencia %u", h); dial = h; }
    if (q[0] == 0x14 && k == 4 && (q[2] > 2 || (q[2] == 2 && q[3] > 0x55))) MAL("nivel %02x%02x", q[2], q[3]);
    if (!rnd(12)) return IC_CIV_E_BUSY; if (!rnd(25)) return IC_CIV_E_RADIO;
#ifdef CON_ANTENA                                        /* lo que ANTENA pone tiene que poder leerlo: si no, no llega a emitir */
    { static uint8_t v[5][3] = { { 0x01, 0x28 }, { 0, 1, 2 }, { 0 }, { 0 }, { 1 } }; static const uint8_t K[5][3] = { { 0x14, 0x0A, 2 }, { 0x26, 0, 3 }, { 0x0F, 0, 1 }, { 0x21, 2, 1 }, { 0x1C, 1, 1 } };
      for (int i = 0; i < 5; i++) if (q[0] == K[i][0] && (i == 2 || q[1] == K[i][1])) { const uint32_t p = i == 2 ? 1 : 2; if (k > p) { memcpy(v[i], q + p, k - p); civ_cambia++; return 0; } o[0] = q[0]; if (p > 1) o[1] = q[1]; memcpy(o + p, v[i], K[i][2]); return (int)(p + K[i][2]); }
      if (q[0] == 0x1C) { o[0] = 0x1C; o[1] = 0; o[2] = txs == 2; return 3; }
      if (q[0] == 0x15) { o[0] = 0x15; o[1] = q[1]; o[2] = q[1] == 2 && !rnd(20) ? 1 : 0; o[3] = (uint8_t)(rnd(8) << 4 | rnd(10)); return 4; } }
#endif
    uint32_t lee = !memchr(L, q[0], 8) ? k == 1 : q[0] == 0x27 ? k <= 2u + (q[1] >= 0x14 && q[1] != 0x1B && q[1] != 0x1C) : q[0] == 0x1A && (q[1] == 5 || q[1] == 0 || q[1] == 1) ? k <= 4 : k <= 2;
    if (q[0] == 0x25 || q[0] == 0x26) lee = k == 2;
    if (!lee) { civ_cambia++; return 0; } if (!o) return 0;
    const uint32_t r = rnd(9) ? k + 1 + rnd(8) + (q[0] == 0x1A && !q[1] ? 38 : 0) : rnd(60); for (uint32_t i = 0; i < r && i < m; i++) o[i] = i < k ? q[i] : rnd(7) ? (uint8_t)(rnd(10) << 4 | rnd(10)) : (uint8_t)rnd(256);
    return (int)(r < m ? r : m); }
void ic_gfx_rrect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t r, uint32_t c, uint32_t d, uint32_t e) { (void)r; (void)c; (void)d; (void)e; if (x + w > 480 || y + h > 272) MAL("boton %u %u", x, y); }
#endif
int ic_text_pending(void) { return (int)rotulos; }
void ic_ui_button(uint32_t x, uint32_t y, uint32_t w, uint32_t h, int b, int s, const char *a, const char *c) { (void)b; (void)s; if (a) rotulos = 1; if (c && strlen(c) * 11 > w + 8) MAL("valor '%s' en %u", c, w); if (x + w > 480 || y + h > 272) MAL("boton fuera"); if (a && strlen(a) * 11 > w + 8) MAL("rotulo '%s' en %u", a, w); }
static int find(const char *p) { for (int i = 0; i < 64; i++) if (f[i].used && !strcmp(f[i].name, p)) return i; return -1; }
int ic_file_open(const char *p, int w) {
    open_ops++;
    if (sd_mala && rnd(3)) return -1;
    if (strncmp(p, "C:\\IC-705\\", 10) || (strchr(p + 10, '\\') && strncmp(p + 10, "VoiceTx\\voicetx", 15))) { MAL("ruta %s", p); return -5; }
    int s = slot[0] < 0 ? 0 : slot[1] < 0 ? 1 : -1, i = find(p);
    if (s < 0) { MAL("sin hueco de archivo"); return -101; }
    if (w == 1) { if (i >= 0) return -3; for (i = 0; i < 64 && f[i].used; i++) ; if (i == 64) return -9; f[i].used = 1; f[i].len = 0; strcpy(f[i].name, p); f[i].d = malloc(8 << 20); }
    else if (i < 0) return -5;
    f[i].pos = w == 2 ? f[i].len : 0; f[i].mode = w; slot[s] = i; abiertos++; return s + 1; }
int ic_file_write(int h, const void *b, uint32_t k) { int i = slot[h - 1]; if (h < 1 || h > 2 || i < 0) { MAL("escribe en archivo cerrado"); return -1; } if (sd_mala && !rnd(4)) return -1;
    if (f[i].pos + k > (8u << 20)) return -1; memcpy(f[i].d + f[i].pos, b, k); f[i].pos += k; if (f[i].pos > f[i].len) f[i].len = f[i].pos; if (!rnd(20)) lento = 1; return (int)k; }
int ic_file_read(int h, void *b, uint32_t k) { int i = h < 1 || h > 2 ? -1 : slot[h - 1]; if (i < 0) { MAL("lee de archivo cerrado"); return -1; } if (sd_mala && !rnd(4)) return -1; uint32_t q = f[i].len > f[i].pos ? f[i].len - f[i].pos : 0; if (k > q) k = q; if (k > 1 && !rnd(5)) k = 1 + rnd(k); memcpy(b, f[i].d + f[i].pos, k); f[i].pos += k; return (int)k; }
int ic_file_seek(int h, uint32_t o) { f[slot[h - 1]].pos = o; return (int)o; }
int ic_file_close(int h) { if (h < 1 || h > 2 || slot[h - 1] < 0) { MAL("cierra dos veces"); return -1; } slot[h - 1] = -1; abiertos--; return 0; }
int ic_file_delete(const char *p) { int i = find(p); if (sd_mala && !rnd(4)) return -1; if (i < 0) return -5; if (slot[0] == i || slot[1] == i) MAL("borra abierto"); f[i].used = 0; free(f[i].d); return 0; }
static void aire(uint32_t bloques) { int16_t x[36]; while (bloques--) { static uint32_t k; for (int i = 0; i < 36; i++, k++) { int16_t v = au_n ? au[au_at] : 0; if (k % 4 == 3 && au_n) au_at = (au_at + 1) % au_n; x[i] = (int16_t)(v + (int)rnd(65) - 32); } on_audio(x); } }
void ic_sleep_ms(uint32_t ms) {
    if (n++ > vueltas + 9000) { puts("RESULTADO: FAIL, el hilo no termina"); exit(1); }
    if (n >= vueltas) { if (n == vueltas) { on_stop(); stopping = 1; sd_mala = 0; } now_ms += ms; emisora(ms); on_tick(); rotulos = 0; return; }
#ifdef CON_SONIDO
    altavoz(ms);
#endif
#ifdef PRUEBA
    { extern int J_abre(uint32_t, uint32_t); extern uint32_t J_grupo(uint32_t); extern const char *J_nombre(void); static uint32_t g, i, t; static char visto[400]; const char *q = J_nombre();
      if (getenv("JUEGO")) { g = (uint32_t)getenv("JUEGO")[0] - '0'; i = (uint32_t)atoi(getenv("JUEGO") + 1); J_abre(g, i); }
      else if (*q == '-') { if (J_abre(g, i)) { t = 0; if (++i >= J_grupo(g)) { i = 0; g = (g + 1) % 4; } } } else if (++t > 700 && !rnd(3)) t = 0, on_key(IC_KEY_EXIT);
      if (!strstr(visto, q) && strlen(visto) < 380) strcat(strcat(visto, q), " "); if (n + 1 == vueltas) printf("jugados: %s\n", visto); }
#endif
    { static uint32_t resto; resto += ms * 4; aire(resto / 3); resto %= 3; } now_ms += ms; emisora(ms);
    if (lento) { lento = 0; aire(4000); now_ms += 3000; }                       /* tarjeta lenta: se llena el anillo */
    if (!rnd(400 * calma)) sd_mala = !rnd(3);
    if (!rnd(300 * calma)) { launcher ^= 1; epoch++; }
    if (!rnd(900 * calma)) on_launch();
#ifdef CON_JS8
    { extern volatile uint32_t js_on; if (!js_on && !rnd(200)) on_launch(); }      /* si no, se pasa casi todo el rato cerrada */
#endif
    if (!rnd(500 * calma)) fb[480 * (156 + 24 * rnd(5)) + 200] ^= 0xFFFF;
    if (!rnd(700 * calma)) dial = (uint32_t[]){ 14100000, 14995000, 9999000, 3578500, 5001000, 30000, 74800000 }[rnd(7)];
    if (!rnd(12 * calma)) { tdown = 1; tx = rnd(480); ty = rnd(3) ? 246 + rnd(26) : rnd(272); if (grab && rnd(2)) tx = 330 + rnd(150); if (grab && !rnd(3)) ty = 30 + rnd(180); if (!rnd(40)) cw_wpm = rnd(4) ? 6 + rnd(43) : 0; }
    else if (tdown && rnd(3)) tdown = 0; else if (tdown) { tx = (tx + 470 + rnd(21)) % 480; ty = (ty + 262 + rnd(21)) % 272; }
#ifdef GUION
    { static const uint16_t P[][2] = { GUION }; static uint32_t paso; if (vueltas & 1 && stopping == 0) { if (!rnd(14)) { if (tdown) tdown = 0; else { const uint32_t q = rnd(3) ? paso++ % (sizeof P / sizeof *P) : rnd(sizeof P / sizeof *P); tdown = 1; tx = P[q][0]; ty = P[q][1]; } } } }
#endif
    { const uint32_t p = (uint32_t)(uintptr_t)fb; if (!rnd(4)) on_flip(&p); }
    on_touch();
#ifdef CON_TECLAS
#ifdef CON_SONIDO
    { static const uint8_t K[10] = { 5, 6, 7, 0x4A, 0x4B, 0x10, 0x11, 0x42, 8, 0x45 }; const uint32_t q = rnd(20); if (q < 10) on_key(K[q == 7 && rnd(4) ? 2 : q]); }      /* teclas de jugar: ver mods/juegos/src/main.c */
#endif
    on_key(rnd(60 * calma) ? 0 : IC_KEY_EXIT); if (!rnd(800 * calma)) grab = 0;
#endif
    for (uint32_t i = 0; i < 3; i++, frames++) { on_tick(); if (rnd(2)) rotulos = 0; }
}
int main(int c, char **a) {
    rs = (uint64_t)atoi(a[1]) * 7919 + 1; vueltas = (uint32_t)atoi(a[2]); calma = atoi(a[1]) % 2 ? 1 : atoi(a[1]) % 4 ? 25 : 600;   /* pares: tranquilas; multiplos de 4: casi sin tocar */
#ifdef GUION
    if (vueltas & 1) calma = atoi(a[1]) % 2 ? 8 : 60;
#endif
    if (c > 3) { FILE *g = fopen(a[3], "rb"); fseek(g, 0, SEEK_END); au_n = (size_t)ftell(g) / 2; rewind(g); au = malloc(au_n * 2 + 2); if (fread(au, 2, au_n, g) != au_n) return 2; au_at = au_n == 1440000 ? 110u * 12000u : rnd((uint32_t)au_n);
#ifdef CON_JS8
        au_at = 5u * 12000u;                                                    /* el reloj empieza en el segundo 50: en hora con los turnos de 15 s */
#endif
    }
#ifdef CON_JS8
    { FILE *g = fopen("mods/js8/JS8.BIN", "rb"); if (g && rnd(4)) { const int i = 45; strcpy(f[i].name, "C:\\IC-705\\JS8.BIN"); f[i].used = 1; f[i].d = malloc(8 << 20); f[i].len = (uint32_t)fread(f[i].d, 1, 8 << 20, g); } if (g) fclose(g); }
#endif
    static uint8_t mia[60]; memset(mia, 7, 60); memset(mia + 40, 0, 4); mia[40] = 16;                              /* una grabacion del usuario en cada memoria, o en ninguna */
    if (rnd(2)) for (int c2 = 0; c2 < 8; c2++) { vruta[25] = (char)('1' + c2); strcpy(f[c2].name, vruta); f[c2].used = 1; f[c2].d = malloc(8 << 20); f[c2].len = 60; memcpy(f[c2].d, mia, 60); tabla[c2] = 0; }
    const uint32_t habia = !tabla[0];
    if (atoi(a[1]) % 3) { static const char D[] = "relleno=1\r\nmycall=EA2OY\r\nmygrid=IN91\r\nlang=en\r\n"; const int i = 40; strcpy(f[i].name, atoi(a[1]) % 3 == 1 ? "C:\\IC-705\\LINCE.SET" : "C:\\IC-705\\FT8.SET"); f[i].used = 1; f[i].d = malloc(8 << 20); f[i].len = sizeof D - 1; memcpy(f[i].d, D, sizeof D); }
#ifdef CON_CIV
    { const int i = 41; strcpy(f[i].name, "C:\\IC-705\\PANELES.SET"); f[i].used = 1; f[i].d = malloc(8 << 20); f[i].len = atoi(a[1]) % 5 ? 6 : 5; const uint8_t v[6] = { 'P', 'N', '1', (uint8_t)('0' + atoi(a[1]) % 3), (uint8_t)(128 | atoi(a[1]) * 37 % 128), (uint8_t)(128 | atoi(a[1]) * 29 % 64) }; memcpy(f[i].d, v, 6); }      /* los tres estilos, y sus vistas */
#endif
#ifdef CON_FOTOS
    for (int k = 0; k < 4; k++) { static const int W[4] = { 640, 100, 1000, 33 }, H[4] = { 480, -300, 90, 47 }; const int i = 20 + k, by = k == 1 ? 4 : 3; const uint32_t st = (uint32_t)(W[k] * by + 3) & ~3u, al2 = (uint32_t)abs(H[k]); sprintf(f[i].name, "C:\\IC-705\\SSTVTX%d.BMP", 2 * k + 1); f[i].used = 1; f[i].d = malloc(8 << 20); f[i].len = 54 + st * al2 - (k == 3 ? 40 : 0);
        for (uint32_t q = 0; q < f[i].len; q++) f[i].d[q] = (uint8_t)rnd(256); uint8_t *h = f[i].d; memset(h, 0, 54); h[0] = 'B'; h[1] = 'M'; h[10] = 54; h[14] = 40; memcpy(h + 2, &f[i].len, 4); memcpy(h + 18, &W[k], 4); memcpy(h + 22, &H[k], 4); h[26] = 1; h[28] = (uint8_t)(by * 8); }
#endif
    on_launch(); on_tick(); if (fn) fn(0);
    for (uint32_t c2 = 0; c2 < 8; c2++) if (vlargo(c2) != (habia ? 60u : 0u) || (habia && memcmp(f[find(vruta)].d, mia, 60))) MAL("la memoria de voz T%u no queda como estaba: %u bytes", c2 + 1, vlargo(c2));
    if (find("C:\\IC-705\\FT8VTX.INF") >= 0) MAL("queda la marca");      /* una copia sin marca, si la SD fallo al borrarla, no estorba */
    if (txs) MAL("se queda transmitiendo");
    for (uint32_t i = 0; i < al_n; i++) for (int k = 0; k < 64; k++) if (al[i].p[al[i].n + (uint32_t)k] != 0xA5 || al[i].p[-1 - k] != 0xA5) { MAL("se sale de su memoria: bloque %u", i); break; }
    if (abiertos) MAL("%u archivos sin cerrar", abiertos);
    uint32_t bmp = 0, rotos = 0, bytes = 0;
    for (int i = 0; i < 64; i++) if (f[i].used) { bytes += f[i].len; if (strstr(f[i].name, ".BMP")) { uint32_t s; memcpy(&s, f[i].d + 2, 4); bmp++; if (f[i].len < 54 || s != f[i].len) rotos++; } }
#ifdef CON_JS8
    { extern volatile uint32_t js_tramas, js_lost, js_on, js_modo, js_hidden, js_decode_ms, men_pag; const int i = find("C:\\IC-705\\JS8.TXT"); printf("on %u modo %u oculta %u menu %u ultimo %u; tramas %u, turnos perdidos %u; JS8.TXT, el final: %.400s\n", js_on, js_modo, js_hidden, men_pag, js_decode_ms, js_tramas, js_lost, i < 0 ? "no hay" : (char *)f[i].d + (f[i].len > 400 ? f[i].len - 400 : 0)); }
#endif
#ifdef CON_CIV
    printf("%u preguntas, %u cambios; ", civ_n, civ_cambia);
#endif
#ifdef CON_SONIDO
    if (snd) MAL("se queda sonando"); printf("sonido: %u veces, %u negadas por el VOX; ", snd_n, snd_no);
#endif
    printf("%s semilla %s: %u vueltas, %u aperturas de archivo, %u bytes, %u BMP (%u con cabecera sin cuadrar), %u emisiones, %u negadas, %u trozos de CW\n", errores ? "FAIL" : "PASS", a[1], n, open_ops, bytes, bmp, rotos, tx_ok, tx_neg, cw_trozos);
    return errores != 0; }
