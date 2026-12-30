/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - CARRERAS: menus, lo que sale encima del juego, el volante (dedo, teclas o DIAL) y los ajustes. No transmite. */
#include "app.h"
#include "ayuda_txt.h"
const char App_marca[] = "coches.listo";
Cfg cfg;
static const Cfg DE = { 0x31434152u, 2, 5, 6, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0, { 0 } };
static const char SET[] = "C:\\IC-705\\RACING.SET";
enum { P_MENU, P_ETAPA, P_JUEGO, P_PAUSA, P_AJ, P_FALTA };
enum { A_NADA, A_MENU, A_ATRAS, A_ET, A_PA, A_AJ };
static uint32_t pag, vuelve, hilo_listo;
static int foco = -1;
static volatile int dedo_x = -1, dedo_y;
static int volante; static uint32_t volante_ms;          /* el DIAL */
static volatile int marcha_p;
static uint32_t ult, fundido, cuadros, fps, fps_ms;      /* fundido: 0 no; si no, 1 a 32 */
static Lista la = { .alto = LH - 34 };

char *P_tiempo(char *b, uint32_t ms) { b = P_n(b, ms / 60000u); *b++ = ':'; b = P_n2(b, ms / 1000u % 60u); *b++ = '.'; return P_n2(b, ms / 10u % 100u); }
static void guarda(void) { ic_file_delete(SET); const int f = ic_file_open(SET, 1); if (f >= 0) { ic_file_write(f, &cfg, sizeof cfg); ic_file_close(f); } }
static void aplica(void) { son_vol = cfg.vol; mu_vol = cfg.mus; ef_vol = cfg.ef; }
static void ve(uint32_t p) { pag = p; foco = -1; mr_cambio = 1; }
static void colores(void) { (void)L_color(0xFF000000u); static const uint32_t K[7] = { CT, CG, CC, CAM, CRO, CV, CF }; for (int i = 0; i < 7; i++) (void)L_color(0xFF000000u | K[i]); }
static void paleta_menu(void) { mr_colores = colores; Mr_Paleta(); }
static void calla_coche(void) { mo_rpm = mo_chirria = mo_tierra = mo_viento = 0; }
static void suena(int k) { Mu_Pon(k); son_on = 1; }
static int cancion(void) { return cfg.cancion == 5u ? -1 : cfg.cancion ? (int)cfg.cancion - 1 : (int)((jg.etapa * 3u + (jg.etapa == 4u ? 1u : 0u)) % N_MUS); }
/* detras de los menus, un paseo por la costa, sin nadie */
static void escena(uint32_t e) { if (G_Etapa(e)) { memset(&jg, 0, sizeof jg); jg.etapa = e; jg.tramo_n = 1; C_Pista(e, 0); n_co = 0; jg.z = 60 * MT; } }
static void a_menu(void) { calla_coche(); G_Etapa(0); escena(0); Mu_Pon(0); paleta_menu(); G_Paleta(0); ve(P_MENU); }
static void empieza(void) { paleta_menu(); G_Paleta(16); fundido = 1; ult = ahora; volante = 0; dedo_x = -1; suena(cancion()); ve(P_JUEGO); }
static void carga_y(uint32_t e, int modo)
{
    H_txt(240, 200, T("CARGANDO", "LOADING"), 1, CT, 1); Mr_Ahora(0, LH);
    if (!G_Etapa(e)) { ve(P_FALTA); return; }
    if (modo) C_Carrera(e); else C_Viaje();
    empieza();
}
/* ---- piezas de menu, encima de la imagen ---- */
static void boton(int x, int y, int w, int h, const char *t, uint32_t c, int a, int g, int puesto)
{
    G_Oscurece(x, y, w, h); G_Oscurece(x, y, w, h);
    if (puesto) { L_caja(x, y, w, 2, CC); L_caja(x, y + h - 2, w, 2, CC); L_caja(x, y, 2, h, CC); L_caja(x + w - 2, y, 2, h, CC); } else L_caja(x, y, 3, h, c);
    H_txt(x + w / 2, y + (h - L_alto(1)) / 2, t, 1, CT, 1);
    if (a) Z_pon(x, y, w, h, a, g);
}
static void titulo(const char *t) { G_Oscurece(0, 0, LW, 32); H_txt(44, 7, t, 1, CT, 0); H_txt(16, 7, "<", 1, CT, 0); Z_pon(0, 0, 90, 36, A_ATRAS, 0); }
static void fondo(void) { C_Pinta(); }
static void pinta_menu(void)
{
    char b[40];
    fondo();
    G_Oscurece(0, 14, LW, 46);
    L_cursiva = 4; H_txt(240, 18, T("CARRERAS", "RACING"), 1, CAM, 1); L_cursiva = 0;
    H_txt(240, 40, T("El DIAL es el volante", "The DIAL is the wheel"), 0, CT, 1);
    const char *const N[6] = { T("VIAJE", "TRIP"), T("CARRERA", "RACE"), T("AJUSTES", "SETTINGS"), T("AYUDA", "HELP"), "Idioma / Language", T("CERRAR", "CLOSE") };
    static const uint32_t K[6] = { CV, CV, CC, CC, CC, CRO };
    for (int i = 0; i < 6; i++) boton(30 + 216 * (i & 1), 72 + 44 * (i >> 1), 204, 38, N[i], K[i], A_MENU, i, foco == i);
    P_n(P_s(b, T("RÉCORD DEL VIAJE  ", "BEST TRIP  ")), (uint32_t)cfg.rec_viaje);
    if (cfg.rec_viaje) H_txt(240, 208, b, 0, CAM, 1);
    if (Son_Aviso()[0]) H_txt(240, 254, Son_Aviso(), 0, CAM, 1);
}
static void pinta_etapa(void)
{
    char b[24];
    fondo();
    titulo(T("Elige el circuito: tres vueltas", "Choose the track: three laps"));
    for (int i = 0; i < 6; i++) {
        const int x = 14 + 230 * (i & 1), y = 44 + 74 * (i >> 1);
        boton(x, y, 222, 64, "", CV, A_ET, i, foco == i);
        H_txt(x + 16, y + 10, T(ET_N[i][0], ET_N[i][1]), 1, CT, 0);
        if (cfg.rec_vuelta[i]) { char *p = P_s(b, T("MEJOR VUELTA  ", "BEST LAP  ")); P_tiempo(p, cfg.rec_vuelta[i]); } else P_s(b, T("SIN TIEMPO", "NO TIME YET"));
        H_txt(x + 16, y + 38, b, 0, cfg.rec_vuelta[i] ? CAM : CG, 0);
    }
}
static void pinta_pausa(void)
{
    fondo();
    G_Oscurece(0, 0, LW, 40); H_txt(240, 11, T("PAUSA", "PAUSE"), 1, CAM, 1);
    const char *const N[5] = { T("SEGUIR", "CONTINUE"), T("EMPEZAR DE NUEVO", "START AGAIN"), T("AJUSTES", "SETTINGS"), T("AYUDA", "HELP"), T("SALIR AL MENÚ", "QUIT TO MENU") };
    for (int i = 0; i < 5; i++) boton(130, 50 + 42 * i, 220, 36, N[i], i == 4 ? CRO : i ? CC : CV, A_PA, i, foco == i);
}
#define N_AJ 15
static const char *aj_n(int i)
{
    switch (i) {
    case 0: return T("Idioma / Language", "Language / Idioma"); case 1: return T("Volumen general", "Main volume"); case 2: return T("Volumen de la música", "Music volume"); case 3: return T("Volumen de los efectos", "Sound effects volume"); case 4: return T("Música", "Music");
    case 5: return T("Dificultad", "Difficulty"); case 6: return T("Gas", "Throttle"); case 7: return T("Marchas", "Gears"); case 8: return T("Volante en la pantalla", "Steering on the screen"); case 9: return T("Volante con el DIAL", "Steering with the DIAL"); case 10: return T("Velocidad en", "Speed in"); case 11: return T("Color del coche", "Car colour"); case 12: return T("Sentido del DIAL", "DIAL direction"); case 13: return T("Sonido de la radio", "Radio sound"); default: return T("Borrar los récords", "Delete the records");
    }
}
static const char *aj_v(int i)
{
    static char b[8];
    const uint32_t n = i == 1 ? cfg.vol : i == 2 ? cfg.mus : cfg.ef;
    switch (i) {
    case 0: return T("ESPAÑOL", "ENGLISH"); case 1: case 2: case 3: if (!n) return T("SIN SONIDO", "MUTE"); P_n(b, n); return b;
    case 4: return !cfg.cancion ? T("LA DE CADA ETAPA", "ONE PER STAGE") : cfg.cancion == 5u ? T("NINGUNA", "NONE") : T(MU_N[cfg.cancion - 1u][0], MU_N[cfg.cancion - 1u][1]);
    case 5: return cfg.dif == 0u ? T("FÁCIL", "EASY") : cfg.dif == 1u ? T("NORMAL", "NORMAL") : T("DIFÍCIL", "HARD"); case 6: return cfg.gas_auto ? T("AUTOMÁTICO", "AUTOMATIC") : T("CON A/B", "WITH A/B"); case 7: return cfg.mar_auto ? T("AUTOMÁTICAS", "AUTOMATIC") : T("A MANO", "BY HAND");
    case 8: return cfg.toque ? T("ARRASTRAR", "DRAG") : T("TOCAR LOS LADOS", "TOUCH THE SIDES"); case 9: return cfg.dial == 0u ? T("SUAVE", "GENTLE") : cfg.dial == 1u ? T("NORMAL", "NORMAL") : T("RÁPIDO", "FAST"); case 10: return cfg.millas ? "MPH" : "KM/H";
    case 11: { static const char *const C_[6][2] = { { "ROJO", "RED" }, { "AZUL", "BLUE" }, { "AMARILLO", "YELLOW" }, { "VERDE", "GREEN" }, { "BLANCO", "WHITE" }, { "NARANJA", "ORANGE" } }; return T(C_[cfg.color][0], C_[cfg.color][1]); } case 12: return cfg.reves ? T("AL REVÉS", "REVERSED") : T("NORMAL", "NORMAL"); case 13: return mi_callar ? T("CALLADO", "SILENCED") : T("SE OYE", "HEARD"); default: return T("BORRAR", "DELETE");
    }
}
static void aj_da(int i, int d)
{
#define VU(c, n) c = (uint8_t)((c + (n) + (uint32_t)(d + (int)(n))) % (n))
    switch (i) {
    case 0: idioma = !idioma; Dat_Guarda(); break; case 1: VU(cfg.vol, 5u); break; case 2: VU(cfg.mus, 9u); break; case 3: VU(cfg.ef, 9u); aplica(); Mu_Efecto(3); break; case 4: VU(cfg.cancion, 6u); Mu_Pon(cancion()); break;
    case 5: VU(cfg.dif, 3u); break; case 6: cfg.gas_auto = !cfg.gas_auto; break; case 7: cfg.mar_auto = !cfg.mar_auto; break; case 8: cfg.toque = !cfg.toque; break; case 9: VU(cfg.dial, 3u); break; case 10: cfg.millas = !cfg.millas; break; case 11: VU(cfg.color, 6u); break; case 12: cfg.reves = !cfg.reves; break;
    case 13: mi_callar = !mi_callar; Dat_Guarda(); break;
    default: Di_Abre(1, T("Borrar los récords", "Delete the records"), T("El del viaje y los de cada circuito.", "The trip and every track."), T("CANCELAR", "CANCEL"), T("BORRAR", "DELETE"), 0, 1); return;
    }
    aplica(); mr_cambio = 1;
}
static void pinta_aj(void)
{
    fondo(); G_Oscurece(0, 0, LW, LH);
    mr_techo = 33;
    la.total = N_AJ * 40 + 4;
    for (int i = la.pos / 640; i < N_AJ; i++) {
        const int y = 34 + i * 40 - la.pos / 16;
        if (y >= LH) break;
        if (foco == i) G_Oscurece(0, y, 474, 39);
        H_txt(14, y + 12, aj_n(i), 1, foco == i ? CC : CT, 0);
        const int w = L_ancho(aj_v(i), 0) + 24 < 110 ? 110 : L_ancho(aj_v(i), 0) + 24;
        G_Oscurece(466 - w, y + 5, w, 30); H_txt(466 - w / 2, y + 13, aj_v(i), 0, CC, 1);
        if (y > 33) L_caja(8, y, 460, 1, CG);
        Z_pon(0, y < 34 ? 34 : y, 474, 40, A_AJ, i);
    }
    const int h = 236 * 236 / la.total, yb = 34 + (int)((int64_t)la.pos / 16 * (236 - h) / (la.total - 238 > 0 ? la.total - 238 : 1)); L_caja(475, yb, 3, h, CG);
    mr_techo = 0; G_Oscurece(0, 0, LW, 33); titulo(T("Ajustes", "Settings"));
}
/* ---- encima del juego ---- */
static void marcador(void)
{
    char b[32];
    /* la velocidad y las vueltas del motor */
    G_Oscurece(376, 218, 100, 50);
    P_n(b, (uint32_t)(jg.v * (cfg.millas ? 2237 : 3600) / 1000 / MT)); H_txt(440, 222, b, 2, CT, 2); H_txt(442, 228, cfg.millas ? "mph" : "km/h", 0, CG, 0);
    for (int i = 0; i < 14; i++) L_caja(382 + i * 5, 246, 4, 16, i * 256 / 14 < jg.rpm ? i > 11 ? CRO : i > 8 ? CAM : CV : CF);
    P_n(b, (uint32_t)jg.marcha); H_txt(464, 245, b, 1, CAM, 1);
    if (jg.modo) {
        G_Oscurece(4, 4, 88, 40); P_n(b, jg.puesto); H_txt(14, 6, b, 1, jg.puesto < 4u ? CAM : CT, 0); H_txt(34, 10, T("DE 8", "OF 8"), 0, CG, 0);
        char *p = P_s(b, T("VUELTA ", "LAP ")); p = P_n(p, jg.vuelta < 1u ? 1u : jg.vuelta > 3u ? 3u : jg.vuelta); P_s(p, "/3"); H_txt(12, 27, b, 0, CT, 0);
        G_Oscurece(352, 4, 124, 40); P_tiempo(b, (uint32_t)jg.t_vuelta); H_txt(466, 6, b, 1, CT, 2);
        if (jg.mejor) { p = P_s(b, T("MEJOR ", "BEST ")); P_tiempo(p, (uint32_t)jg.mejor); H_txt(466, 27, b, 0, CAM, 2); }
    } else {
        G_Oscurece(4, 4, 116, 40); H_txt(12, 7, T("PUNTOS", "SCORE"), 0, CG, 0); P_n(b, (uint32_t)jg.puntos); H_txt(12, 22, b, 1, CT, 0);
        G_Oscurece(206, 2, 68, 44); H_txt(240, 5, T("TIEMPO", "TIME"), 0, CG, 1); P_n(b, (uint32_t)(jg.tiempo + 999) / 1000u); if (jg.tiempo > 10000 || jg.t_fase / 250u & 1u || jg.fase != J_CORRE) H_txt(240, 21, b, 2, jg.tiempo > 10000 ? CT : CRO, 1);
        G_Oscurece(340, 4, 136, 40); H_txt(468, 7, T(ET_N[jg.etapa][0], ET_N[jg.etapa][1]), 0, CT, 2);
        for (uint32_t i = 0; i < 5u; i++) { const int w = i < jg.tramo_n ? 22 : i > jg.tramo_n ? 0 : (int)((int64_t)jg.z * 22 / jg.total); L_caja(348 + (int)i * 24, 28, 22, 6, CF); if (w > 0) L_caja(348 + (int)i * 24, 28, w > 22 ? 22 : w, 6, CC); }
    }
}
static void rotulo_portico(void)
{
    if (g_porton_w < 110) return;
    const char *const d = !jg.modo && jg.z < 60 * MT ? T("SALIDA", "START") : jg.modo ? T("META", "FINISH") : jg.tramo_n < 4u ? 0 : T("META", "FINISH");
    const int g = g_porton_w > 260;
    if (d) { H_txt(g_porton_x, g_porton_y - L_alto(g) / 2, d, g, CT, 1); return; }
    H_txt(g_porton_x - g_porton_w / 5, g_porton_y - L_alto(0) / 2, T(ET_N[jg.sig[0]][0], ET_N[jg.sig[0]][1]), 0, CAM, 1);
    H_txt(g_porton_x + g_porton_w / 5, g_porton_y - L_alto(0) / 2, T(ET_N[jg.sig[1]][0], ET_N[jg.sig[1]][1]), 0, CC, 1);
}
static void pinta_juego(void)
{
    char b[48], *p;
    C_Pinta();
    rotulo_portico();
    marcador();
    if (dedo_x < 0 && jg.t_fase < 3000u && jg.fase == J_CUENTA) {        /* donde se toca, al principio */
        G_Oscurece(0, 120, 120, 90); G_Oscurece(360, 120, 120, 90); H_txt(60, 156, "<", 1, CT, 1); H_txt(420, 156, ">", 1, CT, 1); H_txt(240, 252, T("FRENO", "BRAKE"), 0, CT, 1);
    }
    if (jg.fase == J_CUENTA) { P_n(b, 3u - jg.t_fase / 1000u); H_txt(240, 84, b, 3, jg.t_fase > 2000u ? CAM : CRO, 1); }
    else if (jg.fase == J_CORRE && jg.t_fase < 1200u) H_txt(240, 92, jg.tramo_n ? T("CONTROL", "CHECKPOINT") : T("¡YA!", "GO!"), 1, CV, 1);
    if (jg.fase == J_CORRE && !jg.modo && jg.tramo_n < 4u && jg.total - jg.z < 420 * MT && jg.total - jg.z > 40 * MT) {      /* adonde se va */
        G_Oscurece(90, 52, 300, 22);
        p = P_s(b, "< "); P_s(p, T(ET_N[jg.sig[0]][0], ET_N[jg.sig[0]][1])); H_txt(100, 56, b, 0, jg.x < 0 ? CAM : CG, 0);
        p = P_s(b, T(ET_N[jg.sig[1]][0], ET_N[jg.sig[1]][1])); P_s(p, " >"); H_txt(380, 56, b, 0, jg.x >= 0 ? CAM : CG, 2);
    }
    if (jg.fase == J_FIN && jg.t_fase > 900u) {
        G_Oscurece(70, 62, 340, 118); G_Oscurece(70, 62, 340, 118);
        if (jg.modo) { p = P_s(b, T("PUESTO ", "PLACE ")); P_n(p, jg.puesto); H_txt(240, 72, b, 1, jg.gana ? CAM : CT, 1); p = P_s(b, T("TOTAL ", "TOTAL ")); p = P_tiempo(p, (uint32_t)jg.tiempo); p = P_s(p, T("     MEJOR VUELTA ", "     BEST LAP ")); P_tiempo(p, (uint32_t)jg.mejor); H_txt(240, 104, b, 0, CT, 1); }
        else { H_txt(240, 72, jg.gana ? T("¡HAS LLEGADO!", "YOU MADE IT!") : T("SE ACABÓ EL TIEMPO", "OUT OF TIME"), 1, jg.gana ? CAM : CT, 1); p = P_s(b, T("PUNTOS ", "SCORE ")); P_n(p, (uint32_t)jg.puntos); H_txt(240, 102, b, 1, CT, 1); }
        if (jg.rec) H_txt(240, 128, T("RÉCORD NUEVO", "NEW RECORD"), 0, CV, 1);
        if (jg.t_fase > 1800u) H_txt(240, 154, T("Toca la pantalla para otra. EXIT: menú.", "Touch the screen to play again. EXIT: menu."), 0, CG, 1);
    }
}
static void otra(void) { const uint32_t e = jg.etapa; const int m = jg.modo; carga_y(m ? e : 0u, m); }

/* ---- acciones ---- */
static void accion(int a, int g)
{
    mr_cambio = 1;
    switch (a) {
    case A_ATRAS: if (pag == P_AJ) { guarda(); ve(vuelve); } else ve(P_MENU); break;
    case A_MENU:
        if (g == 0) carga_y(0, 0); else if (g == 1) ve(P_ETAPA); else if (g == 2) { vuelve = P_MENU; la.pos = 0; ve(P_AJ); } else if (g == 3) Ma_Ayuda(99); else if (g == 4) aj_da(0, 1); else Mr_Cierra();
        break;
    case A_ET: carga_y((uint32_t)g, 1); break;
    case A_PA: if (g == 0) { ult = ahora; paleta_menu(); G_Paleta(0); suena(cancion()); ve(P_JUEGO); } else if (g == 1) otra(); else if (g == 2) { vuelve = P_PAUSA; la.pos = 0; ve(P_AJ); } else if (g == 3) Ma_Ayuda(99); else a_menu(); break;
    case A_AJ: aj_da(g, 1); break;
    default: break;
    }
}
static void pausa(void) { calla_coche(); fundido = 0; paleta_menu(); G_Paleta(0); ve(P_PAUSA); }
static void acaba(void) { guarda(); a_menu(); }

/* ---- el armazon ---- */
int App_Empieza(void)
{
    static Cfg c;
    cfg = DE;
    const int f = ic_file_open(SET, 0);
    if (f >= 0) { if (ic_file_read(f, &c, sizeof c) == (int)sizeof c && c.marca == DE.marca && c.vol < 5u && c.mus < 9u && c.ef < 9u && c.dif < 3u && c.dial < 3u && c.cancion < 6u && c.color < 6u) cfg = c; ic_file_close(f); }
    aplica();
    mr_colores = colores;
    if (!G_Memoria() || !G_Etapa(0)) pag = P_FALTA; else { escena(0); hilo_listo = 1; }
    return 1;
}
static uint32_t pal_mal = 1;
void App_Abre(void) { mr_colores = colores; pal_mal = 1; if (hilo_listo) { son_on = 1; Mu_Pon(pag == P_MENU ? 0 : cancion()); } }
void App_Cierra(void) { if (pag == P_JUEGO) ve(P_PAUSA); calla_coche(); son_on = 0; guarda(); }
void App_Pinta(void)
{
    if (pag == P_FALTA) { L_caja(0, 0, LW, LH, CF); L_centro(0, LW, 100, T("FALTA COCHES.BIN", "COCHES.BIN IS MISSING"), 1, CAM); L_centro(0, LW, 136, T("Cópialo a la carpeta IC-7300 de la tarjeta.", "Copy it to the IC-7300 folder of the card."), 0, CT); return; }
    if (pal_mal) { pal_mal = 0; G_Paleta(0); }
    switch (pag) { case P_JUEGO: pinta_juego(); break; case P_PAUSA: pinta_pausa(); break; case P_ETAPA: pinta_etapa(); break; case P_AJ: pinta_aj(); break; default: pinta_menu(); break; }
}
static int d0x;
void App_Toque(int x, int y, int ev)
{
    static int arr, de;
    int g = 0;
    if (ev == EV_BAJA) de = (int)pag; else if (de != (int)pag) return;
    if (pag == P_JUEGO) {
        if (ev == EV_LARGA) return;
        if (ev == EV_BAJA) { d0x = x; if (jg.fase == J_FIN) { if (jg.t_fase > 1800u) { guarda(); otra(); } return; } }
        if (ev == EV_SUBE) dedo_x = -1; else { dedo_x = x; dedo_y = y; }
        return;
    }
    if (pag == P_AJ) {
        if (ev == EV_BAJA) arr = y < 34;
        if (arr) { if (ev == EV_BAJA && Z_busca(x, y, &g) == A_ATRAS) accion(A_ATRAS, 0); return; }
        const int m = Li_Toque(&la, y, ev), a = Z_busca(x, y, &g);
        if (ev == EV_SUBE && !m && a) accion(a, g);
        return;
    }
    if (ev == EV_BAJA) { const int a = Z_busca(x, y, &g); if (a) accion(a, g); }
}
int App_Tecla(uint32_t k)
{
    if (pag == P_FALTA) return 0;
    if (pag == P_JUEGO) {
        if (k == IC_KEY_EXIT) { if (jg.fase == J_FIN) acaba(); else pausa(); }
        else if (jg.fase == J_FIN && jg.t_fase > 1800u && (k == IC_KEY_MULTI || k == IC_KEY_MSCOPE)) { guarda(); otra(); }
        else if (k == 0x4Au) marcha_p = 1; else if (k == 0x4Bu) marcha_p = -1;
        return 1;
    }
    if (k == IC_KEY_EXIT) { if (pag == P_MENU) return 0; if (pag == P_PAUSA) accion(A_PA, 0); else accion(A_ATRAS, 0); return 1; }
    if ((k == IC_KEY_MULTI || k == IC_KEY_MSCOPE) && foco >= 0) accion(pag == P_MENU ? A_MENU : pag == P_ETAPA ? A_ET : pag == P_PAUSA ? A_PA : A_AJ, foco);
    return 1;
}
void App_Mando(int c, int d)
{
    if (pag == P_JUEGO) { if (c == MA_DIAL) { static const uint8_t K[3] = { 34, 56, 90 }; volante += (cfg.reves ? -d : d) * K[cfg.dial]; volante = volante > 256 ? 256 : volante < -256 ? -256 : volante; volante_ms = ahora; } return; }
    if (c == MA_AF || pag == P_FALTA) return;
    const int n = pag == P_MENU ? 6 : pag == P_ETAPA ? 6 : pag == P_PAUSA ? 5 : N_AJ;
    if (c == MA_PBT && pag == P_AJ && foco >= 0) { aj_da(foco, d > 0 ? 1 : -1); return; }
    foco = foco < 0 ? 0 : foco + d; foco = foco < 0 ? 0 : foco >= n ? n - 1 : foco;
    if (pag == P_AJ) Li_Ver(&la, foco * 40, 40);
    mr_cambio = 1;
}
int App_Jugando(void) { return pag == P_JUEGO && !Mr_Encima(); }
static void manda(Mandos *m, uint32_t dt)
{
    int v = 0;
    m->gas = cfg.gas_auto; m->freno = 0; m->mano = Mr_Apretada(17);      /* V/M */
    m->marcha = marcha_p; marcha_p = 0;
    if (Mr_Apretada(3)) v -= 256;
    if (Mr_Apretada(4)) v += 256;
    if (Mr_Apretada(5) || Mr_Apretada(16)) m->gas = 1;      /* M.SCOPE o A/B */
    if (Mr_Apretada(6) || Mr_Apretada(23)) m->freno = 1;    /* QUICK o SPLIT */
    {   /* mando o teclado USB (LINCE-BUS): el palo gira de a poco, como un volante */
        static uint32_t antes; int32_t lx; const uint32_t w = ic_bus_pad(0, &lx, 0), n = w & ~antes;
        antes = w;
        if (lx > 12 || lx < -12) v += (lx > 0 ? lx - 12 : lx + 12) * 256 / 115;
        if (w & 4u) v -= 256;
        if (w & 8u) v += 256;
        if (w & 0x11u) m->gas = 1;                       /* A, o arriba */
        if (w & 0x22u) m->freno = 1;
        if (w & 0x40u) m->mano = 1;
        if (n & 0x800u) m->marcha = 1; else if (n & 0x400u) m->marcha = -1;
    }
    const int x = dedo_x, y = dedo_y;
    if (x >= 0) {
        if (cfg.toque) { v += (x - d0x) * 256 / 80; if (y > 236 && x > 180 && x < 300) m->freno = 1; }
        else if (x < 170) v -= 256; else if (x > 310) v += 256; else if (y > 150) m->freno = 1;
    }
    if (volante) {                                       /* el DIAL se queda donde esta y, al dejar de girar, vuelve solo al centro */
        v += volante;
        if (ahora - volante_ms > 260u) { const int k = (int)dt * 3 / 4 + 1; volante = volante > k ? volante - k : volante < -k ? volante + k : 0; }
    }
    m->vol = v > 256 ? 256 : v < -256 ? -256 : v;
}
void App_Paso(void)
{
    if (pag == P_FALTA) return;
    Son_Hilo();
    if (Mr_Encima()) { ult = ahora; return; }
    const uint32_t fino = Mr_Fino();
    uint32_t dt = fino - ult;
    if (dt < 12u || dt > 0x7FFFFFFFu) { mr_prisa = pag == P_JUEGO; return; }
    ult = fino;
    if (dt > 120u) dt = 120u;
    if (pag == P_AJ) Li_Paso(&la);
    if (pag != P_JUEGO) {
        if (pag == P_PAUSA || (pag == P_AJ && vuelve == P_PAUSA)) return;
        jg.v = 22 * MT; jg.z += (int32_t)(22u * MT * dt / 1000u); if (jg.z > jg.total - 200 * MT) jg.z = 60 * MT;      /* el paseo de los menus */
        mr_cambio = 1; return;
    }
    ic_launcher_hold();                                  /* QUICK es el freno: que no abra la lista de apps */
    Mandos m;
    manda(&m, dt);
    if (fundido) { fundido += dt / 14u + 1u; if (fundido >= 32u) { fundido = 0; G_Paleta(0); } else G_Paleta(16 - (int)fundido / 2); }
    for (uint32_t q = dt; q;) { const uint32_t p = q > 25u ? 25u : q; C_Paso(p, &m); m.marcha = 0; q -= p; }
    if (jg.fase == J_CONTROL) {                          /* a blanco, leer la etapa siguiente y volver */
        for (int t = 4; t <= 16; t += 4) { G_Paleta(t); ic_sleep_ms(16); }
        jg.etapa = jg.sig[jg.x >= 0];
        calla_coche();
        if (!G_Etapa(jg.etapa)) { ve(P_FALTA); return; }
        G_Paleta(16); C_Sigue(); suena(cancion()); fundido = 1; ult = ahora;
    }
    if (jg.fase == J_FIN && jg.t_fase > 3000u && jg.v < 300) calla_coche();
    cuadros++;
    if (ahora - fps_ms >= 1000u) { fps = cuadros * 1000u / (ahora - fps_ms); cuadros = 0; fps_ms = ahora; ic_log_u32("coches.fps", fps); }
    mr_cambio = 1;
}
void App_Dialogo(int id, int b) { if (id == 1 && b == 1) { cfg.rec_viaje = 0; memset(cfg.rec_vuelta, 0, sizeof cfg.rec_vuelta); guarda(); To_Pon(T("Récords borrados", "Records deleted")); } mr_cambio = 1; }
void App_Menu(int id, int i) { (void)id; (void)i; }
void App_Texto(int id, int ok) { (void)id; (void)ok; }
