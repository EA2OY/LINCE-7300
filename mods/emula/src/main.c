/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - EMULA: los juegos de la tarjeta, por carpetas, recientes y favoritos; pausa, partidas, ajustes y teclas. No transmite. */
#include "app.h"
#ifdef NEO
#include "../../neogeo/src/ayuda_txt.h"
#else
#include "ayuda_txt.h"
#endif
#ifdef NEO
#define FORMATOS "NEO"
#define ES_NES 0
#define GRIS(v) ((void)0)
#define XD "D"
#define MD_N "NEO"
#else
#define FORMATOS "NES  GB  GBC  SMS  GG  MD  GEN  SMD  BIN"
#define ES_NES (maq == &m_nes)
#define GRIS(v) Gb_Gris(v)
#define XD "X"
#define MD_N "MD"
#endif
#ifdef NEO
const char App_marca[] = "neogeo.listo";
#else
const char App_marca[] = "emula.listo";
#endif
Cfg cfg;
static const Cfg DE = { 0x33554D45u, 0, 0, 2, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, { 0, 0 }, { 8, 9, 10, 11, 16, 23, 17, 20, 21, 22, 18, 19 }, "S:\\IC-7300\\ROMS" };
const char *const TEC_N[40] = { 0, 0, "VOX", "MENU", "FUNCTION", "M.SCOPE", "QUICK", "XFC", "P.AMP", "NOTCH", "NB", "NR", 0, "AUTO TUNE", "SPEECH", "MPAD", "A/B", "V/M", "\x18", "\x19", "RIT", "\x7FTX", "CLEAR", "SPLIT", 0, 0, "MULTI", "TWIN PBT",
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, "MIC DN", "MIC UP" };
static const char SET[] = "S:\\IC-7300\\ROMS\\SAVES\\" APP_N ".SET", LST[] = "S:\\IC-7300\\ROMS\\SAVES\\" APP_N ".LST";
enum { P_LISTA, P_JUEGO, P_PAUSA, P_AJUSTES, P_TECLAS, P_PARTIDAS };
enum { A_NADA, A_ATRAS, A_PEST, A_FILA, A_PUNTOS, A_MENU, A_PAUSA, A_AJ, A_TEC, A_PART, A_DEF };
enum { M_LISTA = 1, M_FILA };
enum { TE_NOMBRE = 1, TE_BUSCA };
static uint8_t *fotos;                                   /* las de las cuatro partidas, y otra */
static uint32_t pag, vuelve;                             /* vuelve: a donde se sale de los ajustes */
static uint32_t pest;                                    /* 0 carpeta, 1 recientes, 2 favoritos */
typedef struct { uint32_t size; uint16_t nom; int8_t con; uint8_t dir; } Ent;
#define N_ENT 600u
#define N_POOL 40000u
static Ent *ent; static uint16_t *ord; static char *pool;      /* en la memoria del juego: mientras se juega, no hay lista */
static uint32_t ne, np, lista_ok, cual;
static char ruta[RUTA], nombre[100];
static Lista li = { .alto = LH - 68 }, la = { .alto = LH - CAB };
static int foco = -1;
#define N_REC 10u
#define N_FAV 24u
static char *rec, *fav;                                  /* rutas, de RUTA en RUTA */
static uint32_t guarda;                                  /* que hay algo sin escribir: 1 ajustes, 2 listas */

/* ---- guardar los ajustes y las listas ---- */
void Cfg_Guarda(void) { guarda |= 1u; }
static void escribe_ya(void)
{
    if (!guarda) return;
    ic_dir_make("S:\\IC-7300\\ROMS"); ic_dir_make("S:\\IC-7300\\ROMS\\SAVES");
    if (guarda & 1u) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }
    if (guarda & 2u) { ic_file_delete(LST); const int f = ic_file_open(LST, 1); if (f >= 0) { ic_file_write(f, rec, N_REC * RUTA); ic_file_write(f, fav, N_FAV * RUTA); ic_file_close(f); } }
    guarda = 0;
    ic_log("emula.ajustes");
}
static void lee_cfg(void)
{
    static Cfg c;
    cfg = DE;
    int f = ic_file_open(SET, 0);
    if (f >= 0) { if (ic_file_read(f, &c, sizeof c) == (int)sizeof c && c.marca == DE.marca && c.tam < 4u && c.salto < 6u && c.vol < 5u && c.region < 4u && c.gris < 3u && c.dial < 3u && c.multi < 3u) { static const uint8_t V[N_TEC] = { 18, 19, 3, 4, 5, 6, 7, 255, 255, 255, 26, 27 }; c.ruta[RUTA - 1u] = 0; cfg = c; if (!memcmp(c.tecla, V, sizeof V)) memcpy(cfg.tecla, DE.tecla, sizeof V); } ic_file_close(f); }
    f = ic_file_open(LST, 0);
    if (f >= 0) { ic_file_read(f, rec, N_REC * RUTA); ic_file_read(f, fav, N_FAV * RUTA); ic_file_close(f); }
    for (uint32_t i = 0; i < N_REC; i++) rec[i * RUTA + RUTA - 1u] = 0;
    for (uint32_t i = 0; i < N_FAV; i++) fav[i * RUTA + RUTA - 1u] = 0;
}
static int esta(const char *l, uint32_t n, const char *r) { for (uint32_t i = 0; i < n; i++) if (!strcmp(l + i * RUTA, r)) return (int)i; return -1; }
static void pon(char *l, uint32_t n, const char *r)      /* el primero */
{
    static char t[RUTA];
    strcpy(t, r);
    int k = esta(l, n, t);
    if (k < 0) k = (int)n - 1;
    memmove(l + RUTA, l, (uint32_t)k * RUTA);
    strcpy(l, t);
    guarda |= 2u;
}
static void quita(char *l, uint32_t n, const char *r) { const int k = esta(l, n, r); if (k < 0) return; memmove(l + (uint32_t)k * RUTA, l + ((uint32_t)k + 1u) * RUTA, (n - (uint32_t)k - 1u) * RUTA); l[(n - 1u) * RUTA] = 0; guarda |= 2u; }

/* ---- la lista ---- */
static char mayu(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
static int cmp(const char *a, const char *b) { while (*a && mayu(*a) == mayu(*b)) { a++; b++; } return (int)(uint8_t)mayu(*a) - (int)(uint8_t)mayu(*b); }
static const char *base(const char *r) { const char *b = r; for (; *r; r++) if (*r == '\\' && r[1]) b = r + 1; return b; }
static const char *nom(uint32_t i) { return pool + ent[ord[i]].nom; }
static int camino(char *b, uint32_t i) { if (pest) { strcpy(b, nom(i)); return 1; } if (strlen(ruta) + strlen(nom(i)) + 2u > RUTA) return 0; char *p = P_s(b, ruta); *p++ = '\\'; P_s(p, nom(i)); return 1; }
static const char *raiz(const char *r) { return r[2] ? r : "S:\\"; }
static void mete(const char *n, uint32_t size, int con, int dir)
{
    const uint32_t l = (uint32_t)strlen(n) + 1u;
    if (ne >= N_ENT || np + l > N_POOL) return;
    memcpy(pool + np, n, l);
    ent[ne] = (Ent){ size, (uint16_t)np, (int8_t)con, (uint8_t)dir };
    ord[ne] = (uint16_t)ne;
    np += l; ne++;
}
static int antes(uint32_t a, uint32_t b) { return ent[a].dir != ent[b].dir ? ent[a].dir > ent[b].dir : cmp(pool + ent[a].nom, pool + ent[b].nom) < 0; }
static uint32_t mide(const char *r) { static struct ic_dirent e; char d[RUTA]; strcpy(d, r); const char *const b = base(r); uint32_t v = 0; d[b - r] = 0; if (b - r > 3) d[b - r - 1] = 0; if (ic_dir_open(raiz(d)) < 0) return 0; while (ic_dir_read(&e) > 0) if (!e.dir && !cmp(e.name, b)) { v = e.size; break; } ic_dir_close(); return v; }
static void lee_(void)
{
    static struct ic_dirent e;
    if (maq) return;
    Ar_Vacia();
    ent = Ar_Pide(N_ENT * sizeof *ent); ord = Ar_Pide(N_ENT * 2u); pool = Ar_Pide(N_POOL);
    ne = np = 0; foco = -1; lista_ok = 1; li.pos = li.vel = 0;
    mr_cambio = 1;
    if (pest) {
        const char *const l = pest == 1u ? rec : fav;
        for (uint32_t i = 0; i < (pest == 1u ? N_REC : N_FAV); i++) if (l[i * RUTA]) mete(l + i * RUTA, mide(l + i * RUTA), J_Consola(l + i * RUTA), 0);
        return;
    }
    int r = ic_dir_open(raiz(ruta));
    if (r < 0 && cmp(ruta, "S:\\IC-7300\\ROMS")) { strcpy(ruta, "S:\\IC-7300\\ROMS"); r = ic_dir_open(ruta); }
    if (r < 0) { ic_dir_make("S:\\IC-7300\\ROMS"); return; }      /* la primera vez, se hace */
    while (ic_dir_read(&e) > 0) {
        if (e.attr & 8u || e.name[0] == '.' || !cmp(e.name, "SAVES")) continue;
        const int c = e.dir ? 0 : J_Consola(e.name);
        if (e.dir || (c >= 0 && !(c == 5 && e.size < 65536u))) mete(e.name, e.size, c, e.dir);
    }
    ic_dir_close();
    for (uint32_t h = ne / 2u; h; h /= 2u) for (uint32_t i = h; i < ne; i++) { const uint16_t v = ord[i]; uint32_t j = i; for (; j >= h && antes(v, ord[j - h]); j -= h) ord[j] = ord[j - h]; ord[j] = v; }
    ic_log_u32("emula.hay", ne);
}
static uint8_t cub[64];
static void colores(void)
{
    Mr_Reserva();
    static const uint32_t K[7] = { 0xC83C3C, 0x5E8A3C, 0x8048B0, 0x3070C0, 0x2A9098, 0x505868, 0x685848 };
    for (int i = 0; i < 7; i++) { L_caja(0, 0, 50, 22, K[i]); L_txt(3, 4, "GBC", 0, 0xFFFFFF); }
    for (uint32_t i = 0; i < 64u; i++) cub[i] = L_color(0xFF000000u | (i >> 4) * 85u << 16 | (i >> 2 & 3u) * 85u << 8 | (i & 3u) * 85u);
}
static void mini(int x, int y, int z, const uint8_t *m) { for (int j = 0; j < MH * z; j++) for (int i = 0; i < MW * z; i++) lz[(y + j) * LW + x + i] = cub[m[j / z * MW + i / z] & 63u]; }
static void ve(uint32_t p) { pag = p; foco = -1; mr_cambio = 1; }
static void abre(uint32_t i)
{
    static char r[RUTA];
    const Ent e = ent[ord[i]];
    if (!camino(r, i)) return;
    if (e.dir) { strcpy(ruta, r); lee_(); return; }
    if (!e.size) { To_Pon(T("Ese juego ya no está", "That game is gone")); return; }
    L_caja(100, 110, 280, 60, CP2); L_marco(100, 110, 280, 60, CRA); L_centro(100, 280, 122, T("Cargando...", "Loading..."), 1, CT); Mr_Ahora(0, LH);
    lista_ok = 0;
    if (!J_Abre(r, e.size)) { const int p = li.pos; const int fo = foco; lee_(); li.pos = p; foco = fo; Li_Lim(&li); return; }
    pon(rec, N_REC, j_ruta); escribe_ya();
    uint8_t *const m = fotos + 4u * MW * MH;
    if (cfg.autog && J_Mini(0, m)) { Di_Abre(1, j_nom, T("Hay una partida de la última vez.", "There is a game from last time."), T("EMPEZAR", "NEW GAME"), T("SEGUIR", "CONTINUE"), 0, 0); ve(P_PAUSA); return; }
    ve(P_JUEGO); J_Corre(1);
}
static void a_lista(void) { J_Cierra(); escribe_ya(); mr_colores = colores; ve(P_LISTA); lee_(); }
void App_Pausa(void) { J_Corre(0); mr_colores = colores; Mr_Paleta(); J_Pila(); ve(P_PAUSA); }
static void sigue(void) { escribe_ya(); ve(P_JUEGO); J_Corre(1); }
static void puntos_v(int x, int y) { for (int i = 0; i < 3; i++) L_caja(x, y - 6 + 5 * i, 3, 3, CG); }
static void estrella(int x, int y, uint32_t c) { static const uint8_t F[11] = { 1, 1, 3, 3, 11, 9, 7, 7, 9, 9, 5 }; for (int j = 0; j < 11; j++) L_caja(x + 5 - F[j] / 2, y + j, F[j], 1, c); L_caja(x + 4, y + 10, 3, 1, CF); }
static char *F_tam(char *b, uint32_t n) { b = P_n(b, (n + 1023u) / 1024u); return P_s(b, " KB"); }
static void cabecera(const char *t, int atras)
{
    char b[80];
    L_caja(0, 0, LW, CAB, CP); L_caja(0, CAB - 1, LW, 1, CRA);
    if (atras) { L_linea(26 * 16, 10 * 16, 18 * 16, 17 * 16, 36, CT); L_linea(18 * 16, 17 * 16, 26 * 16, 24 * 16, 36, CT); Z_pon(0, 0, 60, CAB + 2, A_ATRAS, 0); }
    U_corta(b, t, 380, 1);
    L_txt(atras ? 44 : 12, 9, b, 1, CT);
}
static void pinta_lista(void)
{
    static const char *const CN[7] = { "NES", "GB", "GBC", "SMS", "GG", MD_N, "ZIP" };
    static const uint32_t K[7] = { 0xC83C3C, 0x5E8A3C, 0x8048B0, 0x3070C0, 0x2A9098, 0x505868, 0x685848 };
    char b[110], *p;
    const int y0 = 68;
    L_caja(0, 0, LW, LH, CF);
    li.total = (int)ne * 40 + 4;
    for (uint32_t i = (uint32_t)(li.pos / 640); i < ne; i++) {
        const int y = y0 + (int)i * 40 - li.pos / 16;
        if (y >= LH) break;
        const Ent *e = &ent[ord[i]];
        char r[RUTA];
        if (foco == (int)i) { L_caja(0, y, 474, 39, 0x24303E); L_marco(0, y, 474, 39, CC); }
        L_caja(60, y + 39, 414, 1, CP2);
        if (e->dir) { L_redonda(16, y + 9, 14, 8, 0xE0A030, 0xE0A030, 0xE0A030); L_redonda(16, y + 12, 30, 18, 0xF0BE60, 0xE0A030, 0xA87010); }
        else { const int c = e->con < 0 ? 6 : e->con; L_caja(6, y + 9, 46, 22, K[c]); L_centro(6, 46, y + 13, CN[c], 0, 0xFFFFFF); }
        strncpy(r, base(nom(i)), sizeof r - 1u); r[sizeof r - 1u] = 0;
        if (!e->dir) { char *u = 0; for (char *q = r; *q; q++) if (*q == '.') u = q; if (u) *u = 0; }
        U_corta(b, r, 330, 1); L_txt(62, y + 10, b, 1, CT);
        if (!e->dir) {
            if (camino(r, i) && esta(fav, N_FAV, r) >= 0) estrella(400, y + 14, CAM);
            if (e->size) F_tam(b, e->size); else P_s(b, "--");
            if (foco == (int)i || 1) L_dcha(446, y + 23, b, 0, CG);
            puntos_v(460, y + 16);
        }
        Z_pon(0, y < y0 ? y0 : y, 480, 40, A_FILA, (int)i);
        if (!e->dir) Z_pon(436, y < y0 ? y0 : y, 44, 40, A_PUNTOS, (int)i);
    }
    if (!ne) {
        L_centro(0, LW, 112, pest == 1u ? T("Aún no has jugado a nada", "Nothing played yet") : pest ? T("Aún no hay favoritos", "No favourites yet") : T("Aquí no hay juegos", "No games here"), 1, CT);
        if (!pest) { L_centro(0, LW, 144, T("Copia tus juegos en la carpeta IC-7300/ROMS.", "Copy your games to the IC-7300/ROMS folder."), 0, CG); L_centro(0, LW, 164, FORMATOS, 0, CG); }
        else L_centro(0, LW, 144, pest == 1u ? T("Los últimos salen aquí.", "The last ones come here.") : T("Toca los tres puntos de un juego para añadirlo.", "Touch the three dots of a game to add it."), 0, CG);
    }
    Li_Barra(&li, 476, y0 + 2, LH - y0 - 4);
    L_caja(0, CAB, LW, y0 - CAB, CF);
    const char *const N[3] = { T("CARPETAS", "FOLDERS"), T("RECIENTES", "RECENT"), T("FAVORITOS", "FAVOURITES") };
    for (int i = 0; i < 3; i++) { if ((int)pest == i) { L_redonda(4 + 158 * i, 37, 156, 28, 0x2A7A9A, 0x205C76, CC); L_centro(4 + 158 * i, 156, 44, N[i], 0, 0xFFFFFF); } else U_boton(4 + 158 * i, 37, 156, 28, N[i], CG, 0, 0); Z_pon(4 + 158 * i, 34, 158, 34, A_PEST, i); }
    const int sube = !pest && ruta[2];
    p = b; *p = 0;
    if (!pest) { p = P_s(p, cmp(ruta, cfg.ruta) ? base(ruta) : APP_T); if (!ruta[2]) P_s(b, T("Tarjeta SD", "SD card")); }
    cabecera(pest ? APP_T : b, sube);
    puntos_v(458, 17);
    Z_pon(420, 0, 60, 34, A_MENU, 0);
}
static void pinta_pausa(void)
{
    uint8_t *const m = fotos + 4u * MW * MH;
    L_caja(0, 0, LW, LH, CF);
    cabecera(j_nom, 0);
    if (cuadro_n) J_MiniAhora(m);                        /* si no, la foto de la partida guardada */
    L_marco(11, 47, MW * 3 + 2, MH * 3 + 2, CRA);
    mini(12, 48, 3, m);
    L_centro(12, 192, 204, maq ? maq->nombre : "", 0, CG);
    const char *const N[8] = { T("SEGUIR", "CONTINUE"), T("GUARDAR", "SAVE"), T("CARGAR", "LOAD"), T("REINICIAR", "RESTART"), T("AJUSTES", "SETTINGS"), T("TECLAS", "KEYS"), T("AYUDA", "HELP"), T("OTRO JUEGO", "OTHER GAME") };
    for (int i = 0; i < 8; i++) {
        const int x = 220 + 128 * (i & 1), y = 46 + 54 * (i >> 1);
        if (!i) U_fuerte(x, y, 122, 48, N[i], 0x2A8A50, A_PAUSA, i); else U_boton(x, y, 122, 48, N[i], CT, A_PAUSA, i);
        if (foco == i) L_marco(x - 2, y - 2, 126, 52, CC);
    }
}
static uint32_t cargar;
static uint8_t hay[5];
static void ve_partidas(uint32_t c) { cargar = c; for (uint32_t k = 1; k < 5u; k++) hay[k] = fotos && J_Mini(k, fotos + (k - 1u) * MW * MH); ve(P_PARTIDAS); }
static void pinta_partidas(void)
{
    char b[24], *p;
    L_caja(0, 0, LW, LH, CF);
    cabecera(cargar ? T("Cargar partida", "Load a game") : T("Guardar partida", "Save the game"), 1);
    for (int i = 0; i < 4; i++) {
        const int x = 8 + 234 * (i & 1), y = 42 + 114 * (i >> 1);
        L_redonda(x, y, 230, 108, CP2, CP, foco == i ? CC : CRA);
        if (hay[i + 1]) mini(x + 6, y + 6, 2, fotos + i * MW * MH); else { L_marco(x + 6, y + 6, MW * 2, MH * 2, CRA); L_centro(x + 6, MW * 2, y + 46, T("VACÍA", "EMPTY"), 0, CG); }
        p = P_s(b, T("PARTIDA ", "SLOT ")); P_n(p, (uint32_t)i + 1u);
        L_centro(x + 138, 88, y + 46, b, 0, CT);
        Z_pon(x, y, 230, 108, A_PART, i + 1);
    }
}

/* ---- ajustes ---- */
#ifdef NEO                                               /* sin sonido ni lo que es de las otras maquinas */
#define N_AJ 15u
static uint32_t aj_i(uint32_t f) { static const uint8_t I[N_AJ] = { 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 19, 17, 18 }; return I[f < N_AJ ? f : N_AJ - 1u]; }
#else
#define N_AJ 20u
#define aj_i(f) ((f) < 18u ? (f) : 37u - (f))             /* los de fabrica, al final */
#endif
static const char *aj_n(uint32_t i)
{
    switch (i) {
    case 0: return T("Idioma / Language", "Language / Idioma"); case 1: return T("Tamaño de la imagen", "Picture size"); case 2: return T("Volumen", "Volume"); case 3: return T("Saltar cuadros", "Frame skip");
    case 4: return T("Teclas de la radio", "Radio keys"); case 5: return T("DIAL en el juego", "DIAL in the game"); case 6: return T("MULTI en el juego", "MULTI in the game");
    case 7: return T("Cruceta de la pantalla", "Touch pad"); case 8: return T("Dos dedos (en pruebas)", "Two fingers (on trial)"); case 9: return T("Disparo rápido A", "Rapid fire A"); case 10: return T("Disparo rápido B", "Rapid fire B");
    case 11: return T("Guardar al salir", "Save when you leave"); case 12: return T("Ver cuadros por segundo", "Show frames per second"); case 13: return T("Pistola NES: tocar la imagen", "NES light gun: touch the picture");
    case 14: return T("Colores de Game Boy", "Game Boy colours"); case 15: return T("Mando de Mega Drive", "Mega Drive pad"); case 16: return T("Región (al abrir el juego)", "Region (when a game opens)"); case 17: return T("Sonido de la radio", "Radio sound"); case 19: return T("Mandos USB 1 y 2", "USB pads 1 and 2"); default: return T("Ajustes de fábrica", "Factory settings");
    }
}
static const char *aj_v(uint32_t i)
{
    static const char *const D[5] = { "0", "1", "2", "3", "4" };
    const char *const si = T("SÍ", "YES"), *const no = "NO";
    switch (i) {
    case 0: return T("ESPAÑOL", "ENGLISH"); case 1: return cfg.tam == 0u ? T("NORMAL", "NORMAL") : cfg.tam == 1u ? T("GRANDE", "LARGE") : cfg.tam == 3u ? "4:3" : T("COMPLETA", "FULL"); case 2: return cfg.vol ? D[cfg.vol] : T("SIN SONIDO", "MUTE"); case 3: return cfg.salto ? D[cfg.salto - 1u] : "AUTO";
    case 4: return T("CAMBIAR", "CHANGE"); case 5: case 6: { const uint32_t v = i == 5u ? cfg.dial : cfg.multi; return !v ? no : v == 1u ? T("IZQ - DER", "LEFT - RIGHT") : T("ABAJO - ARRIBA", "DOWN - UP"); }
    case 7: return cfg.fija ? T("SE QUEDA", "STAYS") : T("NORMAL", "NORMAL"); case 8: return cfg.dedos ? si : no; case 9: return cfg.turbo[0] ? si : no; case 10: return cfg.turbo[1] ? si : no; case 11: return cfg.autog ? si : no; case 12: return cfg.fps ? si : no; case 13: return cfg.pistola ? si : no;
    case 14: return cfg.gris == 0u ? T("VERDE", "GREEN") : cfg.gris == 1u ? T("GRIS", "GREY") : T("CREMA", "CREAM"); case 15: return cfg.seis ? T("6 BOTONES", "6 BUTTONS") : T("3 BOTONES", "3 BUTTONS");
    case 16: return cfg.region == 0u ? "AUTO" : cfg.region == 1u ? T("AMÉRICA", "AMERICA") : cfg.region == 2u ? T("JAPÓN", "JAPAN") : T("EUROPA", "EUROPE"); case 17: return mi_callar ? T("CALLADO", "SILENCED") : T("SE OYE", "HEARD"); case 19: return cfg.cambia ? T("CAMBIADOS", "SWAPPED") : T("NORMAL", "NORMAL"); default: return T("PONER", "SET");
    }
}
static void aj_da(uint32_t i, int d)
{
#define VUELTA(c, n) c = (uint8_t)((c + (n) + (uint32_t)(d + (int)(n))) % (n))
    i = aj_i(i);
    switch (i) {
    case 0: idioma = !idioma; Dat_Guarda(); break;
    case 1: VUELTA(cfg.tam, 4u); break; case 2: VUELTA(cfg.vol, 5u); break; case 3: VUELTA(cfg.salto, 5u); break;
    case 4: vuelve = P_AJUSTES; ve(P_TECLAS); return;
    case 5: VUELTA(cfg.dial, 3u); break; case 6: VUELTA(cfg.multi, 3u); break;
    case 7: cfg.fija = !cfg.fija; break; case 8: cfg.dedos = !cfg.dedos; break; case 9: cfg.turbo[0] = !cfg.turbo[0]; break; case 10: cfg.turbo[1] = !cfg.turbo[1]; break;
    case 11: cfg.autog = !cfg.autog; break; case 12: cfg.fps = !cfg.fps; break; case 13: cfg.pistola = !cfg.pistola; em_zapper = cfg.pistola && ES_NES; break;
    case 14: VUELTA(cfg.gris, 3u); GRIS(cfg.gris); break; case 15: cfg.seis = !cfg.seis; em_seis = cfg.seis; break; case 16: VUELTA(cfg.region, 4u); break; case 17: mi_callar = !mi_callar; Dat_Guarda(); break; case 19: cfg.cambia = !cfg.cambia; break;
    default: { char r[RUTA]; strcpy(r, cfg.ruta); cfg = DE; strcpy(cfg.ruta, r); To_Pon(T("Ajustes de fábrica puestos", "Factory settings restored")); break; }
    }
    Cfg_Guarda();
    mr_cambio = 1;
}
static void pinta_ajustes(void)
{
    char b[60];
    L_caja(0, 0, LW, LH, CF);
    la.total = (int)N_AJ * 40 + 4; la.alto = LH - CAB;
    for (uint32_t i = (uint32_t)(la.pos / 640); i < N_AJ; i++) {
        const int y = CAB + (int)i * 40 - la.pos / 16;
        if (y >= LH) break;
        if (foco == (int)i) { L_caja(0, y, 474, 39, 0x24303E); L_marco(0, y, 474, 39, CC); }
        L_caja(8, y + 39, 466, 1, CP2);
        U_corta(b, aj_n(aj_i(i)), 300, 1); L_txt(12, y + 10, b, 1, CT);
        U_boton(320, y + 4, 148, 32, aj_v(aj_i(i)), CC, 0, 0);
        Z_pon(0, y < CAB ? CAB : y, 474, 40, A_AJ, (int)i);
    }
    Li_Barra(&la, 476, CAB + 2, LH - CAB - 4);
    cabecera(T("Ajustes", "Settings"), 1);
}
/* ---- teclas ---- */
static int espera = -1; static uint32_t espera_ms, tec_libre;
static void tecla_t(int x, int y, uint32_t p, uint32_t c)
{
    if (p >= 40u || !TEC_N[p]) { L_txt(x, y, T("NINGUNA", "NONE"), 0, CG); return; }
    const char *const s = TEC_N[p];
    if (p == 18u || p == 19u) { for (int j = 0; j < 7; j++) L_caja(x + 8 - (p == 18u ? j : 6 - j), y + 4 + j, 2 * (p == 18u ? j : 6 - j) + 1, 1, c); return; }
    if (p == 21u) { L_linea((x + 1) * 16, (y + 12) * 16, (x + 6) * 16, (y + 3) * 16, 20, c); L_linea((x + 6) * 16, (y + 3) * 16, (x + 11) * 16, (y + 12) * 16, 20, c); L_linea((x + 1) * 16, (y + 12) * 16, (x + 11) * 16, (y + 12) * 16, 20, c); L_txt(x + 14, y, "TX", 0, c); return; }
    L_txt(x, y, s, 0, c);
}
static void pinta_teclas(void)
{
    static const uint8_t O[N_TEC] = { 0, 1, 2, 3, 4, 5, 10, 11, 6, 7, 8, 9 };
    const char *const N[N_TEC] = { T("ARRIBA", "UP"), T("ABAJO", "DOWN"), T("IZQUIERDA", "LEFT"), T("DERECHA", "RIGHT"), "A", "B", "C", XD, "Y", "Z", "START", "SELECT" };
    L_caja(0, 0, LW, LH, CF);
    cabecera(T("Teclas de la radio", "Radio keys"), 1);
    U_boton(348, 2, 126, 30, T("DE FÁBRICA", "DEFAULT"), CT, A_DEF, 0);
    for (int i = 0; i < (int)N_TEC; i++) {
        const int k = O[i], x = 6 + 158 * (i / 4), y = 42 + 48 * (i & 3);
        L_redonda(x, y, 152, 44, espera == k ? 0x1C4458 : CP2, espera == k ? 0x1C4458 : CP, foco == i || espera == k ? CC : CRA);
        L_txt(x + 8, y + 5, N[k], 0, CG);
        if (espera == k) L_txt(x + 8, y + 24, T("APRIETA UNA TECLA", "PUSH A KEY"), 0, CAM); else tecla_t(x + 8, y + 24, cfg.tecla[J_Tecla((uint32_t)k)], CT);
        Z_pon(x, y, 152, 46, A_TEC, k);
    }
    L_centro(0, LW, 246, espera >= 0 ? T("Aprieta la tecla. Con EXIT se queda sin ninguna.", "Push the key. EXIT leaves it with none.") : T("Toca un botón y aprieta la tecla que quieras. EXIT es la pausa.", "Touch a button, then push the key you want. EXIT is the pause."), 0, CG);
}
static void teclas_mira(void)                            /* espera a que se suelten todas, y coge la primera que se apriete */
{
    uint8_t f[32];
    uint32_t p = 255;
    if (espera < 0 || !ic_front(f)) return;
    for (uint32_t i = 0; i < 40u; i++) if (TEC_N[i] && f[13u + i / 8u] >> (i & 7u) & 1u) p = i;
    if (p == 255u) { tec_libre = 1; if (ahora - espera_ms > 12000u) { espera = -1; mr_cambio = 1; } return; }
    if (!tec_libre) return;
    for (uint32_t i = 0; i < N_TEC; i++) if (cfg.tecla[i] == p) cfg.tecla[i] = cfg.tecla[J_Tecla((uint32_t)espera)];      /* si era de otro, se cambian */
    cfg.tecla[J_Tecla((uint32_t)espera)] = (uint8_t)p;
    espera = -1; Cfg_Guarda(); mr_cambio = 1;
}

/* ---- lo que se hace ---- */
static void atras(void)
{
    mr_cambio = 1;
    if (pag == P_TECLAS) { espera = -1; escribe_ya(); ve(vuelve); return; }
    if (pag == P_AJUSTES) { escribe_ya(); ve(maq ? P_PAUSA : P_LISTA); return; }
    if (pag == P_PARTIDAS) { ve(P_PAUSA); return; }
    if (pag == P_PAUSA) { sigue(); return; }
    if (pag == P_LISTA) {
        if (pest) { pest = 0; lee_(); return; }
        if (!ruta[2] || !cmp(ruta, cfg.ruta)) { if (ruta[2]) { *(char *)(uintptr_t)(base(ruta) - 1) = 0; lee_(); } return; }
        *(char *)(uintptr_t)(base(ruta) - 1) = 0;
        lee_();
    }
}
static void accion(int a, int g)
{
    mr_cambio = 1;
    switch (a) {
    case A_ATRAS: atras(); break;
    case A_PEST: pest = (uint32_t)g; lee_(); break;
    case A_FILA: foco = -1; abre((uint32_t)g); break;
    case A_PUNTOS: {
        char r[RUTA];
        cual = (uint32_t)g;
        const int f = camino(r, cual) && esta(fav, N_FAV, r) >= 0;
        Me_Abre(M_FILA, 270, 68 + g * 40 - li.pos / 16 + 10, f ? T("Jugar|Quitar de favoritos|Cambiar nombre|Borrar sus partidas|!Borrar el juego", "Play|Remove from favourites|Rename|Delete its saves|!Delete the game") : T("Jugar|Añadir a favoritos|Cambiar nombre|Borrar sus partidas|!Borrar el juego", "Play|Add to favourites|Rename|Delete its saves|!Delete the game"));
        break;
    }
    case A_MENU: Me_Abre(M_LISTA, 250, 32, T("Ajustes|Teclas de la radio|Idioma / Language|Empezar en esta carpeta|Leer otra vez|Ayuda|Cerrar la app", "Settings|Radio keys|Language / Idioma|Start in this folder|Read again|Help|Close the app")); break;
    case A_PAUSA:
        switch (g) {
        case 0: sigue(); break; case 1: ve_partidas(0); break; case 2: ve_partidas(1); break;
        case 3: Di_Abre(2, T("Reiniciar", "Restart"), T("El juego empieza desde el principio.", "The game starts from the beginning."), T("CANCELAR", "CANCEL"), T("REINICIAR", "RESTART"), 0, 1); break;
        case 4: la.pos = 0; ve(P_AJUSTES); break; case 5: vuelve = P_PAUSA; ve(P_TECLAS); break; case 6: Ma_Ayuda(99); break;
        default: a_lista(); break;
        }
        break;
    case A_AJ: aj_da((uint32_t)g, 1); break;
    case A_TEC: espera = espera == g ? -1 : g; espera_ms = ahora; tec_libre = 0; break;
    case A_DEF: memcpy(cfg.tecla, DE.tecla, sizeof cfg.tecla); espera = -1; Cfg_Guarda(); break;
    case A_PART:
        if (cargar) { if (!hay[g]) { To_Pon(T("Ahí no hay nada", "Nothing there")); break; } if (J_Carga((uint32_t)g)) sigue(); else To_Pon(T("Esa partida no se puede cargar", "That save cannot be loaded")); }
        else if (hay[g]) { cual = (uint32_t)g; Di_Abre(3, T("Guardar partida", "Save the game"), T("Ahí ya hay una partida.", "There is a save there."), T("CANCELAR", "CANCEL"), T("CAMBIARLA", "REPLACE"), 0, 1); }
        else { const int ok = J_Guarda((uint32_t)g); To_Pon(ok ? T("Partida guardada", "Game saved") : T("La tarjeta no deja guardar", "The card refuses the save")); if (ok) ve(P_PAUSA); }
        break;
    default: break;
    }
}
void App_Dialogo(int id, int b)
{
    mr_cambio = 1;
    if (id == 1) { if (b < 0) { a_lista(); return; } if (b == 1 && !J_Carga(0)) To_Pon(T("Esa partida no se puede cargar", "That save cannot be loaded")); sigue(); }
    else if (id == 2) { if (b == 1) { maq->reinicia(); sigue(); } }
    else if (id == 3) { if (b == 1) { hay[cual] = 0; accion(A_PART, (int)cual); } }
    else if (id == 4) { if (b == 1) { char r[RUTA]; if (camino(r, cual)) { F_Olvida(r); if (!ic_file_delete(r)) { quita(rec, N_REC, r); quita(fav, N_FAV, r); escribe_ya(); To_Pon(T("Juego borrado", "Game deleted")); } } lee_(); } }
    else if (id == 5) { if (b == 1) { char r[RUTA]; if (camino(r, cual)) F_Olvida(r); To_Pon(T("Partidas borradas", "Saves deleted")); } }
}
void App_Menu(int id, int i)
{
    char r[RUTA];
    if (i < 0) return;
    if (id == M_LISTA) {
        if (i == 0) { la.pos = 0; ve(P_AJUSTES); } else if (i == 1) { vuelve = P_LISTA; ve(P_TECLAS); } else if (i == 2) aj_da(0, 1);
        else if (i == 3) { strcpy(cfg.ruta, ruta); Cfg_Guarda(); escribe_ya(); To_Pon(T("Hecho: EMULA empieza aquí", "Done: EMULA starts here")); }
        else if (i == 4) lee_(); else if (i == 5) Ma_Ayuda(99); else Mr_Cierra();
        return;
    }
    if (!camino(r, cual)) return;
    if (i == 0) abre(cual);
    else if (i == 1) { if (esta(fav, N_FAV, r) >= 0) quita(fav, N_FAV, r); else pon(fav, N_FAV, r); escribe_ya(); if (pest == 2u) lee_(); }
    else if (i == 2) { strncpy(nombre, base(r), sizeof nombre - 1u); Te_Abre(TE_NOMBRE, T("Nombre nuevo", "New name"), nombre, 90); }
    else if (i == 3) Di_Abre(5, T("Borrar sus partidas", "Delete its saves"), T("Se borra todo lo guardado de este juego.", "Everything saved for this game is deleted."), T("CANCELAR", "CANCEL"), T("BORRAR", "DELETE"), 0, 1);
    else Di_Abre(4, T("Borrar el juego", "Delete the game"), base(r), T("CANCELAR", "CANCEL"), T("BORRAR", "DELETE"), 0, 1);
}
void App_Texto(int id, int ok)
{
    char a[RUTA], b[RUTA], p[RUTA], q[RUTA];
    if (!ok || id != TE_NOMBRE || !nombre[0] || !camino(a, cual)) return;
    for (const char *s = nombre; *s; s++) if (strchr("\\/:*?\"<>|", *s)) { To_Pon(T("Ese nombre no vale", "That name is not valid")); return; }
    if (J_Consola(nombre) < 0) { To_Pon(T("No quites la terminación (.NES, .MD...)", "Keep the ending (.NES, .MD...)")); return; }
    strcpy(b, a);
    b[base(a) - a] = 0;
    if (strlen(b) + strlen(nombre) + 1u > RUTA) return;
    strcat(b, nombre);
    if (!strcmp(a, b)) return;
    if (ic_file_rename(a, b)) { To_Pon(T("La tarjeta no deja", "The card refuses it")); return; }
    for (uint32_t k = 0; k < 10u; k++) if (k < 5u || k == 9u) { P_Partida(p, a, k); P_Partida(q, b, k); ic_file_rename(p, q); }      /* sus partidas van con el */
    int k = esta(rec, N_REC, a); if (k >= 0) { strcpy(rec + (uint32_t)k * RUTA, b); guarda |= 2u; }
    k = esta(fav, N_FAV, a); if (k >= 0) { strcpy(fav + (uint32_t)k * RUTA, b); guarda |= 2u; }
    escribe_ya(); lee_();
}

/* ---- el armazon ---- */
int App_Empieza(void)
{
    rec = ic_alloc(N_REC * RUTA); fav = ic_alloc(N_FAV * RUTA); fotos = ic_alloc(5u * MW * MH);
    mr_colores = colores;
    if (!rec || !fav || !fotos) return 0;
    lee_cfg();
    strcpy(ruta, cfg.ruta);
    return J_Memoria();
}
void App_Abre(void) { if (pag == P_JUEGO) { pag = P_PAUSA; } mr_colores = colores; if (!maq) { pag = P_LISTA; lee_(); } }
void App_Cierra(void) { if (pag == P_JUEGO) { J_Corre(0); mr_colores = colores; pag = P_PAUSA; } J_Pila(); if (maq && cfg.autog) J_Guarda(0); escribe_ya(); }
void App_Pinta(void)
{
    switch (pag) { case P_JUEGO: J_Pinta(); break; case P_PAUSA: pinta_pausa(); break; case P_AJUSTES: pinta_ajustes(); break; case P_TECLAS: pinta_teclas(); break; case P_PARTIDAS: pinta_partidas(); break; default: pinta_lista(); break; }
}
void App_Toque(int x, int y, int ev)
{
    static int arr, de;
    int g = 0;
    if (ev == EV_BAJA) de = (int)pag; else if (de != (int)pag) return;
    if (pag == P_JUEGO) { J_Toque(x, y, ev); return; }
    Lista *const l = pag == P_LISTA ? &li : pag == P_AJUSTES ? &la : 0;
    const int y0 = pag == P_LISTA ? 68 : CAB;
    if (ev == EV_BAJA) arr = !l || y < y0;
    if (arr) { if (ev == EV_BAJA) { const int a = Z_busca(x, y, &g); if (a) accion(a, g); } return; }
    const int m = Li_Toque(l, y, ev), a = Z_busca(x, y, &g);
    if (ev == EV_LARGA && !m && a == A_FILA && !ent[ord[g]].dir) { li.cogida = li.mov = 0; arr = 1; accion(A_PUNTOS, g); return; }
    if (ev == EV_SUBE && !m && a) accion(a, g);
}
int App_Tecla(uint32_t k)
{
    if (pag == P_JUEGO) { if (k == IC_KEY_EXIT) App_Pausa(); return 1; }
    if (pag == P_TECLAS && espera >= 0) { if (k == IC_KEY_EXIT) { cfg.tecla[J_Tecla((uint32_t)espera)] = 255; espera = -1; Cfg_Guarda(); mr_cambio = 1; } return 1; }
    if (k == IC_KEY_EXIT) { if (pag == P_LISTA && !pest && !cmp(ruta, cfg.ruta)) return 0; if (pag == P_PAUSA) sigue(); else atras(); return 1; }
    const int ok = k == IC_KEY_MULTI || k == IC_KEY_MSCOPE;
    if (ok && foco >= 0) {
        const int f = foco;
        if (pag == P_LISTA) { if (f < (int)ne) abre((uint32_t)f); }
        else if (pag == P_PAUSA) accion(A_PAUSA, f);
        else if (pag == P_AJUSTES) aj_da((uint32_t)f, 1);
        else if (pag == P_PARTIDAS) accion(A_PART, f + 1);
        return 1;
    }
    if (k == IC_KEY_MENU && pag == P_LISTA) accion(A_MENU, 0);
    if (k == IC_KEY_FUNCTION && pag == P_LISTA && foco >= 0 && !ent[ord[foco]].dir) accion(A_PUNTOS, foco);
    return 1;
}
void App_Mando(int c, int d)
{
    if (pag == P_JUEGO) { J_Mando(c, d); return; }
    if (c == MA_AF) return;
    const int n = pag == P_LISTA ? (int)ne : pag == P_PAUSA ? 8 : pag == P_AJUSTES ? (int)N_AJ : pag == P_PARTIDAS ? 4 : 0;
    if (!n) return;
    if (c == MA_PBT) { if (pag == P_AJUSTES && foco >= 0) { aj_da((uint32_t)foco, d > 0 ? 1 : -1); return; } d *= 5; }
    if (foco < 0) foco = 0; else foco += d;
    if (foco < 0) foco = 0;
    if (foco >= n) foco = n - 1;
    if (pag == P_LISTA) Li_Ver(&li, foco * 40, 40);
    if (pag == P_AJUSTES) Li_Ver(&la, foco * 40, 40);
    mr_cambio = 1;
}
void App_Paso(void)
{
    if (pag == P_JUEGO) { if (!Mr_Encima()) J_Paso(); return; }
    if (pag == P_LISTA) Li_Paso(&li);
    if (pag == P_AJUSTES) Li_Paso(&la);
    if (pag == P_TECLAS) teclas_mira();
}
