/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - receptor RTTY y PSK31 / PSK63.
 *
 * Buscar: el espectro medio de unos dos segundos (2,93 Hz por casilla) da las candidatas: dos tonos a 170 Hz, o una
 * banda del ancho de la senal. Se prueba la mejor, y si en un rato no da un texto con sentido se aparta y se prueba otra.
 * PSK: a banda base, filtro de coseno alzado, 16 pasos por simbolo; el instante lo da la energia (cae en cada cambio de
 * fase) y la frecuencia se corrige con el error de fase. RTTY: energia de cada tono en un bit, umbral que sigue por
 * separado a los dos tonos (el desvanecimiento selectivo no los baja a la vez), y arranque / parada. */
#include "teletipo.h"
#include <math.h>
#include <string.h>

const char *const tty_mode[TTY_MODES] = { "RTTY 45", "PSK31", "PSK63" };
static const uint16_t vari[128] = {
#include "varicode.inc"
};
static const char letras[32] = "\0E\nA SIU\rDRJNFCKTZLWHYPQOBG\0MXV\0", cifras[32] = "\0003\n- \a87\r$4',!:(5\")2#6019?&\0./;\0";

#define PI2    6.28318531f
#define NF     2048u                 /* transformada a 6 kHz */
#define ESPERA 8u                    /* candidatas apartadas */
#define MF     512u                  /* filtro mas largo (PSK31) */
#define SUB    16u                   /* pasos por simbolo en PSK, 8 por bit en RTTY */

struct Bus;
typedef struct {                         /* una estacion */
    struct Bus *b;
    Tty_Can c;
    uint32_t puesta;                     /* hay una candidata en prueba */
    uint32_t desde, inversa, oida;       /* oida: cuando se leyo texto por ultima vez; su sitio se le guarda un rato */
    /* sintonia: dos osciladores (RTTY: marca y espacio; PSK: solo el primero) */
    float hz, osc_c[2], osc_s[2], paso_c[2], paso_s[2];
    float zi[2][MF], zq[2][MF];
    uint32_t zp, d;
    float suma_i[2], suma_q[2];
    /* PSK */
    float en[SUB], ai, aq, cal_c, cal_s;
    uint32_t fase, mejor, bits, cambios, malas, buenas;
    /* RTTY */
    float tope[2], suelo[2], tira[128];
    uint32_t t, cuenta;
    struct {                             /* derecha e inversa (LSB en la otra punta): se leen las dos hasta que una convence */
        uint32_t leido, arranque, figs, bien, mal, nantes;     /* leido: hasta donde se ha mirado la tira */
        float alma;                      /* media del margen de los bits */
        char antes[16];                  /* lo ultimo leido sin estar seguros: sale al engancharse. PSK usa la 0 */
    } p[2];
    char lin[TTY_LIN + 1u];              /* para el archivo, si no es la elegida */
    uint32_t lin_n;
} Tty;
typedef struct Bus {                     /* lo comun: el espectro, el filtro y el reparto */
    void (*put)(char);
    void (*linea)(uint32_t, int, const char *);
    uint32_t modo, sel, fija, repite;    /* fija: la ha elegido el operador */
    float centro;
    float re[NF], im[NF], tw_c[NF / 2u], tw_s[NF / 2u], fil[NF], pot[NF / 2u];
    float medio;
    uint32_t mitad, nf, ntr;
    struct { float hz; uint32_t hasta; } fuera[ESPERA];
    uint32_t nfuera, hora;               /* hora: transformadas hechas */
    float win[MF];
    uint32_t L, D;                       /* L: largo del filtro; D: muestras por paso */
    Tty ch[TTY_CH];
} Bus;

uint32_t Tty_Bytes(void) { return (uint32_t)sizeof(Bus); }
const Olv_View *Tty_Get(const void *mem) { return &((const Bus *)mem)->ch[((const Bus *)mem)->sel].c.v; }
const Tty_Can *Tty_Canal(const void *mem, uint32_t k) { return &((const Bus *)mem)->ch[k % TTY_CH].c; }
uint32_t Tty_Elegida(const void *mem) { return ((const Bus *)mem)->sel; }
uint32_t Tty_Repite(const void *mem) { return ((const Bus *)mem)->repite; }

static void cierra(Tty *o)                               /* la linea a medias, al archivo */
{
    Bus *b = o->b;
    o->lin[o->lin_n] = 0;
    if (o->lin_n > 3u && b->linea)
        b->linea((uint32_t)(o - b->ch), o->c.v.hz, o->lin);
    o->lin_n = 0;
}

static void sale(Tty *o, char c)
{
    Bus *b = o->b;
    const char v = (uint8_t)c < 32u ? ' ' : c;
    if (v != ' ' || (o->c.n && o->c.text[(o->c.n - 1u) % TTY_TEXT] != ' ')) {
        o->c.text[o->c.n % TTY_TEXT] = v;
        o->c.n++;
    }
    if (o == &b->ch[b->sel]) {
        b->put(c);
        return;
    }
    if (v != ' ' || o->lin_n)
        o->lin[o->lin_n++] = v;
    if (o->lin_n >= TTY_LIN || (v == ' ' && o->lin_n > TTY_LIN - 12u))
        cierra(o);
}

/* pasa a ver la estacion k: sale lo ultimo que ha dicho */
static void elige(Bus *b, uint32_t k)
{
    Tty *o = &b->ch[k];
    const uint32_t n = o->c.n;
    b->sel = k;
    b->repite = 1;
    b->put('\n');
    for (uint32_t i = n > TTY_TEXT ? n - TTY_TEXT : 0u; i < n; i++)
        b->put(o->c.text[i % TTY_TEXT]);
    b->repite = 0;
    cierra(o);
}

void Tty_Elige(void *mem, uint32_t k)
{
    Bus *b = (Bus *)mem;
    b->fija = 1;
    if (k < TTY_CH && k != b->sel)
        elige(b, k);
}

void Tty_Para(void *mem)
{
    Bus *b = (Bus *)mem;
    for (uint32_t k = 0; k < TTY_CH; k++)
        cierra(&b->ch[k]);
}

/* una letra: a la pantalla, o en espera hasta saber si esto es de verdad */
static void saca(Tty *o, uint32_t k, char c)
{
    if (o->c.v.sync) {
        for (uint32_t i = o->p[k].nantes > 16u ? o->p[k].nantes - 16u : 0u; i < o->p[k].nantes; i++)
            sale(o, o->p[k].antes[i % 16u]);
        o->p[k].nantes = 0;
        sale(o, c);
    } else {
        o->p[k].antes[o->p[k].nantes++ % 16u] = c;
    }
}

static float baud(const Bus *o) { return o->modo == TTY_PSK63 ? 62.5f : 31.25f; }

static int guarda(const Tty *o) { return o->oida && o->b->hora - o->oida < 120u; }         /* 20 s */

static void sintoniza(Tty *o, float hz)
{
    const uint32_t n = o->b->modo == TTY_RTTY ? 2u : 1u;
    o->hz = hz;
    for (uint32_t k = 0; k < n; k++) {
        const float f = n == 1u ? hz : hz + (k ? -85.0f : 85.0f);      /* en USB la marca es el tono alto */
        o->paso_c[k] = cosf(PI2 * f / 12000.0f);
        o->paso_s[k] = -sinf(PI2 * f / 12000.0f);
    }
    o->c.v.hz = (int32_t)(hz + 0.5f);
}

static void empieza(Tty *o, float hz)
{
    for (uint32_t k = 0; k < 2u; k++) {
        o->osc_c[k] = 1.0f;
        o->osc_s[k] = o->suma_i[k] = o->suma_q[k] = 0.0f;
        o->tope[k] = o->suelo[k] = 0.0f;
    }
    memset(o->zi, 0, sizeof o->zi);
    memset(o->zq, 0, sizeof o->zq);
    memset(o->en, 0, sizeof o->en);
    memset(o->tira, 0, sizeof o->tira);
    o->zp = o->d = o->fase = o->mejor = o->bits = o->cambios = o->malas = o->buenas = 0;
    memset(o->p, 0, sizeof o->p);
    o->t = o->cuenta = o->inversa = 0;
    o->ai = o->aq = o->cal_c = o->cal_s = 0.0f;
    o->desde = o->b->hora;
    o->puesta = 1;
    sintoniza(o, hz);
}

static void aparta(Bus *b, float hz, uint32_t cuanto)
{
    b->fuera[b->nfuera % ESPERA].hz = hz;
    b->fuera[b->nfuera++ % ESPERA].hasta = b->hora + cuanto;
}

/* deja de escuchar ahi. Si no era texto, ese sitio se aparta un rato */
static void suelta(Tty *o)
{
    if (o->puesta && !guarda(o))
        aparta(o->b, o->hz, 30u);
    o->puesta = 0;
    o->c.v.sync = 0;
    cierra(o);
}

void Tty_Otra(void *mem)
{
    Bus *b = (Bus *)mem;
    for (uint32_t i = 1; i < TTY_CH; i++) {              /* la siguiente que se este leyendo */
        const uint32_t k = (b->sel + i) % TTY_CH;
        if (b->ch[k].c.v.sync) {
            Tty_Elige(mem, k);
            return;
        }
    }
    Tty *o = &b->ch[b->sel];
    if (o->puesta)
        aparta(b, o->hz, 90u);
    o->oida = 0;
    suelta(o);
}

void Tty_Mueve(void *mem, float hz)
{
    Bus *b = (Bus *)mem;
    memset(b->pot, 0, sizeof b->pot);
    memset(b->fuera, 0, sizeof b->fuera);
    b->ntr = b->nf = 0;
    for (uint32_t k = 0; k < TTY_CH; k++)
        if (b->ch[k].puesta || b->ch[k].oida)
            sintoniza(&b->ch[k], b->ch[k].hz + hz);
}

void Tty_Init(void *mem, uint32_t mode, int center, void (*put)(char), void (*linea)(uint32_t, int, const char *))
{
    Bus *o = (Bus *)mem;
    memset(o, 0, sizeof *o);
    o->put = put;
    o->linea = linea;
    for (uint32_t k = 0; k < TTY_CH; k++)
        o->ch[k].b = o;
    o->modo = mode % TTY_MODES;
    o->centro = (float)center;
    for (uint32_t i = 0; i < NF / 2u; i++) {
        o->tw_c[i] = cosf(PI2 * (float)i / (float)NF);
        o->tw_s[i] = -sinf(PI2 * (float)i / (float)NF);
    }
    if (o->modo == TTY_RTTY) {
        o->L = 264u;                                     /* un bit */
        o->D = 33u;
    } else {
        o->D = (uint32_t)(12000.0f / baud(o)) / SUB;
        o->L = o->D * SUB * 4u / 3u;
    }
    float s = 0.0f;
    for (uint32_t i = 0; i < o->L; i++) {
        o->win[i] = o->modo == TTY_RTTY ? 1.0f : 0.5f - 0.5f * cosf(PI2 * ((float)i + 0.5f) / (float)o->L);
        s += o->win[i];
    }
    for (uint32_t i = 0; i < o->L; i++)
        o->win[i] /= s;
}

/* ---- buscar ---- */
static void fft(Bus *o)
{
    float *r = o->re, *m = o->im;
    for (uint32_t i = 1, j = 0; i < NF; i++) {
        uint32_t b = NF >> 1;
        for (; j & b; b >>= 1)
            j ^= b;
        j ^= b;
        if (i < j) {
            const float t = r[i];
            r[i] = r[j];
            r[j] = t;
        }
    }
    for (uint32_t len = 2; len <= NF; len <<= 1)
        for (uint32_t h = len / 2u, st = NF / len, i = 0; i < NF; i += len)
            for (uint32_t k = 0; k < h; k++) {
                const float c = o->tw_c[k * st], s = o->tw_s[k * st];
                const float a = r[i + k + h] * c - m[i + k + h] * s, b = r[i + k + h] * s + m[i + k + h] * c;
                r[i + k + h] = r[i + k] - a;
                m[i + k + h] = m[i + k] - b;
                r[i + k] += a;
                m[i + k] += b;
            }
}

static float banda(const Bus *o, float hz, float ancho)     /* energia media por casilla en hz +- ancho / 2 */
{
    int a = (int)((hz - ancho * 0.5f) / 2.9296875f + 0.5f), b = (int)((hz + ancho * 0.5f) / 2.9296875f + 0.5f);
    float s = 0.0f;
    a = a < 1 ? 1 : a;
    b = b > (int)NF / 2 - 1 ? (int)NF / 2 - 1 : b;
    for (int i = a; i <= b; i++)
        s += o->pot[i];
    return b < a ? 0.0f : s / (float)(b - a + 1);
}

static float valor(const Bus *o, float f)
{
    if (o->modo == TTY_RTTY) {
        const float m = banda(o, f + 85.0f, 50.0f), s = banda(o, f - 85.0f, 50.0f), n = banda(o, f, 40.0f) + 0.5f * (banda(o, f + 170.0f, 40.0f) + banda(o, f - 170.0f, 40.0f));
        return (m < s ? m : s) / (n + 1e-12f) > 1.6f && (m < s ? m * 12.0f > s : s * 12.0f > m) ? sqrtf(m * s) - 0.5f * n : 0.0f;
    }
    const float B = baud(o), w = banda(o, f, B * 1.25f), n = 0.5f * (banda(o, f - 1.6f * B, B * 0.8f) + banda(o, f + 1.6f * B, B * 0.8f));
    /* una portadora, o un tono que se corta, tiene casi todo en una casilla */
    float pico = 0.0f;
    for (int i = (int)((f - 0.6f * B) / 2.93f); i <= (int)((f + 0.6f * B) / 2.93f); i++)
        pico = i > 0 && i < (int)NF / 2 && o->pot[i] > pico ? o->pot[i] : pico;
    const float cas = B * 1.25f / 2.93f;
    return w > 2.2f * n && pico < 0.62f * w * cas ? w - n : 0.0f;
}

/* sitio que ya es de otra: la oye, o la ha oido hace menos de 20 s */
static int ocupado(const Bus *b, const Tty *yo, float hz)
{
    for (const Tty *t = b->ch; t < b->ch + TTY_CH; t++)
        if (t != yo && (t->puesta || guarda(t)) && fabsf(t->hz - hz) < (b->modo == TTY_RTTY ? 120.0f : baud(b) * 1.3f))
            return 1;
    return 0;
}

static void busca(Bus *o, Tty *yo)
{
    float fr[NF / 2u / 32u], mejor = 0.0f, hz = 0.0f;
    /* ruido: la mediana, por trozos, de la banda util */
    uint32_t n = 0;
    for (uint32_t i = 96; i + 32u <= 1024u; i += 32u) {
        float s = 0.0f;
        for (uint32_t k = 0; k < 32u; k++)
            s += o->pot[i + k];
        uint32_t j = n++;
        for (; j && fr[j - 1u] > s; j--)
            fr[j] = fr[j - 1u];
        fr[j] = s;
    }
    const float ruido = fr[n / 3u] / 32.0f;
    for (float f = 350.0f; f <= 2750.0f; f += 1.4648f) {
        float q = valor(o, f);
        if (q < ruido * 1.2f || q <= mejor)
            continue;
        if (guarda(yo) && fabsf(f - yo->hz) > 25.0f)
            continue;                                    /* a quien ya se leia se le espera en su sitio */
        if (ocupado(o, yo, f))
            continue;
        uint32_t k = 0;
        for (; k < ESPERA; k++)
            if (o->fuera[k].hasta > o->hora && fabsf(o->fuera[k].hz - f) < 40.0f)
                break;
        if (k == ESPERA) {
            mejor = q;
            hz = f;
        }
    }
    if (yo->puesta && (fabsf(hz - yo->hz) < 25.0f || mejor < 1.4f * valor(o, yo->hz)))
        return;                                          /* la que se esta probando sigue siendo la buena */
    if (mejor > 0.0f) {                                  /* centro de gravedad */
        const float a = o->modo == TTY_RTTY ? 130.0f : baud(o) * 0.9f;
        float s = 0.0f, sf = 0.0f;
        if (o->modo == TTY_RTTY) {                       /* cada tono por su lado: puede haber mas de uno que de otro */
            float d = 0.0f;
            for (int l = -1; l <= 1; l += 2) {
                s = sf = 0.0f;
                for (int i = (int)((hz + 85.0f * (float)l - 30.0f) / 2.93f); i <= (int)((hz + 85.0f * (float)l + 30.0f) / 2.93f); i++) {
                    const float p = o->pot[i] > 2.0f * ruido ? o->pot[i] : 0.0f;
                    s += p;
                    sf += p * ((float)i * 2.9296875f - hz - 85.0f * (float)l);
                }
                d += s > 0.0f ? 0.5f * sf / s : 0.0f;
            }
            hz += d;
        } else {
            for (int i = (int)((hz - a) / 2.93f); i <= (int)((hz + a) / 2.93f); i++) {
                const float p = i > 0 && o->pot[i] > 2.0f * ruido ? o->pot[i] - ruido : 0.0f;
                s += p;
                sf += p * (float)i * 2.9296875f;
            }
            hz = s > 0.0f ? sf / s : hz;
        }
        empieza(yo, hz);
    }
}

static void espectro(Bus *o, float x)
{
    o->medio += x;
    if (!(o->mitad ^= 1u)) {
        o->fil[o->nf++] = 0.5f * o->medio;
        o->medio = 0.0f;
    }
    if (o->nf < NF)
        return;
    for (uint32_t i = 0; i < NF; i++) {
        o->re[i] = o->fil[i] * (0.5f - 0.5f * o->tw_c[i < NF / 2u ? i : i - NF / 2u] * (i < NF / 2u ? 1.0f : -1.0f));
        o->im[i] = 0.0f;
    }
    memmove(o->fil, o->fil + NF / 2u, NF / 2u * sizeof(float));
    o->nf = NF / 2u;
    fft(o);
    for (uint32_t i = 0; i < NF / 2u; i++)
        o->pot[i] = o->pot[i] * 0.85f + o->re[i] * o->re[i] + o->im[i] * o->im[i];
    o->hora++;                                           /* cada 0,17 s */
    Tty *s = &o->ch[o->sel];
    if (!s->c.v.sync && o->hora - s->oida > (o->fija ? 350u : 48u))      /* la que se veia ya no esta: otra que se lea */
        for (uint32_t k = 0; k < TTY_CH; k++)
            if (o->ch[k].c.v.sync) {
                o->fija = 0;
                elige(o, k);
                break;
            }
    if (++o->ntr < 8u)
        return;
    o->ntr = 5u;
    for (uint32_t i = 0; i < TTY_CH; i++) {              /* primero la que se ve: a ella, la mas fuerte */
        Tty *t = &o->ch[(o->sel + i) % TTY_CH];
        if (!t->c.v.sync)
            busca(o, t);
    }
}

/* ---- PSK ---- */
static void psk_letra(Tty *o, uint32_t cod)
{
    for (uint32_t c = 0; c < 128u; c++)
        if (vari[c] == cod) {
            o->buenas++;
            if (c)
                saca(o, 0, (char)c);
            return;
        }
    o->malas++;
}

static void psk_simbolo(Tty *o, float i, float q)
{
    const float re = i * o->ai + q * o->aq, im = q * o->ai - i * o->aq, m = sqrtf(re * re + im * im) + 1e-20f;
    const uint32_t uno = re > 0.0f;
    o->ai = i;
    o->aq = q;
    /* el doble del angulo no depende del bit: su media dice cuanto se parece esto a PSK y cuanto se va la frecuencia */
    const float c2 = (re * re - im * im) / (m * m), s2 = 2.0f * re * im / (m * m), k = 0.04f;
    o->cal_c += k * (c2 - o->cal_c);
    o->cal_s += k * (s2 - o->cal_s);
    const float q2 = sqrtf(o->cal_c * o->cal_c + o->cal_s * o->cal_s);
    const float err = 0.5f * atan2f(s2, c2) * baud(o->b) / PI2;       /* Hz */
    const float ganancia = o->c.v.sync ? 0.02f : 0.06f;
    sintoniza(o, o->hz + ganancia * err);
    o->c.v.snr10 = (int32_t)(q2 * 100.0f);
    o->cambios = o->cambios - (o->cambios >> 5) + (uno ? 0u : 32u);
    const uint32_t vivo = o->cambios > 60u;                       /* una portadora sola no cambia nunca */
    o->bits = o->bits << 1 | uno;
    o->cuenta++;
    if (!(o->bits & 3u)) {
        const uint32_t cod = o->bits >> 2;
        if (cod)
            psk_letra(o, cod);
        o->bits = 0;
    } else if (o->bits > 0xFFFFu) {
        o->malas++;
        o->bits = 0;
    }
    if (o->malas + o->buenas > 24u) {
        o->malas /= 2u;
        o->buenas /= 2u;
    }
    if (!o->c.v.sync && o->cuenta > 32u && o->buenas >= 5u && q2 > (o->b->modo == TTY_PSK31 ? 0.55f : 0.62f) && vivo && o->buenas + 1u >= 3u * o->malas)
        o->c.v.sync = 1;
    else if (o->c.v.sync && (q2 < 0.33f || !vivo || o->malas > o->buenas + 6u))
        o->c.v.sync = 0;
    if (o->c.v.sync)
        o->desde = o->oida = o->b->hora;
    else if (o->b->hora - o->desde > (o->b->modo == TTY_PSK31 ? 16u : 12u))
        suelta(o);
}

static void psk_paso(Tty *o, float i, float q)
{
    const float e = i * i + q * q;
    float s = 0.0f;
    uint32_t j = 0;
    o->en[o->fase] += 0.06f * (e - o->en[o->fase]);
    if (o->fase == o->mejor) {
        psk_simbolo(o, i, q);
        if (!o->puesta)
            return;
    }
    if (++o->fase < SUB)
        return;
    o->fase = 0;                                         /* una vez por simbolo: el instante de mas energia, por el primer armonico */
    float c = 0.0f;
    for (uint32_t k = 0; k < SUB; k++) {
        c += o->en[k] * cosf(PI2 * (float)k / (float)SUB);
        s += o->en[k] * sinf(PI2 * (float)k / (float)SUB);
    }
    const float a = atan2f(s, c) / PI2 * (float)SUB;
    j = (uint32_t)((int32_t)floorf(a + 0.5f) + (int32_t)SUB) % SUB;
    const int32_t d = (int32_t)((j - o->mejor + SUB) % SUB);
    if (d >= 2 && d <= (int32_t)SUB - 2)                 /* cerca del salto de 15 a 0 no se pierde ni se repite un simbolo: se mueve de uno en uno */
        o->mejor = d < (int32_t)SUB / 2 ? (o->mejor + 1u < SUB ? o->mejor + 1u : 0u) : (o->mejor ? o->mejor - 1u : SUB - 1u);
}

/* ---- RTTY ---- */
static void rtty_letra(Tty *o, uint32_t k, uint32_t c, uint32_t parada, float margen)
{
    if (parada) {
        o->p[k].alma += 0.12f * (margen - o->p[k].alma);
        o->p[k].bien++;
    } else {
        o->p[k].mal++;
        if (!o->c.v.sync)                                  /* arranque falso: lo leido hasta aqui no vale */
            o->p[k].bien = o->p[k].nantes = 0;
    }
    if (o->c.v.sync && o->p[k].bien + o->p[k].mal > 20u) {
        o->p[k].bien /= 2u;
        o->p[k].mal /= 2u;
    }
    if (!o->c.v.sync && o->p[k].bien >= 7u && o->p[k].bien >= o->p[k ^ 1u].bien + 4u && o->p[k].alma > 0.45f) {
        o->c.v.sync = 1;
        o->inversa = k;
        o->p[k].mal = 0;
    } else if (o->c.v.sync && (2u * o->p[k].mal > o->p[k].bien || o->p[k].alma < 0.40f)) {
        o->c.v.sync = 0;
        memset(o->p, 0, sizeof o->p);
        o->p[0].leido = o->p[1].leido = o->t;
        return;
    }
    if (o->c.v.sync) {
        o->desde = o->oida = o->b->hora;
        o->c.v.snr10 = (int32_t)(o->p[k].alma * 100.0f);
    }
    if (!parada)
        return;
    if (c == 27u) {
        o->p[k].figs = 1;
    } else if (c == 31u) {
        o->p[k].figs = 0;
    } else {
        const char x = o->p[k].figs ? cifras[c] : letras[c];
        if (c == 4u)
            o->p[k].figs = 0;                            /* como hacen casi todos: el espacio vuelve a letras */
        if (x && x != '\a')
            saca(o, k, x);
    }
}

/* lo nuevo de la tira, con signo g: +1 derecha, -1 inversa */
static void rtty_mira(Tty *o, uint32_t k)
{
    const float g = k ? -1.0f : 1.0f;
    while (o->p[k].leido + 1u < o->t) {
        const uint32_t i = o->p[k].leido;
        if (o->p[k].arranque) {                          /* una letra: hasta el final del primer bit de parada */
            if (o->t < i + 49u)
                return;
            uint32_t c = 0;
            float m = 0.0f;
            for (uint32_t b = 0; b < 5u; b++) {
                const float v = g * o->tira[(i + 8u * (b + 1u)) & 127u];
                c |= (uint32_t)(v > 0.0f) << b;
                m += fabsf(v);
            }
            const uint32_t parada = g * o->tira[(i + 48u) & 127u] > 0.0f;
            o->p[k].arranque = 0;
            o->p[k].leido = i + (parada ? 49u : 4u);     /* si no era un arranque, se vuelve a mirar desde ahi */
            rtty_letra(o, k, c, parada, m / 5.0f);
            continue;
        }
        /* arranque: la energia de un bit entero es maxima cuando la ventana cae justo sobre el; un bit antes, marca */
        const float a = g * o->tira[i & 127u];
        if (i >= 8u && a < -0.4f && a <= g * o->tira[(i - 1u) & 127u] && a <= g * o->tira[(i + 1u) & 127u] && g * o->tira[(i - 8u) & 127u] > 0.2f)
            o->p[k].arranque = 1;
        else
            o->p[k].leido++;
    }
}

static void rtty_paso(Tty *o, float m, float s)
{
    float e[2] = { sqrtf(m), sqrtf(s) };
    for (uint32_t k = 0; k < 2u; k++) {                  /* sube en unos bits, baja en unas letras */
        o->tope[k] += (e[k] > o->tope[k] ? 0.12f : 0.004f) * (e[k] - o->tope[k]);
        o->suelo[k] += (e[k] < o->suelo[k] ? 0.12f : 0.004f) * (e[k] - o->suelo[k]);
        e[k] = e[k] > o->tope[k] ? o->tope[k] : e[k];
    }
    const float n = 0.5f * (o->suelo[0] < o->suelo[1] ? 2.0f * o->suelo[0] : 2.0f * o->suelo[1]);
    const float M = o->tope[0] - n, S = o->tope[1] - n;
    float d = (e[0] - n) * M - (e[1] - n) * S - 0.5f * (M * M - S * S);
    d /= 0.5f * (M * M + S * S) + 1e-20f;                /* +1 marca, -1 espacio */
    d = d > 1.0f ? 1.0f : d < -1.0f ? -1.0f : d;
    o->tira[o->t++ & 127u] = d;
    for (uint32_t k = 0; k < 2u; k++)
        if (!o->c.v.sync || k == o->inversa)
            rtty_mira(o, k);
    if (!o->c.v.sync && o->b->hora - o->desde > 24u)
        suelta(o);
}

static void oye(Tty *o, float x)
{
    const Bus *b = o->b;
    const uint32_t nt = b->modo == TTY_RTTY ? 2u : 1u;
    for (uint32_t k = 0; k < nt; k++) {
        const float c = o->osc_c[k], s = o->osc_s[k], xi = x * c, xq = x * s;
        if (b->modo == TTY_RTTY) {                   /* ventana rectangular: suma corrida */
            o->suma_i[k] += xi - o->zi[k][o->zp];
            o->suma_q[k] += xq - o->zq[k][o->zp];
        }
        o->zi[k][o->zp] = xi;
        o->zq[k][o->zp] = xq;
        o->osc_c[k] = c * o->paso_c[k] - s * o->paso_s[k];
        o->osc_s[k] = c * o->paso_s[k] + s * o->paso_c[k];
    }
    o->zp = o->zp + 1u == b->L ? 0u : o->zp + 1u;
    if (!o->zp)
        for (uint32_t k = 0; k < nt; k++) {          /* que no se vaya la amplitud, ni los restos de la suma */
            const float g = 1.5f - 0.5f * (o->osc_c[k] * o->osc_c[k] + o->osc_s[k] * o->osc_s[k]);
            o->osc_c[k] *= g;
            o->osc_s[k] *= g;
            if (b->modo == TTY_RTTY) {
                float si = 0.0f, sq = 0.0f;
                for (uint32_t j = 0; j < b->L; j++) {
                    si += o->zi[k][j];
                    sq += o->zq[k][j];
                }
                o->suma_i[k] = si;
                o->suma_q[k] = sq;
            }
        }
    if (++o->d < b->D)
        return;
    o->d = 0;
    if (b->modo == TTY_RTTY) {
        rtty_paso(o, o->suma_i[0] * o->suma_i[0] + o->suma_q[0] * o->suma_q[0], o->suma_i[1] * o->suma_i[1] + o->suma_q[1] * o->suma_q[1]);
    } else {
        float si = 0.0f, sq = 0.0f;
        for (uint32_t j = 0, z = o->zp; j < b->L; j++) {
            si += b->win[j] * o->zi[0][z];
            sq += b->win[j] * o->zq[0][z];
            z = z + 1u == b->L ? 0u : z + 1u;
        }
        psk_paso(o, si, sq);
    }
}

void Tty_Feed(void *mem, const float *x, uint32_t n)
{
    Bus *b = (Bus *)mem;
    for (uint32_t i = 0; i < n; i++)
        espectro(b, x[i]);
    for (uint32_t k = 0; k < TTY_CH; k++)
        for (uint32_t i = 0; i < n && b->ch[k].puesta; i++)
            oye(&b->ch[k], x[i]);
}

/* ---- emisor, 8 kHz ---- */
static const char *txt;
static uint32_t t_modo, t_n, t_sal, t_pre, at, largo, cola, t_letras, fase, incr, figs, fin_;
static uint64_t t_bits;                                  /* los que faltan de esta letra, el primero abajo */
static int32_t sig, sig0;

static int32_t baudot(char c, uint32_t *f)               /* 0-31, y en *f si es de cifras (2: vale en las dos) */
{
    c = c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
    if (c == ' ' || c == '\n' || c == '\r') {
        *f = 2;
        return c == ' ' ? 4 : c == '\n' ? 2 : 8;
    }
    for (int32_t i = 1; i < 32; i++) {
        if (letras[i] == c) { *f = 0; return i; }
        if (cifras[i] == c) { *f = 1; return i; }
    }
    return -1;
}

static void mete(uint32_t c)                             /* RTTY en medios bits: arranque 2, datos 2 cada uno, parada 3 */
{
    for (uint32_t b = 0; b < 5u; b++)
        if (c >> b & 1u)
            t_bits |= 3ull << (cola + 2u + 2u * b);
    t_bits |= 7ull << (cola + 12u);
    cola += 15u;
}

static int carga(void)                                   /* la letra siguiente; 0: no queda nada */
{
    t_bits = 0;
    cola = 0;
    if (t_sal >= t_n)
        return 0;
    const char c = txt[t_sal++];
    if (t_modo == TTY_RTTY) {
        uint32_t f;
        const int32_t b = baudot(c, &f);
        if (b < 0)
            return 1;
        if (f != 2u && f != figs) {
            figs = f;
            mete(f ? 27u : 31u);
        }
        mete((uint32_t)b);
        if (b == 4)
            figs = 0;
        return 1;
    }
    uint32_t v = vari[(uint8_t)c & 127u], n = 0;
    while (v >> n)
        n++;
    for (uint32_t b = 0; b < n; b++)
        t_bits |= (uint64_t)(v >> (n - 1u - b) & 1u) << b;
    cola = n + 2u;                                       /* y 00 */
    return 1;
}

static uint32_t pre(void) { return t_modo == TTY_RTTY ? 40u : t_modo == TTY_PSK31 ? 40u : 64u; }

uint32_t Ttx_Init(uint32_t mode, int32_t hz, const char *t)
{
    t_modo = mode % TTY_MODES;
    txt = t;
    for (t_n = 0; t[t_n]; t_n++) { }
    largo = t_modo == TTY_RTTY ? 88u : t_modo == TTY_PSK31 ? 256u : 128u;      /* medio bit, o un simbolo */
    figs = 0;
    uint32_t s = 2u * pre();                             /* preambulo y cola */
    if (t_modo == TTY_RTTY)
        s += 8u * 15u;
    for (t_sal = 0; carga(); )
        s += cola;
    t_sal = at = t_letras = fase = fin_ = figs = cola = 0;
    t_bits = 0;
    incr = (uint32_t)(((uint64_t)(uint32_t)hz << 32) / 8000u);
    sig = sig0 = 1;
    at = 0;
    t_pre = t_modo == TTY_RTTY ? 8u : 0u;                /* unas letras en blanco: que el otro enganche antes del texto */
    cola = pre();
    t_bits = t_modo == TTY_RTTY ? ~0ull : 0;             /* RTTY: marca. PSK: cambios de fase */
    return (s + 1u) * largo;
}

uint32_t Ttx_Letras(void) { return t_letras; }

int16_t Ttx_Muestra(int *fin)
{
    if (!at) {
        while (!cola) {
            t_letras = t_sal;
            if (t_pre) {
                t_pre--;
                t_bits = 0;
                mete(31u);
                break;
            }
            if (carga())
                continue;
            if (fin_) {
                *fin = 1;
                return 0;
            }
            fin_ = 1;
            cola = pre();
            t_bits = ~0ull;                              /* RTTY: marca. PSK: portadora */
        }
        const uint32_t b = (uint32_t)(t_bits & 1u);
        t_bits >>= 1;
        cola--;
        sig0 = sig;
        if (t_modo == TTY_RTTY)
            sig = b ? 1 : -1;
        else if (!b)
            sig = -sig;
    }
    float y;
    if (t_modo == TTY_RTTY) {
        const uint32_t d = (uint32_t)((85ull << 32) / 8000u);
        /* el salto de un tono a otro, en 4 ms: menos chasquidos en los lados */
        const float m = at < 32u ? (float)sig0 + (float)(sig - sig0) * (0.5f - 0.5f * cosf(PI2 * 0.5f * (float)at / 32.0f)) : (float)sig;
        fase += incr + (uint32_t)(int32_t)(m * (float)d);
        y = sinf(1.4629180792e-9f * (float)(int32_t)fase);
    } else {
        const float w = 0.5f + 0.5f * cosf(PI2 * 0.5f * (float)at / (float)largo);
        fase += incr;
        y = ((float)sig0 * w + (float)sig * (1.0f - w)) * sinf(1.4629180792e-9f * (float)(int32_t)fase);
    }
    if (++at == largo)
        at = 0;
    return (int16_t)(16000.0f * y);
}
