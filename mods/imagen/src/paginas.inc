/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: ver paginas.h. Se incluye detras de menu.inc */
#include "paginas.h"
#include "letras.h"
#include "faxhoras.h"

/* ---- el letrero de la foto ---- */
volatile uint32_t foto_txt, foto_fsk = 1, pag_cambio;
char foto_su[12];
static uint32_t foto_call = 1;
static char foto_rsv[5] = "595", foto_libre[21];
static char l_txt[2][28];                                /* arriba y abajo */
static uint32_t l_n[2], l_e[2];                          /* letras, y puntos por punto de letra */
static volatile uint32_t g_guarda;
static uint32_t g_edita;
static char g_kb[24];

void Pag_Prepara(void)
{
    char *b = l_txt[1];
    strcpy(l_txt[0], foto_call ? mi_call : "");
    *b = 0;
    if (foto_txt == FT_CQ) {
        strcpy(b, "CQ SSTV");
    } else if (foto_txt == FT_LIBRE) {
        strcpy(b, foto_libre);
    } else if (foto_txt == FT_73) {
        strcpy(b, "73 TNX ");
        strcat(b, foto_su);
    } else if (foto_txt) {
        strcpy(b, foto_su);
        strcat(b, foto_txt == FT_CONTESTA ? " DE " : " RSV ");
        strcat(b, foto_txt == FT_CONTESTA ? mi_call : foto_rsv);
        if (b[0] == ' ')
            memmove(b, b + 1, strlen(b));
    }
    for (uint32_t i = 0; i < 2u; i++) {
        l_n[i] = (uint32_t)strlen(l_txt[i]);
        while (l_n[i] && l_txt[i][l_n[i] - 1u] == ' ')
            l_n[i]--;
        l_e[i] = l_n[i] > 16u ? 2u : 3u;
    }
}

const uint8_t *Pag_Capa(uint32_t x, uint32_t y)
{
    static const uint8_t blanco[3] = { 255, 255, 255 }, negro[3];
    const uint32_t i = y >= 128u, e = l_e[i], al = 9u * e, y0 = i ? 244u - al : 12u;       /* con sitio para los modos de 240 lineas */
    if (!l_n[i] || y < y0 || y >= y0 + al || x < 8u || x >= 8u + 6u * e * l_n[i] + e)
        return 0;
    const uint32_t gx = (x - 8u) / e, gy = (y - y0) / e;
    if (!gx || !gy || gy > 7u || (gx - 1u) % 6u == 5u)
        return negro;
    const char c = l_txt[i][(gx - 1u) / 6u];
    return c >= '/' && c <= 'Z' && letras[c - '/'][gy - 1u] >> (4u - (gx - 1u) % 6u) & 1u ? blanco : negro;
}

/* ---- horarios de fax ---- */
#define HN 200u
#define HE 6u
typedef struct { uint16_t min; uint8_t est; char t[17]; } Hora;
static Hora *hor;
static uint32_t hor_n, est_n, h_desde, h_est = 99u, h_mal;
static struct { char n[6]; uint32_t hz[4]; } est[HE];

static uint32_t h_ahora(void)
{
    struct ic_clock t;
    ic_clock(&t);
    return (uint32_t)((int32_t)(t.hour * 60u + t.min) + 1440 - mi_utc * 60) % 1440u;
}

static void h_linea(char *s)                             /* "DWD 3853.1 7878.1" o "0430 DWD ANALISIS" */
{
    while (*s == ' ')
        s++;
    if (*s >= '0' && *s <= '9') {
        uint32_t v = 0, n = 0;
        for (; *s >= '0' && *s <= '9'; s++, n++)
            v = v * 10u + (uint32_t)(*s - '0');
        while (*s == ' ')
            s++;
        if (n != 4u || v / 100u > 23u || v % 100u > 59u || hor_n >= HN)
            return;
        for (uint32_t i = 0; i < est_n; i++) {
            const uint32_t k = (uint32_t)strlen(est[i].n);
            if (strncmp(s, est[i].n, k) || s[k] != ' ')
                continue;
            Hora *h = &hor[hor_n++];
            h->min = (uint16_t)(v / 100u * 60u + v % 100u);
            h->est = (uint8_t)i;
            strncpy(h->t, s + k + 1u, sizeof h->t - 1u);
            h->t[sizeof h->t - 1u] = 0;
            return;
        }
        return;
    }
    if (*s < 'A' || *s > 'Z' || est_n >= HE)
        return;
    uint32_t n = 0, f = 0;
    memset(&est[est_n], 0, sizeof est[0]);
    for (; *s && *s != ' '; s++)
        if (n < 5u)
            est[est_n].n[n++] = *s;
    while (*s && f < 4u) {
        uint32_t hz = 0, dec = 0, punto = 0;
        while (*s == ' ')
            s++;
        const char *de = s;
        for (; (*s >= '0' && *s <= '9') || *s == '.'; s++) {
            if (*s == '.')
                punto = 1;
            else if (dec < 3u && hz < 100000000u)
                hz = hz * 10u + (uint32_t)(*s - '0'), dec += punto;
        }
        if (s == de)
            break;
        for (; dec < 3u; dec++)
            hz *= 10u;
        if (hz >= 30000u && hz < 60000000u)
            est[est_n].hz[f++] = hz;
    }
    if (f)
        est_n++;
}

static const char H_ARCH[] = "C:\\IC-705\\FAXHORA.TXT";

static void h_escribe(void)                              /* la primera vez, el de fabrica */
{
    static const char *const cod[2][13] = {
        { "ANALISIS", "PRESION", "OLAS", "VIENTO", "500 HPA", "850 HPA", "HIELOS", "TEMP. DEL MAR", "CICLONES", "LLUVIA", "TEMPORALES", "FRENTES MAR", "HORARIOS" },
        { "ANALYSIS", "PRESSURE", "WAVES", "WIND", "500 HPA", "850 HPA", "ICE", "SEA TEMP", "TROPICAL", "RAIN", "GALES", "OCEAN FRONTS", "SCHEDULE" } };
    char b[256], *p = b;
    const int f = ic_file_open(H_ARCH, 1);
    if (f < 0)
        return;
    const char *cab = T("# HORARIOS DE FAX, EN UTC. SE PUEDEN CAMBIAR.\r\n# EMISORA Y SUS DIALES EN KHZ (USB, 1,9 POR DEBAJO)\r\n",
                        "# FAX SCHEDULES, UTC. YOU CAN EDIT THEM.\r\n# STATION AND DIAL FREQUENCIES IN KHZ (USB, 1.9 BELOW)\r\n");
    ic_file_write(f, cab, (uint32_t)strlen(cab));
    ic_file_write(f, FH_EST, sizeof FH_EST - 1u);
    for (uint32_t i = 0; i < sizeof fh / sizeof *fh; i++) {
        const uint32_t h = fh[i].h;
        *p++ = (char)('0' + fh[i].hm / 1000u);
        *p++ = (char)('0' + fh[i].hm / 100u % 10u);
        *p++ = (char)('0' + fh[i].hm / 10u % 10u);
        *p++ = (char)('0' + fh[i].hm % 10u);
        strcpy(p, i < FH_DWD ? " DWD " : " GYA ");
        strcat(p, cod[idioma & 1u][fh[i].c]);
        p += strlen(p);
        if (h) {
            *p++ = ' ';
            *p++ = '+';
            if (h > 99u)
                *p++ = '1';
            *p++ = (char)('0' + h / 10u % 10u);
            *p++ = (char)('0' + h % 10u);
            *p++ = 'H';
        }
        *p++ = '\r';
        *p++ = '\n';
        if (p - b > 200) {
            ic_file_write(f, b, (uint32_t)(p - b));
            p = b;
        }
    }
    ic_file_write(f, b, (uint32_t)(p - b));
    ic_file_close(f);
}

static void h_lee(void)
{
    char b[128], l[64];
    uint32_t n = 0;
    int k, f = ic_file_open(H_ARCH, 0);
    if (f < 0) {
        h_escribe();
        f = ic_file_open(H_ARCH, 0);
    }
    if (f < 0 || !hor)
        return;
    while ((k = ic_file_read(f, b, sizeof b)) > 0)
        for (int i = 0; i < k; i++) {
            const char c = b[i];
            if (c == '\n' || c == '\r') {
                l[n] = 0;
                h_linea(l);
                n = 0;
            } else if (n < sizeof l - 1u) {
                l[n++] = (uint8_t)c < 32u ? ' ' : c;
            }
        }
    l[n] = 0;
    h_linea(l);
    ic_file_close(f);
    ic_log_u32("imagen.horarios", hor_n);
}

/* la k-esima emision a partir de hace diez minutos (un mapa dura eso) */
static const Hora *h_k(uint32_t k)
{
    const uint32_t de = (h_ahora() + 1430u) % 1440u;
    uint32_t antes = 0, a_i = 0;
    const Hora *h = 0;
    for (uint32_t v = 0; v <= k; v++) {
        uint32_t mejor = 1440u, m_i = 0;
        for (uint32_t i = 0; i < hor_n; i++) {
            const uint32_t t = (hor[i].min + 1440u - de) % 1440u;
            if (t < mejor && (!v || t > antes || (t == antes && i > a_i))) {
                mejor = t;
                m_i = i;
            }
        }
        if (mejor == 1440u)
            return 0;
        antes = mejor;
        a_i = m_i;
        h = &hor[m_i];
    }
    return h;
}

/* ---- las paginas ---- */
#define HF 7u                                            /* filas */
static int g_dibuja(uint32_t p, uint32_t i)
{
    static const char *const n[2][FT_N] = { { "NADA", "CQ SSTV", "CONTESTAR", "INFORME", "73", "OTRO TEXTO" }, { "NOTHING", "CQ SSTV", "ANSWER", "REPORT", "73", "MY TEXT" } };
    char b[40];
    if (p == MP_FOTO) {
        if (!i) {
            ic_gfx_text(8, 6, T("QUE SE ESCRIBE EN LA FOTO", "WHAT IS WRITTEN ON THE PICTURE"), 2, IC_COL_TEXT_SUB);
        } else if (i <= FT_N) {
            boton(8u + 157u * ((i - 1u) % 3u), 28u + 47u * ((i - 1u) / 3u), 150, 45, foto_txt == i - 1u, n[idioma & 1u][i - 1u], i == FT_N && foto_libre[0] ? foto_libre : 0);
        } else if (i == FT_N + 1u) {
            boton(8, 122, 150, 45, foto_call, T("MI INDICATIVO", "MY CALLSIGN"), T("ARRIBA", "AT THE TOP"));
        } else if (i == FT_N + 2u) {
            boton(165, 122, 150, 45, 0, T("PARA", "TO"), foto_su[0] ? foto_su : "-");
        } else if (i == FT_N + 3u) {
            boton(322, 122, 150, 45, 0, T("INFORME", "REPORT"), foto_rsv);
        } else {
            boton(8, 169, 307, 45, foto_fsk, "FSKID", T("TU INDICATIVO, EN TONOS", "YOUR CALLSIGN, IN TONES"));
            boton(8, PIE, 150, PIE_H, 0, T("VOLVER", "BACK"), 0);
            return 1;
        }
        return 0;
    }
    if (!i) {
        const uint32_t m = h_ahora();
        strcpy(b, h_mal ? T("LA RADIO NO ACEPTA ESA FRECUENCIA", "FREQUENCY NOT ACCEPTED") : hor_n ? T("MAPAS DE FAX. UTC ", "FAX MAPS. UTC ") : T("SIN HORARIOS: MIRA FAXHORA.TXT", "NO SCHEDULE: SEE FAXHORA.TXT"));
        if (hor_n && !h_mal) {
            char h[6] = { (char)('0' + m / 600u), (char)('0' + m / 60u % 10u), ':', (char)('0' + m % 60u / 10u), (char)('0' + m % 10u), 0 };
            strcat(b, h);
        }
        ic_gfx_text(8, 6, b, 2, h_mal ? IC_COL_WARN : IC_COL_TEXT_SUB);
        return 0;
    }
    if (i <= HF) {
        const Hora *h = h_k(h_desde + i - 1u);
        if (!h)
            return 0;
        if (h_est >= est_n)
            h_est = h->est;
        const uint32_t y = 28u + 27u * (i - 1u);
        if (h->est == h_est)
            ic_gfx_fill(4, y, 308, 25, IC_COL_TITLE_BG);
        b[0] = (char)('0' + h->min / 600u); b[1] = (char)('0' + h->min / 60u % 10u); b[2] = ':';
        b[3] = (char)('0' + h->min % 60u / 10u); b[4] = (char)('0' + h->min % 10u); b[5] = ' '; b[6] = 0;
        strcat(b, est[h->est].n);
        strcat(b, " ");
        strncpy(b + strlen(b), h->t, sizeof b - 1u - strlen(b));
        b[25] = 0;
        ic_gfx_text(8, y + 6u, b, 2, (h->min + 1440u - h_ahora()) % 1440u >= 1430u ? IC_COL_WARN : IC_COL_TEXT);       /* naranja: empezado */
        return 0;
    }
    if (i <= HF + 4u) {
        const uint32_t k = i - HF - 1u;
        if (h_est < est_n && est[h_est].hz[k]) {
            char *q = khz(b, est[h_est].hz[k]);
            *q = 0;
            boton(322, 28u + 47u * k, 150, 45, est[h_est].hz[k] == ic_frequency_hz(), b, est[h_est].n);
        }
        return 0;
    }
    boton(8, PIE, 146, PIE_H, 0, T("VOLVER", "BACK"), 0);
    boton(166, PIE, 146, PIE_H, 0, T("MAS TARDE", "LATER"), 0);
    return 1;
}

static void g_atras(uint32_t p)
{
    if (tec_abierto) {
        g_edita = 0;
        Men_Abre(p);
    } else {
        Men_Cierra();
    }
}

static int g_vale(char c) { return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '/' || c == '?'; }

static void g_teclado(uint32_t que)
{
    const char *const t[3] = { T("INDICATIVO DEL OTRO", "HIS CALLSIGN"), T("INFORME (595)", "REPORT (595)"), T("TEXTO PARA LA FOTO", "TEXT FOR THE PICTURE") };
    static const uint8_t max[3] = { 11, 4, 20 };
    strcpy(g_kb, que == 1u ? foto_su : que == 2u ? foto_rsv : foto_libre);
    g_edita = que;
    Tec_Abre(t[que - 1u], g_kb, max[que - 1u], "OK", 0);
    tec_vale = g_vale;
    m_apertura++;
}

int Pag_Menu(int r)
{
    if (men_pag < MP_PROPIA || !g_edita)
        return 0;
    if (r == MEN_TEC + TEC_VOLVER) {
        g_atras(men_pag);
    } else if (r == MEN_TEC + TEC_OK) {
        strcpy(g_edita == 1u ? foto_su : g_edita == 2u ? foto_rsv : foto_libre, g_kb);
        g_guarda |= g_edita == 3u;
        g_edita = 0;
        pag_cambio++;
        Men_Abre(MP_FOTO);
    } else {
        return 0;
    }
    return 1;
}

static int g_toca(uint32_t p, uint32_t x, uint32_t y)
{
    if (y >= PIE) {
        if (x < 160u) {
            g_atras(p);
        } else if (x < 318u && p == MP_HORAS) {
            h_desde = h_desde + HF < hor_n ? h_desde + HF : 0u;
            h_est = 99u;
            Men_Abre(p);
        }
        return MEN_NADA;
    }
    if (y < 28u)
        return MEN_NADA;
    if (p == MP_HORAS) {
        if (x < 316u) {
            const uint32_t i = (y - 28u) / 27u;
            const Hora *h = i < HF ? h_k(h_desde + i) : 0;
            if (h)
                h_est = h->est;
        } else {
            const uint32_t k = (y - 28u) / 47u;
            if (k > 3u || h_est >= est_n || !est[h_est].hz[k])
                return MEN_NADA;
            int r = ic_radio_mode(MEN_USB, 0);
            if (!r)
                r = ic_radio_tune(est[h_est].hz[k]);
            ic_log_u32("menu.banda", (uint32_t)r);
            h_mal = r != 0;
            if (!r) {
                Men_Cierra();
                return MEN_NADA;
            }
        }
        Men_Abre(p);
        return MEN_NADA;
    }
    const uint32_t i = rejilla(x, y, 47);
    if (i < FT_N) {
        foto_txt = i;
        if (i == FT_LIBRE) {
            g_teclado(3);
            return MEN_NADA;
        }
    } else if (i == 6u) {
        foto_call ^= 1u;
        g_guarda = 1;
    } else if (i == 7u || i == 8u) {
        g_teclado(i - 6u);
        return MEN_NADA;
    } else if (i == 9u || i == 10u) {
        foto_fsk ^= 1u;
        g_guarda = 1;
    }
    pag_cambio++;
    Men_Abre(p);
    return MEN_NADA;
}

void Pag_Carga(void)
{
    static const Men_Propia pag = { g_dibuja, g_toca, g_atras };
    foto_call = (uint32_t)ic_setting_int("rotulo");
    foto_fsk = (uint32_t)ic_setting_int("fskid");
    strncpy(foto_libre, ic_setting_str("libre"), sizeof foto_libre - 1u);
    hor = (Hora *)ic_alloc(HN * sizeof *hor);
    h_lee();
    men_propia = &pag;
}

void Pag_Hilo(void)
{
    if (!g_guarda || men_pag >= MP_PROPIA)
        return;
    g_guarda = 0;
    ic_setting_set("rotulo", foto_call ? "true" : "false");
    ic_setting_set("fskid", foto_fsk ? "true" : "false");
    ic_setting_set("libre", foto_libre);
    ic_log_u32("imagen.ajustes", (uint32_t)ic_settings_save());
}
