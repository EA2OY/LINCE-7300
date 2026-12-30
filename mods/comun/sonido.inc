/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: sonido por el altavoz. Se incluye en una fuente de cada app. */
#include "sonido.h"
#include "datos.h"
#include <string.h>
#include "ic705.h"

#define SON_S 300u                                       /* lo que dura el WAV; despues se vuelve a empezar */
static const char SON_WAV[] = "C:\\IC-705\\LINCESON.WAV";
volatile uint32_t son_on, son_vol = 2, son_raya;
static volatile uint32_t s_hay;                          /* 0 sin mirar, 1 listo, 2 la SD no deja */
static uint32_t s_prox, s_ms, s_desde, s_mal;                           /* s_mal: 1 VOX, 2 la radio no lo admite */

/* cuarto de onda, 0..127 */
static const int8_t SEN[17] = { 0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127 };
static int32_t seno(uint32_t f)                          /* fase de 32 bits */
{
    const uint32_t q = f >> 30, k = f >> 26 & 15u, r = f >> 18 & 255u;
    const int32_t a = q & 1u ? SEN[16u - k] : SEN[k], b = q & 1u ? SEN[15u - k] : SEN[k + 1u], v = a * 256 + (b - a) * (int32_t)r;
    return q & 2u ? -v : v;
}
static uint32_t paso_hz(uint32_t hz) { return hz * 536871u; }     /* 2^32 / 8000 */

/* ---- efectos y musica ---- */
#define COLA 32u
static Son_Nota cola[COLA];
static volatile uint32_t c_w, c_r, c_forma, c_corta;
static const Son_Nota *volatile mus;
static volatile uint32_t mus_pct = 100, mus_nueva;

void Son_Nota1(uint32_t hz, uint32_t ms, uint32_t forma)
{
    const Son_Nota n[2] = { { (uint16_t)hz, (uint16_t)ms }, { 0, 0 } };
    Son_Notas(n, forma);
}
void Son_Notas(const Son_Nota *n, uint32_t forma)
{
    if (!son_on)
        return;
    uint32_t w = c_w;
    c_corta = w;                                         /* lo que quede de antes no suena */
    c_forma = forma;
    for (uint32_t i = 0; n[i].ms && i < COLA - 2u; i++)
        cola[w++ % COLA] = n[i];
    c_w = w;
}
void Son_Musica(const Son_Nota *n, uint32_t pct) { mus_pct = pct ? pct : 100u; if (n != mus) { mus = n; mus_nueva = 1; } }

#ifdef SON_RICO
volatile uint32_t son_espera, son_quieto;
static const uint16_t SON_H7[12] = { 2093, 2217, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951 };
static const char *volatile ac_s;
static volatile uint32_t ac_t;
static volatile int32_t ac_ini;
void Son_Acomp(const char *ac, uint32_t corchea, int32_t ini) { ac_s = 0; ac_t = corchea * 8u; ac_ini = ini; ac_s = ac; }
static uint32_t ac_tono(char c, int *menor)              /* 0..11; 12: no suena */
{
    static const uint8_t S[8] = { 9, 10, 0, 2, 4, 5, 7, 11 };
    *menor = c >= 'a';
    if (*menor) c = (char)(c - 32);
    return c >= 'A' && c <= 'H' ? S[c - 'A'] : 12u;
}
/* bajo y acorde alternados, como un acordeon; mt: muestras desde el principio de la melodia */
static int32_t acompana(uint32_t mt)
{
    static uint32_t antes = 99999u, fa, fb, fc, ia, ib, ic, az = 0x2345678u;
    const char *const s = ac_s;
    const uint32_t t = ac_t;
    if (!s || !t || !s[0])
        return 0;
    const int32_t k = (int32_t)(mt / t) - ac_ini;
    if (k < 0)
        return 0;
    const uint32_t r = mt % t;
    if ((uint32_t)k != antes) {
        antes = (uint32_t)k;
        int menor;
        const uint32_t n = (uint32_t)strlen(s), a = ac_tono(s[(uint32_t)k / 4u % n], &menor);
        ia = ib = ic = 0;
        if (a < 12u) {
            if (!(k & 1)) ia = paso_hz((uint32_t)SON_H7[k & 2 ? (a + 7u) % 12u : a] >> 4);
            else { ib = paso_hz((uint32_t)SON_H7[(a + (menor ? 3u : 4u)) % 12u] >> 3); ic = paso_hz((uint32_t)SON_H7[(a + 7u) % 12u] >> 3); }
        }
    }
    const int32_t e = (int32_t)((t - r) * 256u / t);
    int32_t v = 0;
    if (ia) { fa += ia; v += (int32_t)(fa >> 31 ? fa >> 16 ^ 0xFFFFu : fa >> 16) * 3000 / 16384 - 3000; }      /* triangulo */
    if (ib) {
        fb += ib; fc += ic;
        v += (fb >> 31 ? 900 : -900) + (fc >> 31 ? 900 : -900);
        if (r < 160u) { az = az >> 1 ^ (-(az & 1u) & 0xD0000001u); v += az & 1u ? 700 : -700; }
    }
    return v * e / 256;
}
#endif

/* ---- morse ---- */
static const char *const COD[43] = {                     /* de '0' a 'Z' */
    "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----.", 0, 0, 0, "-...-", 0, "..--..", 0,
    ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-",
    "..-", "...-", ".--", "-..-", "-.--", "--.." };
const char *Son_Codigo(char c)
{
    if (c == '/') return "-..-.";
    if (c == '.') return ".-.-.-";
    if (c == ',') return "--..--";
    return c >= '0' && c <= 'Z' ? COD[c - '0'] : 0;
}
static struct {
    char t[40];
    volatile uint32_t va;
    uint32_t i, k, queda, tono, fase, inc, env, vol, punto, hueco;       /* hueco: entre letras, en muestras; entre palabras, 7/3 */
} mo[SON_VOCES];

void Son_Morse(uint32_t v, const char *t, uint32_t ppm, uint32_t ef, uint32_t hz, uint32_t vol)
{
    if (v >= SON_VOCES || !ppm)
        return;
    mo[v].va = 0;
    __asm__ volatile ("" ::: "memory");
    strncpy(mo[v].t, t, sizeof mo[v].t - 1u);
    mo[v].t[sizeof mo[v].t - 1u] = 0;
    mo[v].punto = 9600u / ppm;                           /* 1,2 s / ppm, a 8 kHz */
    /* PARIS: 31 puntos de letra y 19 de pausas; las pausas se llevan lo que falta hasta la velocidad efectiva */
    mo[v].hueco = !ef || ef >= ppm ? 3u * mo[v].punto : 3u * ((480000u / ef - 31u * mo[v].punto) / 19u);
    mo[v].i = mo[v].k = mo[v].tono = mo[v].env = mo[v].fase = 0;
    mo[v].queda = 800;                                   /* 0,1 s antes de empezar */
    mo[v].inc = paso_hz(hz);
    mo[v].vol = vol;
    __asm__ volatile ("" ::: "memory");
    mo[v].va = 1;
}
int Son_MorseBusy(void) { return mo[0].va || mo[1].va || mo[2].va; }

static int32_t manipula(uint32_t v)
{
    if (!mo[v].queda) {                                  /* que toca ahora */
        const char *const c = mo[v].t[mo[v].i] ? Son_Codigo(mo[v].t[mo[v].i]) : 0;
        if (mo[v].tono) {                                /* acaba un punto o una raya */
            mo[v].tono = 0;
            mo[v].k++;
            if (c && c[mo[v].k]) {
                mo[v].queda = mo[v].punto;
            } else {
                mo[v].queda = mo[v].hueco;
                mo[v].i++;
                mo[v].k = 0;
            }
        } else if (!mo[v].t[mo[v].i]) {
            mo[v].va = 0;
            return 0;
        } else if (!c) {                                 /* espacio */
            mo[v].queda = mo[v].hueco * 4u / 3u;
            mo[v].i++;
        } else {
            mo[v].tono = 1;
            mo[v].queda = c[mo[v].k] == '-' ? 3u * mo[v].punto : mo[v].punto;
        }
    }
    if (mo[v].queda)
        mo[v].queda--;
    if (mo[v].tono ? mo[v].env < 40u : mo[v].env > 0u)   /* 5 ms de subida y bajada: sin chasquidos */
        mo[v].env += mo[v].tono ? 1u : (uint32_t)-1;
    mo[v].fase += mo[v].inc;
    return seno(mo[v].fase) / 4 * (int32_t)(mo[v].env * mo[v].vol) / 4000;
}

void Son_Calla(void)
{
    c_corta = c_w;
    mus = 0;
    for (uint32_t i = 0; i < SON_VOCES; i++)
        mo[i].va = 0;
    son_raya = 0;
}

/* ---- las muestras: 6 cada vez, a 8 kHz, en un hilo de la radio ---- */
void on_play(int16_t *s)
{
    static uint32_t f1, i1, q1, f2, i2, q2, mi, az = 0x1234567u, sil;
    static const int16_t V[5] = { 0, 40, 100, 180, 256 };
#ifdef SON_RICO
    static uint32_t mq, espera, f3;
#endif
    const int32_t vol = V[son_vol > 4u ? 4u : son_vol];
    if (mus_nueva) {
        mus_nueva = 0;
        mi = q2 = 0;
#ifdef SON_RICO
        i2 = sil = mq = 0;
        q2 = espera = son_espera * 8u;
        son_espera = 0;
#endif
    }
    if ((int32_t)(c_corta - c_r) > 0) {
        c_r = c_corta;
        q1 = 0;
    }
    uint32_t raya = 0;
    for (uint32_t k = 0; k < IC_SOUND_BLOCK; k++) {
        int32_t v = 0;
        if (!q1 && c_r != c_w) {
            const Son_Nota n = cola[c_r % COLA];
            c_r++;
            i1 = paso_hz(n.hz);
            q1 = n.ms * 8u;
        }
        if (q1) {
            q1--;
            f1 += i1;
            if (i1) {
                if (c_forma == SON_RUIDO) {
                    if (f1 < i1)
                        az = az >> 1 ^ (-(az & 1u) & 0xD0000001u);
                    v += (az & 1u ? 9000 : -9000);
                } else {
                    v += c_forma == SON_SQ ? (f1 >> 31 ? 6000 : -6000) : seno(f1) / 3;
                }
            }
        }
        const Son_Nota *const m = mus;
#ifdef SON_RICO
        if (son_quieto) {
            s[k] = (int16_t)(v * vol / 256);
            continue;
        }
        v += Son_Grabado();
#endif
        if (m) {
            if (!q2) {
                if (!m[mi].ms) {
                    mi = 0;
#ifdef SON_RICO
                    mq = 0;
#endif
                }
                i2 = paso_hz(m[mi].hz);
                q2 = sil = m[mi].ms * 800u / mus_pct;
                mi++;
            }
            q2--;
            f2 += i2;
#ifdef SON_RICO
            if (espera) {
                espera--;
            } else {
                mq += mus_pct;
                v += acompana(mq / 100u);
            }
            f3 += i2 + i2 / 256u;                        /* dos voces casi iguales, que se van apagando: menos pito */
            if (i2 && q2 > sil / 10u)
                v += (((f2 >> 30) == 0u ? 3300 : -1100) + ((f3 >> 31) ? 900 : -900)) * (int32_t)(96u + 160u * (q2 >> 2) / (sil / 4u + 1u)) / 256;
#else
            if (i2 && q2 > sil / 8u)                     /* un poco picado: que se distingan dos notas iguales */
                v += (f2 >> 30) == 0u ? 3600 : -1200;
#endif
        }
        for (uint32_t j = 0; j < SON_VOCES; j++)
            if (mo[j].va) {
                v += manipula(j);
                raya |= mo[j].tono;
            }
        v = v * vol / 256;
        s[k] = (int16_t)(v > 30000 ? 30000 : v < -30000 ? -30000 : v);
    }
    son_raya = raya;
}

/* ---- el WAV y la radio ---- */
void Son_Hilo(void)
{
    static const uint8_t cab[44] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0,
                                     0x40, 0x1F, 0, 0, 0x80, 0x3E, 0, 0, 2, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0 };
    static uint8_t b[512];                               /* se escribe una sola vez: sitio antes que prisa */
    const uint32_t n = SON_S * 16000u;
    if (s_hay || !son_on)
        return;
    int f = ic_file_open(SON_WAV, 0);
    if (f >= 0) {                                        /* esta, y entero? */
        const int ok = ic_file_seek(f, 44u + n - 2u) >= 0 && ic_file_read(f, b, 4) == 2;
        ic_file_close(f);
        if (ok) {
            s_hay = 1;
            return;
        }
        ic_file_delete(SON_WAV);
    }
    memset(b, 0, sizeof b);
    memcpy(b, cab, sizeof cab);
    for (uint32_t i = 0; i < 4u; i++) {
        b[4u + i] = (uint8_t)((n + 36u) >> 8u * i);
        b[40u + i] = (uint8_t)(n >> 8u * i);
    }
    f = ic_file_open(SON_WAV, 1);
    int ok = f >= 0 && ic_file_write(f, b, 44) == 44;
    memset(b, 0, 44);
    for (uint32_t k = n; ok && k;) {
        if (ic_module_stopping())                        /* a medias: la proxima vez se rehace */
            ok = 0;
        const uint32_t t = k < sizeof b ? k : sizeof b;
        ok = ok && ic_file_write(f, b, t) == (int)t;
        k -= t;
    }
    if (f >= 0)
        ok = ic_file_close(f) == 0 && ok;
    if (!ok)
        ic_file_delete(SON_WAV);
    ic_log_u32("son.wav", (uint32_t)ok);
    s_hay = ok ? 1u : 2u;
}

int Son_Suena(void) { return ic_sound_state() == 1; }

void Son_Tick(uint32_t ms)
{
    const int st = ic_sound_state();
    s_ms = ms;
    if (st == 1) {
        s_mal = 0;
        if (!son_on)
            ic_sound_stop();
        return;
    }
    if (st == IC_SOUND_E_VOX)
        s_mal = 1;
    if (!son_on || s_hay != 1u || (int32_t)(ms - s_prox) < 0)
        return;
    s_prox = ms + 1000u;
    s_desde = ms;
    const int r = ic_sound_start(SON_WAV);
    s_mal = r == 1 || r == IC_SOUND_E_BUSY ? 0u : r == IC_SOUND_E_VOX ? 1u : 2u;
    ic_log_u32("son.empieza", (uint32_t)r);
}

void Son_Fresco(void)
{
    if (Son_Suena() && s_ms - s_desde > (SON_S - 60u) * 1000u) {
        ic_sound_stop();
        s_prox = s_ms + 200u;
    }
}

const char *Son_Aviso(void)
{
    if (!son_on || Son_Suena())
        return "";
    return s_hay == 2u ? T("SIN SONIDO: LA SD NO DEJA", "NO SOUND: SD CARD ERROR") : s_mal == 1u ? T("SIN SONIDO: QUITA EL VOX", "NO SOUND: TURN VOX OFF")
         : s_mal ? T("LA RADIO NO DEJA SONAR", "RADIO REFUSED THE SOUND") : s_hay ? "" : T("PREPARANDO EL SONIDO...", "PREPARING SOUND...");
}
