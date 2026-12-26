/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - los contactos de FT8 (qso.c) sin radio: que se contesta a lo que se oye. Incluye qso.c entero.
 *   zig cc -DIC_CFG_QSO=1 -DIC_CFG_TX_TEST=0 -I base/ic_cfw_apps/sdk/include -I base/ic_cfw_apps/third_party/ft8_lib -I mods/ft8/src tests/test_qso.c mods/ft8/src/trabajados.c mods/ft8/src/hueco.c */
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
static char *stpcpy(char *d, const char *s) { while ((*d = *s)) d++, s++; return d; }
#endif
#include <stdint.h>
volatile uint32_t idioma;            /* de comun/datos.inc */
#include "../mods/ft8/src/qso.c"
#define VI_PC
#include "../mods/ft8/src/vigila.c"
static int32_t fijo; void ft8_tx_fija(int32_t hz) { fijo = hz; }
const char *ft8_tx_text(void); int ft8_log_paises_ok(void) { return 1; }
const char *const ft8_cq_a[] = { "", "DX" }; void ft8_tx_retune(void) { } int32_t ft8_tx_tone(void) { return 1500; }
struct ft8_cfg ft8_cfg; static char cola[40]; static int logs, mal;
void ic_log(const char *s) { (void)s; } uint32_t ic_frequency_hz(void) { return 14074000; } uint32_t ic_tx_frequency_hz(void) { return 14074000; } void ic_clock(struct ic_clock *c) { memset(c, 0, sizeof *c); }
const char *ft8_tx_text(void) { return cola; }
int ft8_tx_queue(const char *t, uint32_t p) { (void)p; strcpy(cola, t); return 1; } void ft8_tx_unqueue(void) { cola[0] = 0; } void ft8_tx_release(void) { cola[0] = 0; }
int ft8_mode(void) { return 0; } void ft8_ui_dirty(void) { } void *ft8_hash_if(void) { return 0; } int ft8_log_qso(const struct ft8_log_entry *e) { (void)e; return ++logs; }
void ftx_message_init(ftx_message_t *m) { (void)m; } ftx_message_rc_t ftx_message_encode(ftx_message_t *m, ftx_callsign_hash_interface_t *h, const char *t) { (void)m; (void)h; (void)t; return 0; }
static uint16_t ent2 = 0xFFFF;
static void oye(const char *a, const char *b)
{
    static struct ft8_slot s; memset(&s, 0, sizeof s); s.parity = my_parity ^ 1u; s.valid = 1;
    if (a) { strcpy(s.d[s.n].text, a); s.d[s.n].ent = 0xFFFF; s.d[s.n].snr = -5; s.d[s.n++].hz = 1000; }
    if (b) { strcpy(s.d[s.n].text, b); s.d[s.n].ent = ent2; s.d[s.n].snr = -9; s.d[s.n++].hz = 1500; }
    cola[0] = 0; ft8_qso_slot(&s);
}
static void debe(const char *q, const char *t) { if (strcmp(cola, q)) { mal++; printf("MAL %s: '%s', tenia que ser '%s'\n", t, cola, q); } }
static void cq(void) { ft8_qso_stop(); ft8_qso_poll(); ft8_qso_cq(1); ft8_qso_poll(); }
int main(void)
{
    static char mem[TR_BYTES]; Tr_Memoria(mem);
    ft8_cfg.retries = 3; ft8_cfg.max_tx = 20; ft8_cfg.auto_max = 20; ft8_cfg.auto_fallos = 2;
    cq(); debe("", "sin indicativo no se llama");
    ft8_qso_call("EA1ABC", "IN73", 1, -5, 1000, 0); ft8_qso_poll(); debe("", "sin indicativo no se contesta");
    strcpy(ft8_cfg.mycall, "EA2OY"); strcpy(ft8_cfg.mygrid, "IN91");
    cq(); debe("CQ EA2OY IN91", "llama");
    oye("EA2OY EA1ABC RR73", 0); debe("CQ EA2OY IN91", "RR73 atrasado no abre un contacto");
    oye("EA2OY <...> IN73", 0); debe("CQ EA2OY IN91", "indicativo desconocido");
    oye("EA2OY <...> IN73", "EA2OY EA3XYZ JN11"); debe("EA3XYZ EA2OY -09", "contesta a la que se conoce");
    oye("EA2OY EA3XYZ R-07", 0); debe("EA3XYZ EA2OY RR73", "cierra"); if (logs != 1) { mal++; puts("MAL: no lo apunta"); }
    oye("EA2OY EA3XYZ 73", 0); debe("CQ EA2OY IN91", "vuelve a llamar");
    ft8_qso_stop(); ft8_qso_poll(); ft8_qso_call("EA1ABC", "IN73", 1, -5, 1000, 0); ft8_qso_poll(); debe("EA1ABC EA2OY IN91", "contesta un CQ");
    oye("EA2OY EA1ABC -12", 0); debe("EA1ABC EA2OY R-05", "informe");
    oye("EA2OY EA1ABC RR73", 0); debe("EA1ABC EA2OY 73", "RR73 si cierra al contestar"); if (logs != 2) { mal++; puts("MAL: no lo apunta"); }
    /* ya trabajada en esta banda y modo: antes la nueva, aunque llegue mas floja */
    cq(); oye("EA2OY EA3XYZ JN11", "EA2OY EA7NEW IM87"); debe("EA7NEW EA2OY -09", "prefiere la nueva");
    /* nos llama estando parados: directo al informe, y al acabar se calla */
    ft8_qso_stop(); ft8_qso_poll(); ft8_qso_call("EA4AAA", "IN80", 0, -3, 900, ""); ft8_qso_poll(); debe("EA4AAA EA2OY -03", "nos llamo con locator");
    oye("EA2OY EA4AAA R-11", 0); debe("EA4AAA EA2OY RR73", "cierra"); oye("EA2OY EA4AAA 73", 0); debe("", "y no se pone a llamar CQ"); if (ft8_qso_running() || logs != 3) { mal++; puts("MAL: sigue en marcha o no apunta"); }
    ft8_qso_call("EA4BBB", "", 1, -4, 900, "-15"); ft8_qso_poll(); debe("EA4BBB EA2OY R-04", "nos llamo con informe");
    oye("EA2OY EA4BBB RR73", 0); debe("EA4BBB EA2OY 73", "cierra"); if (strcmp(entry.rcvd, "-15") || logs != 4) { mal++; puts("MAL: informe recibido"); }
    ft8_qso_call("EA4CCC", "IN80", 0, -3, 900, ""); ft8_qso_poll(); for (int i = 0; i < 4; i++) oye(0, 0); debe("", "no contesta: se para sin llamar CQ");
    ft8_cfg.cq_a = 1; cq(); debe("CQ DX EA2OY IN91", "CQ dirigido"); ft8_cfg.cq_a = 0;
    ft8_cfg.cq_turno = 2; cq(); if (my_parity != 1) { mal++; puts("MAL: turno impar"); } ft8_cfg.cq_turno = 0;
    uint8_t niv[HU_CELDAS]; memset(niv, 100, sizeof niv); Hu_Oye(0, niv); Hu_Oye(1, niv); Hu_Senal(0, 1000, 50); cq(); if (my_parity != 1) { mal++; puts("MAL: turno mas libre"); }
    cq(); for (int i = 0; i < 3; i++) oye(i ? 0 : "EA2OY EA5AAA IM98", 0);
    debe("EA5AAA EA2OY -05", "repite"); oye(0, 0); debe("CQ EA2OY IN91", "se rinde y sigue llamando");
    for (int i = 0; i < 21; i++) ft8_qso_sent();
    ft8_qso_poll(); oye(0, 0); debe("", "tope de emisiones seguidas");
    /* contestar solo */
    ft8_qso_stop(); ft8_qso_poll(); cola[0] = 0; oye("CQ EA6AAA JM19", 0); ft8_qso_poll(); debe("", "apagado no contesta a nadie");
#define AUTO(a, b, q, t) do { ft8_qso_stop(); ft8_qso_poll(); memset(tried, 0, sizeof tried); ft8_cfg.automatico = 1; oye(a, b); ft8_qso_poll(); debe(q, t); } while (0)
    AUTO("CQ EA6AAA JM19", "CQ EA6BBB JM19", "EA6AAA EA2OY IN91", "auto: la mas fuerte");
    AUTO("CQ EA3XYZ JN11", "CQ EA6BBB JM19", "EA6BBB EA2OY IN91", "auto: no la ya trabajada");
    AUTO("CQ DX EA6AAA JM19", "CQ POTA EA6BBB JM19", "EA6BBB EA2OY IN91", "auto: CQ DX no, POTA si");
    AUTO("CQ EA6AAA JM19", "EA2OY EA6BBB JM19", "EA6BBB EA2OY -09", "auto: antes quien nos llama");
    AUTO("EA1ZZZ EA6AAA RR73", "CQ <...>", "", "auto: a nadie mas");
    ent2 = 7; AUTO("CQ EA6AAA JM19", "CQ EA6BBB JM19", "EA6BBB EA2OY IN91", "auto: pais nuevo"); ent2 = 0xFFFF;
    AUTO("CQ EA2OY IN91", 0, "", "auto: a mi mismo no");
    AUTO("CQ EA6AAA JM19", 0, "EA6AAA EA2OY IN91", "auto: llama"); for (int i = 0; i < 3; i++) oye(0, 0); oye("CQ EA6AAA JM19", 0); ft8_qso_poll(); debe("", "auto: no insiste"); 
    if (ft8_qso_running() || !ft8_cfg.automatico) { mal++; puts("MAL: auto sigue esperando"); }
    oye("CQ EA6AAA JM19", "CQ EA6CCC JM19"); ft8_qso_poll(); debe("EA6CCC EA2OY IN91", "auto: el siguiente");
    oye("EA2OY EA6CCC -12", 0); debe("EA6CCC EA2OY R-05", "auto: informe"); oye("EA2OY EA6CCC RR73", 0); debe("EA6CCC EA2OY 73", "auto: cierra"); oye("CQ EA6CCC JM19", 0); ft8_qso_poll(); debe("", "auto: ya trabajada");
    for (int i = 0; i < 15; i++) ft8_qso_sent();
    oye("CQ EA6DDD JM19", 0); ft8_qso_poll(); debe("EA6DDD EA2OY IN91", "auto: aun no llega al tope");
    for (int i = 0; i < 6; i++) ft8_qso_sent();
    ft8_qso_poll(); if (ft8_cfg.automatico || ft8_qso_running()) { mal++; puts("MAL: auto pasa del tope"); }
    AUTO("CQ EA6AAA JM19", 0, "EA6AAA EA2OY IN91", "auto: otra vez"); ft8_qso_stop(); ft8_qso_poll(); if (ft8_cfg.automatico) { mal++; puts("MAL: PARAR TX no apaga el auto"); }
    ft8_cfg.auto_dx = 1; AUTO("CQ DX EA6AAA JM19", 0, "EA6AAA EA2OY IN91", "auto: CQ DX si se marca"); ft8_cfg.auto_dx = 0;
    /* dos fallos: se deja, salvo que llame ella */
    AUTO("CQ EA6EEE JM19", 0, "EA6EEE EA2OY IN91", "auto: primer intento"); for (int i = 0; i < 45; i++) oye(0, 0);
    oye("CQ EA6EEE JM19", 0); ft8_qso_poll(); debe("EA6EEE EA2OY IN91", "auto: segundo intento"); for (int i = 0; i < 200; i++) oye(0, 0);
    oye("CQ EA6EEE JM19", 0); ft8_qso_poll(); debe("", "auto: se deja tras dos fallos"); oye("EA2OY EA6EEE JM19", 0); ft8_qso_poll(); debe("EA6EEE EA2OY -05", "auto: si llama ella, se le contesta");
    /* sin tope */
    ft8_cfg.auto_max = 0; AUTO("CQ EA6AAA JM19", 0, "EA6AAA EA2OY IN91", "auto sin tope"); for (int i = 0; i < 400; i++) ft8_qso_sent(); ft8_qso_poll(); if (!ft8_cfg.automatico || !ft8_qso_running()) { mal++; puts("MAL: se para sin tope"); }
    char st[64]; ft8_qso_status(st); if (strcmp(st, "CALL EA6AAA 1500Hz 400")) { mal++; puts(st); }
    cq(); for (int i = 0; i < 21; i++) ft8_qso_sent(); ft8_qso_poll(); if (ft8_qso_running()) { mal++; puts("MAL: el CQ conserva su tope"); }
    /* Hound y los mensajes dobles de una expedicion */
    ft8_qso_stop(); ft8_qso_poll(); ft8_cfg.automatico = 0; ft8_cfg.auto_max = 20; ft8_cfg.hound = 1; fijo = 0; int l0 = logs;
    ft8_qso_call("KH7Z", "", 1, -5, 500, 0); ft8_qso_poll(); debe("KH7Z EA2OY IN91", "hound: llama");
    for (int i = 0; i < 6; i++) oye("K1ABC RR73; W9XYZ <KH7Z> -08", 0);
    debe("KH7Z EA2OY IN91", "hound: insiste mas alla de los reintentos"); if (fijo) { mal++; puts("MAL: hound fija el tono antes de tiempo"); }
    oye("K1ABC RR73; EA2OY <...> -08", 0); debe("KH7Z EA2OY R-05", "hound: contesta al informe"); if (fijo != 1000) { mal++; puts("MAL: hound no va al tono del Fox"); }
    oye("EA2OY RR73; W9XYZ <KH1A> -08", 0); debe("KH7Z EA2OY R-05", "hound: otra expedicion no cuenta");
    oye("EA2OY RR73; W9XYZ <KH7Z> -08", 0); debe("", "hound: cierra sin 73"); if (logs != l0 + 1 || strcmp(entry.rcvd, "-08")) { mal++; puts("MAL: hound no lo apunta bien"); }
    ft8_cfg.hound = 0; ft8_qso_stop(); ft8_qso_poll();
    { char a[12]; if (!Tr_Emisor("K1ABC RR73; W9XYZ <KH7Z> -08", a) || strcmp(a, "KH7Z")) { mal++; puts("MAL: emisor de un mensaje doble"); } }
    /* vigilados y ocultos */
    { static const char t[] = "; EA9ZZZ no\r\nea6bbb ; el amigo\r\n-EA6C*\n EA6CCD\r\n-EA9XX\r\n\r\n-\r\n*\r\nDEMASIADOLARGOPARASER1ABC\r\nEA7*"; Vi_Vacia(); for (uint32_t i = 0; i < sizeof t - 1; i++) Vi_Texto(t + i, 1); Vi_Texto(t, 0);
      if (nv != 5 || Vi_Mira("EA6BBB") != 1 || Vi_Mira("EA6CCC") != -1 || Vi_Mira("EA6CCD") != 1 || Vi_Mira("EA9ZZZ") || Vi_Mira("EA7X") != 1 || Vi_Mira("K1ABC")) { mal++; printf("MAL: vigilados %u\n", (unsigned)nv); } }
    AUTO("CQ EA6CCC JM19", 0, "", "auto: a uno oculto no"); AUTO("CQ EA6FFF JM19", "CQ EA6BBB JM19", "EA6BBB EA2OY IN91", "auto: prefiere al vigilado");
    AUTO("CQ EA6BBB JM19", "EA2OY EA6FFF JM19", "EA6FFF EA2OY -09", "auto: antes quien llama que el vigilado");
    ft8_qso_stop(); ft8_qso_poll(); Vi_Vacia();
    printf("RESULTADO: contactos %s\n", mal ? "FAIL" : "PASS"); return mal != 0;
}
