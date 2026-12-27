/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ARCHIVOS, ver cada tipo de archivo */
#include "archivos.h"
#define SON_RICO
#include "../../comun/sonido.h"
enum { VI_NADA, VI_IMG, VI_SON, VI_LOG, VI_TAB, VI_TXT, VI_HEX, VI_ROE };
int v_que;
static char vruta[RUTA];
static uint32_t tam, leidos, desde;                      /* lo que hay en grande, y desde que byte */
static Lista vl;
static char vbusca[24];
static const char *nombre(void) { return Base(vruta); }
static char *G(void) { return (char *)grande; }
static int abajo;                                        /* el dedo empezo en la cabecera */

static int lee(uint32_t max, uint32_t de)
{
    const int f = ic_file_open(vruta, 0);
    if (f < 0) { Error_SD(f); return 0; }
    desde = de;
    if (de) ic_file_seek(f, de);
    leidos = 0;
    for (int r; leidos < max; leidos += (uint32_t)r) { const uint32_t q = max - leidos; if ((r = ic_file_read(f, grande + leidos, q > 32768u ? 32768u : q)) <= 0) break; }
    ic_file_close(f);
    grande[leidos] = 0;
    return 1;
}

/* ================= fotos ================= */
static int iw, ih, iw0, ih0, zoom, ix, iy, i_mal, barras, tx, ty, tx0, ty0, mueve;      /* zoom: 0 entera, 1 punto a punto, 2, 3: x2, x4 */
static uint8_t cubo[6 * 7 * 5], grises[64];
static int gris;                                         /* foto sin color: 64 grises en vez del cubo */
static uint32_t t_toque;
static int para_foto(void) { return Mr_Apretada(12); }
static void colores_foto(void) { if (gris) { for (uint32_t i = 0; i < 64u; i++) grises[i] = L_color(0xFF000000u | (i << 2 | i >> 4) * 0x10101u); (void)C(0xFFFFFF); return; } for (int r = 0; r < 6; r++) for (int g = 0; g < 7; g++) for (int b = 0; b < 5; b++) cubo[(r * 7 + g) * 5 + b] = L_color(0xFF000000u | (uint32_t)(r * 255 / 5) << 16 | (uint32_t)(g * 255 / 6) << 8 | (uint32_t)(b * 255 / 4)); }
static void escala(int *num, int *den)                   /* puntos de la foto por punto de la pantalla: num / den */
{
    if (zoom) { *num = 1; *den = zoom == 1 ? 1 : zoom == 2 ? 2 : 4; return; }
    if (iw * LH > ih * LW) { *num = iw; *den = LW; } else { *num = ih; *den = LH; }
    if (*num * 4 < *den) { *num = 1; *den = 4; }
}
static void foto_lim(void)
{
    int n, d;
    escala(&n, &d);
    const int w = LW * n / d, h = LH * n / d;
    if (w >= iw) ix = -(w - iw) / 2; else { if (ix < 0) ix = 0; if (ix > iw - w) ix = iw - w; }
    if (h >= ih) iy = -(h - ih) / 2; else { if (iy < 0) iy = 0; if (iy > ih - h) iy = ih - h; }
}
static void foto_pinta(void)
{
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    static int16_t er[2][3 * (LW + 2)];
    const uint16_t *const im = (const uint16_t *)(void *)grande;
    int n, d;
    char b[80], *p;
    if (i_mal) {
        L_caja(0, 0, LW, LH, CF);
        L_centro(0, LW, 120, i_mal == IM_FORMATO ? T("No sé abrir este tipo de imagen", "Cannot open this kind of picture") : i_mal == IM_GRANDE ? T("La imagen es demasiado grande", "The picture is too large") : i_mal == IM_PARADA ? T("Parado", "Stopped") : T("La imagen está dañada", "The picture is damaged"), 1, CAM);
    } else {
        foto_lim();
        escala(&n, &d);
        const uint8_t negro = C(0);
        const int fino = !mueve;                         /* quieta: repartiendo el error; al moverla, una trama fija, que no baila */
        memset(er, 0, sizeof er);
        const int dos = n > d;                           /* reducir: media de cuatro */
        for (int y = 0; y < LH; y++) {
            uint8_t *q = lz + y * LW;
            const int sy = iy + y * n / d, sy2 = iy + (2 * y + 1) * n / (2 * d);
            int16_t *const e = er[y & 1] + 3, *const s = er[~y & 1] + 3;
            memset(s - 3, 0, sizeof er[0]);
            if (sy < 0 || sy >= ih) { memset(q, negro, LW); continue; }
            const uint16_t *const f0 = im + sy * iw, *const f1 = im + (sy2 < ih ? sy2 : sy) * iw;
            const uint32_t paso = (uint32_t)((n << 16) / d);
            uint32_t fx = 0;
            for (int x = 0; x < LW; x++, fx += paso) {
                const int sx = ix + (int)(fx >> 16);
                if (sx < 0 || sx >= iw) { q[x] = negro; continue; }
                int r, g, bl;
                const uint32_t a = f0[sx];
                r = (int)(a >> 8 & 0xF8u); g = (int)(a >> 3 & 0xFCu); bl = (int)(a << 3 & 0xF8u);
                if (dos) {
                    int s2 = ix + (int)((fx + paso / 2u) >> 16);
                    if (s2 >= iw) s2 = iw - 1;
                    const uint32_t v[3] = { f0[s2], f1[sx], f1[s2] };
                    for (int k = 0; k < 3; k++) { r += (int)(v[k] >> 8 & 0xF8u); g += (int)(v[k] >> 3 & 0xFCu); bl += (int)(v[k] << 3 & 0xF8u); }
                    r >>= 2; g >>= 2; bl >>= 2;
                }
                if (gris) { q[x] = grises[g >> 2 & 63]; continue; }
                r += r >> 5; g += g >> 6; bl += bl >> 5;
                int cr, cg, cb;
                if (fino) {
                    r += e[3 * x] >> 4; g += e[3 * x + 1] >> 4; bl += e[3 * x + 2] >> 4;
                    r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; bl = bl < 0 ? 0 : bl > 255 ? 255 : bl;
                    cr = (r * 5 + 127) / 255; cg = (g * 6 + 127) / 255; cb = (bl * 4 + 127) / 255;
                    const int k[3] = { r - cr * 51, g - cg * 85 / 2, bl - cb * 255 / 4 };
                    for (int c = 0; c < 3; c++) { e[3 * x + 3 + c] = (int16_t)(e[3 * x + 3 + c] + 7 * k[c]); s[3 * x - 3 + c] = (int16_t)(s[3 * x - 3 + c] + 3 * k[c]); s[3 * x + c] = (int16_t)(s[3 * x + c] + 5 * k[c]); s[3 * x + 3 + c] = (int16_t)(s[3 * x + 3 + c] + k[c]); }
                } else {
                    const int t = B[(y & 3) * 4 + (x & 3)] * 16 + 8;
                    cr = (r * 5 + t) / 256; cg = (g * 6 + t) / 256; cb = (bl * 4 + t) / 256;
                    if (cr > 5) cr = 5;
                    if (cg > 6) cg = 6;
                    if (cb > 4) cb = 4;
                }
                q[x] = cubo[(cr * 7 + cg) * 5 + cb];
            }
        }
    }
    if (!barras && !i_mal) return;
    L_caja(0, 0, LW, 30, 0);
    L_linea(26 * 16, 8 * 16, 18 * 16, 15 * 16, 36, 0xFFFFFF); L_linea(18 * 16, 15 * 16, 26 * 16, 22 * 16, 36, 0xFFFFFF);
    U_corta(b, nombre(), 270, 1);
    L_txt(44, 7, b, 1, 0xFFFFFF);
    if (!i_mal) { p = P_n(b, (uint32_t)iw0); p = P_s(p, " x "); P_n(p, (uint32_t)ih0); L_dcha(470, 9, b, 0, 0xCCCCCC); }
    static const char *const ZT[4] = { 0, "1:1", "2:1", "4:1" };
    L_caja(0, 238, LW, 34, 0);
    L_centro(0, 90, 246, "<", 1, 0xFFFFFF); L_centro(390, 90, 246, ">", 1, 0xFFFFFF);
    if (!i_mal) L_centro(150, 180, 246, zoom ? ZT[zoom] : T("AMPLIAR", "ZOOM"), 1, 0xFFFFFF);
}
static void foto_abre(int seguida)
{
    zoom = ix = iy = mueve = 0; barras = 1; t_toque = ahora;
    im_total = tam; im_para = para_foto;
    char t[60];
    U_corta(t, nombre(), 440, 1);
    L_caja(0, 0, LW, LH, CF); L_centro(0, LW, 110, t, 1, CT); L_centro(0, LW, 140, T("Abriendo...", "Opening..."), 0, CG); Mr_Ahora(0, LH);
    i_mal = Img_Carga(vruta, (uint16_t *)(void *)grande, GRANDE / 2u, 1024, 1024, tam > 3u * 1048576u, &iw, &ih, &iw0, &ih0);
    ic_log_u32("archivos.foto", (uint32_t)(i_mal * 100000 + iw));
    mr_colores = colores_foto;
    const int era = gris;
    gris = !i_mal;
    for (int i = 0; gris && i < iw * ih; i++) { const uint32_t v = ((const uint16_t *)(void *)grande)[i]; const int r = (int)(v >> 11), g = (int)(v >> 6 & 31u), b = (int)(v & 31u); if (r - g > 1 || g - r > 1 || b - g > 1 || g - b > 1) gris = 0; }
    if (!seguida || era != gris) Mr_Paleta();                           /* de una foto a otra, los mismos colores */
}
static void foto_toque(int x, int y, int ev)
{
    static int cual;
    int n, d;
    escala(&n, &d);
    if (ev == EV_BAJA) { tx = tx0 = x; ty = ty0 = y; cual = barras || i_mal ? y < 34 && x < 120 ? 1 : y >= 236 ? 2 : 0 : 0; return; }
    if (ev == EV_MUEVE && !cual) {
        if (!mueve && (x - tx0) * (x - tx0) + (y - ty0) * (y - ty0) < 64) return;
        mueve = 1;
        if (zoom || iw * d > LW * n) { ix -= (x - tx) * n / d; iy -= (y - ty) * n / d; foto_lim(); }
        tx = x; ty = y; mr_cambio = 1;
        return;
    }
    if (ev != EV_SUBE) return;
    mr_cambio = 1; t_toque = ahora;
    if (cual == 1) { V_Cierra(); return; }
    if (cual == 2) { if (x < 110) { Otro_Archivo(-1); return; } if (x > 370) { Otro_Archivo(1); return; } if (!i_mal) goto otro; return; }
    if (mueve) {
        mueve = 0;
        if (!zoom && (x - tx0 > 70 || tx0 - x > 70)) Otro_Archivo(x < tx0 ? 1 : -1);      /* pasar de foto con el dedo */
        return;
    }
    barras = !barras;
    return;
otro: {                                                  /* ampliar por el centro */
        const int cx = ix + 240 * n / d, cy = iy + 136 * n / d;
        zoom = (zoom + 1) & 3;
        escala(&n, &d);
        ix = cx - 240 * n / d; iy = cy - 136 * n / d;
        foto_lim();
    }
}

/* ================= sonido ================= */
#define AN 16384u
static int16_t *an;                                      /* dos segundos por delante */
static volatile uint32_t aw, ar, s_on;
static struct { int f; uint32_t ini, len, hz, can, by, pos, ac; } w = { -1, 0, 0, 0, 0, 0, 0, 0 };
static uint8_t onda[440];
static uint32_t onda_n, s_dur, s_fin;                    /* s_dur, en muestras de salida (8 kHz) */
static uint32_t s_base;                                  /* muestra de salida en que empezo lo que hay en el anillo */
static volatile int32_t pico;
int32_t Son_Grabado(void)
{
    if (!s_on || ar == aw) return 0;
    const int32_t v = an[ar % AN];
    ar++;
    const int32_t a = v < 0 ? -v : v;
    if (a > pico) pico = a;
    return v * 7 / 8;
}
static uint32_t l2(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t l4(const uint8_t *p) { return l2(p) | l2(p + 2) << 16; }
static uint32_t traga(void *b, uint32_t n) { uint32_t k = 0; for (int r; k < n && (r = ic_file_read(w.f, (uint8_t *)b + k, n - k)) > 0;) k += (uint32_t)r; return k; }
static int wav_abre(void)
{
    uint8_t b[24];
    uint32_t at = 12;
    w.f = ic_file_open(vruta, 0);
    if (w.f < 0) return 0;
    w.hz = 0;
    if (traga(b, 12) != 12u || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) return 0;
    for (int i = 0; i < 16; i++) {
        if (ic_file_seek(w.f, at) < 0 || traga(b, 8) != 8u) return 0;
        uint32_t l = l4(b + 4);
        at += 8u;
        if (!memcmp(b, "fmt ", 4)) { if (traga(b, 16) != 16u) return 0; w.can = l2(b + 2); w.hz = l4(b + 4); w.by = l2(b + 14) / 8u; if ((l2(b) != 1u && l2(b) != 0xFFFEu) || (w.by != 1u && w.by != 2u) || !w.can || w.can > 2u || w.hz < 4000u || w.hz > 96000u) return 0; }
        else if (!memcmp(b, "data", 4)) { if (!w.hz) return 0; if (at + l > tam) l = tam > at ? tam - at : 0; w.ini = at; w.len = l / (w.by * w.can); return w.len > 0; }
        at += l + (l & 1u);
    }
    return 0;
}
static int32_t mues(const uint8_t *p) { int32_t v = 0; for (uint32_t c = 0; c < w.can; c++, p += w.by) v += w.by == 1u ? ((int32_t)p[0] - 128) * 256 : (int16_t)l2(p); return v / (int32_t)w.can; }
static void son_ir(uint32_t s8)                          /* a esa muestra de 8 kHz */
{
    if (s8 >= s_dur) s8 = s_dur ? s_dur - 1u : 0;
    const uint32_t on = s_on;
    s_on = 0;
    w.pos = (uint32_t)((uint64_t)s8 * w.hz / 8000u);
    w.ac = 0;
    ic_file_seek(w.f, w.ini + w.pos * w.by * w.can);
    ar = aw = 0; s_base = s8; s_fin = 0;
    s_on = on;
    mr_cambio = 1;
}
static void son_llena(void)
{
    const uint32_t tb = w.by * w.can;
    while (AN - (aw - ar) > 2048u && !s_fin) {
        uint32_t n = 4096u / tb;
        if (n > w.len - w.pos) n = w.len - w.pos;
        n = n ? traga(grande, n * tb) / tb : 0;
        if (!n) { s_fin = 1; break; }
        static int32_t suma;
        static uint32_t cu;
        if (w.hz <= 8000u) {                             /* de 8 kHz para abajo: repetir */
            for (uint32_t i = 0; i < n; i++) for (w.ac += 8000u; w.ac >= w.hz; w.ac -= w.hz) an[aw++ % AN] = (int16_t)mues(grande + i * tb);
        } else for (uint32_t i = 0; i < n; i++) {        /* de mas arriba: la media de las que tocan */
            suma += mues(grande + i * tb); cu++;
            if ((w.ac += 8000u) >= w.hz) { w.ac -= w.hz; an[aw++ % AN] = (int16_t)(suma / (int32_t)cu); suma = 0; cu = 0; }
        }
        w.pos += n;
    }
}
static uint32_t son_pos(void) { const uint32_t p = s_base + ar; return p > s_dur ? s_dur : p; }
static void son_paso(void)
{
    Son_Hilo();
    static uint32_t u;
    if (onda_n < 440u && w.f >= 0 && !s_on) {            /* la forma de onda, a ratos */
        for (int k = 0; k < 6 && onda_n < 440u; k++) {
            const uint32_t tb = w.by * w.can, p = (uint32_t)((uint64_t)w.len * onda_n / 440u);
            ic_file_seek(w.f, w.ini + p * tb);
            const uint32_t n = traga(grande + 8192u, 512u) / tb;
            int32_t m = 0;
            for (uint32_t i = 0; i < n; i++) { const int32_t v = mues(grande + 8192u + i * tb); if (v > m) m = v; if (-v > m) m = -v; }
            onda[onda_n++] = (uint8_t)(m >> 8);
        }
        if (onda_n >= 440u) son_ir(son_pos());
        mr_cambio = 1;
    }
    if (w.f >= 0 && onda_n >= 440u) son_llena();
    if (s_on && s_fin && ar == aw) { s_on = 0; son_ir(0); if (!Otro_Archivo(2)) son_on = 0; return; }      /* al acabar, la siguiente grabacion */
    if (s_on && ahora - u > 90u) { u = ahora; mr_cambio = 1; }
}
static char *mmss(char *p, uint32_t s) { p = P_n(p, s / 60u); *p++ = ':'; return P_n2(p, s % 60u); }
static void son_pinta(void)
{
    static const char *const VO[5] = { "VOL 0", "VOL 1", "VOL 2", "VOL 3", "VOL 4" };
    char b[64], *p;
    L_caja(0, 0, LW, LH, CF);
    Cabecera(nombre(), 0);
    if (w.f < 0) { L_centro(0, LW, 130, T("No sé abrir este sonido", "Cannot open this sound"), 1, CAM); return; }
    L_redonda(12, 46, 456, 110, CP, CP, CRA);
    const uint32_t x = s_dur ? (uint32_t)((uint64_t)son_pos() * 440u / s_dur) : 0;
    for (uint32_t i = 0; i < onda_n; i++) { const int h = 1 + onda[i] * 48 / 128; L_caja(20 + (int)i, 101 - h, 1, 2 * h, i < x ? CC : 0x46607A); }
    L_caja(19 + (int)x, 50, 2, 102, CT);
    Z_pon(8, 42, 464, 118, A_VBARRA, 0);
    mmss(b, son_pos() / 8000u); L_txt(20, 162, b, 1, CT);
    mmss(b, s_dur / 8000u); L_dcha(460, 162, b, 1, CG);
    p = P_n(b, w.hz); p = P_s(p, " Hz  "); p = P_n(p, w.by * 8u); p = P_s(p, w.can == 2u ? " bit  stereo" : " bit  mono"); L_centro(100, 280, 164, b, 0, CG);
    U_boton(12, 194, 62, 58, "|<", CT, A_VAT, 0);
    U_boton(80, 194, 62, 58, "-10 s", CT, A_VMENOS, 0);
    L_redonda(150, 190, 180, 66, s_on ? 0x2A7A9A : 0x2A8A50, s_on ? 0x1E5870 : 0x1E643A, 0x70C0A0);
    if (s_on) { L_caja(226, 208, 10, 30, 0xFFFFFF); L_caja(244, 208, 10, 30, 0xFFFFFF); } else for (int i = 0; i < 26; i++) L_caja(228 + i, 208 + i * 15 / 26, 1, 30 - i * 30 / 26, 0xFFFFFF);
    Z_pon(150, 186, 180, 74, A_VPLAY, 0);
    U_boton(338, 194, 62, 58, "+10 s", CT, A_VMAS, 0);
    U_boton(406, 194, 62, 58, ">|", CT, A_VAD, 0);
    U_boton(396, 1, 80, 31, VO[son_vol % 5u], CT, A_VVOL, 0);
    const char *a = s_on ? Son_Aviso() : "";
    if (*a) L_centro(0, LW, 257, a, 0, CAM);
}
static void son_abre(void)
{
    if (!an) an = ic_alloc(AN * 2u);
    if (!son_vol) son_vol = 3;
    onda_n = 0; s_on = 0; pico = 0; ar = aw = 0; s_base = 0; s_dur = 0; s_fin = 0;
    if (!an || !wav_abre()) { if (w.f >= 0) ic_file_close(w.f); w.f = -1; return; }
    s_dur = (uint32_t)((uint64_t)w.len * 8000u / w.hz);
}

/* ================= registros ADIF ================= */
#define N_QSO 6000u
static uint32_t *ind;                                    /* donde empieza cada contacto, o cada linea */
#define N_IND 24000u
static uint32_t nq, nq_v, q_ve;                          /* contactos; los que se ven; el abierto, mas 1 */
static int campo(uint32_t at, const char *n, char *b, uint32_t max)      /* un campo del contacto que empieza en at */
{
    const char *p = G() + at, *const fin = G() + leidos;
    b[0] = 0;
    while (p < fin) {
        while (p < fin && *p != '<') p++;
        if (++p >= fin) return 0;
        const char *q = n;
        const char *r = p;
        while (r < fin && *q && (*r == *q || (*r >= 'a' && *r <= 'z' && *r - 32 == *q))) { r++; q++; }
        const int es = !*q && *r == ':';
        if ((p[0] == 'E' || p[0] == 'e') && (p[1] == 'O' || p[1] == 'o') && (p[2] == 'R' || p[2] == 'r') && p[3] == '>') return 0;
        while (p < fin && *p != ':' && *p != '>') p++;
        uint32_t l = 0;
        if (*p == ':') { p++; while (*p >= '0' && *p <= '9') l = l * 10u + (uint32_t)(*p++ - '0'); }
        while (p < fin && *p != '>') p++;
        p++;
        if (es) { uint32_t k = 0; for (; k < l && k + 1u < max && p + k < fin; k++) b[k] = p[k]; b[k] = 0; return 1; }
        p += l;
    }
    return 0;
}
static int igual(const char *a, const char *b)           /* b, en mayusculas, dentro de a */
{
    for (; *a; a++) { const char *x = a, *y = b; while (*y && *x && (*x == *y || (*x >= 'a' && *x <= 'z' && *x - 32 == *y))) { x++; y++; } if (!*y) return 1; }
    return !*b;
}
static void mayus(char *s) { for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s = (char)(*s - 32); }
static void log_filtra(void)                             /* los que se ven, detras de los otros */
{
    char b[24];
    nq_v = 0;
    for (uint32_t i = nq; i--;) { if (vbusca[0]) { campo(ind[i], "CALL", b, sizeof b); if (!igual(b, vbusca)) continue; } ind[N_QSO + nq_v++] = i; }
    vl.total = (int)nq_v * 24 + 6; vl.pos = vl.vel = 0;
}
static void log_abre(void)
{
    const uint32_t max = GRANDE - 16u;
    nq = q_ve = 0; vbusca[0] = 0;
    if (!lee(max, tam > max ? tam - max : 0)) return;
    const char *p = G(), *const fin = p + leidos;
    if (!desde) { const char *q = p; while (q + 5 < fin && !(q[0] == '<' && (q[1] | 32) == 'e' && (q[2] | 32) == 'o' && (q[3] | 32) == 'h' && q[4] == '>')) q++; if (q + 5 < fin) p = q + 5; }
    uint32_t at = (uint32_t)(p - G());
    for (; p + 4 < fin && nq < N_QSO; p++)
        if (p[0] == '<' && (p[1] | 32) == 'e' && (p[2] | 32) == 'o' && (p[3] | 32) == 'r' && p[4] == '>') { ind[nq++] = at; p += 4; at = (uint32_t)(p + 1 - G()); }
    if (desde && nq) { nq--; memmove(ind, ind + 1, nq * 4u); }      /* el primero puede estar cortado */
    log_filtra();
}
static void log_pinta(void)
{
    char b[96], c[32], *p;
    L_caja(0, 0, LW, LH, CF);
    if (q_ve) {                                          /* un contacto entero: todos sus campos */
        const uint32_t at = ind[q_ve - 1u];
        const char *q = G() + at, *const fin = G() + leidos;
        campo(at, "CALL", c, sizeof c);
        int y = 42 - vl.pos / 16, n = 0;
        while (q < fin) {
            while (q < fin && *q != '<') q++;
            q++;
            if (q >= fin || ((q[0] | 32) == 'e' && (q[1] | 32) == 'o' && (q[2] | 32) == 'r' && q[3] == '>')) break;
            uint32_t k = 0, l = 0;
            while (q < fin && *q != ':' && *q != '>') { if (k < 26u) b[k++] = *q; q++; }
            b[k] = 0; mayus(b);
            if (*q == ':') { q++; while (*q >= '0' && *q <= '9') l = l * 10u + (uint32_t)(*q++ - '0'); }
            while (q < fin && *q != '>') q++;
            q++;
            if (y > 20 && y < LH) {
                if (n & 1) L_caja(6, y - 2, 462, 22, CP);
                L_txt(12, y + 1, b, 0, CG);
                char v[80];
                for (k = 0; k < l && k < 78u && q + k < fin; k++) v[k] = q[k] < ' ' ? ' ' : q[k];
                v[k] = 0;
                U_corta(b, v, 300, 1);
                L_txt(164, y - 1, b, 1, CT);
            }
            q += l; y += 22; n++;
        }
        vl.total = n * 22 + 16;
        Cabecera(c, 0);
        Li_Barra(&vl, 475, 38, 230);
        return;
    }
    const int y0 = 56;
    for (int i = vl.pos / 16 / 24; i < (int)nq_v; i++) {
        const int y = y0 + i * 24 - vl.pos / 16;
        if (y >= LH) break;
        const uint32_t at = ind[ind[N_QSO + (uint32_t)i]];
        if (i & 1) L_caja(0, y, 474, 24, CP);
        campo(at, "QSO_DATE", b, sizeof b);
        if (strlen(b) == 8u) { c[0] = b[6]; c[1] = b[7]; c[2] = '-'; c[3] = b[4]; c[4] = b[5]; c[5] = '-'; c[6] = b[2]; c[7] = b[3]; c[8] = 0; L_txt(8, y + 6, c, 0, CG); }
        campo(at, "TIME_ON", b, sizeof b);
        if (strlen(b) >= 4u) { c[0] = b[0]; c[1] = b[1]; c[2] = ':'; c[3] = b[2]; c[4] = b[3]; c[5] = 0; L_txt(76, y + 6, c, 0, CG); }
        campo(at, "CALL", c, 14); L_txt(122, y + 4, c, 1, CT);
        if (!campo(at, "BAND", c, 8)) campo(at, "FREQ", c, 8);
        L_txt(236, y + 6, c, 0, CC);
        if (!campo(at, "SUBMODE", c, 9) || !c[0]) campo(at, "MODE", c, 9);
        L_txt(286, y + 6, c, 0, CV);
        campo(at, "RST_SENT", c, 5); L_txt(346, y + 6, c, 0, CG);
        campo(at, "RST_RCVD", c, 5); L_txt(384, y + 6, c, 0, CG);
        campo(at, "GRIDSQUARE", c, 7); L_txt(422, y + 6, c, 0, CG);
        Z_pon(0, y < y0 ? y0 : y, 474, 24, A_VFILA, i);
    }
    L_caja(0, CAB, LW, 22, CP2);
    L_txt(8, 38, T("Día", "Day"), 0, CG); L_txt(76, 38, "UTC", 0, CG); L_txt(122, 38, T("Indicativo", "Callsign"), 0, CG); L_txt(236, 38, T("Banda", "Band"), 0, CG); L_txt(286, 38, T("Modo", "Mode"), 0, CG); L_txt(346, 38, T("Env", "Snt"), 0, CG); L_txt(384, 38, T("Rec", "Rcv"), 0, CG); L_txt(422, 38, "Loc", 0, CG);
    p = P_n(b, nq_v);
    P_s(p, nq_v == 1u ? T(" contacto", " contact") : T(" contactos", " contacts"));
    Cabecera(nombre(), b);
    U_boton(372, 2, 104, 30, vbusca[0] ? vbusca : T("BUSCAR", "SEARCH"), vbusca[0] ? CC : CT, A_VBUSCA, 0);
    if (!nq_v) L_centro(0, LW, 140, vbusca[0] ? T("Ninguno con ese indicativo", "None with that callsign") : T("No hay contactos", "No contacts"), 1, CG);
    vl.alto = LH - y0;
    Li_Barra(&vl, 475, y0 + 2, LH - y0 - 4);
}

/* ================= tablas ================= */
#define N_COL 24u
static uint32_t nf, nc;                                  /* filas, columnas */
static int cw[N_COL], hx, hx0, tab_x, tw;
static char sep;
static const char *celda(const char *p, char *b, uint32_t max)
{
    uint32_t k = 0;
    int com = 0;
    if (*p == '"') { com = 1; p++; }
    while (*p && (com || (*p != sep && *p != '\n'))) { if (com && *p == '"') { com = 0; p++; continue; } if (k + 1u < max && (uint8_t)*p >= ' ') b[k++] = *p; p++; }
    b[k] = 0;
    return *p == sep ? p + 1 : 0;
}
static void lineas(void)                                 /* donde empieza cada una */
{
    nf = 0;
    for (uint32_t i = 0; i < leidos && nf < N_IND; ) { ind[nf++] = i; while (i < leidos && G()[i] != '\n') i++; i++; }
}
static uint32_t rp[45][2], rn;                           /* la curva de ANTENA: Hz, ROE x 100 */
static uint32_t num(const char **p, uint32_t dec) { uint32_t v = 0, d = 0, pu = 0; for (; (**p >= '0' && **p <= '9') || **p == '.'; (*p)++) { if (**p == '.') { pu = 1; continue; } if (pu && d >= dec) continue; if (pu) d++; v = v * 10u + (uint32_t)(**p - '0'); } while (d++ < dec) v *= 10u; return v; }
static void tab_abre(void)
{
    char b[64];
    if (!lee(GRANDE - 16u, 0)) return;
    lineas();
    uint32_t pc = 0, co = 0, ta = 0;
    for (const char *p = G(); *p && *p != '\n'; p++) { pc += *p == ';'; co += *p == ','; ta += *p == '\t'; }
    sep = pc >= co && pc >= ta && pc ? ';' : ta > co ? '\t' : ',';
    nc = 0; hx = 0; tw = 0;
    memset(cw, 0, sizeof cw);
    for (uint32_t i = 0; i < nf && i < 300u; i++) { const char *p = G() + ind[i]; for (uint32_t c = 0; p && c < N_COL; c++) { p = celda(p, b, sizeof b); int l = L_ancho(b, 0) + 18; if (l > 180) l = 180; if (l > cw[c]) cw[c] = l; if (c + 1u > nc) nc = c + 1u; } }
    for (uint32_t c = 0; c < nc; c++) tw += cw[c];
    vl.total = (int)nf * 22 + 8; vl.pos = vl.vel = 0;
    rn = 0;
    if (!strncmp(G(), "ANTENA;", 7) && nf > 3u) {
        for (uint32_t i = 2; i < nf && rn < 45u; i++) { const char *p = G() + ind[i]; const uint32_t hz = num(&p, 0); for (int k = 0; k < 3 && p && *p; k++) { while (*p && *p != ';' && *p != '\n') p++; if (*p == ';') p++; } const uint32_t r = num(&p, 2); if (hz && r) { rp[rn][0] = hz; rp[rn++][1] = r; } }
        if (rn > 2u) v_que = VI_ROE;
    }
}
static void tab_pinta(void)
{
    char b[64], v[64], *p;
    L_caja(0, 0, LW, LH, CF);
    const int y0 = CAB + 24;
    for (int f = vl.pos / 16 / 22; f + 1 < (int)nf || !f; f++) {
        const int y = y0 + f * 22 - vl.pos / 16;
        if (y >= LH || f + 1 >= (int)nf) break;
        if (f & 1) L_caja(0, y, 474, 22, CP);
        const char *q = G() + ind[f + 1];
        int x = 8 - hx;
        for (uint32_t c = 0; q && c < nc; c++) { q = celda(q, b, sizeof b); if (x > -180 && x < LW) { U_corta(v, b, cw[c] - 8, 0); L_txt(x, y + 5, v, 0, c ? CT : CC); } x += cw[c]; }
    }
    L_caja(0, CAB, LW, 24, CP2);
    const char *q = G();
    int x = 8 - hx;
    for (uint32_t c = 0; q && c < nc; c++) { q = celda(q, b, sizeof b); if (x > -180 && x < LW) { U_corta(v, b, cw[c] - 8, 0); L_txt(x, CAB + 6, v, 0, CAM); } x += cw[c]; }
    p = P_n(b, nf ? nf - 1u : 0u); P_s(p, T(" filas", " rows"));
    Cabecera(nombre(), b);
    if (rn > 2u) U_boton(372, 2, 104, 30, T("GRÁFICA", "GRAPH"), CT, A_VLETRA, 0);
    vl.alto = LH - y0;
    Li_Barra(&vl, 475, y0 + 2, LH - y0 - 4);
}
static int roe_y(uint32_t r)                             /* 1 a 10, apretando los altos, como en ANTENA */
{
    static const uint16_t R[7] = { 100, 150, 200, 300, 500, 1000, 9999 }; static const uint8_t Y[7] = { 0, 28, 52, 88, 124, 170, 180 };
    for (int i = 1; i < 7; i++) if (r <= R[i]) return 236 - Y[i - 1] - (int)((r - R[i - 1]) * (uint32_t)(Y[i] - Y[i - 1]) / (uint32_t)(R[i] - R[i - 1]));
    return 56;
}
static char *mhz(char *p, uint32_t hz) { p = P_n(p, hz / 1000000u); *p++ = '.'; const uint32_t k = hz / 1000u % 1000u; *p++ = (char)('0' + k / 100u); return P_n2(p, k % 100u); }
static void roe_pinta(void)
{
    static const uint16_t M[5] = { 150, 200, 300, 500, 1000 };
    static const char *const MT[5] = { "1.5", "2", "3", "5", "10" };
    char b[64], *p;
    L_caja(0, 0, LW, LH, CF);
    L_caja(40, roe_y(1000), 424, roe_y(300) - roe_y(1000), 0x26161A); L_caja(40, roe_y(300), 424, roe_y(200) - roe_y(300), 0x282214); L_caja(40, roe_y(200), 424, 236 - roe_y(200), 0x14261C);
    for (int i = 0; i < 5; i++) { L_caja(40, roe_y(M[i]), 424, 1, CRA); L_dcha(34, roe_y(M[i]) - 7, MT[i], 0, CG); }
    const uint32_t a = rp[0][0], z = rp[rn - 1u][0];
    uint32_t m = 0;
    for (uint32_t i = 0; i < rn; i++) if (rp[i][1] < rp[m][1]) m = i;
#define RX(h) (40 + (int)((uint64_t)((h) - a) * 423u / (z - a)))
    for (uint32_t i = 1; i < rn && z > a; i++) L_linea(RX(rp[i - 1u][0]) * 16, roe_y(rp[i - 1u][1]) * 16, RX(rp[i][0]) * 16, roe_y(rp[i][1]) * 16, 32, CC);
    if (z > a) { L_caja(RX(rp[m][0]), 56, 1, 180, CV); }
    mhz(b, a); L_txt(40, 242, b, 0, CG); mhz(b, z); L_dcha(464, 242, b, 0, CG);
    p = P_s(b, T("Mínimo ", "Minimum ")); p = P_n(p, rp[m][1] / 100u); *p++ = '.'; p = P_n2(p, rp[m][1] % 100u); p = P_s(p, T(" en ", " at ")); p = mhz(p, rp[m][0]); P_s(p, " MHz");
    L_centro(40, 424, 253, b, 0, CV);
    Cabecera(nombre(), 0);
    U_boton(372, 2, 104, 30, T("TABLA", "TABLE"), CT, A_VLETRA, 0);
}

/* ================= textos y bytes ================= */
static uint32_t nl, letra_;                              /* lineas en pantalla; 0 pequena, 1 normal */
#define AL_T (letra_ ? 22 : 18)
static void txt_parte(void)                              /* donde empieza cada linea, ya con las vueltas */
{
    char b[4] = { 0 };
    uint8_t an_[128];
    for (int c = 32; c < 128; c++) { b[0] = (char)c; an_[c] = (uint8_t)L_ancho(b, (int)letra_); }
    nl = 0;
    const char *t = G();
    for (uint32_t i = 0; i < leidos && nl < N_IND;) {
        ind[nl++] = i;
        uint32_t corte = 0;
        int x = 0;
        while (i < leidos && t[i] != '\n') {
            const uint8_t c = (uint8_t)t[i];
            const int a = c == '\t' ? 24 : c < 32 ? 0 : c < 128 ? an_[c] : (c & 0xC0u) == 0x80u ? 0 : 9;
            if (x + a > 456) break;
            x += a; i++;
            if (c == ' ') corte = i;
        }
        if (i >= leidos) break;
        if (t[i] == '\n') i++; else if (corte > ind[nl - 1u]) i = corte;
    }
    vl.total = (int)nl * AL_T + 12; vl.alto = LH - CAB;
    Li_Lim(&vl);
}
static void txt_abre(uint32_t de) { if (lee(GRANDE - 16u, de)) { vl.pos = vl.vel = 0; txt_parte(); } }
static void txt_pinta(void)
{
    char b[160], *p;
    const char *t = G();
    L_caja(0, 0, LW, LH, CF);
    for (uint32_t l = (uint32_t)(vl.pos / 16 / AL_T); l < nl; l++) {
        const int y = CAB + 4 + (int)l * AL_T - vl.pos / 16;
        if (y >= LH) break;
        const uint32_t fin = l + 1u < nl ? ind[l + 1u] : leidos;
        uint32_t k = 0;
        for (uint32_t i = ind[l]; i < fin && k < 150u; i++) { const char c = t[i]; if (c == '\t') { memcpy(b + k, "    ", 4); k += 4u; } else if ((uint8_t)c >= 32u) b[k++] = c; }
        b[k] = 0;
        const int cab = b[0] == ';' || b[0] == '#';
        L_txt(10, y, b, (int)letra_, vbusca[0] && igual(b, vbusca) ? CAM : cab ? CG : CT);
    }
    p = F_tam(b, tam);
    if (leidos < tam) P_s(p, desde ? T(", el final", ", the end") : T(", el principio", ", the start"));
    Cabecera(nombre(), b);
    U_boton(422, 2, 54, 30, "...", CT, A_VMENU, 0);
    if (!leidos) L_centro(0, LW, 130, T("Está vacío", "It is empty"), 1, CG);
    Li_Barra(&vl, 475, CAB + 4, LH - CAB - 8);
}
static void hex_pinta(void)
{
    static const char H[] = "0123456789ABCDEF";
    char b[40];
    L_caja(0, 0, LW, LH, CF);
    vl.total = (int)(leidos + 15u) / 16 * 18 + 12; vl.alto = LH - CAB;
    for (uint32_t l = (uint32_t)(vl.pos / 16 / 18); l * 16u < leidos; l++) {
        const int y = CAB + 4 + (int)l * 18 - vl.pos / 16;
        if (y >= LH) break;
        for (int i = 0; i < 6; i++) b[i] = H[(l * 16u + desde) >> (20 - 4 * i) & 15u];
        b[6] = 0; L_txt(6, y, b, 0, CG);
        for (uint32_t i = 0; i < 16u && l * 16u + i < leidos; i++) {
            const uint8_t v = grande[l * 16u + i];
            const int x = 58 + (int)i * 18 + (i > 7u ? 5 : 0);
            b[0] = H[v >> 4]; b[1] = H[v & 15u]; b[2] = 0; L_txt(x, y, b, 0, v ? CT : 0x55616E);
            b[0] = v >= 32u && v < 127u ? (char)v : '.'; b[1] = 0; L_centro(346 + (int)i * 8, 8, y, b, 0, v >= 32u && v < 127u ? CC : 0x55616E);
        }
    }
    F_tam(b, tam);
    Cabecera(nombre(), b);
    Li_Barra(&vl, 475, CAB + 4, LH - CAB - 8);
}

/* ================= comun ================= */
int V_Abre(const char *r, uint32_t t, int tipo)
{
    const int seguida = v_que == VI_IMG && tipo == T_IMG;
    if (v_que && !seguida) V_Cierra();
    if (!ind) ind = ic_alloc(N_IND * 4u);
    if (!ind) return 0;
    strcpy(vruta, r);
    tam = t; leidos = 0; vbusca[0] = 0; abajo = 0;
    vl = (Lista){ .alto = LH - CAB };
    switch (tipo) {
    case T_IMG: v_que = VI_IMG; foto_abre(seguida); break;
    case T_SON: v_que = VI_SON; son_abre(); break;
    case T_LOG: v_que = VI_LOG; log_abre(); break;
    case T_CSV: v_que = VI_TAB; tab_abre(); break;
    case T_TXT: v_que = VI_TXT; txt_abre(0); break;
    default: {                                           /* si parece texto, como texto */
        v_que = VI_TXT;
        if (!lee(GRANDE - 16u, 0)) break;
        uint32_t raro = 0, n = leidos > 2000u ? 2000u : leidos;
        for (uint32_t i = 0; i < n; i++) { const uint8_t c = grande[i]; raro += (c < 32u && c != '\n' && c != '\r' && c != '\t') || c == 127u; }
        if (raro * 50u > n) v_que = VI_HEX; else txt_parte();
        break;
    }
    }
    ic_log_u32("archivos.visor", (uint32_t)v_que);
    mr_cambio = 1;
    return 1;
}
void V_Cierra(void)
{
    if (v_que == VI_IMG) { mr_colores = 0; Mr_Paleta(); }
    if (v_que == VI_SON) { s_on = 0; son_on = 0; Son_Calla(); if (w.f >= 0) ic_file_close(w.f); w.f = -1; }
    v_que = VI_NADA;
    mr_cambio = 1;
}
void V_Pinta(void)
{
    switch (v_que) { case VI_IMG: foto_pinta(); break; case VI_SON: son_pinta(); break; case VI_LOG: log_pinta(); break; case VI_TAB: tab_pinta(); break; case VI_ROE: roe_pinta(); break; case VI_HEX: hex_pinta(); break; default: txt_pinta(); break; }
}
int V_Atras(void)
{
    if (v_que == VI_LOG && q_ve) { q_ve = 0; vl.total = (int)nq_v * 24 + 6; vl.alto = LH - 56; vl.pos = tab_x; mr_cambio = 1; return 1; }
    if (v_que == VI_LOG && vbusca[0]) { vbusca[0] = 0; log_filtra(); mr_cambio = 1; return 1; }
    return 0;
}
static void accion(int a, int g, int x)
{
    mr_cambio = 1;
    switch (a) {
    case A_ATRAS: if (!V_Atras()) V_Cierra(); break;
    case A_VAT: Otro_Archivo(-1); break;
    case A_VAD: Otro_Archivo(1); break;
    case A_VPLAY: if (w.f >= 0) { if (onda_n < 440u) { onda_n = 440; son_ir(0); } s_on = !s_on; son_on = 1; } break;
    case A_VMENOS: { const uint32_t p = son_pos(); son_ir(p > 80000u ? p - 80000u : 0); break; }
    case A_VMAS: son_ir(son_pos() + 80000u); break;
    case A_VBARRA: if (onda_n >= 440u) son_ir((uint32_t)((uint64_t)(uint32_t)(x < 20 ? 0 : x > 459 ? 439 : x - 20) * s_dur / 440u)); break;
    case A_VVOL: son_vol = (son_vol + 1u) % 5u; break;
    case A_VFILA: q_ve = ind[N_QSO + (uint32_t)g] + 1u; tab_x = vl.pos; vl.pos = vl.vel = 0; vl.alto = LH - CAB; break;
    case A_VBUSCA: Te_Abre(TE_VBUSCA, T("Indicativo, o un trozo", "Callsign, or part of it"), vbusca, 12); break;
    case A_VLETRA: v_que = v_que == VI_ROE ? VI_TAB : VI_ROE; break;
    case A_VMENU: Me_Abre(M_VISOR, 300, 32, T("Letra grande o pequeña|Buscar|Ir al principio|Ir al final|Ver los bytes", "Large or small text|Search|Go to the start|Go to the end|See the bytes")); break;
    default: break;
    }
}
void V_Toque(int x, int y, int ev)
{
    int g = 0;
    if (v_que == VI_IMG) { foto_toque(x, y, ev); return; }
    if (ev == EV_BAJA) { abajo = y < CAB; hx0 = hx; tx0 = x; ty0 = y; mueve = 0; }
    if (v_que == VI_SON || abajo || v_que == VI_ROE) {
        const int a = Z_busca(x, y, &g);
        if (ev == EV_BAJA && a) accion(a, g, x);
        else if (ev == EV_MUEVE && v_que == VI_SON && a == A_VBARRA) accion(a, g, x);
        return;
    }
    if (v_que == VI_TAB && ev == EV_MUEVE) { int h = hx0 + tx0 - x; if (h > tw - 440) h = tw - 440; if (h < 0) h = 0; if (h != hx && (mueve || h - hx > 8 || hx - h > 8)) { mueve = 1; hx = h; mr_cambio = 1; } }
    const int m = Li_Toque(&vl, y, ev);
    if (ev == EV_SUBE && !m && !mueve) { const int a = Z_busca(x, y, &g); if (a) accion(a, g, x); }
}
void V_Mando(int cual, int d)
{
    if (v_que == VI_IMG) {
        int n, e;
        escala(&n, &e);
        if (cual == MA_MULTI) Otro_Archivo(d > 0 ? 1 : -1);
        else if (cual == MA_DIAL) iy += d * 24 * n / e; else if (cual == MA_PBT) ix += d * 24 * n / e;
        foto_lim(); mr_cambio = 1;
        return;
    }
    if (v_que == VI_SON) { if (cual == MA_AF) return; const int32_t p = (int32_t)son_pos() + d * (cual == MA_DIAL ? 8000 : 40000); son_ir(p < 0 ? 0u : (uint32_t)p); return; }
    if (v_que == VI_TAB && cual == MA_PBT) { hx += d * 30; if (hx > tw - 440) hx = tw - 440; if (hx < 0) hx = 0; mr_cambio = 1; return; }
    vl.pos += d * (cual == MA_DIAL ? 24 : 200) * 16; Li_Lim(&vl); mr_cambio = 1;
}
int V_Tecla(uint32_t k)
{
    if (k == IC_KEY_EXIT) { accion(A_ATRAS, 0, 0); return 1; }
    if (k == IC_KEY_MENU || k == 0x4Au) { Otro_Archivo(-1); return 1; }
    if (k == IC_KEY_FUNCTION || k == 0x4Bu) { Otro_Archivo(1); return 1; }
    if ((k == IC_KEY_MSCOPE || k == IC_KEY_MULTI) && v_que == VI_SON) { accion(A_VPLAY, 0, 0); return 1; }
    if ((k == IC_KEY_MSCOPE || k == IC_KEY_MULTI) && v_que == VI_IMG && !i_mal) { barras = 1; tx = tx0 = 240; mueve = 0; foto_toque(240, 250, EV_BAJA); foto_toque(240, 250, EV_SUBE); return 1; }
    return 1;
}
void V_Paso(void)
{
    if (v_que == VI_SON) { son_paso(); return; }
    if (v_que == VI_IMG) { if (barras && !i_mal && ahora - t_toque > 3500u) { barras = 0; mr_cambio = 1; } return; }
    Li_Paso(&vl);
}
void V_Menu(int id, int i)
{
    if (id != M_VISOR) return;
    if (i == 0) { const uint32_t at = nl ? ind[(uint32_t)(vl.pos / 16 / AL_T) % nl] : 0; letra_ = !letra_; txt_parte(); uint32_t l = 0; while (l + 1u < nl && ind[l + 1u] <= at) l++; vl.pos = (int)l * AL_T * 16; Li_Lim(&vl); }
    else if (i == 1) Te_Abre(TE_VBUSCA, T("Texto que buscas", "Text to find"), vbusca, 20);
    else if (i == 2) { if (desde) txt_abre(0); vl.pos = 0; }
    else if (i == 3) { if (!desde && tam > leidos) txt_abre(tam - (GRANDE - 16u)); vl.pos = vl.total * 16; Li_Lim(&vl); }
    else if (i == 4) { v_que = VI_HEX; vl.pos = vl.vel = 0; }
}
void V_Texto(int id, int ok)
{
    if (id != TE_VBUSCA || !ok) return;
    mayus(vbusca);
    if (v_que == VI_LOG) { log_filtra(); return; }
    if (!vbusca[0]) return;
    const char *t = G();                                 /* la siguiente linea que lo tiene, desde la que se ve; si no, desde el principio */
    const uint32_t ini = (uint32_t)(vl.pos / 16 / AL_T) + 1u;
    for (uint32_t k = 0; k < nl; k++) {
        const uint32_t l = (ini + k) % nl, fin = l + 1u < nl ? ind[l + 1u] : leidos;
        char b[160];
        uint32_t n = 0;
        for (uint32_t i = ind[l]; i < fin && n < 158u; i++) b[n++] = t[i];
        b[n] = 0;
        if (igual(b, vbusca)) { vl.pos = (int)l * AL_T * 16; Li_Lim(&vl); return; }
    }
    To_Pon(T("No está", "Not found"));
}
