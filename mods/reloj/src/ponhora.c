/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: poner en hora el reloj de la radio con la hora de Internet. Solo cuando se pide, y diciendo antes lo que va a poner.
 * La radio solo admite horas y minutos, y al ponerlos empieza el segundo cero: se espera al cambio de minuto. Primero la hora y luego la fecha */
#include <string.h>
#define MARCO_RADIO
#include "../../comun/marco/marco.h"
#include "../../comun/red.h"
#include "ponhora.h"
int ph_ve;
static uint32_t ut_s, ut_at, pide_at; static int pedido;   /* segundos UTC desde 1970 en el ms ut_at */
static int32_t ph_huso;                                     /* cuartos de hora */
static int ph_huso_v;                                       /* ya se ha elegido o deducido */
enum { P_NADA, P_ESPERA, P_FECHA, P_LEE, P_BIEN, P_MAL };
static volatile uint32_t ph_st; static volatile uint32_t ph_min;      /* el minuto UTC que se ha puesto */
static uint32_t ph_t;
static struct ic_clock pc;
static const char SET[] = "C:\\IC-705\\RELOJ.SET";
static void guarda(void) { const int8_t b[2] = { 'H', (int8_t)ph_huso }; ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, b, 2); ic_file_close(f); } }
static int32_t lee(int *hay) { *hay = 1; int8_t b[2] = { 0, 0 }; const int f = ic_file_open(SET, 0); if (f >= 0) { const int n = ic_file_read(f, b, 2); ic_file_close(f); if (n == 2 && b[0] == 'H' && b[1] >= -48 && b[1] <= 56) return b[1]; } *hay = 0; return 0; }
/* dias desde 1970, y al reves */
static uint32_t dias(uint32_t a, uint32_t m, uint32_t d) { if (m < 3u) { a--; m += 12u; } return 365u * a + a / 4u - a / 100u + a / 400u + (153u * (m - 3u) + 2u) / 5u + d - 719469u; }
static void fecha(uint32_t n, uint32_t *a, uint32_t *m, uint32_t *d)
{
    n += 719468u;
    const uint32_t e = n / 146097u, r = n % 146097u, y = (r - r / 1460u + r / 36524u - r / 146096u) / 365u, q = r - (365u * y + y / 4u - y / 100u), k = (5u * q + 2u) / 153u;
    *d = q - (153u * k + 2u) / 5u + 1u; *m = k < 10u ? k + 3u : k - 9u; *a = y + e * 400u + (*m < 3u);
}
static uint32_t utc(void) { return ut_s ? ut_s + (ahora - ut_at) / 1000u : 0u; }
static uint32_t radio_s(void) { ic_clock(&pc); return pc.year < 1990u || !pc.month || pc.month > 12u || !pc.day || pc.day > 31u || pc.hour > 23u ? 0u : dias(pc.year, pc.month, pc.day) * 86400u + pc.hour * 3600u + pc.min * 60u + pc.sec; }
static void llega(int n, const uint8_t *a)
{
    pedido = 0;
    if (n < 18 || !(a[1] & 4u)) return;
    const uint32_t s = a[8] | (uint32_t)a[9] << 8 | (uint32_t)a[10] << 16 | (uint32_t)a[11] << 24;
    if (a[12] | a[13] | a[14] | a[15] || s < 1735689600u) return;
    ut_s = s; ut_at = ahora;
    if (!ph_huso_v) {                                       /* la que lleva la radio, si no ha perdido la fecha; si no, la ultima que se uso */
        const int32_t d = (int32_t)(radio_s() - s); int hay; const int32_t g = lee(&hay);
        ph_huso_v = 1; ph_huso = g;
        if (d > -44100 && d < 51300 && (!hay || d - g * 900 > 1500 || d - g * 900 < -1500)) {      /* con la guardada no cuadra. Horas enteras, si la radio no se va mas de 20 minutos */
            const int32_t h = (d + (d < 0 ? -1800 : 1800)) / 3600, e = d - h * 3600;
            ph_huso = e < 1200 && e > -1200 ? h * 4 : (d + (d < 0 ? -450 : 450)) / 900;
        }
    }
    mr_cambio = 1;
}
void Ph_Abre(void) { ph_ve = 1; ph_st = P_NADA; ph_huso_v = 0; ut_s = 0; pide_at = 0; pedido = 0; mr_cambio = 1; }
void Ph_Cierra(void) { ph_ve = 0; ph_st = P_NADA; mr_cambio = 1; }
static uint8_t bcd(uint32_t v) { return (uint8_t)(v / 10u << 4 | v % 10u); }
void Ph_Tick(uint32_t t)                                 /* ui.tick */
{
    static uint32_t antes = 99;
    struct ic_clock c;
    if (!ph_ve || !ph_st || ph_st > P_LEE) { antes = 99; return; }
    ic_clock(&c);
    if (ph_st == P_ESPERA) {
        const int cero = c.sec == 0 && antes == 59;
        if (c.sec) antes = c.sec;                        /* con la radio ocupada se insiste mientras dure el segundo cero */
        if (!cero || ic_red_clock(-1) != 3) return;
        const uint32_t m = (utc() + 30u) / 60u, l = (uint32_t)((int32_t)m + ph_huso * 15);
        const uint8_t b[6] = { 0x1A, 5, 0, 0x95, bcd(l / 60u % 24u), bcd(l % 60u) };
        const int r = ic_civ(b, 6, 0, 0);
        if (r == IC_CIV_E_BUSY) return;
        ic_log_u32("reloj.pon", (uint32_t)r);
        antes = 99; ph_min = m; ph_t = t; ph_st = r ? P_MAL : P_FECHA; mr_cambio = 1;
    } else if (ph_st == P_FECHA) {
        uint32_t a, m, d; fecha((uint32_t)((int32_t)ph_min + ph_huso * 15) / 1440u, &a, &m, &d);
        const uint8_t b[8] = { 0x1A, 5, 0, 0x94, bcd(a / 100u), bcd(a % 100u), bcd(m), bcd(d) };
        const int r = ic_civ(b, 8, 0, 0);
        if (r == IC_CIV_E_BUSY && t - ph_t < 5000u) return;
        ic_log_u32("reloj.fecha", (uint32_t)r);
        ph_t = t; ph_st = r ? P_MAL : P_LEE; mr_cambio = 1;
    } else if (t - ph_t > 700u) {                        /* lo que dice la radio despues */
        static const uint8_t q[4] = { 0x1A, 5, 0, 0x95 }; uint8_t x[8] = { 0 };
        const int n = ic_civ(q, 4, x, 8); const uint32_t l = (uint32_t)((int32_t)ph_min + ph_huso * 15);
        if (n == IC_CIV_E_BUSY && t - ph_t < 5000u) return;
        ph_st = n >= 6 && x[4] == bcd(l / 60u % 24u) && x[5] == bcd(l % 60u) ? P_BIEN : P_MAL; mr_cambio = 1;
        ic_log_u32("reloj.puesto", ph_st == P_BIEN);
    }
}
void Ph_Paso(void)
{
    static uint32_t u;
    if (!ph_ve) return;
    if (!pedido && (!pide_at || ahora - pide_at > (ut_s ? 20000u : 1500u)) && red_hay != RED_NO) { pide_at = ahora | 1u; pedido = Red_Orden(0x50, 0, 0, 800, llega); }
    if (utc() != u) { u = utc(); mr_cambio = 1; }
}
static char *dia(char *p, uint32_t a, uint32_t m, uint32_t d) { p = P_n2(p, d); p = P_n2(P_s(p, "-"), m); return P_n(P_s(p, "-"), a); }
void Ph_Pinta(void)
{
    char b[80], *p; uint32_t a, m, d;
    const uint32_t s = utc(), l = (uint32_t)((int32_t)s + ph_huso * 900); const int va = ph_st == P_ESPERA || ph_st == P_FECHA || ph_st == P_LEE;
    L_txt(8, 8, T("PONER EN HORA LA RADIO", "SET THE RADIO CLOCK"), 1, CC);
    L_redonda(4, 34, 472, 78, CP2, CP, CRA);
    L_txt(14, 41, T("SE PONDRÁ", "IT WILL BE SET TO"), 0, CG);
    if (s) { fecha(l / 86400u, &a, &m, &d); dia(b, a, m, d); L_txt(78, 56, b, 2, CV); for (int i = 0; i < 3; i++) { const int x = 270 + i * 50; P_n2(b, i == 0 ? l / 3600u % 24u : i == 1 ? l / 60u % 60u : l % 60u); L_txt(x, 56, b, 2, CV); if (i) { L_caja(x - 11, 63, 4, 4, CV); L_caja(x - 11, 71, 4, 4, CV); } } }
    else L_centro(4, 472, 62, red_hay == RED_NO ? T("Falta el ESP32 con LINCE Web", "The ESP32 with LINCE Web is missing") : T("Esperando la hora de Internet...", "Waiting for Internet time..."), 1, CAM);
    const uint32_t r = radio_s(); p = P_s(b, T("Ahora la radio tiene: ", "The radio now has: ")); if (r) { p = P_s(dia(p, pc.year, pc.month, pc.day), "  "); p = P_n2(p, pc.hour); P_n2(P_s(p, ":"), pc.min); } else P_s(p, "--"); L_centro(4, 472, 92, b, 0, CG);
    L_txt(8, 122, T("TU HORA, RESPECTO A UTC. EN ESPAÑA: +1 EN INVIERNO, +2 EN VERANO", "YOUR TIME, FROM UTC. CHECK SUMMER TIME"), 0, CG);
    { static const char *const N[4] = { "-1 h", "-15 min", "+15 min", "+1 h" }; for (int i = 0; i < 4; i++) U_boton(i < 2 ? 4 + i * 84 : 312 + (i - 2) * 84, 138, 80, 36, N[i], va ? CG : CT, va ? 0 : PH_HUSO, i); }
    { const uint32_t h = (uint32_t)(ph_huso < 0 ? -ph_huso : ph_huso); p = P_s(b, ph_huso < 0 ? "UTC -" : "UTC +"); p = P_n(p, h / 4u); if (h % 4u) P_n2(P_s(p, ":"), h % 4u * 15u); } L_centro(172, 136, 148, b, 1, CT);
    const char *t; uint32_t c = CT;
    if (ph_st == P_ESPERA && ic_red_clock(-1) != 3) t = T("Ajustando los segundos con Internet...", "Getting the seconds from the Internet...");
    else if (ph_st == P_ESPERA) { p = P_s(b, T("Espera al cambio de minuto: ", "Waiting for the next minute: ")); P_s(P_n(p, 60u - pc.sec % 60u), " s"); t = b; c = CAM; }
    else if (va) t = T("Poniendo...", "Setting...");
    else if (ph_st == P_BIEN) { t = T("Hecho. La radio está en hora.", "Done. The radio clock is right."); c = CV; }
    else if (ph_st == P_MAL) { t = T("La radio no lo ha aceptado. Prueba otra vez.", "The radio did not accept it. Try again."); c = CRO; }
    else if (!s) t = "";
    else t = T("Mira que la hora sea la tuya. Luego toca PONER.", "Check that it is your time. Then touch SET.");
    L_centro(0, 480, 190, t, 1, c);
    U_boton(4, 226, 150, 40, va ? T("CANCELAR", "CANCEL") : T("VOLVER", "BACK"), CT, PH_VUELVE, 0);
    if (s && !va) U_fuerte(272, 226, 204, 40, T("PONER", "SET"), CAZ, PH_PON, 0);
}
void Ph_Toca(int a, int g)
{
    static const int8_t D[4] = { -4, -1, 1, 4 };
    if (a == PH_VUELVE) { if (ph_st == P_ESPERA) ph_st = P_NADA; else if (ph_st != P_FECHA && ph_st != P_LEE) Ph_Cierra(); }
    if (a == PH_HUSO && g < 4 && (!ph_st || ph_st > P_LEE)) { const int32_t h = ph_huso + D[g]; if (h >= -48 && h <= 56) { ph_huso = h; ph_huso_v = 1; } ph_st = P_NADA; }
    if (a == PH_PON && ut_s && (!ph_st || ph_st > P_LEE)) { if (!(ic_red_clock(-1) & 1)) Red_Hora(1); guarda(); ph_st = P_ESPERA; }
    mr_cambio = 1;
}
