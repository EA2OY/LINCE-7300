/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: pantalla de balizas NCDXF y paginas de saltos de banda y resumen. Se incluye en main.c */

/* cambiar la frecuencia solo se puede desde ui.tick (ic705.h): el hilo lo pide y on_tick lo hace */
static volatile uint32_t pide_hz;
static void sintoniza(void)
{
    const uint32_t hz = pide_hz;
    if (!hz || voz_estado == VOZ_EMITE)
        return;
    pide_hz = 0;
    int r = ic_radio_mode(MEN_USB, 0);
    if (!r)
        r = ic_radio_tune(hz);
    ic_log_u32(r ? "wspr.salta_error" : "wspr.salta", r ? (uint32_t)-r : hz);
}

/* ---- rumbo ---- */
static int32_t rumbo(const char *g)
{
    float a, b, c, d;
    const float r = 0.017453293f;
    if (!where(mi_grid, &a, &b) || !where(g, &c, &d))
        return -1;
    const float x = atan2f(sinf((d - b) * r) * cosf(c * r), cosf(a * r) * sinf(c * r) - sinf(a * r) * cosf(c * r) * cosf((d - b) * r)) / r;
    return (int32_t)(x < 0.0f ? x + 360.5f : x + 0.5f) % 360;
}

static char *put3(char *p, int32_t v) { *p++ = (char)('0' + v / 100 % 10); return put2(p, (uint32_t)v % 100u); }

/* ---- balizas ---- */
#define BAL_NADA  (-100)                                 /* todavia no se ha escuchado */
#define BAL_NO    (-99)                                  /* se escucho y no se oia */
static volatile int8_t bal_db[BAL_B][BAL_N];
volatile uint32_t bal_salta, bal_vistas, bal_n, bal_sel = 99u;           /* bal_sel: casilla tocada, banda*18+baliza */
static void *bal_mem;

static uint32_t bal_banda(uint32_t f)                    /* en cual esta la radio; 99: en ninguna */
{
    for (uint32_t i = 0; i < BAL_B; i++)
        if (f + 2700u > bal_hz[i] && f + 300u < bal_hz[i])
            return i;
    return 99u;
}

static void bal_limpia(void)
{
    for (uint32_t i = 0; i < BAL_B * BAL_N; i++)
        ((volatile int8_t *)bal_db)[i] = BAL_NADA;
    bal_n = 0;
}

static void balizas(void)
{
    static uint32_t turno = 99u, t0, hecho, limpio, f0;
    struct ic_clock t;
    ic_clock(&t);
    const uint32_t f = ic_frequency_hz(), b = bal_banda(f), s = t.min % 3u * 60u + t.sec, n = s / 10u;
    sec_in = s;
    if (f != f0) {
        f0 = f;
        limpio = 0;                                      /* el turno empezado en otra frecuencia no vale */
        gen++;
    }
    while (wr - rd >= BLOCK) {
        const uint32_t at = rd % RING, k = RING - at < BLOCK ? RING - at : BLOCK;
        if (b < BAL_B)
            Bal_Mete(bal_mem, ring + at, k, (float)(bal_hz[b] - f));
        rd += k;
    }
    if (n != turno) {
        if (n == 0u && turno == 17u && bal_salta) {      /* ciclo entero: a la banda siguiente */
            const uint32_t q = (b + 1u) % BAL_B;
            if (b < BAL_B)
                pide_hz = bal_hz[q] - 1000u;
        }
        limpio = turno != 99u && (n == turno + 1u || (n == 0u && turno == 17u));      /* al entrar, el primero esta empezado */
        turno = n;
        t0 = Bal_Ahora(bal_mem);
        hecho = 0;
        gen++;
        return;
    }
    if (!hecho && b < BAL_B && Bal_Ahora(bal_mem) - t0 >= 360u) {      /* 7,2 s: cabe el indicativo mas largo con dos de retraso */
        int32_t db, ms;
        float r;
        const uint32_t q = Bal_Toca(s, b);
        hecho = 1;
        if (!limpio)
            return;
        const int si = Bal_Mira(bal_mem, t0, q, &db, &ms, &r);
        bal_db[b][q] = (int8_t)(si ? (db > 60 ? 60 : db) : BAL_NO);
        bal_vistas++;
        gen++;
        if (si) {
            char l[96], *p = l;
            bal_n++;
            p = putn(p, t.year); *p++ = '-'; p = put2(p, t.month); *p++ = '-'; p = put2(p, t.day); *p++ = ' ';
            p = put2(p, t.hour); *p++ = ':'; p = put2(p, t.min); *p++ = ' ';
            p = putn(p, (int32_t)(bal_hz[b] / 1000u)); *p++ = ' '; p = put(p, bal[q].call); *p++ = ' ';
            p = putn(p, db); p = put(p, " dB "); p = put(p, bal[q].grid); *p++ = ' ';
            p = putn(p, distance(bal[q].grid)); p = put(p, " km\r\n");
            save_en("C:\\IC-705\\BALIZAS.TXT", l, (uint32_t)(p - l));
        }
    }
}

/* una linea de texto y un cuadro: cinco bandas por dieciocho balizas */
#define CX 62u
#define CW_ 23u
#define CY (ROW_Y + 18u)
#define CH 13u
static void bal_view(void)
{
    char l[64], *p = l;
    const uint32_t b = bal_banda(ic_frequency_hz()), toca = b < BAL_B ? b * BAL_N + Bal_Toca(sec_in, b) : 99u, q = bal_sel < 90u ? bal_sel : toca;
    static const char *const mhz[BAL_B] = { "14.10", "18.11", "21.15", "24.93", "28.20" };
    ic_gfx_fill(0, ROW_Y, 480, BAR_Y - 3u - ROW_Y, IC_COL_BG);
    if (q >= 90u) {
        p = put(p, T("ELIGE UNA BANDA EN EL MENU", "CHOOSE A BAND IN THE MENU"));
    } else {
        const Baliza *const z = &bal[q % BAL_N];
        const int32_t km = distance(z->grid), v = bal_db[q / BAL_N][q % BAL_N];
        p = put(p, z->call); *p++ = ' '; p = put(p, T(z->es, z->en));
        if (km >= 0) { *p++ = ' '; p = putn(p, km); p = put(p, "km "); p = put3(p, rumbo(z->grid)); }
        if (v > BAL_NO) { *p++ = ' '; p = putn(p, v); p = put(p, "dB"); }
        else if (v == BAL_NO) p = put(p, T(" NO", " NO"));
    }
    *p = 0;
    l[39] = 0;
    ic_gfx_text(4, ROW_Y + 1u, l, 2, Col(q < 90u && bal_db[q / BAL_N][q % BAL_N] > BAL_NO ? IC_COL_TEXT : IC_COL_TEXT_SUB));
    for (uint32_t i = 0; i < BAL_B; i++) {
        ic_gfx_text(4, CY + CH * i + 2u, mhz[i], 1, Col(i == b ? IC_COL_TEXT : IC_COL_TEXT_SUB));
        for (uint32_t k = 0; k < BAL_N; k++) {
            const int32_t v = bal_db[i][k];
            const uint32_t x = CX + CW_ * k, y = CY + CH * i, col = v == BAL_NADA ? 0xFF1A1A1Au : v == BAL_NO ? IC_COL_FRAME : v >= 0 ? IC_COL_ORANGE : v >= -9 ? 0xFFFFC020u : 0xFF20B060u;
            if (i * BAL_N + k == q)
                ic_gfx_fill(x - 1u, y - 1u, CW_ - 1u, CH, IC_COL_TEXT);
            ic_gfx_fill(x, y, CW_ - 3u, CH - 2u, col);
        }
    }
}

static void bal_toca(uint32_t x, uint32_t y)
{
    const uint32_t k = x >= CX ? (x - CX) / CW_ : 99u, i = y >= CY ? (y - CY) / CH : 99u;
    const uint32_t c = k < BAL_N && i < BAL_B ? i * BAL_N + k : 99u;
    bal_sel = c == bal_sel ? 99u : c;                    /* otra vez, o fuera: la que toca ahora */
    gen++;
}

/* ---- saltos de banda y resumen ---- */
enum { MP_SALTOS = MP_PROPIA, MP_RESUMEN };
#define N_WB ((uint32_t)(sizeof b_wspr / sizeof *b_wspr))
volatile uint32_t hop_rx, hop_tx;                        /* un bit por banda de b_wspr */
static struct { uint32_t n; int32_t km; int16_t grados; char call[14]; } res[sizeof b_wspr / sizeof *b_wspr];

static uint32_t wb_de(uint32_t f)                        /* banda WSPR en la que esta la radio, o 99 */
{
    for (uint32_t i = 0; i < N_WB; i++)
        if (f + 200u > b_wspr[i].hz && f < b_wspr[i].hz + 200u)
            return i;
    return 99u;
}

static void res_apunta(uint32_t f, const Wspr_Spot *s, int32_t km)
{
    const uint32_t i = wb_de(f);
    if (i >= N_WB)
        return;
    if (!res[i].n++ || km > res[i].km) {
        res[i].km = km;
        res[i].grados = (int16_t)rumbo(s->grid);
        strcpy(res[i].call, s->call);
    }
}

static uint32_t hop_sigue(void)                          /* la marcada que va despues; 99: no hay que saltar */
{
    const uint32_t a = wb_de(ic_frequency_hz());
    if (!hop_rx)
        return 99u;
    for (uint32_t k = 1; k <= N_WB; k++) {
        const uint32_t i = ((a < N_WB ? a : N_WB - 1u) + k) % N_WB;
        if (hop_rx >> i & 1u)
            return i == a ? 99u : i;
    }
    return 99u;
}

/* al acabar el turno (la senal dura 111 s): cambiar antes de que empiece el siguiente */
static void hop_hilo(void)
{
    static uint32_t hecho;
    struct ic_clock t;
    ic_clock(&t);
    const uint32_t slot = (t.day * 24u + t.hour) * 30u + t.min / 2u, s = (t.min & 1u) * 60u + t.sec;
    if (ws_cal || !hop_rx || s < 115u || s > 118u || hecho == slot + 1u || voz_estado == VOZ_EMITE)
        return;
    hecho = slot + 1u;
    const uint32_t i = hop_sigue();
    if (i < N_WB)
        pide_hz = b_wspr[i].hz;
}

static uint32_t hop_puede(void)                          /* transmitir aqui: con saltos, solo en las marcadas */
{
    const uint32_t i = wb_de(ic_tx_frequency_hz());       /* la de emitir: con SPLIT no es la que se oye */
    return !hop_rx || (i < N_WB && (hop_rx & hop_tx) >> i & 1u);
}

static int w_dibuja(uint32_t p, uint32_t i)
{
    char l[64], *q = l;
    if (p == MP_SALTOS) {
        if (!i) {
            ic_gfx_text(8, 6, T("CAMBIAR SOLO DE BANDA. TOCA CADA UNA:", "AUTOMATIC BAND CHANGE. TOUCH EACH ONE:"), 2, IC_COL_TEXT_SUB);
            return 0;
        }
        if (--i < N_WB) {
            const uint32_t rx = hop_rx >> i & 1u, tx = rx && (hop_tx >> i & 1u);
            ic_ui_button(8u + 157u * (i % 3u), 24u + 44u * (i / 3u), 150, 42, IC_BTN_DARK, tx ? IC_STATE_ON_ORANGE : rx ? IC_STATE_ON_TEAL : IC_STATE_NORMAL, b_wspr[i].n,
                         tx ? T("OYE Y EMITE", "RX AND TX") : rx ? T("OYE", "RX") : 0);
            return 0;
        }
        ic_gfx_text(8, 201, hop_tx & hop_rx ? T("LA ANTENA DEBE VALER PARA LAS DE EMITIR", "ANTENNA MUST SUIT EVERY TX BAND!") : T("NINGUNA MARCADA: SE QUEDA DONDE ESTE", "NONE MARKED: STAYS WHERE IT IS"),
                    2, hop_tx & hop_rx ? IC_COL_WARN : IC_COL_TEXT_SUB);
        ic_ui_button(8, 218, 150, 48, IC_BTN_DARK, IC_STATE_NORMAL, T("VOLVER", "BACK"), 0);
        ic_ui_button(165, 218, 150, 48, IC_BTN_DARK, IC_STATE_NORMAL, T("BORRAR LISTA", "CLEAR LIST"), 0);
        ic_ui_button(322, 218, 150, 48, IC_BTN_DARK, IC_STATE_NORMAL, T("RESUMEN", "SUMMARY"), 0);
        return 1;
    }
    if (!i) {
        ic_gfx_text(8, 6, T("BANDA   OIDAS  LA MAS LEJANA", "BAND    HEARD  FARTHEST"), 2, IC_COL_TEXT_SUB);
        return 0;
    }
    if (--i < N_WB) {
        q = put(q, b_wspr[i].n); q = pad(q, l, 8);
        q = putn(q, (int32_t)res[i].n); q = pad(q, l, 15);
        if (res[i].n) {
            q = put(q, res[i].call);
            if (res[i].km >= 0) { *q++ = ' '; q = putn(q, res[i].km); q = put(q, "km "); if (res[i].grados >= 0) q = put3(q, res[i].grados); }
        }
        *q = 0;
        l[39] = 0;
        ic_gfx_text(8, 24u + 17u * i, l, 2, res[i].n ? IC_COL_TEXT : IC_COL_TEXT_SUB);
        return 0;
    }
    ic_ui_button(8, 218, 150, 48, IC_BTN_DARK, IC_STATE_NORMAL, T("VOLVER", "BACK"), 0);
    return 1;
}

static void w_atras(uint32_t p) { if (p == MP_RESUMEN) Men_Abre(MP_SALTOS); else Men_Cierra(); }

static int w_toca(uint32_t p, uint32_t x, uint32_t y)
{
    if (y >= 218u) {
        if (x < 160u) {
            w_atras(p);
        } else if (p == MP_SALTOS && x >= 320u) {
            Men_Abre(MP_RESUMEN);
        } else if (p == MP_SALTOS && x >= 163u) {
            ask_clear = 1;
            Men_Cierra();
        }
        return MEN_NADA;
    }
    const uint32_t c = x < 8u ? 9u : (x - 8u) / 157u, i = y < 24u || y >= 200u || c > 2u ? 99u : (y - 24u) / 44u * 3u + c, m = 1u << (i & 31u);
    if (p != MP_SALTOS || i >= N_WB)
        return MEN_NADA;
    if (!(hop_rx & m)) {                                 /* nada -> oye -> oye y emite -> nada */
        hop_tx &= ~m;
        hop_rx |= m;
    } else if (!(hop_tx & m)) {
        hop_tx |= m;
    } else {
        hop_rx &= ~m;
        hop_tx &= ~m;
    }
    ask_save = 1;
    Men_Repinta();
    return MEN_NADA;
}
static const Men_Propia w_pag = { w_dibuja, w_toca, w_atras };
