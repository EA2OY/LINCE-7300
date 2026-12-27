/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - CARRERAS, el sonido: cuatro canciones propias (melodia con eco, arpegio, bajo y bateria) y el coche, muestra a muestra a 8 kHz.
 * La musica y los efectos llevan cada uno su volumen. */
#pragma GCC optimize("O2")
#include "app.h"
volatile uint32_t mu_vol = 5, ef_vol = 6;
volatile int32_t mo_rpm, mo_gas, mo_chirria, mo_tierra, mo_viento;
const char *const MU_N[N_MUS][2] = { { "BRISA", "BREEZE" }, { "NEÓN", "NEON" }, { "A FONDO", "FULL THROTTLE" }, { "HORIZONTE", "HORIZON" } };
/* melodia en corcheas: nota y octava (en mayuscula, sostenido), .. sigue, -- calla. Acordes, uno por compas: minuscula, menor; Q, fa sostenido menor */
static const struct { uint16_t semi; char ac[17]; const char *me; } CAN[N_MUS] = {
{ 940, "GeCDGeaDCDbeCDGG",
 "d5..g5..b5a5g5.." "b5..g5..e5..g5.." "e5..g5..c6b5g5.." "a5....F5a5..--.." "d5..g5..b5a5g5.." "b5..d6..b5a5g5.." "c6..b5a5..g5a5.." "F5..........--.."
 "g5..g5e5g5..a5.." "a5..a5F5a5..b5.." "b5..b5F5b5..d6.." "c6b5..g5....e5.." "e5g5c6..b5..g5.." "F5a5d6..c6..a5.." "b5..a5g5....d5.." "g5......--..--.." },
{ 1200, "aFCGaFCEdaFGdaEE",
 "a4....e5....d5c5" "c5....a4....c5d5" "e5....g5....e5.." "d5....b4....g4.." "a4....e5....a5g5" "f5....c5....f5g5" "g5....e5....c5.." "b4....G4....e5.."
 "f5..e5d5....f5.." "e5..c5a4....e5.." "a5..g5f5....c5.." "b5..a5g5....d5.." "f5..e5f5..a5...." "e5..d5e5..c6...." "b5....G5....e5.." "b5..........--.." },
{ 800, "eeCDeeCBGDaeCDee",
 "e5e5..g5..e5b4.." "e5e5..a5..g5F5.." "g5g5..e5..c5g5.." "F5F5..d5..a5F5.." "e5e5..g5..e5b5.." "b5b5..a5..g5F5.." "g5..a5g5..e5c5.." "D5....F5....b4.."
 "b5....a5g5..d5.." "a5....g5F5..d5.." "c6....b5a5..e5.." "b5....g5e5..b4.." "e5g5c6..b5..g5.." "F5a5d6..c6..a5.." "b5..g5..e5..g5.." "e5......--..--.." },
{ 1034, "DAbGDAGAGAQbGADD",
 "F5..e5d5..a4d5.." "e5..d5C5..a4e5.." "F5..e5d5..b4F5.." "g5..F5d5..b4d5.." "a5..F5d5..a4d5.." "C5..e5a5..g5e5.." "b5..a5g5..d5g5.." "a5..........--.."
 "b5....d6..b5g5.." "a5....C6..a5e5.." "a5..F5C5..F5a5.." "b5..F5d5..F5b5.." "g5..b5d6..b5g5.." "a5..C6e6..C6a5.." "d6..a5F5..a5d5.." "d5......--..--.." } };
static const uint16_t H7[12] = { 2093, 2217, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951 };
static uint32_t inc(int n) { return n < 0 ? 0u : ((uint32_t)H7[n % 12] * 536871u) >> (7 - n / 12); }      /* n: semitonos desde do 0 */
static int semi_(char c) { static const uint8_t S[7] = { 9, 11, 0, 2, 4, 5, 7 }; return c >= 'a' ? S[c - 'a'] : S[c - 'A'] + 1; }
static volatile int can = -1; static volatile uint32_t nueva;
void Mu_Pon(int k) { if (k == can) return; can = k; nueva = 1; }
static volatile uint32_t ef_k = 99, ef_n;
void Mu_Efecto(int k) { ef_k = (uint32_t)k; ef_n++; }
static uint32_t az = 0x1D872B41u;
static inline int32_t ruido(void) { az ^= az << 13; az ^= az >> 17; az ^= az << 5; return (int32_t)(az >> 16) - 32768; }
static inline int32_t tri(uint32_t f) { const int32_t t = (int32_t)(f >> 15); return t < 65536 ? t - 32768 : 98303 - t; }
static inline int32_t sen(uint32_t f) { const int32_t t = tri(f + 0x40000000u); return (t * (49152 - ((t < 0 ? -t : t) >> 1)) >> 15); }      /* casi un seno: 1,5 t - 0,5 t|t| */

static int32_t musica(void)
{
    static uint32_t pos, paso, comp, f1, f2, i1, fa, ia, fb, ib, em, ea, eb, ek, es, eh, fk, lp, pw;
    static int32_t lb, hh, la; static int16_t eco[1536]; static uint32_t pe;
    if (nueva) { nueva = 0; pos = paso = comp = 0; em = ea = eb = ek = es = eh = 0; i1 = 0; memset(eco, 0, sizeof eco); }
    const int k = can;
    if (k < 0) return 0;
    if (!pos) {                                          /* una semicorchea */
        const uint32_t c = comp & 15u, vez = comp >> 4;
        const char a = CAN[k].ac[c];
        const int ra = a == 'Q' ? 6 : semi_((char)(a | 32)), men = a >= 'a' || a == 'Q', p = (int)(paso & 15u);
        const int calla = vez % 4u == 0u && c < 4u && comp < 16u, rompe = c == 15u && p >= 8;
        if (!(p & 1)) {                                  /* la melodia, y el bajo en corcheas con octava */
            const char *const m = CAN[k].me + (c * 8u + (uint32_t)p / 2u) * 2u;
            if (!calla && *m != '.') { if (*m == '-') i1 = 0; else { i1 = inc(semi_(*m) + (m[1] - '0') * 12); em = 32767; } }
            ib = inc(ra + 12 + (p % 8 == 6 ? 12 : 0) + (p == 14 ? 7 - 12 * 0 : 0)); if (!(p & 3) || k != 1 || p % 8 == 6) eb = 32767;
        }
        static const int8_t AR[4][8] = { { 0, 1, 2, 3, 2, 1, 2, 3 }, { 0, 2, 1, 2, 3, 2, 1, 2 }, { 0, 0, 2, 0, 3, 0, 2, 1 }, { 0, 1, 2, 1, 3, 1, 2, 1 } };
        const int g = AR[(k + (int)vez) & 3][p & 7]; ia = inc(ra + 48 + (g == 0 ? 0 : g == 1 ? (men ? 3 : 4) : g == 2 ? 7 : 12)); ea = 32767;
        if (p % 8 == 0 || (k == 2 && p % 4 == 0) || (k != 1 && p == 10)) { ek = 32767; fk = 0; }
        if (p % 8 == 4 || (rompe && (p & 1) == 0)) es = 32767;
        eh = p % 4 == 2 ? 32767 : p & 1 ? 9000 : 17000;
        if (calla && c < 2u) es = 0;
        if (++paso == 16u) { paso = 0; comp++; }
    }
    if (++pos >= CAN[k].semi) pos = 0;
    int32_t v = 0;
    if (i1) {                                            /* dos pulsos casi iguales y un poco de vibrato */
        lp += 2900000u; pw += 190000u;
        const uint32_t d = i1 + (uint32_t)((int32_t)(i1 >> 14) * (sen(lp) >> 8) / 2);
        f1 += d; f2 += d + (d >> 8); em -= em * 5u >> 16;
        const uint32_t an = 0x60000000u + (uint32_t)(tri(pw) * 9000);
        la += (((f1 < an ? 5200 : -3100) + (f2 < an ? 5200 : -3100)) - la) * 150 >> 8;
        v += la * (int32_t)(em >> 3) >> 12;
    } else la = 0;
    pe = (pe + 1u) % 1536u; const int32_t e = eco[pe]; eco[pe] = (int16_t)((v + e) * 5 / 14); v += e;
    if (ea > 60u) { fa += ia; ea -= ea * 44u >> 16; v += (tri(fa) + (fa >> 31 ? 9000 : -9000)) / 9 * (int32_t)(ea >> 3) >> 12; }
    if (eb > 60u) { fb += ib; eb -= eb * 16u >> 16; const int32_t s = ((int32_t)(fb >> 16) - 32768) / 2 + tri(fb) / 3; lb += (s - lb) * (60 + (int32_t)(eb >> 8)) >> 8; v += lb * (int32_t)(eb >> 3) >> 12; }
    if (ek > 60u) { ek -= ek * 60u >> 16; fk += (45u + (ek * (ek >> 7) >> 15)) * 536871u; v += sen(fk) / 2 * (int32_t)(ek >> 3) >> 12; }
    const int32_t r = ruido();
    if (es > 60u) { es -= es * 62u >> 16; v += (r / 3 + tri(fk + (uint32_t)pos * 96636764u) / 6) * (int32_t)(es >> 3) >> 12; }
    if (eh > 60u) { eh -= eh * 260u >> 16; const int32_t q = r - hh; v += q / 11 * (int32_t)(eh >> 3) >> 12; }
    hh = r;
    return v / 2;
}
static int32_t coche(void)
{
    static uint32_t f, n1, fs; static int32_t rp, g, lp, lp2, ch, ti, vi, t2, w;
    if (!(++n1 & 31u)) { rp += (mo_rpm * 64 - rp) / 24; g += (mo_gas * 64 - g) / 24; ch += (mo_chirria * 64 - ch) / 14; ti += (mo_tierra * 64 - ti) / 10; vi += (mo_viento * 64 - vi) / 30; w = ruido() / 600; }
    if (rp < 64) return 0;
    const int32_t r = rp >> 6, ga = g >> 6;
    f += (uint32_t)(34 + r * 5 / 8 + (n1 >> 9 & 1u)) * 536871u;
    const int32_t a = (int32_t)(f >> 16) - 32768, b = (int32_t)((f * 2u) >> 16) - 32768, c = (f * 3u >> 31 ? 12000 : -12000);
    const int32_t s = a * 5 / 8 + b / 3 + c / 3;
    lp += (s - lp) * (22 + ga / 5 + r / 6) >> 8; lp2 += (lp - lp2) * (90 + ga / 4) >> 8;
    int32_t v = lp2 * (110 + ga / 3 + r / 5) >> 8;
    const int32_t z = ruido();
    if (ch > 64) { fs += (uint32_t)(820 + w * 3 + (ch >> 8)) * 536871u; v += (tri(fs) / 4 + tri(fs * 2u + (fs >> 2)) / 7 + z / 14) * ((ch >> 6) > 256 ? 256 : ch >> 6) >> 8; }
    t2 += (z - t2) / 5;
    if (ti > 64) v += t2 * ((ti >> 6) > 300 ? 300 : ti >> 6) >> 8;
    v += t2 * (vi >> 6) >> 11;
    return v * 5 / 8;
}
static int32_t efecto(void)
{
    static uint32_t n = 99999, k, vis, f; static int32_t e, lp;
    if (vis != ef_n) { vis = ef_n; k = ef_k; n = 0; f = 0; e = 32767; }
    if (n > 9000u) return 0;
    const uint32_t t = n++;
    static const uint16_t CO[4] = { 659, 784, 988, 1319 }, FI[8] = { 523, 659, 784, 1047, 784, 1047, 1319, 1568 };
    uint32_t hz = 0;
    int32_t v = 0;
    switch (k) {
    case 0: if (t < 1300u) { f += 660u * 536871u; v = sen(f) / 3; } break;
    case 1: if (t < 5200u) { f += 1320u * 536871u; v = sen(f) / 3; } break;
    case 2: e -= e >> 10; lp += (ruido() - lp) >> (t < 700u ? 1 : 2); v = lp * (e >> 7) >> 8; f += (120u - (t >> 6 > 80u ? 80u : t >> 6)) * 536871u; v += sen(f) / 2 * (e >> 7) >> 8; break;
    case 3: if (t < 4000u) hz = CO[t / 640u > 3u ? 3u : t / 640u]; break;
    case 4: if (t < 3600u) { lp += (ruido() - lp) / 4; v = lp * (int32_t)(t < 1200u ? t : (3600u - t) / 2u) / 1500; } break;
    case 5: hz = FI[t / 1000u > 7u ? 7u : t / 1000u]; break;
    default: if (t < 260u) v = ruido() / 9; break;
    }
    if (hz) { f += hz * 536871u; v = (f >> 31 ? 5000 : -5000) + tri(f) / 5; }
    return v;
}
int32_t Son_Grabado(void)
{
    if (!son_on) return 0;
    int32_t v = 0;
    if (mu_vol) v += musica() * (int32_t)(mu_vol * mu_vol + mu_vol) / 72;
    if (ef_vol) v += (coche() + efecto()) * (int32_t)(ef_vol * ef_vol + ef_vol) / 72;
    v = v * 5 / 4;
    return v > 24000 ? 24000 + (v - 24000) / 4 : v < -24000 ? -24000 + (v + 24000) / 4 : v;
}
