/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - SSTV y fax meteorologico para la IC-7300: enlaces con la radio, archivo BMP y pantalla.
 *
 * on_audio corre en una interrupcion: solo enteros (48 kHz -> 12 kHz, media de 4) a un anillo.
 * El hilo decodifica (sstv.c, wefax.c, de FENIX), escribe el BMP a resolucion completa linea a linea y deja una
 * copia reducida en memoria. on_tick (hilo de pantalla de la radio) solo dibuja esa copia, unas filas cada vez.
 */
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ic705_ui.h"
#include "sstv.h"
#include "wefax.h"
#include "sstv_tx.h"
#include "fskid.h"
#include "paginas.h"
#include "../../comun/voz.h"
#include "../../comun/menu.h"

#define RING     32768u             /* 2,7 s a 12 kHz; potencia de dos */
#define BLOCK    120u
#define CARD     16384u
#define CW       320u               /* copia SSTV: 320 x 256 RGB, la misma que se transmite */
#define CH       256u
#define GW       905u               /* copia de fax: 905 x 900, 4 bits (la mitad de la resolucion real) */
#define GB       453u
#define GH       900u
#define GSCROLL  180u
#define PIX      (GB * GH)
#define TOP      152u

enum { M_SSTV, M_FAX120, M_FAX90, M_FAX60, M_N };
static const char *const mode_name[M_N] = { "SSTV", "FAX 120", "FAX 90", "FAX 60" };
static const uint8_t mode_lpm[M_N] = { 0, 120, 90, 60 };

static int16_t *ring;
static volatile uint32_t wr;
static uint32_t rd, dec_n;
static int32_t dec_sum;

volatile uint32_t im_on, im_ready, im_mem_ok, im_hidden, im_full, im_mode, im_saved, im_lost, im_file_err, im_state, im_lines, im_images;
static volatile uint32_t ask_mode, new_mode, ask_go, zoom, im_forced, im_total, im_level;
static volatile int32_t im_force = -1, im_ppm, ask_shift = -1;     /* ask_shift: milesimas de linea */
static const char *volatile im_name = "";

/* ---- copia en memoria ---- */
static uint8_t *pix;
static uint32_t acc[CW * 3u];       /* fax: solo GW sumas */
static uint8_t cnt[GW > CW ? GW : CW];
static uint32_t acc_y = 0xFFFFFFFFu;
static volatile uint32_t p_grey, p_rows, p_epoch, p_base;

/* transmision: la pagina enseña lo que se va a emitir, que es lo que hay en la copia */
#define FOTOS 9u
volatile uint32_t tx_pag, tx_quiere;
static volatile uint32_t tx_foto, ask_foto, tx_sin_foto, tx_total;       /* tx_foto: 0 la recibida. tx_pag: 1 transmitir, 2 galeria */
static volatile uint32_t tx_modo = 2;            /* Martin M1 */

static void pix_begin(uint32_t grey)
{
    p_rows = 0;
    p_grey = grey;
    p_base = 0;
    acc_y = 0xFFFFFFFFu;
    p_epoch++;
}

static void pix_colour(uint32_t y, const uint8_t *rgb, uint32_t w)
{
    const uint32_t dy = y * CW / w;
    if (dy >= CH)
        return;
    if (dy != acc_y) {
        memset(acc, 0, sizeof acc);
        memset(cnt, 0, sizeof cnt);
        acc_y = dy;
    }
    for (uint32_t x = 0; x < w; x++) {
        const uint32_t d = x * CW / w;
        acc[3u * d] += rgb[3u * x];
        acc[3u * d + 1u] += rgb[3u * x + 1u];
        acc[3u * d + 2u] += rgb[3u * x + 2u];
        cnt[d]++;
    }
    uint8_t *o = pix + 3u * CW * dy;
    for (uint32_t d = 0; d < CW; d++) {
        const uint32_t n = cnt[d] ? cnt[d] : 1u;
        for (uint32_t c = 0; c < 3u; c++)
            o[3u * d + c] = (uint8_t)(acc[3u * d + c] / n);
    }
    p_rows = dy + 1u;
}

static void pix_grey(uint32_t y, const uint8_t *g)
{
    static uint16_t half[GW];
    uint32_t dy = y / 2u - p_base;
    if (dy >= GH) {                           /* mapa muy largo: la copia avanza; el archivo lo guarda todo */
        memmove(pix, pix + GSCROLL * GB, (GH - GSCROLL) * GB);
        p_rows = GH - GSCROLL;
        p_base += GSCROLL;
        p_epoch++;
        dy -= GSCROLL;
    }
    uint8_t *o = pix + GB * dy;
    for (uint32_t x = 0; x < GW; x++) {
        const uint32_t v = (uint32_t)g[2u * x] + g[2u * x + 1u];
        const uint32_t s = y & 1u ? (v + half[x]) / 4u : v / 2u;
        half[x] = (uint16_t)v;
        const uint32_t q = (s * 15u + 127u) / 255u;
        if (x & 1u)
            o[x / 2u] = (uint8_t)((o[x / 2u] & 0xF0u) | q);
        else
            o[x / 2u] = (uint8_t)(q << 4);
    }
    p_rows = dy + 1u;
}

/* ---- archivo BMP (de arriba abajo; la altura se corrige al cerrar) ---- */
static uint8_t *card;
static uint32_t card_n, cfg_save = 1, f_rows, f_h, f_w, f_grey;
static int fh = -1;
static char f_name[48];

static char *put(char *p, const char *s) { while (*s) *p++ = *s++; return p; }

static char *put2(char *p, uint32_t v)
{
    *p++ = (char)('0' + v / 10u % 10u);
    *p++ = (char)('0' + v % 10u);
    return p;
}

static char *putn(char *p, int32_t v)
{
    char b[12];
    uint32_t n = 0, u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
    if (v < 0)
        *p++ = '-';
    do { b[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (n)
        *p++ = b[--n];
    return p;
}

static void le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static void card_flush(void)
{
    if (fh >= 0 && card_n && ic_file_write(fh, card, card_n) != (int)card_n) {
        ic_log("imagen.write_err");           /* tarjeta llena o sacada: la imagen sigue en pantalla */
        ic_file_close(fh);
        fh = -1;
        im_file_err = 1;
    }
    card_n = 0;
}

static void card_put(const uint8_t *p, uint32_t n)
{
    while (n && fh >= 0) {
        uint32_t k = CARD - card_n < n ? CARD - card_n : n;
        memcpy(card + card_n, p, k);
        card_n += k;
        p += k;
        n -= k;
        if (card_n == CARD)
            card_flush();
    }
}

static uint32_t row_bytes(void) { return f_grey ? (f_w + 3u) & ~3u : 3u * f_w; }

static void header(uint8_t *h, uint32_t rows)
{
    const uint32_t off = f_grey ? 54u + 1024u : 54u, size = row_bytes() * rows;
    memset(h, 0, 54);
    h[0] = 'B'; h[1] = 'M';
    le32(h + 2, off + size);
    le32(h + 10, off);
    le32(h + 14, 40);
    le32(h + 18, f_w);
    le32(h + 22, 0u - rows);                  /* negativa: la primera fila es la de arriba */
    h[26] = 1;
    h[28] = f_grey ? 8 : 24;
    le32(h + 34, size);
    le32(h + 38, 3780); le32(h + 42, 3780);
    if (f_grey)
        le32(h + 46, 256);
}

static void file_begin(uint32_t grey, uint32_t w, uint32_t rows)
{
    uint8_t h[54];
    struct ic_clock t;
    char *p = f_name;
    f_grey = grey; f_w = w; f_h = rows; f_rows = 0;
    card_n = 0;
    fh = -1;
    if (!cfg_save)
        return;
    ic_clock(&t);
    p = put(p, grey ? "C:\\IC-705\\FAX_" : "C:\\IC-705\\SSTV_");
    p = putn(p, t.year);
    p = put2(p, t.month);
    p = put2(p, t.day);
    *p++ = '_';
    p = put2(p, t.hour);
    p = put2(p, t.min);
    p = put2(p, t.sec);
    p = put(p, ".BMP");
    *p = 0;
    fh = ic_file_open(f_name, 1);
    if (fh < 0) {
        ic_log_u32("imagen.file_err", (uint32_t)fh);
        im_file_err = 1;
        return;
    }
    im_file_err = 0;
    header(h, rows);
    card_put(h, sizeof h);
    if (grey)
        for (uint32_t i = 0; i < 256u; i++) {
            uint8_t c[4] = { (uint8_t)i, (uint8_t)i, (uint8_t)i, 0 };
            card_put(c, 4);
        }
}

static void file_row(const uint8_t *p, uint32_t w)
{
    f_rows++;
    if (fh < 0)
        return;
    if (f_grey) {
        static const uint8_t zero[4];
        card_put(p, w);
        card_put(zero, row_bytes() - w);
    } else {
        uint8_t b[96];
        for (uint32_t x = 0; x < w; x += 32u) {
            for (uint32_t i = 0; i < 32u; i++) {
                b[3u * i] = p[3u * (x + i) + 2u];
                b[3u * i + 1u] = p[3u * (x + i) + 1u];
                b[3u * i + 2u] = p[3u * (x + i)];
            }
            card_put(b, sizeof b);
        }
    }
}

/* ---- la galeria: IMAGENES.TXT, una linea por imagen guardada (el SDK no deja ver que archivos hay) ---- */
#define GAL_N 64u                             /* las que se ven: las ultimas */
#define GAL_W 60u
static char (*gal)[GAL_W];
static volatile uint32_t gal_n, gal_i, gal_mal;          /* gal_n: lineas leidas en total; gal_i: 1 es la ultima */
static volatile int32_t ask_gal;
static char pend[GAL_W];                      /* la que acaba de llegar, a la espera de su FSKID */
static uint32_t pend_t;
static char fsk_call[FSK_MAX + 1u];
static const char IDX[] = "C:\\IC-705\\IMAGENES.TXT";

static uint32_t gal_hay(void) { return gal_n < GAL_N ? gal_n : GAL_N; }

static void gal_lee(void)
{
    char b[128];
    uint32_t n = 0;
    int k;
    const int f = ic_file_open(IDX, 0);
    if (f < 0 || !gal)
        return;
    while ((k = ic_file_read(f, b, sizeof b)) > 0)
        for (int i = 0; i < k; i++) {
            char *const l = gal[gal_n % GAL_N];
            if (b[i] == '\n' || b[i] == '\r') {
                l[n] = 0;
                gal_n += n > 8u;
                n = 0;
            } else if (n < GAL_W - 1u) {
                l[n++] = b[i];
            }
        }
    ic_file_close(f);
}

static void gal_cierra(void)
{
    if (!pend[0])
        return;
    if (fsk_call[0]) {
        strcat(pend, " DE ");
        strncpy(pend + strlen(pend), fsk_call, GAL_W - 3u - strlen(pend));
        pend[GAL_W - 3u] = 0;
    }
    if (gal)
        strcpy(gal[gal_n % GAL_N], pend);
    gal_n++;
    int f = ic_file_open(IDX, 2);
    if (f < 0)
        f = ic_file_open(IDX, 1);
    if (f >= 0) {
        strcat(pend, "\r\n");
        ic_file_write(f, pend, (uint32_t)strlen(pend));
        ic_file_close(f);
    }
    ic_log("imagen.indice");
    pend[0] = 0;
}

static void gal_apunta(void)                  /* "SSTV_20261226_120000.BMP 14230.0 Martin M1" */
{
    gal_cierra();
    char *p = put(pend, f_name + 10);
    *p++ = ' ';
    p = putn(p, (int32_t)(ic_frequency_hz() / 1000u));
    *p++ = '.';
    p = putn(p, (int32_t)(ic_frequency_hz() / 100u % 10u));
    *p++ = ' ';
    p = put(p, f_grey ? mode_name[im_mode] : im_name);
    *p = 0;
    pend_t = wr;
    fsk_call[0] = 0;
    if (f_grey)
        gal_cierra();
}

/* Cierra la imagen en curso. Con muy pocas filas no es una imagen: se borra. */
static void file_end(void)
{
    const uint32_t least = f_grey ? 24u : im_forced ? f_h / 2u : f_h / 8u;
    if (!f_rows)
        return;
    if (fh >= 0) {
        card_flush();
        if (fh >= 0) {
            uint8_t h[54];
            int ok = 1;
            if (f_rows != f_h) {
                header(h, f_rows);
                ok = ic_file_seek(fh, 0) == 0 && ic_file_write(fh, h, sizeof h) == (int)sizeof h;
            }
            ic_file_close(fh);
            fh = -1;
            if (f_rows < least) {
                ic_file_delete(f_name);
                ic_log("imagen.dropped");
            } else {
                ic_log(ok ? "imagen.saved" : "imagen.header_err");
                im_saved++;
                gal_apunta();
            }
        }
    }
    f_rows = 0;
}

/* ---- recepcion (hilo) ---- */
static uint8_t *dec;
static uint32_t dec_bytes;

static void on_colour(void *ctx, uint16_t y, const uint8_t *rgb, uint16_t w)
{
    (void)ctx;
    if (!f_rows) {
        pix_begin(0);
        im_images++;
        file_begin(0, w, im_total ? im_total : CH);
    }
    pix_colour(y, rgb, w);
    file_row(rgb, w);
}

static void on_grey(void *ctx, uint16_t y, const uint8_t *g, uint16_t w)
{
    (void)ctx;
    if (!f_rows) {
        pix_begin(1);
        im_images++;
        file_begin(1, w, 1);
    }
    pix_grey(y, g);
    file_row(g, w);
}

static void start_mode(void)
{
    file_end();
    Sstv_Stop();
    Wefax_Stop();
    im_forced = 0;
    im_force = -1;
    im_lines = im_total = im_state = 0;
    im_ppm = 0;
    im_name = "";
    gal_cierra();
    if (im_mode == M_SSTV)
        Sstv_Start(dec, dec_bytes, on_colour, 0);
    else
        Wefax_Start(dec, dec_bytes, on_grey, 0, mode_lpm[im_mode]);
    rd = wr;
}

static void feed(void)
{
    static float f[BLOCK];
    static uint32_t img;
    for (uint32_t i = 0; i < BLOCK; i++)
        f[i] = (float)ring[(rd + i) % RING] * (1.0f / 32768.0f);
    rd += BLOCK;
    if (im_mode == M_SSTV) {
        Sstv_Status_t s;
        Sstv_Status(&s);
        if (s.image_id != img || s.state == SSTV_ST_DONE || s.state == SSTV_ST_IDLE) {
            img = s.image_id;                 /* acabo o empezo otra: antes de que lleguen sus lineas */
            file_end();
        }
        im_total = s.lines_total;
        /* el FSKID empieza al acabar la ultima linea, y el receptor tarda un poco en darla por acabada */
        static uint32_t oye;
        if (s.state == SSTV_ST_RECEIVING && s.line + 4u >= s.lines_total) {
            if (!oye)
                Fsk_Empieza();
            oye = 12000u * 7u / BLOCK;
        }
        if (oye) {
            char c[FSK_MAX + 1u];
            oye--;
            if (Fsk_Oye(f, BLOCK, c)) {
                oye = 0;
                strcpy(fsk_call, c);
                ic_log("imagen.fskid");
                if (strlen(c) < sizeof foto_su)
                    strcpy(foto_su, c);           /* a quien contestar */
            }
        } else if (pend[0] && wr - pend_t > 24000u) {
            gal_cierra();
        }
        Sstv_IsrRx12k(f, (int)BLOCK);
        Sstv_Step(1000000u);
        Sstv_Status(&s);
        im_state = s.state;
        im_lines = s.line;
        im_level = s.level_pct;
        im_ppm = s.clock_ppm;
        im_name = s.mode_name;
    } else {
        Wefax_Status_t s;
        Wefax_IsrRx12k(f, (int)BLOCK);
        Wefax_Step(1000000u);
        Wefax_Status(&s);
        im_state = s.state;
        im_lines = s.line;
        im_level = s.level_pct;
        im_ppm = s.clock_ppm;
        if (s.state == WEFAX_DONE) {
            file_end();
            start_mode();                     /* queda a la espera del siguiente mapa; la imagen sigue en pantalla */
        }
    }
}

/* ---- transmision (hilo) ---- */
/* orden en que salen los modos al tocar: primero los de siempre */
static uint32_t le(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static int lee(int h, void *b, uint32_t n)       /* las lecturas pueden venir a trozos */
{
    uint8_t *p = (uint8_t *)b;
    while (n) {
        const int k = ic_file_read(h, p, n);
        if (k <= 0)
            return 0;
        p += k;
        n -= (uint32_t)k;
    }
    return 1;
}

/* SSTVTXn.BMP, de 24 o 32 bits sin comprimir y de cualquier tamano: se recorta a 5:4 por el centro y se reduce */
static int carga(uint32_t foto)
{
    char nombre[] = "C:\\IC-705\\SSTVTX0.BMP";
    uint8_t h[54];
    nombre[sizeof nombre - 6u] = (char)('0' + foto);
    const int f = ic_file_open(nombre, 0);
    if (f < 0)
        return 0;
    int ok = lee(f, h, sizeof h) && h[0] == 'B' && h[1] == 'M' && h[26] == 1;
    const uint32_t de = le(h + 10), w = le(h + 18), bits = h[28], forma = le(h + 30);
    const int32_t alto = (int32_t)le(h + 22);
    const uint32_t alt = alto < 0 ? 0u - (uint32_t)alto : (uint32_t)alto;
    ok = ok && (bits == 24u || bits == 32u) && (forma == 0 || (forma == 3u && bits == 32u)) && w >= 16u && alt >= 16u && alt <= 8192u && w <= CARD / (bits / 8u);
    if (ok) {
        const uint32_t paso = (w * bits / 8u + 3u) & ~3u, by = bits / 8u;
        const uint32_t cw = w * CH > alt * CW ? alt * CW / CH : w, ch = w * CH > alt * CW ? alt : w * CH / CW;
        const uint32_t x0 = (w - cw) / 2u, y0 = (alt - ch) / 2u;
        uint32_t tengo = 0xFFFFFFFFu;
        pix_begin(0);
        for (uint32_t k = 0; ok && k < CH && im_on && !ic_module_stopping(); k++) {
            const uint32_t d = alto < 0 ? k : CH - 1u - k;            /* en el orden del archivo */
            const uint32_t a = y0 + d * ch / CH;
            uint32_t b = y0 + (d + 1u) * ch / CH;
            if (b <= a)
                b = a + 1u;
            memset(acc, 0, sizeof acc);
            for (uint32_t y = a; ok && y < b; y++) {
                const uint32_t fila = alto < 0 ? y : alt - 1u - y;
                if (fila != tengo)
                    ok = ic_file_seek(f, de + fila * paso) >= 0 && lee(f, card, w * by);
                tengo = fila;
                for (uint32_t x = 0; ok && x < CW; x++) {
                    const uint32_t c = x0 + x * cw / CW;
                    uint32_t e = x0 + (x + 1u) * cw / CW;
                    if (e <= c)
                        e = c + 1u;
                    uint32_t s[3] = { 0, 0, 0 };
                    for (uint32_t i = c; i < e; i++)
                        for (uint32_t j = 0; j < 3u; j++)
                            s[j] += card[by * i + 2u - j];
                    for (uint32_t j = 0; j < 3u; j++)
                        acc[3u * x + j] += s[j] / (e - c);
                }
            }
            for (uint32_t i = 0; i < 3u * CW; i++)
                pix[3u * CW * d + i] = (uint8_t)(acc[i] / (b - a));
        }
        if (ok) {
            p_rows = CH;
            p_epoch++;
        }
    }
    ic_file_close(f);
    if (!ok)
        ic_log_u32("imagen.foto_mala", foto);
    return ok;
}

static void otra_foto(void)                      /* la siguiente que haya; dando la vuelta */
{
    uint32_t n = tx_foto;
    for (uint32_t k = 0; k < FOTOS && im_on && !ic_module_stopping(); k++) {
        n = n % FOTOS + 1u;
        if (carga(n)) {
            tx_foto = n;
            tx_sin_foto = 0;
            return;
        }
    }
    if (p_rows >= 32u && !p_grey)                 /* sin fotos en la SD: se queda la que habia */
        return;
    tx_foto = 0;
    tx_sin_foto = 1;
    pix_begin(0);
}

/* la imagen k de la galeria (1: la ultima), por el mismo camino que cuando llego */
static int gal_abre(uint32_t k)
{
    char n[48], *p = put(n, "C:\\IC-705\\");
    uint8_t h[54];
    const char *s = gal[(gal_n - k) % GAL_N];
    while (*s && *s != ' ' && p < n + sizeof n - 1u)
        *p++ = *s++;
    *p = 0;
    const int f = ic_file_open(n, 0);
    if (f < 0)
        return 0;
    int ok = lee(f, h, sizeof h) && h[0] == 'B' && h[1] == 'M';
    const uint32_t w = le(h + 18), gris = h[28] == 8, filas = 0u - le(h + 22), de = le(h + 10);
    const uint32_t paso = gris ? (w + 3u) & ~3u : 3u * w;
    ok = ok && (gris ? w == 2u * GW : h[28] == 24 && w >= CW && w <= 800u) && filas <= 8192u && ic_file_seek(f, de) >= 0;
    if (ok) {
        pix_begin(gris);
        for (uint32_t y = 0; y < filas && lee(f, card, paso) && tx_pag == 2u && !ask_gal && im_on && !ic_module_stopping(); y++) {
            if (gris) {
                pix_grey(y, card);
                continue;
            }
            for (uint32_t x = 0; x < w; x++) {
                const uint8_t c = card[3u * x];
                card[3u * x] = card[3u * x + 2u];
                card[3u * x + 2u] = c;
            }
            pix_colour(y, card, w);
        }
        p_epoch++;
    }
    ic_file_close(f);
    return ok;
}

static void gal_ve(int32_t d)                    /* d: 1 mas antigua, -1 mas nueva; las borradas en el PC se saltan */
{
    const uint32_t hay = gal_hay();
    uint32_t k = gal_i;
    for (uint32_t i = 0; i < hay; i++) {
        k = d > 0 ? (k < hay ? k + 1u : 1u) : k > 1u ? k - 1u : hay;
        gal_i = k;
        if (gal_abre(k)) {
            gal_mal = 0;
            return;
        }
    }
    gal_i = 0;
    gal_mal = 1;
    pix_begin(0);
}

static void transmision(void)
{
    static uint32_t estaba;
    Voz_Hilo();
    Men_Hilo();
    Pag_Hilo();
    if (tx_pag && !estaba) {
        start_mode();                            /* cierra el archivo de lo que se recibia */
        tx_foto = 0;
        tx_sin_foto = 0;
        if (tx_pag == 1u && (p_grey || p_rows < 32u))
            ask_foto = 1;
    }
    if (!tx_pag && estaba)
        start_mode();
    estaba = tx_pag;
    if (tx_pag) {
        rd = wr;
        if (ask_gal && tx_pag == 2u) {
            const int32_t d = ask_gal;
            ask_gal = 0;
            gal_ve(d);
        }
        if (ask_foto) {
            ask_foto = 0;
            if (voz_estado != VOZ_EMITE && !tx_quiere)
                otra_foto();
        }
    }
}

static void commands(void)
{
    if (ask_mode) {
        ask_mode = 0;
        im_mode = new_mode % M_N;
        start_mode();
    }
    if (ask_go) {
        ask_go = 0;
        if (im_mode == M_SSTV) {              /* automatico -> cada modo -> automatico */
            int32_t k = im_force + 1;
            file_end();
            if (k >= (int32_t)SSTV_MODE_COUNT)
                k = -1;
            im_force = k;
            im_forced = k >= 0;
            Sstv_ForceMode(k);
            if (k < 0)
                Sstv_Restart();
        } else if (im_state == WEFAX_IMAGE || im_state == WEFAX_PHASING) {
            Wefax_ForceStop();
            file_end();
            start_mode();
        } else {
            Wefax_ForceStart();
            im_forced = 1;
        }
    }
    if (ask_shift >= 0) {
        const uint32_t k = (uint32_t)ask_shift;
        ask_shift = -1;
        if (im_mode != M_SSTV && im_forced && im_state == WEFAX_IMAGE)
            Wefax_Nudge((int32_t)(k * (720000u / mode_lpm[im_mode]) / 1000u));
    }
}

void on_audio(const int16_t *x)
{
    int16_t *const r = ring;
    if (!r || !im_on)
        return;
    uint32_t w = wr, k = dec_n;
    int32_t sum = dec_sum;
    for (uint32_t i = 0; i < IC_AUDIO_RX_BLOCK; i++) {
        sum += x[i];
        if (++k == 4u) {
            r[w++ % RING] = (int16_t)(sum / 4);
            sum = 0;
            k = 0;
        }
    }
    dec_sum = sum;
    dec_n = k;
    wr = w;
}

static void worker(void *arg)
{
    (void)arg;
    uint32_t was_on = 0;
    int16_t *const mem = (int16_t *)ic_alloc(RING * sizeof(int16_t));
    dec_bytes = Sstv_WorkBytes() > Wefax_WorkBytes() ? Sstv_WorkBytes() : Wefax_WorkBytes();
    dec = (uint8_t *)ic_alloc(dec_bytes);
    pix = (uint8_t *)ic_alloc(PIX);
    card = (uint8_t *)ic_alloc(CARD);
    im_mem_ok = mem && dec && pix && card;
    ic_settings_load();
    cfg_save = (uint32_t)ic_setting_int("save");
    Men_Carga();
    gal = ic_alloc(GAL_N * GAL_W);
    gal_lee();
    Pag_Carga();
    im_mode = (uint32_t)ic_setting_int("mode") % M_N;
    if (im_mem_ok)
        ring = mem;
    else
        ic_log("imagen.no_memory");
    im_ready = 1;
    ic_log("imagen.ready");
    for (;;) {
        const uint32_t on = im_on && im_mem_ok;
        if (ic_module_stopping()) {
            if (im_mem_ok) {
                file_end();
                gal_cierra();
            }
            Voz_Cierra();
            ic_log("imagen.worker_done");
            return;
        }
        if (on && !was_on)
            start_mode();
        if (!on && was_on) {
            file_end();
            gal_cierra();
            Voz_Cierra();
        }
        was_on = on;
        if (on) {
            commands();
            transmision();
            if (wr - rd > RING - 1024u) {     /* la SD tardo demasiado: se pierde audio */
                rd = wr - RING / 2u;
                im_lost++;
            }
            while (wr - rd >= BLOCK && im_on && !tx_pag && !ask_mode && !ask_go && !ic_module_stopping())
                feed();
        }
        ic_sleep_ms(20);
    }
}

/* ---- pantalla ---- */
struct view { uint32_t x, y, w, h, step, ox, oy; };      /* step: puntos de la copia por punto de pantalla, 16.16 */
static uint32_t started, touching, ui_ok, shown, epoch, ticks, frame_dirty = 1, info_dirty = 1, btn_dirty = 1;
static uint32_t row_cur, v_epoch, v_full, v_zoom, v_oy, v_ox, grabbed, pan_x, pan_y, pan_follow = 1;
static uint32_t down_x, down_y, last_x, last_y, moved;

static uint32_t src_w(void) { return p_grey ? GW : CW; }

static void view_get(struct view *v)
{
    const uint32_t full = im_full;
    v->x = 0;
    v->ox = 0;
    v->y = full ? (p_grey ? 0u : 8u) : TOP + 2u;
    if (p_grey) {
        v->w = full ? 320u : 200u;
        v->h = full ? 272u : 118u;
        v->step = full && zoom ? 65536u : (GW << 16) / v->w;
    } else {
        v->h = full ? CH : 118u;
        v->w = full ? CW : 147u;
        v->step = full ? 65536u : (CH << 16) / v->h;
    }
    const uint32_t vis = (uint32_t)((uint64_t)v->h * v->step >> 16), rows = p_rows;
    v->oy = 0;
    if (full && zoom && p_grey) {
        v->ox = pan_x;
        if (pan_follow)
            v->oy = rows > vis ? (rows - vis + 63u) / 64u * 64u : 0u;     /* a saltos: no redibujar todo por fila */
        else
            v->oy = pan_y;
    } else if (rows > vis) {
        v->oy = (rows - vis + vis / 4u - 1u) / (vis / 4u) * (vis / 4u);
    }
}

/* un punto de pantalla: la media del cuadrado de la copia que le toca */
static uint32_t sample(const struct view *v, uint32_t x, uint32_t y)
{
    uint32_t x0 = v->ox + (x * v->step >> 16), x1 = v->ox + ((x + 1u) * v->step >> 16);
    uint32_t y0 = v->oy + (y * v->step >> 16), y1 = v->oy + ((y + 1u) * v->step >> 16);
    uint32_t r = 0, g = 0, b = 0, n = 0;
    if (x1 <= x0) x1 = x0 + 1u;
    if (y1 <= y0) y1 = y0 + 1u;
    if (x1 > src_w()) x1 = src_w();
    if (y1 > p_rows) y1 = p_rows;
    for (uint32_t j = y0; j < y1; j++)
        for (uint32_t i = x0; i < x1; i++, n++) {
            if (p_grey) {
                const uint8_t q = pix[GB * j + i / 2u];
                g += i & 1u ? q & 15u : q >> 4;
            } else {
                const uint8_t *c = tx_pag == 1u ? Pag_Capa(i, j) : 0;
                c = c ? c : pix + 3u * (CW * j + i);
                r += c[0]; g += c[1]; b += c[2];
            }
        }
    if (!n)
        return IC_COL_BG;
    if (p_grey)
        return 0xFF000000u | (g + n / 2u) / n * 0x111111u;
    /* la capa tiene 256 colores: 5 x 6 x 5 niveles con tramado ordenado */
    static const uint8_t bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    const uint32_t t = 2u * bayer[(y & 3u) * 4u + (x & 3u)] + 1u;           /* 1..31 de 32 */
    r = (r * 4u * 32u / n + t * 255u) / (255u * 32u);
    g = (g * 5u * 32u / n + t * 255u) / (255u * 32u);
    b = (b * 4u * 32u / n + t * 255u) / (255u * 32u);
    return 0xFF000000u | (r > 4u ? 255u : r * 255u / 4u) << 16 | (g > 5u ? 255u : g * 51u) << 8 | (b > 4u ? 255u : b * 255u / 4u);
}

static void image_row(const struct view *v, uint32_t y)
{
    uint32_t x = 0;
    while (x < v->w) {
        const uint32_t c = sample(v, x, y), x0 = x;
        do x++; while (x < v->w && sample(v, x, y) == c);
        ic_gfx_fill(v->x + x0, v->y + y, x - x0, 1, c);
    }
}

/* unas filas mas; 1 mientras quede algo por pintar */
static int image(uint32_t n)
{
    struct view v;
    view_get(&v);
    if (v_epoch != p_epoch || v_full != im_full || v_zoom != zoom || v_oy != v.oy || v_ox != v.ox) {
        v_epoch = p_epoch; v_full = im_full; v_zoom = zoom; v_oy = v.oy; v_ox = v.ox;
        row_cur = 0;
    }
    const uint32_t rows = p_rows > v.oy ? p_rows - v.oy : 0u;
    uint32_t end = (uint32_t)(((uint64_t)rows << 16) / v.step);
    if (end > v.h)
        end = v.h;
    if (!row_cur)
        ic_gfx_fill(v.x, v.y, im_full ? 320u : 204u, v.h, IC_COL_BG);
    for (; n && row_cur < end; n--)
        image_row(&v, row_cur++);
    return row_cur < end;
}

static const char *state_text(void)
{
    if (im_mode == M_SSTV)
        switch (im_state) {
        case SSTV_ST_VIS: return T("CABECERA", "HEADER");
        case SSTV_ST_SYNC: return T("BUSCANDO", "SEARCHING");
        case SSTV_ST_RECEIVING: return T("RECIBIENDO", "RECEIVING");
        default: return T("ESPERANDO", "WAITING");
        }
    switch (im_state) {
    case WEFAX_START_TONE: return T("TONO INICIO", "START TONE");
    case WEFAX_PHASING: return T("SINCRONIZA", "PHASING");
    case WEFAX_IMAGE: return T("RECIBIENDO", "RECEIVING");
    default: return T("ESPERANDO", "WAITING");
    }
}

static void lines_text(char *b)
{
    char *p = put(b, T("LIN ", "LINE "));
    p = putn(p, (int32_t)im_lines);
    if (im_mode == M_SSTV && im_total) {
        *p++ = '/';
        p = putn(p, (int32_t)im_total);
    }
    *p = 0;
}

static void info_gal(uint32_t all)
{
    static uint32_t era;
    const uint32_t ahora = gal_i << 1 | gal_mal << 16 | gal_n << 17 | 1u;
    char b[32], *p;
    if (!all && ahora == era)
        return;
    era = ahora;
    ic_gfx_fill(330, 4, 150, 116, IC_COL_BG);
    ic_gfx_text(330, 4, T("GALERIA", "GALLERY"), 2, IC_COL_TEXT);
    if (!gal_i) {
        ic_gfx_text(330, 24, gal_mal ? T("NO HAY FOTOS", "NO PICTURES") : T("CARGANDO", "LOADING"), 2, IC_COL_TEXT_SUB);
        return;
    }
    p = putn(b, (int32_t)gal_i);
    p = put(p, T(" DE ", " OF "));
    p = putn(p, (int32_t)gal_hay());
    *p = 0;
    ic_gfx_text(330, 24, b, 2, IC_COL_TEXT_SUB);
    const char *s = gal[(gal_n - gal_i) % GAL_N], *d = strchr(s, '_');
    if (d && strlen(d) >= 16u) {                          /* _AAAAMMDD_HHMMSS */
        const char f[] = { d[7], d[8], '/', d[5], d[6], ' ', d[10], d[11], ':', d[12], d[13], 0 };
        ic_gfx_text(330, 46, f, 2, IC_COL_TEXT);
    }
    s = strchr(s, ' ');                                   /* lo demas, a trozos de doce letras */
    for (uint32_t y = 68; s && *s && y < 120u; y += 18u) {
        uint32_t n = 0, corte = 0;
        while (*s == ' ')
            s++;
        for (; s[n] && n < 12u; n++)
            corte = s[n] == ' ' ? n : corte;
        if (s[n] && s[n] != ' ' && corte)
            n = corte;
        memcpy(b, s, n);
        b[n] = 0;
        ic_gfx_text(330, y, b, 2, IC_COL_TEXT);
        s += n;
    }
}

static void info_tx(uint32_t all)
{
    static char era[24];
    if (tx_pag == 2u) {
        info_gal(all);
        return;
    }
    char b[32], *p;
    const uint32_t emite = voz_estado == VOZ_EMITE, seg = Stx_Dura(tx_modo) / 8000u;
    const char *mal = Voz_Texto();
    if (emite) {
        const uint32_t k = tx_total ? voz_n / (tx_total / 100u + 1u) : 0u;
        p = put(b, "TX ");
        p = putn(p, (int32_t)k);
        p = put(p, "%");
        *p = 0;
    } else {
        p = put(b, tx_quiere ? T("PREPARA SD", "PREPARING SD") : mal[0] ? (strlen(mal) > 12u ? T("NO SALE", "NO TX") : mal) : tx_sin_foto ? T("SIN FOTO", "NO PICTURE")
                   : p_rows < 32u ? T("CARGANDO", "LOADING") : T("LISTA", "READY"));
        *p = 0;
    }
    if (!all && !strcmp(b, era))
        return;
    strcpy(era, b);
    ic_gfx_fill(330, 4, 150, 80, IC_COL_BG);
    ic_gfx_text(330, 4, T("EMITIR SSTV", "SEND SSTV"), 2, IC_COL_TEXT);
    ic_gfx_text(330, 24, b, 2, emite ? IC_COL_ORANGE : mal[0] || tx_sin_foto ? IC_COL_WARN : IC_COL_TEXT_SUB);
    p = put(b, T("DURA ", "TAKES "));
    p = putn(p, (int32_t)seg);
    p = put(p, " s");
    *p = 0;
    ic_gfx_text(330, 44, b, 2, IC_COL_TEXT);
    if (tx_sin_foto)
        ic_gfx_text(330, 66, T("SSTVTX1.BMP EN LA SD", "SSTVTX1.BMP ON THE SD"), 1, IC_COL_TEXT_SUB);
    else if (mal[0])
        ic_gfx_text(330, 66, mal, 1, IC_COL_WARN);
}

static void info(uint32_t all)
{
    static uint32_t was[8];
    const uint32_t now[8] = { im_full ? ic_frequency_hz() / 10u : 0u, im_mode | im_state << 4 | im_forced << 8 | im_file_err << 9,
                              im_lines, im_total, im_level, (uint32_t)im_ppm, im_saved, (uint32_t)(uintptr_t)im_name };
    char b[48], *p;
    if (tx_pag) {
        info_tx(all);
        was[0] = 0xFFFFFFFFu;
        return;
    }
    if (!all && !memcmp(was, now, sizeof was))
        return;
    memcpy(was, now, sizeof was);
    const uint32_t x = im_full ? 330u : 212u, w = 480u - x;
    uint32_t y = im_full ? 4u : TOP + 4u;
    ic_gfx_fill(x, y, w, im_full ? 116u : 84u, IC_COL_BG);
    if (!im_mem_ok) {
        ic_gfx_text(x, y, T("SIN MEMORIA", "NO MEMORY"), 2, IC_COL_WARN);
        return;
    }
    if (im_full) {
        const uint32_t f = ic_frequency_hz();
        p = putn(b, (int32_t)(f / 1000u));
        *p++ = '.';
        p = put2(p, f / 10u % 100u);
        *p = 0;
        ic_gfx_text(x, y, b, 2, IC_COL_TEXT);
        y += 20u;
    }
    p = put(b, im_mode == M_SSTV && im_name[0] ? im_name : mode_name[im_mode]);
    *p = 0;
    ic_gfx_text(x, y, b, 2, im_forced ? IC_COL_WARN : IC_COL_TEXT);
    ic_gfx_text(x, y + 20u, state_text(), 2, IC_COL_TEXT_SUB);
    lines_text(b);
    ic_gfx_text(x, y + 40u, b, 2, IC_COL_TEXT);
    p = put(b, T("NIVEL ", "LEVEL "));
    p = putn(p, (int32_t)im_level);
    p = put(p, T("%  RELOJ ", "%  CLOCK "));
    p = putn(p, im_ppm);
    p = put(p, "ppm");
    *p = 0;
    ic_gfx_text(x, y + 62u, b, 1, IC_COL_TEXT_SUB);
    if (im_file_err) {
        ic_gfx_text(x, y + 74u, T("LA SD NO GUARDA", "SD NOT SAVING"), 1, IC_COL_WARN);
    } else {
        p = put(b, T("GUARDADAS ", "SAVED "));
        p = putn(p, (int32_t)im_saved);
        *p = 0;
        ic_gfx_text(x, y + 74u, b, 1, IC_COL_TEXT_SUB);
    }
}

/* botones. Pequena: 0 modo, 1 ver, 2 menu. Entera: 0 modo, 1 auto / empezar, 2 volver, 3 zoom o transmitir */
static const struct { uint16_t x, y, w, h; } btn_s[3] = { { 212, BAR_Y, 84, BAR_H }, { 300, BAR_Y, 110, BAR_H }, { 414, BAR_Y, 62, BAR_H } },
                                             btn_f[5] = { { 330, 124, 146, 32 }, { 330, 160, 146, 32 }, { 330, 232, 146, 36 },
                                                          { 330, 196, 146, 32 }, { 330, 88, 146, 32 } };        /* 4: los textos de la foto */

static const char *go_text(void)
{
    if (im_mode == M_SSTV)
        return im_force < 0 ? "AUTO" : Sstv_ModeName(im_force);
    return im_state == WEFAX_IMAGE || im_state == WEFAX_PHASING ? T("PARAR", "STOP") : T("EMPEZAR", "START");
}

static uint32_t n_botones(void) { return !im_full ? 3u : tx_pag == 1u ? 5u : 4u; }
static int tres(void) { return p_grey ? tx_pag != 2u || gal_i : tx_pag == 2u ? gal_i != 0 : tx_pag || im_mode == M_SSTV; }

static void buttons(void)
{
    char foto[] = "FOTO 0";                      /* o "PICT 0" */
    const uint32_t emite = tx_quiere || voz_estado == VOZ_EMITE;
    const char *t[5] = { mode_name[im_mode], go_text(), T("VOLVER", "BACK"), im_mode == M_SSTV ? T("TRANSMITIR", "TRANSMIT") : zoom ? T("MAPA ENTERO", "WHOLE MAP") : T("AMPLIAR", "ZOOM"), foto_txt ? T("TEXTO: SI", "TEXT: ON") : T("TEXTO", "TEXT") };
    if (tx_pag == 2u) {
        t[0] = T("ANTERIOR", "OLDER");
        t[1] = T("SIGUIENTE", "NEWER");
        t[3] = p_grey ? t[3] : T("ENVIAR", "SEND THIS");
        if (p_grey)
            t[3] = zoom ? T("MAPA ENTERO", "WHOLE MAP") : T("AMPLIAR", "ZOOM");
    } else if (tx_pag) {
        if (idioma)
            memcpy(foto, "PICT", 4);
        foto[5] = (char)('0' + tx_foto);
        t[0] = tx_foto ? foto : T("RECIBIDA", "RECEIVED");
        t[1] = Sstv_ModeName((int32_t)tx_modo);
        t[3] = emite ? T("PARAR", "STOP") : T("EMITIR", "SEND");
    }
    if (!im_full) {
        t[1] = T("VER", "OPEN");
        t[2] = "MENU";
    }
    if (im_full)
        ic_gfx_fill(326, tx_pag == 1u ? 84u : 122u, 154, tx_pag == 1u ? 188u : 150u, IC_COL_BG);
    else
        ic_gfx_fill(208, BAR_Y - 1u, 272, 272u - (BAR_Y - 1u), IC_COL_BG);
    for (uint32_t i = 0; i < n_botones(); i++) {
        if (i == 3u && !tres())
            break;
        if (im_full)
            ic_ui_button(btn_f[i].x, btn_f[i].y, btn_f[i].w, btn_f[i].h, IC_BTN_DARK, i == 3u && tx_pag == 1u && emite ? IC_STATE_ON_ORANGE : IC_STATE_NORMAL, t[i], 0);
        else
            ic_ui_button(btn_s[i].x, btn_s[i].y, btn_s[i].w, btn_s[i].h, IC_BTN_DARK, IC_STATE_NORMAL, t[i], 0);
    }
}

static void go_full(uint32_t on)
{
    im_full = on;
    tx_pag = 0;
    if (!on)
        zoom = 0;
    pan_follow = 1;
    pan_x = 0;
    frame_dirty = 1;
}

/* ---- transmision (hilo de pantalla) ---- */
static uint32_t quiere_tx;

static void emision(void)
{
    Voz_Tick();
    if (!tx_quiere)
        return;
    if (!im_on || tx_pag != 1u || voz_estado == VOZ_NADA) {
        tx_quiere = 0;
    } else if (voz_estado == VOZ_LISTA) {
        tx_quiere = 0;
        Pag_Prepara();
        stx_capa = Pag_Capa;
        tx_total = Stx_Init(tx_modo, pix, p_rows) + VOZ_PRE;
        Voz_Empieza(Stx_Muestra, tx_total / 8000u + 3u);
    }
}

static void emite_o_para(void)
{
    if (tx_quiere || voz_estado == VOZ_EMITE) {
        tx_quiere = 0;
        Voz_Para();
    } else if (quiere_tx = 1, Men_Pide()) {
        return;                                  /* al acabar de ponerlo, sigue */
    } else if (!tx_sin_foto && p_rows >= 32u && !p_grey && !ask_foto) {
        stx_fskid = foto_fsk ? mi_call : "";
        const uint32_t s = (Stx_Dura(tx_modo) + VOZ_PRE) / 8000u + 3u;
        Voz_Pide((s + 29u) / 30u * 30u);
        tx_quiere = 1;
    }
    quiere_tx = 0;
}

static void press_tx(uint32_t i)
{
    const uint32_t emite = tx_quiere || voz_estado == VOZ_EMITE;
    if (i == 4u && !emite) {
        Men_Abre(MP_FOTO);
    } else if (i == 0 && !emite) {
        ask_foto = 1;
    } else if (i == 1u && !emite) {
        Men_Abre(MP_MODOS);
    } else if (i == 2u) {
        tx_quiere = 0;
        Voz_Para();
        tx_pag = 0;
        frame_dirty = 1;
    } else if (i == 3u) {
        emite_o_para();
    }
    btn_dirty = info_dirty = 1;
}

/* ---- el menu ---- */
static const char *const ay_es[] = {
    "RECIBE FOTOS (SSTV) Y MAPAS DEL TIEMPO", "(FAX) Y LOS GUARDA EN LA SD. GALERIA:", "PARA VERLOS. HORARIOS DE FAX: QUE TOCA.",
    "BOTON DEL MODO: SSTV O FAX.",
    "MENU, BANDA: CAMBIA LA FRECUENCIA.", "VER: PANTALLA ENTERA. CON EL FAX, LO",
    "EMPIEZA A MANO Y AMPLIA EL MAPA.", "TRANSMITIR: LA ULTIMA RECIBIDA O TUS",
    "FOTOS SSTVTX1.BMP A SSTVTX9.BMP DE LA", "CARPETA IC-7300 DE LA SD.", 0 };
static const char *const ay_en[] = {
    "RECEIVES PICTURES (SSTV) AND WEATHER", "MAPS (FAX), SAVED ON THE SD. GALLERY:", "TO SEE THEM. FAX SCHEDULES: WHAT IS ON.",
    "MODE BUTTON: SSTV OR FAX.",
    "MENU, BAND: CHANGES THE FREQUENCY.", "OPEN: FULL SCREEN. FOR FAX, START BY",
    "HAND AND ZOOM INTO THE MAP.", "TRANSMIT: THE LAST ONE RECEIVED, OR",
    "YOUR SSTVTX1.BMP TO SSTVTX9.BMP IN THE", "IC-7300 FOLDER OF THE SD CARD.", 0 };
const Men_App men_app = { { ay_es, ay_en }, 1, 0 };
static const Men_Banda b_sstv[] = { { "80 M", 3730000, MEN_LSB }, { "40 M", 7165000, MEN_LSB }, { "20 M", 14230000, MEN_USB }, { "15 M", 21340000, MEN_USB }, { "10 M", 28680000, MEN_USB } },
    /* el fax: la frecuencia publicada menos 1,9 kHz */
    b_fax[] = { { "DWD 3855", 3853100, MEN_USB }, { "DWD 7880", 7878100, MEN_USB }, { "DWD 13882", 13880600, MEN_USB }, { "GYA 2618", 2616600, MEN_USB },
    { "GYA 4610", 4608100, MEN_USB }, { "GYA 8040", 8038100, MEN_USB }, { "GYA 11086", 11084600, MEN_USB } };
uint32_t Men_Bandas(const Men_Banda **b)
{
    *b = im_mode == M_SSTV ? b_sstv : b_fax;
    return im_mode == M_SSTV ? (uint32_t)(sizeof b_sstv / sizeof *b_sstv) : (uint32_t)(sizeof b_fax / sizeof *b_fax);
}
uint32_t Men_Modos(const char *const **n)         /* en la pagina de transmitir, los quince de SSTV */
{
    static const char *sstv[SSTV_MODE_COUNT];
    for (uint32_t i = 0; i < SSTV_MODE_COUNT; i++)
        sstv[i] = Sstv_ModeName((int32_t)i);
    *n = tx_pag == 1u ? sstv : mode_name;
    return tx_pag == 1u ? (uint32_t)SSTV_MODE_COUNT : (uint32_t)M_N;
}
uint32_t Men_ModoActual(void) { return tx_pag == 1u ? tx_modo : im_mode; }
const char *Men_Extra(uint32_t k) { return k ? T("GALERIA", "GALLERY") : im_mode == M_SSTV ? T("TRANSMITIR", "TRANSMIT") : T("HORARIOS DE FAX", "FAX SCHEDULES"); }
void on_launch(void);
static void a_transmitir(void);

static void del_menu(int r)
{
    if (Pag_Menu(r))
        return;
    if (r == MEN_MODO && tx_pag == 1u) {
        if (!tx_quiere && voz_estado != VOZ_EMITE)
            tx_modo = men_valor;
    } else if (r == MEN_MODO) {
        new_mode = men_valor;
        ask_mode = new_mode != im_mode;
    } else if (r == MEN_EXTRA2) {
        go_full(1);
        tx_pag = 2;
        gal_i = gal_mal = 0;
        ask_gal = 1;
    } else if (r == MEN_EXTRA && im_mode != M_SSTV) {
        Men_Abre(MP_HORAS);
    } else if (r == MEN_EXTRA) {
        go_full(1);
        a_transmitir();
    } else if (r == MEN_APAGA) {
        on_launch();
    } else if (r == MEN_DATOS && quiere_tx && tx_pag == 1u) {
        emite_o_para();
    }
    if (!Men_Abierto())
        quiere_tx = 0;
}

void on_tick(void)
{
    emision();
    if (!started) {
        started = 1;
        ui_ok = (uint32_t)ic_overlay_open(0, 272);
        ic_log_u32("imagen.thread", ic_thread_start(worker, 0, 8192));
    }
    if (!im_ready || !ui_ok || ic_launcher_open())
        return;
    if (ic_launcher_epoch() != epoch) {
        epoch = ic_launcher_epoch();
        frame_dirty = 1;
    }
    static uint32_t menu_era;
    if (Men_Pantalla(im_on, &shown, &frame_dirty)) {
        menu_era = 1;
        return;
    }
    if (menu_era)                             /* el menu devolvio el mando a la radio: si toca, se vuelve a coger abajo */
        menu_era = grabbed = 0;
    if (!im_on || (im_hidden && !im_full)) {
        if (shown)
            ic_overlay_show(0);
        if (grabbed)
            ic_input_grab(0);
        grabbed = shown = 0;
        frame_dirty = 1;
        if (!im_on)
            im_full = 0;
        return;
    }
    if (grabbed && !ic_input_grabbed()) {     /* EXIT dos veces: el cargador solto el mando */
        grabbed = 0;
        go_full(0);
    }
    if (im_full != grabbed) {
        ic_input_grab((int)im_full);
        grabbed = im_full;
    }
    if (ic_text_pending())                    /* los rotulos los escribe la radio un poco despues: antes de repintar, que acabe */
        return;
    if (frame_dirty) {                        /* a oscuras mientras se compone */
        if (shown)
            ic_overlay_show(0);
        shown = 0;
        ic_gfx_fill(0, im_full ? 0u : TOP, 480, im_full ? 272u : 120u, IC_COL_BG);
        if (!im_full)
            ic_gfx_fill(0, TOP, 480, 1, IC_COL_FRAME);
        row_cur = 0;
        frame_dirty = 0;
        info(1);
        buttons();
        ic_overlay_window(im_full ? 0u : TOP, im_full ? 272u : 120u);
        ic_overlay_show(1);
        shown = 1;
        return;
    }
    if (++ticks >= 25u) {
        ticks = 0;
        info_dirty = 1;
    }
    static uint32_t seen;                     /* lo que cambia el texto de los botones */
    const uint32_t now = im_mode | im_state << 2 | (uint32_t)(im_force + 1) << 6 | (gal_i != 0) << 11 | zoom << 16 | p_grey << 17 | tx_foto << 19 |
                         (tx_quiere || voz_estado == VOZ_EMITE) << 23 | tx_modo << 24 | tx_sin_foto << 28 | tx_pag << 29;
    static uint32_t letrero;
    if (letrero != pag_cambio + (tx_pag == 1u)) {         /* el letrero, sobre la foto que ya esta en pantalla */
        letrero = pag_cambio + (tx_pag == 1u);
        Pag_Prepara();
        p_epoch++;
    }
    if (now != seen) {
        seen = now;
        btn_dirty = info_dirty = 1;
    }
    static uint32_t vuelta, pintados;                 /* los rotulos los escribe la radio un poco despues: dos seguidos se encimarian */
    if (++vuelta, btn_dirty && vuelta - pintados >= 8u) {
        btn_dirty = 0;
        pintados = vuelta;
        buttons();
    } else if (info_dirty) {
        info_dirty = 0;
        info(0);
    } else {
        image(4);
    }
}

static void a_transmitir(void)
{
    for (uint32_t k = 0; k < SSTV_MODE_COUNT && im_name[0]; k++)
        if (im_name == Sstv_ModeName((int32_t)k))
            tx_modo = k;                      /* en el modo de lo ultimo que se ha recibido */
    tx_pag = 1;
    frame_dirty = 1;
}

static void press_gal(uint32_t i)
{
    if (i < 2u) {
        ask_gal = i ? -1 : 1;
        zoom = 0;
    } else if (i == 2u) {
        go_full(0);
    } else if (p_grey) {
        zoom = !zoom;
        pan_follow = 0;
        pan_x = (GW - 320u) / 2u;
        pan_y = 0;
    } else {
        a_transmitir();
    }
    btn_dirty = info_dirty = 1;
}

static void press(uint32_t i)
{
    if (tx_pag == 2u) {
        press_gal(i);
        return;
    }
    if (tx_pag) {
        press_tx(i);
        return;
    }
    if (!im_full && i) {
        if (i == 1u)
            go_full(1);
        else
            Men_Abre(MP_MENU);
        return;
    }
    if (i == 3u && im_mode == M_SSTV) {
        a_transmitir();
        return;
    }
    if (i == 0)
        Men_Abre(MP_MODOS);
    else if (i == 1)
        ask_go = 1;
    else if (i == 2)
        go_full(0);
    else {
        zoom = !zoom;
        pan_follow = 1;
        pan_x = (GW - 320u) / 2u;
    }
    btn_dirty = 1;
}

void on_touch(void)
{
    uint32_t x, y;
    const int t = ic_touch(&x, &y);
    const int down = t && !touching, up = !t && touching;
    touching = (uint32_t)t;
    if (!im_on || (im_hidden && !im_full && !Men_Abierto()) || ic_launcher_open() || ic_ui_mode_list_open())
        return;
    if (Men_Abierto()) {
        if (down && shown)
            del_menu(Men_Toca(x, y));
        return;
    }
    if (down) {
        down_x = last_x = x;
        down_y = last_y = y;
        moved = 0;
        for (uint32_t i = 0; i < n_botones(); i++) {
            const uint32_t bx = im_full ? btn_f[i].x : btn_s[i].x, by = im_full ? btn_f[i].y : btn_s[i].y;
            const uint32_t bw = im_full ? btn_f[i].w : btn_s[i].w, bh = im_full ? btn_f[i].h : btn_s[i].h;
            if (x >= bx && x < bx + bw && y >= by && y < by + bh + (im_full ? 0u : 2u) && (i != 3u || tres())) {
                press(i);
                return;
            }
        }
    } else if (t && im_full && zoom && p_grey && down_x < 320u) {          /* arrastrar el mapa ampliado */
        const int32_t dx = (int32_t)last_x - (int32_t)x, dy = (int32_t)last_y - (int32_t)y;
        if (dx > 7 || dx < -7 || dy > 7 || dy < -7) {
            int32_t nx = (int32_t)pan_x + dx, ny = (int32_t)(pan_follow ? v_oy : pan_y) + dy;
            const int32_t mx = (int32_t)(GW - 320u), my = p_rows > 272u ? (int32_t)p_rows - 272 : 0;
            pan_x = (uint32_t)(nx < 0 ? 0 : nx > mx ? mx : nx);
            pan_y = (uint32_t)(ny < 0 ? 0 : ny > my ? my : ny);
            pan_follow = 0;
            last_x = x;
            last_y = y;
            moved = 1;
        }
    } else if (up && im_full && !zoom && p_grey && im_forced && down_x < 320u && !moved) {
        ask_shift = (int32_t)(down_x * 1000u / 320u);     /* fax empezado a mano: el toque marca el borde del mapa */
        down_x = 480u;
    }
}

uint32_t on_key(uint32_t k)
{
    static uint32_t prev;
    const uint32_t edge = k && k != prev;
    prev = k;
    if (!im_on || (!im_full && !Men_Abierto()))
        return k;
    if (edge && k == IC_KEY_EXIT) {
        if (Men_Abierto())
            Men_Exit();
        else if (tx_pag)
            press(2);
        else
            go_full(0);
    }
    return 0;
}

/* La radio dibuja algo suyo en esa zona (menus, espectro): nos apartamos. */
void on_flip(const uint32_t *next)
{
    if (!im_on || im_full || Men_Abierto() || !next || !*next || ic_ui_mode_list_open())
        return;
    const uint16_t *fb = (const uint16_t *)*next;
    const uint16_t bg = ic_screen_background(fb);
    uint32_t busy = 0;
    for (uint32_t y = TOP + 4u; y < 272u && !busy; y += 24u)
        busy = (uint32_t)ic_screen_row_drawn(fb, y, bg);
    im_hidden = busy;
}

void on_launch(void)
{
    im_on = !im_on;
    ic_log(im_on ? "imagen.on" : "imagen.off");
}

void on_stop(void)
{
    im_on = 0;
    Voz_Para();
    ic_input_grab(0);
    ic_log("imagen.stop");
}
