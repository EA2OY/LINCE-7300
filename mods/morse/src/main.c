/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - MORSE: entrenador. Letras desde cero (metodo Koch), grupos de cinco, palabras, indicativos y pile-up.
 * Si se acierta, sube la velocidad; si no, baja. Suena por el altavoz de la radio y no transmite nunca. */
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "../../comun/letra2_usa.h"
#include "../../comun/datos.h"
#include "../../comun/sonido.h"
#include "../../comun/ayuda.h"
#include "ayuda_txt.h"

#define NEGRO  0xFF000000u
#define BLANCO 0xFFF0F0F0u
#define GRIS   0xFF808488u
#define OSCURO 0xFF282C30u
#define ROJO   0xFFE03030u
#define VERDE  0xFF30C050u
#define AMAR   0xFFF0D030u
#define NARAN  0xFFF08020u
enum { LETRAS, GRUPOS, PALABRAS, INDICATIVOS, PILEUP, MODOS };
static const char *const NOM[2][MODOS] = { { "LETRAS", "GRUPOS DE 5", "PALABRAS", "INDICATIVOS", "PILE-UP" }, { "LETTERS", "GROUPS OF 5", "WORDS", "CALLSIGNS", "PILE-UP" } };
static const char *const DICE[2][MODOS] = {
    { "DESDE CERO: DE DOS EN DOS", "CINCO LETRAS AL AZAR", "ABREVIATURAS Y PALABRAS DE RADIO", "COMO EN UN CONCURSO: 25 SEGUIDOS", "VARIOS A LA VEZ, TRES MINUTOS" },
    { "FROM ZERO: TWO AT A TIME", "FIVE RANDOM LETTERS", "ABBREVIATIONS AND RADIO WORDS", "LIKE IN A CONTEST: 25 IN A ROW", "SEVERAL AT ONCE, THREE MINUTES" } };
static const char KOCH[] = "KMRSUAPTLOWI.NJEF0YV,G5/Q9ZH38B?427C1D6X";
#define KOCH_N 40u

/* ---- lo que se guarda ---- */
static struct {
    char m[4];
    uint32_t vol, ppm, ef, hz, koch;                     /* ppm: a la que se empieza; ef: 0 igual, o mas despacio entre letras */
    uint32_t puntos[MODOS], tope[MODOS];                 /* los records: puntos y velocidad */
} g = { { 'L', 'M', '0', '1' }, 2, 18, 1, 600, 2, { 0 }, { 0 } };
static const char F_REC[] = "C:\\IC-705\\MORSE.REC";
static volatile uint32_t guarda, guarda_idioma, listo, m_on;
static void repasa(void)
{
    if (g.vol > 4u) g.vol = 2;
    if (g.ppm < 5u || g.ppm > 50u) g.ppm = 18;
    if (g.ef > 1u) g.ef = 1;
    if (g.hz < 400u || g.hz > 900u) g.hz = 600;
    if (g.koch < 2u || g.koch > KOCH_N) g.koch = 2;
}
static void carga(void)
{
    static uint8_t b[sizeof g];
    uint32_t n = 0;
    const int f = ic_file_open(F_REC, 0);
    if (f < 0)
        return;
    for (int r; n < sizeof b && (r = ic_file_read(f, b + n, sizeof b - n)) > 0;)
        n += (uint32_t)r;
    ic_file_close(f);
    if (n == sizeof b && !memcmp(b, g.m, 4))
        memcpy(&g, b, sizeof b);
    repasa();
}
static void salva(void)
{
    ic_file_delete(F_REC);
    const int f = ic_file_open(F_REC, 1);
    int ok = f >= 0 && ic_file_write(f, &g, sizeof g) == (int)sizeof g;
    if (f >= 0)
        ok = ic_file_close(f) == 0 && ok;
    ic_log_u32("morse.guardado", (uint32_t)ok);
}
static volatile uint32_t bloques, ms_hilo;
void on_audio(const int16_t *x) { (void)x; bloques++; }
static void worker(void *a)
{
    (void)a;
    Dat_Carga();
    carga();
    son_vol = g.vol;
    listo = 1;
    ic_log("morse.listo");
    for (;;) {
        if (guarda) { guarda = 0; salva(); }
        if (ic_module_stopping())
            return;
        if (guarda_idioma) { guarda_idioma = 0; Dat_Guarda(); }
        if (m_on)
            Son_Hilo();
        ic_sleep_ms(10);
        ms_hilo += 10u;
    }
}

/* ---- dibujo ---- */
static uint32_t ahora, sem = 2463534242u;
static uint32_t rnd(uint32_t n) { sem ^= sem << 13; sem ^= sem >> 17; sem ^= sem << 5; return n ? sem % n : 0u; }
static void rect(int x, int y, int w, int h, uint32_t c) { if (w > 0 && h > 0) ic_gfx_fill((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, c); }
static void centro(int x, int w, int y, const char *s, int k, uint32_t c)
{
    while (k > 1 && (int)ic_gfx_text_width(s, k) > w)
        k--;
    ic_gfx_text((uint32_t)(x + (w - (int)ic_gfx_text_width(s, k)) / 2), (uint32_t)y, s, k, c);
}
static char *cifras(char *p, uint32_t u) { char b[12]; uint32_t k = 0; do { b[k++] = (char)('0' + u % 10u); u /= 10u; } while (u); while (k) *p++ = b[--k]; *p = 0; return p; }
static void boton(int x, int y, int w, int h, const char *t, int k, int on)
{
    ic_gfx_rrect((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, 5, on ? 0xFF2080A0u : 0xFF3A4048u, on ? 0xFF104860u : 0xFF1C2024u, 0xFF606870u);
    centro(x + 2, w - 4, y + h / 2 - (7 * k + 1) / 2, t, k, BLANCO);
}

/* ---- que mandar ---- */
static const char *const PAL[] = { "CQ", "DE", "TNX", "FER", "CALL", "UR", "RST", "599", "5NN", "NAME", "QTH", "PSE", "AGN", "QSL", "QRZ", "QRM", "QSB", "QRP", "QSO", "RIG", "ANT", "WX", "HR", "OP", "ES", "GM", "GA", "GE", "GN", "DR", "OM", "YL", "73", "88",
    "TU", "BK", "HW", "CPY", "FB", "CUL", "VY", "INFO", "QRV", "QSY", "TEST", "NR", "PWR", "WATTS", "DIPOLE", "VERT", "YAGI", "BEAM", "KEY", "RADIO", "SUNNY", "RAIN", "COLD", "MADRID", "SPAIN", "BAND", "NOISE", "SOLID", "COPY", "BEST", "DX", "GL", "TEMP", "AGE", "SRI", "RPT" };
static const char *const PRE[] = { "EA", "EA", "EB", "EC", "CT", "F", "G", "M", "DL", "DK", "I", "IK", "IZ", "ON", "PA", "HB", "OE", "OK", "OM", "SP", "HA", "S5", "9A", "YU", "YO", "LZ", "SV", "UA", "RA", "UR", "LY", "YL", "ES", "OH", "SM", "LA", "OZ",
    "K", "W", "N", "AA", "KB", "VE", "JA", "JH", "LU", "PY", "CX", "CE", "VK", "ZL", "ZS", "4X", "TA", "CN", "EI", "GM", "GW", "TF", "9H" };
#define DE(t) t[rnd(sizeof t / sizeof *t)]
static void indicativo(char *o)
{
    const char *p = DE(PRE);
    o[0] = 0;
    strcpy(o, p);
    uint32_t n = (uint32_t)strlen(o);
    if (o[n - 1u] > '9' || n < 2u)                       /* S5, 9A...: los que acaban en cifra ya la llevan */
        o[n++] = (char)('0' + rnd(10));
    for (uint32_t k = 1u + rnd(3) + (rnd(3) ? 0u : 1u); k && n < 9u; k--)
        o[n++] = (char)('A' + rnd(26));
    if (!rnd(12)) { o[n++] = '/'; o[n++] = 'P'; }
    o[n] = 0;
}

/* ---- la partida ---- */
static uint32_t modo = INDICATIVOS, pag, repinta = 1;    /* pag: 0 menu, 1 partida, 2 resultado, 3 ajustes, 4 ayuda */
static char pide[12], esc[12], dicho[4];
static uint32_t n_esc, est, est_ms, ppm, tope, puntos, hechos, buenos, repes, fin_ms, luz, sube;
static uint32_t ac_n, ac_ok;                             /* letras: los ultimos aciertos, para pasar al siguiente par */
enum { E_ANTES, E_SUENA, E_CORRIGE };
static char pu[3][12];                                   /* pile-up: quien llama en cada voz */
static uint32_t pu_ppm[3], pu_hz[3], pu_ms[3], pu_calla[3], pu_n;
#define TOTAL 25u

static void suena(void)
{
    const uint32_t ef = modo == LETRAS || !g.ef ? 0u : modo == INDICATIVOS ? 0u : ppm > 12u ? ppm * 3u / 4u : ppm;
    Son_Morse(0, pide, ppm, ef, g.hz, 100);
}
static void estado(void)                                 /* la linea de arriba */
{
    char b[40], *p;
    rect(0, 0, 366, 24, 0xFF101418u);
    ic_gfx_text(4, 4, NOM[idioma][modo], 2, BLANCO);
    if (modo == PILEUP) {
        const uint32_t s = fin_ms > ahora ? (fin_ms - ahora) / 1000u : 0u;
        p = cifras(b, s / 60u); *p++ = ':'; *p++ = (char)('0' + s % 60u / 10u); *p++ = (char)('0' + s % 10u); *p = 0;
    } else { p = cifras(b, ppm); strcpy(p, T(" PPM", " WPM")); }
    ic_gfx_text(156, 4, b, 2, AMAR);
    p = cifras(b, puntos);
    ic_gfx_text(252, 4, b, 2, VERDE);
    if (modo != PILEUP && modo != LETRAS) { p = cifras(b, hechos); *p++ = '/'; cifras(p, TOTAL); ic_gfx_text(330, 8, b, 1, GRIS); }
}
static void linea(void)                                  /* lo que se escribe */
{
    rect(60, 44, 360, 32, OSCURO);
    centro(64, 352, 49, n_esc ? esc : est == E_SUENA ? "_" : "", 3, BLANCO);
}
static void nota(const char *t, uint32_t c) { rect(0, 84, 480, 36, NEGRO); centro(0, 480, 92, t, 2, c); }
static const char *const FILAS[4] = { "1234567890", "QWERTYUIOP", "ASDFGHJKL/", "ZXCVBNM" };
static int vale(char c)                                  /* en LETRAS, solo las que ya se dan */
{
    if (modo != LETRAS) return 1;
    for (uint32_t i = 0; i < g.koch; i++) if (KOCH[i] == c) return 1;
    return 0;
}
static void tecla(int f, int c)
{
    const char t[2] = { FILAS[f][c], 0 };
    const int x = 2 + 48 * c, y = 126 + 36 * f;
    if (vale(t[0])) boton(x, y, 45, 34, t, 2, 0);
    else { rect(x, y, 45, 34, NEGRO); centro(x, 45, y + 10, t, 2, 0xFF303438u); }
}
static void teclado(void)
{
    for (int f = 0; f < 4; f++) for (int c = 0; FILAS[f][c]; c++) tecla(f, c);
    if (modo == LETRAS) {
        static const char S[4] = { '.', ',', '?', 0 };
        for (int i = 0; S[i]; i++) { const char t[2] = { S[i], 0 }; if (vale(t[0])) boton(338 + 48 * i, 234, 45, 34, t, 2, 0); else rect(338 + 48 * i, 234, 45, 34, NEGRO); }
    } else { boton(338, 234, 45, 34, "<", 2, 0); boton(386, 234, 92, 34, "OK", 2, 1); }
}
static void nuevo(void)
{
    n_esc = 0; esc[0] = 0; repes = 0;
    if (modo == LETRAS) {
        static char ult;
        do pide[0] = KOCH[rnd(4) || g.koch < 4u ? rnd(g.koch) : g.koch - 1u - rnd(2)]; while (pide[0] == ult && rnd(4));      /* las nuevas, algo mas */
        ult = pide[0]; pide[1] = 0;
    } else if (modo == GRUPOS) { for (uint32_t i = 0; i < 5u; i++) do pide[i] = KOCH[rnd(g.koch < 10u ? KOCH_N : g.koch)]; while (pide[i] == '.' || pide[i] == ',' || pide[i] == '?'); pide[5] = 0; }
    else if (modo == PALABRAS) strcpy(pide, DE(PAL));
    else indicativo(pide);
    est = E_ANTES;
    est_ms = ahora + (modo == LETRAS ? 250u : 500u);
    Son_Fresco();
    linea();
}
static void pu_nuevo(uint32_t i)
{
    indicativo(pu[i]);
    pu_ppm[i] = g.ppm + rnd(9);
    pu_ppm[i] = pu_ppm[i] > 9u ? pu_ppm[i] - 4u : 5u;     /* cada uno a su paso: 4 arriba o abajo */
    pu_hz[i] = g.hz - 150u + 150u * i + rnd(90);
    pu_ms[i] = ahora + 400u + rnd(1500);
    pu_calla[i] = 0;
}
static void empieza(void)
{
    ppm = modo == LETRAS && g.ppm < 15u ? 15u : g.ppm;   /* las letras, siempre deprisa: es lo que aconseja Koch */
    tope = puntos = hechos = buenos = ac_n = ac_ok = 0;
    sube = 0;
    luz = 2;
    dicho[0] = 1;
    Son_Calla();
    fin_ms = ahora + 180000u;
    ic_gfx_fill(0, 0, 480, 272, NEGRO);
    rect(0, 0, 480, 24, 0xFF101418u);
    rect(368, 1, 54, 21, 0xFF303840u); centro(368, 54, 5, T("REPITE", "AGAIN"), 1, BLANCO);
    rect(424, 1, 54, 21, 0xFF502020u); centro(424, 54, 5, T("SALIR", "QUIT"), 1, BLANCO);
    estado();
    teclado();
    pu_n = 0;
    if (modo == PILEUP) { for (uint32_t i = 0; i < 3u; i++) pu_nuevo(i); est = E_SUENA; n_esc = 0; esc[0] = 0; linea(); }
    else nuevo();
    ic_log_u32("morse.empieza", modo);
}
static void resultado(void)
{
    char b[40], *p;
    Son_Calla();
    const int rec = puntos > g.puntos[modo];
    if (rec) g.puntos[modo] = puntos;
    if (tope > g.tope[modo]) g.tope[modo] = tope;
    guarda = 1;
    pag = 2;
    est_ms = ahora;
    ic_gfx_fill(0, 0, 480, 272, NEGRO);
    centro(0, 480, 20, NOM[idioma][modo], 3, BLANCO);
    p = cifras(b, puntos); strcpy(p, T(" PUNTOS", " POINTS")); centro(0, 480, 64, b, 3, AMAR);
    p = cifras(b, buenos); strcpy(p, T(" BIEN DE ", " RIGHT OF ")); p += strlen(p); cifras(p, hechos); centro(0, 480, 104, b, 2, BLANCO);
    if (tope) { strcpy(b, T("LO MAS RAPIDO: ", "FASTEST: ")); p = cifras(b + strlen(b), tope); strcpy(p, T(" PPM", " WPM")); centro(0, 480, 130, b, 2, BLANCO); }
    if (rec) { centro(0, 480, 160, T("RECORD NUEVO", "NEW RECORD"), 2, VERDE); static const Son_Nota n[] = { { 660, 70 }, { 880, 70 }, { 1320, 160 }, { 0, 0 } }; Son_Notas(n, SON_SENO); }
    boton(60, 200, 170, 50, T("OTRA VEZ", "AGAIN"), 2, 1);
    boton(250, 200, 170, 50, "MENU", 2, 0);
}

static int dentro(const char *t, const char *a) { const size_t n = strlen(a); for (; *t; t++) if (!strncmp(t, a, n)) return 1; return 0; }
static void responde(void)
{
    const int ok = !strcmp(esc, pide);
    hechos++;
    for (uint32_t i = 0; i < SON_VOCES; i++) Son_Morse(i, "", 20, 0, 600, 0);       /* que se calle */
    if (ok) {
        buenos++;
        puntos += ppm * (uint32_t)strlen(pide) / (repes ? 2u : 1u);
        if (ppm > tope && !repes) tope = ppm;
        nota(T("BIEN", "RIGHT"), VERDE);
        if (modo != LETRAS && !repes && ppm < 60u) ppm++;
    } else {
        char b[32];
        strcpy(b, T("ERA ", "IT WAS "));
        strcat(b, pide);
        const char *const c = modo == LETRAS ? Son_Codigo(pide[0]) : 0;
        if (c) { strcat(b, "  "); strcat(b, c); }
        nota(b, NARAN);
        if (modo != LETRAS && ppm > 6u) ppm -= 2;
        if (modo != LETRAS && ppm < 5u) ppm = 5;
    }
    if (modo == LETRAS) {                                /* 18 bien de 20: dos letras mas */
        ac_n++; ac_ok += (uint32_t)ok;
        sube = 0;
        if (ac_n >= 20u) {
            if (ac_ok >= 18u && g.koch < KOCH_N) { g.koch += 2u; guarda = 1; sube = 1; }
            else if (ac_ok < 12u && g.koch > 2u) { g.koch -= 2u; guarda = 1; sube = 2; }
            ac_n = ac_ok = 0;
        }
        if (sube) teclado();
    }
    estado();
    est = E_CORRIGE;
    est_ms = ahora + (ok ? 450u : 1900u);
    if (sube == 1u) {
        char b[24];
        strcpy(b, T("NUEVAS: ", "NEW: "));
        const uint32_t n = (uint32_t)strlen(b);
        b[n] = KOCH[g.koch - 2u]; b[n + 1u] = ' '; b[n + 2u] = KOCH[g.koch - 1u]; b[n + 3u] = 0;
        nota(b, AMAR);
        est_ms = ahora + 2200u;
    }
}
static void pu_responde(void)
{
    uint32_t hay = 0;
    if (!n_esc) return;
    for (uint32_t i = 0; i < 3u; i++)
        if (!strcmp(esc, pu[i])) {
            Son_Morse(i, "TU", 28, 0, g.hz, 90);
            buenos++; hechos++;
            puntos += pu_ppm[i] * (uint32_t)strlen(pu[i]);
            if (pu_ppm[i] > tope) tope = pu_ppm[i];
            nota(T("TRABAJADO", "WORKED"), VERDE);
            pu_nuevo(i);
            pu_ms[i] += 900u;
            n_esc = 0; esc[0] = 0;
            for (uint32_t k = 0; k < 3u; k++) pu_calla[k] = 0;
            linea(); estado();
            return;
        }
    for (uint32_t i = 0; i < 3u; i++) hay += (uint32_t)dentro(pu[i], esc);
    if (hay && n_esc > 1u) {                             /* un trozo: solo contesta quien lo lleva */
        nota(T("SOLO LOS QUE LLEVAN ESO", "ONLY THOSE WITH THAT"), AMAR);
        for (uint32_t i = 0; i < 3u; i++) {
            const int si = dentro(pu[i], esc);
            Son_Morse(i, "", 20, 0, 600, 0);
            pu_calla[i] = si ? 0u : 1u;
            pu_ms[i] = ahora + (si ? 300u + rnd(300) : 6000u);
        }
    } else {
        hechos++;
        nota(T("NADIE: REPITEN TODOS", "NOBODY: ALL REPEAT"), NARAN);
        for (uint32_t i = 0; i < 3u; i++) { pu_calla[i] = 0; pu_ms[i] = ahora + 300u + rnd(1200); }
    }
    n_esc = 0; esc[0] = 0;
    linea(); estado();
}

/* ---- menu y ajustes ---- */
static void menu(void)
{
    char b[40], *p;
    ic_gfx_fill(0, 0, 480, 272, NEGRO);
    ic_gfx_text(8, 9, "MORSE", 3, AMAR);
    boton(164, 2, 100, 32, T("AYUDA", "HELP"), 2, 0);
    boton(270, 2, 100, 32, T("AJUSTES", "SETTINGS"), 2, 0);
    boton(376, 2, 100, 32, T("CERRAR", "CLOSE"), 2, 0);
    for (uint32_t i = 0; i < MODOS; i++) {
        const int y = (int)(40u + 46u * i);
        boton(4, y, 472, 42, "", 1, 0);
        ic_gfx_text(16, (uint32_t)y + 8u, NOM[idioma][i], 2, BLANCO);
        ic_gfx_text(16, (uint32_t)y + 28u, DICE[idioma][i], 1, 0xFFB8C0C8u);
        if (i == LETRAS) { strcpy(b, T("LETRAS: ", "LETTERS: ")); p = cifras(b + strlen(b), g.koch); strcpy(p, " / 40"); }
        else if (g.puntos[i]) { p = cifras(b, g.puntos[i]); strcpy(p, T(" PUNTOS, ", " POINTS, ")); p = cifras(b + strlen(b), g.tope[i]); strcpy(p, T(" PPM", " WPM")); }
        else b[0] = 0;
        ic_gfx_text(270, (uint32_t)y + 14u, b, i == LETRAS ? 2 : 1, AMAR);
    }
}
static void ajustes(void)
{
    static const char *const E[5] = { "VELOCIDAD AL EMPEZAR", "PAUSAS LARGAS", "TONO", "VOLUMEN", "IDIOMA" }, *const I[5] = { "STARTING SPEED", "LONGER GAPS", "TONE", "VOLUME", "LANGUAGE" };
    ic_gfx_fill(0, 0, 480, 272, NEGRO);
    ic_gfx_text(8, 9, T("AJUSTES", "SETTINGS"), 3, AMAR);
    boton(376, 2, 100, 32, T("VOLVER", "BACK"), 2, 0);
    for (uint32_t i = 0; i < 5u; i++) {
        char b[16], *p;
        const int y = (int)(40u + 46u * i);
        ic_gfx_text(8, (uint32_t)y + 14u, idioma ? I[i] : E[i], 2, BLANCO);
        if (i == 0) { p = cifras(b, g.ppm); strcpy(p, T(" PPM", " WPM")); }
        else if (i == 1) strcpy(b, g.ef ? T("SI", "YES") : "NO");
        else if (i == 2) { p = cifras(b, g.hz); strcpy(p, " HZ"); }
        else if (i == 3) cifras(b, g.vol);
        else strcpy(b, idioma ? "ENGLISH" : "ESPA\xD1" "OL");
        boton(270, y, 52, 42, "-", 3, 0);
        centro(324, 98, y + 14, b, 2, AMAR);
        boton(424, y, 52, 42, "+", 3, 0);
    }
}
static void cambia(uint32_t i, int d)
{
    if (i == 0) g.ppm = d > 0 ? g.ppm < 50u ? g.ppm + 1u : 50u : g.ppm > 5u ? g.ppm - 1u : 5u;
    if (i == 1) g.ef ^= 1u;
    if (i == 2) g.hz = d > 0 ? g.hz < 900u ? g.hz + 25u : 900u : g.hz > 400u ? g.hz - 25u : 400u;
    if (i == 3) { g.vol = d > 0 ? g.vol < 4u ? g.vol + 1u : 4u : g.vol ? g.vol - 1u : 0u; son_vol = g.vol; }
    if (i == 4) { idioma ^= 1u; guarda_idioma = 1; }
    guarda = 1;
    Son_Nota1(g.hz, 150, SON_SENO);
    ajustes();
}

void Ay_Boton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *t) { boton((int)x, (int)y, (int)w, (int)h, t, 2, 0); }
static void pinta_ayuda(void)
{
    pag = 4;
    ic_gfx_fill(0, 0, 480, 272, NEGRO);
    ic_gfx_text(8, 6, T("AYUDA", "HELP"), 2, GRIS);
    for (uint32_t i = 0; !Ay_Dibuja(i, 1, 1); i++) {}
}

/* ---- dedo y teclas ---- */
static struct { int16_t x, y; } q[8];
static uint32_t qw, qr, dedo, salir;
void on_touch(void)
{
    uint32_t x = 0, y = 0;
    const uint32_t t = (uint32_t)ic_touch(&x, &y);
    if (t && !dedo && m_on && !ic_launcher_open() && qw - qr < 8u) {
        q[qw % 8u].x = (int16_t)x;
        q[qw++ % 8u].y = (int16_t)y;
    }
    dedo = t;
}
uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    if (!m_on)
        return k;
    if (k && k != prev && k == IC_KEY_EXIT)
        salir = 1;
    prev = k;
    return 0;
}
static void cierra(void) { m_on = 0; son_on = 0; Son_Calla(); pag = 0; repinta = 1; }
static void a_menu(void) { Son_Calla(); pag = 0; repinta = 1; }
static void pulsa(char c)
{
    if (est == E_CORRIGE || (modo != PILEUP && est == E_ANTES)) return;
    if (c == '<') { if (n_esc) esc[--n_esc] = 0; linea(); return; }
    if (!vale(c) || n_esc > 10u) return;
    esc[n_esc++] = c;
    esc[n_esc] = 0;
    linea();
    if (modo == LETRAS) responde();
}
static void toca(int x, int y)
{
    if (pag == 0) {
        if (y < 36) { if (x >= 374) cierra(); else if (x >= 268) { pag = 3; ajustes(); } else if (x >= 162) { Ay_Abre(); pinta_ayuda(); } return; }
        if (y < 40 || (uint32_t)(y - 40) / 46u >= MODOS) return;
        modo = (uint32_t)(y - 40) / 46u;
        pag = 1;
        empieza();
    } else if (pag == 2) {
        if (y < 190 || ahora - est_ms < 500u) return;
        if (x < 240) { pag = 1; empieza(); } else a_menu();
    } else if (pag == 4) {
        const int r = Ay_Toca((uint32_t)x, (uint32_t)y);
        if (r == AY_SALE) a_menu(); else if (r == AY_PINTA) pinta_ayuda();
    } else if (pag == 3) {
        if (y < 36) { if (x >= 374) a_menu(); return; }
        if (y >= 40 && (y - 40) / 46 < 5 && (x >= 420 || (x >= 266 && x < 326))) cambia((uint32_t)(y - 40) / 46u, x >= 420 ? 1 : -1);
    } else if (y < 24) {
        if (x >= 423) { if (hechos) resultado(); else a_menu(); }
        else if (x >= 366 && modo == PILEUP) for (uint32_t i = 0; i < 3u; i++) { pu_calla[i] = 0; pu_ms[i] = ahora + rnd(900); }
        else if (x >= 366 && est == E_SUENA) { repes++; suena(); }
    } else if (y >= 124) {
        const int f = (y - 126 < 0 ? 0 : y - 126) / 36, c = (x < 2 ? 0 : x - 2) / 48;
        if (f > 3 || c > 9) return;
        if (f < 3 || c < 7) { pulsa(FILAS[f][c]); return; }
        if (modo == LETRAS) { pulsa(c == 7 ? '.' : c == 8 ? ',' : '?'); return; }
        if (c == 7) pulsa('<');
        else if (modo == PILEUP) pu_responde();
        else if (est == E_SUENA && n_esc) responde();
        else if (est == E_SUENA) { repes++; suena(); }
    }
}

static void partida(void)
{
    static uint32_t s_ms;
    if (luz != son_raya) {                               /* la luz va con el tono */
        luz = son_raya;
        ic_gfx_circle(30, 60, 14, luz ? AMAR : OSCURO, 1);
    }
    const char *const a = g.vol ? Son_Aviso() : T("VOLUMEN A CERO: MIRA AJUSTES", "VOLUME IS ZERO: SEE SETTINGS");
    if (a[0] && a[0] + a[4] != dicho[1]) { dicho[1] = (char)(a[0] + a[4]); nota(a, NARAN); }
    if (!a[0] && dicho[1]) { dicho[1] = 0; nota("", GRIS); }
    if (!Son_Suena()) {                                  /* sin sonido no se empieza, ni corre el tiempo */
        if (modo == PILEUP) for (uint32_t i = 0; i < 3u; i++) if ((int32_t)(pu_ms[i] - ahora) < 300) pu_ms[i] = ahora + 300u + 200u * i;
        if (est == E_ANTES) est_ms = ahora + 300u;
        if (modo == PILEUP) { static uint32_t v; const uint32_t d = ahora - v; v = ahora; if (d < 200u) fin_ms += d; }
        return;
    }
    if (modo == PILEUP) {
        if (ahora - s_ms > 500u) { s_ms = ahora; estado(); }
        if ((int32_t)(ahora - fin_ms) >= 0) { resultado(); return; }
        for (uint32_t i = 0; i < 3u; i++)
            if ((int32_t)(ahora - pu_ms[i]) >= 0) {
                Son_Morse(i, pu[i], pu_ppm[i], 0, pu_hz[i], 45u + 15u * ((i + pu_n) % 3u));
                pu_n++;
                pu_calla[i] = 0;
                pu_ms[i] = ahora + 14000u * (uint32_t)strlen(pu[i]) / pu_ppm[i] + 1500u + rnd(4000);
            }
        return;
    }
    if ((int32_t)(ahora - est_ms) < 0)
        return;
    if (est == E_ANTES) {
        est = E_SUENA;
        linea();
        suena();
    } else if (est == E_CORRIGE) {
        if (hechos >= TOTAL && modo != LETRAS) { resultado(); return; }
        nota("", GRIS);
        nuevo();
    }
}

void on_tick(void)
{
    static uint32_t started, ui_ok, epoch, shown, b0, h0, resto, seco;
    if (!started) {
        started = 1;
        ic_log_u32("morse.hilo", ic_thread_start(worker, 0, 12288));
    }
    if (!ui_ok)                               /* con la lista de apps aun en pantalla dice que no: se pide otra vez */
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
    const uint32_t db = bloques - b0, dh = ms_hilo - h0;
    b0 += db;
    h0 += dh;
    seco = db ? 0u : seco + dh;
    resto += db * 3u;
    uint32_t dt = resto / 4u;
    resto &= 3u;
    if (seco > 200u)
        dt = dh;
    ahora += dt;
    sem += dt * 2654435761u;
    if (!sem) sem = 1;
    Son_Tick(ahora);
    if (!listo || !ui_ok || ic_launcher_open())
        return;
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        shown = 0;
        repinta = 1;
        if (pag == 1u) pag = 0;                          /* con la lista de apps encima, la partida se deja */
    }
    if (m_on && shown && !ic_input_grabbed())
        cierra();
    if (m_on && salir) {
        if (pag == 4u && Ay_Atras() == AY_PINTA) pinta_ayuda(); else if (pag) a_menu(); else cierra();
    }
    salir = 0;
    if (!m_on) {
        if (shown) { ic_input_grab(0); ic_overlay_show(0); shown = 0; }
        repinta = 1;
        qr = qw;
        return;
    }
    son_on = 1;
    if (repinta) {
        repinta = 0;
        if (!shown) ic_input_grab(1);
        if (pag == 3u) ajustes(); else if (pag == 4u) pinta_ayuda(); else { pag = 0; menu(); }
        if (!shown) { ic_overlay_window(0, 272); ic_overlay_show(1); shown = 1; }
        return;
    }
    if (qr != qw) {
        const uint32_t i = qr++ % 8u;
        toca(q[i].x, q[i].y);
        return;
    }
    if (pag == 1u)
        partida();
}
void on_launch(void)
{
    if (m_on) cierra();
    else { m_on = 1; pag = 0; repinta = 1; }
    ic_log(m_on ? "morse.on" : "morse.off");
}
void on_stop(void)
{
    m_on = son_on = 0;
    Son_Calla();
    ic_sound_stop();
    ic_input_grab(0);
    ic_log("morse.stop");
}
