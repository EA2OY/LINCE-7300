/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - PANELES: la radio con la cara de otros equipos. El dial, los mandos y las teclas siguen siendo los de la radio;
 * la pantalla se lee y se toca aqui. ui.tick habla con la radio (radio.c); el hilo dibuja (estilo_*.c). No transmite. */
#include <string.h>
#include "panel.h"
#include "ic705_ui.h"
#include "../letra2_usa.h"
#include "../ayuda.h"
#include "ayuda_txt.h"
#ifdef PANEL_X
#define EST "X"
#elif defined PANEL_I
#define EST "I"
#elif defined PANEL_K
#define EST "K"
#else
#define EST "Y"
#endif
static const char F_SET[] = "C:\\IC-705\\PANEL_" EST ".SET";
static volatile uint32_t m_on, listo, guarda, guarda_idioma, bloques, ms_hilo;
static volatile uint32_t pag, oculto, pintando, pintado, todo = 1, abajo = 1, olvida;      /* pag: 0 panel, 4 ayuda; todo, abajo: que hay que pintar entero */
void on_audio(const int16_t *x) { X_audio(x); bloques++; }

/* ---- lo que se toca ---- */
typedef struct { int16_t x, y, w, h; int32_t a, g; } Sitio;
#define HUECOS 9                                         /* las zonas del estilo, y la hoja */
#define N_SIT 42
static Sitio sit[2][HUECOS][N_SIT];
static uint8_t sit_n[2][HUECOS];
static volatile uint8_t sit_v[HUECOS];                   /* cual de las dos copias vale: el hilo escribe en la otra */
static uint32_t z_hueco, z_calla;
void Z_pon(int x, int y, int w, int h, int a, int g)
{
    const uint32_t v = sit_v[z_hueco] ^ 1u, n = sit_n[v][z_hueco];
    if (z_calla || n >= N_SIT) return;
    sit[v][z_hueco][n] = (Sitio){ (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, a, g };
    sit_n[v][z_hueco]++;
}
static const Sitio *en_zona(int k, int x, int y)
{
    const Sitio *r = 0;
    for (uint32_t v = sit_v[k], i = 0; i < sit_n[v][k]; i++) {
        const Sitio *s = &sit[v][k][i];
        if (x >= s->x && x < s->x + s->w && y >= s->y && y < s->y + s->h) r = s;
    }
    return r;
}
static const Sitio *busca(int x, int y)
{
    const Estilo *const e = Est_de();
    const uint32_t v = ventana;
    const Sitio *r = 0;
    if (hoja && y >= e->hoja_y) return en_zona(HUECOS - 1, x, y);
    if (v && !hoja) {                                    /* tocar fuera de una ventana la cierra */
        int vx, vy, vw, vh;
        V_caja(e, &vx, &vy, &vw, &vh);
        if ((r = en_zona(HUECOS - 1, x, y))) return r;
        if (x >= vx && x < vx + vw && y >= vy && y < vy + vh) return 0;
        ventana = V_NO;
    }
    for (int k = 0; k < HUECOS - 1; k++) { const Sitio *s = en_zona(k, x, y); if (s) r = s; }
    if (v && r && ((r->a == A_VENT && (uint32_t)r->g == v) || (r->a == A_NIV && v == V_NIV && (uint32_t)r->g == V_niv) || r->a == A_ONDA)) return 0;
    return r;
}

/* ---- dibujar, en el hilo ---- */
#define FILAS 164
#define BAJO (330 * 112)                                 /* la ventana mas grande */
static uint8_t *buf, *bajo;                              /* bajo: lo que tapa la ventana, para devolverlo */
uint8_t L_color(uint32_t c) { return (uint8_t)ic_gfx_color(c); }
static int trozo(int y, int h, int leer)
{
    lz = (uint8_t *)((uint32_t)buf - (uint32_t)(y * LW));
    ly0 = y;
    ly1 = y + h;
    return !leer || ic_gfx_copy(0, (uint32_t)y, LW, (uint32_t)h, buf, 0);
}
static int pon(int y, int h) { return ic_gfx_copy(0, (uint32_t)y, LW, (uint32_t)h, buf, 1); }
static void vacia(uint32_t k) { z_hueco = k; sit_n[sit_v[k] ^ 1u][k] = 0; }
static void da(uint32_t k) { sit_v[k] ^= 1u; }
static void pinta(void)
{
    static uint32_t cl[HUECOS], ms[HUECOS], ho, vh, vc;
    static int vx, vy, vw, va;
    static const Estilo *ea;
    const Estilo *const e = Est_de();
    if (e != ea) { ea = e; todo = 1; }
    if (olvida) { olvida = 0; L_olvida(); todo = 1; }
    const uint32_t t = todo, hj = hoja;
    uint32_t ab = t || abajo;
    todo = abajo = 0;
    if (hj != ho) ab = 1;
    ho = hj;
    int bien = 1;
    const uint32_t vq = hj ? 0u : ventana, vk = vq ? V_clave() : 0u;
    if (t || hj) vh = 0;
    if (vh) {                                            /* la ventana se cierra, o cambia de sitio */
        int nx = 0, ny = 0, nw = 0, na = 0;
        if (vq) V_caja(e, &nx, &ny, &nw, &na);
        if (vq != vh || nx != vx || nw != vw || na != va) { bien &= ic_gfx_copy((uint32_t)vx, (uint32_t)vy, (uint32_t)vw, (uint32_t)va, bajo, 1); vh = 0; ab = 1; }
    }
    if (t) {                                             /* lo que quede entre zonas, del color del fondo */
        for (int y = 0; y < LH; y += FILAS) { const int h = LH - y < FILAS ? LH - y : FILAS; trozo(y, h, 0); L_caja(0, y, LW, h, e->fondo); bien &= pon(y, h); }
        vacia(HUECOS - 1); da(HUECOS - 1);
        for (uint32_t k = (uint32_t)e->nz; k < HUECOS - 1u; k++) { vacia(k); da(k); }
    }
    for (uint32_t k = 0; k < (uint32_t)e->nz && !pag && !oculto; k++) {
        const Zona_p *z = &e->z[k];
        const int de_abajo = z->y + 1 >= e->hoja_y;
        if (hj && de_abajo) continue;
        const int tapa = vh && z->y < vy + va && z->y + z->h > vy && z->x < vx + vw && z->x + z->w > vx;
        if (tapa && (z->clave == Pz_k_sonido || (z->ms == 60 && (e->n[0] == 'K' || X_vista & 1u)))) continue;      /* las cascadas esperan: se mueven con lo que hay en la pantalla */
        const uint32_t c = z->clave();
        const uint32_t entero = t || (ab && de_abajo);
        if (!entero && (c == cl[k] || ahora_ms() - ms[k] < z->ms)) continue;
        cl[k] = c;
        ms[k] = ahora_ms();
        if (!trozo(z->y, z->h, 1)) { bien = 0; break; }
        vacia(k);
        z->pinta();
        da(k);
        if (tapa) { z_calla = 1; V_pinta(e); z_calla = 0; }
        bien &= pon(z->y, z->h);
    }
    if (hj) {
        const uint32_t c = Hoja_clave();
        if (ab || c != cl[HUECOS - 1]) {
            cl[HUECOS - 1] = c;
            vacia(HUECOS - 1);
            for (int y = e->hoja_y; y < LH; y += FILAS) {
                const int h = LH - y < FILAS ? LH - y : FILAS;
                trozo(y, h, 0);
                Hoja_pinta(e);
                z_calla = 1;
                bien &= pon(y, h);
            }
            z_calla = 0;
            da(HUECOS - 1);
        }
    }
    if (vq && (!vh || vk != vc)) {
        if (!vh) {
            V_caja(e, &vx, &vy, &vw, &va);
            bien &= ic_gfx_copy((uint32_t)vx, (uint32_t)vy, (uint32_t)vw, (uint32_t)va, bajo, 0);
        }
        vc = vk;
        vh = vq;
        trozo(vy, va, 1);
        vacia(HUECOS - 1);
        V_pinta(e);
        da(HUECOS - 1);
        bien &= pon(vy, va);
    }
    if (!bien) todo = 1; else pintado = 1;
}
uint32_t ahora_ms(void) { return R_ms; }
static void carga(void)                                  /* "PN2" y X_vista en dos octetos, de siete bits */
{
    uint8_t b[6] = { 0 };
    X_vista = 2;                                         /* de fabrica, sin el sonido: el espectro, a toda altura */
    const int f = ic_file_open(F_SET, 0);
    if (f < 0) return;
    const int n = ic_file_read(f, b, 6);
    ic_file_close(f);
    if (n >= 5 && b[0] == 'P' && b[1] == 'N' && b[2] == '2') X_vista = (b[3] & 127u) | (b[4] & 127u) << 7 | (n > 5 ? (b[5] & 3u) << 14 : 0u);
}
static void salva(void)
{
    const uint8_t b[6] = { 'P', 'N', '2', (uint8_t)(X_vista | 128u), (uint8_t)(128u | (X_vista >> 7 & 127u)), (uint8_t)(128u | (X_vista >> 14 & 3u)) };
    ic_file_delete(F_SET);
    const int f = ic_file_open(F_SET, 1);
    int ok = f >= 0 && ic_file_write(f, b, 6) == 6;
    if (f >= 0) ok = ic_file_close(f) == 0 && ok;
    ic_log_u32("paneles.guardado", (uint32_t)ok);
}
static void worker(void *a)
{
    (void)a;
    Dat_Carga();
    carga();
    buf = ic_alloc(LW * FILAS);
    bajo = ic_alloc(BAJO);
    ic_log_u32("paneles.queda", ic_alloc_left());
    if (!buf || !bajo) { ic_log("paneles.sin_memoria"); return; }
    listo = 1;
    ic_log("paneles.listo");
    for (;;) {
        if (ic_module_stopping()) return;
        if (guarda) { guarda = 0; salva(); }
        if (guarda_idioma) { guarda_idioma = 0; Dat_Guarda(); }
        pintando = 1;
        if (m_on && !pag && !oculto && !ic_launcher_open()) pinta();
        pintando = 0;
        ic_sleep_ms(10);
        ms_hilo += 10u;
    }
}

/* ---- la ayuda ---- */
static void rect(int x, int y, int w, int h, uint32_t c) { ic_gfx_fill((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, c); }
void Ay_Boton(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const char *t)
{
    ic_gfx_rrect(x, y, w, h, 5, 0xFF3A4048u, 0xFF1C2024u, 0xFF606870u);
    int k = 2;
    if (ic_gfx_text_width(t, k) > w - 4u) k = 1;
    ic_gfx_text(x + (w - ic_gfx_text_width(t, k)) / 2u, y + h / 2u - (7u * (uint32_t)k + 1u) / 2u, t, k, 0xFFF0F0F0u);
}
static void pinta_ayuda(void)
{
    rect(0, 0, 480, 272, 0xFF000000u);
    for (uint32_t i = 0; !Ay_Dibuja(i, 1, 1); i++) {}
}
/* escondido: solo una pestana arriba, en un sitio que la pantalla de la radio deja libre */
#define PX 270
#define PW 68
#define PH 19
static void pestana(void)
{
    ic_overlay_window(0, PH);
    rect(0, 0, 480, 272, 0);
    ic_gfx_rrect(PX, 0, PW, PH - 1, 4, 0xFF2080A0u, 0xFF104860u, 0xFF60C0E0u);
    ic_gfx_text(PX + (PW - ic_gfx_text_width("PANEL", 2)) / 2u, 2, "PANEL", 2, 0xFFFFFFFFu);
}

/* ---- dedo y teclas ---- */
static volatile uint32_t t_apr;                          /* 1 + la tecla nuestra que esta apretada */
static struct { int16_t x, y; uint8_t ev; } q[16];
static volatile uint32_t qw;
static uint32_t qr, dedo, mio;
static volatile uint32_t mio_t;                          /* la entrada, cogida un momento por una tecla */
static volatile uint32_t t_exit, t_menu;
static uint32_t shown;
void on_touch(void)
{
    uint32_t x = 0, y = 0;
    const uint32_t t = (uint32_t)ic_touch(&x, &y);
    const int nuestro = m_on && shown && !ic_launcher_open() && (!oculto || (x >= PX - 12 && x < PX + PW + 12 && y < PH + 9));
    /* al apoyar el dedo, la primera lectura del panel puede salir desviada, sobre todo junto al borde: vale la primera que se repite */
    static uint32_t espera, ex, ey;
    if (t && !dedo && nuestro) {
        if (!pag) { ic_input_grab(1); mio = 1; }        /* la pantalla es nuestra mientras se toca; el resto del tiempo, los mandos van a la radio */
        espera = 1; ex = x; ey = y;
    } else if (espera && (!t || !nuestro || (x + 8u > ex && x < ex + 8u && y + 8u > ey && y < ey + 8u))) {
        espera = 0;
        q[qw % 16u].x = (int16_t)ex; q[qw % 16u].y = (int16_t)ey; q[qw % 16u].ev = 0; qw++;
        if (!t) { q[qw % 16u].ev = 2; qw++; }
    } else if (espera) {
        ex = x; ey = y;
    } else if (t && dedo && nuestro && qw - qr < 12u) {
        q[qw % 16u].x = (int16_t)x; q[qw % 16u].y = (int16_t)y; q[qw % 16u].ev = 1; qw++;
    } else if (!t && dedo) {
        q[qw % 16u].ev = 2; qw++;
    }
    if (!t && mio) { mio = 0; if (!pag && !t_apr) ic_input_grab(0); }
    dedo = t;
}
/* Las teclas de la radio. Las que en ella abren una pantalla (que aqui no se ve) hacen lo mismo en el panel: corta y larga. Las demas (TUNER,
 * TRANSMIT, A/B, V/M, SPLIT, RIT, SPEECH...), los volumenes y el dial las sigue atendiendo la radio, y el panel lo ensena.
 * Mientras una nuestra esta apretada, la entrada es del panel: asi la radio no la ve. */
enum { T_MENU, T_FUNC, T_SCOPE, T_QUICK, T_PRE, T_NOTCH, T_NB, T_NR, T_VOX, T_MULTI, T_N };
static const struct { uint8_t k, pos; } TEC[T_N] = { { IC_KEY_MENU, 3 }, { IC_KEY_FUNCTION, 4 }, { IC_KEY_MSCOPE, 5 }, { IC_KEY_QUICK, 6 }, { 0x43, 8 }, { 0x44, 9 }, { 0x45, 10 }, { 0x46, 11 }, { IC_KEY_VOX, 2 }, { IC_KEY_MULTI, 26 } };
static volatile uint32_t t_otra;                         /* se ha tocado una de la radio */
uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    const uint32_t nueva = k && k != prev;
    prev = k;
    if (!m_on) return k;
    if (pag) { if (nueva && k == IC_KEY_EXIT) t_exit = 1; return 0; }
    if (oculto || !shown) return k;
    for (uint32_t i = 0; i < T_N; i++)
        if (k == TEC[i].k) {
            if (nueva && !t_apr) t_apr = i + 1u;
            ic_input_grab(1);
            return 0;
        }
    if (nueva) {
        t_otra = 1;
        if (k == IC_KEY_EXIT) {
            t_exit = 1;
            if (hoja || ventana) { ic_input_grab(1); mio_t = 1; return 0; }      /* cierra lo del panel, y nada mas */
        }
    }
    return k;
}
static uint32_t ahora, rep_ms;
static Sitio pul;                                        /* lo que se tiene pulsado */
static void enciende(void) { pag = 5; oculto = 0; hoja = H_NO; ventana = V_NO; pintado = 0; todo = 1; }
static void cierra(void) { m_on = 0; hoja = H_NO; ventana = V_NO; pag = 0; oculto = 0; }
static void haz(const Sitio *s, int x)
{
    switch (s->a) {
    case A_HOJA: ventana = V_NO; hoja = hoja == (uint32_t)s->g ? H_NO : (uint32_t)s->g; abajo = 1; if (hoja) R_pregunta_todo(); break;
    case A_VENT: V_x = x; hoja = H_NO; ventana = (uint32_t)s->g; break;
    case A_NIV: V_x = 240; V_niv = (uint32_t)s->g; hoja = H_NO; ventana = V_NIV; break;
    case A_PAGF: V_pag += (uint32_t)s->g; break;
    case A_MORE: V_mas = !V_mas; break;
    case A_DSP: V_pest = (uint32_t)s->g; break;
    case A_MED: X_vista = V_equis ? (X_vista & ~96u) | (uint32_t)s->g << 5 : (X_vista & ~0x700u) | (uint32_t)s->g << 8; ventana = V_NO; guarda = 1; break;
    case A_DISP:                                         /* X: un VFO o dos; Y: dos a los lados, dos en alto, uno */
#ifdef PANEL_I
        if (X_vista & 2048u) X_vista &= ~2048u; else X_vista ^= 128u;
#else
        if (V_equis) X_vista ^= 128u; else X_vista = X_vista & 128u ? X_vista & ~(128u | 4096u) : X_vista & 4096u ? (X_vista & ~4096u) | 128u : X_vista | 4096u;
#endif
        hoja = H_NO; guarda = 1; break;
    case A_VISTA: X_toca(s->g); guarda = 1; if (s->g == 8192) todo = 1; break;
    case A_RADIO: t_menu = 1; break;
    case A_AYUDA: hoja = H_NO; ventana = V_NO; Ay_Abre(); pag = 4; break;
    case A_IDIOMA: idioma = !idioma; guarda_idioma = 1; todo = 1; break;
    case A_CIERRA: cierra(); break;
    case A_NIVEL: case A_EQ: {
        const int v = (x - s->x - 8) * 255 / (s->w - 16);
        R_haz(s->a, s->g | (v < 0 ? 0 : v > 255 ? 255 : v));
        break;
    }
    case A_CIFRA: case A_ONDA:
        if (P[P_LOCK] > 0) break;
        R_haz(s->a, s->a == A_ONDA ? (x - s->x) * 474 / (s->w - 1) : s->g);
        break;
    default: R_haz(s->a, s->g); if (ventana && ventana != V_NIV && ventana != V_DSP) ventana = V_NO; break;      /* elegido: la ventana se quita */
    }
}
/* ---- los mandos ---- */
static uint32_t niv_ms;                                  /* la ventana del nivel la abrio el MULTI: se quita sola */
static void ensena(int p) { V_x = 240; V_niv = (uint32_t)p; hoja = H_NO; ventana = V_NIV; niv_ms = ahora + 2500u; }
static void pide(int a, int g) { const Sitio s = { 0, 0, 0, 0, (int16_t)a, g }; haz(&s, 240); }
static void hace(uint32_t i, int larga)
{
    const int cw = P[P_MODO] == 3 || P[P_MODO] == 7;
    static const uint8_t SIG[6] = { P_REF, P_PWR, P_MIC, P_NRN, P_NBN, P_MONN };
    switch (i) {
#ifdef PANEL_K
    case T_MENU: if (larga) t_menu = 1; else pide(A_HOJA, H_MENU); break;
    case T_FUNC: pide(A_HOJA, larga ? H_AJU : H_RX); break;
#else
    case T_MENU: if (larga) t_menu = 1; else pide(A_HOJA, H_AJU); break;
    case T_FUNC: if (larga) V_pag++; else pide(A_HOJA, H_MENU); break;
#endif
    case T_SCOPE: if (larga) pide(A_HOJA, H_ONDA); else pide(A_VISTA, *EST == 'I' ? 2048 : 1); break;
    case T_QUICK: pide(A_HOJA, H_NIVEL); break;          /* larga: la lista de apps, del cargador */
    case T_PRE: pide(larga ? A_ATT : A_PRE, 0); break;
    case T_NOTCH: if (larga) { V_pest = 2; pide(A_VENT, V_DSP); } else pide(A_NOTCH, 0); break;
    case T_NB: if (larga) ensena(P_NBN); else pide(A_NB, 0); break;
    case T_NR: if (larga) ensena(P_NRN); else pide(A_NR, 0); break;
    case T_VOX: if (larga) ensena(cw ? P_BKD : P_VOXN); else pide(cw ? A_BK : A_VOX, 0); break;
    case T_MULTI:                                        /* corta, el siguiente nivel; larga, el de siempre */
        if (larga) ensena(P_REF);
        else if (ventana != V_NIV) ensena((int)V_niv);
        else { uint32_t k = 0; while (k < 6u && SIG[k] != V_niv && !(SIG[k] == P_MIC && V_niv == P_KEY)) k++; k = k >= 5u ? 0u : k + 1u; ensena(cw && SIG[k] == P_MIC ? P_KEY : SIG[k]); }
        break;
    default: break;
    }
}
static void mandos(void)
{
    static uint32_t cual, desde, larga, suelta;
    static uint8_t a[32];
    static int32_t resto;
    uint8_t b[32];
    if (!ic_front(b)) return;
    if (t_apr) {
        const uint32_t i = t_apr - 1u, p = TEC[i].pos, abajo_ = b[13u + p / 8u] >> (p & 7u) & 1u;
        if (cual != t_apr) { cual = t_apr; desde = ahora; larga = 0; suelta = 0; }
        if (abajo_) { suelta = 1; if (!larga && ahora - desde >= 600u && i != T_QUICK) { larga = 1; hace(i, 1); } }
        else if (suelta || ahora - desde > 60u) {        /* suelta; el codigo puede llegar algo antes que la tabla */
            if (!larga) hace(i, 0);
            t_apr = cual = 0;
            if (!pag && !mio) ic_input_grab(0);
        }
    } else if (mio_t) { mio_t = 0; if (!pag && !mio) ic_input_grab(0); }
    int d = ic_dial_delta(IC_DIAL_MULTI);
    if (d && !oculto && !pag && !t_apr) {
        if (P[P_RIT] > 0 || P[P_DTX] > 0) R_mira(P_RITHZ, 0);      /* con RIT, el MULTI es de la radio */
        else {
            resto += d;
            const int paso = resto;
            resto = 0;
            ensena((int)V_niv);
            R_haz(A_MAS, paso);
        }
    }
    if (niv_ms && (ventana != V_NIV || pul.a)) niv_ms = 0;
    if (niv_ms && (int32_t)(ahora - niv_ms) >= 0) { niv_ms = 0; ventana = V_NO; }
    /* lo que mueve la radio, leido enseguida */
    if (b[27] != a[27] || b[28] != a[28]) R_mira(P_PBT1, P_PBT2);
    const int v = b[30] - a[30], w = b[31] - a[31];
    if (v > 1 || v < -1) { R_mira(P_AF, 0); a[30] = b[30]; }
    if (w > 1 || w < -1) { R_mira(P_RF, P_SQL); a[31] = b[31]; }
    a[27] = b[27]; a[28] = b[28];
    if (t_otra) { t_otra = 0; R_pregunta_todo(); }
}
static void toques(void)
{
    while (qr != qw) {
        const uint32_t i = qr++ % 16u;
        const int x = q[i].x, y = q[i].y;
        if (q[i].ev == 2) { pul.a = A_NADA; continue; }
        if (q[i].ev == 1) { if (pul.a == A_NIVEL || pul.a == A_EQ) haz(&pul, x); continue; }
        pul.a = A_NADA;
        if (oculto) { enciende(); return; }
        if (pag) { const int r = Ay_Toca((uint32_t)x, (uint32_t)y); if (r == AY_PINTA) pinta_ayuda(); else if (r == AY_SALE) { pag = 0; todo = 1; ic_input_grab(0); } continue; }
        const Sitio *s = busca(x, y);
        if (!s) continue;
        pul = *s;
        rep_ms = ahora + 450u;
        haz(&pul, x);
        if (pul.a == A_AYUDA || !m_on) return;
    }
    if ((pul.a == A_CIFRA || pul.a == A_ANCHO || pul.a == A_REF || pul.a == A_MAS || pul.a == A_DSPM || pul.a == A_RITD || pul.a == A_TONF || pul.a == A_TSQF) && (int32_t)(ahora - rep_ms) >= 0) { rep_ms = ahora + 110u; haz(&pul, 0); }      /* al mantener, sigue */
}
void on_tick(void)
{
    static uint32_t started, ui_ok, epoch, b0, h0, resto, seco, abierta, ay_hecha, pes;
    if (!started) {
        started = 1;
        ic_log_u32("paneles.hilo", ic_thread_start(worker, 0, 12288));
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
    if (seco > 200u) dt = dh;                            /* transmitiendo no llega audio: vale el reloj del hilo */
    ahora += dt;
    R_ms = ahora;
    if (!listo || !ui_ok) return;
    if (ic_launcher_open()) { qr = qw; pul.a = A_NADA; return; }
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        shown = 0;
        olvida = 1;
        pintado = ay_hecha = pes = 0;
        if (pag) { pag = 0; ic_input_grab(0); }
        if (m_on) pag = 5;
        t_menu = t_exit = 0;
        oculto = 0;
        hoja = H_NO;
        ventana = V_NO;
        t_apr = mio_t = 0;
    }
    if (!m_on) {
        if (abierta) { abierta = 0; R_deja(); ic_input_grab(0); ic_overlay_show(0); shown = 0; ic_log("paneles.off"); }
        qr = qw;
        return;
    }
    if (!abierta) { abierta = 1; R_abre(); t_menu = t_exit = 0; qr = qw; enciende(); ic_log("paneles.on"); }
    static uint32_t paso_ms;
    if (ahora - paso_ms >= 8u) { paso_ms = ahora; R_paso(); }      /* ui.tick llega cientos de veces por segundo: a la radio, 125 preguntas como mucho */
    if (t_exit) {
        t_exit = 0;
        if (pag == 4u) { if (Ay_Atras() == AY_PINTA) ay_hecha = 0; else { pag = 0; todo = 1; ic_input_grab(0); } }
        else if (hoja) { hoja = H_NO; abajo = 1; }
        else ventana = V_NO;
    }
    mandos();
    if (t_menu) { t_menu = 0; if (!pag && !oculto) { oculto = 1; hoja = H_NO; ventana = V_NO; pes = 0; } }
    if (oculto) {
        if (!pes && !pintando) { ic_overlay_show(0); pestana(); ic_overlay_show(1); shown = 1; pes = 1; }
        toques();
        return;
    }
    if (pag == 5u) {                                     /* cada estilo gasta casi los 256 colores: se empieza de cero */
        if (pintando) return;
        ic_overlay_open(0, 272);
        olvida = 1;
        pintado = shown = 0;
        pag = 0;
        return;
    }
    if (pag) {
        if (!ay_hecha && !pintando) { ic_input_grab(1); pinta_ayuda(); ay_hecha = 1; }
        else if (ay_hecha && !ic_input_grabbed()) { pag = 0; todo = 1; }
        if (ay_hecha) toques();
        if (!pag) ay_hecha = 0;
        return;
    }
    ay_hecha = 0;
    if (pintado && (!shown || pes)) { pes = 0; ic_overlay_window(0, 272); ic_overlay_show(1); shown = 1; }
    toques();
}
void on_launch(void) { m_on = !m_on; }
void on_stop(void)
{
    m_on = 0;
    R_deja();
    ic_input_grab(0);
    ic_log("paneles.stop");
}
