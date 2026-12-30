/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - DOOM: los WAD de la tarjeta, la portada, partida nueva, pausa, partidas, ajustes y teclas. No transmite. */
#include "app.h"
#include "ayuda_txt.h"
const char App_marca[] = "doom.listo";
Cfg cfg;
static const Cfg DE = { 0x314D4F44u, 2, 4, 10, 1, 2, 0, 1, 1, 1, 1, 0, 2, { 8, 9, 3, 4, 10, 11, 23, 16, 17, 22, 21, 20 }, "" };
const char *const TEC_N[42] = { 0, 0, "VOX", "MENU", "FUNCTION", "M.SCOPE", "QUICK", "XFC", "P.AMP", "NOTCH", "NB", "NR", 0, "AUTO TUNE", "SPEECH", "MPAD", "A/B", "V/M", "\x18", "\x19", "RIT", "\x7FTX", "CLEAR", "SPLIT", 0, 0, "MULTI", "TWIN PBT",
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, "MIC DN", "MIC UP" };
static const char SET[] = "S:\\IC-7300\\DOOM\\SAVES\\DOOM.SET";
enum { P_LISTA, P_PORTADA, P_NUEVA, P_JUEGO, P_PAUSA, P_PARTIDAS, P_AJUSTES, P_TECLAS };
enum { A_ATRAS = 1, A_WAD, A_PORT, A_EP, A_NIV, A_DIF, A_PAUSA, A_PART, A_AJ, A_TEC, A_DEF, A_MENU };
static uint32_t pag, vuelve, guarda, lista_ok;
static int foco = -1;
#define N_WAD 16u
static char wad[N_WAD][40]; static uint32_t nw;
static Lista la = { .alto = LH - CAB };
static uint32_t ep = 1, niv = 1;
static Ficha *fi; static uint8_t hay[5];                 /* las cinco partidas */
static Estado es;
static int partida;                                      /* hay una en marcha, parada en la pausa */
static int corre_partida(void) { return partida; }

/* ---- lo guardado ---- */
void Cfg_Guarda(void) { guarda = 1; }
static void escribe_ya(void)
{
    if (!guarda) return;
    ic_dir_make("S:\\IC-7300\\DOOM"); ic_dir_make("S:\\IC-7300\\DOOM\\SAVES");
    ic_file_delete(SET);
    const int f = ic_file_open(SET, 1);
    if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); }
    guarda = 0;
    ic_log("doom.ajustes");
}
static void lee_cfg(void)
{
    static Cfg c;
    cfg = DE;
    const int f = ic_file_open(SET, 0);
    if (f < 0) return;
    if (ic_file_read(f, &c, sizeof c) == (int)sizeof c && c.marca == DE.marca && c.vol < 5u && c.mus < 8u && c.ef < 16u && c.brillo < 5u && c.dial < 6u && c.multi < 2u && c.dedo < 5u) { c.wad[sizeof c.wad - 1u] = 0; cfg = c; static const uint8_t V[N_TEC] = { 4, 5, 3, 6, 255, 255, 18, 19, 22, 23, 17, 20 }; if (!memcmp(c.tecla, V, sizeof V)) memcpy(cfg.tecla, DE.tecla, sizeof V); }
    ic_file_close(f);
}
/* ---- los WAD ---- */
static char mayu(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
static int igual(const char *a, const char *b) { while (*a && mayu(*a) == mayu(*b)) { a++; b++; } return mayu(*a) == mayu(*b); }
static void mira(void)
{
    static struct ic_dirent e;
    nw = 0; lista_ok = 1;
    if (ic_dir_open("S:\\IC-7300\\DOOM") < 0) { ic_dir_make("S:\\IC-7300\\DOOM"); return; }
    while (nw < N_WAD && ic_dir_read(&e) > 0) {
        const uint32_t n = (uint32_t)strlen(e.name);
        if (!e.dir && e.name[0] != '.' && n > 4u && n < sizeof wad[0] && igual(e.name + n - 4u, ".WAD")) strcpy(wad[nw++], e.name);
    }
    ic_dir_close();
    ic_log_u32("doom.wad", nw);
}
static const char *que_es(const char *n)
{
    static const char *const Q[9][2] = { { "DOOM1.WAD", "Shareware" }, { "DOOM.WAD", "Doom" }, { "DOOMU.WAD", "Ultimate Doom" }, { "DOOM2.WAD", "Doom II" }, { "TNT.WAD", "TNT: Evilution" }, { "PLUTONIA.WAD", "Plutonia" }, { "FREEDOOM1.WAD", "Freedoom 1" }, { "FREEDOOM2.WAD", "Freedoom 2" }, { "FREEDM.WAD", "FreeDM" } };
    for (int i = 0; i < 9; i++) if (igual(n, Q[i][0])) return Q[i][1];
    return "";
}

/* ---- moverse ---- */
static void de_menu(void) { Mr_Reserva(); for (uint32_t i = 0; i < 64u; i++) (void)L_color(0xFF000000u | J_64(i)); }
static void de_portada(void) { colores_j(); }
static void ve(uint32_t p)
{
    void (*const c)(void) = p == P_JUEGO ? colores_j : p == P_PORTADA ? de_portada : de_menu;
    pag = p; foco = -1; mr_cambio = 1;
    if (p != P_JUEGO && mr_colores != c) { mr_colores = c; Mr_Paleta(); }
}
static void fichas(void) { for (uint32_t k = 0; k < 5u; k++) hay[k] = (uint8_t)J_Ficha(k, &fi[k]); }
static void portada(void) { partida = 0; fichas(); ve(P_PORTADA); }
static void espera_un_poco(void) { lz = mr_fb; ly0 = 0; ly1 = LH; L_caja(120, 112, 240, 48, 0); L_marco(120, 112, 240, 48, 0xC0C0C0); L_centro(120, 240, 128, T("Cargando...", "Loading..."), 0, 0xFFFFFF); Mr_Ahora(0, LH); }
static void abre(const char *w)
{
    char n[40];
    strcpy(n, w);
    espera_un_poco();
    if (!J_Abre(n)) { ve(P_LISTA); return; }
    if (strcmp(cfg.wad, n)) { strcpy(cfg.wad, n); Cfg_Guarda(); escribe_ya(); }
    D_Estado(&es); ep = niv = 1;
    portada();
}
static void a_jugar(void) { partida = 1; escribe_ya(); ve(P_JUEGO); J_Corre(1); }
static void nueva(int dif) { espera_un_poco(); if (J_Nueva(dif, (int)ep, (int)niv)) a_jugar(); else ve(P_LISTA); }
static void carga(uint32_t k) { espera_un_poco(); if (J_Carga(k)) { D_Estado(&es); a_jugar(); } else { if (!j_abierto) ve(P_LISTA); else To_Pon(T("Esa partida no se puede cargar", "That save cannot be loaded")); mr_cambio = 1; } }
void App_Pausa(void) { J_Corre(0); if (!j_abierto) { ve(P_LISTA); return; } D_Estado(&es); ve(P_PAUSA); }
static void a_lista(void) { partida = 0; J_Cierra(); mira(); ve(P_LISTA); }
static void a_portada(void) { if (es.en_nivel && es.vivo && cfg.autog) J_Guarda(0); D_Cierra(); portada(); }

/* ---- pintar ---- */
static void cabecera(const char *t, int atras)
{
    L_caja(0, 0, LW, CAB, CP); L_caja(0, CAB - 1, LW, 1, CRA);
    if (atras) { L_linea(26 * 16, 10 * 16, 18 * 16, 17 * 16, 36, CT); L_linea(18 * 16, 17 * 16, 26 * 16, 24 * 16, 36, CT); Z_pon(0, 0, 60, CAB + 2, A_ATRAS, 0); }
    L_txt(atras ? 44 : 12, 9, t, 1, CT);
}
static void puntos_v(int x, int y) { for (int i = 0; i < 3; i++) L_caja(x, y - 6 + 5 * i, 3, 3, CG); }
static void pinta_lista(void)
{
    L_caja(0, 0, LW, LH, CF);
    cabecera("DOOM", 0);
    puntos_v(458, 17); Z_pon(420, 0, 60, 34, A_MENU, 0);
    if (!nw) {
        L_centro(0, LW, 60, T("Falta el archivo del juego", "The game file is missing"), 1, CT);
        const char *const L[5] = { T("DOOM necesita un archivo WAD. No viene con LINCE: tiene dueño.", "DOOM needs a WAD file. It does not come with LINCE: it has an owner."),
            T("1. Consigue DOOM1.WAD, la versión de prueba, que es gratis.", "1. Get DOOM1.WAD, the shareware version. It is free."), T("   También valen DOOM.WAD, DOOM2.WAD y los de Freedoom.", "   DOOM.WAD, DOOM2.WAD and the Freedoom files work too."),
            T("2. Copia el archivo en la carpeta IC-7300/DOOM.", "2. Copy the file to the IC-7300/DOOM folder."), T("3. Mete la tarjeta y toca aquí.", "3. Put the card in and touch here.") };
        for (int i = 0; i < 5; i++) L_txt(20, 100 + 22 * i, L[i], 0, i ? CT : CG);
        U_fuerte(170, 220, 140, 40, T("LEER OTRA VEZ", "READ AGAIN"), 0x2A8A50, A_WAD, 99);
        return;
    }
    for (uint32_t i = 0; i < nw && i < 6u; i++) {
        const uint32_t k = i + (foco > 5 ? (uint32_t)foco - 5u : 0u);
        const int y = 40 + 38 * (int)i;
        L_redonda(8, y, 464, 34, CP2, CP, foco == (int)k ? CC : CRA);
        L_txt(20, y + 8, wad[k], 1, CT); L_dcha(460, y + 10, que_es(wad[k]), 0, CG);
        Z_pon(8, y, 464, 38, A_WAD, (int)k);
    }
}
static const char *por_n(uint32_t i) { switch (i) { case 0: return T("SEGUIR", "RESUME"); case 1: return T("NUEVA", "NEW GAME"); case 2: return T("CARGAR", "LOAD"); case 3: return T("AJUSTES", "SETTINGS"); default: return T("MENÚ", "MENU"); } }
static void pinta_portada(void)
{
    J_Portada();
    if (!j_abierto) { ve(P_LISTA); return; }
    lz = mr_fb; ly0 = 0; ly1 = LH;
    for (uint32_t i = 0; i < 5u; i++) {
        const int x = 5 + 95 * (int)i, no = i == 0u && !hay[0];
        L_redonda(x, 228, 90, 38, 0x303030, 0x101010, foco == (int)i ? 0xFFFFFF : 0x707070);
        L_centro(x, 90, 240, por_n(i), 0, no ? 0x707070 : 0xFFFFFF);
        Z_pon(x - 2, 220, 95, 52, A_PORT, (int)i);
    }
}
static uint32_t nmapas(void) { return es.modo == 2u ? 32u : 9u; }
static void pinta_nueva(void)
{
    static const char *const E[4] = { "KNEE-DEEP", "SHORES OF HELL", "INFERNO", "THY FLESH" };
    const char *const D[5] = { T("Soy muy joven para morir", "I'm too young to die"), T("Eh, sin pasarse", "Hey, not too rough"), T("Dame caña", "Hurt me plenty"), T("Ultraviolencia", "Ultra-Violence"), T("¡Pesadilla!", "Nightmare!") };
    const char *const D2[5] = { T("MUY FÁCIL", "VERY EASY"), T("FÁCIL", "EASY"), T("NORMAL", "NORMAL"), T("DIFÍCIL", "HARD"), T("SIN PIEDAD", "NO MERCY") };
    char b[24];
    int y = 40;
    L_caja(0, 0, LW, LH, CF);
    cabecera(T("Partida nueva", "New game"), 1);
    if (es.modo != 2u) for (int i = 0; i < 4; i++) {
        const int si = D_Hay(i + 1, 1);
        if ((int)ep == i + 1) { L_redonda(6 + 118 * i, y, 114, 30, 0x2A7A9A, 0x205C76, foco == 0 ? 0xFFFFFF : CC); L_centro(6 + 118 * i, 114, y + 8, E[i], 0, 0xFFFFFF); }
        else { L_redonda(6 + 118 * i, y, 114, 30, CP2, CP, CRA); L_centro(6 + 118 * i, 114, y + 8, E[i], 0, si ? CT : 0x4A5868); }
        if (si) Z_pon(6 + 118 * i, y - 4, 116, 38, A_EP, i + 1);
    }
    else L_centro(0, LW, y + 8, que_es(cfg.wad), 0, CG);
    y = 76;
    U_boton(6, y, 60, 30, "-", CT, A_NIV, -1); U_boton(414, y, 60, 30, "+", CT, A_NIV, 1);
    P_n(P_s(b, T("NIVEL ", "LEVEL ")), niv);
    L_redonda(70, y, 340, 30, CP2, CP, foco == 1 ? CC : CRA); L_centro(70, 340, y + 7, b, 1, CAM);
    for (int i = 0; i < 5; i++) {
        y = 112 + 32 * i;
        L_redonda(6, y, 468, 28, i == 2 ? 0x24543A : CP2, i == 2 ? 0x1B3F2C : CP, foco == i + 2 ? CC : CRA);
        L_txt(20, y + 5, D[i], 1, i == 4 ? CRO : CT); L_dcha(460, y + 7, D2[i], 0, CG);
        Z_pon(6, y, 468, 32, A_DIF, i);
    }
}
static uint8_t c64(uint8_t i) { return L_color(0xFF000000u | J_64(i & 63u)); }
static void mini(int x, int y, int z, const uint8_t *m) { uint8_t c[64]; for (uint32_t i = 0; i < 64u; i++) c[i] = c64((uint8_t)i); for (int j = 0; j < MH * z; j++) for (int i = 0; i < MW * z; i++) lz[(y + j) * LW + x + i] = c[m[j / z * MW + i / z] & 63u]; }
static char *nivel_t(char *b, const Ficha *q) { if (q->comercial) return P_n(P_s(b, T("NIVEL ", "LEVEL ")), q->mapa); char *p = P_s(b, "E"); p = P_n(p, q->ep); return P_n(P_s(p, "M"), q->mapa); }
static char *tiempo_t(char *b, uint32_t s) { b = P_n(b, s / 60u); b = P_s(b, ":"); return P_n2(b, s % 60u); }
static void pinta_pausa(void)
{
    char b[70], *p;
    L_caja(0, 0, LW, LH, CF);
    cabecera(T("Pausa", "Paused"), 0);
    if (es.en_nivel) { U_corta(b, D_Nombre(), 330, 0); L_dcha(468, 11, b, 0, CG); }
    L_marco(11, 47, MW * 3 - 22, MH * 3 + 2, CRA);
    uint8_t c[64];
    for (uint32_t i = 0; i < 64u; i++) c[i] = c64((uint8_t)i);
    for (int j = 0; j < MH * 3; j++) for (int i = 0; i < 192; i++) lz[(48 + j) * LW + 12 + i] = c[j_foto->mini[j / 3 * MW + i * MW / 192] & 63u];
    p = P_s(b, T("TIEMPO ", "TIME ")); tiempo_t(p, (uint32_t)es.tics); L_txt(12, 180, b, 0, CG);
    p = P_s(b, T("SALUD ", "HEALTH ")); P_n(p, es.vida < 0 ? 0u : (uint32_t)es.vida); L_dcha(204, 180, b, 0, CG);
    const char *const N[8] = { T("SEGUIR", "CONTINUE"), T("GUARDAR", "SAVE"), T("CARGAR", "LOAD"), T("AJUSTES", "SETTINGS"), T("TECLAS", "KEYS"), T("AYUDA", "HELP"), T("PORTADA", "TITLE PAGE"), T("CERRAR", "CLOSE") };
    for (int i = 0; i < 8; i++) {
        const int x = 220 + 128 * (i & 1), y = 46 + 54 * (i >> 1), no = i == 1 && !(es.en_nivel && es.vivo);
        if (!i) U_fuerte(x, y, 122, 48, N[i], 0x2A8A50, A_PAUSA, i); else U_boton(x, y, 122, 48, N[i], no ? CRA : CT, A_PAUSA, i);
        if (foco == i) L_marco(x - 2, y - 2, 126, 52, CC);
    }
    if (Son_Aviso()[0]) L_txt(12, 210, Son_Aviso(), 0, CAM);
}
static uint32_t cargar;
static void ve_partidas(uint32_t c) { cargar = c; vuelve = pag; fichas(); ve(P_PARTIDAS); }
static void pinta_partidas(void)
{
    char b[24], *p;
    L_caja(0, 0, LW, LH, CF);
    cabecera(cargar ? T("Cargar partida", "Load a game") : T("Guardar partida", "Save the game"), 1);
    for (int i = 0; i < 4; i++) {
        const int x = 8 + 234 * (i & 1), y = 42 + 114 * (i >> 1);
        const Ficha *const q = &fi[i + 1];
        L_redonda(x, y, 230, 108, CP2, CP, foco == i ? CC : CRA);
        if (hay[i + 1]) {
            mini(x + 6, y + 14, 2, q->mini);
            nivel_t(b, q); L_centro(x + 152, 76, y + 22, b, 0, CT);
            tiempo_t(b, q->seg); L_centro(x + 152, 76, y + 46, b, 0, CG);
            p = P_n(b, q->vida); P_s(p, " %"); L_centro(x + 152, 76, y + 70, b, 0, CG);
        } else { P_n(P_s(b, T("PARTIDA ", "SLOT ")), (uint32_t)i + 1u); L_centro(x, 230, y + 34, b, 0, CT); L_centro(x, 230, y + 56, T("VACÍA", "EMPTY"), 0, CG); }
        Z_pon(x, y, 230, 108, A_PART, i + 1);
    }
}
/* ---- ajustes ---- */
#define N_AJ 19u
static const char *aj_n(uint32_t i)
{
    switch (i) {
    case 0: return T("Idioma / Language", "Language / Idioma"); case 1: return T("Volumen", "Volume"); case 2: return T("Música", "Music"); case 3: return T("Efectos de sonido", "Sound effects"); case 4: return T("Brillo", "Brightness");
    case 5: return T("Teclas de la radio", "Radio keys"); case 6: return T("DIAL: velocidad de giro", "DIAL: turning speed"); case 7: return T("Mando MULTI", "MULTI knob"); case 8: return T("Correr siempre", "Always run");
    case 9: return T("Mandos en la pantalla", "Controls on the screen"); case 10: return T("Palanca de la pantalla", "Touch stick"); case 11: return T("Palanca: disparo automático", "Touch stick: automatic fire");
    case 12: return T("Guardar al salir", "Save when you leave"); case 13: return T("Ver cuadros por segundo", "Show frames per second");
    case 14: return T("Truco: invulnerable", "Cheat: invulnerable"); case 15: return T("Truco: armas y llaves", "Cheat: weapons and keys"); case 16: return T("Truco: mapa completo", "Cheat: full map"); case 17: return T("Sonido de la radio", "Radio sound"); default: return T("Ajustes de fábrica", "Factory settings");
    }
}
static const char *aj_v(uint32_t i)
{
    static char b[2][8]; static int k;
    const char *const si = T("SÍ", "YES"), *const no = "NO";
    k ^= 1;
    switch (i) {
    case 0: return T("ESPAÑOL", "ENGLISH"); case 1: if (!cfg.vol) return T("SIN SONIDO", "MUTE"); P_n(b[k], cfg.vol); return b[k]; case 2: if (!cfg.mus) return no; P_n(b[k], cfg.mus); return b[k]; case 3: if (!cfg.ef) return no; P_n(b[k], cfg.ef / 2u); return b[k];
    case 4: P_n(b[k], cfg.brillo); return b[k]; case 5: return T("CAMBIAR", "CHANGE"); case 6: if (!cfg.dial) return no; P_n(b[k], cfg.dial); return b[k]; case 7: return cfg.multi ? T("GIRA", "TURNS") : T("ARMA", "WEAPON");
    case 8: return cfg.corre ? si : no; case 9: return cfg.toque ? si : no; case 10: return cfg.dedo == 4u ? T("DE LADO", "SIDESTEP") : cfg.dedo < 2u ? T("GIRA DESPACIO", "TURNS SLOW") : cfg.dedo == 2u ? T("GIRA", "TURNS") : T("GIRA DEPRISA", "TURNS FAST"); case 11: return cfg.sola ? si : no; case 12: return cfg.autog ? si : no; case 13: return cfg.fps ? si : no;
    case 17: return mi_callar ? T("CALLADO", "SILENCED") : T("SE OYE", "HEARD"); default: return T("PONER", "SET");
    }
}
static void aj_da(uint32_t i, int d)
{
#define VUELTA(c, n) c = (uint8_t)((c + (n) + (uint32_t)(d + (int)(n))) % (n))
    switch (i) {
    case 0: idioma = !idioma; Dat_Guarda(); J_Idioma(); break;
    case 1: VUELTA(cfg.vol, 5u); break; case 2: VUELTA(cfg.mus, 8u); break; case 3: cfg.ef = (uint8_t)(((cfg.ef / 2u) + 8u + (uint32_t)(d + 8)) % 8u * 2u); break; case 4: VUELTA(cfg.brillo, 5u); break;
    case 5: vuelve = P_AJUSTES; ve(P_TECLAS); return;
    case 6: VUELTA(cfg.dial, 6u); break; case 7: cfg.multi = !cfg.multi; break; case 8: cfg.corre = !cfg.corre; break; case 9: cfg.toque = !cfg.toque; break;
    case 10: cfg.dedo = (uint8_t)(cfg.dedo < 1u ? 1u : cfg.dedo); cfg.dedo = (uint8_t)(1u + (cfg.dedo - 1u + 4u + (uint32_t)(d + 4)) % 4u); break;
    case 11: cfg.sola = !cfg.sola; break; case 12: cfg.autog = !cfg.autog; break; case 13: cfg.fps = !cfg.fps; break;
    case 14: case 15: case 16: if (!j_abierto || !es.en_nivel || !es.vivo) To_Pon(T("Solo con una partida en marcha", "Only during a game")); else { D_Truco((int)i - 14); To_Pon(T("Hecho", "Done")); } return;
    case 17: mi_callar = !mi_callar; Dat_Guarda(); break;
    default: { char w[40]; strcpy(w, cfg.wad); cfg = DE; strcpy(cfg.wad, w); To_Pon(T("Ajustes de fábrica puestos", "Factory settings restored")); break; }
    }
    J_Ajusta(); Cfg_Guarda(); mr_cambio = 1;
}
static void pinta_ajustes(void)
{
    char b[60];
    L_caja(0, 0, LW, LH, CF);
    la.total = (int)N_AJ * 40 + 4;
    for (uint32_t i = (uint32_t)(la.pos / 640); i < N_AJ; i++) {
        const int y = CAB + (int)i * 40 - la.pos / 16;
        if (y >= LH) break;
        if (foco == (int)i) { L_caja(0, y, 474, 39, 0x24303E); L_marco(0, y, 474, 39, CC); }
        L_caja(8, y + 39, 466, 1, CP2);
        U_corta(b, aj_n(i), 300, 1); L_txt(12, y + 10, b, 1, CT);
        U_boton(320, y + 4, 148, 32, aj_v(i), CC, 0, 0);
        Z_pon(0, y < CAB ? CAB : y, 474, 40, A_AJ, (int)i);
    }
    Li_Barra(&la, 476, CAB + 2, LH - CAB - 4);
    cabecera(T("Ajustes", "Settings"), 1);
}
/* ---- teclas ---- */
static int espera = -1; static uint32_t espera_ms, tec_libre;
static void tecla_t(int x, int y, uint32_t p, uint32_t c)
{
    if (p >= 42u || !TEC_N[p]) { L_txt(x, y, T("NINGUNA", "NONE"), 0, CG); return; }
    if (p == 18u || p == 19u) { for (int j = 0; j < 7; j++) L_caja(x + 8 - (p == 18u ? j : 6 - j), y + 4 + j, 2 * (p == 18u ? j : 6 - j) + 1, 1, c); return; }
    if (p == 21u) { L_linea((x + 1) * 16, (y + 12) * 16, (x + 6) * 16, (y + 3) * 16, 20, c); L_linea((x + 6) * 16, (y + 3) * 16, (x + 11) * 16, (y + 12) * 16, 20, c); L_linea((x + 1) * 16, (y + 12) * 16, (x + 11) * 16, (y + 12) * 16, 20, c); L_txt(x + 14, y, "TX", 0, c); return; }
    L_txt(x, y, TEC_N[p], 0, c);
}
static void pinta_teclas(void)
{
    const char *const N[N_TEC] = { T("ADELANTE", "FORWARD"), T("ATRÁS", "BACK"), T("PASO A LA IZQ.", "STEP LEFT"), T("PASO A LA DER.", "STEP RIGHT"), T("GIRAR A LA IZQ.", "TURN LEFT"), T("GIRAR A LA DER.", "TURN RIGHT"),
        T("DISPARAR", "FIRE"), T("USAR / ABRIR", "USE / OPEN"), T("ARMA SIGUIENTE", "NEXT WEAPON"), T("ARMA ANTERIOR", "LAST WEAPON"), T("MAPA", "MAP"), T("CORRER / ANDAR", "RUN / WALK") };
    L_caja(0, 0, LW, LH, CF);
    cabecera(T("Teclas de la radio", "Radio keys"), 1);
    U_boton(348, 2, 126, 30, T("DE FÁBRICA", "DEFAULT"), CT, A_DEF, 0);
    for (int i = 0; i < (int)N_TEC; i++) {
        const int x = 6 + 158 * (i / 4), y = 42 + 48 * (i & 3);
        L_redonda(x, y, 152, 44, espera == i ? 0x1C4458 : CP2, espera == i ? 0x1C4458 : CP, foco == i || espera == i ? CC : CRA);
        L_txt(x + 8, y + 5, N[i], 0, CG);
        if (espera == i) L_txt(x + 8, y + 24, T("APRIETA UNA TECLA", "PUSH A KEY"), 0, CAM); else tecla_t(x + 8, y + 24, cfg.tecla[i], CT);
        Z_pon(x, y, 152, 46, A_TEC, i);
    }
    L_centro(0, LW, 246, espera >= 0 ? T("Aprieta la tecla. Con EXIT se queda sin ninguna.", "Push the key. EXIT leaves it with none.") : T("Toca un cuadro y aprieta la tecla que quieras. EXIT es la pausa.", "Touch a box, then push the key you want. EXIT is the pause."), 0, CG);
}
static void teclas_mira(void)                            /* espera a que se suelten todas, y coge la primera que se apriete */
{
    uint8_t f[32];
    uint32_t p = 255;
    if (espera < 0 || !ic_front(f)) return;
    for (uint32_t i = 0; i < 42u; i++) if (TEC_N[i] && f[13u + i / 8u] >> (i & 7u) & 1u) p = i;
    if (p == 255u) { tec_libre = 1; if (ahora - espera_ms > 12000u) { espera = -1; mr_cambio = 1; } return; }
    if (!tec_libre) return;
    for (uint32_t i = 0; i < N_TEC; i++) if (cfg.tecla[i] == p) cfg.tecla[i] = cfg.tecla[espera];      /* si era de otro, se cambian */
    cfg.tecla[espera] = (uint8_t)p;
    espera = -1; Cfg_Guarda(); mr_cambio = 1;
}

/* ---- lo que se hace ---- */
static void menu(void) { if (pag == P_LISTA) Me_Abre(1, 250, 32, T("Leer otra vez|Idioma / Language|Ayuda|Cerrar la app", "Read again|Language / Idioma|Help|Close the app")); else Me_Abre(2, 270, 70, T("Teclas de la radio|Idioma / Language|Ayuda|Otro WAD|Cerrar la app", "Radio keys|Language / Idioma|Help|Other WAD|Close the app")); }
static void atras(void)
{
    mr_cambio = 1;
    if (pag == P_TECLAS) { espera = -1; escribe_ya(); ve(vuelve == P_AJUSTES ? (uint32_t)P_AJUSTES : vuelve); return; }
    if (pag == P_AJUSTES) { escribe_ya(); if (!j_abierto) ve(P_LISTA); else if (corre_partida()) ve(P_PAUSA); else portada(); return; }
    if (pag == P_PARTIDAS) { if (vuelve == P_PORTADA) portada(); else ve(P_PAUSA); return; }
    if (pag == P_NUEVA) { portada(); return; }
    if (pag == P_PAUSA) a_jugar();
}
static void accion(int a, int g)
{
    mr_cambio = 1;
    switch (a) {
    case A_ATRAS: atras(); break;
    case A_MENU: menu(); break;
    case A_WAD: if (g == 99) mira(); else if (g < (int)nw) abre(wad[g]); break;
    case A_PORT:
        if (g == 0) { if (hay[0]) carga(0); else To_Pon(T("Aún no hay ninguna partida a medias", "There is no game to resume yet")); }
        else if (g == 1) ve(P_NUEVA); else if (g == 2) ve_partidas(1); else if (g == 3) { la.pos = 0; ve(P_AJUSTES); } else menu();
        break;
    case A_EP: ep = (uint32_t)g; break;
    case A_NIV: { const uint32_t n = nmapas(); uint32_t k = niv; do k = (k + n - 1u + (uint32_t)(g + (int)n)) % n + 1u; while (k != niv && !D_Hay((int)ep, (int)k)); niv = k; break; }
    case A_DIF: nueva(g); break;
    case A_PAUSA:
        switch (g) {
        case 0: a_jugar(); break;
        case 1: if (es.en_nivel && es.vivo) ve_partidas(0); else To_Pon(T("Ahora no se puede guardar", "You cannot save now")); break;
        case 2: ve_partidas(1); break; case 3: la.pos = 0; ve(P_AJUSTES); break; case 4: vuelve = P_PAUSA; ve(P_TECLAS); break; case 5: Ma_Ayuda(99); break;
        case 6: if (cfg.autog || !es.en_nivel || !es.vivo) a_portada(); else Di_Abre(1, T("Ir a la portada", "Go to the title page"), T("Se pierde lo que no hayas guardado.", "You lose what you have not saved."), T("CANCELAR", "CANCEL"), T("IR", "GO"), 0, 1); break;
        default: Mr_Cierra(); break;
        }
        break;
    case A_AJ: aj_da((uint32_t)g, 1); break;
    case A_TEC: espera = espera == g ? -1 : g; espera_ms = ahora; tec_libre = 0; break;
    case A_DEF: memcpy(cfg.tecla, DE.tecla, sizeof cfg.tecla); espera = -1; Cfg_Guarda(); break;
    case A_PART:
        if (cargar) { if (!hay[g]) To_Pon(T("Ahí no hay nada", "Nothing there")); else carga((uint32_t)g); }
        else if (hay[g]) { espera_ms = (uint32_t)g; Di_Abre(2, T("Guardar partida", "Save the game"), T("Ahí ya hay una partida.", "There is a save there."), T("CANCELAR", "CANCEL"), T("CAMBIARLA", "REPLACE"), 0, 1); }
        else { espera_un_poco(); const int ok = J_Guarda((uint32_t)g); To_Pon(ok ? T("Partida guardada", "Game saved") : T("La tarjeta no deja guardar", "The card refuses the save")); if (ok) ve(P_PAUSA); }
        break;
    default: break;
    }
}
void App_Dialogo(int id, int b)
{
    mr_cambio = 1;
    if (id == 1 && b == 1) a_portada();
    if (id == 2 && b == 1) { hay[espera_ms] = 0; accion(A_PART, (int)espera_ms); }
}
void App_Menu(int id, int i)
{
    if (i < 0) return;
    if (id == 1) { if (i == 0) mira(); else if (i == 1) aj_da(0, 1); else if (i == 2) Ma_Ayuda(99); else Mr_Cierra(); }
    else if (i == 0) { vuelve = P_PORTADA; ve(P_TECLAS); } else if (i == 1) aj_da(0, 1); else if (i == 2) Ma_Ayuda(99); else if (i == 3) a_lista(); else Mr_Cierra();
    mr_cambio = 1;
}
void App_Texto(int id, int ok) { (void)id; (void)ok; }

/* ---- el armazon ---- */
int App_Empieza(void)
{
    mr_colores = de_menu;
    if (!J_Memoria() ) return 0;
    fi = (Ficha *)(void *)d_fundido;                     /* parado, el fundido no se usa */
    lee_cfg();
    return 1;
}
void App_Abre(void)
{
    if (j_abierto) { mr_colores = pag == P_PORTADA ? de_portada : de_menu; return; }
    mr_colores = de_menu; pag = P_LISTA;
    mira();
    for (uint32_t i = 0; i < nw; i++) if (igual(wad[i], cfg.wad) || nw == 1u) { lista_ok = 2u + i; break; }      /* el de la ultima vez, o el unico: directo a la portada */
}
void App_Cierra(void)
{
    if (pag == P_JUEGO) { J_Corre(0); D_Estado(&es); mr_colores = de_menu; pag = j_abierto ? P_PAUSA : P_LISTA; }
    if (j_abierto && corre_partida() && es.en_nivel && es.vivo && cfg.autog) J_Guarda(0);
    escribe_ya();
}
void App_Pinta(void)
{
    if (pag == P_JUEGO && !j_abierto) { ve(P_LISTA); return; }
    switch (pag) { case P_JUEGO: J_Pinta(); break; case P_PORTADA: pinta_portada(); break; case P_NUEVA: pinta_nueva(); break; case P_PAUSA: pinta_pausa(); break; case P_PARTIDAS: pinta_partidas(); break; case P_AJUSTES: pinta_ajustes(); break; case P_TECLAS: pinta_teclas(); break; default: pinta_lista(); break; }
}
void App_Toque(int x, int y, int ev)
{
    static int arr, de;
    int g = 0;
    if (ev == EV_BAJA) de = (int)pag; else if (de != (int)pag) return;
    if (pag == P_JUEGO) { J_Toque(x, y, ev); return; }
    Lista *const l = pag == P_AJUSTES ? &la : 0;
    if (ev == EV_BAJA) arr = !l || y < CAB;
    if (arr) { if (ev == EV_BAJA) { const int a = Z_busca(x, y, &g); if (a) accion(a, g); } return; }
    const int m = Li_Toque(l, y, ev), a = Z_busca(x, y, &g);
    if (ev == EV_SUBE && !m && a) accion(a, g);
}
int App_Tecla(uint32_t k)
{
    if (pag == P_JUEGO) { if (k == IC_KEY_EXIT) App_Pausa(); return 1; }
    if (pag == P_TECLAS && espera >= 0) { if (k == IC_KEY_EXIT) { cfg.tecla[espera] = 255; espera = -1; Cfg_Guarda(); mr_cambio = 1; } return 1; }
    if (k == IC_KEY_EXIT) { if (pag == P_LISTA || pag == P_PORTADA) return 0; atras(); return 1; }
    if ((k == IC_KEY_MULTI || k == IC_KEY_MSCOPE) && foco < 0) { App_Mando(MA_MULTI, 1); return 1; }      /* el primer toque ensena cual esta elegido */
    if ((k == IC_KEY_MULTI || k == IC_KEY_MSCOPE) && foco >= 0) {
        const int f = foco;
        if (pag == P_LISTA) accion(A_WAD, f); else if (pag == P_PORTADA) accion(A_PORT, f); else if (pag == P_PAUSA) accion(A_PAUSA, f); else if (pag == P_AJUSTES) aj_da((uint32_t)f, 1); else if (pag == P_PARTIDAS) accion(A_PART, f + 1);
        else if (pag == P_NUEVA) { if (f == 0) { do ep = ep % 4u + 1u; while (!D_Hay((int)ep, 1)); mr_cambio = 1; } else if (f == 1) accion(A_NIV, 1); else accion(A_DIF, f - 2); }
        return 1;
    }
    if (k == IC_KEY_MENU && (pag == P_LISTA || pag == P_PORTADA)) menu();
    return 1;
}
void App_Mando(int c, int d)
{
    if (pag == P_JUEGO) { J_Mando(c, d); return; }
    if (c == MA_AF) return;
    const int n = pag == P_LISTA ? (int)nw : pag == P_PORTADA ? 5 : pag == P_NUEVA ? 7 : pag == P_PAUSA ? 8 : pag == P_AJUSTES ? (int)N_AJ : pag == P_PARTIDAS ? 4 : 0, a0 = pag == P_NUEVA && es.modo == 2u;
    if (!n) return;
    if (c == MA_PBT) {
        if (pag == P_AJUSTES && foco >= 0) aj_da((uint32_t)foco, d > 0 ? 1 : -1);
        if (pag == P_NUEVA) accion(A_NIV, d > 0 ? 1 : -1);
        if (pag == P_AJUSTES || pag == P_NUEVA) return;
    }
    if (foco < 0) foco = pag == P_NUEVA ? 4 : pag == P_PORTADA && !hay[0]; else foco += d;
    if (foco < a0) foco = a0;
    if (foco >= n) foco = n - 1;
    if (pag == P_AJUSTES) Li_Ver(&la, foco * 40, 40);
    mr_cambio = 1;
}
void App_Paso(void)
{
    if (lista_ok >= 2u && !mr_cambio) { const uint32_t i = lista_ok - 2u; lista_ok = 1; if (pag == P_LISTA && !j_abierto) abre(wad[i]); return; }
    if (pag == P_JUEGO) { if (!Mr_Encima()) J_Paso(); if (!j_abierto) { son_on = 0; mira(); ve(P_LISTA); } return; }
    if (pag == P_AJUSTES) Li_Paso(&la);
    if (pag == P_TECLAS) teclas_mira();
}
