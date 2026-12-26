/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver oidas.h. Se incluye detras de contacto.inc.
 * Las ordenes y sus respuestas son las de JS8Call. Solo se contesta a lo que viene a nuestro indicativo, nunca a los grupos. */
#include "oidas.h"
#include "texto.h"
#define ON 48u
#define BN 16u
#define BT 200u
#define AUTO_S 3600u                                     /* sin tocar la radio en una hora, deja de contestar */
typedef struct { char call[12], loc[5]; int16_t snr, hz; uint32_t seg; } Oi;
typedef struct { char de[12], cuando[17], t[BT + 1u]; uint8_t nuevo; } Bz;
static Oi oi[ON];
static Bz *bz;
static uint32_t bz_n, o_de, o_lee;
static Oi o_sel;                                         /* la tocada: una copia, que la lista se mueve */
static char o_ord[ON], au_txt[BT];
static volatile uint32_t au_hay, au_seg, o_toque;
volatile uint32_t oid_auto, oid_nuevos, oid_n;
static const char B_ARCH[] = "C:\\IC-705\\JS8BUZON.TXT";

void Oid_Toque(void) { o_toque = Js_Seg(); }

static void o_limpio(char *p, const char *s, uint32_t max)       /* sin acentos ni espacios dobles */
{
    uint32_t n = 0;
    while (*s == ' ')
        s++;
    for (; *s && n < max; s++)
        if (*s != ' ' || (n && p[n - 1u] != ' '))
            p[n++] = (uint8_t)*s >= 32u && (uint8_t)*s < 127u ? *s : '.';
    while (n && p[n - 1u] == ' ')
        n--;
    p[n] = 0;
}

/* ---- el buzon ---- */
static void b_mete(const char *cuando, const char *de, const char *t, uint32_t nuevo)
{
    Bz *const b = &bz[bz_n % BN];
    memset(b, 0, sizeof *b);
    strncpy(b->cuando, cuando, 16);
    strncpy(b->de, de, 11);
    strncpy(b->t, t, BT);
    b->nuevo = (uint8_t)nuevo;
    bz_n++;
}

static void b_lee(void)                                  /* "2026-12-24 05:12 EA1ABC HOLA" */
{
    char b[128], l[17u + 12u + BT + 1u];
    uint32_t n = 0;
    int k;
    const int f = ic_file_open(B_ARCH, 0);
    if (f < 0)
        return;
    while ((k = ic_file_read(f, b, sizeof b)) > 0)
        for (int i = 0; i < k; i++) {
            if (b[i] != '\n' && b[i] != '\r') {
                if (n < sizeof l - 1u)
                    l[n++] = b[i];
                continue;
            }
            l[n] = 0;
            char *const de = n > 20u ? l + 17 : 0, *const t = de ? strchr(de, ' ') : 0;
            n = 0;
            if (!t || t - de > 11)
                continue;
            l[16] = *t = 0;
            b_mete(l, de, t + 1, 0);
        }
    ic_file_close(f);
    ic_log_u32("js8.buzon", bz_n);
}

static int b_guarda(const char *de, const char *t)
{
    char b[17u + 12u + BT + 4u];
    struct ic_clock c;
    ic_clock(&c);
    cifras_de(b, c.year, 4); b[4] = '-';
    cifras_de(b + 5, c.month, 2); b[7] = '-';
    cifras_de(b + 8, c.day, 2); b[10] = ' ';
    cifras_de(b + 11, c.hour, 2); b[13] = ':';
    cifras_de(b + 14, c.min, 2);
    b_mete(b, de, t, 1);
    strcat(b, " ");
    strcat(strcat(strcat(b, de), " "), t);
    strcat(b, "\r\n");
    int f = ic_file_open(B_ARCH, 2);
    if (f < 0)
        f = ic_file_open(B_ARCH, 1);
    if (f < 0)
        return 0;
    const int ok = ic_file_write(f, b, (uint32_t)strlen(b)) == (int)strlen(b);
    return ic_file_close(f) == 0 && ok;
}

/* ---- las oidas ---- */
static int o_locator(const char *s)
{
    return s[0] >= 'A' && s[0] <= 'R' && s[1] >= 'A' && s[1] <= 'R' && s[2] >= '0' && s[2] <= '9' && s[3] >= '0' && s[3] <= '9' && strncmp(s, "RR73", 4) &&
           (!s[4] || s[4] == ' ' || (s[4] >= 'A' && s[4] <= 'X' && s[5] >= 'A' && s[5] <= 'X'));
}

static Oi *o_busca(const char *call, uint32_t nueva)
{
    uint32_t v = 0;
    for (uint32_t i = 0; i < ON; i++) {
        if (!strcmp(oi[i].call, call))
            return &oi[i];
        if (!oi[i].call[0] ? oi[v].call[0] != 0 : oi[v].call[0] && oi[i].seg < oi[v].seg)
            v = i;                                       /* un sitio libre, o la que mas tiempo lleva callada */
    }
    if (!nueva)
        return 0;
    memset(&oi[v], 0, sizeof oi[v]);
    strcpy(oi[v].call, call);
    return &oi[v];
}

void Oid_Oida(const char *de, const char *txt, int snr, float hz)
{
    if (!strcmp(de, mi_call))
        return;
    Oi *const o = o_busca(de, 1);
    o->snr = (int16_t)snr;
    o->hz = (int16_t)hz;
    o->seg = Js_Seg();
    const char *p = strchr(txt, ':');
    while (p && (p = strchr(p, ' ')) != 0)
        if (o_locator(++p)) {                            /* "EA1ABC: @HB HEARTBEAT IN73" */
            memcpy(o->loc, p, 4);
            break;
        }
    uint32_t n = 0;
    for (uint32_t i = 0; i < ON; i++)
        n += oi[i].call[0] != 0;
    oid_n = n;
}

/* las mas recientes primero */
static uint32_t o_ordena(void)
{
    uint32_t n = 0;
    for (uint32_t i = 0; i < ON; i++) {
        if (!oi[i].call[0])
            continue;
        uint32_t k = n++;
        for (; k && oi[(uint8_t)o_ord[k - 1u]].seg < oi[i].seg; k--)
            o_ord[k] = o_ord[k - 1u];
        o_ord[k] = (char)i;
    }
    return n;
}

/* ---- contestar ---- */
static void o_snr(char *p, int v)
{
    *p++ = v < 0 ? '-' : '+';
    cifras_de(p, (uint32_t)(v < 0 ? -v : v), 2);
}

static void contesta(const char *de, const char *q, int snr)
{
    static char r[BT];
    const uint32_t ahora = Js_Seg();
    char *const p = r + strlen(strcat(strcpy(r, de), " "));
    if (!strcmp(q, "SNR?")) {
        o_snr(strcpy(p, "SNR ") + 4, snr);
    } else if (!strcmp(q, "GRID?") && mi_grid[0]) {
        strcat(strcpy(p, "GRID "), mi_grid);
    } else if (!strcmp(q, "INFO?")) {
        strcat(strcat(strcpy(p, "INFO ICOM IC-7300 "), mi_nombre), " ");
        strcat(p, mi_qth);
    } else if (!strcmp(q, "STATUS?")) {
        strcpy(p, "STATUS AUTO LINCE 7300");
    } else if (!strncmp(q, "MSG ", 4)) {
        strcpy(p, "ACK");
    } else if (!strncmp(q, "QUERY MSGS", 10)) {          /* no guardamos mensajes de otros */
        strcpy(p, "NO");
    } else if (!strcmp(q, "HEARING?")) {
        uint32_t n = 0, van = 0;
        strcpy(p, "HEARING");
        n = o_ordena();
        for (uint32_t i = 0; i < n && van < 4u; i++) {
            const Oi *const o = &oi[(uint8_t)o_ord[i]];
            if (!strcmp(o->call, de) || ahora - o->seg > 1800u)
                continue;
            strcat(strcat(p, " "), o->call);
            van++;
        }
        if (!van)
            return;
    } else if (!strcmp(q, "AGN?") && !strncmp(Js_Ultimo(), de, strlen(de)) && strlen(Js_Ultimo()) < sizeof r) {
        strcpy(r, Js_Ultimo());
    } else {
        return;
    }
    Con_Recorta(r);
    au_hay = 0;
    strcpy(au_txt, r);
    au_seg = ahora;
    au_hay = 1;
    ic_log("js8.contesta");
}

const char *Oid_Respuesta(uint32_t seg)
{
    if (oid_auto && seg - o_toque > AUTO_S)
        oid_auto = 0;
    if (!au_hay || tec_abierto)                          /* escribiendo: mejor no quitarle el turno */
        return 0;
    au_hay = 0;
    return oid_auto && seg - au_seg < 45u ? au_txt : 0;
}

void Oid_Mensaje(const char *txt, int snr, int entero)
{
    static char q[BT + 1u];
    const char *const p = strchr(txt, ':');
    const uint32_t n = p ? (uint32_t)(p - txt) : 0u, y = (uint32_t)strlen(mi_call);
    char de[12];
    int comp;
    if (!y || !n || n >= sizeof de || p[1] != ' ' || strncmp(p + 2, mi_call, y) || (p[2u + y] != ' ' && p[2u + y]))
        return;
    memcpy(de, txt, n);
    de[n] = 0;
    if (!Txt_Indicativo(de, n, &comp) || de[0] == '@' || !strcmp(de, mi_call))
        return;
    o_limpio(q, p + 2u + y, BT);
    if (!strncmp(q, "MSG ", 4) && strncmp(q, "MSG TO:", 7) && bz) {
        ic_log_u32("js8.buzon_guarda", (uint32_t)b_guarda(de, q + 4));
        oid_nuevos++;
    }
    for (const char *s = q; *s; s++)
        if (*s == '[')                                   /* le falta un trozo o no cuadra la suma */
            return;
    if (oid_auto && entero)
        contesta(de, q, snr);
}

/* ---- las paginas ---- */
#define OF 7u
static const char *const orden_t[2][12] = {
    { "SNR?", "GRID?", "INFO?", "HEARING?", "STATUS?", "AGN?", "SNR", "QSL", "73", "QUERY MSGS?", "MENSAJE", "ESCRIBIR" },
    { "SNR?", "GRID?", "INFO?", "HEARING?", "STATUS?", "AGN?", "SNR", "QSL", "73", "QUERY MSGS?", "MESSAGE", "WRITE" } };
static const char *const orden_v[2][12] = {
    { "COMO ME OYES", "TU LOCATOR", "TU ESTACION", "A QUIEN OYES", "ESTAS AHI", "REPITE", 0, "RECIBIDO", "DESPEDIDA", "HAY ALGO PARA MI", "A SU BUZON", "LO QUE SEA" },
    { "HOW YOU HEAR ME", "YOUR GRID", "YOUR STATION", "WHO YOU HEAR", "ARE YOU THERE", "REPEAT", 0, "RECEIVED", "GOODBYE", "ANY FOR ME", "TO HIS INBOX", "ANYTHING" } };

static void o_pon(char *b, uint32_t col, const char *s)  /* s en esa columna */
{
    uint32_t n = (uint32_t)strlen(b);
    while (n < col)
        b[n++] = ' ';
    strcpy(b + n, s);
}

static void o_hace(char *p, uint32_t seg)
{
    const uint32_t m = (Js_Seg() - seg) / 60u;
    p = numero(p, m < 100u ? m : m / 60u);
    strcpy(p, m < 100u ? " MIN" : " H");
}

static int o_dibuja(uint32_t p, uint32_t i)
{
    char b[48], c[16];
    if (p < MP_OIDAS)
        return p_dibuja(p, i);
    if (p == MP_OIDAS) {
        static uint32_t n;
        if (!i) {
            n = o_ordena();
            o_de = o_de < n ? o_de : 0u;
            ic_gfx_text(8, 6, !n ? T("AUN NO SE HA OIDO A NADIE", "NOBODY HEARD YET") : T("OIDAS: TOCA UNA PARA PREGUNTARLE ALGO", "HEARD: TOUCH ONE TO ASK SOMETHING"), 2, IC_COL_TEXT_SUB);
        } else if (i <= OF) {
            if (o_de + i > n)
                return 0;
            const Oi *const o = &oi[(uint8_t)o_ord[o_de + i - 1u]];
            strcpy(b, o->call);
            o_snr(c, o->snr);
            strcat(c, " dB");
            o_pon(b, 12, c);
            o_hace(c, o->seg);
            o_pon(b, 20, c);
            o_pon(b, 28, o->loc);
            strcpy(numero(c, (uint32_t)o->hz), " Hz");
            o_pon(b, 32u + (o->hz < 1000), c);
            ic_gfx_text(8, 32u + 27u * (i - 1u), b, 2, Js_Seg() - o->seg < 300u ? IC_COL_TEXT : IC_COL_TEXT_SUB);
        } else {
            static const char *const t[2][5] = { { "VOLVER", "MAS", "BUZON", "AUTO", "BORRAR" }, { "BACK", "MORE", "INBOX", "AUTO", "CLEAR" } };
            const uint32_t k = i - OF - 1u;
            c[0] = 0;
            if (k == 2u && oid_nuevos)
                strcpy(numero(c, oid_nuevos), T(" NUEVOS", " NEW"));
            boton(8u + 94u * k, PIE, 88, PIE_H, k == 3u && oid_auto, t[idioma & 1u][k], k == 3u ? oid_auto ? T("CONTESTA", "ANSWERS") : T("APAGADO", "OFF") : c[0] ? c : 0);
            return k == 4u;
        }
        return 0;
    }
    if (p == MP_ORDEN) {
        if (!i) {
            strcpy(b, o_sel.call);
            strcat(b, "  ");
            o_snr(b + strlen(b), o_sel.snr);
            strcat(b, T(" dB  HACE ", " dB  AGO: "));
            o_hace(b + strlen(b), o_sel.seg);
            strcat(strcat(b, "  "), o_sel.loc);
            ic_gfx_text(8, 6, b, 2, IC_COL_TEXT);
        } else if (i <= 12u) {
            o_snr(c, o_sel.snr);
            boton(8u + 157u * ((i - 1u) % 3u), 28u + 47u * ((i - 1u) / 3u), 150, 45, 0, orden_t[idioma & 1u][i - 1u], i == 7u ? c : orden_v[idioma & 1u][i - 1u]);
        } else {
            boton(8, PIE, 150, PIE_H, 0, T("VOLVER", "BACK"), 0);
            ic_gfx_text(170, PIE + 16u, T("LAS DIEZ PRIMERAS SALEN AL TOCARLAS", "THE FIRST TEN ARE SENT AT ONCE"), 1, IC_COL_TEXT_SUB);
            return 1;
        }
        return 0;
    }
    const uint32_t hay = bz_n < BN ? bz_n : BN;
    if (p == MP_BUZON) {
        if (!i) {
            ic_gfx_text(8, 6, hay ? T("BUZON: TOCA UN MENSAJE PARA LEERLO", "INBOX: TOUCH A MESSAGE TO READ IT") : T("BUZON VACIO", "INBOX IS EMPTY"), 2, IC_COL_TEXT_SUB);
            return 0;
        }
        if (i <= OF) {
            if (o_lee + i > hay)
                return 0;
            const Bz *const m = &bz[(bz_n - o_lee - i) % BN];
            memcpy(b, m->cuando + 8, 2); b[2] = '/';
            memcpy(b + 3, m->cuando + 5, 2); b[5] = ' ';
            strcpy(b + 6, m->cuando + 11);
            strcat(strcat(b, " "), m->de);
            o_pon(b, 22, "");
            strncpy(b + strlen(b), m->t, 38u - strlen(b));
            b[38] = 0;
            ic_gfx_text(8, 32u + 27u * (i - 1u), b, 2, m->nuevo ? IC_COL_WARN : IC_COL_TEXT);
            return 0;
        }
        boton(8, PIE, 150, PIE_H, 0, T("VOLVER", "BACK"), 0);
        boton(165, PIE, 150, PIE_H, 0, T("MAS", "MORE"), 0);
        return 1;
    }
    const Bz *const m = &bz[o_de % BN];
    if (!i) {
        strcpy(b, m->de);
        strcat(strcat(b, "  "), m->cuando);
        ic_gfx_text(8, 6, b, 2, IC_COL_TEXT_SUB);
        return 0;
    }
    const char *s = m->t;
    for (uint32_t k = 1; k <= 10u; k++) {
        uint32_t n = 0, esp = 0;
        for (; s[n] && n < 38u; n++)
            esp = s[n] == ' ' ? n : esp;
        if (s[n] && s[n] != ' ' && esp > 18u)
            n = esp;
        if (k == i && n) {
            memcpy(b, s, n);
            b[n] = 0;
            ic_gfx_text(8, 34u + 18u * (i - 1u), b, 2, IC_COL_TEXT);
            return 0;
        }
        s += n;
        while (*s == ' ')
            s++;
    }
    boton(8, PIE, 150, PIE_H, 0, T("VOLVER", "BACK"), 0);
    boton(322, PIE, 150, PIE_H, 1, T("RESPONDER", "ANSWER"), 0);
    return 1;
}

static void o_atras(uint32_t p)
{
    if (p < MP_OIDAS) {
        p_atras(p);
    } else if (p == MP_OIDAS || tec_abierto) {
        Men_Cierra();
    } else {
        if (p == MP_LEER)
            o_de = 0;
        Men_Abre(p == MP_LEER ? MP_BUZON : MP_OIDAS);
    }
}

static int o_toca(uint32_t p, uint32_t x, uint32_t y)
{
    if (p < MP_OIDAS)
        return p_toca(p, x, y);
    const uint32_t f = y < 28u ? 99u : (y - 28u) / 27u, hay = bz_n < BN ? bz_n : BN;
    if (y >= PIE) {
        if (p == MP_OIDAS) {
            const uint32_t k = x < 8u ? 0u : (x - 8u) / 94u;
            if (!k) {
                o_atras(p);
                return MEN_NADA;
            } else if (k == 1u) {
                o_de = o_de + OF < oid_n ? o_de + OF : 0u;
            } else if (k == 2u) {
                o_lee = 0;
                Men_Abre(MP_BUZON);
                return MEN_NADA;
            } else if (k == 3u) {
                if (!oid_auto && Men_Pide())             /* sin indicativo no se transmite */
                    return MEN_NADA;
                oid_auto ^= 1u;
                au_hay = 0;
                ic_log_u32("js8.auto", oid_auto);
            } else {
                memset(oi, 0, sizeof oi);
                oid_n = o_de = 0;
                Js_Borra();
            }
            Men_Abre(p);
        } else if (x < 160u) {
            o_atras(p);
        } else if (p == MP_BUZON && x < 320u) {
            o_lee = o_lee + OF < hay ? o_lee + OF : 0u;
            Men_Abre(p);
        } else if (p == MP_LEER && x >= 320u) {
            char q[12];
            strcpy(q, bz[o_de % BN].de);
            const Oi *const o = o_busca(q, 0);
            o_de = 0;
            Js_Escribe(q, "", o ? o->snr : 99);
        }
        return MEN_NADA;
    }
    if (p == MP_OIDAS && f < OF && o_de + f < oid_n) {
        o_sel = oi[(uint8_t)o_ord[o_de + f]];
        Men_Abre(MP_ORDEN);
    } else if (p == MP_BUZON && f < OF && o_lee + f < hay) {
        o_de = bz_n - o_lee - f - 1u;
        Bz *const m = &bz[o_de % BN];
        if (m->nuevo && oid_nuevos)
            oid_nuevos--;
        m->nuevo = 0;
        Men_Abre(MP_LEER);
    } else if (p == MP_ORDEN) {
        const uint32_t i = rejilla(x, y, 47);
        char q[40];
        if (i >= 12u)
            return MEN_NADA;
        if (i >= 10u) {
            Js_Escribe(o_sel.call, i == 10u ? "MSG " : "", o_sel.snr);
            return MEN_NADA;
        }
        strcat(strcat(strcpy(q, o_sel.call), " "), orden_t[0][i]);
        if (i == 6u) {
            strcat(q, " ");
            o_snr(q + strlen(q), o_sel.snr);
        }
        Js_Manda(o_sel.call, q, o_sel.snr);
    }
    return MEN_NADA;
}

void Oid_Carga(void)
{
    static const Men_Propia pag = { o_dibuja, o_toca, o_atras };
    bz = (Bz *)ic_alloc(BN * sizeof *bz);
    if (bz)
        b_lee();
    men_propia = &pag;
}
