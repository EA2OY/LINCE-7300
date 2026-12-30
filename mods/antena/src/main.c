/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - ANTENA: analizador de antena. La 7300 mide cuanto vuelve, no la fase: ROE si, resistencia y reactancia no.
 * medir.c es lo unico que transmite, y solo tras EMITIR Y MEDIR. ui.tick mide y atiende al dedo; el hilo dibuja y usa la SD. */
#include <string.h>
#include "antena.h"
#include "ic705_ui.h"
#include "../../comun/letra2_usa.h"
#include "../../comun/ayuda.h"
#include "../../comun/teclado.h"
#include "ayuda_txt.h"
static const char F_SET[] = "C:\\IC-705\\ANTENA.SET", F_SONDA[] = "C:\\IC-705\\ANTSONDA.CSV";
static char f_hue[] = "C:\\IC-705\\ANTENA1.CSV";
enum { PG_PANEL, PG_AYUDA = 4, PG_EMPIEZA = 5, PG_TECLA = 6 };
static volatile uint32_t m_on, listo, guarda, guarda_datos, bloques, ms_hilo, pag, pintando, pintado, olvida, cerrar_voz;
static volatile uint32_t sd_pide;                        /* al hilo: 1 guardar, 2 ver, 3 comparar, 4 borrar, 5 la sonda */
uint32_t ahora;
Medida med, otra;
static Medida tmp;
Hueco hue[N_HUE];
Mejor tod[N_BAN];
uint16_t his[N_HIS];
uint32_t his_n, marca[2], obj_hz;
volatile uint32_t vista, volver, eligiendo, marca_sel, slot, seguro, cambio, plan_que, acoplador;
Medidor mv;
void on_audio(const int16_t *x) { (void)x; bloques++; }

/* ---- lo que se toca: el hilo escribe en una copia mientras se usa la otra ---- */
typedef struct { int16_t x, y, w, h; int32_t a, g; } Sitio;
#define N_SIT 40u
static Sitio sit[2][N_SIT];
static uint8_t sit_n[2];
static volatile uint8_t sit_v;
static uint32_t z_calla;
void Z_pon(int x, int y, int w, int h, int a, int g)
{
    const uint32_t v = sit_v ^ 1u, n = sit_n[v];
    if (z_calla || n >= N_SIT) return;
    sit[v][n] = (Sitio){ (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, a, g };
    sit_n[v]++;
}
static int busca(int x, int y, Sitio *r)
{
    const uint32_t v = sit_v;
    int hay = 0;
    for (uint32_t i = 0; i < sit_n[v]; i++) { const Sitio *s = &sit[v][i]; if (x >= s->x && x < s->x + s->w && y >= s->y && y < s->y + s->h) { *r = *s; hay = 1; } }
    return hay;
}

/* ---- el hilo: pantalla y SD ---- */
#define FILAS 136
static uint8_t *buf;
uint8_t L_color(uint32_t c) { return (uint8_t)ic_gfx_color(c); }
static uint32_t clave(void)
{
    uint32_t c = cambio * 31u + M_i;
    c = c * 31u + M_fase; c = c * 31u + M_fin; c = c * 31u + M_mal; c = c * 31u + vista; c = c * 31u + his_n; c = c * 31u + idioma; c = c * 31u + seguro; c = c * 31u + acoplador;
    if (vista == V_MEDID) c = c * 31u + ahora / 200u;
    return c;
}
static void pinta(void)
{
    static uint32_t cl, hecho;
    if (olvida) { olvida = 0; L_olvida(); hecho = 0; }
    const uint32_t c = clave();
    if (hecho && c == cl) return;
    cl = c;
    sit_n[sit_v ^ 1u] = 0;
    int bien = 1;
    Foto();
    for (int y = 0; y < LH; y += FILAS) {
        lz = (uint8_t *)((uintptr_t)buf - (uintptr_t)(y * LW));
        ly0 = y;
        ly1 = y + FILAS;
        z_calla = y > 0;
        Pinta();
        bien &= ic_gfx_copy(0, (uint32_t)y, LW, FILAS, buf, 1);
    }
    sit_v ^= 1u;
    hecho = (uint32_t)bien;
    if (bien) pintado = 1;
}
static void carga(void)
{
    uint8_t b[20] = { 0 };
    const int f = ic_file_open(F_SET, 0);
    if (f < 0) return;
    uint32_t n = 0;
    for (int r; n < 17u && (r = ic_file_read(f, b + n, 17u - n)) > 0;) n += (uint32_t)r;
    ic_file_close(f);
    uint32_t s = 0;
    for (uint32_t i = 0; i < 16u; i++) s += b[i];
    if (n != 17u || memcmp(b, "ANT1", 4) || b[16] != (uint8_t)s) return;
    Cfg c;
    memcpy(&c, b + 4, sizeof c);
    if (c.w > 3u || c.corte > 3u || c.escucha > 1u || c.acop > 1u || c.np > 3u || c.antena > 2u || c.banda > N_BAN || c.ancho > 7u || c.probada > 1u) return;
    cfg = c;
}
static int escribe(const char *path, const void *b, uint32_t n)
{
    ic_file_delete(path);
    const int f = ic_file_open(path, 1);
    if (f < 0) return 0;
    const int ok = ic_file_write(f, b, n) == (int)n;
    return ic_file_close(f) == 0 && ok;
}
static void salva(void)
{
    uint8_t b[17] = { 'A', 'N', 'T', '1' };
    memcpy(b + 4, &cfg, sizeof cfg);
    for (uint32_t i = 0; i < 16u; i++) b[16] = (uint8_t)(b[16] + b[i]);
    ic_log_u32("antena.ajustes", (uint32_t)escribe(F_SET, b, 17));
}
#define N_TXT 2200u
static char *txt;
static char *pn(char *p, uint32_t v, char fin) { p = F_num(p, v); *p++ = fin; *p = 0; return p; }
static uint32_t sn(const char **p)                       /* el numero que viene, y su separador; las decimas se saltan */
{
    uint32_t v = 0, k = 0;
    while (**p >= '0' && **p <= '9' && k++ < 9u) v = v * 10u + (uint32_t)(*(*p)++ - '0');
    while (**p && **p != ';' && **p != '\n') (*p)++;
    if (**p) (*p)++;
    return v;
}
static const char *archivo(uint32_t i) { f_hue[sizeof f_hue - 6u] = (char)('1' + i); return f_hue; }
/* un CSV que abre cualquier hoja de calculo. rho, de 0 a 4096, es lo que vuelve a leer la app */
static int guarda_medida(uint32_t i, const Medida *m)
{
    char *p = txt;
    strcpy(p, "ANTENA;"); p += 7;
    p = pn(p, m->banda, ';'); p = pn(p, m->dia, ';'); p = pn(p, m->mes, ';'); p = pn(p, m->hora, ';'); p = pn(p, m->min, ';'); p = pn(p, m->w, '\n');
    strcpy(p, "Hz;rho;estado;ROE;retorno_dB\n"); p += strlen(p);
    for (uint32_t k = 0; k < m->n; k++) {
        const Punto *q = &m->p[k];
        p = pn(p, q->hz, ';'); p = pn(p, q->rho, ';'); p = pn(p, q->st, ';');
        if (q->st == P_BIEN) { p = F_roe(p, roe(q->rho)); *p++ = ';'; p = F_dec(p, Retorno(q->rho)); } else *p++ = ';';
        *p++ = '\n';
    }
    return escribe(archivo(i), txt, (uint32_t)(p - txt));
}
static int lee_medida(uint32_t i, Medida *m)
{
    memset(m, 0, sizeof *m);
    const int f = ic_file_open(archivo(i), 0);
    if (f < 0) return 0;
    uint32_t n = 0;
    for (int r; n < N_TXT - 1u && (r = ic_file_read(f, txt + n, N_TXT - 1u - n)) > 0;) n += (uint32_t)r;
    ic_file_close(f);
    txt[n] = 0;
    if (strncmp(txt, "ANTENA;", 7)) return 0;
    const char *p = txt + 7;
    const uint32_t ba = sn(&p), di = sn(&p), me = sn(&p), ho = sn(&p), mi = sn(&p), w = sn(&p);
    if (ba > N_BAN || di > 31u || me > 12u || ho > 23u || mi > 59u || w > 100u) return 0;
    m->banda = (uint8_t)ba; m->dia = (uint8_t)di; m->mes = (uint8_t)me; m->hora = (uint8_t)ho; m->min = (uint8_t)mi; m->w = (uint8_t)w;
    while (*p && *p != '\n') p++;
    if (*p) p++;
    uint32_t ant = 0;
    while (*p && m->n < N_PUN) {
        Punto *q = &m->p[m->n];
        const uint32_t hz = sn(&p), rho = sn(&p), st = sn(&p);
        while (*p && p[-1] != '\n') p++;
        if (hz <= ant || hz > 74800000u || st > P_NEGADA || (st == P_BIEN && rho > 4096u)) return 0;
        ant = hz;
        q->hz = hz; q->st = (uint8_t)st; q->rho = (uint16_t)(st == P_BIEN ? rho : SIN_RHO); q->banda = m->banda;
        m->n++;
    }
    m->si = m->n >= 2u;
    return m->si;
}
static void resume(uint32_t i, const Medida *m)
{
    uint32_t h = 0, r = 4096;
    Hueco q = { 0 };
    if (m->si) { Minimo(m, &h, &r); q = (Hueco){ 1, m->banda, m->dia, m->mes, m->hora, m->min, (uint16_t)roe(r), m->p[0].hz, m->p[m->n - 1u].hz, h }; }
    hue[i] = q;
}
/* la sonda: lo leido mientras el operador transmitia */
typedef struct { uint16_t t, d, r, rho, te; int16_t po, sw, vd; } Fila;
#define N_FIL 400u
static Fila *fil;
static int guarda_sonda(void)
{
    char b[96], *p;
    ic_file_delete(F_SONDA);
    const int f = ic_file_open(F_SONDA, 1);
    if (f < 0) return 0;
    strcpy(b, "ms;directa;reflejada;rho;temperatura;potencia;ROE_radio;tension\n");
    int ok = ic_file_write(f, b, (uint32_t)strlen(b)) == (int)strlen(b);
    for (uint32_t i = 0; ok && i < mv.filas; i++) {
        const Fila *q = &fil[i];
        p = pn(b, q->t * 10u, ';'); p = pn(p, q->d, ';'); p = pn(p, q->r, ';'); p = pn(p, q->rho, ';'); p = pn(p, q->te, ';');
        p = pn(p, q->po < 0 ? 0u : (uint32_t)q->po, ';'); p = pn(p, q->sw < 0 ? 0u : (uint32_t)q->sw, ';'); p = pn(p, q->vd < 0 ? 0u : (uint32_t)q->vd, '\n');
        ok = ic_file_write(f, b, (uint32_t)(p - b)) == (int)(p - b);
    }
    return ic_file_close(f) == 0 && ok;
}
static void sd_hace(void)
{
    const uint32_t q = sd_pide, i = slot;
    int ok = 0;
    if (!q) return;
    if (q == 1u) { tmp = med; ok = guarda_medida(i, &tmp); if (ok) resume(i, &tmp); }
    else if (q == 2u || q == 3u) {
        ok = lee_medida(i, &tmp);
        if (ok && !M_fase) {
            if (q == 3u) otra = tmp;
            else { med = tmp; uint32_t h, r; if (Minimo(&med, &h, &r)) { marca[0] = h; marca[1] = med.p[med.n - 1u].hz; } if (med.banda <= N_BAN) cfg.banda = med.banda; }
            vista = V_BANDA;
        }
    } else if (q == 4u) { ok = ic_file_delete(archivo(i)) == 0; if (ok) resume(i, &(Medida){ 0 }); }
    else if (q == 5u) ok = guarda_sonda();
    seguro = ok ? 3u : 4u;
    sd_pide = 0;
    cambio++;
    ic_log_u32("antena.sd", q * 10u + (uint32_t)ok);
}
static void worker(void *a)
{
    (void)a;
    Dat_Carga();
    if (!mi_call[0]) { char c[12]; Dat_Propone(c); if (Dat_Indicativo(c)) strcpy(mi_call, c); }
    carga();
    buf = ic_alloc(LW * FILAS);
    txt = ic_alloc(N_TXT);
    fil = ic_alloc(N_FIL * sizeof(Fila));
    if (!buf || !txt || !fil) { ic_log("antena.sin_memoria"); return; }
    for (uint32_t i = 0; i < N_HUE; i++) { lee_medida(i, &tmp); resume(i, &tmp); }
    M_Hilo();                                            /* si quedo una marca, la lee antes de nada */
    listo = 1;
    ic_log("antena.lista");
    for (;;) {
        if (ic_module_stopping()) { Voz_Cierra(); M_Hilo(); return; }
        M_Hilo();
        if (cerrar_voz && !M_fase) { cerrar_voz = 0; Voz_Cierra(); }
        if (guarda) { guarda = 0; salva(); }
        if (guarda_datos) { guarda_datos = 0; Dat_Guarda(); }
        sd_hace();
        pintando = 1;
        if (m_on && pag == PG_PANEL && !ic_launcher_open()) pinta();
        pintando = 0;
        ic_sleep_ms(10);
        ms_hilo += 10u;
    }
}

/* ---- preparar una medida ---- */
static void tramo(uint32_t *lo, uint32_t *hi)
{
    static const uint32_t K[8] = { 0, 25, 50, 100, 200, 500, 1000, 2000 };
    const uint32_t b = cfg.banda;
    if (b < N_BAN && !cfg.ancho) { *lo = BAN[b].lo; *hi = BAN[b].hi; return; }
    const uint32_t w = (cfg.ancho ? K[cfg.ancho & 7u] : 100u) * 1000u;
    uint32_t c = ic_frequency_hz();
    if (b < N_BAN) c = med.si && med.banda == b && marca[marca_sel & 1u] ? marca[marca_sel & 1u] : BAN[b].lo / 2u + BAN[b].hi / 2u;      /* alrededor de la marca elegida */
    c = (c + 500u) / 1000u * 1000u;
    if (c < w / 2u + 200000u) c = w / 2u + 200000u;
    if (c > 74600000u - w / 2u) c = 74600000u - w / 2u;
    *lo = c - w / 2u;
    *hi = c + w / 2u;
}
static uint32_t mide_que, plan_n;
static void planea(void)                                 /* deja los puntos en M_p, y ensena lo que va a hacer */
{
    static const uint8_t NP[4] = { 9, 15, 21, 31 };
    uint32_t n = 0, lo, hi;
    if (M_fase) return;
    mide_que = vista;
    if (vista == V_TODAS) {
        const uint32_t que = cfg.todas_l | (uint32_t)cfg.todas_h << 8;
        for (uint32_t i = 0; i < N_BAN && n + 3u <= N_PUN; i++)
            if (que >> i & 1u) for (uint32_t k = 0; k < 3u; k++) { M_p[n].hz = BAN[i].lo + (BAN[i].hi - BAN[i].lo) / 100u * (k == 0 ? 10u : k == 1 ? 50u : 90u); M_p[n++].banda = (uint8_t)i; }
    } else if (vista == V_AJUSTE) {
        for (; n < 40u; n++) { M_p[n].hz = obj_hz; M_p[n].banda = 0; }
    } else {
        tramo(&lo, &hi);
        const uint32_t k = NP[cfg.np & 3u];
        for (; n < k; n++) { M_p[n].hz = lo + (uint32_t)((uint64_t)(hi - lo) * n / (k - 1u)); M_p[n].banda = cfg.banda; }
    }
    if (!n) return;
    M_n = plan_n = n;
    plan_que = mide_que;
    volver = vista;
    vista = V_PLAN;
    const uint8_t c[2] = { 0x1C, 1 };
    uint8_t r[6] = { 0 };
    const int k = civ(c, 2, r, sizeof r);
    acoplador = k >= 3 && r[2] > 0;
}
static void emitir(void)
{
    vista = volver;
    if (!M_Empieza(plan_n)) { M_fin = FIN_TX; return; }
    if (mide_que == V_BANDA) {
        struct ic_clock t;
        ic_clock(&t);
        const uint32_t lo = M_p[0].hz, hi = M_p[plan_n - 1u].hz;
        med.si = 0;
        for (uint32_t i = 0; i < plan_n; i++) med.p[i] = M_p[i];
        med.banda = cfg.banda; med.dia = t.day; med.mes = t.month; med.hora = t.hour; med.min = t.min; med.w = (uint8_t)M_vatios();
        med.n = (uint8_t)plan_n;
        if (marca[0] < lo || marca[0] > hi) marca[0] = lo + (hi - lo) / 4u;
        if (marca[1] < lo || marca[1] > hi) marca[1] = hi - (hi - lo) / 4u;
    } else if (mide_que == V_TODAS) {
        for (uint32_t i = 0; i < plan_n; i++) tod[M_p[i].banda % N_BAN].st = P_NADA;
    } else his_n = 0;
}
void M_Hecho(uint32_t i)
{
    const Punto *p = &M_p[i];
    if (mide_que == V_BANDA) { if (i < med.n) { med.p[i] = *p; if (p->st == P_BIEN) med.si = 1; } }
    else if (mide_que == V_TODAS) {
        Mejor *t = &tod[p->banda % N_BAN];
        if (p->st == P_BIEN) { if (t->st != P_BIEN || p->rho < t->rho) *t = (Mejor){ p->rho, P_BIEN, p->hz }; }
        else if (t->st != P_BIEN) t->st = p->st;
    } else his[his_n++ % N_HIS] = p->rho;
    cambio++;
}

/* ---- los medidores mientras transmite el operador ---- */
static void sonda(void)
{
    static uint32_t t_l, t_s, n_l, ant, que, t_tx, t_fila, igual;
    struct ic_meter m = { 0 };
    if (!ic_meter(&m)) return;
    const uint32_t tx = ic_tx_state() > 0;
    if (tx && !mv.tx) { t_tx = ahora; igual = 0; mv.po = mv.sw = -1; }
    mv.tx = tx;
    const uint32_t fm = (uint32_t)m.forward << 16 | m.reflected;
    if (fm != ant) { ant = fm; n_l++; }
    if (ahora - t_s >= 1000u) { mv.lecturas = n_l; n_l = 0; t_s = ahora; }
    mv.dir = m.forward; mv.ref = m.reflected; mv.rho = m.rho; mv.temp = m.temp;
    if (tx && m.forward > mv.max_dir) mv.max_dir = m.forward;
    if (ahora - t_l < 40u) return;
    t_l = ahora;
    static const uint8_t Q[4] = { 0x11, 0x12, 0x15, 0x12 };
    const int32_t v = civ_num(0x15, Q[que]);
    if (v == -2) return;
    if (Q[que] == 0x11) mv.po = v; else if (Q[que] == 0x15) mv.vd = v; else {
        mv.sw = v;
        /* de acuerdo diez veces seguidas, con potencia de sobra y pasado el arranque: los medidores son los que creemos */
        if (tx && ahora - t_tx > 500u && m.forward > 60u && m.rho != SIN_RHO && v >= 0) {
            const uint32_t a = roe(m.rho), b = Roe_radio(v), d = a > b ? a - b : b - a;
            igual = d * 100u <= a * 15u || (a > 1000u && b > 1000u) ? igual + 1u : 0u;
            mv.igual = igual;
            if (igual >= 10u && !cfg.probada) { cfg.probada = 1; guarda = 1; cambio++; ic_log("antena.medidores"); }
        }
    }
    que = (que + 1u) & 3u;
    if (tx && ahora - t_fila >= 100u && mv.filas < N_FIL) {
        t_fila = ahora;
        fil[mv.filas] = (Fila){ (uint16_t)((ahora - t_tx) / 10u), m.forward, m.reflected, m.rho, m.temp, (int16_t)mv.po, (int16_t)mv.sw, (int16_t)mv.vd };
        mv.filas++;
    }
}

/* ---- la ayuda y el teclado, con la letra de la radio ---- */
static void rect(int x, int y, int w, int h, uint32_t c) { ic_gfx_fill((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, c); }
void Ay_Boton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *t)
{
    ic_gfx_rrect(x, y, w, h, 5, 0xFF2A3644u, 0xFF1A222Cu, 0xFF46566Au);
    const int k = ic_gfx_text_width(t, 2) > w - 4u ? 1 : 2;
    ic_gfx_text(x + (w - ic_gfx_text_width(t, k)) / 2u, y + h / 2u - (7u * (uint32_t)k + 1u) / 2u, t, k, 0xFFF0F0F0u);
}
static void pinta_ayuda(void) { rect(0, 0, 480, 272, 0xFF000000u); for (uint32_t i = 0; !Ay_Dibuja(i, 1, 1); i++) {} }
static char call_e[12];
static int de_call(char c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || c == '/'; }
static void pide_call(void)
{
    if (mi_call[0]) strcpy(call_e, mi_call); else Dat_Propone(call_e);
    Tec_Abre(T("TU INDICATIVO (HACE FALTA PARA MEDIR)", "YOUR CALLSIGN (NEEDED TO MEASURE)"), call_e, 11, "OK", 0);
    tec_vale = de_call;
    pag = PG_TECLA;
}

/* ---- dedo y teclas ---- */
static struct { int16_t x, y; uint8_t ev; } q[16];
static volatile uint32_t qw, t_exit;
static uint32_t qr, dedo, shown, arrastra;
void on_touch(void)
{
    uint32_t x = 0, y = 0;
    const uint32_t t = (uint32_t)ic_touch(&x, &y);
    const int nuestro = m_on && shown && !ic_launcher_open();
    if (t && !dedo && nuestro) { if (M_fase) M_Para(); q[qw % 16u].x = (int16_t)x; q[qw % 16u].y = (int16_t)y; q[qw % 16u].ev = 0; qw++; }
    else if (t && dedo && nuestro && qw - qr < 12u) { q[qw % 16u].x = (int16_t)x; q[qw % 16u].y = (int16_t)y; q[qw % 16u].ev = 1; qw++; }
    else if (!t && dedo) { q[qw % 16u].ev = 2; qw++; }
    dedo = t;
}
uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    if (!m_on) return k;
    if (k && k != prev) { if (M_fase) M_Para(); if (k == IC_KEY_EXIT) t_exit = 1; }      /* midiendo, cualquier tecla para */
    prev = k;
    return pag == PG_PANEL && !M_fase && k != IC_KEY_EXIT ? k : 0;
}
static void empieza(void) { pag = PG_EMPIEZA; pintado = 0; }
static void cierra(void) { M_Para(); m_on = 0; pag = PG_PANEL; }
static uint32_t suma(uint8_t *v, uint32_t n) { *v = (uint8_t)((*v + 1u) % n); guarda = 1; return *v; }
static void frecuencia(void)                             /* la del ajuste: marca A, marca B, dial, centro de la banda */
{
    static uint32_t k;
    for (uint32_t i = 0; i < 4u; i++) {
        k = (k + 1u) % 4u;
        const uint32_t f = k == 0 ? marca[0] : k == 1 ? marca[1] : k == 2 ? ic_frequency_hz() : cfg.banda < N_BAN ? BAN[cfg.banda].lo / 2u + BAN[cfg.banda].hi / 2u : 0u;
        if (f >= 200000u && f < 74600000u && (f + 500u) / 1000u != (obj_hz + 500u) / 1000u) { obj_hz = f; his_n = 0; return; }
    }
}
static void haz(const Sitio *s, int x)
{
    const uint32_t g = (uint32_t)s->g, antes = seguro;
    seguro = 0;
    cambio++;
    if (M_fin == FIN_BIEN || M_fin == FIN_PARADO || M_fin == FIN_DEVUELTO) { if (s->a != A_CURVA && s->a != A_COL && M_fin != FIN_BIEN) M_fin = FIN_NO; }
    else if (s->a == A_VISTA) M_fin = FIN_NO;
    switch (s->a) {
    case A_VISTA: vista = g; eligiendo = 0; if (g == V_AJUSTE && !obj_hz) frecuencia(); break;
    case A_MEDIR: if (!Dat_Indicativo(mi_call)) pide_call(); else planea(); break;
    case A_EMITIR: emitir(); break;
    case A_CANCELA: vista = vista == V_MEDID ? V_OPC : vista == V_ELIGE ? V_BANDA : volver; break;
    case A_ELIGE: vista = V_ELIGE; break;
    case A_BANDA: cfg.banda = (uint8_t)g; cfg.ancho = g < N_BAN ? 0 : 3; med.n = med.si = 0; marca[0] = marca[1] = 0; M_fin = FIN_NO; if (otra.si && otra.banda != g) otra.si = 0; vista = V_BANDA; guarda = 1; break;
    case A_ANCHO: suma(&cfg.ancho, 8); break;
    case A_PUNTOS: suma(&cfg.np, 4); break;
    case A_W: if (CORTES[cfg.corte & 3u]) suma(&cfg.w, 4); else { cfg.w = cfg.w ? 0 : 1; guarda = 1; } break;      /* sin corte por ROE, 10 W como mucho */
    case A_CORTE: suma(&cfg.corte, 4); break;
    case A_ESCUCHA: suma(&cfg.escucha, 2); break;
    case A_ACOP: suma(&cfg.acop, 2); break;
    case A_ANTENA: suma(&cfg.antena, 3); break;
    case A_IDIOMA: idioma = !idioma; guarda_datos = 1; break;
    case A_AYUDA: Ay_Abre(); pag = PG_AYUDA; break;
    case A_CALL: pide_call(); break;
    case A_CIERRA: cierra(); break;
    case A_MEDID: vista = V_MEDID; mv.po = mv.sw = mv.vd = -1; break;
    case A_APUNTA: if (mv.filas && !mv.tx) sd_pide = 5; break;
    case A_QUITA: otra.si = 0; break;
    case A_BANDAS: eligiendo = !eligiendo; break;
    case A_FREC: frecuencia(); break;
    case A_COL:
        if (g >= 100u) { marca_sel = g - 100u; break; }
        if (eligiendo) { if (g < 8u) cfg.todas_l ^= (uint8_t)(1u << g); else cfg.todas_h ^= (uint8_t)(1u << (g - 8u)); guarda = 1; break; }
        haz(&(Sitio){ 0, 0, 0, 0, A_BANDA, (int32_t)g }, 0);
        break;
    case A_CURVA: {
        if (med.n < 2u) break;
        const uint32_t a = med.p[0].hz, b = med.p[med.n - 1u].hz;
        const int i = x < GX ? 0 : x >= GX + GW ? GW - 1 : x - GX;
        if (!arrastra) {                                 /* el dedo coge la marca mas cercana, si esta al lado; si no, mueve la elegida */
            arrastra = 1;
            for (uint32_t k = 0; k < 2u; k++) { const int mx = marca[k] >= a && marca[k] <= b ? GX + (int)((uint64_t)(marca[k] - a) * (GW - 1u) / (b - a)) : -99; if (mx - x < 12 && x - mx < 12) { marca_sel = k; break; } }
        }
        marca[marca_sel & 1u] = a + (uint32_t)((uint64_t)(b - a) * (uint32_t)i / (GW - 1u));
        break;
    }
    case A_HUECO: slot = g; break;
    case A_GUARDA: if (!med.si) seguro = 5; else if (hue[slot].si && antes != 1u) seguro = 1; else sd_pide = 1; break;
    case A_VER: if (hue[slot].si) sd_pide = 2; break;
    case A_COMPARA: if (hue[slot].si) sd_pide = 3; break;
    case A_BORRA: if (hue[slot].si) { if (antes != 2u) seguro = 2; else sd_pide = 4; } break;
    default: break;
    }
}
static void teclado(int x, int y)
{
    const int r = Tec_Toca((uint32_t)x, (uint32_t)y);
    if (r == TEC_OK) { if (!Dat_Indicativo(call_e)) return; strcpy(mi_call, call_e); guarda_datos = 1; }
    if (r == TEC_OK || r == TEC_VOLVER) { Tec_Cierra(); empieza(); }
}
static void toques(void)
{
    static Sitio pul;
    static uint32_t mudo;                                /* el toque que para no hace nada mas */
    while (qr != qw) {
        const uint32_t i = qr++ % 16u;
        const int x = q[i].x, y = q[i].y;
        if (q[i].ev == 2) { pul.a = A_NADA; arrastra = mudo = 0; continue; }
        if (q[i].ev == 1) { if (pul.a == A_CURVA && !mudo) haz(&pul, x); continue; }
        pul.a = A_NADA;
        if (M_fase) { mudo = 1; M_Para(); continue; }
        if (pag == PG_AYUDA) { const int r = Ay_Toca((uint32_t)x, (uint32_t)y); if (r == AY_PINTA) pinta_ayuda(); else if (r == AY_SALE) { empieza(); return; } continue; }
        if (pag == PG_TECLA) { teclado(x, y); if (pag != PG_TECLA) return; continue; }
        if (sd_pide || !busca(x, y, &pul)) { pul.a = A_NADA; continue; }
        haz(&pul, x);
        if (pag != PG_PANEL || !m_on) { pul.a = A_NADA; return; }
    }
}
void on_tick(void)
{
    static uint32_t started, ui_ok, epoch, b0, h0, resto, seco, abierta, ay_hecha;
    if (!started) {
        started = 1;
        ic_log_u32("antena.hilo", ic_thread_start(worker, 0, 12288));
    }
    if (!ui_ok)                               /* con la lista de apps aun en pantalla dice que no: se pide otra vez */
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
    Tec_Bus(tec_abierto);
    const uint32_t db = bloques - b0, dh = ms_hilo - h0;
    b0 += db;
    h0 += dh;
    seco = db ? 0u : seco + dh;
    resto += db * 3u;
    uint32_t dt = resto / 4u;
    resto &= 3u;
    if (seco > 200u) dt = dh;                            /* transmitiendo no llega audio: vale el reloj del hilo */
    ahora += dt;
    if (!listo || !ui_ok) return;
    if (M_fase && (!m_on || ic_launcher_open())) M_Para();
    M_Paso();                                            /* aunque la app se cierre: devolver los ajustes */
    if (ic_launcher_open()) { qr = qw; return; }
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        shown = pintado = ay_hecha = 0;
        if (m_on) { empieza(); Tec_Cierra(); }
        t_exit = 0;
    }
    if (!m_on) {
        if (abierta) { abierta = 0; ic_input_grab(0); ic_overlay_show(0); shown = 0; Tec_Cierra(); cerrar_voz = 1; ic_log("antena.off"); }
        qr = qw;
        return;
    }
    if (!abierta) { abierta = 1; t_exit = 0; qr = qw; vista = V_BANDA; mv.filas = mv.max_dir = 0; empieza(); ic_input_grab(1); ic_log("antena.on"); }
    if (vista == V_MEDID && pag == PG_PANEL) sonda();
    if (t_exit) {
        t_exit = 0;
        if (pag == PG_AYUDA) { if (Ay_Atras() == AY_PINTA) ay_hecha = 0; else { empieza(); ay_hecha = 0; } }
        else if (pag == PG_TECLA) { Tec_Cierra(); empieza(); ay_hecha = 0; }
        else if (!M_fase && (vista == V_PLAN || vista == V_ELIGE || vista == V_MEDID)) { haz(&(Sitio){ 0, 0, 0, 0, A_CANCELA, 0 }, 0); }
    }
    if (shown && !ic_input_grabbed()) { cierra(); return; }      /* EXIT dos veces: el cargador suelta la pantalla */
    if (pag == PG_EMPIEZA) {
        if (pintando) return;
        ic_overlay_show(0);
        ic_overlay_open(0, 272);
        ic_overlay_window(0, 272);
        ic_input_grab(1);
        olvida = 1;
        pintado = shown = ay_hecha = 0;
        cambio++;
        pag = PG_PANEL;
        return;
    }
    if (pag == PG_AYUDA || pag == PG_TECLA) {
        if (pintando) return;
        if (pag == PG_AYUDA) { if (!ay_hecha) { pinta_ayuda(); ay_hecha = 1; } }
        else { const int r = Tec_Dibuja(!ay_hecha); ay_hecha = 1; if (!r) return; }
        toques();
        if (pag != PG_AYUDA && pag != PG_TECLA) ay_hecha = 0;
        return;
    }
    if (pintado && !shown) { ic_overlay_show(1); shown = 1; }
    toques();
}
void on_launch(void) { m_on = !m_on; }
void on_stop(void)
{
    M_Cierra();
    m_on = 0;
    ic_input_grab(0);
    ic_log("antena.stop");
}
