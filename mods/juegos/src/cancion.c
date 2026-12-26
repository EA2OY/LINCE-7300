/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: canciones de BLOQUES.
 * Quien juega puede poner las suyas en la SD, carpeta IC-7300, de dos maneras; la que falte es la de fabrica:
 * - Grabadas, en WAV sin comprimir, de 8 o 16 bits (mejor mono y a 8000 Hz): BLOQUES1 a BLOQUES4 (niveles, se turnan), BLOQINI (antes de empezar),
 *   BLOQFASE (nivel superado), BLOQBAIL (a las 30 y a las 50 lineas) y BLOQFIN (fin de partida).
 * - En BLOQUES.TXT, una por linea, en RTTTL: NIVEL1 a NIVEL4, FASE y FIN. */
#include "cancion.h"
#include "juego.h"
#include <string.h>
#define TXT 6144u
#define NOTAS 400u
static const char F_CAN[] = "C:\\IC-705\\BLOQUES.TXT";
static char *txt;
static volatile uint32_t hay;

/* NIVEL1, NIVEL2, FASE y FIN: EA2OY. NIVEL3: Kalinka, Ivan Larionov (1860). NIVEL4: Troika, danza popular rusa. Los arreglos, propios */
static const char *const DE[] = {
    "NIVEL1:d=8,o=5,b=140:a4,e,a4,e,d,c,4b4,g4,d,g4,d,c,b4,4a4,a4,c,e,a,g,f,4e,d,f,e,d,c,b4,4a4,"
    "a4,e,a4,e,d,c,4b4,g4,d,g4,d,c,b4,4a4,a4,c,e,a,g,f,4e,d,f,e,g#4,2a4,"
    "4f,e,d,4e,d,c,4d,c,b4,4c,b4,a4,g#4,b4,d,f,4e,4d,c,b4,a4,g#4,2a4,"
    "a,a,g,e,4f,4d,g,g,f,d,4e,4c,f,e,d,c,b4,c,d,b4,4a4,4g#4,2a4",
    "NIVEL2:d=8,o=5,b=150:4d,a4,d,e,f,4e,4c,g4,c,d,e,4d,f,f,g,a,4g,f,e,d,c#,e,c#,2d,"
    "a,a,a,g,4f,4a,g,g,g,f,4e,4g,f,e,d,c#,d,e,f,g,4a,4c#,2d,"
    "4a#4,a#4,d,4f,4d,4a4,a4,d,4f,4d,e,d,c#,a#4,4a4,4c#,d,a4,f4,a4,2d",
    "NIVEL3:d=8,o=5,b=132:4e,4d,b4,c,4d,b4,c,4d,c,b4,4a4,4e,d.,16c,b4,c,4d,b4,c,4d,c,b4,4a4,"
    "4e,4d,b4,c,4d,b4,c,4d,c,b4,4a4,4e,d.,16c,b4,c,4d,b4,c,4d,c,b4,2a4,"
    "2g,e,g,f,16e,16c,4c,4g4,e,g,f,16e,16d,4c,4g4,4g4,a4,b4,d,c,b4,a4,4g4,4g,2g,"
    "e,g,f,16e,16d,4c,4a4,e,g,f,16e,16d,4c,4g4,4a4,a4,b4,d,c,b4,a4,4g,4f,2e,4p",
    "NIVEL4:d=8,o=4,b=140:d,4a,g,4f,4e,4d,4c#,4d,4a3,a3,4a,g,4f,4e,4d,4c#,2d,c,4c5,a#,4a#,4a,p,4a,g,4g,4f,f,e,f,g,4a,4a3,4f,4e,2d,"
    "f5.,16e5,f5.,16e5,4f5,4d5,4e5,4e5,4e5,4c#5,2d5,e5,f5,e5,d5,2c#5,2a,"
    "f5.,16e5,f5.,16e5,4f5,e5,f5,4g5,4g5,4g5,f5,e5,4f5,4a5,4e5,4a5,d5.,16e5,d5,c#5,2d5",
    "FASE:d=16,o=5,b=140:a4,c,e,a,8g,8e,8a,8b,4a",
    "FIN:d=8,o=5,b=110:a,e,c,a4,d,b4,g#4,e4,2a4" };

static void wav_mira(void);
static Son_Nota *notas;                                  /* dos canciones: la que suena no se toca */
void Can_Carga(void)
{
    notas = ic_alloc(2u * NOTAS * sizeof *notas);
    txt = ic_alloc(TXT + 4u);
    wav_mira();
    if (!txt)
        return;
    const int f = ic_file_open(F_CAN, 0);
    if (f < 0)
        return;
    uint32_t n = 0;
    for (int r; n < TXT && (r = ic_file_read(f, txt + n, TXT - n)) > 0;)
        n += (uint32_t)r;
    ic_file_close(f);
    txt[n] = 0;
    __asm__ volatile ("" ::: "memory");
    hay = 1;
    ic_log_u32("bloques.canciones", n);
}

static char alta(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
static int fin(char c) { return !c || c == '\n' || c == '\r'; }
static uint32_t num(const char **p)
{
    uint32_t n = 0;
    while (**p >= '0' && **p <= '9') {
        if (n < 10000u)
            n = n * 10u + (uint32_t)(**p - '0');
        ++*p;
    }
    return n;
}

/* una linea RTTTL a notas; 0 si no se entiende */
static uint32_t lee(const char *p, Son_Nota *o, uint32_t max)
{
    static const uint16_t H7[12] = { 2093, 2217, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951 };
    static const uint8_t DEL_A[7] = { 9, 11, 0, 2, 4, 5, 7 };
    uint32_t d = 4, oc = 6, b = 63, n = 0;
    while (!fin(*p) && *p != ':')
        p++;
    if (*p != ':')
        return 0;
    for (p++; !fin(*p) && *p != ':';) {                  /* lo que vale mientras no se diga otra cosa */
        const char k = alta(*p++);
        if (*p != '=')
            continue;
        p++;
        const uint32_t v = num(&p);
        if (k == 'D') d = v;
        if (k == 'O') oc = v;
        if (k == 'B') b = v;
    }
    if (*p != ':' || !d || d > 64u || b < 20u || b > 900u)
        return 0;
    p++;
    while (!fin(*p) && n + 1u < max) {
        while (*p == ' ' || *p == ',')
            p++;
        if (fin(*p))
            break;
        uint32_t dd = num(&p), oo = oc, punto = 0;
        const char k = alta(*p);
        int s = -1;
        if (!dd || dd > 64u)
            dd = d;
        if (k == 'H') s = 11;
        else if (k >= 'A' && k <= 'G') s = DEL_A[k - 'A'];
        else if (k != 'P')
            return 0;
        for (p++; !fin(*p) && *p != ','; p++) {
            if (*p == '#' || *p == '_') s++;
            else if (*p == '.') punto = 1;
            else if (*p >= '0' && *p <= '9') oo = (uint32_t)(*p - '0');
            else if (*p != ' ') return 0;
        }
        if (s > 11 && k != 'P') { s -= 12; oo++; }
        if (oo < 1u || oo > 8u)
            return 0;
        const uint32_t ms = 240000u / (b * dd) * (punto ? 3u : 2u) / 2u;
        o[n].hz = (uint16_t)(k == 'P' ? 0u : oo > 7u ? H7[s] * 2u : (uint32_t)H7[s] >> (7u - oo));
        o[n++].ms = (uint16_t)(ms ? ms : 1u);
    }
    o[n].hz = o[n].ms = 0;
    return n;
}

/* ---- los WAV: el hilo lee la tarjeta y deja un segundo de sonido por delante ---- */
enum { W_N1, W_N2, W_N3, W_N4, W_INI, W_FASE, W_BAIL, W_FIN, W_NADA };
static const char *const WAV[W_NADA] = { "BLOQUES1", "BLOQUES2", "BLOQUES3", "BLOQUES4", "BLOQINI", "BLOQFASE", "BLOQBAIL", "BLOQFIN" };
#define ANILLO 8192u
static int16_t *anillo;
static uint8_t *leido;
static volatile uint32_t w_w, w_r, w_on, w_hay, w_pide = W_NADA, w_luego = W_NADA, w_vez, w_acaba, w_falta;
static uint32_t tras = 99u;                              /* la de fabrica que va detras de un WAV corto */

int32_t Son_Grabado(void)
{
    if (!w_on)
        return 0;
    if (w_r == w_w) {
        w_falta++;
        return 0;
    }
    const int32_t v = anillo[w_r % ANILLO];
    w_r++;
    return v * 5 / 8;
}

static struct { int f; uint32_t ini, len, queda, hz, can, by, ac, n; int32_t suma; uint32_t cual, luego, vez; } w = { -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, W_NADA, W_NADA, 0 };
static uint32_t le(const uint8_t *p, uint32_t n) { uint32_t v = 0; while (n--) v = v << 8 | p[n]; return v; }
static uint32_t traga(uint8_t *b, uint32_t n)            /* hasta tener n bytes, o el final */
{
    uint32_t k = 0;
    for (int r; k < n && (r = ic_file_read(w.f, b + k, n - k)) > 0;)
        k += (uint32_t)r;
    return k;
}
static void wav_cierra(void) { if (w.f >= 0) ic_file_close(w.f); w.f = -1; }
static int wav_abre(uint32_t cual)
{
    char n[32] = "C:\\IC-705\\";
    uint8_t b[24];
    uint32_t at = 12;
    wav_cierra();
    if (cual >= W_NADA)
        return 0;
    strcat(strcat(n, WAV[cual]), ".WAV");
    w.f = ic_file_open(n, 0);
    if (w.f < 0)
        return 0;
    w.hz = w.can = 0;
    if (traga(b, 12) == 12u && !memcmp(b, "RIFF", 4) && !memcmp(b + 8, "WAVE", 4))
        for (uint32_t i = 0; i < 12u; i++) {             /* los trozos del archivo, hasta el del sonido */
            if (ic_file_seek(w.f, at) < 0 || traga(b, 8) != 8u)
                break;
            const uint32_t l = le(b + 4, 4);
            at += 8u;
            if (!memcmp(b, "fmt ", 4)) {
                if (l < 16u || traga(b, 16) != 16u || (le(b, 2) != 1u && le(b, 2) != 0xFFFEu) || (le(b + 14, 2) != 16u && le(b + 14, 2) != 8u))
                    break;
                w.can = le(b + 2, 2);
                w.hz = le(b + 4, 4);
                w.by = le(b + 14, 2) / 8u;
            } else if (!memcmp(b, "data", 4)) {
                if ((w.can != 1u && w.can != 2u) || w.hz < 8000u || w.hz > 48000u || l < 800u)
                    break;
                w.ini = at;
                w.len = w.queda = l - l % (w.by * w.can);
                w.ac = w.n = 0;
                w.suma = 0;
                w.cual = cual;
                return 1;
            }
            if (l > 0x10000000u)
                break;
            at += l + (l & 1u);
        }
    wav_cierra();
    return 0;
}
static int32_t muestra(uint32_t i) { return w.by == 1u ? ((int32_t)leido[i] - 128) * 256 : (int16_t)le(leido + i, 2); }      /* los de 8 bits van de 0 a 255 */
/* un trozo mas al anillo, a 8 kHz y en mono; 0: se acabo */
static int wav_sigue(int vuelve)
{
    uint32_t t = w.queda < 2048u ? w.queda : 2048u;
    if (!t) {
        if (!vuelve || ic_file_seek(w.f, w.ini) < 0)
            return 0;
        w.queda = w.len;
        t = w.len < 2048u ? w.len : 2048u;
    }
    const uint32_t n = traga(leido, t);
    w.queda = n == t ? w.queda - t : 0u;                 /* mas corto de lo que dice: ahi acaba */
    if (n < w.by * w.can)
        return 0;
    for (uint32_t i = 0; i + w.by * w.can <= n; i += w.by * w.can) {
        int32_t v = muestra(i);
        if (w.can == 2u)
            v = (v + muestra(i + w.by)) / 2;
        w.suma += v;
        w.n++;
        w.ac += 8000u;
        if (w.ac >= w.hz) {
            w.ac -= w.hz;
            anillo[w_w % ANILLO] = (int16_t)(w.suma / (int32_t)w.n);
            __asm__ volatile ("" ::: "memory");
            w_w++;
            w.suma = 0;
            w.n = 0;
        }
    }
    return 1;
}
void Can_Hilo(void)
{
    static uint32_t fin_, falta;
    if (!anillo)
        return;
    if (w.vez != w_vez) {                                /* piden otra: w_on ya esta a 0 */
        w.vez = w_vez;
        w.luego = w_luego;
        fin_ = w_on = 0;
        ic_sleep_ms(3);                                  /* la muestra que estuviera a medias */
        w_w = w_r = 0;
        if (!wav_abre(w_pide) && w_pide < W_NADA)
            fin_ = 1;
    }
    if (w.f >= 0) {
        for (uint32_t k = 0; k < 4u && w_w - w_r < ANILLO - 2100u && w.vez == w_vez; k++)
            if (!wav_sigue(w.cual <= W_INI)) {
                wav_cierra();
                fin_ = 1;
                break;
            }
        if (w.vez == w_vez && !w_on && w_w != w_r)
            w_on = 1;
        if (w.vez != w_vez)
            w_on = 0;
    }
    if (fin_ && w_w == w_r && w.vez == w_vez) {          /* ha sonado entero */
        w_on = 0;
        fin_ = 0;
        const uint32_t l = w.luego;
        w.luego = W_NADA;
        if (l >= W_NADA || !wav_abre(l))
            w_acaba = w.vez;
    }
    if (w_falta != falta && !w_on) { falta = w_falta; ic_log_u32("bloques.falta", falta); }
}
static void wav_pide(uint32_t cual, uint32_t luego) { w_on = 0; w_pide = cual; w_luego = luego; __asm__ volatile ("" ::: "memory"); w_vez++; }
static int tengo(uint32_t cual) { return w_hay >> cual & 1u; }

static uint32_t de_sd;                                   /* la ultima que se ha buscado venia en BLOQUES.TXT */
static uint32_t busca(uint32_t cual, Son_Nota *o, uint32_t max)
{
    de_sd = 0;
    const char *const q = DE[cual];
    if (hay)
        for (const char *p = txt; *p;) {                 /* la de la SD, si se entiende */
            uint32_t i = 0;
            while (*p == ' ' || *p == '\n' || *p == '\r')
                p++;
            while (q[i] != ':' && alta(p[i]) == q[i])
                i++;
            if (q[i] == ':' && p[i] == ':') {
                const uint32_t n = lee(p, o, max);
                if (n) {
                    de_sd = 1;
                    return n;
                }
            }
            while (!fin(*p))
                p++;
        }
    return lee(q, o, max);
}

static void wav_mira(void)                               /* cuales hay */
{
    anillo = ic_alloc(ANILLO * sizeof *anillo);
    leido = ic_alloc(2048);
    if (!anillo || !leido) {
        anillo = 0;
        return;
    }
    for (uint32_t i = 0; i < W_NADA; i++)
        if (wav_abre(i)) {
            w_hay |= 1u << i;
            wav_cierra();
        }
    ic_log_u32("bloques.wav", w_hay);
}

/* los acordes de las cuatro de fabrica, uno por compas de dos partes */
static const char *const ACORDES[4] = { "aEGaaCdaaEGaaCEadaGaEEaaadGCdEEa", "dACddCAddFCCddAdBBddAAdd", "EEEaEEEaEEEaEEEaGCGCGGGGGCaCGadEEE", "ddAdddAdCFdggAAdddAAdEAAddgAdAAd" };
static void fabrica(uint32_t nivel, uint32_t ms)
{
    static uint32_t k;
    const uint32_t c = nivel & 3u;
    if (!notas)
        return;
    k ^= NOTAS;
    Son_Musica(0, 100);
    if (!busca(c, notas + k, NOTAS))
        return;
    static const uint16_t CORCHEA[4] = { 214, 200, 227, 214 };
    static const uint8_t ANTES[4] = { 0, 0, 2, 0 };
    Son_Acomp(de_sd ? "" : ACORDES[c], CORCHEA[c], ANTES[c]);
    son_espera = ms > 5000u ? 5000u : ms;
    Son_Musica(notas + k, 100u + 4u * (nivel > 15u ? 15u : nivel));
}
static void sintonia(uint32_t cual, uint32_t *ms)
{
    static Son_Nota j[31];
    busca(cual, j, 31);
    for (uint32_t i = 0; ms && j[i].ms; i++)
        *ms += j[i].ms;
    Son_Notas(j, SON_SQ);
}

void Can_Calla(void) { tras = 99u; Son_Musica(0, 100); wav_pide(W_NADA, W_NADA); }
void Can_Inicio(void) { if (tengo(W_INI)) wav_pide(W_INI, W_NADA); }
void Can_Nivel(uint32_t nivel, int como)
{
    const uint32_t c = nivel & 3u, corta = como == 1 ? W_FASE : como == 2 ? W_BAIL : W_NADA;
    uint32_t ms = 0;
    Can_Calla();
    if (corta < W_NADA && tengo(corta)) {
        wav_pide(corta, tengo(c) ? c : W_NADA);
        if (!tengo(c))
            tras = nivel;
        return;
    }
    if (como)
        sintonia(4, &ms);
    if (tengo(c))
        wav_pide(c, W_NADA);
    else
        fabrica(nivel, ms);
}
void Can_Fin(void)
{
    Can_Calla();
    if (tengo(W_FIN))
        wav_pide(W_FIN, W_NADA);
    else
        sintonia(5, 0);
}
void Can_Tick(void)
{
    if (w_acaba == w_vez && w_vez) {
        w_acaba = 0;
        if (tras != 99u) { const uint32_t n = tras; tras = 99u; fabrica(n, 0); }
    }
}
