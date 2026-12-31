/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: LOGBOOK con Internet: quien es un indicativo, y subir contactos a eQSL. Sin red, la app va igual */
static const char RSET[] = "C:\\IC-705\\LOGNET.SET";
enum { S_NO, S_HAMDB, S_HAMQTH, S_QRZ, N_S };
static struct { uint32_t ver, serv; char usu[2][24], cla[2][32], hasta[16]; } rl;      /* 0: el buscador; 1: eQSL. hasta: el ultimo contacto subido */
static const char *const SERV[N_S] = { "NO", "HamDB", "HamQTH", "QRZ.com" };
static uint8_t rb[8200];
static char r_ses[48], r_call[16], r_pide[16], r_quien[64];            /* la sesion; a quien se ha buscado; lo que se sabe */
static uint32_t r_paso, r_i, r_bien, r_mal, r_todos;      /* r_paso: 0 nada, 1 sesion, 2 indicativo, 3 subiendo */
static void rl_salva(void) { ic_file_delete(RSET); const int f = ic_file_open(RSET, 1); if (f >= 0) { ic_file_write(f, &rl, sizeof rl); ic_file_close(f); } }
static void rl_lee(void)
{
    int ok = 0; const int f = ic_file_open(RSET, 0);
    if (f >= 0) { ok = ic_file_read(f, &rl, sizeof rl) == (int)sizeof rl && rl.ver == 1u && rl.serv < N_S; ic_file_close(f); }
    if (!ok) { memset(&rl, 0, sizeof rl); rl.ver = 1; rl.serv = S_HAMDB; }
    for (int i = 0; i < 2; i++) rl.usu[i][23] = rl.cla[i][31] = 0;
    rl.hasta[15] = 0; r_paso = 0; r_ses[0] = r_call[0] = r_quien[0] = 0;
}
static int saca(const char *clave, char fin, char *o, uint32_t cabe)      /* lo que hay entre la clave y fin; solo letras de las que sabemos escribir */
{
    const char *p = Red_Halla((const char *)rb, clave); uint32_t k = 0;
    o[0] = 0;
    if (!p) return 0;
    for (p += strlen(clave); *p && *p != fin && k + 1u < cabe; p++) if ((uint8_t)*p >= 32u && (uint8_t)*p < 127u) o[k++] = *p;
    o[k] = 0;
    return k != 0;
}
static void r_fin(int e, uint32_t n);
static void r_busca(void)
{
    char u[RED_URL], *p = u;
    if (rl.serv == S_HAMDB) p = P_s(Red_Url(P_s(p, "https://api.hamdb.org/v1/"), r_pide), "/json/lince");
    else if (!r_ses[0]) {
        p = rl.serv == S_QRZ ? P_s(p, "https://xmldata.qrz.com/xml/current/?username=") : P_s(p, "https://www.hamqth.com/xml.php?u=");
        p = Red_Url(p, rl.usu[0]); p = P_s(p, rl.serv == S_QRZ ? ";password=" : "&p="); p = Red_Url(p, rl.cla[0]); if (rl.serv == S_QRZ) p = P_s(p, ";agent=LINCE");
        if (Red_Pide(u, 0, rb, sizeof rb - 1u, r_fin)) r_paso = 1;
        return;
    } else if (rl.serv == S_QRZ) p = Red_Url(P_s(Red_Url(P_s(p, "https://xmldata.qrz.com/xml/current/?s="), r_ses), ";callsign="), r_pide);
    else p = P_s(Red_Url(P_s(Red_Url(P_s(p, "https://www.hamqth.com/xml.php?id="), r_ses), "&callsign="), r_pide), "&prg=LINCE");
    if (Red_Pide(u, 0, rb, sizeof rb - 1u, r_fin)) r_paso = 2;
}
static int r_toca(uint32_t i) { const Adi *const a = &qs[orden[i]].a; char f[16]; if (Adi_Banda(a->hz) == Adi_Banda(27000000u)) return 0; P_s(P_s(f, a->fecha), a->hora); return r_todos || strcmp(f, rl.hasta) > 0; }
static uint32_t r_cuantos(void) { uint32_t n = 0; const uint32_t t = r_todos; r_todos = 0; for (uint32_t i = 0; i < n_qs; i++) n += (uint32_t)r_toca(i); r_todos = t; return n; }
static char *cam(char *p, const char *n, const char *v)  /* <CALL:6>EA1ABC, ya en %XX */
{
    char t[64], *q = t;
    if (!v[0]) return p;
    *q++ = '<'; q = P_s(q, n); *q++ = ':'; q = P_n(q, (uint32_t)strlen(v)); *q++ = '>'; *q = 0;
    return Red_Url(Red_Url(p, t), v);
}
static void r_acaba(const char *t) { static char m[80]; char *p; r_paso = 0; p = P_n(P_s(m, t), r_bien); if (r_mal) P_s(P_n(P_s(p, T(". Sin subir: ", ". Not sent: ")), r_mal), ""); To_Pon(m); rl_salva(); ic_log_u32("logbook.eqsl", r_bien); mr_cambio = 1; }
static void r_sube(void)                                 /* uno cada vez, por orden */
{
    char u[RED_URL + 120u], *p;
    while (r_i < n_qs && !r_toca(r_i)) r_i++;
    if (r_i >= n_qs) { r_acaba(T("SUBIDOS A eQSL: ", "SENT TO eQSL: ")); return; }
    const Adi *const a = &qs[orden[r_i]].a;
    p = P_s(u, "https://www.eqsl.cc/qslcard/ImportADIF.cfm?ADIFData=");
    p = cam(p, "CALL", a->call); p = cam(p, "QSO_DATE", a->fecha); p = cam(p, "TIME_ON", a->hora);
    { char b[8]; P_s(b, Adi_NBanda(a->hz)); for (char *q = b; *q; q++) if (*q == 'm') *q = 'M'; p = cam(p, "BAND", b); }
    p = cam(p, "MODE", a->modo); p = cam(p, "SUBMODE", a->sub); p = cam(p, "RST_SENT", a->rst_s); p = P_s(p, "%3CEOR%3E");
    p = P_s(Red_Url(P_s(p, "&EQSL_USER="), rl.usu[1]), "&EQSL_PSWD="); p = Red_Url(p, rl.cla[1]);
    if (!Adi_NBanda(a->hz)[0] || Adi_Banda(a->hz) == Adi_Banda(27000000u) || (uint32_t)(p - u) >= RED_URL) { r_mal++; r_i++; return; }      /* los 11 m no los admiten */
    if (Red_Pide(u, 0, rb, sizeof rb - 1u, r_fin)) r_paso = 4;
}
static void r_fin(int e, uint32_t n)
{
    const uint32_t q = r_paso;
    rb[n < sizeof rb ? n : sizeof rb - 1u] = 0; r_paso = 0; mr_cambio = 1;
    if (q == 4u) {
        const char *const t = (const char *)rb;
        if (e == 200 && (Red_Halla(t, "1 out of 1") || Red_Halla(t, "uplicate"))) { const Adi *const a = &qs[orden[r_i]].a; char f[16]; P_s(P_s(f, a->fecha), a->hora); if (strcmp(f, rl.hasta) > 0) strcpy(rl.hasta, f); r_bien++; r_i++; r_paso = 3; }
        else if (e == 200 && (Red_Halla(t, "No match") || Red_Halla(t, "Pswd") || Red_Halla(t, "PSWD"))) r_acaba(T("eQSL NO ADMITE EL USUARIO O LA CLAVE. SUBIDOS: ", "eQSL REFUSED THE USER OR PASSWORD. SENT: "));
        else if (e == 200) { r_mal++; r_i++; r_paso = 3; }
        else r_acaba(T("SE HA CORTADO. SUBIDOS: ", "IT STOPPED. SENT: "));
        return;
    }
    if (q == 1u) {
        if (!saca(rl.serv == S_QRZ ? "<Key>" : "<session_id>", '<', r_ses, sizeof r_ses)) { strcpy(r_call, r_pide); P_s(r_quien, e ? T("usuario o clave mal", "wrong user or password") : ""); return; }
        r_pide[0] = 0; return;                           /* y a la siguiente vuelta, el indicativo */
    }
    if (q != 2u) return;
    char no[24], ap[24], qth[24], g[9], *p = r_quien;
    strcpy(r_call, r_pide); r_quien[0] = 0;
    if (e != 200) return;
    if (rl.serv == S_HAMDB) { saca("\"fname\":\"", '"', no, sizeof no); saca("\"name\":\"", '"', ap, sizeof ap); saca("\"addr2\":\"", '"', qth, sizeof qth); saca("\"grid\":\"", '"', g, sizeof g); if (!strcmp(ap, "NOT_FOUND")) return; }
    else if (rl.serv == S_QRZ) { saca("<fname>", '<', no, sizeof no); saca("<name>", '<', ap, sizeof ap); saca("<addr2>", '<', qth, sizeof qth); saca("<grid>", '<', g, sizeof g); if (Red_Halla((const char *)rb, "Session Timeout") || Red_Halla((const char *)rb, "Invalid session")) r_ses[0] = r_call[0] = 0; }
    else { saca("<nick>", '<', no, sizeof no); ap[0] = 0; saca("<qth>", '<', qth, sizeof qth); saca("<grid>", '<', g, sizeof g); if (Red_Halla((const char *)rb, "ession does not exist")) r_ses[0] = r_call[0] = 0; }
    p = P_s(p, no[0] ? no : ap); if (qth[0]) P_s(P_s(p, ", "), qth);
    ic_log_u32("logbook.quien", (uint32_t)strlen(r_quien));
    if (strcmp(fo.call, r_call)) return;                 /* ya va por otro */
    if (!fo.nombre[0]) { strncpy(fo.nombre, no[0] ? no : ap, sizeof fo.nombre - 1u); }
    Geo ge; if (!fo.grid[0] && strlen(g) >= 4u && geo_loc(g, &ge)) { strcpy(fo.grid, g); if (strlen(fo.grid) > 6u) fo.grid[6] = 0; mira(); }
}
static void r_vuelta(void)
{
    static uint32_t u;
    Red_Paso();
    if (Red_Va() || r_paso == 1 || r_paso == 2) return;
    if (r_paso == 3u) { if (red_hay == RED_BIEN && !carga) r_sube(); else r_acaba(T("SE HA CORTADO. SUBIDOS: ", "IT STOPPED. SENT: ")); return; }
    if (red_hay != RED_BIEN || !rl.serv || !fo.call[0] || !strcmp(fo.call, r_call) || Mr_Encima() || (rl.serv > S_HAMDB && !rl.cla[0][0])) return;
    if (strcmp(r_pide, fo.call)) { if (strlen(fo.call) >= sizeof r_pide) return; strcpy(r_pide, fo.call); u = ahora; r_quien[0] = 0; return; }
    if (ahora - u > 300u) { u = ahora; r_busca(); }
}
static void pinta_red(void)
{
    char b[80];
    L_caja(0, 0, LW, 34, CP);
    L_linea(26 * 16, 10 * 16, 18 * 16, 17 * 16, 36, CT); L_linea(18 * 16, 17 * 16, 26 * 16, 24 * 16, 36, CT);
    L_txt(48, 9, "INTERNET", 1, CT); Z_pon(0, 0, 160, 36, A_ATRAS, 0);
    L_dcha(472, 11, red_hay == RED_BIEN ? T("conectada", "connected") : red_hay == RED_SIN ? T("el ESP32 no tiene Internet", "the ESP32 has no Internet") : T("sin ESP32 (LINCE Web)", "no ESP32 (LINCE Web)"), 0, red_hay == RED_BIEN ? CV : CAM);
    const int cu = rl.serv > S_HAMDB;
    U_dato(6, 40, 152, 48, T("QUIÉN ES, SEGÚN", "WHO IS IT, FROM"), rl.serv ? SERV[rl.serv] : "NO", rl.serv ? CC : CG, A_SERV, 0);
    U_dato(164, 40, 152, 48, T("USUARIO", "USER"), cu ? rl.usu[0][0] ? rl.usu[0] : "-" : T("no hace falta", "not needed"), cu ? CT : CG, cu ? A_USU : 0, 0);
    U_dato(322, 40, 152, 48, T("CLAVE", "PASSWORD"), cu ? rl.cla[0][0] ? "* * * *" : "-" : T("no hace falta", "not needed"), cu ? CT : CG, cu ? A_CLA : 0, 0);
    U_dato(6, 92, 152, 48, "eQSL", T("tarjetas", "cards"), CC, 0, 0);
    U_dato(164, 92, 152, 48, T("USUARIO", "USER"), rl.usu[1][0] ? rl.usu[1] : "-", CT, A_USU, 1); U_dato(322, 92, 152, 48, T("CLAVE", "PASSWORD"), rl.cla[1][0] ? "* * * *" : "-", CT, A_CLA, 1);
    const uint32_t n = r_cuantos();
    if (r_paso > 2u) { char *p = P_n(P_s(b, T("Subiendo... ", "Sending... ")), r_bien); if (r_mal) P_n(P_s(p, T(", no admitidos ", ", refused ")), r_mal); }
    else P_s(P_n(b, n), T(" contactos nuevos de los que se ven en la lista", " new contacts of those in the list"));
    L_txt(8, 152, b, 0, n ? CT : CG);
    U_fuerte(6, 172, 310, 42, r_paso > 2u ? T("PARAR", "STOP") : T("SUBIR A eQSL", "SEND TO eQSL"), n_qs && rl.cla[1][0] ? 0x2A7A9A : 0x34424E, A_SUBE, 0);
    L_txt(8, 226, T("Las claves se guardan en la SD, sin cifrar. No prestes la tarjeta.", "Passwords are kept on the SD card, not encrypted. Do not lend it."), 0, CG);
    L_txt(8, 244, T("Para QRZ, Club Log y LoTW: saca el ADIF y súbelo desde el ordenador.", "For QRZ, Club Log and LoTW: make the ADIF and upload it from a computer."), 0, CG);
}
