/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - los contactos de FT8 (qso.c) sin radio: que se contesta a lo que se oye. Incluye qso.c entero.
 *   zig cc -DIC_CFG_QSO=1 -DIC_CFG_TX_TEST=0 -I base/ic_cfw_apps/sdk/include -I base/ic_cfw_apps/third_party/ft8_lib -I mods/ft8/src tests/test_qso.c */
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
static char *stpcpy(char *d, const char *s) { while ((*d = *s)) d++, s++; return d; }
#endif
#include <stdint.h>
volatile uint32_t idioma;            /* de comun/datos.inc */
#include "../mods/ft8/src/qso.c"
struct ft8_cfg ft8_cfg; static char cola[40]; static int logs, mal;
void ic_log(const char *s) { (void)s; } uint32_t ic_frequency_hz(void) { return 14074000; } void ic_clock(struct ic_clock *c) { memset(c, 0, sizeof *c); }
int ft8_tx_queue(const char *t, uint32_t p) { (void)p; strcpy(cola, t); return 1; } void ft8_tx_unqueue(void) { cola[0] = 0; } void ft8_tx_release(void) { cola[0] = 0; }
int ft8_mode(void) { return 0; } void ft8_ui_dirty(void) { } void *ft8_hash_if(void) { return 0; } int ft8_log_qso(const struct ft8_log_entry *e) { (void)e; return ++logs; }
void ftx_message_init(ftx_message_t *m) { (void)m; } ftx_message_rc_t ftx_message_encode(ftx_message_t *m, ftx_callsign_hash_interface_t *h, const char *t) { (void)m; (void)h; (void)t; return 0; }
static void oye(const char *a, const char *b)
{
    static struct ft8_slot s; memset(&s, 0, sizeof s); s.parity = 1; s.valid = 1;
    if (a) { strcpy(s.d[s.n].text, a); s.d[s.n].snr = -5; s.d[s.n++].hz = 1000; }
    if (b) { strcpy(s.d[s.n].text, b); s.d[s.n].snr = -9; s.d[s.n++].hz = 1500; }
    cola[0] = 0; ft8_qso_slot(&s);
}
static void debe(const char *q, const char *t) { if (strcmp(cola, q)) { mal++; printf("MAL %s: '%s', tenia que ser '%s'\n", t, cola, q); } }
static void cq(void) { ft8_qso_stop(); ft8_qso_poll(); ft8_qso_cq(1); ft8_qso_poll(); }
int main(void)
{
    ft8_cfg.retries = 3; ft8_cfg.max_tx = 20;
    cq(); debe("", "sin indicativo no se llama");
    ft8_qso_call("EA1ABC", "IN73", 1, -5, 1000); ft8_qso_poll(); debe("", "sin indicativo no se contesta");
    strcpy(ft8_cfg.mycall, "EA2OY"); strcpy(ft8_cfg.mygrid, "IN91");
    cq(); debe("CQ EA2OY IN91", "llama");
    oye("EA2OY EA1ABC RR73", 0); debe("CQ EA2OY IN91", "RR73 atrasado no abre un contacto");
    oye("EA2OY <...> IN73", 0); debe("CQ EA2OY IN91", "indicativo desconocido");
    oye("EA2OY <...> IN73", "EA2OY EA3XYZ JN11"); debe("EA3XYZ EA2OY -09", "contesta a la que se conoce");
    oye("EA2OY EA3XYZ R-07", 0); debe("EA3XYZ EA2OY RR73", "cierra"); if (logs != 1) { mal++; puts("MAL: no lo apunta"); }
    oye("EA2OY EA3XYZ 73", 0); debe("CQ EA2OY IN91", "vuelve a llamar");
    ft8_qso_stop(); ft8_qso_poll(); ft8_qso_call("EA1ABC", "IN73", 1, -5, 1000); ft8_qso_poll(); debe("EA1ABC EA2OY IN91", "contesta un CQ");
    oye("EA2OY EA1ABC -12", 0); debe("EA1ABC EA2OY R-05", "informe");
    oye("EA2OY EA1ABC RR73", 0); debe("EA1ABC EA2OY 73", "RR73 si cierra al contestar"); if (logs != 2) { mal++; puts("MAL: no lo apunta"); }
    cq(); for (int i = 0; i < 3; i++) oye(i ? 0 : "EA2OY EA5AAA IM98", 0);
    debe("EA5AAA EA2OY -05", "repite"); oye(0, 0); debe("CQ EA2OY IN91", "se rinde y sigue llamando");
    for (int i = 0; i < 21; i++) ft8_qso_sent();
    ft8_qso_poll(); oye(0, 0); debe("", "tope de emisiones seguidas");
    printf("RESULTADO: contactos %s\n", mal ? "FAIL" : "PASS"); return mal != 0;
}
