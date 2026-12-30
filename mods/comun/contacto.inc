/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: textos, corresponsal, CQ repetido y log. Se incluye detras de menu.inc. */
#include "contacto.h"
#include "letra2_usa.h"

#define FRASES 12u
#define F_ROT  10u
#define F_TXT  120u
typedef struct { char rot[F_ROT], t[F_TXT + 1u]; } Frase;
static Frase *fr;
static struct { char call[12], nombre[13], rst_s[5], rst_r[5], nr_r[9]; struct ic_clock desde; } ct;
static char ultimo_env[241], antes[F_TXT + 1u], c_num[9], hecho[12];
static uint32_t c_edita, c_cambia, c_suelto, c_vuelve;   /* c_edita: 1.. un texto; 21.. un campo. c_suelto: la pagina se abrio tocando un indicativo */
static volatile uint32_t c_guarda, c_apunta;
static uint32_t c_idioma;                                /* el de los textos que hay */
static volatile int c_res;                               /* 1 apuntado, -1 falta el indicativo, -2 la SD */
static volatile uint32_t rep_on, rep_van, rep_veces = 10, rep_pausa = 10, rep_en;
static uint32_t rep_fin, rep_sale;

const char *const con_boton_es[4] = { "TEXTOS", "ULTIMO", "DATOS", "CQ REP" }, *const con_boton_en[4] = { "TEXTS", "LAST", "DATA", "CQ REP" };

/* ---- los textos ---- */
static const char *const de_serie[2][FRASES][2] = {
    { { "CQ", "CQ CQ CQ DE <MYCALL> <MYCALL> <MYCALL> PSE K" }, { "CQ TEST", "CQ TEST DE <MYCALL> <MYCALL> TEST" }, { "RESPONDE", "<CALL> DE <MYCALL> <MYCALL> K" },
      { "INFORME", "<CALL> DE <MYCALL> UR RST <RST> <RST> OP <MYNAME> <MYNAME> QTH <MYQTH> <MYLOC> HW? <CALL> DE <MYCALL> K" },
      { "CONCURSO", "<CALL> <RST> <NR> <NR>" }, { "ESTACION", "RIG ICOM IC-7300 HW? <CALL> DE <MYCALL> K" }, { "REPITE", "<CALL> DE <MYCALL> PSE AGN AGN K" },
      { "73", "<CALL> DE <MYCALL> TNX QSO 73 73 SK" }, { "EJERCICIO", "EJERCICIO EJERCICIO EJERCICIO DE <MYCALL> <MYLOC> ESTO ES UN SIMULACRO K" },
      { "LIBRE 1", "" }, { "LIBRE 2", "" }, { "LIBRE 3", "" } },
    { { "CQ", "CQ CQ CQ DE <MYCALL> <MYCALL> <MYCALL> PSE K" }, { "CQ TEST", "CQ TEST DE <MYCALL> <MYCALL> TEST" }, { "ANSWER", "<CALL> DE <MYCALL> <MYCALL> K" },
      { "REPORT", "<CALL> DE <MYCALL> UR RST <RST> <RST> OP <MYNAME> <MYNAME> QTH <MYQTH> <MYLOC> HW? <CALL> DE <MYCALL> K" },
      { "CONTEST", "<CALL> <RST> <NR> <NR>" }, { "STATION", "RIG ICOM IC-7300 HW? <CALL> DE <MYCALL> K" }, { "AGAIN", "<CALL> DE <MYCALL> PSE AGN AGN K" },
      { "73", "<CALL> DE <MYCALL> TNX QSO 73 73 SK" }, { "EXERCISE", "EXERCISE EXERCISE EXERCISE DE <MYCALL> <MYLOC> THIS IS A DRILL K" },
      { "FREE 1", "" }, { "FREE 2", "" }, { "FREE 3", "" } } };

static void f_serie(uint32_t ing)
{
    const char *const (*const s)[2] = con_app.serie ? con_app.serie[ing] : de_serie[ing];
    for (uint32_t i = 0; i < FRASES; i++) {
        strcpy(fr[i].rot, s[i][0]);
        strcpy(fr[i].t, s[i][1]);
    }
}

/* al cambiar de idioma: los textos que siguen como vinieron pasan al nuevo; los que ha escrito el operador no se tocan */
static int f_traduce(uint32_t ing)
{
    const char *const (*const de)[2] = con_app.serie ? con_app.serie[ing ^ 1u] : de_serie[ing ^ 1u];
    const char *const (*const a)[2] = con_app.serie ? con_app.serie[ing] : de_serie[ing];
    int n = 0;
    for (uint32_t i = 0; i < FRASES; i++) {
        if (!strcmp(fr[i].rot, de[i][0]) && strcmp(de[i][0], a[i][0])) { strcpy(fr[i].rot, a[i][0]); n++; }
        if (!strcmp(fr[i].t, de[i][1]) && strcmp(de[i][1], a[i][1])) { strcpy(fr[i].t, a[i][1]); n++; }
    }
    return n;
}

static void f_guarda(void)
{
    static const char cab[] = "; LINCE 7300. NOMBRE=TEXTO, 12 lineas / 12 lines. <MYCALL> <CALL> <RST> <NR> <NAME> <MYNAME> <MYQTH> <MYLOC>\r\n";
    ic_file_delete(con_app.archivo);
    const int f = ic_file_open(con_app.archivo, 1);
    int ok = f >= 0 && ic_file_write(f, cab, sizeof cab - 1u) == (int)(sizeof cab - 1u);
    for (uint32_t i = 0; ok && i < FRASES; i++) {
        char b[F_ROT + F_TXT + 4u];
        strcpy(b, fr[i].rot);
        strcat(b, "=");
        strcat(b, fr[i].t);
        strcat(b, "\r\n");
        ok = ic_file_write(f, b, (uint32_t)strlen(b)) == (int)strlen(b);
    }
    if (f >= 0)
        ok = ic_file_close(f) == 0 && ok;
    ic_log_u32("textos.guardados", (uint32_t)ok);
}

/* NOMBRE=TEXTO; las lineas que empiezan por ; y las vacias no cuentan. Lo que sobra de largo se corta */
static int f_lee(void)
{
    char b[64], l[F_ROT + F_TXT + 24u];
    uint32_t n = 0, van = 0;
    const int f = ic_file_open(con_app.archivo, 0);
    if (f < 0)
        return 0;
    for (int r = 1; r > 0 && van < FRASES; ) {
        r = ic_file_read(f, b, sizeof b);
        for (int i = 0; i < (r > 0 ? r : 1) && van < FRASES; i++) {
            const char x = r > 0 ? b[i] : '\n';
            if (x != '\n' && x != '\r') {
                if (n + 1u < sizeof l && (uint8_t)x >= 32u && (uint8_t)x < 127u)
                    l[n++] = x >= 'a' && x <= 'z' ? (char)(x - 32) : x;
                continue;
            }
            l[n] = 0;
            n = 0;
            char *const ig = strchr(l, '=');
            if (l[0] == ';' || !ig)
                continue;
            *ig = 0;
            memset(&fr[van], 0, sizeof fr[van]);
            strncpy(fr[van].rot, l, F_ROT - 1u);
            strncpy(fr[van].t, ig + 1, F_TXT);
            van++;
        }
    }
    ic_file_close(f);
    ic_log_u32("textos.leidos", van);
    return van != 0;
}

static const Men_Propia propia;

static void con_tecla(int k);
void Con_Carga(void)                                     /* despues de Men_Carga: hace falta saber el idioma */
{
    tec_fuera = con_tecla;
    fr = (Frase *)ic_alloc(FRASES * sizeof *fr);
    if (!fr)
        return;
    memset(fr, 0, FRASES * sizeof *fr);
    f_serie(idioma & 1u);
    c_idioma = idioma & 1u;
    if (!f_lee())
        c_guarda = 2;                                    /* que este en la SD, para cambiarlo en el ordenador */
    men_propia = &propia;
}

/* ---- log ADIF ---- */
static char *campo(char *p, const char *n, const char *v)
{
    uint32_t k = (uint32_t)strlen(v);
    if (!k)
        return p;
    *p++ = '<';
    while (*n) *p++ = *n++;
    *p++ = ':';
    if (k >= 10u)
        *p++ = (char)('0' + k / 10u);
    *p++ = (char)('0' + k % 10u);
    *p++ = '>';
    while (*v) *p++ = *v++;
    *p++ = ' ';
    *p = 0;
    return p;
}

static void cifras_de(char *p, uint32_t v, uint32_t n)   /* con ceros delante */
{
    p[n] = 0;
    while (n) {
        p[--n] = (char)('0' + v % 10u);
        v /= 10u;
    }
}

static void a_utc(struct ic_clock *c)
{
    static const uint8_t dias[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int h = (int)c->hour - (int)mi_utc;
    if (c->month < 1 || c->month > 12 || c->day < 1)
        return;
    if (h < 0) {
        h += 24;
        if (c->day > 1) {
            c->day--;
        } else {
            if (c->month > 1) {
                c->month--;
            } else {
                c->month = 12;
                c->year--;
            }
            c->day = (uint8_t)(dias[c->month - 1u] + (c->month == 2 && c->year % 4u == 0));
        }
    } else if (h > 23) {
        h -= 24;
        if (++c->day > dias[c->month - 1u] + (c->month == 2 && c->year % 4u == 0)) {
            c->day = 1;
            if (++c->month > 12) {
                c->month = 1;
                c->year++;
            }
        }
    }
    c->hour = (uint8_t)h;
}

static const char *banda_de(uint32_t hz)
{
    static const struct { uint16_t lo, hi; char n[5]; } b[] = { { 1800, 2000, "160m" }, { 3500, 4000, "80m" }, { 5000, 5500, "60m" }, { 7000, 7300, "40m" },
        { 10100, 10150, "30m" }, { 14000, 14350, "20m" }, { 18068, 18168, "17m" }, { 21000, 21450, "15m" }, { 24890, 24990, "12m" }, { 28000, 29700, "10m" },
        { 50000, 54000, "6m" } };
    for (uint32_t i = 0; i < sizeof b / sizeof *b; i++)
        if (hz / 1000u >= b[i].lo && hz / 1000u <= b[i].hi)
            return b[i].n;
    return hz >= 70000000u && hz <= 70500000u ? "4m" : "";
}

static int apunta(void)
{
    static const char ruta[] = "C:\\IC-705\\LINCELOG.ADI", cab[] = "LINCE 7300\r\n<ADIF_VER:5>3.1.4 <PROGRAMID:10>LINCE-7300 <EOH>\r\n";
    static char b[400];
    char v[20], sub[20] = "";
    struct ic_clock t = ct.desde;
    if (!t.year)
        ic_clock(&t);
    a_utc(&t);
    const char *const modo = con_app.modo(sub);
    const uint32_t hz = con_app.hz();
    char *p = campo(b, "CALL", ct.call);
    p = campo(p, "MODE", modo);
    p = campo(p, "SUBMODE", sub);
    cifras_de(v, t.year, 4); cifras_de(v + 4, t.month, 2); cifras_de(v + 6, t.day, 2);
    p = campo(p, "QSO_DATE", v);
    cifras_de(v, t.hour, 2); cifras_de(v + 2, t.min, 2); cifras_de(v + 4, t.sec, 2);
    p = campo(p, "TIME_ON", v);
    uint32_t k = 0;
    for (uint32_t m = hz / 1000000u, d = m >= 100u ? 100u : m >= 10u ? 10u : 1u; d; d /= 10u)
        v[k++] = (char)('0' + m / d % 10u);
    v[k++] = '.';
    cifras_de(v + k, hz % 1000000u, 6);
    p = campo(p, "FREQ", v);
    p = campo(p, "BAND", banda_de(hz));
    p = campo(p, "RST_SENT", ct.rst_s);
    p = campo(p, "RST_RCVD", ct.rst_r);
    p = campo(p, "NAME", ct.nombre);
    if (ct.nr_r[0]) {                                    /* sin numero del otro no es un concurso */
        cifras_de(v, mi_nr, 4);
        p = campo(p, "STX", v);
        uint32_t cifra = 1;
        for (const char *q = ct.nr_r; *q; q++)
            cifra &= *q >= '0' && *q <= '9';
        p = campo(p, cifra ? "SRX" : "SRX_STRING", ct.nr_r);
    }
    p = campo(p, "STATION_CALLSIGN", mi_call);
    p = campo(p, "MY_GRIDSQUARE", mi_grid);
    strcpy(p, "<EOR>\r\n");
    int f = ic_file_open(ruta, 2), ok = 1;
    if (f < 0) {
        f = ic_file_open(ruta, 1);
        ok = f >= 0 && ic_file_write(f, cab, sizeof cab - 1u) == (int)(sizeof cab - 1u);
    }
    ok = ok && f >= 0 && ic_file_write(f, b, (uint32_t)strlen(b)) == (int)strlen(b);
    if (f >= 0)
        ok = ic_file_close(f) == 0 && ok;
    ic_log_u32("log.apuntado", (uint32_t)ok);
    return ok;
}

void Con_Hilo(void)
{
    if (fr && c_idioma != (idioma & 1u)) {
        c_idioma = idioma & 1u;
        if (f_traduce(c_idioma)) c_guarda = 1;
    }
    if (c_guarda && fr) {
        if (c_guarda == 2u && m_elegir)                  /* la primera vez: esperar a que elija el idioma */
            return;
        if (c_guarda == 2u)
            f_serie(idioma & 1u);
        c_guarda = 0;
        f_guarda();
    }
    if (c_apunta) {
        if (apunta()) {
            strcpy(hecho, ct.call);
            memset(&ct, 0, sizeof ct);
            mi_nr = mi_nr % 9999u + 1u;
            m_guarda = 1;
            c_res = 1;
        } else {
            c_res = -2;
        }
        c_apunta = 0;
        Men_Repinta();
    }
}

/* ---- corresponsal ---- */
const char *Con_Su(void) { return ct.call; }

static void corresponsal(const char *s)
{
    if (strcmp(ct.call, s)) {
        memset(&ct, 0, sizeof ct);
        strcpy(ct.call, s);
        ic_clock(&ct.desde);
    }
    if (!ct.rst_s[0])
        strcpy(ct.rst_s, con_app.rst);
    if (!ct.rst_r[0])
        strcpy(ct.rst_r, con_app.rst);
    c_res = 0;
}

void Con_Pon(const char *call, const char *rst)
{
    corresponsal(call);
    strncpy(ct.rst_s, rst, sizeof ct.rst_s - 1u);
}

void Con_Recorta(char *t)
{
    uint32_t n = (uint32_t)strlen(t);
    while (n && t[n - 1u] == ' ')
        t[--n] = 0;
}

int Con_Toca(const char *l, uint32_t col)
{
    char w[12], mejor[12] = "";
    uint32_t dist = 7;                                   /* un dedo son unas seis letras */
    for (uint32_t i = 0; l[i]; ) {
        uint32_t n = 0, a = i;
        while (l[i] && ((l[i] >= '0' && l[i] <= '9') || (l[i] >= 'A' && l[i] <= 'Z') || l[i] == '/')) {
            if (n < 11u)
                w[n] = l[i];
            n++; i++;
        }
        if (n >= 3u && n <= 11u) {
            w[n] = 0;
            const uint32_t d = col < a ? a - col : col >= i ? col - i + 1u : 0u;
            if (d < dist && Dat_Indicativo(w) && strcmp(w, mi_call)) {
                dist = d;
                strcpy(mejor, w);
            }
        }
        if (!n)
            i++;
    }
    if (!mejor[0])
        return 0;
    corresponsal(mejor);
    ic_log("contacto.tocado");
    ic_log(mejor);
    c_suelto = 1;
    c_cambia = 0;
    Men_Abre(MP_TEXTOS);
    return 1;
}

/* ---- escribir un texto con sus datos ---- */
static void rellena(const char *t)
{
    char s[2] = { 0, 0 };
    while (*t) {
        if (*t == '<') {
            static const char *const tag[] = { "MYCALL", "CALL", "RST", "NR", "NAME", "MYNAME", "MYQTH", "MYLOC" };
            char nr[5];
            cifras_de(nr, mi_nr, mi_nr > 999u ? 4u : 3u);
            const char *const val[] = { mi_call, ct.call, ct.rst_s[0] ? ct.rst_s : con_app.rst, nr, ct.nombre, mi_nombre, mi_qth, mi_grid };
            uint32_t i = 0, n = 0;
            for (; i < 8u; i++) {
                n = (uint32_t)strlen(tag[i]);
                if (!strncmp(t + 1, tag[i], n) && t[n + 1u] == '>')
                    break;
            }
            if (i < 8u) {
                Tec_Pon(val[i]);
                t += n + 2u;
                if (!val[i][0] && *t == ' ')             /* un dato que falta no deja dos espacios */
                    t++;
                continue;
            }
        }
        s[0] = *t++;
        Tec_Pon(s);
    }
}

void Con_Enviado(const char *t)
{
    strncpy(ultimo_env, t, sizeof ultimo_env - 1u);
}

static void escribe(const char *t, int datos)            /* abre el teclado del mensaje con eso detras de lo que hubiera */
{
    Men_Cierra();
    con_app.teclado();
    if (!tec_abierto || men_pag)                         /* antes pide el indicativo */
        return;
    uint32_t n = (uint32_t)strlen(ct.call), lleva = 0;   /* si solo estaba el indicativo, que no salga dos veces */
    for (const char *q = t; *q; q++)
        lleva |= !strncmp(q, "<CALL>", 6);
    Con_Recorta(con_app.mensaje);
    if (n && !strcmp(con_app.mensaje, ct.call) && (lleva || !strncmp(t, "CQ", 2) || !strncmp(t, "HB", 2) || t[0] == '@')) {
        con_app.mensaje[0] = 0;
        Tec_Pon("");
    }
    n = (uint32_t)strlen(con_app.mensaje);
    if (n && con_app.mensaje[n - 1u] != ' ')
        Tec_Pon(" ");
    if (datos) rellena(t); else Tec_Pon(t);
    Tec_Pon(" ");                                        /* para seguir escribiendo detras */
    m_apertura++;
}

static void con_tecla(int k)                             /* el teclado USB con el de la pantalla cerrado: escribir lo abre; F1 a F12, los textos */
{
    if (Men_Abierto()) return;
    if (k >= IC_BUS_F1 && k < IC_BUS_F1 + (int)FRASES) { if (fr && fr[k - IC_BUS_F1].t[0]) escribe(fr[k - IC_BUS_F1].t, 1); return; }
    if (k < 33 || k > 126) return;
    con_app.teclado();
    if (!tec_abierto || men_pag) return;
    const char s[2] = { (char)k, 0 };
    Tec_Pon(s);
}
int Con_Macro(uint32_t i)
{
    if (i == 1u) {
        con_app.mensaje[0] = 0;
        Tec_Pon(ultimo_env);
        return 1;
    }
    c_cambia = c_suelto = 0;
    c_vuelve = 0;
    c_res = 0;
    Men_Abre(i == 2u ? MP_CONTACTO : i == 3u ? MP_CQ : MP_TEXTOS);
    return 1;
}

/* ---- las paginas ---- */
#define CP 8u
static void campo_de(uint32_t i, const char **t, char **v, uint32_t *max)
{
    static const char *const n[2][CP] = { { "SU INDICATIVO", "SU NOMBRE", "RST ENVIADO", "RST RECIBIDO", "MI NUMERO", "SU NUMERO", "MI NOMBRE", "MI QTH" },
                                          { "HIS CALLSIGN", "HIS NAME", "RST SENT", "RST RECEIVED", "MY NUMBER", "HIS NUMBER", "MY NAME", "MY QTH" } };
    char *const d[CP] = { ct.call, ct.nombre, ct.rst_s, ct.rst_r, c_num, ct.nr_r, mi_nombre, mi_qth };
    static const uint8_t m[CP] = { 11, 12, 4, 4, 4, 8, 12, 16 };
    if (i == 4u)
        cifras_de(c_num, mi_nr, mi_nr > 999u ? 4u : 3u);
    *t = n[idioma & 1u][i];
    *v = d[i];
    *max = m[i];
}

static char *numero(char *p, uint32_t v)
{
    char b[8];
    uint32_t n = 0;
    do { b[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}

static int p_dibuja(uint32_t p, uint32_t i)
{
    char b[48];
    if (p == MP_TEXTOS) {
        if (!i) {
            strcpy(b, c_cambia ? T("TOCA EL QUE QUIERAS CAMBIAR", "TOUCH THE ONE TO CHANGE") : ct.call[0] ? T("TEXTOS PARA ", "TEXTS FOR ") : T("TEXTOS", "TEXTS"));
            if (!c_cambia)
                strcat(b, ct.call);
            ic_gfx_text(8, 6, b, 2, c_cambia ? IC_COL_WARN : IC_COL_TEXT_SUB);
        } else if (i <= FRASES && fr) {
            const Frase *const f = &fr[i - 1u];
            ic_ui_button(8u + 157u * ((i - 1u) % 3u), 28u + 47u * ((i - 1u) / 3u), 150, 43, IC_BTN_DARK, f->t[0] || c_cambia ? IC_STATE_NORMAL : IC_STATE_OFF, f->rot, 0);
        } else {
            boton(8, PIE, 110, PIE_H, 0, T("VOLVER", "BACK"), 0);
            boton(126, PIE, 110, PIE_H, c_cambia, T("CAMBIAR", "CHANGE"), 0);
            boton(244, PIE, 110, PIE_H, 0, "CQ REP", 0);
            boton(362, PIE, 110, PIE_H, 0, T("DATOS", "DATA"), 0);
            return 1;
        }
        return 0;
    }
    if (p == MP_CONTACTO) {
        if (!i) {
            struct ic_clock t;
            ic_clock(&t);
            a_utc(&t);
            strcpy(b, c_res == 1 ? T("APUNTADO ", "LOGGED ") : c_res == -1 ? T("FALTA SU INDICATIVO", "HIS CALLSIGN IS MISSING") : c_res == -2 ? T("LA SD NO GUARDA", "SD CARD NOT SAVING") : T("CONTACTO    ", "CONTACT    "));
            if (c_res == 1) {
                strcat(b, hecho);
            } else if (!c_res) {
                char *q = b + strlen(b);
                cifras_de(q, t.hour, 2); q[2] = ':';
                cifras_de(q + 3, t.min, 2);
                strcat(b, " UTC");
            }
            ic_gfx_text(8, 6, b, 2, c_res < 0 ? IC_COL_WARN : c_res ? IC_COL_TEXT : IC_COL_TEXT_SUB);
        } else if (i <= CP) {
            const char *t;
            char *v;
            uint32_t m;
            campo_de(i - 1u, &t, &v, &m);
            boton(8u + 236u * ((i - 1u) & 1u), 28u + 47u * ((i - 1u) / 2u), 228, 43, 0, t, v[0] ? v : "-");
        } else {
            boton(8, PIE, 146, PIE_H, 0, T("VOLVER", "BACK"), 0);
            boton(167, PIE, 146, PIE_H, 0, T("BORRAR", "CLEAR"), 0);
            boton(326, PIE, 146, PIE_H, 1, T("APUNTAR", "LOG IT"), 0);
            return 1;
        }
        return 0;
    }
    if (!i) {
        ic_gfx_text(8, 6, T("CQ REPETIDO", "REPEATED CQ"), 2, IC_COL_TEXT_SUB);
        ic_gfx_text(8, 34, T("LLAMA CON EL PRIMER TEXTO, ESPERA Y", "CALLS WITH THE FIRST TEXT, WAITS AND"), 2, IC_COL_TEXT);
        ic_gfx_text(8, 52, T("VUELVE A LLAMAR. PARA CON EL BOTON", "CALLS AGAIN. IT ENDS WITH THE STOP"), 2, IC_COL_TEXT);
        ic_gfx_text(8, 70, T("PARA O AL TOCAR UN INDICATIVO.", "BUTTON OR TOUCHING A CALLSIGN."), 2, IC_COL_TEXT);
        return 0;
    }
    if (i <= 2u) {
        const uint32_t y = 50u + 52u * i;
        ic_gfx_text(8, y + 14u, i == 1u ? T("ESPERA, SEGUNDOS", "WAIT, SECONDS") : T("CUANTAS VECES", "HOW MANY TIMES"), 2, IC_COL_TEXT);
        numero(b, i == 1u ? rep_pausa : rep_veces);
        ic_gfx_text(236, y + 14u, b, 2, IC_COL_TEXT);
        boton(292, y, 86, 44, 0, "-", 0);
        boton(386, y, 86, 44, 0, "+", 0);
        return 0;
    }
    boton(8, PIE, 150, PIE_H, 0, T("VOLVER", "BACK"), 0);
    boton(322, PIE, 150, PIE_H, 1, T("EMPEZAR", "START"), 0);
    return 1;
}

static void p_atras(uint32_t p)
{
    if (tec_abierto) {                                   /* de cambiar algo, sin guardarlo */
        c_edita = 0;
        Men_Abre(p);
    } else if (p == MP_TEXTOS && c_cambia) {
        c_cambia = 0;
        Men_Abre(p);
    } else if (c_vuelve && p != MP_TEXTOS) {
        c_vuelve = 0;
        Men_Abre(MP_TEXTOS);
    } else if (c_suelto) {
        c_suelto = 0;
        Men_Cierra();
    } else {
        Men_Cierra();
        con_app.teclado();
        m_apertura++;
    }
}

static int p_toca(uint32_t p, uint32_t x, uint32_t y)
{
    static const char *const tags[4] = { "MYCALL", "CALL", "RST", "NR" };
    static char tit[40];
    if (p == MP_TEXTOS && y >= PIE) {
        if (x < 122u) {
            p_atras(p);
        } else if (x < 240u) {
            c_cambia ^= 1u;
            Men_Abre(p);
        } else {
            c_vuelve = 1;
            c_res = 0;
            Men_Abre(x < 358u ? MP_CQ : MP_CONTACTO);
        }
    } else if (p == MP_TEXTOS) {
        const uint32_t i = rejilla(x, y, 47);
        if (i >= FRASES || !fr)
            return MEN_NADA;
        if (!c_cambia) {
            if (fr[i].t[0])
                escribe(fr[i].t, 1);
            return MEN_NADA;
        }
        strcpy(antes, fr[i].t);                          /* se cambia una copia */
        c_edita = 1u + i;
        strcpy(tit, T("TEXTO DE ", "TEXT OF "));
        strcat(tit, fr[i].rot);
        Tec_Abre(tit, antes, F_TXT, T("GUARDAR", "SAVE"), tags);
        m_apertura++;
    } else if (p == MP_CONTACTO && y >= PIE) {
        if (x < 160u) {
            p_atras(p);
        } else if (x < 320u) {
            memset(&ct, 0, sizeof ct);
            c_res = 0;
            Men_Abre(p);
        } else if (!Dat_Indicativo(ct.call)) {
            c_res = -1;
            Men_Abre(p);
        } else if (!c_apunta) {
            c_apunta = 1;
        }
    } else if (p == MP_CONTACTO && y >= 28u) {
        const uint32_t i = (y - 28u) / 47u * 2u + (x >= 240u);
        const char *t;
        char *v;
        uint32_t m;
        if (i >= CP || c_apunta)
            return MEN_NADA;
        campo_de(i, &t, &v, &m);
        strcpy(antes, v);
        c_edita = 21u + i;
        Tec_Abre(t, antes, m, "OK", 0);
        m_apertura++;
    } else if (p == MP_CQ && y >= PIE) {
        if (x < 160u) {
            p_atras(p);
        } else if (x >= 320u && fr) {
            Men_Cierra();
            con_app.teclado();                           /* si falta el indicativo, lo pide */
            if (men_pag)
                return MEN_NADA;
            Men_Cierra();
            rep_van = 0;
            rep_sale = 0;
            rep_fin = 0;
            rep_en = 0;
            rep_on = 1;
            ic_log("contacto.cq_repetido");
        }
    } else if (p == MP_CQ && y >= 98u && x >= 290u) {
        const int d = x >= 384u ? 1 : -1;
        if (y < 150u)
            rep_pausa = (uint32_t)((int)rep_pausa + 5 * d < 5 ? 5 : (int)rep_pausa + 5 * d > 120 ? 120 : (int)rep_pausa + 5 * d);
        else
            rep_veces = (uint32_t)((int)rep_veces + d < 1 ? 1 : (int)rep_veces + d > 50 ? 50 : (int)rep_veces + d);
        Men_Abre(p);
    }
    return MEN_NADA;
}

static const Men_Propia propia = { p_dibuja, p_toca, p_atras };

/* el teclado abierto desde una pagina nuestra */
int Con_Menu(int r)
{
    static const char *const tags[4] = { "<MYCALL>", "<CALL>", "<RST>", "<NR>" };
    if (r < MEN_TEC || men_pag < MP_PROPIA || !c_edita)
        return 0;
    r -= MEN_TEC;
    if (r >= TEC_MACRO) {
        Tec_Pon(tags[(uint32_t)(r - TEC_MACRO) & 3u]);
    } else if (r == TEC_VOLVER) {
        p_atras(men_pag);
    } else if (r == TEC_OK) {
        if (c_edita <= FRASES) {
            strcpy(fr[c_edita - 1u].t, antes);
            c_guarda = 1;
            c_cambia = 0;
        } else {
            const uint32_t i = c_edita - 21u;
            const char *t;
            char *v;
            uint32_t m;
            if (!i && antes[0] && !Dat_Indicativo(antes))
                return 1;                                /* a medias: el OK no lo acepta */
            campo_de(i, &t, &v, &m);
            if (!i && antes[0]) {
                corresponsal(antes);
            } else {
                strcpy(v, antes);
            }
            if (i == 4u) {
                uint32_t n = 0;
                for (const char *q = antes; *q >= '0' && *q <= '9'; q++)
                    n = n * 10u + (uint32_t)(*q - '0');
                mi_nr = n ? n : 1u;
            }
            if (i == 4u || i >= 6u)
                m_guarda = 1;
        }
        c_edita = 0;
        c_res = 0;
        Men_Abre(men_pag);
    }
    return 1;
}

/* ---- CQ repetido ---- */
int Con_Repite(void) { return (int)rep_on; }
void Con_Para(void) { rep_on = 0; }

void Con_Tick(uint32_t seg, uint32_t ocupado, int mal)
{
    if (!rep_on)
        return;
    if (ocupado) {
        rep_sale = 1;
        rep_fin = seg;
        return;
    }
    if (rep_sale) {                                      /* acaba de terminar una */
        rep_sale = 0;
        rep_fin = seg;
        if (mal || rep_van >= rep_veces) {
            rep_on = 0;
            return;
        }
    }
    const uint32_t van = seg - rep_fin;
    if (rep_van && van < rep_pausa) {
        rep_en = rep_pausa - van;
        return;
    }
    rep_en = 0;
    if (Men_Abierto() || rep_van >= rep_veces) {         /* con el menu abierto, esperar */
        rep_on = rep_van < rep_veces;
        return;
    }
    con_app.mensaje[0] = 0;
    con_app.teclado();
    rellena(fr[0].t);
    Men_Cierra();
    rep_van++;
    rep_fin = seg;
    con_app.envia();
}

void Con_Estado(char *b)
{
    b = numero(strcpy(b, "CQ ") + 3, rep_van);
    *b++ = '/';
    b = numero(b, rep_veces);
    if (rep_en)
        numero(strcpy(b, T(" EN ", " IN ")) + 4, rep_en);
}
