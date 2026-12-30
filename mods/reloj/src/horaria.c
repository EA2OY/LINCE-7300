/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver horaria.h */
#include "horaria.h"
#include <math.h>
#include <string.h>
uint32_t ho_n, ho_chu_octetos, ho_nb;
float ho_golpe;
int ho_fase = -1;
uint8_t ho_hawai;
int8_t ho_bits[60];
static void (*da)(const Trama_H *);

/* ---- CHU ---- */
#define L 27u
#define BIT 26.66667f
typedef struct { float c, s, a, b, rx[L], ry[L], sx, sy; } Osc;
static Osc o1, o2;
static uint32_t k_, u_esp, u_n; static float dant; static double u_ini;      /* u_esp: 0 espera el arranque; 1 recibe */
static uint32_t u_oct, u_i; static float u_sig;
static uint8_t oc[10]; static double oi[10]; static uint32_t on;


static void pon(Osc *o, float f) { memset(o, 0, sizeof *o); o->c = cosf(6.2831853f * f / 8000.f); o->s = sinf(6.2831853f * f / 8000.f); o->a = 1.f; }
static float mag(Osc *o, float v)
{
    const float t = o->a * o->c - o->b * o->s;
    o->b = o->a * o->s + o->b * o->c; o->a = t;
    const float x = v * o->a, y = v * o->b;
    o->sx += x - o->rx[k_]; o->sy += y - o->ry[k_]; o->rx[k_] = x; o->ry[k_] = y;
    if (!k_) { o->sx = o->sy = 0; for (uint32_t i = 0; i < L; i++) { o->sx += o->rx[i]; o->sy += o->ry[i]; } const float g = 1.5f - .5f * (o->a * o->a + o->b * o->b); o->a *= g; o->b *= g; }
    return sqrtf(o->sx * o->sx + o->sy * o->sy);
}
static int bcd(uint8_t v) { return (v & 15u) < 10u && v >> 4 < 10u; }
static uint8_t vuelta(uint8_t v) { return (uint8_t)(v >> 4 | v << 4); }          /* la primera cifra va en los cuatro bits bajos */
static uint16_t chu_ano;
static void rafaga(void)
{
    uint8_t v[10];
    double s = 0;
    for (uint32_t i = 0; i < 10u; i++) { v[i] = vuelta(oc[i]); s += oi[i] - (double)i * 293.33333; }
    const double n0 = s / 10. + 2933.3333 - 4000. - 13.;                         /* el ultimo bit de parada acaba en el medio segundo; 13, lo que tarda el filtro */
    int ig = 1, inv = 1;
    for (uint32_t i = 0; i < 5u; i++) { if (v[i] != v[i + 5u]) ig = 0; if ((uint8_t)~v[i] != v[i + 5u]) inv = 0; }
    if (inv && bcd(v[1]) && bcd(v[2])) { const uint32_t a = (v[1] >> 4) * 1000u + (v[1] & 15u) * 100u + (v[2] >> 4) * 10u + (v[2] & 15u); if (a >= 2020u && a < 2100u) chu_ano = (uint16_t)a; return; }      /* formato B, segundo 31 */
    if (!ig || v[0] >> 4 != 6u) return;
    for (uint32_t i = 0; i < 5u; i++) if (!bcd(v[i])) return;
    Trama_H t = { 1, (uint8_t)((v[2] >> 4) * 10 + (v[2] & 15)), (uint8_t)((v[3] >> 4) * 10 + (v[3] & 15)), (uint8_t)((v[4] >> 4) * 10 + (v[4] & 15)), (uint16_t)((v[0] & 15u) * 100u + (v[1] >> 4) * 10u + (v[1] & 15u)), chu_ano, n0 };
    if (t.h > 23u || t.m > 59u || t.s < 32u || t.s > 39u || !t.dia || t.dia > 366u) return;
    da(&t);
}
static void chu(float v)
{
    const float m = mag(&o1, v), s = mag(&o2, v), d = m - s;
    if (++k_ == L) k_ = 0;

    if (!u_esp) {
        if (dant > 0 && d <= 0) { u_esp = 1; u_ini = (double)ho_n - (double)(d / (d - dant)); u_i = 0; u_oct = 0; u_sig = .5f * BIT; u_n = 0; }
    } else if ((float)++u_n >= u_sig) {
        const uint32_t b = d > 0;
        if (!u_i) { if (b) u_esp = 0; }                  /* no era un arranque */
        else if (u_i <= 8u) u_oct |= b << (u_i - 1u);
        else if (!b || u_i == 10u) {                     /* dos de parada */
            if (b) {
                ho_chu_octetos++;
                if (on && fabs(u_ini - oi[on - 1u] - 293.33333) > 8.) on = 0;
                if (on == 10u) { memmove(oc, oc + 1, 9); memmove(oi, oi + 1, 9u * sizeof *oi); on = 9; }
                oc[on] = (uint8_t)u_oct; oi[on++] = u_ini;
                if (on == 10u) rafaga();
            }
            u_esp = 0;
        }
        u_i++; u_sig += BIT;
    }
    dant = d;
}

/* ---- WWV: todo en centesimas (80 muestras, un ciclo justo de 100 Hz) ---- */
static float ci[3], cq[3];                               /* 1000, 1200 y 100 Hz */
static float plie[2][100];
static float bi[100], bq[100];                           /* los 100 Hz de cada centesima, de este segundo */
static uint32_t cen;                                     /* centesimas desde el principio */
static float sm[60], sb[60], sa[60];                     /* marca, bit y presencia de los ultimos 60 s */
static const float C10[8] = { 1.f, .70710678f, 0, -.70710678f, -1.f, -.70710678f, 0, .70710678f };
static float t12c[80], t12s[80], t1c[80], t1s[80];
static void segundo(void)                                /* ha acabado un segundo */
{
    static const uint8_t R[4][2] = { { 5, 18 }, { 23, 47 }, { 53, 77 }, { 84, 97 } };
    float x[4], y[4];
    for (uint32_t r = 0; r < 4u; r++) { x[r] = y[r] = 0; for (uint32_t i = R[r][0]; i <= R[r][1]; i++) { const uint32_t k = (i + (uint32_t)ho_fase) % 100u; x[r] += bi[k]; y[r] += bq[k]; } const float n = (float)(R[r][1] - R[r][0] + 1); x[r] /= n; y[r] /= n; }
    const float a = sqrtf(x[0] * x[0] + y[0] * y[0]) + 1e-9f;
    float p[4];
    for (uint32_t r = 0; r < 4u; r++) p[r] = (x[r] * x[0] + y[r] * y[0]) / a / a;       /* 1: alto; 0,18: bajo */
    const uint32_t k = ho_nb % 60u;
    sb[k] = p[1] - .6f; sm[k] = p[2] - .6f; sa[k] = a;
    if (sb[k] > .8f) sb[k] = .8f;
    if (sb[k] < -.8f) sb[k] = -.8f;
    if (sm[k] > .8f) sm[k] = .8f;
    if (sm[k] < -.8f) sm[k] = -.8f;
    ho_bits[k] = p[3] > .7f ? -1 : sm[k] > 0 ? 2 : sb[k] > 0 ? 1 : 0;
    ho_nb++;
    if (ho_nb < 60u) return;
    /* ha acabado el segundo 59? las seis marcas en su sitio, y ninguna mas */
    #define S(i) ((ho_nb + (i)) % 60u)                   /* el segundo i de la trama que acabaria ahora */
    float si = 0, no = 0;
    for (uint32_t i = 1; i < 60u; i++) if (i % 10u == 9u) si += sm[S(i)]; else no += sm[S(i)];
    if (si / 6.f < .1f || no / 53.f > -.15f) return;
    for (uint32_t i = 9; i < 60u; i += 10u) if (sm[S(i)] < -.1f) return;
    static const uint8_t Z[13] = { 1, 8, 14, 18, 24, 27, 28, 34, 42, 43, 44, 46, 48 };
    uint32_t mal = 0;
    for (uint32_t i = 0; i < 13u; i++) mal += sb[S(Z[i])] > 0;
    if (mal > 1u) return;
    #define B(i, w) (sb[S(i)] > 0 ? (w) : 0u)
    const uint32_t mu = B(10, 1u) + B(11, 2u) + B(12, 4u) + B(13, 8u), md = B(15, 1u) + B(16, 2u) + B(17, 4u), hu = B(20, 1u) + B(21, 2u) + B(22, 4u) + B(23, 8u), hd = B(25, 1u) + B(26, 2u);
    const uint32_t du = B(30, 1u) + B(31, 2u) + B(32, 4u) + B(33, 8u), dd = B(35, 1u) + B(36, 2u) + B(37, 4u) + B(38, 8u), dc = B(40, 1u) + B(41, 2u), au = B(4, 1u) + B(5, 2u) + B(6, 4u) + B(7, 8u), ad = B(51, 1u) + B(52, 2u) + B(53, 4u) + B(54, 8u);
    Trama_H t = { (uint8_t)(ho_hawai ? 3 : 2), (uint8_t)(hd * 10u + hu), (uint8_t)(md * 10u + mu), 59, (uint16_t)(dc * 100u + dd * 10u + du), (uint16_t)(2000u + ad * 10u + au), 0 };
    if (mu > 9u || md > 5u || hu > 9u || t.h > 23u || du > 9u || dd > 9u || !t.dia || t.dia > 366u || au > 9u || ad > 9u || t.ano < 2020u) return;
    /* donde empezo este segundo, con el golpe de 5 ms por fraccion de centesima */
    const float *const q = plie[ho_hawai];
    const uint32_t f = (uint32_t)ho_fase, sg = (f + 1u) % 100u, an = (f + 99u) % 100u;
    const float e0 = q[f], e1 = q[sg], e9 = q[an], fr = e1 > e9 ? e1 / (e0 + e1 + 1e-9f) : -e9 / (e0 + e9 + 1e-9f);
    t.n0 = ((double)(cen - 99u) + (double)fr) * 80. + 40. - 20.;      /* este segundo empezo hace 99 centesimas; el centro del golpe, menos medio golpe */
    da(&t);
}
static void wwv(float v)
{
    const uint32_t k = ho_n % 80u;
    ci[0] += v * C10[k & 7u]; cq[0] += v * C10[(k + 6u) & 7u];
    ci[1] += v * t12c[k]; cq[1] += v * t12s[k];
    ci[2] += v * t1c[k]; cq[2] += v * t1s[k];
    if (k != 79u) return;
    const uint32_t c = cen % 100u;
    for (int j = 0; j < 2; j++) { const float e = sqrtf(ci[j] * ci[j] + cq[j] * cq[j]); plie[j][c] += (e - plie[j][c]) * (cen < 1000u ? .3f : .06f); }
    bi[c] = ci[2]; bq[c] = cq[2];
    memset(ci, 0, sizeof ci); memset(cq, 0, sizeof cq);
    cen++;
    if (ho_fase >= 0 && c == ((uint32_t)ho_fase + 98u) % 100u) segundo();
    if (cen % 100u == 0 && cen >= 500u) {                /* cada segundo: donde cae el golpe */
        float mj = 0; int fa = -1, ha = 0;
        for (int j = 0; j < 2; j++) {
            float m = 0, d = 1e-9f; int f = 0;
            for (int i = 0; i < 100; i++) { m += plie[j][i] / 100.f; if (plie[j][i] > plie[j][f]) f = i; }
            for (int i = 0; i < 100; i++) if (i != f) d += (plie[j][i] - m) * (plie[j][i] - m) / 99.f;
            const float s = (plie[j][f] - m) / sqrtf(d);
            if (s > mj) { mj = s; fa = f; ha = j; }
        }
        ho_golpe = mj;
        if (mj < 3.5f) { if (ho_fase >= 0) { ho_fase = -1; ho_nb = 0; } }
        else if (ho_fase < 0 || (fa != ho_fase && plie[ha][fa] > 1.3f * plie[ho_hawai][ho_fase])) { const int e = ho_fase < 0 ? 50 : (fa - ho_fase + 100) % 100; if (e > 1 && e < 99) ho_nb = 0; ho_fase = fa; ho_hawai = (uint8_t)ha; }
    }
}
void Ho_Empieza(void (*f)(const Trama_H *))
{
    da = f; ho_n = ho_nb = ho_chu_octetos = 0; ho_fase = -1; ho_golpe = 0; on = 0; u_esp = 0; dant = 0; k_ = 0; cen = 0; chu_ano = 0;
    pon(&o1, 2225.f); pon(&o2, 2025.f);
    memset(plie, 0, sizeof plie); memset(ci, 0, sizeof ci); memset(cq, 0, sizeof cq); memset(ho_bits, -1, sizeof ho_bits);
    for (uint32_t i = 0; i < 80u; i++) { const float a = 6.2831853f * (float)i / 80.f; t1c[i] = cosf(a); t1s[i] = sinf(a); t12c[i] = cosf(12.f * a); t12s[i] = sinf(12.f * a); }
}
void Ho_Mete(const int16_t *x, uint32_t n) { for (; n; n--, ho_n++) { const float v = (float)*x++ / 32768.f; chu(v); wwv(v); } }
