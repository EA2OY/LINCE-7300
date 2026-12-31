/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: LINCE WEB. Ver y manejar el ESP32 (WiFi, ajustes y mando a distancia). No transmite */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/red.h"
#include "qr.h"
#include "ayuda_txt.h"
const char App_marca[] = "linceweb.listo";
#define LINCE_VERSION "0.9.1"
extern uint32_t sol_hay;
void Sol_Paso(void);
char *Sol_Texto(char *p);
static const char SET[] = "C:\\IC-705\\LINCEWEB.SET";
enum { P_EST, P_WIFI, P_AJ, P_REM };
enum { A_PAG = 1, A_BUSCA, A_RED, A_GUARDADA, A_LISTA, A_MODO, A_CAP, A_CWEB, A_HID, A_SENS, A_DIST, A_HORA, A_REIN, A_NTP, A_REM, A_VERS, A_QR, A_MENU };
enum { TE_CLAVE = 1, TE_CAP, TE_CWEB };
enum { DI_BORRA = 1, DI_REIN, DI_AP };
static struct { uint32_t ver; char ap[64]; } cfg;
static void salva(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }
static int pag, qr_ap;

/* ---- lo que dice el aparato ---- */
static struct { uint8_t hay, modo, fl, ng, ip[4], eth[4], ap[4], sens, dist; int8_t rssi; } es;
static struct { uint8_t hay, puede, usa, tx; } re;
#define N_RED 16
static struct { char n[33]; int8_t rssi; uint8_t canal, clave; } rd[N_RED]; static uint32_t n_rd;
static char gu[8][33]; static uint32_t n_gu;
static uint32_t hace, paso_i, u_est;                     /* hace: 0 nada, 1 buscando redes, 2 leyendolas, 3 leyendo las guardadas */
static Lista li = { .alto = 178 };
static void da_est(int n, const uint8_t *a)
{
    if (n < 19 || a[0]) { if (n == 1 && a[0] == 3u) es.hay = 2; return; }      /* 2: esta, pero su programa es viejo */
    es.hay = 1; es.modo = a[1]; es.fl = a[2]; es.rssi = (int8_t)a[3]; es.ng = a[4]; memcpy(es.ip, a + 5, 4); memcpy(es.eth, a + 9, 4); memcpy(es.ap, a + 13, 4); es.sens = a[17]; es.dist = a[18];
    mr_cambio = 1;
}
static void da_rem(int n, const uint8_t *a) { re.hay = n >= 4 && !a[0] ? 1 : 2; if (re.hay == 1) { re.puede = a[1]; re.usa = a[2]; re.tx = a[3]; } mr_cambio = 1; }
static const char *hecho_t;
static void da_hecho(int n, const uint8_t *a) { To_Pon(n >= 1 && !a[0] ? hecho_t : T("NO LO HA ADMITIDO. PRUEBA OTRA VEZ", "NOT ACCEPTED. TRY AGAIN")); u_est = 0; ic_log_u32("linceweb.orden", n >= 1 ? a[0] : 255u); }
static void nombre(char *d, const uint8_t *a, int n) { if (n > 32) n = 32; for (int i = 0; i < n; i++) d[i] = (char)a[i]; d[n > 0 ? n : 0] = 0; }
static void da_busca(int n, const uint8_t *a) { n_rd = 0; if (n < 2 || a[0]) { hace = 0; To_Pon(T("NO SE PUEDE BUSCAR AHORA", "CANNOT SCAN NOW")); return; } paso_i = 0; n_rd = a[1] < N_RED ? a[1] : N_RED; for (uint32_t i = 0; i < n_rd; i++) rd[i].n[0] = 0; hace = n_rd ? 2 : 3; mr_cambio = 1; }
static void da_red(int n, const uint8_t *a) { if (n >= 4 && !a[0]) { rd[paso_i].rssi = (int8_t)a[1]; rd[paso_i].canal = a[2]; rd[paso_i].clave = a[3]; nombre(rd[paso_i].n, a + 4, n - 4); } if (++paso_i >= n_rd) { paso_i = 0; hace = 3; } mr_cambio = 1; }
static void da_gua(int n, const uint8_t *a) { if (n < 2 || a[0]) { n_gu = paso_i; hace = 0; } else { nombre(gu[paso_i], a + 2, n - 2); if (++paso_i >= a[1] || paso_i >= 8u) { n_gu = paso_i; hace = 0; } } mr_cambio = 1; }
static void pon1(uint32_t op, uint32_t v, const char *t) { const uint8_t d[2] = { (uint8_t)op, (uint8_t)v }; hecho_t = t; if (!Red_Orden(0x66, d, 2, 3000, da_hecho)) To_Pon(T("ESPERA UN MOMENTO", "WAIT A MOMENT")); }
static void pont(uint32_t op, const char *s, const char *t) { uint8_t d[64]; const uint32_t n = (uint32_t)strlen(s); if (n > 63u) return; d[0] = (uint8_t)op; memcpy(d + 1, s, n); hecho_t = t; Red_Orden(0x66, d, n + 1u, 3000, da_hecho); }
static void red_paso(void)
{
    static uint32_t hay, u_rem;
    Red_Paso();
    if (red_hay != hay) { hay = red_hay; if (hay == RED_NO) { es.hay = 0; re.hay = 0; hace = 0; } mr_cambio = 1; }
    if (red_hay == RED_NO) return;
    const uint8_t i = (uint8_t)paso_i;
    if (hace == 2) Red_Orden(0x62, &i, 1, 800, da_red);
    else if (hace == 3) Red_Orden(0x63, &i, 1, 800, da_gua);
    else if (hace == 0 && (!u_est || (int32_t)(ahora - u_est) > 3000)) { if (Red_Orden(0x60, 0, 0, 800, da_est)) u_est = ahora | 1u; }
    else if (hace == 0 && pag == P_REM && (!u_rem || (int32_t)(ahora - u_rem) > 1500)) { if (Red_Orden(0x67, 0, 0, 800, da_rem)) u_rem = ahora | 1u; }
}
/* ---- si hay una version nueva ---- */
static char vers[24]; static int ver_e;                                /* 1 mirando, 2 hay una nueva, 3 al dia, 4 mal */
static uint8_t vb[12000];
static uint32_t cifras(const char *p)                    /* 0.9 y 0.9.1-beta: siempre tres numeros, para que 0.10 sea mas que 0.9.1 */
{
    uint32_t v[3] = { 0, 0, 0 }, i = 0;
    for (; (*p >= '0' && *p <= '9') || *p == '.'; p++) if (*p == '.') { if (++i > 2u) break; } else v[i] = v[i] * 10u + (uint32_t)(*p - '0');
    return v[0] * 10000u + v[1] * 100u + v[2];
}
static void da_ver(int e, uint32_t n)
{
    const char *p; vb[n < sizeof vb ? n : sizeof vb - 1u] = 0; ver_e = 4; mr_cambio = 1;
    if (e != 200 || !(p = Red_Halla((const char *)vb, "\"tag_name\""))) return;
    p += 10; while (*p && *p != '"') p++;
    uint32_t k = 0; for (p++; *p && *p != '"' && k < sizeof vers - 1u; p++) vers[k++] = *p;
    vers[k] = 0;
    const uint32_t a = cifras(vers[0] == 'v' ? vers + 1 : vers), b = cifras(LINCE_VERSION);
    ver_e = a > b ? 2 : 3;
    ic_log_u32("linceweb.version", a);
}

/* ---- pintar ---- */
static char *ip(char *p, const uint8_t *a) { for (int i = 0; i < 4; i++) { if (i) *p++ = '.'; p = P_n(p, a[i]); } return p; }
static int no0(const uint8_t *a) { return a[0] || a[1] || a[2] || a[3]; }
static void luz(int x, int y, int si, const char *t) { L_redonda(x, y + 2, 10, 10, si ? CV : 0x5A2A2A, si ? 0x1F8A48u : 0x3A1C1C, si ? 0x9AF0B8 : 0x7A3A3A); L_txt(x + 15, y, t, 0, si ? CT : CG); }
static void qr(int x, int y, int lado, const char *s)
{
    const int n = Qr_Haz(s), k = n ? lado / (n + 6) : 0;
    L_caja(x, y, lado, lado, 0xFFFFFF);
    if (!k) return;
    const int o = (lado - n * k) / 2;
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) if (qr_m[j][i]) L_caja(x + o + i * k, y + o + j * k, k, k, 0);
}
static void pinta_est(void)
{
    char b[96], *p;
    const uint8_t *const a = no0(es.eth) ? es.eth : es.ip;
    const int con = no0(a) != 0;
    U_dato(4, 36, 222, 40, T("DIRECCIÓN EN TU RED", "ADDRESS ON YOUR NETWORK"), con ? (ip(b, a), b) : T("sin conectar", "not connected"), con ? CC : CG, 0, 0);
    if (es.fl & 1u) { char c[20]; p = P_s(c, "-"); P_s(P_n(p, (uint32_t)-(int)es.rssi), " dBm"); U_dato(230, 36, 88, 40, T("SEÑAL WIFI", "WIFI SIGNAL"), c, es.rssi > -65 ? CV : es.rssi > -78 ? CAM : CRO, 0, 0); } else U_dato(230, 36, 88, 40, T("SEÑAL WIFI", "WIFI SIGNAL"), "--", CG, 0, 0);
    ip(b, es.ap); U_dato(4, 80, 222, 40, T("SU RED: LINCE-7300-AP", "ITS NETWORK: LINCE-7300-AP"), es.fl & 2u ? b : T("apagada", "off"), es.fl & 2u ? CC : CG, 0, 0);
    U_dato(230, 80, 88, 40, "LINCE", ver_e == 2 ? vers : LINCE_VERSION, ver_e == 2 ? CAM : CT, A_VERS, 0);
    luz(8, 130, es.fl & 1u, "WiFi"); luz(86, 130, es.fl & 4u, "Ethernet"); luz(184, 130, es.fl & 8u, "Internet");
    luz(8, 152, es.fl & 0x10u, "Audio"); luz(86, 152, es.fl & 0x20u, T("Teclado", "Keyboard")); { const int k = ic_red_clock(-1); luz(184, 152, k == 3, k & 1 ? T("Hora de Internet", "Internet time") : T("Hora: apagada", "Time: off")); }
    if (sol_hay) { Sol_Texto(b); L_txt(8, 178, T("Sol y geomagnetismo:", "Sun and geomagnetism:"), 0, CG); L_txt(8, 194, b, 1, CC); }
    U_boton(4, 226, 154, 42, ver_e == 1 ? T("MIRANDO...", "CHECKING...") : ver_e == 2 ? T("HAY UNA NUEVA", "NEW VERSION") : ver_e == 3 ? T("ESTÁ AL DÍA", "UP TO DATE") : T("¿HAY VERSIÓN NUEVA?", "NEW VERSION?"), ver_e == 2 ? CAM : CT, A_VERS, 0);
    U_boton(162, 226, 156, 42, qr_ap ? T("QR DE LA WEB", "QR OF THE WEB") : T("QR DE SU WIFI", "QR OF ITS WIFI"), CT, A_QR, 0);
    if (qr_ap) { p = P_s(b, "WIFI:T:WPA;S:LINCE-7300-AP;P:"); for (const char *s = cfg.ap; *s && p < b + 88; s++) { if (*s == ';' || *s == ',' || *s == ':' || *s == '\\' || *s == '"') *p++ = '\\'; *p++ = *s; } P_s(p, ";;"); }
    else { p = P_s(b, "http://"); p = ip(p, con ? a : es.ap); P_s(p, "/"); }
    qr(324, 36, 152, b); Z_pon(324, 36, 152, 152, A_QR, 0);
    if (qr_ap) { L_centro(324, 152, 194, T("Une aquí el móvil", "Join its WiFi"), 0, CT); L_centro(324, 152, 210, T("con la cámara", "with the camera"), 0, CG); }
    else { L_centro(324, 152, 194, T("Ábrelo con el móvil", "Open it on the phone"), 0, CT); L_centro(324, 152, 210, b + 7, 0, CC); }
    U_boton(324, 226, 152, 42, "MENU", CT, A_MENU, 0);
}
static void pinta_wifi(void)
{
    char b[48], *p;
    ly0 = 36; ly1 = 214;
    const uint32_t N = n_gu + n_rd;
    li.total = (int)N * 30; Li_Lim(&li);
    for (uint32_t i = 0; i < N; i++) {
        const int y = 36 + (int)i * 30 - li.pos / 16;
        if (y < 6 || y > 214) continue;
        if (i & 1u) L_caja(0, y, 474, 30, 0x10161D);
        if (i < n_gu) { L_txt(10, y + 7, gu[i], 1, CV); L_dcha(464, y + 9, T("guardada. Toca para borrarla", "saved. Touch to delete"), 0, CG); }
        else { const uint32_t k = i - n_gu; L_txt(10, y + 7, rd[k].n[0] ? rd[k].n : T("(oculta)", "(hidden)"), 1, CT); for (int j = 0; j < 4; j++) L_caja(290 + j * 8, y + 19 - j * 4, 6, 4 + j * 4, rd[k].rssi > -85 + j * 10 ? CV : CRA);
            p = P_s(b, T("canal ", "ch ")); p = P_n(p, rd[k].canal); P_s(p, rd[k].clave ? T("  con clave", "  key") : T("  libre", "  open")); L_dcha(464, y + 9, b, 0, CG); }
    }
    Li_Barra(&li, 476, 36, 178); Z_pon(0, 36, 480, 178, A_LISTA, 0);
    ly0 = 0; ly1 = LH;
    if (!N) L_centro(0, 480, 112, hace ? T("Un momento...", "One moment...") : T("Toca BUSCAR REDES", "Touch SCAN"), 1, CT);
    L_caja(0, 214, LW, 58, CF);
    U_fuerte(4, 222, 232, 44, hace ? T("BUSCANDO...", "SCANNING...") : T("BUSCAR REDES", "SCAN"), CAZ, A_BUSCA, 0);
    p = P_n(b, n_rd); P_s(p, T(" redes a la vista", " networks in range")); L_txt(250, 228, b, 0, CG); L_txt(250, 246, T("Toca una para conectarla", "Touch one to connect it"), 0, CG);
}
static void pinta_aj(void)
{
    static const char *const M[4][2] = { { "APAGADA", "OFF" }, { "TU RED", "YOUR NETWORK" }, { "SOLO LA SUYA", "ITS OWN ONLY" }, { "LAS DOS", "BOTH" } };
    char b[8];
    L_txt(8, 38, "WIFI", 0, CG);
    for (int i = 0; i < 4; i++) { const char *t = M[i][idioma]; if (es.modo == i) U_fuerte(4 + i * 119, 54, 115, 34, t, CAZ, A_MODO, i); else U_boton(4 + i * 119, 54, 115, 34, t, CT, A_MODO, i); }
    U_dato(4, 94, 234, 40, T("CLAVE DE SU WIFI", "KEY OF ITS WIFI"), T("cambiar", "change"), CT, A_CAP, 0); U_dato(242, 94, 234, 40, T("CLAVE DE LA PÁGINA WEB", "KEY OF THE WEB PAGE"), T("cambiar", "change"), CT, A_CWEB, 0);
    U_dato(4, 138, 154, 40, T("TECLADO Y RATÓN", "KEYBOARD AND MOUSE"), es.fl & 0x20u ? T("SÍ", "ON") : "NO", es.fl & 0x20u ? CV : CG, A_HID, 0);
    P_n(b, es.sens); U_dato(163, 138, 154, 40, T("VELOCIDAD DEL RATÓN", "MOUSE SPEED"), b, CT, A_SENS, 0);
    U_dato(322, 138, 154, 40, T("LETRAS DEL TECLADO", "KEYBOARD LAYOUT"), es.dist ? T("INGLÉS", "ENGLISH") : T("ESPAÑOL", "SPANISH"), CT, A_DIST, 0);
    const int k = ic_red_clock(-1);
    U_dato(4, 182, 313, 40, T("HORA DE INTERNET EN LAS APPS", "INTERNET TIME IN THE APPS"), !(k & 1) ? "NO" : k == 3 ? T("SÍ, en hora", "ON, in time") : T("SÍ, esperando", "ON, waiting"), k == 3 ? CV : k & 1 ? CAM : CG, A_HORA, 0);
    U_boton(4, 228, 234, 40, T("PONER EN HORA AHORA", "SET THE TIME NOW"), CT, A_NTP, 0); U_boton(242, 228, 234, 40, T("REINICIAR EL ESP32", "RESTART THE ESP32"), CAM, A_REIN, 0);
}
static void pinta_rem(void)
{
    static const char *const N[3] = { "RIGCTLD", "CI-V", "ICOM LAN" }, *const Q[3][2] = { { "TCP 4532: Hamlib, WSJT-X, N1MM", "TCP 4532: Hamlib, WSJT-X, N1MM" }, { "TCP 4533: CI-V tal cual", "TCP 4533: raw CI-V" }, { "UDP 50001 y 50002: SDR-Control, wfview", "UDP 50001 and 50002: SDR-Control, wfview" } };
    if (re.hay != 1) { L_centro(0, 480, 120, re.hay ? T("El programa del ESP32 no lo tiene. Actualízalo", "The ESP32 firmware does not have it. Update it") : T("Un momento...", "One moment..."), 1, CT); return; }
    for (int i = 0; i < 3; i++) {
        const int y = 40 + i * 54, si = re.puede >> i & 1, usa = re.usa >> i & 1;
        L_redonda(4, y, 472, 50, CP2, CP, CRA);
        L_txt(14, y + 8, N[i], 1, si ? CT : CG); L_txt(14, y + 29, Q[i][idioma], 0, CG);
        luz(300, y + 17, usa, usa ? T("en uso", "in use") : T("nadie", "nobody"));
        if (si) U_fuerte(386, y + 7, 80, 36, T("SÍ", "ON"), 0x2A8A50, A_REM, i); else U_boton(386, y + 7, 80, 36, "NO", CG, A_REM, i);
    }
    L_redonda(4, 206, 472, 62, re.tx ? 0x7A2020 : 0x174A2C, re.tx ? 0x5A1616 : 0x103A22, re.tx ? CRO : CV);
    L_centro(4, 472, 216, re.tx ? T("DESDE FUERA SE PUEDE TRANSMITIR", "REMOTE TRANSMISSION IS ALLOWED") : T("DESDE FUERA NO SE PUEDE TRANSMITIR", "REMOTE TRANSMISSION IS NOT ALLOWED"), 1, 0xFFFFFF);
    L_centro(4, 472, 242, T("Se cambia en la página web del ESP32", "Change it on the web page of the ESP32"), 0, 0xD8E0E8);
}
void App_Pinta(void)
{
    static const char *const N[4][2] = { { "ESTADO", "STATUS" }, { "WIFI", "WIFI" }, { "AJUSTES", "SETTINGS" }, { "REMOTO", "REMOTE" } };
    L_caja(0, 0, LW, LH, CF); L_caja(0, 0, LW, 32, CP);
    if (red_hay == RED_NO || !es.hay || es.hay == 2) {
        const int v = red_hay != RED_NO && es.hay == 2;
        L_txt(10, 8, "LINCE WEB", 1, CT); U_boton(400, 3, 78, 26, "MENU", CT, A_MENU, 0);
        L_centro(0, 480, 66, v ? T("El ESP32 tiene un programa antiguo", "The ESP32 has old firmware") : red_hay == RED_NO ? T("No encuentro el ESP32", "ESP32 not found") : T("Un momento...", "One moment..."), 1, CAM);
        static const char *const Q[5][2] = { { "1. Conéctalo a la toma REMOTE o por USB, y dale corriente.", "1. Connect it to the REMOTE socket or by USB, and power it." }, { "2. En ARCHIVOS, MENU, abre los puertos de LINCE-BUS.", "2. In FILES, MENU, open the LINCE-BUS ports." },
            { "3. Dirección CI-V de la radio: la de fábrica, 94h.", "3. CI-V address of the radio: the factory one, 94h." }, { "Todo lo demás de LINCE funciona igual sin él.", "The rest of LINCE works the same without it." }, { "Programa y montaje: github.com/EA2OY/Lince-Web", "Firmware and wiring: github.com/EA2OY/Lince-Web" } };
        if (red_hay == RED_NO) for (int i = 0; i < 5; i++) L_txt(50, 104 + i * 24, Q[i][idioma], 0, i < 3 ? CT : CG);
        return;
    }
    for (int i = 0; i < 4; i++) if (pag == i) U_fuerte(2 + i * 120, 2, 116, 27, N[i][idioma], CAZ, A_PAG, i); else U_boton(2 + i * 120, 2, 116, 27, N[i][idioma], CG, A_PAG, i);
    if (pag == P_EST) pinta_est(); else if (pag == P_WIFI) pinta_wifi(); else if (pag == P_AJ) pinta_aj(); else pinta_rem();
}

/* ---- lo que se toca ---- */
static char texto[361]; static uint32_t cual, op_modo;
static void busca(void) { if (Red_Orden(0x61, 0, 0, 9000, da_busca)) { hace = 1; n_rd = 0; li.pos = li.vel = 0; mr_cambio = 1; } }
static void fila(int y)
{
    if (pag == P_WIFI) {
        const uint32_t i = (uint32_t)(y - 36 + li.pos / 16) / 30u; static char t[80];
        if (hace || i >= n_gu + n_rd) return;
        cual = i;
        if (i < n_gu) { P_s(P_s(P_s(t, T("¿BORRAR ", "DELETE ")), gu[i]), "?"); Di_Abre(DI_BORRA, t, T("El ESP32 dejará de conectarse a esa red.", "The ESP32 will no longer join that network."), "NO", T("BORRAR", "DELETE"), 0, 1); return; }
        cual = i - n_gu; texto[0] = 0;
        if (rd[cual].clave) { P_s(P_s(t, T("CLAVE DE ", "KEY OF ")), rd[cual].n); Te_Abre(TE_CLAVE, t, texto, 63); } else App_Texto(TE_CLAVE, 1);
    }
}
static void menu(void) { static char m[100]; P_s(P_s(m, idioma ? "Español" : "English"), T("|Ayuda|Cerrar app", "|Help|Close app")); Me_Abre(1, 300, 90, m); }
static void accion(int a, int g)
{
    mr_cambio = 1;
    switch (a) {
    case A_PAG: pag = g; li.pos = li.vel = 0; if (g == P_WIFI && !n_rd && !n_gu && !hace) busca(); if (g == P_REM) re.hay = 0; break;
    case A_QR: qr_ap = !qr_ap; break;
    case A_MENU: menu(); break;
    case A_VERS: if (ver_e == 1) break; if (red_hay == RED_BIEN && Red_Pide("https://api.github.com/repos/EA2OY/LINCE-7300/releases?per_page=1", 0, vb, sizeof vb - 1u, da_ver)) ver_e = 1; else To_Pon(T("AHORA NO SE PUEDE MIRAR", "CANNOT CHECK NOW")); break;
    case A_BUSCA: if (!hace) busca(); break;
    case A_MODO: op_modo = (uint32_t)g; if ((g == 0 || g == 1) && (es.fl & 3u)) Di_Abre(DI_AP, T("¿CAMBIAR LA WIFI?", "CHANGE THE WIFI?"), g ? T("Se apaga la WiFi propia del ESP32. Si tu red falla, solo se podrá cambiar desde aquí.", "The own WiFi of the ESP32 goes off. If your network fails, you can only change it from here.") : T("Sin WiFi solo queda el cable de red. Se vuelve a encender desde aquí.", "Without WiFi only the network cable is left. You can turn it on again from here."), "NO", T("CAMBIAR", "CHANGE"), 0, 0); else pon1(0, op_modo, T("HECHO", "DONE")); break;
    case A_CAP: texto[0] = 0; Te_Abre(TE_CAP, T("CLAVE DE SU WIFI: 8 O MÁS", "KEY OF ITS WIFI: 8 OR MORE"), texto, 62); break;
    case A_CWEB: texto[0] = 0; Te_Abre(TE_CWEB, T("CLAVE DE LA WEB: 4 O MÁS", "KEY OF THE WEB: 4 OR MORE"), texto, 62); break;
    case A_HID: pon1(2, !(es.fl & 0x20u), T("HECHO", "DONE")); break;
    case A_SENS: pon1(3, es.sens % 4u + 1u, T("HECHO", "DONE")); break;
    case A_DIST: pon1(4, !es.dist, T("HECHO", "DONE")); break;
    case A_HORA: Red_Hora(!(ic_red_clock(-1) & 1)); break;
    case A_NTP: Red_Hora(0); Red_Hora(1); To_Pon(T("PIDIENDO LA HORA", "ASKING FOR THE TIME")); break;
    case A_REIN: Di_Abre(DI_REIN, T("¿REINICIAR EL ESP32?", "RESTART THE ESP32?"), T("Se cortan un momento la web, el teclado y las conexiones.", "The web page, the keyboard and the connections stop for a moment."), "NO", T("REINICIAR", "RESTART"), 0, 0); break;
    case A_REM: pon1(7, re.puede ^ 1u << g, T("HECHO", "DONE")); re.puede ^= (uint8_t)(1u << g); break;
    default: break;
    }
}
void App_Toque(int x, int y, int ev)
{
    static int a0, g0;
    int g;
    if (ev == EV_BAJA) a0 = Z_busca(x, y, &g0);
    if (a0 == A_LISTA) {
        const int m = Li_Toque(&li, y, ev);
        if (ev == EV_SUBE) { a0 = 0; if (!m) fila(y); }
        return;
    }
    if (ev == EV_SUBE) { if (a0 && Z_busca(x, y, &g) == a0 && g == g0) accion(a0, g0); a0 = 0; }
}
int App_Quiere(uint32_t k) { return k == IC_KEY_MENU; }
int App_Tecla(uint32_t k) { if (k == IC_KEY_MENU) { menu(); return 1; } return 0; }
void App_Mando(int c, int d) { if (c == MA_MULTI && pag == P_WIFI) { li.pos += d * 30 * 16; Li_Lim(&li); mr_cambio = 1; } }
const char *App_Pista(int id, const char *t, uint32_t *c) { (void)id; (void)t; (void)c; return 0; }
void App_Texto(int id, int ok)
{
    const uint32_t n = (uint32_t)strlen(texto);
    if (!ok) return;
    if (id == TE_CLAVE) {
        uint8_t d[64]; const uint32_t l = (uint32_t)strlen(rd[cual].n);
        if (rd[cual].clave && n < 8u) { To_Pon(T("LA CLAVE TIENE 8 LETRAS O MÁS", "THE KEY HAS 8 CHARACTERS OR MORE")); return; }
        if (1u + l + n > 64u) { To_Pon(T("NOMBRE Y CLAVE NO CABEN. PONLOS EN LA WEB", "NAME AND KEY DO NOT FIT. USE THE WEB PAGE")); return; }
        d[0] = (uint8_t)l; memcpy(d + 1, rd[cual].n, l); memcpy(d + 1 + l, texto, n);
        hecho_t = T("GUARDADA. SE CONECTA EN UN MOMENTO", "SAVED. IT CONNECTS IN A MOMENT"); Red_Orden(0x64, d, 1u + l + n, 3000, da_hecho); paso_i = 0; hace = 3; memset(texto, 0, 64);
    }
    if (id == TE_CAP) { if (n < 8u) { To_Pon(T("PON 8 LETRAS O MÁS", "USE 8 CHARACTERS OR MORE")); return; } strcpy(cfg.ap, texto); salva(); pont(1, texto, T("HECHO", "DONE")); }
    if (id == TE_CWEB) { if (n < 4u) { To_Pon(T("PON 4 LETRAS O MÁS", "USE 4 CHARACTERS OR MORE")); return; } pont(5, texto, T("HECHO", "DONE")); }
}
void App_Dialogo(int id, int b)
{
    if (b != 1) return;
    if (id == DI_BORRA) { const uint8_t i = (uint8_t)cual; hecho_t = T("BORRADA", "DELETED"); if (Red_Orden(0x65, &i, 1, 3000, da_hecho)) { n_gu = 0; paso_i = 0; hace = 3; } }
    if (id == DI_REIN) pon1(6, 1, T("REINICIANDO", "RESTARTING"));
    if (id == DI_AP) pon1(0, op_modo, T("HECHO", "DONE"));
}
void App_Menu(int id, int i) { (void)id; if (i == 0) { idioma = !idioma; Dat_Guarda(); } if (i == 1) Ma_Ayuda(99); if (i == 2) Mr_Cierra(); mr_cambio = 1; }
void App_Tick(uint32_t t, int a) { (void)t; (void)a; }
int App_Empieza(void) { return 1; }
void App_Abre(void)
{
    int ok = 0; const int f = ic_file_open(SET, 0);
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u; ic_file_close(f); }
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; strcpy(cfg.ap, "12345678"); }
    cfg.ap[63] = 0;
    memset(&es, 0, sizeof es); memset(&re, 0, sizeof re); pag = P_EST; hace = 0; ver_e = 0; n_rd = n_gu = 0; u_est = 0; qr_ap = 0;
    Red_Empieza();
}
void App_Cierra(void) { Red_Fuera(); }
void App_Para(void) { }
void App_Paso(void)
{
    static uint32_t u;
    red_paso(); Li_Paso(&li);
    if (red_hay == RED_BIEN && pag == P_EST) Sol_Paso();
    if (ahora - u > 500u) { u = ahora; mr_cambio = 1; }
}
