/* SPDX-License-Identifier: GPL-2.0-or-later
 * EA2OY - los efectos (DS*), a 8 kHz, y la musica (D_*, en formato MUS) con un sintetizador de FM de dos operadores
 * que toca los instrumentos de GENMIDI, los del propio WAD. Escrito para LINCE; los formatos estan descritos en doomwiki.org. */
#include "doomdef.h"
#include "i_sound.h"
#include "sounds.h"
#include "w_wad.h"
#include "lprintf.h"
#include "global_data.h"
bool i_calla;
/* ---- efectos ---- */
/* La radio pide las muestras cuando quiere, tambien a mitad de otra cosa: donde esta cada trozo se mira cada vez (W_Mira). */
#define YA __asm__ volatile ("" ::: "memory")
static struct { volatile int l; uint32_t pos, paso, n; int vol; } vz[MAX_CHANNELS];      /* l: el trozo del WAD; 0 callado */
void I_StartSound(int id, int c, int vol, int sep)
{
    char n[9];
    (void)sep;
    vz[c].l = 0; YA;
    const sfxinfo_t *const s = &S_sfx[id];
    lsnprintf(n, sizeof n, "DS%s", s->link ? s->link->name : s->name);
    int l = W_CheckNumForName(n);
    if (l < 0) l = W_CheckNumForName("DSPISTOL");
    if (l < 0 || W_LumpLength(l) < 40) return;
    const byte *const d = W_CacheLumpNum(l);
    if (!d) return;
    const uint32_t hz = d[2] | (uint32_t)d[3] << 8, k = MIN(*(const uint32_t *)(d + 4), (uint32_t)W_LumpLength(l) - 8u);
    vz[c].n = k > 48u ? k - 32u : 0; vz[c].pos = 0; vz[c].paso = (hz << 14) / 8000u; vz[c].vol = MIN(vol, 127); YA; vz[c].l = l;
}
bool I_SoundIsPlaying(int c) { return vz[c].l != 0; }
void I_CallaCanal(int c) { vz[c].l = 0; }
static int32_t efectos(void)
{
    int32_t v = 0;
    for (int c = 0; c < MAX_CHANNELS; c++) if (vz[c].l) {
        const byte *const d = W_Mira(vz[c].l);
        const uint32_t i = vz[c].pos >> 14;
        if (!d || i + 1u >= vz[c].n) { vz[c].l = 0; continue; }
        const int32_t a = d[24u + i], b = d[25u + i];
        v += ((a - 128) * 64 + ((b - a) * (int32_t)(vz[c].pos & 16383u) >> 8)) * vz[c].vol >> 5;
        vz[c].pos += vz[c].paso;
    }
    return v;
}
/* ---- musica ---- */
#define VOCES 12
#define SILENCIO (511 << 16)
typedef struct { uint32_t fase, inc; int32_t att, tl; uint32_t a, d, r; uint8_t onda, etapa, sigue; int16_t s; } Op;     /* att: en 0,1875 dB, con 16 bits detras; etapa: 0 callada, 1 sube, 2 baja, 3 aguanta, 4 se suelta */
typedef struct { Op m, c; int fb, suma, ant, ant2, canal, nota, vel, vol; uint32_t edad, base; uint8_t gm, gc; } Voz;
static Voz *vo;                                          /* al final de la memoria grande: en la de la app no cabe */
uint32_t I_Voces(void *p) { if (p) { memset(p, 0, VOCES * sizeof *vo); vo = p; } return VOCES * sizeof *vo; }
static struct { byte prog, vol, bend, vel; } ca[16];
static const byte *gm;                                   /* GENMIDI, detras de su cabecera */
static int m_l = -1, m_otra, m_vol, m_pausa;
static uint32_t m_p, m_ini, m_n, m_espera, m_cuenta, m_edad;
static int16_t expo[64];                                 /* de atenuacion (de 32 en 32 pasos la mitad) a ganancia, 15 bits */
static uint32_t nota8[13];                               /* lo que avanza la fase en la octava de la nota 108 */
void I_InitSound(void)
{
    for (int c = 0; c < MAX_CHANNELS; c++) vz[c].l = 0;
    I_StopSong(0);
    gm = 0;
    const int l = W_CheckNumForName("GENMIDI");
    gm = l >= 0 && W_LumpLength(l) >= 8 + 175 * 36 ? (const byte *)W_Fija(l, PU_STATIC) + 8 : 0;
    /* 2^(-i/32): 0,1875 dB por paso; y las doce notas */
    uint32_t v = 32767u << 15;
    for (int i = 0; i < 64; i++) { expo[i] = (int16_t)(v >> 15); v = (uint32_t)((uint64_t)v * 64149u >> 16); }
    uint64_t f = 2247391000u;                            /* 4186,009 Hz a 8 kHz */
    for (int i = 0; i < 13; i++) { nota8[i] = (uint32_t)f; f = f * 1137589835u >> 30; }
}
static uint32_t ritmo(int r, int k) { r = r ? r * 4 + k : 0; return r < 4 ? 0 : (uint32_t)(427 * (4 + (r & 3))) << ((r >> 2) - 1); }     /* pasos por 16 muestras, con 16 bits detras */
static int32_t onda(uint32_t f, int w)
{
    const uint32_t i = f >> 19;
    const int32_t s = finesine[i] >> 2;                  /* +-16384 */
    if (!w) return s;
    if (w == 2) return s < 0 ? -s : s;
    if (w == 1) return s < 0 ? 0 : s;
    return i >> 11 & 1u ? 0 : s < 0 ? -s : s;
}
static void sobre(Op *o, int32_t *g)
{
    switch (o->etapa) {
    case 1: o->att -= o->a >= 380000u ? o->att : (int32_t)((int_64_t)o->att * (o->a * 11u) >> 22) + (int32_t)(o->a >> 4) + 1; if (o->att <= 0) { o->att = 0; o->etapa = 2; } break;
    case 2: o->att += (int32_t)o->d; if (o->att >= (int32_t)o->s << 16) { o->att = (int32_t)o->s << 16; o->etapa = o->sigue ? 3 : 4; } break;
    case 4: o->att += (int32_t)o->r; break;
    default: break;
    }
    if (o->att >= SILENCIO) { o->att = SILENCIO; if (o->etapa > 1) o->etapa = 0; }
    const int32_t a = (o->att >> 16) + o->tl;
    *g = !o->etapa || a >= 511 ? 0 : expo[a & 31] >> (a >> 5);
}
static uint32_t frec(int n8)                             /* n8: la nota por 64 */
{
    if (n8 < 0) n8 = 0;
    const int n = n8 >> 6, o = n / 12, r = n % 12, k = n8 & 63;
    const uint64_t f = nota8[r] + ((uint64_t)(nota8[r + 1] - nota8[r]) * (uint32_t)k >> 6);
    return (uint32_t)(o >= 9 ? f << (o - 9) : f >> (9 - o));
}
static uint32_t veces(uint32_t f, int m) { static const byte T[16] = { 1, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 20, 24, 24, 30, 30 }; const uint64_t q = (uint64_t)f * T[m & 15] >> 1; return q > 0x7FFFFFFFu ? 0 : (uint32_t)q; }
static void afina(Voz *v)
{
    const int b = v->canal >= 0 ? ca[v->canal].bend - 128 : 0;
    const uint32_t f = frec((int)v->base + b);
    v->m.inc = veces(f, v->gm); v->c.inc = veces(f, v->gc);
}
static void opera(Op *o, const byte *g, int oct, int extra)      /* g: caracter, ataque y caida, aguante y suelta, onda, escala, nivel */
{
    const int k = g[0] & 16 ? oct * 2 : oct / 2;
    static const byte KSL[4] = { 0, 16, 8, 32 };         /* por octava, en 0,1875 dB: 3, 1,5 y 6 */
    o->a = ritmo(g[1] >> 4, k); o->d = ritmo(g[1] & 15, k);
    o->s = (int16_t)((g[2] >> 4) == 15 ? 496 : (g[2] >> 4) * 16); o->r = ritmo(g[2] & 15, k);
    o->sigue = g[0] >> 5 & 1; o->onda = g[3] & 3; o->tl = (g[5] & 63) * 4 + KSL[g[4] >> 6] * MAX(oct - 2, 0) + extra;
    o->fase = 0; o->att = SILENCIO; o->etapa = 1;
}
static void suelta(int c, int n) { for (int i = 0; i < VOCES; i++) if (vo[i].canal == c && (n < 0 || vo[i].nota == n)) { if (vo[i].m.etapa) vo[i].m.etapa = 4; if (vo[i].c.etapa) vo[i].c.etapa = 4; vo[i].canal = -1; } }
static void toca(int c, int n)
{
    const int in = c == 15 ? 128 + n - 35 : ca[c].prog;
    if (!gm || in < 0 || in > 174) return;
    const byte *const g = gm + in * 36;
    const int doble = g[0] & 4 ? 2 : 1;
    for (int k = 0; k < doble; k++) {
        const byte *const q = g + 4 + k * 16;
        Voz *v = 0;
        for (int i = 0; i < VOCES; i++) if (!vo[i].c.etapa) { v = &vo[i]; break; }
        if (!v) {
            if (k) return;                               /* la segunda, solo si hay sitio */
            uint32_t m = 0;
            for (int i = 0; i < VOCES; i++) { const uint32_t e = m_edad - vo[i].edad + (vo[i].canal < 0 ? 100000u : 0); if (e >= m) { m = e; v = &vo[i]; } }
        }
        int no = (g[0] & 1 || c == 15 ? g[0] & 1 ? g[3] : 60 : n) + (g[0] & 1 ? 0 : (int16_t)(q[14] | q[15] << 8));
        while (no < 0) no += 12;
        while (no > 107) no -= 12;
        const int oct = no / 12 > 7 ? 7 : no / 12;
        v->canal = c; v->nota = n; v->vel = ca[c].vel; v->edad = m_edad++; v->ant = v->ant2 = 0;
        v->base = (uint32_t)(no * 64 + (k ? (g[2] - 128) / 2 : 0));
        v->fb = q[6] >> 1 & 7; v->suma = q[6] & 1;
        v->gm = q[0] & 15; v->gc = q[7] & 15;
        opera(&v->m, q, oct, 0); opera(&v->c, q + 7, oct, doble > 1 ? 16 : 0);
        afina(v);
    }
}
static void corta(void) { memset(vo, 0, VOCES * sizeof *vo); for (int i = 0; i < VOCES; i++) vo[i].canal = -1; }
void I_StopSong(int h) { (void)h; m_l = -1; corta(); }
void I_PauseSong(int h) { (void)h; m_pausa = 1; }
void I_ResumeSong(int h) { (void)h; m_pausa = 0; }
void I_SetMusicVolume(int v) { m_vol = v; }
static void principio(void) { m_p = m_ini; m_espera = 0; for (int i = 0; i < 16; i++) { ca[i].vol = 100; ca[i].bend = 128; ca[i].vel = 100; ca[i].prog = 0; } }
static const char CANCION[] = "e1m1 e1m2 e1m3 e1m4 e1m5 e1m6 e1m7 e1m8 e1m9 e2m1 e2m2 e2m3 e2m4 e2m5 e2m6 e2m7 e2m8 e2m9 e3m1 e3m2 e3m3 e3m4 e3m5 e3m6 e3m7 e3m8 e3m9 inter intro bunny victor introa runnin stalks countd betwee doom the_da shawn ddtblu in_cit dead stlks2 theda2 doom2 ddtbl2 runni2 dead2 stlks3 romero shawn2 messag count2 ddtbl3 ampie theda3 adrian messg2 romer2 tense shawn3 openin evil ultima read_m dm2ttl dm2int ";
void I_PlaySong(int c, int otra)
{
    char n[9];
    I_StopSong(0);
    const char *s = CANCION;
    while (--c > 0) while (*s++ != ' ') ;
    n[0] = 'D'; n[1] = '_'; n[2] = 0;
    for (int i = 2; i < 8 && *s != ' '; i++) { n[i] = *s++; n[i + 1] = 0; }
    const int l = W_CheckNumForName(n);
    if (l < 0 || W_LumpLength(l) < 20) return;
    const byte *const d = W_CacheLumpNum(l);
    if (!d || memcmp(d, "MUS\x1a", 4)) return;           /* las que son MIDI, en silencio */
    m_ini = d[6] | (uint32_t)d[7] << 8; m_n = (uint32_t)W_LumpLength(l);
    principio();
    m_otra = otra; m_pausa = 0; m_cuenta = 0; YA; m_l = l;
}
void I_Toca(void)
{
    for (int c = 0; c < MAX_CHANNELS; c++) if (vz[c].l) W_Mira(vz[c].l);
    if (m_l >= 0) W_CacheLumpNum(m_l);
}
static void partitura(void)
{
    const byte *const d = W_Mira(m_l);
    if (!d) return;
    for (int tope = 0; tope < 400; tope++) {
        if (m_p + 4u > m_n) { m_l = -1; return; }
        const byte e = d[m_p++], c = e & 15;
        switch (e >> 4 & 7) {
        case 0: suelta(c, d[m_p++] & 127); break;
        case 1: { const byte n = d[m_p++]; if (n & 128) ca[c].vel = d[m_p++] & 127; toca(c, n & 127); break; }
        case 2: ca[c].bend = d[m_p++]; for (int i = 0; i < VOCES; i++) if (vo[i].canal == c) afina(&vo[i]); break;
        case 3: { const byte s = d[m_p++]; if (s == 10 || s == 11) suelta(c, -1); else if (s == 14) { ca[c].vol = 100; ca[c].bend = 128; } break; }
        case 4: { const byte k = d[m_p++], v = d[m_p++]; if (!k) ca[c].prog = v & 127; else if (k == 3) ca[c].vol = v & 127; break; }
        case 6: if (!m_otra) { I_StopSong(0); return; } for (int i = 0; i < 16; i++) suelta(i, -1); principio(); m_espera = 1; return;
        default: break;
        }
        if (e & 128) {
            uint32_t t = 0;
            for (int i = 0; i < 5 && m_p < m_n; i++) { const byte b = d[m_p++]; t = t << 7 | (b & 127u); if (!(b & 128)) break; }
            m_espera = t;
            if (t) return;
        }
    }
}
RAPIDO static int32_t musica(void)
{
    static int32_t gan[VOCES][2];
    if (m_l < 0 || m_pausa || !gm) return 0;
    if (!(m_cuenta & 15u)) for (int i = 0; i < VOCES; i++) if (vo[i].c.etapa) {
        sobre(&vo[i].m, &gan[i][0]); sobre(&vo[i].c, &gan[i][1]);
        if (vo[i].canal >= 0) vo[i].vol = ca[vo[i].canal].vol;
        gan[i][1] = gan[i][1] * vo[i].vel / 127 * vo[i].vol / 127;
    }
    static uint32_t tic;
    m_cuenta++;
    tic += 140;
    if (tic >= 8000u) { tic -= 8000u; if (m_espera) m_espera--; if (!m_espera) partitura(); if (m_l < 0) return 0; }
    int32_t s = 0;
    for (int i = 0; i < VOCES; i++) {
        Voz *const v = &vo[i];
        if (!v->c.etapa) continue;
        const int32_t m = onda(v->m.fase + (v->fb ? (uint32_t)(v->ant + v->ant2) << (11 + v->fb) : 0), v->m.onda) * gan[i][0] >> 15;
        v->ant2 = v->ant; v->ant = m;
        v->m.fase += v->m.inc;
        if (v->c.inc) s += onda(v->c.fase + (v->suma ? 0 : (uint32_t)m << 20), v->c.onda) * gan[i][1] >> 15;
        if (v->suma && v->m.inc) s += m * gan[i][1] >> 15;
        v->c.fase += v->c.inc;
    }
    return s * m_vol / 20;
}
int32_t I_Muestra(void)
{
    if (i_calla) return 0;
    const int32_t v = efectos() + musica();
    return v > 30000 ? 30000 : v < -30000 ? -30000 : v;
}
