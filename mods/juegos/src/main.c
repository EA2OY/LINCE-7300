/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - JUEGOS: la lista, el marcador, los records y lo que usan todos los juegos. No transmite.
 * Todo se dibuja en ui.tick; el hilo solo piensa las jugadas largas y escribe en la SD. */
#include "juego.h"
#include <string.h>

typedef struct { const char *es, *en; const Juego *g[13]; } Grupo;
static const Grupo grupos[4] = {
    { "ACCION", "ACTION", { &g_bloques, &g_serpiente, &g_flappy, &g_ladrillos, &g_pong, &g_invasores, &g_asteroides, &g_luna, &g_patos, &g_rana, &g_lab3d, &g_coco, 0 } },
    { "MESA", "BOARD", { &g_ajedrez, &g_damas, &g_reversi, &g_conecta, &g_raya, &g_flota, &g_veintiuno, 0 } },
    { "PENSAR", "PUZZLE", { &g_minas, &g_2048, &g_sudoku, &g_sokoban, &g_quince, &g_master, &g_simon, &g_parejas, 0 } },
    { "RADIO", "RADIO", { &g_ahorcado, &g_pais, &g_codq, &g_zorro, &g_sintoniza, 0 } } };

uint32_t J_ms, J_menos;
int J_dedo, J_x, J_y;
int32_t J_puntos;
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
static uint32_t grupo, cual, fin, fin_ms, fin_luego, ayuda;
static int fin_gana;
static const char *fin_txt;

/* ---- reloj: el del audio, que es exacto; si no hay audio, el del hilo ---- */
static volatile uint32_t bloques, ms_hilo;
void on_audio(const int16_t *x) { (void)x; bloques++; }

/* ---- records y sonido, en la SD ---- */
#define N_REC 64u
static struct { char m[4]; uint32_t vol; int32_t r[N_REC]; } arch = { { 'L', 'J', '0', '1' }, 2, { 0 } };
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
    if (arch.vol > 4u)
        arch.vol = 2;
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

/* el sitio de cada record: por grupo y puesto en la lista. Los juegos nuevos, al final de su grupo */
static uint32_t sitio(void) { return grupo * 16u + cual; }

static volatile uint32_t j_on;
static void worker(void *a)
{
    (void)a;
    Dat_Carga();
    carga();
    son_vol = arch.vol;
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
static int32_t visto;
static void puntos(void)
{
    visto = J_puntos;
    ic_gfx_fill(174, 0, 136, 22, 0xFF101418u);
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
void J_suma(int32_t n) { J_puntos += n; }
void J_pon(int32_t n) { J_puntos = n; }
int J_acabado(void) { return (int)fin; }
void J_fin(int gana, const char *t)
{
    if (fin)
        return;
    fin = 1;
    fin_gana = gana;
    fin_txt = t;
    fin_ms = J_ms;
    fin_luego = 1;
    olvida();
    Son_Musica(0, 100);
    if (gana) bien(); else mal_();
}

static void cartel(void)
{
    int32_t *const r = &arch.r[sitio()];
    const int nuevo = J_puntos > 0 && (J_menos ? fin_gana && (!*r || J_puntos < *r) : J_puntos > *r);
    if (nuevo) {
        *r = J_puntos;
        guarda = 1;
    }
    ic_gfx_rrect(100, 96, 280, 92, 8, 0xFF203040u, 0xFF101820u, BLANCO);
    J_centro(104, 272, 108, fin_txt, 3, fin_gana ? VERDE : NARAN);
    if (nuevo)
        J_centro(104, 272, 138, T("RECORD NUEVO", "NEW RECORD"), 2, AMAR);
    J_centro(104, 272, 164, T("TOCA PARA OTRA", "TOUCH TO PLAY AGAIN"), 2, BLANCO);
    puntos();
}

/* ---- la lista ---- */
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
    J_boton(4, 234, 150, 34, idioma ? "ENGLISH" : "CASTELLANO", 0);
    ic_gfx_text(170, 246, T("NO TRANSMITE", "NEVER TRANSMITS"), 2, GRIS);
    altavoz(424);
}

static char dicho[4];
static uint32_t repinta = 1, epoch, shown, started, ui_ok;
static void empieza(void)
{
    olvida();
    Son_Calla();
    fin = fin_luego = 0;
    J_puntos = 0;
    J_menos = 0;
    J_dedo = 0;
    dicho[0] = 0;
    barra();
    if (ayuda && jg->ay_es) {                            /* la primera vez: como se juega */
        const char *a = T(jg->ay_es, jg->ay_en);
        char l[40];
        J_limpia(NEGRO);
        J_centro(0, 480, 50, T(jg->es, jg->en), 3, AMAR);
        for (int y = 96; *a && y < 210; y += 22) {       /* en lineas, por las palabras */
            uint32_t n = 0, k = 0;
            for (; a[n] && a[n] != '\n' && n < 39u; n++)
                if (a[n] == ' ')
                    k = n;
            if (!a[n] || a[n] == '\n')
                k = n;
            else if (!k)
                k = n;
            memcpy(l, a, k);
            l[k] = 0;
            J_centro(0, 480, y, l, 2, BLANCO);
            a += k + (a[k] == ' ' || a[k] == '\n');
        }
        J_centro(0, 480, 236, T("TOCA PARA EMPEZAR", "TOUCH TO START"), 2, VERDE);
        return;
    }
    jg->ini();
}

/* ---- el dedo se apunta en on_touch y se atiende en on_tick ---- */
static struct { int16_t x, y; uint8_t ev; } q[16];
static uint32_t qw, qr, dedo, salir;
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
    uint32_t x = 0, y = 0;
    const uint32_t t = (uint32_t)ic_touch(&x, &y);
    if (!j_on || ic_launcher_open()) {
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
    if (k && k != prev && k == IC_KEY_EXIT)
        salir = 1;
    prev = k;
    return 0;
}

static void a_lista(void)
{
    jg = 0;
    olvida();
    son_on = 0;
    Son_Calla();
    repinta = 1;
}
static void volumen(int x)
{
    son_vol = (son_vol + 1u) % 5u;
    arch.vol = son_vol;
    guarda = 1;
    altavoz(x);
    beep(880, 80);
}
static void cierra(void)
{
    a_lista();
    j_on = 0;
}

static void dedo_lista(int x, int y)
{
    if (y < 38) {
        if (x >= 380) { cierra(); return; }
        if (x < 378) { grupo = (uint32_t)x / 95u; repinta = 1; }
    } else if (y >= 232) {
        if (x < 158) { idioma ^= 1u; guarda_idioma = 1; repinta = 1; }
        if (x >= 420) volumen(424);
    } else if (y >= 42) {
        const uint32_t i = (uint32_t)(y - 42) / 47u * 3u + (uint32_t)(x - 4 < 0 ? 0 : x - 4) / 158u;
        for (uint32_t k = 0; k <= i; k++)
            if (!grupos[grupo].g[k])
                return;
        cual = i;
        jg = grupos[grupo].g[i];
        ayuda = 1;
        son_on = 1;
        repinta = 1;
    }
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
        if (x >= 422) a_lista();
        else if (x >= 368) volumen(370);
        else { ayuda = 0; J_otra(); }
        return;
    }
    if (ayuda) {
        if (ev == EV_BAJA) {
            ayuda = 0;
            J_otra();
            J_dedo = 0;
        }
        return;
    }
    if (fin) {
        if (ev == EV_BAJA && !fin_luego && J_ms - fin_ms > 900u)
            J_otra();
        return;
    }
    if (jg->toca)
        jg->toca(x, y, ev);
}

void on_tick(void)
{
    static uint32_t aviso_ms;
    if (!started) {
        started = 1;
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
        ic_log_u32("juegos.hilo", ic_thread_start(worker, 0, 16384));
    }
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
    J_ms += dt;
    if (dt > 100u)
        dt = 100u;
    semilla += dt * 2654435761u;
    if (!semilla)
        semilla = 1;
    Son_Tick(J_ms);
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
        return;
    }
    if (salir) {
        salir = 0;
        if (jg)
            a_lista();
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
        if (jg) { if (ayuda) empieza(); else J_otra(); } else lista();
        if (!shown) {
            ic_overlay_window(0, 272);
            ic_overlay_show(1);
            shown = 1;
        }
        (void)ic_dial_delta(IC_DIAL_MAIN);
        return;
    }
    if (otra && jg) {
        if (p_dentro) {                                  /* que lo deje el hilo */
            olvida();
            return;
        }
        otra = 0;
        empieza();
        return;
    }
    for (uint32_t n = 0; qr != qw && n < 4u && !repinta && !otra && j_on; n++) {
        const uint32_t i = qr++ % 16u;
        atiende(q[i].x, q[i].y, q[i].ev);
    }
    if (repinta || otra || !jg || !j_on)
        return;
    const int d = ic_dial_delta(IC_DIAL_MAIN);
    if (!ayuda && !fin) {
        if (d && jg->dial)
            jg->dial(d);
        p_ac += dt;                                      /* ui.tick llega miles de veces por segundo: con 16 ms basta */
        if (!fin && jg->paso && p_ac >= 16u) {
            jg->paso(p_ac > 100u ? 100u : p_ac);
            p_ac = 0;
        }
    }
    if (visto != J_puntos)
        puntos();
    if (fin_luego && J_ms - fin_ms > 700u) {             /* que se vea como ha acabado */
        fin_luego = 0;
        cartel();
    }
    if (J_ms - aviso_ms > 500u) {                        /* por que no suena */
        aviso_ms = J_ms;
        const char *const a = son_vol ? Son_Aviso() : "";
        if (dicho[0] != a[0] || (a[0] && dicho[1] != a[13])) {
            dicho[0] = a[0];
            dicho[1] = a[0] ? a[13] : 0;
            ic_gfx_fill(0, 22, 480, 2, a[0] ? NARAN : 0xFF101418u);
            if (a[0] && ayuda) { J_rect(0, 214, 480, 16, NEGRO); J_centro(0, 480, 216, a, 2, NARAN); }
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
