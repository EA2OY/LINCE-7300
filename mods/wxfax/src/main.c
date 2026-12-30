/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: WXFAX, receptor de mapas del tiempo. El decodificador es el de FENIX (imagen/src/wefax.c). */
#include <string.h>
#include <math.h>
#include "../../comun/marco/marco.h"
#include "../../imagen/src/wefax.h"
#include "horas.h"
#include "ayuda_txt.h"
const char App_marca[] = "wxfax.listo";
#define N_HO (sizeof HO / sizeof *HO)
#define GW 453u                                          /* bytes por fila de la copia: 905 puntos de 16 grises */
#define GP 905
#define RING 32768u
#define BLOCK 256u
enum { P_VER, P_EMI, P_HOR, P_MAPAS, P_AJ };
enum { A_EMI = 1, A_HOR, A_MANDO, A_MAPAS, A_AJ, A_ZOOM, A_CENTRA, A_ATRAS, A_FILA, A_FREC, A_AYUDA, A_IDIOMA, A_CIERRA, A_BORRA, A_TODAS };
static volatile uint32_t pag;

/* ---- emisoras. Frecuencias asignadas en unidades de 100 Hz; el dial va 1,9 kHz por debajo ---- */
typedef struct { const char *ind, *es, *en; uint8_t zona, hor; uint32_t f[6]; const char *nota_es, *nota_en; } Emi;
static const Emi EM[] = {
    { "DWD", "Hamburgo", "Hamburg", 0, 0, { 38550, 78800, 138825 }, "Atlántico Norte y Europa", "North Atlantic and Europe" },
    { "GYA", "Northwood", "Northwood", 0, 1, { 26185, 46100, 80400, 110865 }, "2618: 22-05 h. 11086: 06-20 h", "2618: 22-05 h. 11086: 06-20 h" },
    { "SVJ4", "Atenas", "Athens", 0, 2, { 44829, 81069 }, "Mediterráneo. De 08:45 a 11:00", "Mediterranean. 08:45 to 11:00" },
    { "RBW", "Múrmansk", "Murmansk", 0, 3, { 53360, 64455, 79088, 101300 }, "Ártico. Datos antiguos", "Arctic. Old data" },
    { "NMF", "Boston", "Boston", 1, 4, { 42350, 63405, 91100, 127500 }, "4235: noche. 12750: 14-22:39 h", "4235: night. 12750: 14-22:39 h" },
    { "NMG", "Nueva Orleans", "New Orleans", 1, 5, { 43179, 85039, 127899, 171464 }, "17146: 12-20:45 h", "17146: 12-20:45 h" },
    { "NMC", "Point Reyes", "Point Reyes", 1, 6, { 43460, 86820, 127860, 171512, 225270 }, "4346: 01:40-16 h. 22527: 18:40-24 h", "4346: 01:40-16 h. 22527: 18:40-24 h" },
    { "NOJ", "Kodiak, Alaska", "Kodiak, Alaska", 1, 7, { 20540, 42980, 84590, 124125 }, "Pacífico Norte y Bering", "North Pacific and Bering Sea" },
    { "VCO", "Sydney, Canadá", "Sydney, Canada", 1, 255, { 44160, 69151 }, "Hielos. 6915: 11-17:41. 4416: 22-23:31", "Ice. 6915: 11-17:41. 4416: 22-23:31" },
    { "CBV", "Valparaíso", "Valparaiso", 1, 12, { 42280, 86770, 171464 }, "Pacífico Sur", "South Pacific" },
    { "CBM", "Magallanes", "Magallanes", 1, 255, { 43220, 86960 }, "Sur de Chile", "South of Chile" },
    { "KVM70", "Honolulú", "Honolulu", 2, 8, { 99825, 110900, 161350 }, "9982: 05-16 h. 16135: 17-04 h", "9982: 05-16 h. 16135: 17-04 h" },
    { "VMC", "Charleville", "Charleville", 2, 11, { 26280, 51000, 110300, 139200, 204690 }, "2628: 09-19 h. 20469: 19-09 h", "2628: 09-19 h. 20469: 19-09 h" },
    { "VMW", "Wiluna", "Wiluna", 2, 11, { 57550, 75350, 105550, 156150, 180600 }, "5755: 11-21 h. 18060: 21-11 h", "5755: 11-21 h. 18060: 21-11 h" },
    { "JMH", "Tokio", "Tokyo", 3, 9, { 36225, 77950, 139885 }, "Japón y Pacífico Oeste", "Japan and West Pacific" },
    { "HLL2", "Seúl", "Seoul", 3, 10, { 35850, 58575, 74335, 91650, 135700 }, "3585: 12-24 h. 13570: 00-12 h", "3585: 12-24 h. 13570: 00-12 h" },
    { "XSQ", "Cantón", "Guangzhou", 3, 255, { 41998, 84125, 126293, 168263 }, "Mar de China", "China Sea" },
    { "HSW64", "Bangkok", "Bangkok", 3, 255, { 73950 }, "Golfo de Tailandia", "Gulf of Thailand" },
};
#define N_EM (sizeof EM / sizeof *EM)
static const char *const ZO[4][2] = { { "EUROPA", "EUROPE" }, { "AMÉRICA", "AMERICAS" }, { "PACÍFICO", "PACIFIC" }, { "ASIA", "ASIA" } };
static const char *const QUE[16][2] = { { "Análisis", "Analysis" }, { "Presión", "Pressure" }, { "Olas", "Waves" }, { "Viento", "Wind" }, { "Altura, 500 hPa", "Upper air, 500 hPa" }, { "Altura, 850 hPa", "Upper air, 850 hPa" }, { "Hielos", "Ice" },
    { "Mar: temperatura", "Sea temperature" }, { "Ciclones", "Tropical cyclones" }, { "Lluvia", "Rain" }, { "Avisos", "Warnings" }, { "Frentes del mar", "Ocean fronts" }, { "Horarios y textos", "Schedule and texts" }, { "Repetición", "Repeat" }, { "Satélite", "Satellite" }, { "Otros", "Other" } };
static int frecs(const Emi *e) { int n = 0; while (n < 6 && e->f[n]) n++; return n; }

/* ---- ajustes ---- */
#define N_MAR 32u
static struct { uint32_t ver; uint8_t emi, fr[24], lpm, guarda, inv, cont; uint32_t mar[N_MAR]; } cfg;      /* mar: emisora << 16 | hora */
static const char SET[] = "C:\\IC-705\\WXFAX.SET";
static void guarda_cfg(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }
static void lee_cfg(void)
{
    const int f = ic_file_open(SET, 0);
    int ok = 0;
    if (f >= 0) { ok = ic_file_read(f, &cfg, sizeof cfg) == (int)sizeof cfg && cfg.ver == 1u && cfg.emi < N_EM && cfg.lpm < 3u && cfg.cont < 3u; ic_file_close(f); }
    if (ok) for (uint32_t i = 0; i < N_EM; i++) ok &= cfg.fr[i] < frecs(&EM[i]);
    if (!ok) { memset(&cfg, 0, sizeof cfg); cfg.ver = 1; cfg.guarda = 1; for (uint32_t i = 0; i < N_EM; i++) cfg.fr[i] = frecs(&EM[i]) > 2 ? 1 : 0; }
}
static const uint8_t LPM[3] = { 120, 90, 60 };
static int marcado(uint32_t e, uint32_t hm) { for (uint32_t i = 0; i < N_MAR; i++) if (cfg.mar[i] == ((e + 1u) << 16 | hm)) return (int)i; return -1; }

/* ---- la hora ---- */
static int utc_min;                                      /* minutos del dia, UTC */
static uint32_t utc_s;
static void hora(void)
{
    struct ic_clock c;
    ic_clock(&c);
    int h = ((int)c.hour - (int)mi_utc) % 24;
    if (h < 0) h += 24;
    utc_min = h * 60 + c.min; utc_s = c.sec;
}

/* ---- la copia del mapa y el archivo ---- */
static char visto[48];                                   /* el archivo que se mira, o "" */
static int sigue = 1;
static uint8_t *copia, *tar;                             /* tar: lo que espera para la SD */
#define TAR 32768u
static uint32_t gh, g_n;                                 /* filas que caben y filas que hay */
static uint16_t *ac;                                     /* dos lineas en una */
static uint32_t ac_n, tar_n, f_rows, saved, sd_mal, n_nud;
static int fh = -1, gira_;                               /* gira_: lo que se ha centrado, en puntos de la copia */
static struct { uint32_t fila; int g; } nud[24];
static char f_nom[48];
static int leyendo;                                      /* las lineas vienen de un archivo, no de la radio */
static void le32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> 8 * i); }
static void cabeza(uint8_t h[54], uint32_t filas)
{
    memset(h, 0, 54);
    h[0] = 'B'; h[1] = 'M'; le32(h + 2, 1078u + 1812u * filas); le32(h + 10, 1078); le32(h + 14, 40); le32(h + 18, WEFAX_WIDTH); le32(h + 22, 0u - filas);
    h[26] = 1; h[28] = 8; le32(h + 34, 1812u * filas); le32(h + 38, 3780); le32(h + 42, 3780); le32(h + 46, 256);
}
static void f_mal(void) { if (fh >= 0) ic_file_close(fh); fh = -1; sd_mal = 1; mr_cambio = 1; ic_log("wxfax.sd_error"); }
static void tar_va(void) { if (tar_n && fh >= 0 && ic_file_write(fh, tar, tar_n) != (int)tar_n) f_mal(); tar_n = 0; }
static void tar_pon(const uint8_t *p, uint32_t n) { if (tar_n + n > TAR) tar_va(); memcpy(tar + tar_n, p, n); tar_n += n; }
static void empieza_mapa(void)
{
    struct ic_clock t;
    uint8_t h[54];
    char *p;
    visto[0] = 0; sigue = 1;
    memset(copia, 0xFF, gh * GW);
    g_n = ac_n = tar_n = f_rows = n_nud = 0; gira_ = 0; sd_mal = 0;
    memset(ac, 0, GP * 2u);
    if (!cfg.guarda) return;
    ic_clock(&t);
    p = P_n(P_s(f_nom, "C:\\IC-705\\FAX_"), t.year); p = P_n2(P_n2(p, t.month), t.day); *p++ = '_'; p = P_n2(P_n2(P_n2(p, t.hour), t.min), t.sec); P_s(p, ".BMP");
    fh = ic_file_open(f_nom, 1);
    if (fh < 0) { f_mal(); return; }
    cabeza(h, 1); tar_pon(h, 54);
    for (uint32_t i = 0; i < 256u; i++) { const uint8_t c[4] = { (uint8_t)i, (uint8_t)i, (uint8_t)i, 0 }; tar_pon(c, 4); }
}
static void al_indice(void)                              /* la misma lista que usa SSTV / FAX: IMAGENES.TXT */
{
    char l[80], *p = P_s(l, f_nom + 10);
    const uint32_t hz = ic_frequency_hz();
    *p++ = ' '; p = P_n(p, hz / 1000u); *p++ = '.'; p = P_n(p, hz / 100u % 10u); p = P_s(p, " FAX "); p = P_n(p, LPM[cfg.lpm]); P_s(p, "\r\n");
    int f = ic_file_open("C:\\IC-705\\IMAGENES.TXT", 2);
    if (f < 0) f = ic_file_open("C:\\IC-705\\IMAGENES.TXT", 1);
    if (f >= 0) { ic_file_write(f, l, (uint32_t)strlen(l)); ic_file_close(f); }
}
static void lee_todo(int f, uint8_t *b, uint32_t n) { while (n) { const int k = ic_file_read(f, b, n); if (k <= 0) { memset(b, 255, n); return; } b += k; n -= (uint32_t)k; } }
static int endereza(void)                                /* otro archivo, con cada fila girada lo que faltaba cuando se escribio. El de antes no se borra hasta el final */
{
    static const char TMP[] = "C:\\IC-705\\FAXGIRO.TMP";
    static uint8_t li[WEFAX_WIDTH];
    const uint32_t POR = TAR / 1812u;
    ic_file_delete(TMP);
    if (ic_file_rename(f_nom, TMP)) return 0;
    const int de = ic_file_open(TMP, 0), a = ic_file_open(f_nom, 1);
    int ok = de >= 0 && a >= 0;
    if (ok) { lee_todo(de, tar, 1078); cabeza(tar, f_rows); ok = ic_file_write(a, tar, 1078) == 1078; }
    for (uint32_t y = 0, k = 0; ok && y < f_rows; y += POR) {
        const uint32_t n = f_rows - y < POR ? f_rows - y : POR;
        lee_todo(de, tar, n * 1812u);
        for (uint32_t i = 0; i < n; i++) {
            while (k < n_nud && nud[k].fila <= y + i) k++;
            int g = (gira_ - (k ? nud[k - 1u].g : 0)) * 2 % (int)WEFAX_WIDTH;
            if (g < 0) g += WEFAX_WIDTH;
            if (!g) continue;
            uint8_t *q = tar + i * 1812u;                /* el mapa va hacia la izquierda g puntos */
            memcpy(li, q, WEFAX_WIDTH);
            memcpy(q, li + g, WEFAX_WIDTH - (uint32_t)g); memcpy(q + WEFAX_WIDTH - g, li, (uint32_t)g);
        }
        ok = ic_file_write(a, tar, n * 1812u) == (int)(n * 1812u);
    }
    if (de >= 0) ic_file_close(de);
    if (a >= 0) ic_file_close(a);
    if (ok) { ic_file_delete(TMP); return 1; }
    ic_file_delete(f_nom); ic_file_rename(TMP, f_nom);
    return 0;
}
static void acaba_mapa(void)
{
    if (fh >= 0) {
        uint8_t h[54];
        tar_va();
        if (fh >= 0) {
            cabeza(h, f_rows);
            const int ok = !ic_file_seek(fh, 0) && ic_file_write(fh, h, 54) == 54;
            ic_file_close(fh); fh = -1;
            if (f_rows < 24u) ic_file_delete(f_nom);     /* no llega a ser un mapa */
            else if (!ok) f_mal();
            else {
                if (n_nud) ic_log_u32("wxfax.centrado", (uint32_t)endereza());
                saved++; al_indice(); ic_log("wxfax.guardado"); To_Pon(T("Mapa guardado", "Map saved"));
            }
        }
    }
    f_rows = 0;
}
static void linea(void *x, uint16_t y, const uint8_t *g, uint16_t w)
{
    (void)x; (void)y;
    static const uint8_t cero[2];
    static uint8_t gi[WEFAX_WIDTH];
    if (!f_rows) empieza_mapa();
    f_rows++;
    if (gira_ && !leyendo) {                             /* centrado con el dedo */
        uint32_t k = (uint32_t)(((gira_ * 2) % (int)WEFAX_WIDTH + (int)WEFAX_WIDTH) % (int)WEFAX_WIDTH);
        memcpy(gi, g + k, WEFAX_WIDTH - k); memcpy(gi + WEFAX_WIDTH - k, g, k);
        g = gi;
    }
    if (fh >= 0) { tar_pon(g, w); tar_pon(cero, 2); }
    for (uint32_t i = 0; i < GP; i++) ac[i] = (uint16_t)(ac[i] + g[2u * i] + g[2u * i + 1u]);
    if (++ac_n < 2u) return;
    ac_n = 0;
    if (g_n < gh) {
        uint8_t *q = copia + g_n * GW;
        for (uint32_t i = 0; i < GP; i++) { const uint32_t v = (uint32_t)(ac[i] * 15u + 510u) / 1020u; if (i & 1u) q[i / 2u] = (uint8_t)(q[i / 2u] | v << 4); else q[i / 2u] = (uint8_t)v; }
        g_n++;
    }
    memset(ac, 0, GP * 2u);
}
static void gira_copia(int d)                            /* d puntos hacia la izquierda */
{
    static uint8_t a[GP];
    if (d < 0) d += GP;
    for (uint32_t y = 0; y < g_n; y++) {
        uint8_t *q = copia + y * GW;
        for (int i = 0; i < GP; i++) a[i] = q[i / 2] >> (i & 1) * 4 & 15u;
        for (int i = 0; i < GP; i++) { int k = i + d; if (k >= GP) k -= GP; const uint8_t v = a[k]; if (i & 1) q[i / 2] = (uint8_t)(q[i / 2] | v << 4); else q[i / 2] = v; }
    }
}

/* ---- recibir ---- */
static int16_t *ring;
static volatile uint32_t wr, oyendo;
static uint32_t rd, manual, lev, perdido;
static uint8_t *dec;
static Wefax_Status_t st;
static int16_t esp[64];                                  /* la ayuda de sintonia: de 1100 a 2700 Hz */
void App_Audio(const int16_t *x)
{
    static int32_t s;
    static uint32_t k;
    if (!oyendo) return;
    uint32_t w = wr;
    for (uint32_t i = 0; i < IC_AUDIO_RX_BLOCK; i++) { s += x[i]; if (++k == 4u) { ring[w++ % RING] = (int16_t)(s / 4); s = 0; k = 0; } }
    wr = w;
}
static void prepara(void) { Wefax_Start(dec, Wefax_WorkBytes(), linea, 0, LPM[cfg.lpm]); manual = 0; }
static void corta(void) { if (st.state == WEFAX_IMAGE || st.state == WEFAX_PHASING) Wefax_ForceStop(); acaba_mapa(); prepara(); memset(&st, 0, sizeof st); mr_cambio = 1; }
static void espectro(const float *f)                     /* 1024 muestras: 64 bandas de 25 Hz, dos por vuelta */
{
    static float a[1024];
    static uint32_t n, k = 64;
    if (k >= 64u) { memcpy(a + n, f, BLOCK * sizeof *f); n += BLOCK; if (n == 1024u) { n = 0; k = 0; } return; }
    for (uint32_t j = 0; j < 12u && k < 64u; j++, k++) {
        const float c = 2.0f * cosf(2.0f * 3.14159265f * (1100.0f + 25.0f * (float)k) / 12000.0f);
        float s1 = 0, s2 = 0;
        for (uint32_t i = 0; i < 1024u; i++) { const float s0 = a[i] + c * s1 - s2; s2 = s1; s1 = s0; }
        const float p = s1 * s1 + s2 * s2 - c * s1 * s2;
        const int v = p > 1e-6f ? (int)(10.0f * log10f(p) + 25.0f) : 0;
        const int q = v < 0 ? 0 : v > 72 ? 72 : v;
        esp[k] = (int16_t)(q > esp[k] ? q : (esp[k] * 3 + q) / 4);
    }
    if (k >= 64u) mr_cambio = 1;
}
static void recibe(void)
{
    static float f[BLOCK];
    int tope = 24;
    while (wr - rd >= BLOCK && tope--) {
        if (wr - rd > RING - 1024u) { rd = wr - RING / 2u; perdido++; ic_log("wxfax.audio_perdido"); }
        int32_t m = 0;
        for (uint32_t i = 0; i < BLOCK; i++) { const int16_t v = ring[(rd + i) % RING]; f[i] = (float)v * (1.0f / 32768.0f); const int32_t q = v < 0 ? -v : v; if (q > m) m = q; }
        rd += BLOCK;
        lev = (lev * 7u + (uint32_t)m) / 8u;
        Wefax_IsrRx12k(f, (int)BLOCK);
        const uint8_t s0 = st.state;
        const uint16_t l0 = st.line;
        Wefax_Step(1000000u);
        Wefax_Status(&st);
        if (st.state != s0 || (st.line != l0 && !(st.line & 1u))) mr_cambio = 1;
        if (st.state != WEFAX_IMAGE && !g_n && pag == P_VER && !Mr_Encima()) espectro(f);
        if (st.state == WEFAX_DONE) { acaba_mapa(); prepara(); }
    }
}
static int en_mapa(void) { return st.state == WEFAX_IMAGE; }

/* ---- la radio ---- */
static void radio_mal(int r) { if (r) To_Pon(T("La radio no acepta esa frecuencia", "The radio does not accept it")); }
static void sintoniza(uint32_t e, uint32_t k)
{
    if (en_mapa() || st.state == WEFAX_PHASING) corta();
    cfg.emi = (uint8_t)e; cfg.fr[e] = (uint8_t)k;
    int r = ic_radio_mode(1, 0);
    if (!r) r = ic_radio_tune(EM[e].f[k] * 100u - 1900u);
    ic_log_u32("wxfax.dial", (uint32_t)r);
    radio_mal(r);
    guarda_cfg();
    g_n = 0; memset(esp, 0, sizeof esp);
    mr_cambio = 1;
}
static void programa(void)                               /* los mapas marcados: un minuto antes, a su emisora */
{
    static int hecho = -1;
    if (hecho == utc_min) return;
    hecho = utc_min;
    if (en_mapa() || st.state == WEFAX_PHASING) return;
    const int m = (utc_min + 1) % 1440, hm = m / 60 * 100 + m % 60;
    for (uint32_t i = 0; i < N_MAR; i++) if (cfg.mar[i] && (int)(cfg.mar[i] & 0xFFFFu) == hm) {
        const uint32_t e = (cfg.mar[i] >> 16) - 1u;
        if (e >= N_EM) continue;
        sintoniza(e, cfg.fr[e]); pag = P_VER; To_Pon(T("Mapa programado: espero la señal", "Timer: waiting for the signal"));
        ic_log("wxfax.programado");
        return;
    }
}

/* ---- ver ---- */
static int zoom, vx, vy, entera, centra;      /* zoom 0: todo el ancho; 1: punto a punto; 2: doble. vx, vy: esquina, en puntos de la copia */
static int alto(void) { return entera ? LH : 200; }
static int arr(void) { return entera ? 0 : 30; }
static int ancho_v(void) { return zoom == 0 ? GP : zoom == 1 ? 480 : 240; }
static int alto_v(void) { return zoom == 0 ? alto() * GP / 480 : zoom == 1 ? alto() : alto() / 2; }
static void limita(void)
{
    const int mx = GP - ancho_v(), my = (int)g_n - alto_v();
    if (sigue || vy > my) vy = my;
    if (vy < 0) vy = 0;
    if (vx > mx) vx = mx;
    if (vx < 0) vx = 0;
}
static uint8_t gris[31];
static void colores(void) { for (uint32_t i = 0; i < 31u; i++) { const uint32_t v = i * 255u / 30u; gris[i] = L_color(0xFF000000u | v * 0x10101u); } Mr_Reserva(); }
static void pinta_mapa(void)
{
    const int y0 = arr(), h = alto();
    uint8_t tono[31];
    limita();
    for (int i = 0; i < 31; i++) {
        int v = cfg.inv ? 30 - i : i;
        if (cfg.cont) { v = 15 + (v - 15) * (cfg.cont == 1 ? 3 : 5) / 2; if (v < 0) v = 0; if (v > 30) v = 30; }
        tono[i] = gris[v];
    }
    for (int y = 0; y < h; y++) {
        uint8_t *d = mr_fb + (y0 + y) * LW;
        const int cy = vy + (zoom == 0 ? y * GP / 480 : zoom == 1 ? y : y / 2);
        if (cy >= (int)g_n) { memset(d, C(CF), LW); continue; }
        const uint8_t *q = copia + (uint32_t)cy * GW;
        #define PU(r, x) ((r)[(x) >> 1] >> (((x) & 1) << 2) & 15u)
        if (zoom == 0) {
            const uint8_t *q2 = cy + 1 < (int)g_n ? q + GW : q;
            for (int x = 0, a = 0; x < LW; x++, a += GP) { const int cx = a / 480, cz = cx + 1 < GP ? cx + 1 : cx; const uint32_t s = PU(q, cx) + PU(q, cz) + PU(q2, cx) + PU(q2, cz); d[x] = tono[(s + 1u) >> 1]; }
        } else if (zoom == 1) for (int x = 0; x < LW; x++) d[x] = tono[PU(q, vx + x) * 2u];
        else {                                           /* al doble, suavizado */
            const uint8_t *q2 = (y & 1) && cy + 1 < (int)g_n ? q + GW : q;
            for (int x = 0; x < LW; x++) { const int cx = vx + x / 2, cz = (x & 1) && cx + 1 < GP ? cx + 1 : cx; const uint32_t s = PU(q, cx) + PU(q, cz) + PU(q2, cx) + PU(q2, cz); d[x] = tono[(s + 1u) >> 1]; }
        }
    }
}
static char *pon_khz(char *p, uint32_t f100) { p = P_n(p, f100 / 10u); if (f100 % 10u) { *p++ = idioma ? '.' : ','; p = P_n(p, f100 % 10u); } return p; }
static char *pon_hm(char *p, uint32_t hm) { p = P_n2(p, hm / 100u); *p++ = ':'; return P_n2(p, hm % 100u); }
static const char *estado(void)
{
    if (manual && en_mapa()) return T("RECIBO, A MANO", "RECEIVING, MANUAL");
    switch (st.state) { case WEFAX_START_TONE: return T("TONO DE INICIO", "START TONE"); case WEFAX_PHASING: return T("SINCRONIZO", "PHASING"); case WEFAX_IMAGE: return T("RECIBO EL MAPA", "RECEIVING"); default: return T("ESPERO UN MAPA", "WAITING FOR A MAP"); }
}
static int proximo(void)                                 /* el siguiente de la emisora elegida, o -1 */
{
    int m = -1, md = 9999;
    if (EM[cfg.emi].hor == 255) return -1;
    for (uint32_t i = 0; i < N_HO; i++) if (HO[i].e == EM[cfg.emi].hor) { int d = HO[i].hm / 100 * 60 + HO[i].hm % 100 - utc_min; if (d < 0) d += 1440; if (d < md) { md = d; m = (int)i; } }
    return m;
}
static char *pon_que(char *p, uint32_t i) { p = P_s(p, QUE[HO[i].c][idioma ? 1 : 0]); if (HO[i].h) { p = P_s(p, "  +"); p = P_n(p, HO[i].h); p = P_s(p, " h"); } return p; }
static void cabecera(const char *t)
{
    char b[24], *p;
    L_caja(0, 0, LW, 30, CP); L_caja(0, 29, LW, 1, CRA);
    if (pag != P_VER) { L_linea(24 * 16, 8 * 16, 16 * 16, 15 * 16, 36, CT); L_linea(16 * 16, 15 * 16, 24 * 16, 22 * 16, 36, CT); Z_pon(0, 0, 110, 34, A_ATRAS, 0); }
    L_txt(pag == P_VER ? 8 : 40, 7, t, 1, CT);
    p = pon_hm(b, (uint32_t)(utc_min / 60 * 100 + utc_min % 60)); P_s(p, " UTC");
    L_dcha(472, 9, b, 0, CG);
}
static void pinta_ver(void)
{
    char b[120], *p;
    const Emi *e = &EM[cfg.emi];
    if (g_n) pinta_mapa();
    else {
        L_caja(0, 30, LW, 200, CF);
        L_centro(0, LW, 40, estado(), 1, st.state == WEFAX_IDLE ? CT : CV);
        const int n = proximo();
        if (n >= 0) { p = P_s(b, T("Siguiente: ", "Next: ")); p = pon_hm(p, HO[n].hm); p = P_s(p, "  "); pon_que(p, (uint32_t)n); L_centro(0, LW, 64, b, 0, CG); }
        else L_centro(0, LW, 64, T(e->nota_es, e->nota_en), 0, CG);
        L_caja(112, 90, 256, 100, CP); L_marco(112, 90, 256, 100, CRA);
        L_caja(112 + 64, 91, 128, 98, 0x16303A);         /* de 1500 a 2300 Hz */
        for (int i = 0; i < 64; i++) { const int h = esp[i] * 94 / 72; L_caja(113 + i * 4, 189 - h, 3, h, i >= 16 && i < 48 ? CC : 0x5A6C80); }
        L_caja(176, 86, 1, 108, CAM); L_caja(303, 86, 1, 108, CAM);
        L_centro(116, 120, 198, T("NEGRO 1500", "BLACK 1500"), 0, CAM); L_centro(244, 120, 198, T("BLANCO 2300", "WHITE 2300"), 0, CAM);
        L_centro(0, LW, 214, T("El fax va entre las dos rayas. DIAL: 10 Hz.", "The fax goes between the two lines. DIAL: 10 Hz."), 0, CG);
    }
    if (entera) { Z_pon(0, 0, LW, LH, 0, 0); return; }
    if (visto[0]) strcpy(b, visto); else { p = P_s(b, e->ind); p = P_s(p, "  "); pon_khz(p, e->f[cfg.fr[cfg.emi]]); P_s(b + strlen(b), " kHz"); }
    cabecera(b);
    if (!visto[0]) {
        const uint32_t nv = lev > 20000u ? 5u : lev > 8000u ? 4u : lev > 2500u ? 3u : lev > 700u ? 2u : lev > 120u ? 1u : 0u;
        for (uint32_t i = 0; i < 5u; i++) L_caja(200 + (int)i * 8, 18 - (int)i * 2, 6, 4 + (int)i * 2, i < nv ? (nv == 5u ? CRO : CV) : CRA);
        if (g_n) { p = P_s(b, estado()); if (en_mapa()) { p = P_s(p, "  "); P_n(p, st.line); } L_txt(250, 9, b, 0, en_mapa() ? CV : CG); }
    }
    if (sd_mal) L_txt(8, 214, T("No se guarda: error de la tarjeta SD", "Not saved: SD card error"), 0, CRO);
    L_caja(0, 230, LW, 42, CP); L_caja(0, 230, LW, 1, CRA);
    #define BO(i) (3 + 79 * (i))
    U_boton(BO(0), 234, 76, 35, T("EMISORAS", "STATIONS"), CT, A_EMI, 0);
    U_boton(BO(1), 234, 76, 35, T("HORARIOS", "SCHEDULE"), CT, A_HOR, 0);
    if (en_mapa()) U_fuerte(BO(2), 234, 76, 35, T("PARAR", "STOP"), 0xB03030, A_MANDO, 0); else U_fuerte(BO(2), 234, 76, 35, T("EMPEZAR", "START"), 0x2A8A50, A_MANDO, 0);
    if (en_mapa() && !visto[0]) U_boton(BO(3), 234, 76, 35, T("CENTRAR", "ALIGN"), centra ? CAM : CT, A_CENTRA, 0); else U_boton(BO(3), 234, 76, 35, T("MAPAS", "MAPS"), CT, A_MAPAS, 0);
    U_boton(BO(4), 234, 76, 35, g_n ? "ZOOM" : T("AYUDA", "HELP"), CT, g_n ? A_ZOOM : A_AYUDA, 0);
    U_boton(BO(5), 234, 78, 35, T("AJUSTES", "SETTINGS"), CT, A_AJ, 0);
    if (centra) { L_redonda(60, 36, 360, 24, 0x3A4654, 0x2C3846, CAM); L_centro(60, 360, 41, T("Arrastra el mapa a los lados. CENTRAR para acabar.", "Drag the map to the sides. ALIGN to finish."), 0, CT); }
}

/* ---- las listas ---- */
static Lista li = { .alto = 242 };
static int foco = -1;
static uint16_t orden[N_HO];                             /* las filas de HORARIOS, desde ahora */
static uint32_t n_or, solo_mar;
static void ordena(void)
{
    n_or = 0;
    for (int v = 0; v < 2; v++) for (uint32_t i = 0; i < N_HO; i++) {      /* primero lo que falta de hoy */
        const int m = HO[i].hm / 100 * 60 + HO[i].hm % 100;
        if (HO[i].e != EM[cfg.emi].hor || (m >= utc_min) != !v) continue;
        if (solo_mar && marcado(cfg.emi, HO[i].hm) < 0) continue;
        orden[n_or++] = (uint16_t)i;
    }
}
#define N_MAP 96u
static struct mapa { char n[36]; uint32_t size; } *maps;
static uint32_t n_maps;
static void lee_mapas(void)
{
    static struct ic_dirent e;
    n_maps = 0;
    if (ic_dir_open("S:\\IC-7300") < 0) return;
    while (ic_dir_read(&e) > 0) {
        const uint32_t l = (uint32_t)strlen(e.name);
        if (e.dir || strncmp(e.name, "FAX_", 4) || l < 9u || l > 34u || (strcmp(e.name + l - 4u, ".BMP") && strcmp(e.name + l - 4u, ".bmp"))) continue;
        uint32_t k = n_maps < N_MAP ? n_maps++ : N_MAP;
        if (k == N_MAP) { if (strcmp(e.name, maps[N_MAP - 1u].n) <= 0) continue; k = N_MAP - 1u; }      /* las mas nuevas: el nombre es la fecha */
        while (k && strcmp(e.name, maps[k - 1u].n) > 0) { maps[k] = maps[k - 1u]; k--; }
        strcpy(maps[k].n, e.name); maps[k].size = e.size;
    }
    ic_dir_close();
}
static void ruta(char *b, uint32_t i) { P_s(P_s(b, "C:\\IC-705\\"), maps[i].n); }
static uint32_t u32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int abre_mapa(uint32_t i)                         /* un BMP de 1810 x 8 bits: a la copia */
{
    char r[64];
    ruta(r, i);
    const int f = ic_file_open(r, 0);
    if (f < 0) return 0;
    lee_todo(f, tar, 1078);
    const int32_t alt = (int32_t)u32(tar + 22);
    const uint32_t w = u32(tar + 18), filas = (uint32_t)(alt < 0 ? -alt : alt), off = u32(tar + 10);
    if (tar[0] != 'B' || w != WEFAX_WIDTH || tar[28] != 8 || filas > 60000u || alt > 0 || ic_file_seek(f, off) < 0) { ic_file_close(f); return 0; }
    memset(ac, 0, GP * 2u);
    g_n = 0; ac_n = 0;
    for (uint32_t y = 0; y < filas && g_n < gh;) {
        const uint32_t n = filas - y < 18u ? filas - y : 18u, f0 = f_rows;
        lee_todo(f, tar, n * 1812u);
        f_rows = leyendo = 1;                            /* que linea() no empiece un archivo */
        for (uint32_t k = 0; k < n; k++) linea(0, 0, tar + k * 1812u, WEFAX_WIDTH);
        f_rows = f0; leyendo = 0;
        y += n;
    }
    ic_file_close(f);
    return 1;
}
static void lista_pinta(int filas, int alt, void (*una)(int i, int y))
{
    li.total = filas * alt + 6;
    Li_Lim(&li);
    for (int i = li.pos / 16 / alt; i < filas; i++) {
        const int y = 30 + i * alt - li.pos / 16;
        if (y >= LH) break;
        if (foco == i) L_caja(0, y, LW, alt, 0x1C3A4C);
        una(i, y);
        L_caja(8, y + alt - 1, 456, 1, CP2);
    }
    Li_Barra(&li, 475, 34, 234);
}
static void fila_emi(int i, int y)
{
    const Emi *e = &EM[i];
    char b[16];
    L_txt(12, y + 6, e->ind, 1, (uint32_t)i == cfg.emi ? CC : CT);
    L_txt(74, y + 6, T(e->es, e->en), 1, CT);
    L_txt(190, y + 9, T(e->nota_es, e->nota_en), 0, CG);
    L_dcha(466, y + 9, T(ZO[e->zona][0], ZO[e->zona][1]), 0, 0x6A7C90);
    for (int k = 0; k < frecs(e); k++) { pon_khz(b, e->f[k]); U_boton(12 + 76 * k, y + 27, 72, 28, b, (uint32_t)i == cfg.emi && cfg.fr[i] == k ? CC : CT, 0, 0); }
}
static void fila_hor(int i, int y)
{
    const uint32_t k = orden[i];
    char b[64];
    const int m = marcado(cfg.emi, HO[k].hm) >= 0;
    pon_hm(b, HO[k].hm); L_txt(12, y + 9, b, 1, m ? CAM : CC);
    pon_que(b, k); L_txt(70, y + (HO[k].t ? 2 : 9), b, 1, CT);
    if (HO[k].t) L_txt(70, y + 20, HT[HO[k].t], 0, CG);
    L_redonda(440, y + 7, 22, 22, m ? CAM : CP2, m ? 0xB07A10 : CP, m ? CAM : 0x46566A);
    if (m) { L_linea(445 * 16, (y + 18) * 16, 449 * 16, (y + 23) * 16, 34, CF); L_linea(449 * 16, (y + 23) * 16, 457 * 16, (y + 12) * 16, 34, CF); }
}
static void fila_map(int i, int y)
{
    char b[40], *p = b;
    const char *n = maps[i].n + 4;                       /* aaaammdd_hhmmss */
    for (int k = 6; k < 8; k++) *p++ = n[k];
    *p++ = '-'; *p++ = n[4]; *p++ = n[5]; *p++ = '-'; for (int k = 0; k < 4; k++) *p++ = n[k];
    *p++ = ' '; *p++ = ' '; *p++ = n[9]; *p++ = n[10]; *p++ = ':'; *p++ = n[11]; *p++ = n[12]; *p = 0;
    L_txt(14, y + 10, b, 1, CT);
    p = P_n(b, maps[i].size > 1078u ? (maps[i].size - 1078u) / 1812u : 0u); P_s(p, T(" líneas", " lines")); L_dcha(400, y + 12, b, 0, CG);
    U_boton(410, y + 3, 56, 31, T("BORRAR", "DELETE"), 0xF08080, 0, 0);
}
static const char *aj_nom(int i) { static const char *const N[8][2] = { { "Idioma / Language", "Language / Idioma" }, { "Líneas por minuto", "Lines per minute" }, { "Guardar los mapas", "Save the maps" }, { "Contraste", "Contrast" }, { "Imagen en negativo", "Negative image" }, { "Diferencia con UTC", "UTC offset" }, { "Quitar todos los programados", "Remove all timers" }, { "Ayuda", "Help" } }; return N[i][idioma ? 1 : 0]; }
static void aj_val(int i, char *b)
{
    uint32_t n = 0;
    switch (i) {
    case 0: P_s(b, T("Español", "English")); break;
    case 1: P_n(b, LPM[cfg.lpm]); break;
    case 2: P_s(b, cfg.guarda ? T("Sí", "Yes") : "No"); break;
    case 3: P_s(b, cfg.cont == 0u ? "Normal" : cfg.cont == 1u ? T("Alto", "High") : T("Muy alto", "Very high")); break;
    case 4: P_s(b, cfg.inv ? T("Sí", "Yes") : "No"); break;
    case 5: { char *p = P_s(b, mi_utc < 0 ? "-" : "+"); p = P_n(p, (uint32_t)(mi_utc < 0 ? -mi_utc : mi_utc)); P_s(p, " h"); break; }
    case 6: for (uint32_t k = 0; k < N_MAR; k++) n += cfg.mar[k] != 0u; P_n(b, n); break;
    default: *b = 0;
    }
}
static void fila_aj(int i, int y) { char b[24]; aj_val(i, b); L_txt(14, y + 11, aj_nom(i), 1, CT); L_dcha(462, y + 11, b, 1, CC); }
static int filas(void) { return pag == P_EMI ? (int)N_EM : pag == P_HOR ? (int)n_or : pag == P_MAPAS ? (int)n_maps : 8; }
static int alt(void) { return pag == P_EMI ? 61 : 38; }
void App_Pinta(void)
{
    char b[80], *p;
    if (pag == P_VER) { pinta_ver(); return; }
    L_caja(0, 0, LW, LH, CF);
    lista_pinta(filas(), alt(), pag == P_EMI ? fila_emi : pag == P_HOR ? fila_hor : pag == P_MAPAS ? fila_map : fila_aj);
    if (pag == P_HOR && !n_or) L_centro(0, LW, 120, solo_mar ? T("No hay mapas programados", "No timers") : T("No hay horarios de esta emisora", "There is no schedule for this station"), 1, CG);
    if (pag == P_MAPAS && !n_maps) L_centro(0, LW, 120, T("No hay mapas guardados", "No saved maps"), 1, CG);
    if (pag == P_HOR) { p = P_s(b, T("HORARIOS  ", "SCHEDULE  ")); P_s(p, EM[cfg.emi].ind); } else P_s(b, pag == P_EMI ? T("EMISORAS", "STATIONS") : pag == P_MAPAS ? T("MAPAS GUARDADOS", "SAVED MAPS") : T("AJUSTES", "SETTINGS"));
    cabecera(b);
    if (pag == P_HOR) U_boton(270, 2, 120, 26, solo_mar ? T("VER TODOS", "SHOW ALL") : T("PROGRAMADOS", "TIMERS"), solo_mar ? CAM : CT, A_TODAS, 0);
}
static void ve_a(uint32_t p)
{
    pag = p; li.pos = li.vel = 0; foco = -1; centra = 0; mr_cambio = 1;
    if (p == P_HOR) ordena();
    if (p == P_MAPAS) lee_mapas();
    if (p == P_EMI) Li_Lim(&li), li.total = (int)N_EM * 61 + 6, Li_Ver(&li, cfg.emi * 61, 61);
}
static int borra_i;
static void mando_(void)
{
    if (en_mapa() || st.state == WEFAX_PHASING) { corta(); return; }
    visto[0] = 0; g_n = 0; sigue = 1; vx = 0;
    Wefax_ForceStart(); manual = 1; mr_cambio = 1; ic_log("wxfax.a_mano");
}
static void fila_toca(int i, int x, int y)
{
    char r[64];
    if (pag == P_EMI) {
        const int k = y >= 25 ? (x - 12) / 76 : -1, n = frecs(&EM[i]);
        const int q = k >= 0 && k < n ? k : cfg.fr[i];
        visto[0] = 0; sigue = 1; vx = 0;
        sintoniza((uint32_t)i, (uint32_t)q); ve_a(P_VER);
    } else if (pag == P_HOR) {
        const uint32_t hm = HO[orden[i]].hm;
        const int m = marcado(cfg.emi, hm);
        if (m >= 0) cfg.mar[m] = 0;
        else {
            uint32_t k = 0;
            while (k < N_MAR && cfg.mar[k]) k++;
            if (k < N_MAR) { cfg.mar[k] = (cfg.emi + 1u) << 16 | hm; To_Pon(T("Programado, cada día. Deja la app abierta.", "Timer set, every day. Keep the app open.")); } else To_Pon(T("Ya hay 32 programados", "There are already 32 timers"));
        }
        guarda_cfg();
    } else if (pag == P_MAPAS) {
        if (x > 404) { borra_i = i; Di_Abre(1, T("Borrar el mapa", "Delete the map"), maps[i].n, T("NO", "NO"), T("BORRAR", "DELETE"), 0, 1); return; }
        if (en_mapa()) { To_Pon(T("Se está recibiendo un mapa", "A map is being received")); return; }
        if (abre_mapa((uint32_t)i)) { strcpy(visto, maps[i].n); sigue = 0; vx = vy = 0; pag = P_VER; } else To_Pon(T("No se puede abrir", "Cannot open it"));
    } else switch (i) {
        case 0: idioma = !idioma; Dat_Guarda(); break;
        case 1: if (en_mapa()) corta(); cfg.lpm = (uint8_t)((cfg.lpm + 1u) % 3u); prepara(); break;
        case 2: cfg.guarda = !cfg.guarda; break;
        case 3: cfg.cont = (uint8_t)((cfg.cont + 1u) % 3u); break;
        case 4: cfg.inv = !cfg.inv; break;
        case 5: mi_utc = mi_utc >= 14 ? -12 : mi_utc + 1; Dat_Guarda(); hora(); break;
        case 6: memset(cfg.mar, 0, sizeof cfg.mar); break;
        default: Ma_Ayuda(99); break;
    }
    (void)r;
    if (pag == P_AJ) guarda_cfg();
    mr_cambio = 1;
}
static void haz(int a)
{
    mr_cambio = 1;
    switch (a) {
    case A_EMI: ve_a(P_EMI); break;
    case A_HOR: solo_mar = 0; ve_a(P_HOR); break;
    case A_MAPAS: ve_a(P_MAPAS); break;
    case A_AJ: ve_a(P_AJ); break;
    case A_MANDO: mando_(); break;
    case A_ZOOM: { const int cx = vx + ancho_v() / 2, cy = vy + alto_v() / 2; zoom = (zoom + 1) % 3; vx = cx - ancho_v() / 2; vy = cy - alto_v() / 2; break; }
    case A_CENTRA: centra = !centra; break;
    case A_ATRAS: pag = P_VER; break;
    case A_TODAS: solo_mar = !solo_mar; ordena(); li.pos = 0; break;
    case A_AYUDA: Ma_Ayuda(99); break;
    default: break;
    }
}
static void centra_da(int d)                             /* d puntos de la copia: el mapa se mueve a la derecha */
{
    if (!d) return;
    int g = -d;
    gira_copia(g % GP);
    gira_ += g;
    if (n_nud && nud[n_nud - 1u].fila == f_rows) nud[n_nud - 1u].g = gira_;
    else if (n_nud < 24u) { nud[n_nud].fila = f_rows; nud[n_nud++].g = gira_; }
    else nud[23].g = gira_;
    mr_cambio = 1;
}
void App_Toque(int x, int y, int ev)
{
    static int x0, y0, ux, uy, mueve, acc, enmapa, en_lista;
    if (pag != P_VER) {
        if (y < 32 && ev == EV_BAJA) { const int a = Z_busca(x, y, 0); li.cogida = 0; if (a) haz(a); return; }
        if (ev == EV_BAJA) { x0 = x; y0 = y; en_lista = 1; }
        const int m = Li_Toque(&li, y, ev);
        if (ev == EV_SUBE && !m && en_lista) { const int q = y0 - 30 + li.pos / 16, i = q / alt(); if (i >= 0 && i < filas()) fila_toca(i, x0, q % alt()); }
        if (ev == EV_SUBE) en_lista = 0;
        return;
    }
    if (ev == EV_BAJA) {
        x0 = ux = x; y0 = uy = y; mueve = 0; enmapa = 0;
        const int a = entera ? 0 : Z_busca(x, y, 0);
        if (a) { haz(a); return; }
        enmapa = g_n && y >= arr() && y < arr() + alto();
    } else if (ev == EV_MUEVE && enmapa) {
        if (!mueve && (x - x0) * (x - x0) + (y - y0) * (y - y0) < 60) return;
        if (!mueve) { mueve = 1; ux = x; uy = y; acc = 0; return; }
        if (centra) { acc += (x - ux) * ancho_v(); const int d = acc / 480; acc -= d * 480; centra_da(d); ux = x; return; }
        const int dx = zoom == 0 ? 0 : zoom == 1 ? ux - x : (ux - x) / 2, dy = zoom == 0 ? (uy - y) * GP / 480 : zoom == 1 ? uy - y : (uy - y) / 2;
        if (dx) { vx += dx; ux = x; }
        if (dy) { sigue = 0; vy += dy; uy = y; if (vy >= (int)g_n - alto_v() && en_mapa()) sigue = 1; }
        limita(); mr_cambio = 1;
    } else if (ev == EV_SUBE && enmapa) { if (!mueve && !centra) { entera = !entera; mr_cambio = 1; } enmapa = 0; }
}
int App_Tecla(uint32_t k)
{
    if (k == IC_KEY_EXIT) {
        if (pag != P_VER) { haz(A_ATRAS); return 1; }
        if (entera || centra) { entera = centra = 0; mr_cambio = 1; return 1; }
        if (visto[0]) { visto[0] = 0; g_n = 0; sigue = 1; mr_cambio = 1; return 1; }
        return 0;
    }
    if (pag != P_VER) { if (k == IC_KEY_MULTI && foco >= 0 && foco < filas()) { fila_toca(foco, 0, 0); return 1; } return k == IC_KEY_MULTI; }
    if (k == IC_KEY_MULTI) { if (g_n) { entera = !entera; mr_cambio = 1; } return 1; }
    if (k == IC_KEY_MSCOPE) { mando_(); return 1; }
    if (k == IC_KEY_FUNCTION) { haz(A_EMI); return 1; }
    if (k == IC_KEY_MENU) { haz(A_AJ); return 1; }
    return 0;
}
void App_Mando(int cual, int d)
{
    if (cual == MA_AF) return;
    if (pag != P_VER) { const int n = filas(); if (!n) return; foco = foco < 0 ? 0 : foco + (d > 0 ? 1 : -1); if (foco < 0) foco = 0; if (foco >= n) foco = n - 1; Li_Ver(&li, foco * alt(), alt()); return; }
    if (centra && cual == MA_MULTI) { centra_da(d * 4); return; }
    if (cual == MA_DIAL) { const int r = ic_radio_tune((uint32_t)((int)(ic_frequency_hz() / 10u) * 10 + d * 10)); radio_mal(r); mr_cambio = 1; }
    else if (cual == MA_PBT) { sigue = 0; vy += d * 24; if (vy >= (int)g_n - alto_v() && en_mapa()) sigue = 1; mr_cambio = 1; }
    else if (g_n) { const int z = zoom + (d > 0 ? 1 : -1); if (z >= 0 && z < 3) { zoom = z - 1 < 0 ? 2 : z - 1; haz(A_ZOOM); } }
}
void App_Paso(void)
{
    static uint32_t u;
    if (oyendo) recibe();
    if (pag != P_VER) Li_Paso(&li);
    if (ahora - u > 500u) { u = ahora; const int m = utc_min; hora(); if (m != utc_min) { mr_cambio = 1; if (pag == P_HOR && !li.pos) ordena(); } programa(); }
}
int App_Empieza(void)
{
    ring = ic_alloc(RING * 2u); tar = ic_alloc(TAR); dec = ic_alloc(Wefax_WorkBytes()); ac = ic_alloc(GP * 2u); maps = ic_alloc(N_MAP * sizeof *maps);
    if (!ring || !tar || !dec || !ac || !maps) return 0;
    for (gh = 1900; gh >= 700u && !copia; gh -= copia ? 0u : 50u) copia = ic_alloc(gh * GW);
    ic_log_u32("wxfax.filas", gh);
    if (!copia) return 0;
    mr_colores = colores;
    lee_cfg();
    return 1;
}
void App_Abre(void) { hora(); rd = wr; g_n = 0; visto[0] = 0; entera = centra = 0; sigue = 1; pag = P_VER; memset(&st, 0, sizeof st); prepara(); oyendo = 1; }
void App_Cierra(void) { oyendo = 0; Wefax_ForceStop(); acaba_mapa(); Wefax_Stop(); }
void App_Tick(uint32_t ms, int abierta) { (void)ms; (void)abierta; }
void App_Para(void) {}
void App_Texto(int id, int ok) { (void)id; (void)ok; }
void App_Dialogo(int id, int b)
{
    char r[64];
    if (id == 1 && b == 1) { ruta(r, (uint32_t)borra_i); if (ic_file_delete(r)) To_Pon(T("No se puede borrar", "Cannot delete it")); lee_mapas(); foco = -1; }
}
void App_Menu(int id, int i) { (void)id; (void)i; }
