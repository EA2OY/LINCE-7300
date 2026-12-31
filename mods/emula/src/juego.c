/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - EMULA, el juego en marcha: tiempo, pantalla, sonido, cruceta y botones en el cristal, teclas y mandos de la radio, partidas. */
#pragma GCC optimize("O2")
#include "app.h"
const Maquina *maq;
#ifdef NEO
#define MAYOR (110u << 20)
#define ES_SEGA 0
#else
#define MAYOR 4194304u
#define ES_SEGA (maq == &m_md || maq == &m_sms)
#endif
char j_ruta[RUTA], j_nom[96];
uint32_t cuadro_n;
static uint32_t j_id, corre, col_ok, pal_v;
static volatile uint32_t tocando;
static int tx, ty, t0x, t0y;

/* ---- memoria y cartucho ---- */
static uint8_t *mem[2]; static uint32_t mem_n[2];
static uint32_t *bor;                                    /* el borde de los botones cuando van encima de la imagen */
static int f_rom = -1;
static void reserva(void);
static int reservado(void);
int J_Memoria(void)
{
    reserva();
    if (!reservado()) return 0;
    em_px = ic_alloc(EW * EH);
    bor = ic_alloc(1400u * 4u);
    if (!em_px || !bor) return 0;
    for (int k = 0; k < 2; k++) {
        uint32_t n = ic_alloc_left() & ~4095u;
        while (n >= 32768u && !(mem[k] = ic_alloc(n))) n -= 8192u;
        mem_n[k] = mem[k] ? n : 0u;
    }
    ic_log_u32("emula.mem", mem_n[0]); ic_log_u32("emula.mem2", mem_n[1]);
    Ar_Monta(mem[0], mem_n[0], mem[1], mem_n[1]);
    return mem_n[0] > 300000u;
}
static int rom_lee(uint32_t a, uint8_t *d, uint32_t n)
{
    static uint32_t pos;
    if (f_rom < 0) { f_rom = ic_file_open(j_ruta, 0); pos = 0; if (f_rom < 0) { f_rom = -1; return 0; } }
    if (a != pos && ic_file_seek(f_rom, a) < 0) return 0;
    uint32_t k = 0;
    for (int r; k < n && (r = ic_file_read(f_rom, d + k, n - k)) > 0;) k += (uint32_t)r;
    pos = a + k;
    return k == n;
}
static void avance(uint32_t h, uint32_t t)
{
    lz = mr_fb; ly0 = 0; ly1 = LH;
    L_redonda(120, 150, 240, 14, 0x0E141B, 0x0E141B, CRA);
    L_caja(121, 151, (int)(238u * h / (t ? t : 1u)), 12, 0x3A9AC0);
    Mr_Ahora(150, 164);
}
static int fin_es(const char *n, const char *e)
{
    const char *p = 0;
    for (const char *q = n; *q; q++) if (*q == '.') p = q + 1;
    if (!p) return 0;
    for (; *p && *e; p++, e++) if ((*p >= 'a' && *p <= 'z' ? *p - 32 : *p) != *e) return 0;
    return *p == *e;
}
int J_Consola(const char *n)
{
#ifdef NEO
    static const struct { char e[4]; uint8_t c; } E[] = { { "NEO", 5 }, { "ZIP", 6 }, { "7Z", 6 } };
#else
    static const struct { char e[4]; uint8_t c; } E[] = { { "NES", 0 }, { "GB", 1 }, { "GBC", 2 }, { "SMS", 3 }, { "GG", 4 }, { "MD", 5 }, { "GEN", 5 }, { "SMD", 5 }, { "BIN", 5 }, { "ZIP", 6 }, { "7Z", 6 } };
#endif
    for (uint32_t i = 0; i < sizeof E / sizeof *E; i++) if (fin_es(n, E[i].e)) return E[i].c;
    return -1;
}
/* ---- lo que se guarda ---- */
static const char *base(const char *r) { const char *b = r; for (; *r; r++) if (*r == '\\') b = r + 1; return b; }
void P_Partida(char *b, const char *r, uint32_t k)
{
    char *p = P_s(b, "S:\\IC-7300\\ROMS\\SAVES\\");
    const char *n = base(r);
    for (uint32_t i = 0; n[i] && i < 110u; i++) *p++ = n[i];
    *p++ = '.';
    if (k == 9u) P_s(p, "SAV"); else { *p++ = 'S'; *p++ = 'T'; *p++ = (char)('0' + k); *p = 0; }
}
void F_Olvida(const char *r) { char b[RUTA]; for (uint32_t k = 0; k < 10u; k++) if (k < 5u || k == 9u) { P_Partida(b, r, k); ic_file_delete(b); } }
static int escribe(const char *r, const void *a, uint32_t na, const void *b, uint32_t nb)      /* primero con otro nombre: si se corta, queda la de antes */
{
    static const char T_[] = "S:\\IC-7300\\ROMS\\SAVES\\~" APP_N ".TMP";
    ic_dir_make("S:\\IC-7300\\ROMS"); ic_dir_make("S:\\IC-7300\\ROMS\\SAVES");
    ic_file_delete(T_);
    const int f = ic_file_open(T_, 1);
    if (f < 0) return 0;
    int ok = ic_file_write(f, a, na) == (int)na;
    for (uint32_t k = 0; ok && k < nb; k += 16384u) { const uint32_t q = nb - k < 16384u ? nb - k : 16384u; ok = ic_file_write(f, (const uint8_t *)b + k, q) == (int)q; }
    ok = ic_file_close(f) == 0 && ok;
    if (!ok) { ic_file_delete(T_); return 0; }
    ic_file_delete(r);
    return ic_file_rename(T_, r) == 0;
}
typedef struct { uint32_t marca, id, n, tam; uint8_t mini[MW * MH]; } Part;
static Part *pp;                                         /* estos cuatro, en la memoria grande */
#define pa (*pp)
static int foto_buena;                                   /* al pausar se guarda la imagen: es la de la partida */
static uint8_t *foto;
void J_MiniAhora(uint8_t *m)
{
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
        const uint32_t c = em_pal[em_px[y * em_h / MH * EW + x * em_w / MW]];
        m[y * MW + x] = (uint8_t)((c >> 22 & 3u) << 4 | (c >> 14 & 3u) << 2 | (c >> 6 & 3u));
    }
}
static int pa_lee(uint32_t k, int *f)
{
    char b[RUTA];
    P_Partida(b, j_ruta, k);
    *f = ic_file_open(b, 0);
    if (*f < 0) return 0;
    if (ic_file_read(*f, &pa, sizeof pa) == (int)sizeof pa && pa.marca == 0x31554D45u && pa.id == j_id && pa.n) return 1;
    ic_file_close(*f);
    return 0;
}
int J_Mini(uint32_t k, uint8_t *m) { int f; if (!pa_lee(k, &f)) return 0; ic_file_close(f); memcpy(m, pa.mini, sizeof pa.mini); return 1; }
int J_Guarda(uint32_t k)
{
    char b[RUTA];
    uint32_t n;
    if (!maq) return 0;
    const void *p = maq->estado(&n);
    pa.marca = 0x31554D45u; pa.id = j_id; pa.n = n; pa.tam = 0;
    if (foto_buena) memcpy(pa.mini, foto, MW * MH); else J_MiniAhora(pa.mini);
    P_Partida(b, j_ruta, k);
    const int ok = escribe(b, &pa, sizeof pa, p, n);
    ic_log_u32("emula.guarda", (uint32_t)ok);
    return ok;
}
int J_Carga(uint32_t k)
{
    int f;
    uint32_t n, l = 0;
    if (!maq || !pa_lee(k, &f)) return 0;
    uint8_t *const p = maq->estado(&n);
    if (n != pa.n) { ic_file_close(f); return 0; }
    for (int r; l < n && (r = ic_file_read(f, p + l, n - l > 16384u ? 16384u : n - l)) > 0;) l += (uint32_t)r;
    ic_file_close(f);
    if (l != n) { maq->reinicia(); return 0; }           /* a medias: mejor desde el principio */
    maq->rehace();
    ic_log("emula.carga");
    return 1;
}
static uint32_t pila_sum, pila_antes;
static uint32_t suma(void) { uint32_t n, s = 2166136261u; const uint8_t *p = maq->pila(&n); for (uint32_t i = 0; i < n; i++) s = (s ^ p[i]) * 16777619u; return n ? s : 0u; }
void J_Pila(void)
{
    if (!maq) return;
    char b[RUTA];
    uint32_t n;
    const void *p = maq->pila(&n);
    const uint32_t s = n ? suma() : 0u;
    if (!n || s == pila_sum) return;
    P_Partida(b, j_ruta, 9);
    if (escribe(b, p, n, 0, 0)) pila_sum = s; else Dice(T("LA TARJETA NO DEJA GUARDAR", "THE CARD REFUSES THE SAVE"));
    ic_log("emula.pila");
}
/* ---- abrir y cerrar ---- */
void J_Cierra(void)
{
    if (!maq) return;
    J_Pila();
    if (cfg.autog) J_Guarda(0);
    maq = 0; corre = 0; son_on = 0;
    if (f_rom >= 0) { ic_file_close(f_rom); f_rom = -1; }
}
int J_Abre(const char *r, uint32_t tam)
{
#ifdef NEO
    static const Maquina *const Q[7] = { [5] = &m_neo };
#else
    static const Maquina *const Q[7] = { &m_nes, &m_gb, &m_gb, &m_sms, &m_sms, &m_md, 0 };
#endif
    static uint8_t cab[512];
    const int c = J_Consola(base(r));
    if (c == 6) { To_Pon(T("Descomprime el juego en el ordenador", "Unzip the game on a computer")); return 0; }
    if (c < 0) return 0;
    if (r != j_ruta) strcpy(j_ruta, r);
    strncpy(j_nom, base(r), sizeof j_nom - 1u);
    for (char *p = j_nom, *u = 0;; p++) { if (*p == '.') u = p; if (!*p) { if (u) *u = 0; break; } }
    const char *const e = base(r) + strlen(j_nom) + 1u;
    for (uint32_t i = 0; i < 5u; i++) { em_ext[i] = e[i] >= 'a' && e[i] <= 'z' ? (char)(e[i] - 32) : e[i]; if (!e[i]) break; }
    if (f_rom >= 0) { ic_file_close(f_rom); f_rom = -1; }
    rom_archivo = rom_lee; rom_avance = avance;
    Ar_Vacia();
    memset(em_px, 0, EW * EH); memset(em_pal, 0, 256u * 4u);
    rom_tam = tam;
    em_region = cfg.region; em_seis = cfg.seis; em_zapper = cfg.pistola && c == 0;
#ifndef NEO
    Gb_Gris(cfg.gris);
#endif
    const uint32_t q = tam < sizeof cab ? tam : (uint32_t)sizeof cab;
    if (!q || !rom_lee(0, cab, q)) { To_Pon(T("No se puede leer el juego", "The game cannot be read")); return 0; }
    j_id = 2166136261u ^ tam;
    for (uint32_t i = 0; i < q; i++) j_id = (j_id ^ cab[i]) * 16777619u;
    const int k = Q[c]->carga(cab, q);
    ic_log_u32("emula.abre", (uint32_t)k); ic_log_u32("emula.queda", Ar_Queda());
    if (k != 1) {
        static char b[64];
        if (k < 0) { char *p = P_s(b, T("Cartucho NES que no conozco: tipo ", "NES cartridge not supported: type ")); P_n(p, (uint32_t)(-k - 1)); To_Pon(b); }
        else To_Pon(rom_tam > MAYOR ? T("El juego es demasiado grande", "The game is too large") : T("No parece un juego válido", "This is not a valid game"));
        return 0;
    }
    maq = Q[c]; cuadro_n = 0; foto_buena = 0;
#ifndef NEO
    if (c == 5 && memcmp(Pg(0) + 0x100, "SEGA", 4)) { maq = 0; To_Pon(T("No es un juego de Mega Drive", "Not a Mega Drive game")); return 0; }
#endif
    uint32_t n;
    uint8_t *const p = maq->pila(&n);
    if (n || c >= 3) {                                   /* las de Master System no dicen si tienen pila: se mira si hay archivo */
        char b[RUTA];
        P_Partida(b, j_ruta, 9);
        const int f = ic_file_open(b, 0);
        if (f >= 0) { const uint32_t m = n ? n : 32768u; for (uint32_t l = 0; l < m;) { const int g = ic_file_read(f, p + l, m - l > 4096u ? 4096u : m - l); if (g <= 0) break; l += (uint32_t)g; } ic_file_close(f); }
    }
    pila_sum = pila_antes = suma();
    return 1;
}

/* ---- sonido: del juego a la radio ---- */
#define AN 2048u
static int16_t *an; static uint16_t *xs;
static volatile uint32_t aw, ar;
static int32_t au_u;
static uint32_t au_f;                                    /* por donde va entre dos muestras, de 65536 */
static uint32_t *q_col;                                  /* 192: los colores que van a la pantalla */
static void reserva(void) { em_pal = ic_alloc(256u * 4u); md_al = ic_alloc(MD_AL); q_col = ic_alloc(192u * 4u); pp = ic_alloc(sizeof *pp); foto = ic_alloc(MW * MH); an = ic_alloc(AN * 2u); xs = ic_alloc(LW * 2u); }
void Au(int32_t v) { if (aw - ar >= 1300u) return; an[aw % AN] = (int16_t)(v > 32000 ? 32000 : v < -32000 ? -32000 : v); __asm__ volatile ("" ::: "memory"); aw++; }
int32_t Son_Grabado(void)
{
    static uint32_t lleno;                               /* se empieza a sonar con algo guardado: menos cortes */
    if (!corre) { au_u = au_u * 15 / 16; return au_u; }
    if (ar == aw) lleno = 0; else if (aw - ar > 500u) lleno = 1;
    if (!lleno) { au_u = au_u * 63 / 64; return au_u; }
    /* si el juego se retrasa, el sonido se estira un poco en vez de cortarse */
    const uint32_t f = aw - ar;
    const int32_t a = an[ar % AN], b = f > 1u ? an[(ar + 1u) % AN] : a;
    au_u = a + (b - a) * (int32_t)(au_f >> 8) / 256;
    au_f += f > 1000u ? 68000u : f >= 320u ? 65536u : 32768u + f * 102u;
    if (au_f >= 65536u) { au_f -= 65536u; ar++; if (au_f >= 65536u) { au_f -= 65536u; if (ar != aw) ar++; } }
    return au_u;
}

static int reservado(void) { return em_pal && md_al && q_col && pp && foto && an && xs; }
/* ---- la imagen en la pantalla ---- */
#define P0 64u                                           /* desde este numero, los colores del juego; los de antes, para los botones */
static int gx, gy, gw, gh, ew, eh;
static uint8_t ys[LH];
static uint32_t nbor, bor_c;
static char av[64]; static uint32_t av_ms;
void Dice(const char *s) { strncpy(av, s, sizeof av - 1u); av_ms = ahora | 1u; }
static struct { int x, y, r; uint32_t b; const char *t; } bo[4];
static int nb, cx, cy, cr, za;                           /* za: ancho de la zona de cada lado */
static int fps, fps_n, vel; static uint32_t fps_ms, vel_n;      /* imagenes por segundo; y a que velocidad va el juego, en % */
static void circulo(int x, int y, int r) { for (int i = -r; i <= r; i++) { int k = 0; while (k * k + i * i <= r * r) k++; const int q[4] = { (y + i) * LW + x - k, (y + i) * LW + x + k, (y - k) * LW + x + i, (y + k) * LW + x + i }; for (int j = 0; j < 4; j++) if (nbor < 1400u && q[j] > 0 && q[j] < LW * LH) bor[nbor++] = (uint32_t)q[j]; } }
static void medidas(void)
{
    ew = em_w; eh = em_h;
    const int peq = ew <= 160;
    if (cfg.tam == 0u) { gw = peq ? ew * 3 / 2 : ew; gh = peq ? eh * 3 / 2 : eh; }
    else if (cfg.tam == 1u) { gh = LH; gw = ew * LH / eh; if (gw > LW) gw = LW; }
    else if (cfg.tam == 3u) { gh = LH; gw = peq ? ew * LH / eh : LH * 4 / 3; }      /* como en la tele; las de mano, con su forma */
    else { gw = LW; gh = LH; }
    gx = (LW - gw) / 2; gy = (LH - gh) / 2;
    for (int i = 0; i < gw; i++) xs[i] = (uint16_t)(i * ew / gw);
    for (int i = 0; i < gh; i++) ys[i] = (uint8_t)(i * eh / gh);
    za = gx > 112 ? gx : 112;
    cr = 52; cx = gx >= 100 ? gx / 2 : 56; cy = 186;
    if (gx >= 70 && gx < 100) { cx = gx / 2; cr = 38; }
    const int d = LW - cx; (void)d;
#ifdef NEO
    static const char *const NB[4] = { "A", "B", "C", "D" }; static const uint16_t BB[4] = { B_A, B_B, B_C, B_X };
    nb = 4;
    for (int i = 0; i < 4; i++) { const int c = gx >= 70 ? LW - gx / 2 : LW - 50; bo[i].x = c + (i & 1 ? 20 : -20); bo[i].y = 130 + (i >> 1) * 56 + (i & 1 ? 0 : 22); bo[i].r = 18; bo[i].b = BB[i]; bo[i].t = NB[i]; }
#else
    if (maq == &m_md) {
        nb = 3;
        for (int i = 0; i < 3; i++) { bo[i].x = LW - (gx >= 70 ? gx / 2 : 34) + (i == 1 ? 6 : -4); bo[i].y = 112 + 58 * i; bo[i].r = 25; }
        bo[0].b = B_C; bo[0].t = "C"; bo[1].b = B_B; bo[1].t = "B"; bo[2].b = B_A; bo[2].t = "A";
    } else {
        nb = 2;
        const int s = cr < 50;                           /* menos sitio: mas juntos */
        bo[0].x = d + (s ? 20 : 24); bo[0].y = 150; bo[1].x = d - (s ? 20 : 26); bo[1].y = 206;
        bo[0].r = bo[1].r = s ? 22 : 27;
        bo[0].b = B_A; bo[1].b = B_B;
        if (maq == &m_sms) { bo[0].b = B_B; bo[1].b = B_A; bo[0].t = "2"; bo[1].t = "1"; } else { bo[0].t = "A"; bo[1].t = "B"; }
    }
#endif
    nbor = 0;
    if (gx < 70) { circulo(cx, cy, cr); circulo(cx, cy, 14); for (int i = 0; i < nb; i++) circulo(bo[i].x, bo[i].y, bo[i].r); }
}
static void colores_j(void)
{
    (void)L_color(0xFF000000u | CF); (void)L_color(0xFF000000u);
    bor_c = L_color(0xFFB0B8C0u);
    col_ok = 1; pal_v = 0xFFFFFFFFu;
}
RAPIDO static void convierte(void)
{
    for (int y = 0; y < gh; y++) {
        uint8_t *const d = mr_fb + (gy + y) * LW + gx;
        if (y && ys[y] == ys[y - 1]) { Copia(d, d - LW, ((uint32_t)gw + 3u) & ~3u); continue; }
        const uint8_t *const s = em_px + ys[y] * EW;
        int x = 0;                                       /* de cuatro en cuatro: escribir uno a uno sale caro */
        if (gw == ew) for (; x + 4 <= gw; x += 4) *(P4 *)(void *)(d + x) = *(const P4 *)(const void *)(s + x) + X4(P0);
        else for (const uint16_t *q = xs; x + 4 <= gw; x += 4, q += 4) *(P4 *)(void *)(d + x) = (s[q[0]] | (uint32_t)s[q[1]] << 8 | (uint32_t)s[q[2]] << 16 | (uint32_t)s[q[3]] << 24) + X4(P0);
        for (; x < gw; x++) d[x] = (uint8_t)(s[xs[x]] + P0);
    }
    for (uint32_t i = 0; i < nbor; i++) mr_fb[bor[i]] = (uint8_t)bor_c;
    if (av_ms || cfg.fps) {
        lz = mr_fb; ly0 = 0; ly1 = LH;
        if (av_ms) { const int w = L_ancho(av, 0) + 20; L_caja(240 - w / 2, 238, w, 22, 0); L_centro(0, LW, 242, av, 0, CT); if ((int32_t)(ahora - av_ms) > 2000) { av_ms = 0; mr_cambio = 1; } }
        if (cfg.fps) { char b[24]; P_s(P_n(P_s(P_n(b, (uint32_t)fps), "  "), (uint32_t)vel), "%"); L_caja(gx, gy, 74, 16, 0); L_txt(gx + 3, gy + 1, b, 0, CT); }
    }
}
static void paleta(void)
{
    uint32_t *const q = q_col;
    if (!q) return;
    if (pal_v == (uint32_t)em_pal_n) return;
    const uint32_t v = (uint32_t)em_pal_n, n = em_npal > 192 ? 192u : (uint32_t)em_npal;
    for (uint32_t i = 0; i < n; i++) q[i] = 0xFF000000u | em_pal[i];
    if (ic_gfx_palette(P0, n, q)) pal_v = v;
}
static uint32_t dedo_b;                                  /* lo que aprieta el dedo */
static void pinta_mandos(void)
{
    if (gx < 70) return;
    const uint32_t g = 0x3A4654, on = 0x6A8298, br = 0x5A6C80;
    const uint32_t b = dedo_b;
    /* la cruceta */
    const int k = cr - 6, a = cr * 2 / 5;
    L_caja(cx - cr, cy - cr, 2 * cr + 1, 2 * cr + 1, CF);
    L_caja(cx - a / 2 - 2, cy - k, a + 4, 2 * k, g); L_caja(cx - k, cy - a / 2 - 2, 2 * k, a + 4, g);
    if (b & B_ARR) L_caja(cx - a / 2 - 2, cy - k, a + 4, k - a / 2 - 2, on);
    if (b & B_ABA) L_caja(cx - a / 2 - 2, cy + a / 2 + 2, a + 4, k - a / 2 - 2, on);
    if (b & B_IZQ) L_caja(cx - k, cy - a / 2 - 2, k - a / 2 - 2, a + 4, on);
    if (b & B_DER) L_caja(cx + a / 2 + 2, cy - a / 2 - 2, k - a / 2 - 2, a + 4, on);
    static const int8_t F[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };
    for (int i = 0; i < 4; i++) for (int j = 0; j < 7; j++) { const int px = cx + F[i][0] * (k - 6 - j), py = cy + F[i][1] * (k - 6 - j); if (F[i][0]) L_caja(px, py - j, 1, 2 * j + 1, CT); else L_caja(px - j, py, 2 * j + 1, 1, CT); }
    for (int i = 0; i < nb; i++) {
        const int r = bo[i].r;
        const uint32_t c = b & bo[i].b ? on : g;
        for (int y = -r; y <= r; y++) { int w = r; while (w * w + y * y > r * r) w--; L_caja(bo[i].x - w, bo[i].y + y, 2 * w + 1, 1, y < 2 - r || y > r - 2 ? br : c); }
        L_centro(bo[i].x - r, 2 * r + 1, bo[i].y - L_alto(1) / 2, bo[i].t, 1, CT);
    }
}
#define PIL(x, y, w, t, c) do { L_caja(x, y, w, 30, c); L_centro(x, w, (y) + 8, t, 0, CT); } while (0)
void J_Pinta(void)
{
    char v[8];
    medidas();
    L_caja(0, 0, LW, LH, CF);
    if (gx >= 70) {
        const int w = gx - 12, x = LW - gx + 6;
        PIL(6, 6, w, T("MENÚ", "MENU"), 0x1C4458);
#ifdef NEO
        (void)v; PIL(x, 44, w, "START", 0x3A4654); PIL(6, 44, w, "SELECT", 0x3A4654);
#else
        char *p = P_s(v, "VOL "); P_n(p, cfg.vol); PIL(x, 6, w, v, 0x1C4458);
        if (maq != &m_sms) PIL(x, 44, w, "START", 0x3A4654);
        else if (em_ext[0] == 'G') PIL(x, 44, w, "START", 0x3A4654);
        else PIL(x, 44, w, "PAUSE", 0x3A4654);
        if (maq == &m_nes || maq == &m_gb) PIL(6, 44, w, "SELECT", 0x3A4654);
#endif
        pinta_mandos();
    }
    if (col_ok) convierte();
}

/* ---- lo que se toca ---- */
static uint32_t cruz(int x, int y)                       /* ocho direcciones; las diagonales, un poco mas estrechas */
{
    const int dx = x - cx, dy = y - cy, a = dx < 0 ? -dx : dx, b = dy < 0 ? -dy : dy;
    if (a * a + b * b < 81) return 0;
    uint32_t r = 0;
    if (a * 5 > b * 2) r |= dx < 0 ? B_IZQ : B_DER;
    if (b * 5 > a * 2) r |= dy < 0 ? B_ARR : B_ABA;
    return r;
}
static uint32_t fijo, salto_b;
static void dedo(void)                                   /* que botones aprieta ahora mismo */
{
    uint32_t b = 0;
    if (tocando) {
        if (t0x < za && t0y > 84) {                      /* ha empezado en la cruceta: manda aunque se salga */
            if (cfg.dedos && tx > za + 24) b = fijo | salto_b;
            else { b = cruz(tx, ty); fijo = b; }
        } else if (t0x >= LW - za && t0y > 84) {
            int d1 = 99999, d2 = 99999, i1 = 0, i2 = 0;
            for (int i = 0; i < nb; i++) { const int dx = tx - bo[i].x, dy = ty - bo[i].y, d = dx * dx + dy * dy; if (d < d1) { d2 = d1; i2 = i1; d1 = d; i1 = i; } else if (d < d2) { d2 = d; i2 = i; } }
            if (d1 < 60 * 60) b = bo[i1].b;
            if (b && d2 < d1 * 2 && d1 > 15 * 15 && nb > 1) b |= bo[i2].b;      /* entre dos: los dos */
        } else if (t0x >= LW - za && t0y > 40) b = B_START;
        else if (t0x < za && t0y > 40) b = B_SEL;
    }
    if (b != dedo_b) { dedo_b = b; if (gx >= 70 && col_ok) { lz = mr_fb; ly0 = 0; ly1 = LH; pinta_mandos(); Mr_Ahora(84, LH); } }
}
void App_Pausa(void);
void J_Toque(int x, int y, int ev)
{
    if (ev == EV_LARGA) return;
    if (ev == EV_BAJA) {
        t0x = x; t0y = y;
        if (y <= 40 && x < za) { App_Pausa(); return; }
#ifndef NEO
        if (y <= 40 && x >= LW - za) { cfg.vol = (uint8_t)((cfg.vol + 1u) % 5u); son_vol = cfg.vol; mr_cambio = 1; return; }
#endif
        if (cfg.fija && x < za && y > 84 && (x - cx) * (x - cx) + (y - cy) * (y - cy) < 196) fijo = 0;      /* el centro la suelta */
        tocando = 1;
    }
    if (ev == EV_MUEVE && tocando && t0x < za && x > za + 24 && tx <= za) salto_b = y < 136 ? B_B : B_A;      /* la lectura salta al medio: hay dos dedos */
    tx = x; ty = y;
    if (ev == EV_SUBE) { if (tocando && em_zapper && t0x >= za && t0x < LW - za) em_zt = 0; tocando = 0; }
    if (tocando && em_zapper && x >= gx && x < gx + gw) { em_zx = (x - gx) * ew / gw; em_zy = (y - gy) * eh / gh; em_zt = 1; }
    dedo();
}
static uint32_t gira[2], gira_b[2];                      /* DIAL y MULTI: lo ultimo que se giro y hasta cuando vale */
void J_Mando(int c, int d)
{
    const uint32_t k = c == MA_DIAL ? 0u : 1u, m = k ? cfg.multi : cfg.dial;
    if (c == MA_AF || c == MA_PBT || !m) return;
    gira_b[k] = m == 1u ? (d > 0 ? B_DER : B_IZQ) : d > 0 ? B_ARR : B_ABA;
    gira[k] = ahora + 140u;
}
static int memchr_(const uint8_t *t, uint32_t p) { for (uint32_t i = 0; i < N_TEC; i++) if (t[i] == p) return 1; return 0; }
uint32_t J_Tecla(uint32_t i) { return ES_SEGA && (i == 4u || i == 5u) ? 9u - i : i; }
int App_Jugando(void) { return corre && !Mr_Encima(); }
static uint32_t de_pad(uint32_t j) { const uint32_t w = ic_bus_pad(j, 0, 0); return (w & 255u) | (w >> 1 & 0x380u) | (w >> 2 & 0xC00u); }      /* de LINCE-BUS a los nuestros */
static uint32_t botones(void)
{
    static const uint8_t OTRA[N_TEC] = { 255, 255, 3, 4, 6, 5, 7, 255, 255, 255, 26, 27 };      /* las de abajo tambien valen, si no se usan para otra cosa */
    uint8_t f[32];
    uint32_t b = dedo_b | de_pad(cfg.cambia);
    if (cfg.fija && !tocando) b |= fijo;
    if (ic_front(f)) {
#define APR(p) ((p) < 40u && f[13u + (p) / 8u] >> ((p) & 7u) & 1u)
        for (uint32_t i = 0; i < N_TEC; i++) {
            const uint32_t j = J_Tecla(i), p = cfg.tecla[j], o = OTRA[j];
            if (APR(p) || (APR(o) && !memchr_(cfg.tecla, o))) b |= 1u << i;
        }
    }
    for (uint32_t k = 0; k < 2u; k++) if ((int32_t)(gira[k] - ahora) > 0) b |= gira_b[k];
    if ((b & 3u) == 3u) b &= ~3u;                        /* arriba y abajo a la vez cuelga algunos juegos */
    if ((b & 12u) == 12u) b &= ~12u;
    if (cuadro_n / 3u & 1u) { if (cfg.turbo[0]) b &= ~(uint32_t)B_A; if (cfg.turbo[1]) b &= ~(uint32_t)B_B; }
    return b;
}

/* ---- el tiempo ---- */
static uint32_t t_ini, t_n;                              /* cuadros hechos desde t_ini */
void J_Corre(int si)
{
    corre = 0;
    tocando = 0; dedo_b = 0; fijo = 0; em_zt = 0;
    if (si) {
        col_ok = 0; mr_colores = colores_j; Mr_Paleta();
        ar = aw; son_vol = cfg.vol; em_mudo = !cfg.vol; son_on = 1;
        t_ini = ahora; t_n = 0; fps_ms = ahora; fps_n = 0; vel_n = 0; foto_buena = 0;
        medidas();
        __asm__ volatile ("" ::: "memory");
        corre = 1;
    } else { son_on = 0; if (maq) { J_MiniAhora(foto); foto_buena = 1; } }
    mr_cambio = 1;
}
void J_Paso(void)
{
    ic_launcher_hold();                                  /* QUICK es un boton: que no abra la lista de apps */
    if (!corre || !maq || !col_ok) { if (corre) { t_ini = ahora; t_n = 0; } return; }
    Son_Hilo();
    const uint32_t debe = (uint32_t)((uint64_t)(Mr_Fino() - t_ini) * em_fps100 / 100000u);
    mr_prisa = 1;
    if (t_n >= debe) return;                             /* aun no toca */
    mr_prisa = 2;
    uint32_t n = debe - t_n;
    if (n > 12u) { t_ini = ahora; t_n = 0; n = 1; }      /* no da abasto: el juego va mas lento, sin acelerones */
    uint32_t salta = cfg.salto ? cfg.salto - 1u : n > 2u ? n - 2u : 0u;      /* dos de retraso los tapa el sonido guardado */
    if (salta > 4u) salta = 4u;
    for (uint32_t i = 0; i <= salta; i++) {
        em_pinta = i == salta;
        em_botones = botones(); em_bot2 = de_pad(!cfg.cambia);
        Rom_Descansa();
        maq->cuadro();
        t_n++; cuadro_n++;
    }
    fps_n++; vel_n += salta + 1u;
    if (ahora - fps_ms >= 1000u) { fps = (int)((uint32_t)fps_n * 1000u / (ahora - fps_ms)); vel = (int)(vel_n * 10000u / (em_fps100 * (ahora - fps_ms) / 1000u)); vel_n = 0; fps_n = 0; fps_ms = ahora; ic_log_u32("emula.fps", (uint32_t)fps); }
    if (em_w != ew || em_h != eh) { mr_cambio = 1; return; }
    paleta();
    convierte();
    Mr_Ahora(gy, gy + gh);
    if (rom_error) { rom_error = 0; Dice(T("ERROR AL LEER LA TARJETA", "SD CARD READ ERROR")); }
    static uint32_t rev;
    if (ahora - rev > 4000u) { rev = ahora; const uint32_t s = suma(); if (s != pila_sum && s == pila_antes) J_Pila(); pila_antes = s; }      /* cuando el juego ha terminado de escribir */
}
