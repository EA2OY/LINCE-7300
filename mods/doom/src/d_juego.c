/* SPDX-License-Identifier: GPL-2.0-or-later
 * EA2OY - el motor del juego visto desde la app (motor.h): abrir el WAD, avanzar, pintar, guardar y cargar.
 * Sustituye a d_main.c de PrBoom/GBADoom; de alli sale como se sabe que juego es. */
#include "ic705.h"
#include "../../comun/panel/lienzo.h"
#include "doomstat.h"
#include "dstrings.h"
#include "motor_d.h"
#include "d_main.h"
#include "g_game.h"
#include "f_finale.h"
#include "wi_stuff.h"
#include "am_map.h"
#include "st_stuff.h"
#include "s_sound.h"
#include "i_sound.h"
#include "p_setup.h"
#include "p_tick.h"
#include "p_mobj.h"
#include "m_random.h"
#include "r_main.h"
#include "w_wad.h"
#include "v_video.h"
#include "lprintf.h"
#include "global_data.h"
globals_t *_g;
char d_error[48];
static void *salida[5];
#ifdef __arm__
#pragma GCC diagnostic ignored "-Wclobbered"
#endif
uint8_t *d_fundido;
static byte *melt;                                       /* la pantalla de antes, que se derrite */
static short melt_y[SCREENWIDTH / 2];
static int brillo, titulo;
static byte *textos;
static uint32_t datos_n;
/* ---- fallos y textos ---- */
static int pon(char *b, unsigned n, const char *f, va_list a)
{
    unsigned k = 0;
#define P(c) do { if (k + 1u < n) b[k] = (char)(c); k++; } while (0)
    for (; *f; f++) {
        if (*f != '%') { P(*f); continue; }
        int an = 0, pr = -1;
        f++;
        while (*f == '0') f++;
        while (*f >= '0' && *f <= '9') an = an * 10 + *f++ - '0';
        if (*f == '.') { pr = 0; f++; while (*f >= '0' && *f <= '9') pr = pr * 10 + *f++ - '0'; }
        while (*f == 'l') f++;
        if (*f == 's') { const char *s = va_arg(a, const char *); for (int i = 0; s && s[i] && (pr < 0 || i < pr); i++) P(s[i]); }
        else if (*f == 'c') P(va_arg(a, int));
        else if (*f == 'd' || *f == 'i' || *f == 'u' || *f == 'x') {
            char t[12];
            int i = 0, v = va_arg(a, int);
            unsigned u = v < 0 && *f != 'u' ? 0u - (unsigned)v : (unsigned)v;
            if (v < 0 && *f != 'u') P('-');
            do { t[i++] = (char)('0' + u % 10u); u /= 10u; } while (u);
            while (i < MAX(an, pr)) t[i++] = '0';
            while (i) P(t[--i]);
        }
        else if (*f) P(*f); else break;
    }
    if (n) b[MIN(k, n - 1u)] = 0;
    return (int)k;
}
int lsnprintf(char *b, unsigned n, const char *f, ...) { va_list a; va_start(a, f); const int k = pon(b, n, f, a); va_end(a); return k; }
void I_Error(const char *f, ...)
{
    va_list a;
    va_start(a, f); pon(d_error, sizeof d_error, f, a); va_end(a);
    i_calla = true;
    __builtin_longjmp(salida, 1);
}
#define PROTEGE(malo) if (__builtin_setjmp(salida)) return malo
const char *D_Error(void) { return d_error; }
/* ---- que juego es ---- */
static void que_juego(void)
{
    int ep[5] = { 0 }, map = 0;
    char n[9];
    _g->gamemission = doom;
    for (int e = 1; e < 5; e++) for (int m = 1; m < 10; m++) { lsnprintf(n, sizeof n, "E%dM%d", e, m); ep[e] += W_CheckNumForName(n) >= 0; }
    if (!ep[1]) for (int m = 1; m < 33; m++) { lsnprintf(n, sizeof n, "MAP%.2d", m); map += W_CheckNumForName(n) >= 0; }
    if (map) { _g->gamemode = commercial; _g->gamemission = W_CheckNumForName("MURAL1") >= 0 ? pack_tnt : W_CheckNumForName("WFALL1") >= 0 ? pack_plut : doom2; _g->haswolflevels = W_CheckNumForName("MAP31") >= 0; }
    else if (ep[4]) _g->gamemode = retail;
    else if (ep[3]) _g->gamemode = registered;
    else if (ep[1]) _g->gamemode = shareware;
    else I_Error("NIVELES");
}
/* DOOM.BIN: 'LDM1', y donde empiezan estados, seres, armas, numeros, textos en ingles, textos en espanol, tablas y el final */
bool D_Arranca(const char *wad, void *zona, uint32_t bytes, const void *datos)
{
    PROTEGE(false);
    const uint32_t *const h = datos;
    d_error[0] = 0; melt = 0; i_calla = true;
    Z_Init(zona, bytes);
    _g = Z_Calloc(1, sizeof *_g, PU_STATIC, 0);
#include "global_init.h"
    _g->idmusnum = -1;
    datos_n = h[8] - h[1];
    const uint32_t fijos = h[5] - h[1], tx = MAX(h[6] - h[5], h[7] - h[6]);
    byte *const d = Z_Malloc((int)fijos, PU_STATIC, 0);
    memcpy(d, (const byte *)datos + h[1], fijos);
    textos = Z_Malloc((int)tx, PU_STATIC, 0);
    memcpy(textos, (const byte *)datos + h[5], h[6] - h[5]);
    _g->text = (const unsigned int *)(void *)textos;
    const void *const t[4] = { d, d + (h[2] - h[1]), d + (h[3] - h[1]), d + (h[4] - h[1]) };
    if (!W_Abre(wad)) I_Error("WAD");
    que_juego();
    P_InitInfoTables(t);
    M_ClearRandom();
    R_Init((const int *)(const void *)((const byte *)datos + h[7]));
    _g->playpal = W_Fija(W_GetNumForName("PLAYPAL"), PU_STATIC);
    P_Init();
    S_Init(8, 8);
    ST_Init();
    G_ReloadDefaults();
    i_calla = false;
    return true;
}
void D_Textos(const void *t, int es) { const uint32_t *const h = t; memcpy(textos, (const byte *)t + h[5 + es], h[6 + es] - h[5 + es]); }
/* ---- los colores ---- */
void D_Colores(void)
{
    PROTEGE();
    const byte *const cm = W_CacheLumpNum(W_GetNumForName("COLORMAP"));
    if (!cm) I_Error("MEM");
    for (int i = 0; i < 256; i++) { uint32_t c; D_Color(0, i, &c); vi->remap[i] = L_color(c); }
    for (int m = 0; m < 33; m++) for (int i = 0; i < 256; i++) vi->lightColormaps[m][i] = vi->remap[cm[m * 256 + i]];
    for (int i = 0; i < 256; i++) vi->fuzzmap[i] = (byte)i;
    for (int i = 0; i < 256; i++) vi->fuzzmap[vi->remap[i]] = vi->lightColormaps[6][i];
}
static uint32_t raiz(uint32_t v) { uint32_t r = 0; for (uint32_t b = 128; b; b >>= 1) if ((r + b) * (r + b) <= v) r += b; return r; }
void D_Color(int p, int i, uint32_t *c)
{
    const byte *const q = _g->playpal + p * 768 + i * 3;
    uint32_t v = 0xFFu;
    for (int k = 0; k < 3; k++) v = v << 8 | (q[k] * (uint32_t)(4 - brillo) + raiz(q[k] * 255u) * (uint32_t)brillo) / 4u;
    *c = v;
}
const uint8_t *D_Remap(void) { return vi->remap; }
/* ---- el juego ---- */
void D_Mensajes(void)
{
    if (_g->player.message) { strncpy(_g->mensaje, _g->player.message, HU_LARGO - 1); _g->message_counter = 4 * TICRATE; _g->player.message = 0; }
    else if (_g->message_counter && !--_g->message_counter) _g->mensaje[0] = 0;
}
const char *D_Nombre(void)
{
    if (_g->gamemode != commercial) return _g->gameepisode < 5 && _g->gamemap < 10 ? D_TEXTNUM(TXT_HUSTR_E1M1 + (_g->gameepisode - 1) * 9 + _g->gamemap - 1) : "";
    const int m = _g->gamemap - 1;
    return m > 31 ? "" : D_TEXTNUM((_g->gamemission == pack_tnt ? TXT_THUSTR_1 : _g->gamemission == pack_plut ? TXT_PHUSTR_1 : TXT_HUSTR_1) + m);
}
static void prepara_melt(void)
{
    if (d_fundido) melt = d_fundido; else if (!Z_Cache(SCREENWIDTH * SCREENHEIGHT, (void **)&melt, true)) return;
    memcpy(melt, v_fb, SCREENWIDTH * SCREENHEIGHT);
    int y = -(M_Random() % 16);
    for (int i = 0; i < SCREENWIDTH / 2; i++) { y += M_Random() % 3 - 1; y = y > 0 ? 0 : y < -15 ? -15 : y; melt_y[i] = (short)y; }
}
bool D_Nueva(int dif, int ep, int map)
{
    PROTEGE(false);
    z_marca++;
    titulo = 0; i_calla = false;
    _g->playeringame = true; _g->demoplayback = false; _g->usergame = true; _g->automapmode &= ~am_active;
    G_InitNew((skill_t)dif, ep, map);
    _g->gameaction = ga_nothing;
    return true;
}
bool D_Demo(const char *l) { PROTEGE(false); titulo = 1; i_calla = false; G_DeferedPlayDemo(l); return true; }
bool D_Paso(void)
{
    PROTEGE(false);
    if (melt) {
        bool q = false;
        for (int i = 0; i < SCREENWIDTH / 2; i++) { if (melt_y[i] < 0) { melt_y[i]++; q = true; } else if (melt_y[i] < SCREENHEIGHT) { melt_y[i] = (short)(melt_y[i] + (melt_y[i] < 16 ? melt_y[i] + 1 : 12)); q = true; } }
        if (!q) { if (melt == d_fundido) melt = 0; else Z_Free(melt); }
        return true;
    }
    G_Ticker();
    _g->gametic++;
    if (_g->player.mo && _g->gamestate == GS_LEVEL) S_UpdateSounds();
    I_Toca();
    return true;
}
bool D_Pinta(uint8_t *fb)
{
    PROTEGE(false);
    z_marca++;
    v_fb = fb;
    I_Toca();
    if (melt && melt != d_fundido) Z_Usa(melt);
    if (_g->gamestate != _g->wipegamestate && !melt) { prepara_melt(); V_SetPalette(0); }
    _g->wipegamestate = _g->gamestate;
    if (_g->gamestate == GS_INTERMISSION) WI_Drawer();
    else if (_g->gamestate == GS_FINALE) F_Drawer();
    else if (_g->gamestate == GS_LEVEL && _g->player.mo) {
        const bool mapa = _g->automapmode & am_active;
        if (!mapa || _g->automapmode & am_overlay) R_RenderPlayerView(&_g->player);
        if (mapa) { AM_Drawer(); D_Escribe(4, VIEWH - 16, D_Nombre(), 99); }
        ST_Drawer();
        if (_g->mensaje[0]) D_Escribe(4, 3, _g->mensaje, 99);
    }
    if (melt) for (int i = 0; i < SCREENWIDTH / 2; i++) {
        const int y0 = MAX(melt_y[i], 0);
        const unsigned short *s = (const unsigned short *)(void *)melt + i;
        unsigned short *d = (unsigned short *)(void *)v_fb + y0 * (SCREENWIDTH / 2) + i;
        for (int y = y0; y < SCREENHEIGHT; y++) { *d = *s; d += SCREENWIDTH / 2; s += SCREENWIDTH / 2; }
    }
    return true;
}
void D_Mapa(int q)
{
    if (_g->gamestate != GS_LEVEL) return;
    if (!q) { if (_g->automapmode & am_active) { AM_Stop(); _g->automapmode &= ~am_active; } else AM_Start(); }
    else if (q == 1 || q == 2) { _g->mtof_zoommul = q == 1 ? (int)(1.06 * FRACUNIT) : (int)(FRACUNIT / 1.06); _g->ftom_zoommul = q == 1 ? (int)(FRACUNIT / 1.06) : (int)(1.06 * FRACUNIT); }
    else if (q == 3) _g->mtof_zoommul = _g->ftom_zoommul = FRACUNIT;
    else _g->automapmode ^= am_rotate;
}
void D_Ajusta(int ef, int mu, int br) { S_SetSfxVolume(ef); S_SetMusicVolume(mu); brillo = br; }
void D_Calla(void) { if (melt == d_fundido) melt = 0;  i_calla = true; }
void D_Sigue(void) { i_calla = false; }
void D_Truco(int c)
{
    player_t *const p = &_g->player;
    if (_g->gamestate != GS_LEVEL || _g->demoplayback) return;
    if (c == 0) { p->cheats ^= CF_GODMODE; if (p->cheats & CF_GODMODE) p->health = p->mo->health = 100; }
    else if (c == 1) { p->armorpoints = 200; p->armortype = 2; for (int i = 0; i < NUMWEAPONS; i++) p->weaponowned[i] = _g->gamemode == commercial || i != wp_supershotgun; for (int i = 0; i < NUMAMMO; i++) p->ammo[i] = p->maxammo[i]; for (int i = 0; i < NUMCARDS; i++) p->cards[i] = true; }
    else if (c == 2) p->powers[pw_allmap] = 1;
}
void D_Estado(Estado *e)
{
    const player_t *const p = &_g->player;
    memset(e, 0, sizeof *e);
    e->modo = _g->gamemode == shareware ? 0 : _g->gamemode == registered ? 1 : _g->gamemode == commercial ? 2 : 3;
    e->mision = (uint8_t)_g->gamemission; e->estado = (uint8_t)_g->gamestate; e->mapa_en = (_g->automapmode & am_active) != 0;
    e->episodio = (uint8_t)_g->gameepisode; e->nivel = (uint8_t)_g->gamemap; e->dificultad = (uint8_t)_g->gameskill;
    e->en_nivel = _g->gamestate == GS_LEVEL && p->mo && !titulo && !_g->demoplayback; e->vivo = p->playerstate == PST_LIVE;
    e->arma = (uint8_t)p->readyweapon; e->vida = (short)p->health; e->tics = (short)(_g->leveltime / TICRATE);
    for (int i = 0; i < 9; i++) e->armas[i] = p->weaponowned[i];
}
void D_Cierra(void) { i_calla = true; I_StopSong(0); for (int c = 0; c < MAX_CHANNELS; c++) I_CallaCanal(c); W_Cierra(); }
bool D_Hay(int e, int m) { char n[9]; lsnprintf(n, sizeof n, _g->gamemode == commercial ? "MAP%.2d" : "E%dM%d", _g->gamemode == commercial ? m : e, m); return W_CheckNumForName(n) >= 0; }
bool D_Titulo(uint8_t *fb)
{
    PROTEGE(false);
    z_marca++;
    v_fb = fb; titulo = 1; d_paleta = 0;
    const int l = W_CheckNumForName("TITLEPIC");
    memset(fb, vi->remap[0], SCREENWIDTH * SCREENHEIGHT);
    if (l >= 0) V_DrawNumPatch(0, 0, 0, l);
    return true;
}
/* ---- partidas ----
 * Se guarda la memoria del nivel tal como esta, y al cargar vuelve a los mismos sitios. Si algo no coincide (LINCE se ha
 * puesto al dia, o la memoria empieza en otro lado), se empieza el nivel con las armas, la municion y la vida guardadas. */
typedef struct { char id[4]; uint32_t firma, sitio, codigo, tam, datos; int dif, ep, map, nn; const mapnode_t *no; player_t j; uint32_t azar; } Partida;
typedef struct { void *p; uint32_t n, tag; void **user; } Trozo;
static int gf;
static uint32_t gs;
static void sello(Partida *q)
{
    memset(q, 0, sizeof *q);
    memcpy(q->id, "LDP1", 4);
    q->firma = w_firma; q->sitio = (uint32_t)(uintptr_t)_g; q->tam = sizeof *_g; q->datos = datos_n;
    q->codigo = (uint32_t)(uintptr_t)P_MobjThinker * 31u + (uint32_t)(uintptr_t)D_Arranca * 7u + (uint32_t)(uintptr_t)S_sfx + (uint32_t)(uintptr_t)D_Truco;
    q->dif = _g->gameskill; q->ep = _g->gameepisode; q->map = _g->gamemap; q->nn = numnodes; q->no = nodes; q->j = _g->player;
}
static int escribe(const void *p, uint32_t n) { gs += n; return ic_file_write(gf, p, n) == (int)n; }
static int trozo(void *p, uint32_t n, int tag, void **user)
{
    if (tag == PU_STATIC) return 1;
    const Trozo t = { p, n, (uint32_t)tag, user };
    return escribe(&t, sizeof t) && escribe(p, n);
}
bool D_Guarda(const char *r, const void *foto, uint32_t n)
{
    if (_g->gamestate != GS_LEVEL || _g->player.playerstate != PST_LIVE) return false;
    Partida q;
    const Trozo f = { 0, 0, 0, 0 };
    sello(&q);
    W_Cierra();                                          /* dos archivos a la vez, no mas; luego se abre solo */
    if ((gf = ic_file_open(r, 1)) < 0) return false;
    const int ok = escribe(foto, n) && escribe(&q, sizeof q) && escribe(_g, sizeof *_g) && Z_Recorre(trozo) && escribe(&f, sizeof f);
    ic_file_close(gf);
    return ok;
}
int D_Carga(const char *r, uint32_t salta)
{
    Partida q, a;
    Trozo t;
    gf = -1;
    if (__builtin_setjmp(salida)) { if (gf >= 0) ic_file_close(gf); return -1; }
    W_Cierra();
    if ((gf = ic_file_open(r, 0)) < 0) return 0;
    if (ic_file_seek(gf, salta) < 0 || ic_file_read(gf, &q, sizeof q) != (int)sizeof q || memcmp(q.id, "LDP1", 4) || q.firma != w_firma) { ic_file_close(gf); return 0; }
    sello(&a);
    I_StopSong(0); S_Stop();
    titulo = 0; i_calla = false; z_marca++;
    if (q.sitio == a.sitio && q.codigo == a.codigo && q.tam == a.tam && q.datos == a.datos) {
        const int vs = _g->snd_SfxVolume, vm = _g->snd_MusicVolume;
        Z_FreeTags(PU_LEVEL, PU_CACHE);
        bool ok = ic_file_read(gf, _g, sizeof *_g) == (int)sizeof *_g;
        while (ok) {
            if (ic_file_read(gf, &t, sizeof t) != (int)sizeof t) ok = false;
            else if (!t.p) break;
            else ok = Z_Pon(t.p, t.n, (int)t.tag, t.user) && ic_file_read(gf, t.p, t.n) == (int)t.n;
        }
        ic_file_close(gf); gf = -1;
        if (!ok) { d_error[0] = 'S'; d_error[1] = 'D'; d_error[2] = 0; return -1; }      /* a medias: hay que volver a abrir el WAD */
        numnodes = q.nn; nodes = q.no;
        _g->player.message = 0; _g->mus_playing = 0; _g->gameaction = ga_nothing;
        _g->wipegamestate = GS_NOTHING; _g->st_palette = -1;
        memset(_g->channels, 0, sizeof _g->channels);
        S_SetSfxVolume(vs); S_SetMusicVolume(vm);
        d_man = (Mandos){ .arma = -1 };
        S_Start();
        return 1;
    }
    ic_file_close(gf); gf = -1;
    G_InitNew((skill_t)q.dif, q.ep, q.map);
    _g->gameaction = ga_nothing;
    G_Ticker();
    player_t *const p = &_g->player;
    p->health = p->mo->health = MAX(q.j.health, 1); p->armorpoints = q.j.armorpoints; p->armortype = q.j.armortype; p->backpack = q.j.backpack;
    memcpy(p->weaponowned, q.j.weaponowned, sizeof p->weaponowned); memcpy(p->ammo, q.j.ammo, sizeof p->ammo); memcpy(p->maxammo, q.j.maxammo, sizeof p->maxammo);
    p->pendingweapon = q.j.readyweapon;
    return 2;
}
