/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - DOOM en marcha: memoria, tiempo, pantalla, dedo, teclas, dial y partidas. */
#include "app.h"
int j_abierto;
char j_nom[40];
Ficha *j_foto;
static uint8_t *zona, *datos;
static uint32_t zona_n;
static volatile int corre;
static int col_ok, pal_p = -1;
#define DATOS "C:\\IC-705\\DOOM.BIN"
#define DATOS_N 106496u
static uint32_t *j_col;                                  /* 256 */
uint32_t I_Voces(void *p);
int J_Memoria(void)
{
    if (ic_dir_open("S:\\IC-7300") == 0) ic_dir_close();      /* leer carpetas pide 1 KB la primera vez: que sea antes de quedarse con todo */
    uint32_t n = ic_alloc_left() & ~4095u;
    while (n >= 400000u && !(zona = ic_alloc(n))) n -= 8192u;
    zona_n = zona ? n : 0u;
    datos = ic_alloc(DATOS_N);
    if (zona_n) { zona_n -= (sizeof *j_foto + 15u) & ~15u; j_foto = (Ficha *)(void *)((uint8_t *)zona + zona_n); }      /* la foto, al final de la grande: en la otra no cabe todo */
    if (zona_n) { zona_n -= 1024u; j_col = (uint32_t *)(void *)((uint8_t *)zona + zona_n); memset(j_col, 0, 1024u); zona_n -= (I_Voces(0) + 15u) & ~15u; I_Voces((uint8_t *)zona + zona_n); }
    d_fundido = ic_alloc(LW * LH);
    ic_log_u32("doom.mem", zona_n); ic_log_u32("doom.fundido", !!d_fundido); ic_log_u32("doom.queda", ic_alloc_left());
    return zona && datos && j_foto && d_fundido;
}
static int lee_datos(void)
{
    const int f = ic_file_open(DATOS, 0);
    if (f < 0) return 0;
    uint32_t l = 0;
    for (int r; l < DATOS_N && (r = ic_file_read(f, datos + l, DATOS_N - l > 16384u ? 16384u : DATOS_N - l)) > 0;) l += (uint32_t)r;
    ic_file_close(f);
    return l > 4096u && !memcmp(datos, "LDM1", 4) && ((uint32_t *)(void *)datos)[8] == l;
}
void D_Descansa(void) { }
void J_Cierra(void) { corre = 0; son_on = 0; if (j_abierto) D_Cierra(); j_abierto = 0; }
void J_Idioma(void) { if (j_abierto) D_Textos(datos, !idioma); }
void J_Ajusta(void) { son_vol = cfg.vol; if (j_abierto) D_Ajusta(cfg.ef, cfg.mus * 2, cfg.brillo); }
static void por_que(void)
{
    const char *const e = D_Error();
    To_Pon(!strcmp(e, "MEM") ? T("Ese nivel no cabe en la memoria de la radio", "That level does not fit in the radio memory") : !strcmp(e, "SD") ? T("No se puede leer la tarjeta", "The card cannot be read") :
           !strcmp(e, "WAD") ? T("Ese archivo no es un WAD", "That file is not a WAD") : T("Al WAD le falta algo", "Something is missing in the WAD"));
    ic_log("doom.error"); ic_log(e);
}
int J_Fallo(void) { if (j_abierto) return 0; return 1; }
static int falla(void) { por_que(); J_Cierra(); return 0; }
int J_Abre(const char *w)
{
    char r[60];
    J_Cierra();
    if (!lee_datos()) { To_Pon(T("Falta DOOM.BIN: copia otra vez la carpeta IC-7300", "DOOM.BIN is missing: copy the IC-7300 folder again")); return 0; }
    P_s(P_s(r, "S:\\IC-7300\\DOOM\\"), w);
    if (!D_Arranca(r, zona, zona_n, datos)) return falla();
    j_abierto = 1;
    strncpy(j_nom, w, sizeof j_nom - 1u);
    for (char *p = j_nom, *u = 0;; p++) { if (*p == '.') u = p; if (!*p) { if (u) *u = 0; break; } }
    J_Idioma(); J_Ajusta();
    ic_log("doom.abierto");
    return 1;
}
int J_Nueva(int d, int e, int m) { return D_Nueva(d, e, m) ? 1 : falla(); }

/* ---- partidas ---- */
static void camino(char *b, uint32_t k) { char *p = P_s(P_s(b, "S:\\IC-7300\\DOOM\\SAVES\\"), j_nom); p = P_s(p, ".DS"); P_n(p, k); }
int J_Ficha(uint32_t k, Ficha *q)
{
    char b[80];
    camino(b, k);
    const int f = ic_file_open(b, 0);
    if (f < 0) return 0;
    const int ok = ic_file_read(f, q, sizeof *q) == (int)sizeof *q && q->marca == 0x31464D44u;
    ic_file_close(f);
    return ok;
}
int J_Guarda(uint32_t k)
{
    static const char TMP[] = "S:\\IC-7300\\DOOM\\SAVES\\~DOOM.TMP";
    char b[80];
    if (!j_abierto) return 0;
    ic_dir_make("S:\\IC-7300\\DOOM"); ic_dir_make("S:\\IC-7300\\DOOM\\SAVES");
    ic_file_delete(TMP);
    if (!D_Guarda(TMP, j_foto, sizeof *j_foto)) { ic_file_delete(TMP); return 0; }      /* primero con otro nombre: si se corta, queda la de antes */
    camino(b, k);
    ic_file_delete(b);
    const int ok = ic_file_rename(TMP, b) == 0;
    ic_log_u32("doom.guarda", (uint32_t)ok);
    return ok;
}
int J_Carga(uint32_t k)
{
    char b[80];
    camino(b, k);
    const int r = D_Carga(b, sizeof *j_foto);
    ic_log_u32("doom.carga", (uint32_t)r);
    if (r < 0) { falla(); return 0; }
    if (r == 2) To_Pon(T("LINCE ha cambiado: el nivel empieza de nuevo", "LINCE has changed: the level starts again"));
    if (r > 0) { J_Idioma(); J_Ajusta(); }
    return r > 0;
}
uint32_t J_64(uint32_t i)                                /* rampas: gris, marron, rojo, verde, naranja y azul */
{
    static const uint8_t R[6][5] = { { 0, 20, 255, 255, 255 }, { 20, 16, 230, 165, 110 }, { 36, 8, 250, 40, 30 }, { 44, 8, 110, 220, 80 }, { 52, 7, 255, 190, 40 }, { 59, 5, 70, 80, 250 } };
    uint32_t k = 5;
    while (i < R[k][0]) k--;
    const uint32_t n = i - R[k][0] + (k != 0u), z = R[k][1] - (k == 0u);
    return R[k][2] * n / z << 16 | R[k][3] * n / z << 8 | R[k][4] * n / z;
}
static void retrata(void)
{
    Estado e;
    D_Estado(&e);
    memset(j_foto, 0, sizeof *j_foto);
    j_foto->marca = 0x31464D44u;
    j_foto->dif = e.dificultad; j_foto->ep = e.episodio; j_foto->mapa = e.nivel; j_foto->vida = (uint8_t)(e.vida < 0 ? 0 : e.vida > 200 ? 200 : e.vida); j_foto->arma = e.arma; j_foto->comercial = e.modo == 2; j_foto->seg = (uint16_t)e.tics;
    static uint8_t inv[256];
    const uint8_t *const re = D_Remap();
    for (int i = 0; i < 256; i++) {
        uint32_t c, m = 0xFFFFFFFFu;
        D_Color(0, i, &c);
        for (uint32_t k = 0; k < 64u; k++) { const uint32_t q = J_64(k); uint32_t d = 0; for (uint32_t b = 0; b < 24u; b += 8u) { const int e = (int)(c >> b & 255u) - (int)(q >> b & 255u); d += (uint32_t)(e * e); } if (d < m) { m = d; inv[re[i]] = (uint8_t)k; } }
    }
    if (col_ok) for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) j_foto->mini[y * MW + x] = inv[mr_fb[(y * 228 / MH) * LW + x * LW / MW]];
}

/* ---- sonido ---- */
int32_t I_Muestra(void);
int32_t Son_Grabado(void) { return corre ? I_Muestra() : 0; }

/* ---- colores y pantalla ---- */
static uint32_t *pq; static uint32_t p_a, p_n;           /* los de la pantalla que son del juego: del p_a en adelante */
static uint8_t bor_c;
void colores_j(void)
{
    uint32_t *const q = j_col;
    (void)L_color(0xFF000000u); (void)L_color(0xFF000000u | CF);
    bor_c = L_color(0xFFA8B0B8u);
    for (uint32_t i = 1; i < 5u; i++) (void)L_color(0xFF000000u | L_mezcla(0, 0xFFFFFF, (int)(i * 4u)));
    D_Colores();
    pq = q; p_a = 255; uint32_t z = 0;
    const uint8_t *const re = D_Remap();
    for (int i = 0; i < 256; i++) { uint32_t c; D_Color(0, i, &c); q[re[i]] = c; if (re[i] < p_a && re[i] > 8u) p_a = re[i]; if (re[i] > z) z = re[i]; }
    p_n = z - p_a + 1u;
    col_ok = 1; pal_p = 0;
}
static void paleta(void)                                 /* rojo al recibir, dorado al coger algo, verde con el traje */
{
    if (d_paleta == pal_p || !pq) return;
    const uint8_t *const re = D_Remap();
    for (int i = 0; i < 256; i++) { uint32_t c; D_Color(d_paleta, i, &c); pq[re[i]] = c; }
    if (ic_gfx_palette(p_a, p_n, pq + p_a)) pal_p = d_paleta;
}
void D_Escribe(int x, int y, const char *t, int n)
{
    char b[64];
    lz = mr_fb; ly0 = 0; ly1 = LH;
    for (; *t && n > 0; y += 15) {
        int k = 0;
        while (*t && *t != '\n' && n > 0 && k < 62) { b[k++] = *t++; n--; if (((uint8_t)*t & 0xC0u) == 0x80u && k < 62) b[k++] = *t++; }
        b[k] = 0;
        if (*t == '\n') { t++; n--; }
        const int X = x < 0 ? (LW - L_ancho(b, 0)) / 2 : x;
        L_txt(X + 1, y + 1, b, 0, 0); L_txt(X, y, b, 0, 0xFFFFFF);
    }
}
/* ---- dedo ---- */
#define PX 62                                            /* la palanca */
#define PY 164
#define PR 46
static const struct { int16_t x, y, r; } BO[3] = { { 428, 176, 38 }, { 444, 92, 25 }, { 376, 118, 22 } };       /* fuego, usar, arma */
static int tocando, t0x, t0y, tx, ty, en;                /* en: 1 palanca, 2 fuego, 3 usar */
static uint32_t *bor; static uint32_t nbor;
static void punto(int x, int y) { if (nbor < 1100u && x >= 0 && x < LW && y >= 0 && y < 228) bor[nbor++] = (uint32_t)(y * LW + x); }
static void circulo(int x, int y, int r) { int k = r; for (int i = 0; i <= k; i++) { while (k * k + i * i > r * r) k--; const int q[8][2] = { { i, k }, { -i, k }, { i, -k }, { -i, -k }, { k, i }, { -k, i }, { k, -i }, { -k, -i } }; for (int j = 0; j < 8; j++) punto(x + q[j][0], y + q[j][1]); } }
static void mandos_pinta(void)
{
    if (!cfg.toque) return;
    if (!bor) { bor = ic_alloc(1100u * 4u); if (!bor) return; circulo(PX, PY, PR); circulo(PX, PY, 12); for (int i = 0; i < 3; i++) circulo(BO[i].x, BO[i].y, BO[i].r); }
    for (uint32_t i = 0; i < nbor; i++) mr_fb[bor[i]] = bor_c;
    lz = mr_fb; ly0 = 0; ly1 = LH;
    if (tocando && en == 1) {                            /* donde esta el dedo */
        int x = tx - PX, y = ty - PY;
        while (x * x + y * y > PR * PR) { x = x * 7 / 8; y = y * 7 / 8; }
        for (int j = -7; j <= 7; j++) { int w = 7; while (w * w + j * j > 52) w--; if (PY + y + j < 228) memset(mr_fb + (PY + y + j) * LW + PX + x - w, bor_c, (uint32_t)(2 * w + 1)); }
    }
    const char *const N[3] = { T("FUEGO", "FIRE"), T("USAR", "USE"), T("ARMA", "GUN") };
    for (int i = 0; i < 3; i++) L_txt(BO[i].x - L_ancho(N[i], 0) / 2, BO[i].y - 7, N[i], 0, 0xFFFFFF);
    L_txt(8, 24, T("PAUSA", "PAUSE"), 0, 0xFFFFFF); L_dcha(LW - 8, 24, T("MAPA", "MAP"), 0, 0xFFFFFF);
}
static int arma_p;                                       /* cambio de arma pedido */
static uint32_t toque_ms;                                /* un toque corto dispara o usa al menos un momento */
static int gir_d;                                        /* lo que falta por girar, del dial */
void J_Toque(int x, int y, int ev)
{
    if (ev == EV_LARGA) return;
    Estado e;
    D_Estado(&e);
    tx = x; ty = y;
    if (ev == EV_BAJA) {
        t0x = x; t0y = y; tocando = 0; en = 0;
        if (y < 50 && x < 100) { App_Pausa(); return; }
        if (y < 50 && x > LW - 100) { D_Mapa(0); return; }
        tocando = 1; toque_ms = ahora;
        if (!e.en_nivel || !e.vivo) { en = 3; return; }
        if (e.mapa_en) { D_Mapa(x < 240 ? 2 : 1); en = 4; return; }
        if (y >= 228) {                                  /* la barra: los numeros de las armas, o la cara para la siguiente */
            tocando = 0;
            if (x >= 160 && x < 214) { const int k = (x - 160) / 18 + (y > 252 ? 3 : 0) + 1; arma_p = 100 + k; } else arma_p = 1;
            return;
        }
        if (x < 190) { en = 1; return; }
        int m = 1 << 30;
        for (int i = 0; i < 3; i++) { const int dx = x - BO[i].x, dy = y - BO[i].y, d = (dx * dx + dy * dy) * 1000 / (BO[i].r * BO[i].r); if (d < m) { m = d; en = 2 + i; } }
        if (en == 4) { arma_p = 1; tocando = 0; en = 0; }
    }
    if (ev == EV_SUBE) { if (en == 4) D_Mapa(3); if (en == 2 || en == 3) toque_ms = ahora | 1u; else en = 0; tocando = 0; }
}
void J_Mando(int c, int d)
{
    Estado e;
    if (c == MA_AF) return;
    D_Estado(&e);
    if (e.mapa_en && c != MA_DIAL) { D_Mapa(d > 0 ? 1 : 2); toque_ms = ahora; en = 5; return; }
    if (c == MA_DIAL) gir_d -= d * (int)(cfg.dial * cfg.dial + cfg.dial) * 45;
    else if (c == MA_MULTI ? cfg.multi == 0u : 1) arma_p = d > 0 ? 1 : -1;
    else if (cfg.multi == 1u) gir_d -= d * 1500;
    if (gir_d > 40000) gir_d = 40000;
    if (gir_d < -40000) gir_d = -40000;
}
int App_Jugando(void) { return corre && !Mr_Encima(); }
static void ordenes(void)                                /* todo lo que se aprieta, para el treintaicincoavo que viene */
{
    static uint32_t antes;
    uint8_t f[32] = { 0 };
    uint32_t k = 0;
    if (ic_front(f)) for (uint32_t i = 0; i < N_TEC; i++) { const uint32_t p = cfg.tecla[i]; if (p < 42u && f[13u + p / 8u] >> (p & 7u) & 1u) k |= 1u << i; }
    static const uint8_t OTRA[4][2] = { { 5, K_FUE }, { 6, K_USA }, { 18, K_FUE }, { 19, K_USA } };      /* tambien valen, si no se usan para otra cosa */
    for (uint32_t i = 0; i < 4u; i++) { const uint32_t p = OTRA[i][0]; uint32_t j = 0; while (j < N_TEC && cfg.tecla[j] != p) j++; if (j == N_TEC && f[13u + p / 8u] >> (p & 7u) & 1u) k |= 1u << OTRA[i][1]; }
    {   /* mando o teclado USB (LINCE-BUS): cruceta, disparar, usar, arma, mapa, correr, a los lados */
        static const uint8_t P[12] = { K_ADE, K_ATR, K_GIZ, K_GDE, K_FUE, K_USA, K_ARM, K_COR, K_ARA, K_MAP, K_LIZ, K_LDE };
        const uint32_t w = ic_bus_pad(0, 0, 0);
        for (uint32_t i = 0; i < 12u; i++) if (w >> i & 1u) k |= 1u << P[i];
    }
    const uint32_t nue = k & ~antes;
    antes = k;
    int ade = 0, lat = 0, giro = 0;
    d_man.corre = !cfg.corre == !!(k >> K_COR & 1u);
    d_man.sola = false;
    if (k >> K_ADE & 1u) ade += 100;
    if (k >> K_ATR & 1u) ade -= 100;
    if (k >> K_LDE & 1u) lat += 100;
    if (k >> K_LIZ & 1u) lat -= 100;
    static int seguido;
    if (k & (1u << K_GIZ | 1u << K_GDE)) { seguido++; const int v = seguido < 6 ? 320 : d_man.corre ? 1100 : 640; giro += k >> K_GIZ & 1u ? v : -v; } else seguido = 0;
    if (tocando && en == 1) {
        int dx = tx - PX, dy = PY - ty;
        dx = dx > PR ? PR : dx < -PR ? -PR : dx; dy = dy > PR ? PR : dy < -PR ? -PR : dy;
        const int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        if (ay > 8) ade += (dy < 0 ? -1 : 1) * (ay - 8) * 100 / (PR - 14);
        if (ax > 7) { const int v = ax - 7, g = (v * v * 16 / PR + v * 9) * (int)(cfg.dedo + 2u) / 4; if (cfg.dedo == 4u) lat += dx < 0 ? -v * 3 : v * 3; else giro += dx < 0 ? g : -g; }
        d_man.sola = cfg.sola != 0;
    }
    const int g = gir_d / 2 + (gir_d > 0 ? 1 : gir_d < 0 ? -1 : 0) * (gir_d / 2 == 0);      /* el dial gira suave: la mitad de lo que falta cada vez */
    if (gir_d) { giro += g; gir_d -= g; }
    d_man.ade = ade > 100 ? 100 : ade < -100 ? -100 : ade; d_man.lat = lat > 100 ? 100 : lat < -100 ? -100 : lat;
    d_man.giro = giro > 8000 ? 8000 : giro < -8000 ? -8000 : giro;
    const int corto = !tocando && toque_ms && ahora - toque_ms < 90u;
    d_man.fuego = (k >> K_FUE & 1u) || ((tocando || corto) && en == 2);
    d_man.usa = (k >> K_USA & 1u) || ((tocando || corto) && en == 3);
    if (!tocando && !corto && en != 5) en = 0;
    if (en == 5 && ahora - toque_ms > 250u) { D_Mapa(3); en = 0; }
    if (nue >> K_ARM & 1u) arma_p = 1;
    if (nue >> K_ARA & 1u) arma_p = -1;
    if (nue >> K_MAP & 1u) D_Mapa(0);
    if (arma_p) { d_man.arma = arma_p >= 100 ? arma_p - 100 : arma_p > 0 ? -3 : -2; arma_p = 0; }
}
/* ---- el tiempo ---- */
static uint32_t t_ini, t_n, fps, fps_n, fps_ms;
void J_Corre(int si)
{
    if (!si && corre) { if (!D_Pinta(mr_fb)) { falla(); return; } retrata(); D_Calla(); }      /* sin los letreros, para la foto */
    corre = 0; tocando = 0; en = 0; gir_d = 0; arma_p = 0; toque_ms = 0;
    if (si && j_abierto) {
        col_ok = 0; pal_p = -1; mr_colores = colores_j; Mr_Paleta();
        J_Ajusta(); son_on = 1; D_Sigue();
        t_ini = ahora; t_n = 0; fps_ms = ahora; fps_n = 0;
        __asm__ volatile ("" ::: "memory");
        corre = 1;
    } else son_on = 0;
    mr_cambio = 1;
}
static void cuadro(void)
{
    if (!D_Pinta(mr_fb)) { falla(); return; }
    Estado e;
    D_Estado(&e);
    if (e.en_nivel && e.vivo && !e.mapa_en) mandos_pinta();
    if (cfg.fps) { char b[12]; P_n(b, fps); D_Escribe(LW / 2 - 8, 3, b, 9); }
    if (Son_Aviso()[0] && ahora - t_ini < 4000u) D_Escribe(-1, 206, Son_Aviso(), 99);
}
void J_Pinta(void) { if (col_ok && j_abierto) cuadro(); else memset(mr_fb, 0, LW * LH); }
void J_Portada(void) { if (!D_Titulo(mr_fb)) falla(); }
void J_Paso(void)
{
    ic_launcher_hold();                                  /* QUICK es un boton: que no abra la lista de apps */
    if (!corre || !col_ok) { t_ini = ahora; t_n = 0; return; }
    Son_Hilo();
    const uint32_t debe = (Mr_Fino() - t_ini) * 35u / 1000u;
    mr_prisa = 1;
    if (t_n >= debe) return;
    mr_prisa = 2;
    uint32_t n = debe - t_n;
    if (n > 5u) { t_ini = ahora; t_n = 0; n = 3u; } else t_n += n;      /* no da abasto: mas despacio, sin saltos */
    for (; n; n--) { ordenes(); if (!D_Paso()) { falla(); return; } }
    if (!j_abierto) return;
    cuadro();
    if (!j_abierto) return;
    paleta();
    Mr_Ahora(0, LH);
    fps_n++;
    if (ahora - fps_ms >= 1000u) { fps = fps_n * 1000u / (ahora - fps_ms); fps_n = 0; fps_ms = ahora; ic_log_u32("doom.fps", fps); }
}
