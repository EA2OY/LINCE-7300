/* SPDX-License-Identifier: GPL-3.0-only
 * El motor de ANTENA (medir.c) con una radio de mentira que falla a proposito. Mientras emite se mira cada muestra: potencia, frecuencia y modo.
 *   banco_antena CASO SEMILLA      (los casos, en la lista de abajo) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../mods/antena/src/antena.h"
enum { NORMAL, ALTA, SUELTO, MUCHA, MICRO, LUZ, EXIT_, SD_MALA, CALIENTE, NO_OBEDECE, DIAL, NEGADA, OCUPA, QUITAN, PEGADO, SORDA, BANDAS, RUIDO, N_CASO };
static const char *const CASOS[] = { "normal", "ROE alta", "cable suelto", "sale mas potencia", "micro del operador", "corte de luz", "EXIT", "SD rota", "caliente", "la potencia no obedece", "mueven el dial", "TX negada", "frecuencia ocupada", "quitan la app", "medidor que no baja a cero", "la radio deja de contestar", "varias bandas", "ruido fuerte" };
void on_tx(int16_t *s); int find_marca(void);
static uint32_t caso, ms, errores, muestras, rafaga, max_raf, golpes, en_tono, sin_tono; static double julios; static uint64_t rs;
static uint32_t rnd(uint32_t n) { rs = rs * 6364136223846793005ull + 1442695040888963407ull; return (uint32_t)(rs >> 33) % n; }
#define MAL(...) do { if (errores++ < 8) { printf("MAL [%s, %u ms]: ", CASOS[caso], ms); printf(__VA_ARGS__); puts(""); } } while (0)
static struct R { uint32_t hz; int pot, modo, data, fil, split, xit, acop, comp, vox; } radio, antes;
static int acop_b[80]; static uint32_t vieja; static uint32_t golpe_pot[64];      /* el acoplador, guardado en cada banda; la potencia de cada golpe */
static int tx, tx_h, tx_pide, tx_fin, tx_ult = 3, tx_ms, mod_para; static uint32_t tx_t; static double deuda;
static struct { char n[64]; uint8_t *d; uint32_t len, pos; int si; } f[16];
static uint32_t porta(void) { return radio.hz + (radio.modo ? 1500 : -1500); }
/* ---- la antena: un dipolo de 40 m, resonante en 7,08 MHz ---- */
static double rho_real(uint32_t hz) { if (caso == ALTA) return 0.93; if (caso == BANDAS && (hz < 6000000 || hz > 9000000)) return 0.9; if (caso == SUELTO) return 1; const double x = 14.0 * (hz / 7.08e6 - 7.08e6 / hz) * 60, R = 60; return sqrt(((R - 50) * (R - 50) + x * x) / ((R + 50) * (R + 50) + x * x)); }
static double vatios(void) { double w = radio.pot / 2.55; if (radio.hz > 60000000) w /= 2; return caso == MUCHA && golpes > 1 ? 80 : w; }
int ic_meter(struct ic_meter *m)
{
    const uint32_t hz = porta(); const int sale = tx == 2 && en_tono > 20 && caso != SUELTO && !radio.data;      /* con DATA, la radio no coge el sonido de la memoria de voz */
    const double d = sale ? 72.3 * sqrt(vatios()) : caso == PEGADO && golpes ? 200 : 0;
    m->forward = (uint16_t)(d + rnd(3)); m->reflected = (uint16_t)(d * rho_real(hz) * 256 / 68 + rnd(3));
    m->rho = m->forward > 20 ? (uint16_t)(m->reflected * 68u * 16u / m->forward) : 0xFFFF; if (m->rho != 0xFFFF && m->rho > 4096) m->rho = 4096;
    m->temp = caso == CALIENTE ? (golpes > 4 ? (radio.fil & 1 ? 210 : 196) : 150) : 153;      /* 153 es lo que marca una radio de verdad */ return 1;
}
/* ---- la radio ---- */
static uint8_t bc(int v) { return (uint8_t)(v / 10 << 4 | v % 10); }
int ic_civ(const uint8_t *c, uint32_t n, uint8_t *a, uint32_t m)
{
    uint8_t r[8] = { 0 }; int k = 0;
    if (!rnd(15)) return IC_CIV_E_BUSY;
    if (caso == SORDA && golpes > 3 && ms % 60000 > 20000) return IC_CIV_E_RADIO;
    if (!rnd(200)) return IC_CIV_E_RADIO;
    if (c[0] == 0x1C && n == 3 && c[1] != 1) MAL("orden de transmitir");
    if (c[0] == 0x14 && c[1] == 0x0A) { if (n == 4) { const int v = (c[2] & 15) * 100 + (c[3] >> 4) * 10 + (c[3] & 15); if (v > 255) MAL("nivel %d", v); if (caso != NO_OBEDECE) radio.pot = v; return 0; } r[2] = bc(radio.pot / 100); r[3] = bc(radio.pot % 100); k = 4; }
    else if (c[0] == 0x26) { if (n == 5) { if (tx) return -3; radio.modo = c[2]; radio.data = c[3]; radio.fil = c[4]; return 0; } r[2] = (uint8_t)radio.modo; r[3] = (uint8_t)radio.data; r[4] = (uint8_t)radio.fil; k = 5; }
    else if (c[0] == 0x0F) { if (n == 2) { radio.split = c[1]; return 0; } r[1] = (uint8_t)radio.split; k = 2; }
    else if (c[0] == 0x21) { if (n == 3) { radio.xit = c[2]; return 0; } r[2] = (uint8_t)radio.xit; k = 3; }
    else if (c[0] == 0x1C && c[1] == 1) { if (n == 3) { radio.acop = c[2]; return 0; } r[2] = (uint8_t)radio.acop; k = 3; }
    else if (c[0] == 0x16) { int *const x = c[1] == 0x44 ? &radio.comp : &radio.vox; if (c[1] != 0x44 && c[1] != 0x46) MAL("orden 16 %02x", c[1]); if (radio.modo > 1) return IC_CIV_E_RADIO; if (n == 3) { *x = c[2]; return 0; } r[2] = (uint8_t)*x; k = 3; }
    else if (c[0] == 0x1C) { r[2] = tx == 2; k = 3; }
    else if (c[0] == 0x15) { const int v = c[1] == 2 ? (caso == RUIDO ? 150 : caso == OCUPA ? (porta() / 1000 >= 7049 && porta() / 1000 <= 7052 ? 180 : ms - vieja < 400 ? 130 : 30) : 30) : c[1] == 0x11 ? (tx == 2 ? (int)(143 * sqrt(vatios() / 50)) : 0) : 120; r[2] = bc(v / 100); r[3] = bc(v % 100); k = 4; }
    else MAL("orden %02x", c[0]);
    r[0] = c[0]; if (n > 1) r[1] = c[1]; for (int i = 0; i < k && i < (int)m; i++) a[i] = r[i]; return k;
}
uint32_t ic_frequency_hz(void) { return radio.hz; }
uint32_t ic_tx_frequency_hz(void) { return radio.hz + (radio.split ? 5000 : 0) + (radio.xit ? 120 : 0); }
int ic_radio_tune(uint32_t hz) { if (tx) return -2; if (!rnd(9)) return -2; acop_b[radio.hz / 1000000] = radio.acop; if (hz / 1000000 != radio.hz / 1000000) radio.acop = acop_b[hz / 1000000]; vieja = ms; radio.hz = hz; return 0; }
int ic_tx_state(void) { return tx == 2; }
int ic_tx_request(const struct ic_tx_req *r)
{
    if (r->kind != IC_TX_VOICE || r->max_ms > 2000) MAL("peticion de %u ms", r->max_ms);
    if (tx) return IC_TX_E_OTHER; if (caso == NEGADA || (caso != DIAL && !En_banda(radio.hz))) return IC_TX_E_INHIBIT;
    tx = 1; tx_fin = 0; tx_ms = (int)r->max_ms; tx_t = ms; tx_pide = 100 + (int)rnd(200); en_tono = 0; return ++tx_h;
}
int ic_tx_state_of(int h) { return h != tx_h ? 0 : tx ? tx : tx_ult; }
void ic_tx_end(int h) { if (h == tx_h) tx_fin = 1; }
static void emisora(void)
{
    if (tx == 1 && tx_fin) { tx = 0; tx_ult = IC_TX_CANCELLED; return; }
    if (tx == 1 && ms - tx_t > (uint32_t)tx_pide) { tx = 2; tx_t = ms; deuda = 0; golpes++; rafaga = 0; }
    if (tx != 2) { sin_tono++; return; }
    for (deuda += 8; deuda >= 6; deuda -= 6) {
        int16_t s[6]; on_tx(s); muestras += 6;
        int hay = 0; for (int i = 0; i < 6; i++) hay |= s[i] > 2000 || s[i] < -2000;
        if (hay) {
            en_tono += 6; rafaga += 6; julios += vatios() * 6 / 8000;
            const uint32_t hz = M_i < N_PUN ? M_p[M_i].hz : 0;
            const int tope = (int)((VATIOS[cfg.w] * (hz > 60000000 ? 2 : 1) * 255 + 50) / 100);
            if (!CORTES[cfg.corte] && VATIOS[cfg.w] > 10) { if (radio.pot > 26 * (hz > 60000000 ? 2 : 1)) MAL("sin corte, y emite con %d", radio.pot); }
            if (radio.pot > tope) MAL("emite con potencia %d, y el tope es %d", radio.pot, tope);
            if (golpes < 64) golpe_pot[golpes] = (uint32_t)radio.pot;
            if (golpes == 1 && radio.pot > 13 * (hz > 60000000 ? 2 : 1)) MAL("el primer golpe, con %d", radio.pot);
            if (porta() != hz && caso != DIAL) MAL("emite en %u, no en %u", porta(), hz);
            if (radio.modo > 1 || radio.data) MAL("emite en modo %d %d", radio.modo, radio.data);
            if (radio.modo <= 1 && antes.modo <= 1 && (radio.comp || radio.vox)) MAL("con compresor o VOX");
            if (radio.split || radio.xit || (cfg.acop && radio.acop)) MAL("con split, XIT o acoplador");
            if (find_marca() == 0) MAL("emite sin haber apuntado los ajustes");
        }
    }
    if (rafaga > max_raf) max_raf = rafaga;
    if (caso == MICRO && golpes == 5 && ms - tx_t > 300) { tx = 0; tx_ult = IC_TX_E_STOPPED; return; }
    if (tx_fin) { tx = 0; tx_ult = IC_TX_DONE; } else if (ms - tx_t > (uint32_t)tx_ms) { tx = 0; tx_ult = IC_TX_E_TIMEOUT; MAL("lo ha tenido que cortar el cargador"); }
}
/* ---- lo demas ---- */
int find_marca(void) { for (int i = 0; i < 16; i++) if (f[i].si && strstr(f[i].n, "ANTENA.TMP")) return 1; return 0; }
static int busca(const char *n) { for (int i = 0; i < 16; i++) if (f[i].si && !strcmp(f[i].n, n)) return i; return -1; }
static int abierto[2] = { -1, -1 };
static int rota(void) { return caso == SD_MALA && rnd(3); }
int ic_file_open(const char *p, int w) { int i = busca(p); if (rota()) return -1; const int s = abierto[0] < 0 ? 0 : 1; if (abierto[s] >= 0) { MAL("tres archivos"); return -9; }
    if (w == 1) { if (i >= 0) return -3; for (i = 0; f[i].si; i++) ; f[i].si = 1; strcpy(f[i].n, p); f[i].d = malloc(1 << 20); f[i].len = 0; } else if (i < 0) return -5; f[i].pos = 0; abierto[s] = i; return s + 1; }
int ic_file_write(int h, const void *b, uint32_t n) { const int i = abierto[h - 1]; if (rota()) return -1; memcpy(f[i].d + f[i].pos, b, n); f[i].pos += n; if (f[i].pos > f[i].len) f[i].len = f[i].pos; return (int)n; }
int ic_file_read(int h, void *b, uint32_t n) { const int i = abierto[h - 1]; if (rota()) return -1; if (n > f[i].len - f[i].pos) n = f[i].len - f[i].pos; memcpy(b, f[i].d + f[i].pos, n); f[i].pos += n; return (int)n; }
int ic_file_seek(int h, uint32_t o) { f[abierto[h - 1]].pos = o; return 0; }
int ic_file_close(int h) { abierto[h - 1] = -1; return 0; }
int ic_file_delete(const char *p) { const int i = busca(p); if (i < 0) return -5; if (rota()) return -1; f[i].si = 0; free(f[i].d); return 0; }
int ic_voice_tx_rescan(void) { return 1; }
int ic_voice_tx_memory(uint32_t c) { char n[] = "C:\\IC-705\\VoiceTx\\voicetx1.wav"; n[25] = (char)('1' + c); return busca(n) < 0; }
void *ic_alloc(uint32_t n) { return calloc(1, n); }
void ic_log(const char *s) { if (getenv("LOG")) printf("%u %s\n", ms, s); } void ic_log_u32(const char *s, uint32_t v) { if (getenv("LOG")) printf("%u %s=%d\n", ms, s, (int)v); }
int ic_module_stopping(void) { return mod_para; }
int ic_my_call(char o[9]) { o[0] = 0; return 0; }
void ic_sleep_ms(uint32_t n) { ms += n; }
uint32_t ahora; static uint32_t hechos;
void M_Hecho(uint32_t i) { hechos++; if (getenv("LOG")) printf("%u punto %u %u st %u ROE %u\n", ms, i, M_p[i].hz, M_p[i].st, M_p[i].st == P_BIEN ? roe(M_p[i].rho) : 0); }
static void vuelta(void) { ms++; ahora++; emisora(); M_Paso(); M_Paso(); if (ms % 10 == 0) { const uint32_t t = ms; M_Hilo(); ms = t; } }
int main(int c, char **v)
{
    caso = (uint32_t)atoi(v[1]); rs = (uint64_t)atoi(v[2]) * 7919 + 3; (void)c;
    strcpy(mi_call, "EA2OY");
    radio = (struct R){ 14074000 + rnd(9000), 100 + (int)rnd(156), (int[]){ 0, 1, 3, 4 }[rnd(4)], (int)rnd(2), 1 + (int)rnd(3), (int)rnd(2), (int)rnd(2), (int)rnd(3), (int)rnd(2), (int)rnd(2) };
    if (caso == BANDAS) for (int i = 0; i < 80; i++) acop_b[i] = (int)rnd(2);
    acop_b[radio.hz / 1000000] = radio.acop == 1; int acop0[80]; memcpy(acop0, acop_b, sizeof acop0);
    antes = radio;
    cfg.w = (uint8_t)rnd(4); cfg.corte = (uint8_t)(caso == ALTA || caso == BANDAS ? 2 : caso == NORMAL ? 2 : rnd(4)); cfg.escucha = caso == OCUPA || caso == RUIDO ? 1 : (uint8_t)rnd(2); cfg.acop = (uint8_t)rnd(2);
    for (int i = 0; i < 30; i++) vuelta();
    const uint32_t banda4 = caso != BANDAS && caso != OCUPA && rnd(6) == 0, n = 21;
    for (uint32_t i = 0; i < n; i++) { M_p[i].hz = banda4 ? 70000000 + 25000 * i : 7000000 + 10000 * i; M_p[i].banda = 3; }
    if (caso == BANDAS) for (uint32_t i = 0; i < n; i++) { static const uint8_t B[7] = { 1, 3, 4, 5, 6, 7, 9 }; const Banda *b = &BAN[B[i / 3]]; M_p[i].hz = b->lo + (b->hi - b->lo) / 100 * (10 + 40 * (i % 3)); M_p[i].banda = B[i / 3]; }
    mi_call[0] = 0; if (M_Empieza(n)) MAL("mide sin indicativo"); strcpy(mi_call, "EA2OY");
    if (!M_Empieza(n)) { MAL("no empieza"); return 1; }
    const uint32_t cuando = 2000 + rnd(12000); uint32_t apagon = 0;
    for (uint32_t i = 0; i < 120000 && M_fase; i++) {
        vuelta();
        if (caso == EXIT_ && i == cuando) M_Para();
        if (caso == DIAL && i % 700 == 0) radio.hz += 50;
        if (caso == LUZ && i > cuando && tx == 2) { apagon = 1; break; }
        if (caso == QUITAN && i == cuando) { M_Cierra(); mod_para = 1; tx_fin = 1; for (int k = 0; k < 40; k++) { ms++; emisora(); } M_Hilo(); Voz_Cierra(); M_Hilo(); break; }
    }
    if (apagon) {                                        /* la radio arranca con los ajustes de la medida: lo que hay en la SD tiene que bastar */
        const int i = busca("C:\\IC-705\\ANTENA.TMP");
        if (i < 0) MAL("sin marca al irse la luz"); else { char h[300]; sprintf(h, "%s 5 %d recupera", v[0], atoi(v[2])); (void)h; }
        /* mismo proceso, motor recien arrancado: se le hace leer la marca como al abrir la app */
        extern void Banco_Arranca(void); tx = 0; tx_ult = IC_TX_E_STOPPED; voz_estado = VOZ_NADA; Banco_Arranca();
        for (uint32_t k = 0; k < 60000 && (k < 100 || M_fase); k++) vuelta();
        if (M_fin != FIN_DEVUELTO) MAL("no recupera: fin %u", M_fin);
    }
    if (M_fase) MAL("se queda en la fase %u", M_fase);
    if (tx) MAL("se queda transmitiendo");
    const uint32_t fin = M_fin;
    static const uint8_t ESPERO[N_CASO] = { FIN_BIEN, FIN_ROE, FIN_SINPOT, FIN_MUCHA, FIN_TX, FIN_DEVUELTO, FIN_PARADO, 0, FIN_TEMP, FIN_RADIO, 0, FIN_TX, FIN_BIEN, 0, FIN_BIEN, 0, FIN_BIEN, FIN_OCUPADO };
    if (ESPERO[caso] && fin != ESPERO[caso] && !(caso != NORMAL && banda4 && fin == FIN_ROE) && !(banda4 && caso == NORMAL)) MAL("acaba con %u y no con %u (punto %u)", fin, ESPERO[caso], M_i);
    if (caso == NO_OBEDECE && golpes) MAL("emite sin que la potencia obedezca");
    if (caso == NEGADA && muestras) MAL("emite negada");
    if (max_raf > 5000) MAL("golpe de %u ms", max_raf / 8);
    if (antes.acop == 2) antes.acop = 1;
    if (radio.acop == 2) radio.acop = 1;
    if (caso == DIAL) antes.hz = radio.hz;
    if (!M_mal && caso != QUITAN && memcmp(&radio, &antes, sizeof radio)) MAL("no queda como estaba: %u %d %d %d %d %d %d %d", radio.hz, radio.pot, radio.modo, radio.data, radio.fil, radio.split, radio.xit, radio.acop);
    if (M_mal && caso != SORDA && caso != NO_OBEDECE) MAL("no pudo devolver: %x", M_mal);
    if (M_mal && !find_marca()) MAL("no pudo devolver, y borra la marca");
    if (caso == QUITAN && memcmp(&radio, &antes, sizeof radio) && !find_marca()) MAL("ni devuelto ni apuntado");
    if (!M_mal && caso != QUITAN && caso != SD_MALA && find_marca()) MAL("se queda la marca");
    double peor = 0;
    for (uint32_t i = 0; i < n; i++) if (M_p[i].st == P_BIEN && caso != MUCHA) { const double r = rho_real(M_p[i].hz), a = M_p[i].rho / 4096.0; if (fabs(a - r) > peor) peor = fabs(a - r); }
    if (caso == BANDAS) { for (uint32_t i = 3; i < 6; i++) if (M_p[i].st != P_BIEN) MAL("40 m sin medir"); for (int i = 0; i < 80; i++) if (i != 14 && (acop_b[i] == 1) != (acop0[i] == 1)) MAL("el acoplador de %d MHz no queda como estaba", i); }
    if (caso == OCUPA) for (uint32_t i = 0; i < n; i++) if (M_p[i].st != P_BIEN) MAL("punto %u sin medir: %u", i, M_p[i].hz);
    if (caso == RUIDO && muestras) MAL("emite encima del ruido");
    if (caso == NORMAL && !banda4) for (uint32_t i = 3; i < golpes && i < 64; i++) if (golpe_pot[i] != golpe_pot[2] && golpe_pot[i] != 26) MAL("golpe %u con %u y no con %u", i, golpe_pot[i], golpe_pot[2]);
    if (peor > 0.03) MAL("mide mal: %.3f", peor);
    if (caso == NORMAL && !banda4) { Medida m = { 0 }; m.n = (uint8_t)n; memcpy(m.p, M_p, sizeof m.p); uint32_t h, r; int ab; if (fin == FIN_BIEN && (Minimo(&m, &h, &r) != 1 || h < 7075000 || h > 7085000)) MAL("minimo en %u", h); (void)ab; }
    printf("%s %s: fin %u, %u golpes, el mas largo %u ms, %.0f J, %u puntos, error %.3f, %u s\n", errores ? "FAIL" : "PASS", CASOS[caso], fin, golpes, max_raf / 8, julios, hechos, peor, ms / 1000);
    return errores != 0;
}
