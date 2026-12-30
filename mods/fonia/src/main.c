/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: FONIA PRO, el ultimo minuto recibido y los mensajes de voz de la SD */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/oir.h"
#include "../../comun/anillo.h"
#include "../../comun/dial.h"
#include "../../comun/medtx.h"
#include "../../comun/voz.h"
#define SON_RICO
#include "../../comun/sonido.h"
#include "ayuda_txt.h"
const char App_marca[] = "fonia.listo";
uint32_t Voz_Ocupada(void);
static const char SET[] = "C:\\IC-705\\FONIA.SET", DIR[] = "C:\\IC-705\\VOZ", CLIPS[] = "C:\\IC-705\\CLIPS";
enum { A_M10 = 1, A_M30, A_OIR, A_GUARDA, A_ONDA, A_MEM, A_ANT, A_SIG, A_REP, A_MENU, A_PARA, A_NIV };
enum { M_MENU = 1, M_REP, M_CLIP, M_NIV };
static struct { uint32_t ver; uint8_t pausa, nivel, x[2]; } cfg;      /* pausa: s, 0 no repite; nivel en % */
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }

/* ---- lo recibido ---- */
void App_Audio(const int16_t *x) { int16_t y[6]; Oir_8k(x, y); An_Mete(y, 6); }
static volatile uint32_t oye, o_pos, o_fin;              /* reproduciendo: por donde va */
static int32_t gana = 256;
int32_t Son_Grabado(void)
{
    static An_Est e;
    if (!oye) return 0;
    if (o_pos >= o_fin || o_pos < An_Primera()) { oye = 0; return 0; }
    const int32_t v = An_Lee(&e, o_pos++) * gana / 256;
    return v > 30000 ? 30000 : v < -30000 ? -30000 : v;
}
static uint32_t dur(void) { return an_n - An_Primera(); }
static void oir_de(uint32_t pos)
{
    const uint32_t p0 = An_Primera() + AN_TR * 2u;       /* con margen: lo mas antiguo se va borrando */
    oye = 0;
    pos = pos / AN_TR * AN_TR;
    if (pos < p0 && p0 > 2u * AN_TR) pos = p0;
    uint32_t m = 1;
    for (uint32_t i = 0; i < AN_NT; i++) if (an_pico[i] > m) m = an_pico[i];
    gana = (int32_t)(256u * 150u / m);
    if (gana > 4096) gana = 4096;
    if (gana < 256) gana = 256;
    o_pos = pos; o_fin = an_n;
    if (o_fin < pos + 800u) return;
    oye = 1; son_on = 1;
    mr_cambio = 1;
}
static void calla(void) { oye = 0; son_on = 0; mr_cambio = 1; }

/* ---- los mensajes: los WAV de IC-7300\VOZ y las memorias de voz de la radio ---- */
#define N_ME 48u
#define TOPE_S 40u
static struct { char n[28]; uint8_t radio; } me[N_ME];
static uint32_t n_me, pag;
static int16_t *pcm;
static uint32_t p_len;                                   /* muestras a 8 kHz del cargado */
static int cargado = -1;
static void ruta(char *b, int i)
{
    if (!me[i].radio) { P_s(P_s(P_s(b, DIR), "\\"), me[i].n); return; }
    if (Voz_Ocupada() == me[i].radio) { P_s(b, "C:\\IC-705\\FT8VTX.BAK"); return; }
    char *p = P_s(b, "C:\\IC-705\\VoiceTx\\voicetx");
    P_s(P_n(p, me[i].radio), ".wav");
}
static void busca(void)
{
    struct ic_dirent e;
    char b[64];
    n_me = 0; cargado = -1; pag = 0;
    if (ic_dir_open(DIR) < 0) ic_dir_make(DIR);
    else {
        while (n_me < N_ME - 8u && ic_dir_read(&e) == 1) {
            const uint32_t l = strlen(e.name);
            if (e.dir || l < 5u || l > 27u || e.name[l - 4u] != '.' || (e.name[l - 3u] | 32) != 'w' || (e.name[l - 2u] | 32) != 'a' || (e.name[l - 1u] | 32) != 'v') continue;
            uint32_t k = n_me++;
            for (; k && strcmp(me[k - 1u].n, e.name) > 0; k--) me[k] = me[k - 1u];
            strcpy(me[k].n, e.name); me[k].radio = 0;
        }
        ic_dir_close();
    }
    const uint32_t oc = Voz_Ocupada();
    for (uint32_t i = 1; i <= 8u; i++) {
        P_s(P_n(P_s(b, "C:\\IC-705\\VoiceTx\\voicetx"), i), ".wav");
        const int f = ic_file_open(b, 0);
        if (f < 0) continue;
        uint8_t h[44];
        const int ok = ic_file_read(f, h, 44) == 44 && (h[40] | h[41] << 8 | h[42] << 16) > 4000;
        ic_file_close(f);
        if (!ok || (ic_voice_tx_memory(i - 1u) && oc != i)) continue;
        P_n(P_s(me[n_me].n, idioma ? "RADIO T" : "RADIO T"), i); me[n_me++].radio = (uint8_t)i;
    }
}
static uint32_t l2(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t l4(const uint8_t *p) { return l2(p) | l2(p + 2) << 16; }
static uint32_t traga(int f, void *b, uint32_t n) { uint32_t k = 0; for (int r; k < n && (r = ic_file_read(f, (uint8_t *)b + k, n - k)) > 0;) k += (uint32_t)r; return k; }
static int carga(int i)                                  /* 1 bien; 0 no se puede leer; -1 el formato no vale */
{
    static uint8_t b[4096];
    char r[64];
    uint32_t at = 12, hz = 0, can = 0, by = 0, len = 0, ac = 0, cu = 0;
    int32_t suma = 0, v0 = 0;
    ruta(r, i);
    cargado = -1; p_len = 0;
    const int f = ic_file_open(r, 0);
    if (f < 0) return 0;
    if (traga(f, b, 12) != 12u || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) goto mal;
    for (int k = 0; k < 16 && !len; k++) {
        if (ic_file_seek(f, at) < 0 || traga(f, b, 8) != 8u) goto mal;
        const uint32_t l = l4(b + 4);
        at += 8u;
        if (!memcmp(b, "fmt ", 4)) { if (traga(f, b, 16) != 16u) goto mal; can = l2(b + 2); hz = l4(b + 4); by = l2(b + 14) / 8u; if ((l2(b) != 1u && l2(b) != 0xFFFEu) || (by != 1u && by != 2u) || !can || can > 2u || hz < 4000u || hz > 96000u) goto mal; }
        else if (!memcmp(b, "data", 4)) { if (!hz) goto mal; len = l / (by * can); ic_file_seek(f, at); }
        at += l + (l & 1u);
    }
    const uint32_t tb = by * can;
    while (len && p_len < TOPE_S * 8000u) {
        uint32_t n = sizeof b / tb;
        if (n > len) n = len;
        n = traga(f, b, n * tb) / tb;
        if (!n) break;
        len -= n;
        for (uint32_t k = 0; k < n; k++) {
            int32_t v = 0;
            for (uint32_t c = 0; c < can; c++) { const uint8_t *const p = b + k * tb + c * by; v += by == 1u ? ((int32_t)p[0] - 128) * 256 : (int16_t)l2(p); }
            v /= (int32_t)can;
            if (hz <= 8000u) { for (ac += 8000u; ac >= hz; ac -= hz) if (p_len < TOPE_S * 8000u) pcm[p_len++] = (int16_t)(v0 + (v - v0) * (int32_t)(8000u - (ac - hz > 8000u ? 8000u : ac - hz)) / 8000); v0 = v; }
            else { suma += v; cu++; if ((ac += 8000u) >= hz) { ac -= hz; if (p_len < TOPE_S * 8000u) pcm[p_len++] = (int16_t)(suma / (int32_t)cu); suma = 0; cu = 0; } }
        }
    }
    ic_file_close(f);
    if (p_len < 800u) return -1;
    cargado = i;
    return 1;
mal:
    ic_file_close(f);
    return -1;
}

/* ---- transmitir ---- */
static volatile uint32_t tx_quiere, tx_corta, repite, vueltas, t_fin, tx_era;      /* t_fin: cuando acabo la ultima */
static volatile int tx_i = -1;                           /* el mensaje en marcha, tambien entre dos vueltas */
static uint32_t t_pide;
static int16_t fuente(int *fin)
{
    static uint32_t k;
    if (voz_n <= VOZ_PRE) k = 0;
    if (k >= p_len) { *fin = 1; return 0; }
    const int32_t v = pcm[k++] * (int32_t)cfg.nivel / 100;
    return (int16_t)(v > 32000 ? 32000 : v < -32000 ? -32000 : v);
}
static void corta(void) { tx_corta = 1; tx_quiere = 0; repite = 0; Voz_Para(); if (voz_estado != VOZ_EMITE) tx_i = -1; mr_cambio = 1; }
static void transmite(int i)
{
    if (!mi_call[0]) { To_Pon(T("PON TU INDICATIVO EN LA APP FT8", "SET YOUR CALLSIGN IN THE FT8 APP")); return; }
    calla();
    if (cargado != i) {
        const int r = carga(i);
        if (r <= 0) { To_Pon(r ? T("ESE WAV NO VALE", "THAT WAV IS NOT VALID") : T("NO PUEDO LEERLO", "CANNOT READ IT")); return; }
    }
    tx_corta = 0; tx_i = i; vueltas = 0; repite = cfg.pausa; t_pide = ahora;
    Voz_Pide(p_len / 8000u + 2u);
    tx_quiere = 1;
    mr_cambio = 1;
}
void App_Tick(uint32_t ms, int abierta)
{
    Dl_Tick(ms); Mt_Tick(ms); Son_Tick(ms); Voz_Tick();
    if (!abierta) return;
    if (tx_quiere && voz_estado == VOZ_LISTA && !Son_Suena()) {
        tx_quiere = 0;
        if (!Voz_Empieza(fuente, p_len / 8000u + 2u)) tx_era = 1;      /* que el hilo diga por que */
        else { tx_era = 2; vueltas++; }
    }
}
static void tx_paso(void)
{
    if (voz_estado == VOZ_EMITE) { mr_cambio = 1; return; }
    if (tx_era) {
        const uint32_t e = tx_era;
        tx_era = 0; t_fin = ahora; mr_cambio = 1;
        if (e == 1u || (voz_fin != IC_TX_DONE && voz_fin != IC_TX_CANCELLED)) { const char *const t = Voz_Texto(); if (t[0] && !tx_corta) To_Pon(t); repite = 0; }
        if (!repite || tx_corta) { tx_i = -1; repite = 0; }
        return;
    }
    if (tx_i < 0) return;
    if (tx_quiere) { if (voz_fin == 1000 && voz_estado == VOZ_NADA) { To_Pon(Voz_Texto()); tx_quiere = 0; tx_i = -1; } else if (ahora - t_pide > 20000u) { corta(); To_Pon(T("LA RADIO NO TRANSMITE", "THE RADIO DOES NOT TRANSMIT")); } return; }
    if (mt_tx && ahora - t_fin > 700u) { corta(); To_Pon(T("REPETICIÓN PARADA", "REPEAT STOPPED")); return; }      /* el operador ha pulsado el PTT */
    if (ahora - t_fin >= repite * 1000u) { if (vueltas >= 100u) { corta(); To_Pon(T("100 VECES: PARADO", "100 TIMES: STOPPED")); return; } Voz_Pide(p_len / 8000u + 2u); t_pide = ahora; tx_quiere = 1; }
    mr_cambio = 1;
}

/* ---- pintar ---- */
static char *mmss(char *p, uint32_t s) { p = P_n(p, s / 60u); *p++ = ':'; return P_n2(p, s % 60u); }
static void sin_wav(char *b, int i) { strcpy(b, me[i].n); const uint32_t l = strlen(b); if (!me[i].radio) b[l - 4u] = 0; }
#define OY 26
#define OH 74
static void pinta_onda(void)
{
    char b[48], *p;
    const uint32_t t = an_n / AN_TR, n = dur();
    L_redonda(2, OY, 476, OH, CP, CF, CRA);
    uint32_t m = 24;
    for (uint32_t i = 0; i < 240u; i++) if (an_pico[(t + AN_NT - i) % AN_NT] > m) m = an_pico[(t + AN_NT - i) % AN_NT];
    for (int i = 1; i < 6; i++) { L_caja(480 - i * 80, OY + 3, 1, OH - 6, CRA); P_s(P_n(P_s(b, "-"), (uint32_t)i * 10u), " s"); L_txt(483 - i * 80, OY + OH - 15, b, 0, CG); }
    for (uint32_t i = 0; i < 236u && i * AN_TR < n; i++) {
        const uint32_t k = t - i;
        const int h = (int)(an_pico[k % AN_NT] * 27u / m) + 1, x = 474 - 2 * (int)i;
        const int oyendo = oye && k * AN_TR <= o_pos;
        L_caja(x, OY + 32 - h, 2, 2 * h, oye ? oyendo ? CAM : 0x2C6878 : CC);
    }
    if (oye) { const int x = 474 - 2 * (int)(t - o_pos / AN_TR); if (x > 4) L_caja(x, OY + 2, 2, OH - 18, CT); }
    if (n < 16000u) L_centro(0, LW, OY + 24, T("Grabando lo que se recibe...", "Recording the reception..."), 1, CG);
    if (oye) { p = P_s(b, T("OYENDO: hace ", "PLAYING: ")); p = mmss(p, (an_n - o_pos) / 8000u); P_s(p, idioma ? " ago" : ""); L_txt(150, 6, b, 0, CAM); }
    else if (!m) L_txt(150, 6, "", 0, CG);
    Z_pon(2, OY, 476, OH, A_ONDA, 0);
}
static void pinta_tx(void)
{
    char b[48], *p;
    const int emite = voz_estado == VOZ_EMITE;
    L_redonda(2, OY, 476, 122, CP, CF, emite ? CRO : CAM);
    L_redonda(12, OY + 8, 70, 24, emite ? CRO : CAM, emite ? CRO : CAM, emite ? CRO : CAM); L_centro(12, 70, OY + 12, emite ? "TX" : T("PAUSA", "WAIT"), 1, emite ? CT : 0x101010);
    sin_wav(b, tx_i); L_txt(94, OY + 11, b, 1, CT);
    if (repite) { p = P_s(b, T("Vez ", "Time ")); P_n(p, vueltas); L_dcha(320, OY + 14, b, 0, CG); }
    const uint32_t k = voz_n > VOZ_PRE ? voz_n - VOZ_PRE : 0;
    L_redonda(12, OY + 42, 310, 14, CP2, CP, CRA);
    if (emite) { L_caja(14, OY + 44, (int)((uint64_t)306u * (k > p_len ? p_len : k) / p_len), 10, CRO); p = mmss(b, k / 8000u); p = P_s(p, " / "); mmss(p, p_len / 8000u); L_txt(12, OY + 60, b, 0, CG); }
    else if (repite && !tx_quiere) { const uint32_t e = ahora - t_fin, q = repite * 1000u; L_caja(14, OY + 44, (int)(306u * (e > q ? q : e) / q), 10, CAM); p = P_s(b, T("Otra vez en ", "Again in ")); P_s(P_n(p, e > q ? 0 : (q - e + 999u) / 1000u), " s"); L_txt(12, OY + 60, b, 0, CG); }
    else L_txt(12, OY + 60, T("Preparando...", "Getting ready..."), 0, CG);
    Mt_Pinta(12, OY + 84, 310);
    U_fuerte(336, OY + 8, 130, 106, T("PARAR", "STOP"), CRO, A_PARA, 0);
}
void App_Pinta(void)
{
    char b[48], *p;
    L_caja(0, 0, LW, LH, CF);
    L_txt(8, 4, T("FONÍA PRO", "VOICE PRO"), 1, CT);
    p = b;
    const uint32_t hz = dl_hz;
    p = P_n(p, hz / 1000000u); *p++ = '.'; p = P_n(p, hz / 100000u % 10u); p = P_n(p, hz / 10000u % 10u); p = P_n(p, hz / 1000u % 10u); *p++ = ' '; P_s(p, Dl_Nombre());
    L_dcha(474, 4, b, 1, CC);
    if (tx_i >= 0) pinta_tx();
    else {
        pinta_onda();
        const int y = OY + OH + 6;
        U_boton(2, y, 92, 42, "-10 s", CT, A_M10, 0); U_boton(98, y, 92, 42, "-30 s", CT, A_M30, 0);
        if (oye) U_fuerte(194, y, 138, 42, T("PARAR", "STOP"), CAM, A_OIR, 0); else U_boton(194, y, 138, 42, T("OÍR TODO", "PLAY ALL"), CV, A_OIR, 0);
        U_boton(336, y, 142, 42, T("GUARDAR", "SAVE"), CC, A_GUARDA, 0);
    }
    if (!n_me) {
        L_txt(8, 160, T("No hay mensajes de voz.", "There are no voice messages."), 1, CT);
        L_txt(8, 184, T("Pon tus WAV en la carpeta IC-7300\\VOZ de la SD,", "Put your WAV files in the IC-7300\\VOZ folder of the SD card,"), 0, CG);
        L_txt(8, 200, T("o graba una memoria de voz con la radio.", "or record a voice memory with the radio."), 0, CG);
    }
    for (uint32_t i = 0; i < 6u && pag * 6u + i < n_me; i++) {
        const int k = (int)(pag * 6u + i), x = 2 + 160 * (int)(i % 3u), y = 154 + 42 * (int)(i / 3u);
        char t[32], u[32];
        sin_wav(t, k); U_corta(u, t, 142, 1);
        if (k == tx_i) U_fuerte(x, y, 156, 38, u, CRO, A_MEM, k); else U_boton(x, y, 156, 38, u, me[k].radio ? CC : CT, A_MEM, k);
    }
    const uint32_t np = (n_me + 5u) / 6u;
    if (np > 1u) { U_boton(2, 240, 44, 30, "<", CT, A_ANT, 0); U_boton(98, 240, 44, 30, ">", CT, A_SIG, 0); p = P_n(b, pag + 1u); *p++ = '/'; P_n(p, np); L_centro(46, 52, 248, b, 0, CG); }
    p = P_s(b, T("REPETIR: ", "REPEAT: ")); if (cfg.pausa) P_s(P_n(p, cfg.pausa), " s"); else P_s(p, "NO");
    U_boton(146, 240, 138, 30, b, cfg.pausa ? CAM : CT, A_REP, 0);
    P_s(P_n(P_s(b, T("NIVEL ", "LEVEL ")), cfg.nivel), "%"); U_boton(288, 240, 104, 30, b, CT, A_NIV, 0);
    U_boton(396, 240, 82, 30, "MENU", CT, A_MENU, 0);
}

/* ---- lo que se toca ---- */
static char c_ruta[64];
static uint32_t c_seg;
static void guarda(void)
{
    struct ic_clock c;
    char *p = P_s(c_ruta, CLIPS);
    uint32_t n = c_seg * 8000u, a = an_n / AN_TR * AN_TR, d = An_Primera() + AN_TR * 4u;
    if (An_Primera() == 0) d = 0;
    if (oye) { d = o_pos / AN_TR * AN_TR; }              /* oyendo: desde donde se oye */
    else if (a > n && a - n > d) d = a - n;
    ic_dir_make(CLIPS);
    ic_clock(&c);
    *p++ = '\\'; p = P_n(p, c.year < 100u ? c.year + 2000u : c.year); p = P_n2(p, c.month); p = P_n2(p, c.day); *p++ = '-'; p = P_n2(p, c.hour); p = P_n2(p, c.min); p = P_n2(p, c.sec);
    *p++ = '-'; p = P_n(p, dl_hz / 1000u); P_s(p, ".WAV");
    To_Pon(T("GUARDANDO...", "SAVING..."));
    Mr_Ahora(0, LH);
    const int ok = An_Guarda(c_ruta, d, a);
    ic_log_u32("fonia.clip", ok ? (a - d) / 8000u : 0);
    To_Pon(ok ? T("GUARDADO EN IC-7300\\CLIPS", "SAVED IN IC-7300\\CLIPS") : T("LA SD NO DEJA", "SD CARD ERROR"));
}
static void accion(int a, int g)
{
    static char m[120];                                  /* el menu lo lee despues */
    char *p = m;
    static const uint8_t PA[8] = { 0, 3, 4, 5, 7, 10, 12, 15 }, NI[6] = { 25, 50, 75, 100, 150, 200 };
    switch (a) {
    case A_M10: oir_de((oye ? o_pos : an_n) > 80000u ? (oye ? o_pos : an_n) - 80000u : 0); break;
    case A_M30: oir_de((oye ? o_pos : an_n) > 240000u ? (oye ? o_pos : an_n) - 240000u : 0); break;
    case A_OIR: if (oye) calla(); else oir_de(An_Primera()); break;
    case A_GUARDA: if (dur() < 16000u) break; if (oye) guarda(); else Me_Abre(M_CLIP, 340, 30, T("Últimos 10 s|Últimos 30 s|El minuto", "Last 10 s|Last 30 s|The minute")); break;
    case A_MEM: if (tx_i == g) corta(); else if (tx_i < 0) transmite(g); break;
    case A_ANT: pag = pag ? pag - 1u : (n_me + 5u) / 6u - 1u; break;
    case A_SIG: pag = (pag + 1u) % ((n_me + 5u) / 6u); break;
    case A_REP: for (int i = 0; i < 8; i++) { if (i) *p++ = '|'; if (cfg.pausa == PA[i]) *p++ = '*'; if (PA[i]) { p = P_s(P_n(p, PA[i]), " s"); } else p = P_s(p, T("No repetir", "No repeat")); } *p = 0; Me_Abre(M_REP, 150, 10, m); break;
    case A_NIV: for (int i = 0; i < 6; i++) { if (i) *p++ = '|'; if (cfg.nivel == NI[i]) *p++ = '*'; p = P_s(P_n(p, NI[i]), " %"); } *p = 0; Me_Abre(M_NIV, 290, 30, m); break;
    case A_MENU: P_s(P_s(P_s(m, T("Leer otra vez la SD|", "Read the card again|")), idioma ? "Español" : "English"), T("|Ayuda|Cerrar app", "|Help|Close app")); Me_Abre(M_MENU, 290, 80, m); break;
    default: return;
    }
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0, paro;
    int g;
    if (ev == EV_BAJA) {
        a0 = Z_busca(x, y, &g0);
        paro = tx_i >= 0;
        if (paro) corta();                               /* al transmitir, tocar en cualquier sitio lo para */
        return;
    }
    if (ev != EV_SUBE) return;
    if (!paro && a0 == A_ONDA && y < OY + OH + 8) { const uint32_t t = (uint32_t)(476 - x) / 2u * AN_TR; oir_de(an_n > t ? an_n - t : 0); }
    else if (!paro && a0 && Z_busca(x, y, &g) == a0 && g == g0) accion(a0, g0);
    a0 = 0;
}
int App_Quiere(uint32_t k) { if (tx_i >= 0 && k != IC_KEY_EXIT) { corta(); return 0; } return k == IC_KEY_MULTI || k == IC_KEY_MENU; }
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_EXIT && tx_i >= 0) { corta(); return 1; }
    if (k == IC_KEY_EXIT && oye) { calla(); return 1; }
    if (k == IC_KEY_MULTI) { accion(oye ? A_OIR : A_M10, 0); return 1; }
    if (k == IC_KEY_MENU) { accion(A_MENU, 0); return 1; }
    return 0;
}
void App_Mando(int c, int d) { (void)c; (void)d; }
const char *App_Pista(int id, const char *t, uint32_t *c) { (void)id; (void)t; (void)c; return 0; }
void App_Texto(int id, int ok) { (void)id; (void)ok; }
void App_Dialogo(int id, int b) { (void)id; (void)b; }
void App_Menu(int id, int i)
{
    static const uint8_t PA[8] = { 0, 3, 4, 5, 7, 10, 12, 15 }, NI[6] = { 25, 50, 75, 100, 150, 200 };
    if (i < 0) return;
    if (id == M_REP) { cfg.pausa = PA[i]; salva(); }
    if (id == M_NIV) { cfg.nivel = NI[i]; salva(); }
    if (id == M_CLIP) { c_seg = i == 0 ? 10u : i == 1 ? 30u : 60u; guarda(); }
    if (id == M_MENU) { if (i == 0) { busca(); To_Pon(T("LEÍDO", "DONE")); } if (i == 1) { idioma = !idioma; Dat_Guarda(); } if (i == 2) Ma_Ayuda(99); if (i == 3) Mr_Cierra(); }
    mr_cambio = 1;
}
int App_Empieza(void) { pcm = ic_alloc(TOPE_S * 16000u); return pcm && An_Empieza(); }
void App_Abre(void)
{
    int ok = 0;
    const int f = ic_file_open(SET, 0);
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u && cfg.pausa <= 15u && cfg.nivel >= 25u && cfg.nivel <= 200u; ic_file_close(f); }
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; cfg.nivel = 100; }
    tx_i = -1; tx_quiere = repite = tx_era = 0; oye = 0;
    son_vol = 4;
    busca();
    ic_log_u32("fonia.mensajes", n_me);
}
void App_Cierra(void) { corta(); calla(); Voz_Cierra(); }
void App_Para(void) { Voz_Cierra(); }
void App_Paso(void)
{
    static uint32_t u, era;
    Son_Hilo(); Voz_Hilo(); tx_paso();
    if (era && !oye) { son_on = 0; mr_cambio = 1; }
    era = oye;
    if (oye && !Son_Suena()) { const char *const s = Son_Aviso(); static uint32_t v; if (s[0] && ahora - v > 3000u) { v = ahora; To_Pon(s); } }
    if (ahora - u > 250u) { u = ahora; mr_cambio = 1; }
}
