/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - JUEGOS: la lista, el marcador, los records y lo que usan todos los juegos. No transmite.
 * Todo se dibuja en ui.tick; el hilo solo piensa las jugadas largas y escribe en la SD. */
#include "juego.h"
#include "cancion.h"
#include "../../comun/ayuda.h"
#include "ayuda_txt.h"
#include "../../comun/letra2_usa.h"
#include <string.h>

typedef struct { const char *es, *en; const Juego *g[13]; } Grupo;
static const Grupo grupos[4] = {
    { "ACCION", "ACTION", { &g_bloques, &g_serpiente, &g_flappy, &g_ladrillos, &g_pong, &g_invasores, &g_asteroides, &g_luna, &g_patos, &g_rana, &g_lab3d, &g_coco, 0 } },
    { "MESA", "BOARD", { &g_ajedrez, &g_damas, &g_reversi, &g_conecta, &g_raya, &g_flota, &g_veintiuno, 0 } },
    { "PENSAR", "PUZZLE", { &g_minas, &g_2048, &g_sudoku, &g_sokoban, &g_quince, &g_master, &g_simon, &g_parejas, 0 } },
    { "RADIO", "RADIO", { &g_ahorcado, &g_pais, &g_codq, &g_zorro, &g_sintoniza, 0 } } };

uint32_t J_ms, J_menos, J_normal;
static uint32_t reloj;                                   /* J_ms se para en la pausa; este no */
int J_cx, J_cy;
int J_dedo, J_x, J_y;
int32_t J_puntos, J_pts2;
uint32_t J_dos;
int J_jug, J_turno;
static uint32_t d_antes[2];                              /* de dos: lo que tenia apretado cada uno */
volatile uint32_t J_piensa;
static volatile uint32_t p_vez, p_hecho;                 /* cada jugada que se pide lleva su numero: una vieja no vale */
static uint32_t p_mia, otra;
static volatile uint32_t p_dentro;                       /* el hilo esta pensando: no se le toca la partida */
void J_otra(void) { otra = 1; }
void J_pide(void) { p_vez++; J_piensa = 1; }
int J_lista(void) { return J_piensa && p_hecho == p_vez; }
static void olvida(void) { p_vez++; J_piensa = 0; }
int J_corta(void)                                        /* en el hilo: 1 si ya no hace falta seguir */
{
    static uint32_t n;
    if (!(++n & 127u))
        ic_sleep_ms(1);
    return p_mia != p_vez || ic_module_stopping();
}
static uint32_t semilla = 2463534242u;
static const Juego *jg;                                  /* 0: la lista */
static uint32_t grupo, cual, acabada, fin_ms, fin_luego, ayuda;
static int fin_gana;
static const char *fin_txt;

/* ---- reloj: el del audio, que es exacto; si no hay audio, el del hilo ---- */
static volatile uint32_t bloques, ms_hilo;
void on_audio(const int16_t *x) { (void)x; bloques++; }

/* ---- records y sonido, en la SD ---- */
#define N_REC 64u
static struct { char m[4]; uint32_t vol; int32_t r[N_REC]; } arch = { { 'L', 'J', '0', '1' }, 2, { 0 } };      /* vol: +16 por cada punto de dial, y 0 si no se ha elegido; +256, J_normal */
static uint32_t dial_n = 3;                              /* 1 lento a 5 rapido */
static const char F_REC[] = "C:\\IC-705\\JUEGOS.REC";
static volatile uint32_t guarda, guarda_idioma, listo;

static void carga(void)
{
    static uint8_t b[sizeof arch];
    const int f = ic_file_open(F_REC, 0);
    if (f < 0)
        return;
    uint32_t n = 0;
    for (int r; n < sizeof b && (r = ic_file_read(f, b + n, sizeof b - n)) > 0;)
        n += (uint32_t)r;
    ic_file_close(f);
    if (n == sizeof b && !memcmp(b, arch.m, 4))
        memcpy(&arch, b, sizeof b);
    if ((arch.vol & 15u) > 4u || (arch.vol >> 4 & 15u) > 5u || arch.vol > 511u)
        arch.vol = 2;
    if (arch.vol >> 4 & 15u)
        dial_n = arch.vol >> 4 & 15u;
    J_normal = arch.vol >> 8;
}

static void salva(void)
{
    ic_file_delete(F_REC);
    const int f = ic_file_open(F_REC, 1);
    int ok = f >= 0 && ic_file_write(f, &arch, sizeof arch) == (int)sizeof arch;
    if (f >= 0)
        ok = ic_file_close(f) == 0 && ok;
    ic_log_u32("juegos.guardado", (uint32_t)ok);
}

void J_guarda(void) { arch.vol = son_vol | dial_n << 4 | J_normal << 8; guarda = 1; }

/* el sitio de cada record: por grupo y puesto en la lista. Los juegos nuevos, al final de su grupo */
static uint32_t sitio(void) { return grupo * 16u + cual; }

static volatile uint32_t j_on;
static uint8_t (*m_bajo)[1000];
static void worker(void *a)
{
    (void)a;
    m_bajo = ic_alloc(4000);
    Dat_Carga();
    carga();
    Can_Carga();
    son_vol = arch.vol & 15u;
    listo = 1;
    ic_log("juegos.listos");
    for (;;) {
        if (guarda) {
            guarda = 0;
            salva();
        }
        if (ic_module_stopping())
            return;
        if (guarda_idioma) {
            guarda_idioma = 0;
            Dat_Guarda();
        }
        if (j_on)
            Son_Hilo();
        Can_Hilo();
        const Juego *const g = jg;
        if (J_piensa && p_hecho != p_vez && g && g->piensa) {
            p_mia = p_vez;
            p_dentro = 1;
            g->piensa();
            __asm__ volatile ("" ::: "memory");
            p_hecho = p_mia;
            p_dentro = 0;
        }
        ic_sleep_ms(10);
        ms_hilo += 10u;
    }
}

int32_t J_record(void) { return arch.r[sitio()]; }

/* ---- lo comun ---- */
uint32_t J_rnd(uint32_t n)
{
    semilla ^= semilla << 13; semilla ^= semilla >> 17; semilla ^= semilla << 5;
    return n ? semilla % n : 0u;
}

void J_rect(int x, int y, int w, int h, uint32_t c)
{
    if (x < 0) { w += x; x = 0; }
    if (y < Y0) { h += y - Y0; y = Y0; }
    if (x + w > 480) w = 480 - x;
    if (y + h > 272) h = 272 - y;
    if (w > 0 && h > 0)
        ic_gfx_fill((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, c);
}
void J_limpia(uint32_t c) { J_rect(0, Y0, 480, 248, c); }
void J_marco(int x, int y, int w, int h, uint32_t c)
{
    J_rect(x, y, w, 1, c); J_rect(x, y + h - 1, w, 1, c); J_rect(x, y, 1, h, c); J_rect(x + w - 1, y, 1, h, c);
}
void J_disco(int x, int y, int r, uint32_t c) { if (y - r >= Y0 && y + r < 272) ic_gfx_circle(x, y, r, c, 1); }
void J_txt(int x, int y, const char *s, int k, uint32_t c)
{
    if (x >= 0 && y >= 0 && y + 7 * k <= 272 && x + (int)ic_gfx_text_width(s, k) <= 480)
        ic_gfx_text((uint32_t)x, (uint32_t)y, s, k, c);
}
void J_centro(int x, int w, int y, const char *s, int k, uint32_t c)
{
    while (k > 1 && (int)ic_gfx_text_width(s, k) > w)
        k--;
    J_txt(x + (w - (int)ic_gfx_text_width(s, k)) / 2, y, s, k, c);
}
char *J_cifras(char *p, int32_t n)
{
    char b[12];
    uint32_t k = 0, u = n < 0 ? 0u - (uint32_t)n : (uint32_t)n;
    if (n < 0)
        *p++ = '-';
    do { b[k++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (k)
        *p++ = b[--k];
    *p = 0;
    return p;
}
void J_num(int x, int y, int32_t n, int k, uint32_t c) { char b[12]; J_cifras(b, n); J_txt(x, y, b, k, c); }
void J_boton(int x, int y, int w, int h, const char *t, int puesto)
{
    ic_gfx_rrect((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, 5, puesto ? 0xFF2080A0u : 0xFF3A4048u, puesto ? 0xFF104860u : 0xFF1C2024u, 0xFF606870u);
    J_centro(x + 1, w - 2, y + h / 2 - 7, t, 2, BLANCO);
}
int J_en(int x, int y, int bx, int by, int bw, int bh) { return x >= bx && y >= by && x < bx + bw && y < by + bh; }
void J_dibujo(int x, int y, const uint16_t *f, int n, int k, uint32_t c)
{
    for (int j = 0; j < n; j++)
        for (int i = 0; i < 16;) {
            if (!(f[j] >> (15 - i) & 1)) { i++; continue; }
            int l = 1;
            while (i + l < 16 && f[j] >> (15 - i - l) & 1)
                l++;
            J_rect(x + i * k, y + j * k, l * k, k, c);
            i += l;
        }
}
void beep(uint32_t hz, uint32_t ms) { Son_Nota1(hz, ms, SON_SQ); }
void pum(void) { static const Son_Nota n[] = { { 4000, 60 }, { 2200, 80 }, { 900, 160 }, { 0, 0 } }; Son_Notas(n, SON_RUIDO); }
void bien(void) { static const Son_Nota n[] = { { 660, 60 }, { 880, 60 }, { 1320, 120 }, { 0, 0 } }; Son_Notas(n, SON_SQ); }
void mal_(void) { static const Son_Nota n[] = { { 220, 120 }, { 160, 200 }, { 0, 0 } }; Son_Notas(n, SON_SQ); }

/* ---- barra de arriba ---- */
static int32_t visto, visto2, visto_t;
static void puntos(void)
{
    visto = J_puntos; visto2 = J_pts2; visto_t = J_turno;
    ic_gfx_fill(174, 0, 136, 22, 0xFF101418u);
    if (J_dos) {
        char b[12];
        const int cero = J_turno >= 0 && !J_puntos && !J_pts2;
        if (!cero) {
            J_num(176, 4, J_puntos, 2, J_col(0));
            J_cifras(b, J_pts2);
            J_txt(308 - (int)ic_gfx_text_width(b, 2), 4, b, 2, J_col(1));
        }
        if (J_turno >= 0 && !cero) ic_gfx_fill(210, 3, 64, 16, J_col(J_turno));
        if (J_turno >= 0) J_centro(174, 136, cero ? 4 : 8, J_turno ? T("TURNO J2", "TURN: P2") : T("TURNO J1", "TURN: P1"), cero ? 2 : 1, cero ? J_col(J_turno) : NEGRO);
        return;
    }
    J_num(176, 4, J_puntos, 2, AMAR);
    const int32_t r = arch.r[sitio()];
    if (r) {
        J_txt(250, 7, T("REC", "HI"), 1, GRIS);
        J_num(272, 7, r, 1, GRIS);
    }
}
static void altavoz(int x)
{
    const int y = x > 400 ? 240 : 0;                     /* en la lista, abajo */
    ic_gfx_fill((uint32_t)x, (uint32_t)y + 1u, 50, 21, 0xFF303840u);
    ic_gfx_fill((uint32_t)x + 5u, (uint32_t)y + 8u, 5, 7, BLANCO);
    ic_gfx_tri(x + 8, y + 11, x + 15, y + 4, x + 15, y + 18, BLANCO);
    if (!son_vol) {
        ic_gfx_line(x + 22, y + 6, x + 34, y + 17, ROJO);
        ic_gfx_line(x + 34, y + 6, x + 22, y + 17, ROJO);
    }
    for (uint32_t i = 0; i < son_vol; i++)
        ic_gfx_fill((uint32_t)x + 21u + 6u * i, (uint32_t)y + 15u - 3u * i, 4, 3u + 3u * i, VERDE);
}
static void barra(void)
{
    ic_gfx_fill(0, 0, 480, 24, 0xFF101418u);
    ic_gfx_text(4, 4, T(jg->es, jg->en), 2, BLANCO);
    ic_gfx_fill(312, 1, 54, 21, 0xFF303840u);
    J_centro(312, 54, 5, T("NUEVA", "NEW"), 1, BLANCO);
    altavoz(370);
    ic_gfx_fill(424, 1, 54, 21, 0xFF502020u);
    J_centro(424, 54, 5, T("SALIR", "QUIT"), 1, BLANCO);
    puntos();
}
void J_suma(int32_t n) { if (J_dos && J_jug) J_pts2 += n; else J_puntos += n; }
uint32_t J_col(int j) { return j ? NARAN : CIAN; }
const char *J_tur(int j) { J_turno = j; return j ? T("TURNO J2", "TURN: P2") : T("TURNO J1", "TURN: P1"); }
void J_gana(int j) { J_fin(j < 2, j > 1 ? T("EMPATE", "DRAW") : j ? T("GANA J2", "P2 WINS") : T("GANA J1", "P1 WINS")); }
void J_pon(int32_t n) { J_puntos = n; }
int J_acabado(void) { return (int)acabada; }
void J_fin(int gana, const char *t)
{
    if (acabada)
        return;
    acabada = 1;
    fin_gana = gana;
    fin_txt = t;
    fin_ms = J_ms;
    fin_luego = 1;
    olvida();
    Can_Calla();
    if (gana) bien(); else mal_();
}

static void cartel(void)
{
    int32_t *const r = &arch.r[sitio()];
    const int nuevo = !J_dos && J_puntos > 0 && (J_menos ? fin_gana && (!*r || J_puntos < *r) : J_puntos > *r);
    if (nuevo) {
        *r = J_puntos;
        guarda = 1;
    }
    ic_gfx_rrect(100, 96, 280, 92, 8, 0xFF203040u, 0xFF101820u, BLANCO);
    J_centro(104, 272, 108, fin_txt, 3, fin_gana ? VERDE : NARAN);
    if (nuevo)
        J_centro(104, 272, 138, T("RECORD NUEVO", "NEW RECORD"), 2, AMAR);
    J_centro(104, 272, 164, T("TOCA O M.SCOPE: OTRA", "TOUCH OR M.SCOPE: AGAIN"), 2, BLANCO);
    puntos();
}

/* ---- la lista ---- */
static void boton_dial(void) { char b[8] = "DIAL "; J_cifras(b + 5, (int32_t)dial_n); J_boton(326, 234, 92, 34, b, 0); }
static void lista(void)
{
    ic_gfx_fill(0, 0, 480, 272, NEGRO);
    for (uint32_t i = 0; i < 4u; i++)
        J_boton((int)(4u + 94u * i), 2, 90, 34, T(grupos[i].es, grupos[i].en), i == grupo);
    J_boton(382, 2, 94, 34, T("CERRAR", "CLOSE"), 0);
    for (uint32_t i = 0; grupos[grupo].g[i]; i++) {
        const int x = (int)(4u + 158u * (i % 3u)), y = (int)(42u + 47u * (i / 3u));
        char b[12];
        const int32_t r = arch.r[grupo * 16u + i];
        J_boton(x, y, 154, 43, "", 0);
        J_centro(x + 4, 146, y + (r ? 7 : 14), T(grupos[grupo].g[i]->es, grupos[grupo].g[i]->en), 2, BLANCO);
        if (r) {
            J_cifras(b, r);
            J_centro(x, 154, y + 28, b, 1, AMAR);
        }
    }
    J_boton(4, 234, 100, 34, T("IDIOMA", "LANGUAGE"), 0);
    J_boton(108, 234, 80, 34, T("AYUDA", "HELP"), 0);
    J_boton(192, 234, 130, 34, mi_callar ? T("RADIO: NO", "RADIO: OFF") : T("RADIO: SE OYE", "RADIO: ON"), mi_callar);
    boton_dial();
    altavoz(424);
}

static uint32_t en_ayuda;                                /* la de la app; tras_ay: el juego que la ha abierto */
static const Juego *tras_ay;
void Ay_Boton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *t) { J_boton((int)x, (int)y, (int)w, (int)h, t, 0); }
static void pinta_ayuda(void)
{
    ic_gfx_fill(0, 0, 480, 272, NEGRO);
    ic_gfx_text(8, 6, T("AYUDA", "HELP"), 2, GRIS);
    for (uint32_t i = 0; !Ay_Dibuja(i, 1, 1); i++) {}
}
static char dicho[4];
static uint32_t repinta = 1, epoch, shown, started, ui_ok;
static void de_a_dos(void)                               /* en la portada: uno o dos jugadores */
{
    const int y = jg->portada ? 118 : 224;
    J_boton(98, y, 138, 40, T("1 JUGADOR", "1 PLAYER"), !J_dos);
    J_boton(246, y, 138, 40, T("2 JUGADORES", "2 PLAYERS"), (int)J_dos);
}
static int lado;
static void empieza(void)
{
    lado = -1;
    olvida();
    Son_Calla();
    acabada = fin_luego = 0;
    J_puntos = J_pts2 = 0;
    J_menos = 0;
    J_jug = 0; J_turno = -1;
    d_antes[0] = d_antes[1] = ~0u;
    J_dedo = 0;
    dicho[0] = 0;
    barra();
    if (ayuda && jg->ay_es) {                            /* la primera vez: como se juega */
        J_limpia(NEGRO);
        if (jg->portada) {
            jg->portada(1);
            de_a_dos();
            Can_Inicio();
            return;
        }
        J_centro(0, 480, 34, T(jg->es, jg->en), 3, AMAR);
        const char *m = T(jg->ma_es, jg->ma_en);
        if (!m)
            m = T("`DIAL`, `MULTI`, flechas: mover el marco.\n`M.SCOPE`: elegir.", "`DIAL`, `MULTI`, arrows: move the frame.\n`M.SCOPE`: choose.");
        if (J_dos)
            m = T("`J1`: `TWIN PBT`, `MENU`, `FUNCTION`.\n   Botón: `M.SCOPE` o `QUICK`.\n`J2`: `DIAL`, `MULTI`, flechas.\n   Botón: `A/B` o `SPLIT`.",
                  "`P1`: `TWIN PBT`, `MENU`, `FUNCTION`.\n   Button: `M.SCOPE` or `QUICK`.\n`P2`: `DIAL`, `MULTI`, arrows.\n   Button: `A/B` or `SPLIT`.");
        const uint32_t n = Ay_Texto(J_dos ? T(jg->dos_es, jg->dos_en) : T(jg->ay_es, jg->ay_en), 0, 6, 8, 66, BLANCO);
        Ay_Texto(m, 0, 4, 8, (int)(74u + 17u * n), 0xFFB8BCC0u);
        if (jg->dos_es) de_a_dos(); else J_centro(0, 480, 232, T("TOCA O M.SCOPE: EMPEZAR", "TOUCH OR M.SCOPE: START"), 2, VERDE);
        return;
    }
    jg->ini();
}

/* ---- el dedo se apunta en on_touch y se atiende en on_tick ---- */
static struct { int16_t x, y; uint8_t ev; } q[16];
#define IC_KEY_XFC 0x42u                                 /* las del 7300 que el SDK no nombra */
#define IC_KEY_UP 0x4Au
#define IC_KEY_DOWN 0x4Bu
static uint32_t qw, qr, dedo, salir, pausa;
static uint8_t tq[8];                                    /* teclas apretadas, en espera */
static volatile uint32_t tw, tr_;
static void apunta(int x, int y, uint32_t ev)
{
    if (ev == EV_MUEVE && qw != qr && q[(qw - 1u) % 16u].ev == EV_MUEVE)
        qw--;
    if (qw - qr >= 16u)
        return;
    q[qw % 16u].x = (int16_t)x;
    q[qw % 16u].y = (int16_t)y;
    q[qw++ % 16u].ev = (uint8_t)ev;
}
void on_touch(void)
{
    static int ux, uy;
    static uint32_t bajo;                                /* el toque empezo aqui: el que abre la app en la lista no cuenta */
    uint32_t x = 0, y = 0;
    const uint32_t t = (uint32_t)ic_touch(&x, &y);
    if (!j_on || ic_launcher_open()) {
        dedo = t;
        bajo = 0;
        return;
    }
    if (t && !dedo)
        bajo = 1;
    if (!bajo) {
        dedo = t;
        return;
    }
    if (t) {
        if (!dedo || (int)x != ux || (int)y != uy)
            apunta((int)x, (int)y, dedo ? EV_MUEVE : EV_BAJA);
        ux = (int)x;
        uy = (int)y;
    } else if (dedo) {
        apunta(ux, uy, EV_SUBE);
    }
    dedo = t;
}
uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    if (!j_on)
        return k;
    if (k && k != prev) {
        if (k == IC_KEY_EXIT)
            salir = 1;
        else if (tw - tr_ < 8u) {
            tq[tw % 8u] = (uint8_t)k;
            tw++;
        }
    }
    prev = k;
    return 0;
}

static void a_lista(void)
{
    jg = 0;
    olvida();
    son_on = pausa = son_quieto = 0;
    Can_Calla();
    Son_Calla();
    repinta = 1;
}
static void volumen(int x)
{
    son_vol = (son_vol + 1u) % 5u;
    J_guarda();
    altavoz(x);
    beep(880, 80);
}
static void cierra(void)
{
    a_lista();
    en_ayuda = 0;
    tras_ay = 0;
    j_on = 0;
}

void J_ayuda(uint32_t tema)
{
    const Juego *const g = jg;
    a_lista();
    Ay_Tema_(tema);
    tras_ay = g;
    en_ayuda = 1;
}
static void deja_ayuda(int r)                            /* tras un toque o EXIT */
{
    if (r == AY_NADA)
        return;
    repinta = 1;
    if (tras_ay && (r == AY_SALE || Ay_Indice())) {      /* al juego del que se vino */
        jg = tras_ay;
        tras_ay = 0;
        en_ayuda = 0;
        ayuda = son_on = 1;
    } else if (r == AY_SALE) {
        en_ayuda = 0;
    }
}
static void dedo_lista(int x, int y)
{
    if (en_ayuda) {
        deja_ayuda(Ay_Toca((uint32_t)x, (uint32_t)y));
        return;
    }
    if (y < 38) {
        if (x >= 380) { cierra(); return; }
        if (x < 378) { grupo = (uint32_t)x / 95u; repinta = 1; }
    } else if (y >= 232) {
        if (x < 106) { idioma ^= 1u; guarda_idioma = 1; repinta = 1; }
        else if (x >= 190 && x < 324) { mi_callar = !mi_callar; guarda_idioma = 1; repinta = 1; }
        else if (x < 190) { Ay_Abre(); en_ayuda = 1; repinta = 1; }
        if (x >= 420) volumen(424);
        else if (x >= 324) { dial_n = dial_n % 5u + 1u; J_guarda(); boton_dial(); }
    } else if (y >= 42) {
        const uint32_t i = (uint32_t)(y - 42) / 47u * 3u + (uint32_t)(x - 4 < 0 ? 0 : x - 4) / 158u;
        for (uint32_t k = 0; k <= i; k++)
            if (!grupos[grupo].g[k])
                return;
        cual = i;
        jg = grupos[grupo].g[i];
        ayuda = 1;
        J_dos = 0;
        son_on = 1;
        repinta = 1;
    }
}

/* ---- el marco: elegir sin tocar la pantalla. Se guarda lo que tapa, y si el juego redibuja debajo se vuelve a guardar ---- */
static Zona lz[8];
static uint8_t m_b[1000], m_col;                                    /* lo que tapa el marco: m_bajo */                   /* de la memoria grande, en worker */
static int m_on, m_i = -1, m_x, m_y, m_w, m_h;           /* m_on: esta dibujado; m_i: cual */
static uint32_t zonas(const Zona **z)
{
    if (jg && J_dos && jg->z2) { *z = jg->z2 + (J_turno > 0); return 1; }
    if (jg) { *z = jg->z; return jg->z ? J_dos ? 1u : (uint32_t)jg->nz : 0u; }
    uint32_t n = 0;
    *z = lz;
    if (en_ayuda) {
        n = Ay_Indice();
        lz[0] = (Zona){ 8, 26, 228, 34, 236, 38, 2, 5, (uint8_t)n };
        lz[n ? 1 : 0] = (Zona){ 8, 222, 150, 46, 314, 0, n ? 1 : 2, 1, 0 };
        return n ? 2u : 1u;
    }
    while (grupos[grupo].g[n])
        n++;
    lz[0] = (Zona){ 4, 42, 154, 43, 158, 47, 3, 4, (uint8_t)n };
    lz[1] = (Zona){ 4, 2, 90, 34, 94, 0, 4, 1, 0 };
    lz[2] = (Zona){ 382, 2, 94, 34, 0, 0, 1, 1, 0 };
    lz[3] = (Zona){ 4, 234, 100, 34, 0, 0, 1, 1, 0 };
    lz[7] = (Zona){ 192, 234, 130, 34, 0, 0, 1, 1, 0 };
    lz[4] = (Zona){ 326, 234, 92, 34, 0, 0, 1, 1, 0 };
    lz[5] = (Zona){ 424, 240, 50, 22, 0, 0, 1, 1, 0 };
    lz[6] = (Zona){ 108, 234, 80, 34, 0, 0, 1, 1, 0 };
    return 8;
}
static int m_sitio(int i, int *x, int *y, int *w, int *h)      /* el sitio numero i; 0: no hay tantos */
{
    const Zona *z;
    for (uint32_t k = 0, n = zonas(&z); k < n; k++, z++) {
        const int c = z->n ? z->n : z->nx * z->ny;
        if (i < c) { *x = z->x + i % z->nx * z->dx; *y = z->y + i / z->nx * z->dy; *w = z->w; *h = z->h; return 1; }
        i -= c;
    }
    return 0;
}
static void m_lado(int k, int *x, int *y, int *w, int *h)
{
    *x = k == 3 ? m_x + m_w - 2 : m_x; *y = k == 1 ? m_y + m_h - 2 : m_y;
    *w = k < 2 ? m_w : 2; *h = k < 2 ? 2 : m_h;
}
static void m_pinta(int nuevo)                           /* nuevo: ha cambiado de sitio */
{
    uint8_t *const b = m_b;
    for (int k = 0; k < 4; k++) {
        int x, y, w, h, c = 0;
        m_lado(k, &x, &y, &w, &h);
        if (w * h > 1000 || !ic_gfx_copy((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, b, 0))
            return;
        for (int i = 0; i < w * h; i++)
            if (nuevo || b[i] != m_col) { m_bajo[k][i] = b[i]; b[i] = m_col; c = 1; }
        if (c) ic_gfx_copy((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, b, 1);
    }
    m_on = 1;
}
static void m_quita(void)
{
    uint8_t *const b = m_b;
    if (!m_on)
        return;
    m_on = 0;
    for (int k = 3; k >= 0; k--) {
        int x, y, w, h;
        m_lado(k, &x, &y, &w, &h);
        if (w * h > 1000 || !ic_gfx_copy((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, b, 0))
            return;
        for (int i = 0; i < w * h; i++)
            if (b[i] == m_col) b[i] = m_bajo[k][i];
        ic_gfx_copy((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, b, 1);
    }
}
static void m_pon(int i)
{
    int x, y, w, h;
    if (!m_sitio(i, &x, &y, &w, &h))
        return;
    if (!m_bajo) return;
    m_quita();
    if (!m_col) {                                        /* que numero tiene el color del marco: se pinta un punto y se mira */
        uint8_t a, c;
        if (!ic_gfx_copy(479, 271, 1, 1, &a, 0)) return;
        ic_gfx_fill(479, 271, 1, 1, 0xFFFF40FFu);
        ic_gfx_copy(479, 271, 1, 1, &c, 0);
        ic_gfx_copy(479, 271, 1, 1, &a, 1);
        m_col = c;
    }
    m_i = i; m_x = x; m_y = y; m_w = w; m_h = h;
    J_cx = x + w / 2; J_cy = y + h / 2;
    m_pinta(1);
}
static void m_mueve(int m)                               /* al mas cercano en esa direccion */
{
    int x, y, w, h, mejor = -1, val = 1 << 20;
    if (m_i < 0 || !m_on) { m_pon(m_i < 0 ? jg ? 0 : (int)cual : m_i); if (!m_on) m_pon(0); return; }
    for (int i = 0; m_sitio(i, &x, &y, &w, &h); i++) {
        const int dx = x + w / 2 - J_cx, dy = y + h / 2 - J_cy, a = m == M_IZQ ? -dx : m == M_DCHA ? dx : m == M_ARR ? -dy : dy, l = m < M_ARR ? dy : dx, b = l < 0 ? -l : l;
        if (a > 5 && a + 3 * b < val) { val = a + 3 * b; mejor = i; }
    }
    if (mejor >= 0) m_pon(mejor);
}
static void m_corre(int d)                               /* con el dial: al siguiente o al anterior */
{
    int x, y, w, h, n = 0;
    if (m_i < 0 || !m_on) { m_mueve(M_DCHA); return; }
    while (m_sitio(n, &x, &y, &w, &h)) n++;
    if (n) m_pon(((m_i + d) % n + n) % n);
}

static void pausa_(int on)
{
    pausa = son_quieto = (uint32_t)on;
    if (on) { ic_gfx_fill(0, 0, 174, 22, 0xFF604010u); J_centro(0, 174, 4, T("PAUSA", "PAUSED"), 2, BLANCO); }
    else barra();
}
static void atiende(int x, int y, int ev);
static void manda(int m)                                 /* teclas y mandos, ya traducidos */
{
    if (!jg || (jg->z && !ayuda && !acabada)) {
        if (m < M_OK) { m_mueve(m); return; }
        if (m == M_FUERTE && jg && jg->mando) { if (m_on) jg->mando(m); return; }
        if (!m_on) { m_mueve(M_DCHA); return; }
        const int x = J_cx, y = J_cy;
        atiende(x, y, EV_BAJA);
        if (jg && !ayuda && !acabada && !otra && !repinta) atiende(x, y, EV_SUBE);
        J_dedo = 0;
        return;
    }
    if (ayuda || acabada) {
        if (ayuda && m < M_OK && jg->dos_es && (!jg->portada || m >= M_ARR)) { J_dos ^= 1u; if (jg->portada) de_a_dos(); else empieza(); return; }
        if (ayuda && m < M_OK && jg->port_toca) { jg->port_toca(-1, 0); return; }
        if (m >= M_OK) { atiende(240, 150, EV_BAJA); J_dedo = 0; }
        return;
    }
    if (jg->mando)
        jg->mando(m);
}
static void tecla(uint32_t k)
{
    static const uint8_t K[9][2] = { { IC_KEY_MENU, M_IZQ }, { IC_KEY_FUNCTION, M_DCHA }, { IC_KEY_UP, M_ARR }, { IC_KEY_DOWN, M_ABA }, { IC_KEY_MSCOPE, M_OK },
                                     { IC_KEY_MULTI, M_FUERTE }, { IC_KEY_PBT, M_FUERTE }, { IC_KEY_QUICK, M_FUERTE }, { 0, 0 } };
    if (k == IC_KEY_XFC || pausa) {
        if (jg && !ayuda && !acabada) pausa_(!pausa);
        return;
    }
    if (J_dos && jg && !ayuda && !acabada) return;       /* de dos: dos() */
    for (int i = 0; K[i][0]; i++)
        if (K[i][0] == k) { manda(K[i][1]); return; }
}
/* De dos: cada mano, un jugador. Las teclas se miran apretadas, que es como repiten */
static void de_quien(int j, int m)
{
    if (!jg || repinta || otra || acabada || pausa) return;
    if (jg->z) { if (J_turno < 0 || J_turno == j) manda(m); return; }
    J_jug = j;
    if (jg->mando) jg->mando(m);
    J_jug = 0;
}
static void dos(int m, int p, int d)
{
    static const uint8_t M[6] = { M_ARR, M_ABA, M_IZQ, M_DCHA, M_OK, M_FUERTE };
    static const uint8_t K[2][6][2] = { { { 8, 8 }, { 9, 9 }, { 3, 10 }, { 4, 11 }, { 5, 5 }, { 6, 27 } },      /* P.AMP, NOTCH, MENU o NB, FUNCTION o NR, M.SCOPE, QUICK o apretar TWIN PBT */
                                        { { 18, 18 }, { 19, 19 }, { 20, 20 }, { 22, 22 }, { 16, 26 }, { 23, 23 } } };      /* flechas, RIT, CLEAR, A/B o apretar MULTI, SPLIT */
    static uint32_t luego[2]; static int md;
    uint8_t f[32];
    const int hay = ic_front(f), bl = jg == &g_bloques;
    for (int j = 0; j < 2; j++) {
        uint32_t w = ic_bus_pad((uint32_t)j, 0, 0) & 0x103Fu;
        for (int i = 0; hay && i < 6; i++) for (int k = 0; k < 2; k++) if (f[13 + K[j][i][k] / 8] >> (K[j][i][k] & 7) & 1) w |= 1u << i;
        uint32_t n = w & ~d_antes[j];
        if ((w ^ d_antes[j]) & 15u) luego[j] = reloj + (bl ? 170u : 260u);
        else if (w & 15u && !jg->z && (int32_t)(reloj - luego[j]) >= 0) { luego[j] = reloj + (bl ? 50u : 110u); n |= w & (bl ? 14u : 15u); }
        d_antes[j] = w;
        if (n & 0x1000u) { pausa_(!pausa); continue; }
        for (int i = 0; i < 6; i++) if (n >> i & 1u) de_quien(j, M[i]);
    }
    if (pausa || !jg || repinta || otra || acabada) return;
    m = m > 3 ? 3 : m < -3 ? -3 : m; p = p > 4 ? 4 : p < -4 ? -4 : p;
    if (jg->z) {
        if (p && J_turno != 1) m_corre(p);
        if (J_turno == 0) { md = 0; return; }
        md += d;
        if (md / 2) m_corre(md / 2 > 4 ? 4 : md / 2 < -4 ? -4 : md / 2);
        md %= 2;
    } else {
        if (p && jg->dial) jg->dial(3 * p);              /* un paso de TWIN PBT, como tres del dial: asi corren parecido */
        J_jug = 1;
        if (d && jg->dial && !acabada) jg->dial(d);
        J_jug = 0;
    }
    for (; m; m += m > 0 ? -1 : 1) de_quien(1, m > 0 ? M_ABA : M_ARR);
}
/* dial: a lo suyo en cada juego. MULTI: arriba y abajo. TWIN PBT: a los lados, para la mano izquierda */
static void mandos(void)
{
    static int ac;
    const int m = ic_dial_delta(IC_DIAL_MULTI), p = ic_dial_delta(IC_DIAL_PBT), div = 32 >> dial_n;
    ac += ic_dial_delta(IC_DIAL_MAIN);
    const int d = ac / div;
    ac %= div;
    if (J_dos && jg && !ayuda && !acabada) { while (ic_bus_key()) { } dos(m, p, d); return; }
    {   /* mando o teclado USB (LINCE-BUS) */
        static uint32_t antes; const uint32_t w = ic_bus_pad(0, 0, 0), n = w & ~antes;
        static const uint8_t M[6] = { M_ARR, M_ABA, M_IZQ, M_DCHA, M_OK, M_FUERTE };
        antes = w;
        if (n & 0x1000u && jg && !ayuda && !acabada) pausa_(!pausa);
        else for (uint32_t i = 0; i < 6u && !pausa && !repinta && !otra; i++) if (n >> i & 1u) manda(M[i]);
        while (ic_bus_key()) { }
    }
    if (pausa)
        return;
    if (jg && !jg->z && jg->mando && !ayuda && !acabada) {      /* una flecha apretada repite, como en una consola */
        static uint32_t cual, luego;
        static const uint8_t P[4] = { 3, 4, 18, 19 };    /* MENU, FUNCTION, y las dos de memoria: ver tecla() */
        uint8_t b[32];
        uint32_t k = 0;
        const int bl = jg == &g_bloques;                 /* aqui, arriba gira: no repite */
        if (ic_front(b))
            for (uint32_t i = 0; i < 4u; i++) if (b[13u + P[i] / 8u] >> (P[i] & 7u) & 1u) k = i + 1u;
        static const uint8_t Q[4] = { 3, 4, 1, 2 };      /* la cruceta USB, en el mismo orden */
        for (uint32_t i = 0; i < 4u; i++) if (ic_bus_pad(0, 0, 0) >> i & 1u) k = Q[i];
        if (k != cual) { cual = k; luego = reloj + (bl ? 170u : 260u); }
        else if (k && (int32_t)(reloj - luego) >= 0) { luego = reloj + (bl ? 50u : 110u); if (!bl || k != 3u) jg->mando((int)k - 1); }
    }
    for (int i = 0; i < 3 && !repinta && !otra; i++) {
        if (m > i || -m > i) manda(m > 0 ? M_ABA : M_ARR);
        if (p > i || -p > i) manda(p > 0 ? M_DCHA : M_IZQ);
    }
    if (!d || repinta || otra)
        return;
    if (jg && !jg->z) {
        if (jg->dial && !ayuda && !acabada) jg->dial(d);
        return;
    }
    static int md;                                       /* el marco: de dos en dos, que no se escape */
    if (jg && (ayuda || acabada)) return;
    md += d;
    if (md / 2) m_corre(md / 2 > 4 ? 4 : md / 2 < -4 ? -4 : md / 2);
    md %= 2;
}

static void atiende(int x, int y, int ev)
{
    J_x = x;
    J_y = y;
    J_dedo = ev != EV_SUBE;
    if (!jg) {
        if (ev == EV_BAJA)
            dedo_lista(x, y);
        return;
    }
    if (ev == EV_BAJA && y < 24 && x >= 310) {
        J_dedo = 0;
        if (pausa) pausa_(0);
        if (x >= 422) a_lista();
        else if (x >= 368) volumen(370);
        else { ayuda = 0; J_otra(); }
        return;
    }
    if (pausa || (ev == EV_BAJA && y < 24 && !ayuda && !acabada)) {
        if (ev == EV_BAJA) pausa_(!pausa);
        J_dedo = 0;
        return;
    }
    if (ayuda) {
        if (ev == EV_BAJA && jg->dos_es)
            for (uint32_t j = 0; j < 2u; j++) if (J_en(x, y, 98 + 148 * (int)j, jg->portada ? 118 : 224, 138, 40)) J_dos = j;
        if (ev == EV_BAJA && !(jg->port_toca && jg->port_toca(x, y))) {
            ayuda = 0;
            J_otra();
            J_dedo = 0;
        }
        return;
    }
    if (acabada) {
        if (ev == EV_BAJA && !fin_luego && J_ms - fin_ms > 900u)
            J_otra();
        return;
    }
    if (ev == EV_BAJA) lado = x >= 240;                  /* de dos, a la vez: media pantalla para cada uno */
    if (J_dos && lado < 0) return;                       /* el dedo que ha empezado la partida, hasta que se levante */
    if (J_dos && !jg->z) J_jug = lado;
    if (jg->toca)
        jg->toca(x, y, ev);
    J_jug = 0;
}

#include "../../comun/callar.inc"
void on_tick(void)
{
    static uint32_t aviso_ms;
    if (!started) {
        started = 1;
        ic_log_u32("juegos.hilo", ic_thread_start(worker, 0, 16384));
    }
    if (!ui_ok)                               /* con la lista de apps aun en pantalla dice que no: se pide otra vez */
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
    static uint32_t b0, h0, resto, seco, p_ac;
    const uint32_t db = bloques - b0, dh = ms_hilo - h0;
    b0 += db;
    h0 += dh;
    seco = db ? 0u : seco + dh;
    resto += db * 3u;
    uint32_t dt = resto / 4u;
    resto &= 3u;
    if (seco > 200u)                                     /* sin audio: el del hilo */
        dt = dh;
    const uint32_t quieto = pausa || ic_launcher_open();
    son_quieto = quieto;
    reloj += dt;
    if (!quieto)
        J_ms += dt;
    if (dt > 100u)
        dt = 100u;
    semilla += dt * 2654435761u;
    if (!semilla)
        semilla = 1;
    Son_Tick(reloj);
    Ca_Tick(j_on && mi_callar);
    Cm_Tick(!!j_on);
    Can_Tick();
    if (!listo || !ui_ok || ic_launcher_open())
        return;
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        shown = 0;
        repinta = 1;
    }
    if (j_on && shown && !ic_input_grabbed())            /* EXIT dos veces: el cargador suelta la pantalla */
        cierra();
    if (!j_on) {
        if (shown) {
            ic_input_grab(0);
            ic_overlay_show(0);
            shown = 0;
        }
        repinta = 1;
        salir = 0;
        qr = qw;
        tr_ = tw;
        return;
    }
    if (salir) {
        salir = 0;
        if (jg)
            a_lista();
        else if (en_ayuda)
            deja_ayuda(Ay_Atras());
        else {
            cierra();
            return;
        }
    }
    if (repinta) {
        repinta = 0;
        if (!shown)
            ic_input_grab(1);
        otra = 0;
        m_on = 0; m_i = -1;
        if (jg) { if (ayuda) empieza(); else J_otra(); } else if (en_ayuda) pinta_ayuda(); else lista();
        if (!shown) {
            ic_overlay_window(0, 272);
            ic_overlay_show(1);
            shown = 1;
        }
        (void)ic_dial_delta(IC_DIAL_MAIN); (void)ic_dial_delta(IC_DIAL_MULTI); (void)ic_dial_delta(IC_DIAL_PBT);
        tr_ = tw;
        return;
    }
    if (otra && jg) {
        if (p_dentro) {                                  /* que lo deje el hilo */
            olvida();
            return;
        }
        otra = 0;
        m_on = 0;
        if (pausa) pausa_(0);
        empieza();
        return;
    }
    for (uint32_t n = 0; qr != qw && n < 4u && !repinta && !otra && j_on; n++) {
        const uint32_t i = qr++ % 16u;
        m_quita();
        atiende(q[i].x, q[i].y, q[i].ev);
    }
    for (; tr_ != tw && !repinta && !otra && j_on; tr_++)
        tecla(tq[tr_ % 8u]);
    if (!repinta && !otra && j_on)
        mandos();
    if (repinta || otra || !j_on)
        return;
    static uint32_t marco_ms;
    if (m_on && reloj - marco_ms > 40u) {
        marco_ms = reloj;
        if (acabada && !fin_luego) m_on = 0; else m_pinta(0);
    }
    if (!jg)
        return;
    if (!ayuda && !acabada && !pausa) {
        p_ac += dt;                                      /* ui.tick llega miles de veces por segundo: con 16 ms basta */
        if (!acabada && jg->paso && p_ac >= 16u) {
            jg->paso(p_ac > 100u ? 100u : p_ac);
            p_ac = 0;
        }
    }
    static uint32_t port_ms;
    if (ayuda && jg->portada && reloj - port_ms >= 50u) {
        port_ms = reloj;
        jg->portada(0);
    }
    if (visto != J_puntos || visto2 != J_pts2 || visto_t != J_turno) {
        const int cambia = J_dos && visto_t != J_turno && jg->z2 && m_on;
        if (cambia) m_quita();
        puntos();
        if (cambia) m_pon(m_i);                          /* el marco, al sitio del otro */
    }
    if (fin_luego && J_ms - fin_ms > 700u) {             /* que se vea como ha acabado */
        fin_luego = 0;
        cartel();
    }
    if (reloj - aviso_ms > 500u) {                        /* por que no suena */
        aviso_ms = reloj;
        const char *const a = son_vol ? Son_Aviso() : "";
        if (dicho[0] != a[0] || (a[0] && dicho[1] != a[13])) {
            dicho[0] = a[0];
            dicho[1] = a[0] ? a[13] : 0;
            ic_gfx_fill(0, 22, 480, 2, a[0] ? NARAN : 0xFF101418u);
            if (ayuda) {                                 /* en la portada, donde el record */
                const int y = jg->portada ? 98 : jg->dos_es ? 206 : 254;
                J_rect(90, y, 300, 16, NEGRO);
                if (a[0]) J_centro(60, 360, y, a, 2, NARAN);
                else if (jg->portada) { jg->portada(1); de_a_dos(); }
            }
        }
    }
}

void on_launch(void)
{
    if (j_on)
        cierra();
    else {
        j_on = 1;
        repinta = 1;
    }
    ic_log(j_on ? "juegos.on" : "juegos.off");
}
void on_stop(void)
{
    j_on = son_on = 0;
    Ca_Cierra(); Cm_Cierra();
    Son_Calla();
    ic_sound_stop();
    ic_input_grab(0);
    ic_log("juegos.stop");
}
#ifdef PRUEBA                                            /* tests/radio_falsa.c: abre un juego cuando esta la lista */
int J_abre(uint32_t gr, uint32_t i)
{
    if (jg || !j_on || repinta || !shown) return jg != 0;
    grupo = gr; repinta = 1;
    dedo_lista((int)(8u + 158u * (i % 3u)), (int)(44u + 47u * (i / 3u)));
    return 1;
}
uint32_t J_grupo(uint32_t gr) { uint32_t n = 0; while (gr < 4u && grupos[gr].g[n]) n++; return n; }
const char *J_nombre(void) { return jg ? jg->es : "-"; }
#endif
