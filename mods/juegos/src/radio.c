/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: juegos de radio: ahorcado, paises por prefijo, codigo Q, caza del zorro y sintoniza */
#include "juego.h"
#include <string.h>
static int absi(int v) { return v < 0 ? -v : v; }
static int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

/* ---- AHORCADO ---- */
static const char *const PAL_ES[] = { "ANTENA", "DIPOLO", "TRANSCEPTOR", "MICROFONO", "ALTAVOZ", "REPETIDOR", "MODULACION", "FRECUENCIA", "CONCURSO", "INDICATIVO", "PROPAGACION", "IONOSFERA", "LONGITUD DE ONDA",
    "BALIZA", "CASCADA", "FILTRO", "MANIPULADOR", "AMPLIFICADOR", "ACOPLADOR", "ESTACIONARIAS", "POTENCIA", "VATIO", "BANDA LATERAL", "RUIDO", "SINTONIA", "DECIBELIO", "COAXIAL", "CONECTOR", "BOBINA", "CONDENSADOR",
    "TRANSISTOR", "VALVULA", "SATELITE", "METEORITOS", "LOCALIZADOR", "LIBRO DE GUARDIA", "TARJETA QSL", "TELEGRAFIA", "RADIOAFICION", "LINCE", "MULTIBANDA", "TIERRA", "RADIALES", "ROTOR", "TORRETA", "SOL", "MANCHAS SOLARES",
    "ESPORADICA", "TELETIPO", "TELEVISION LENTA", "OSCILADOR", "MEZCLADOR", "DETECTOR", "ATENUADOR", "PREAMPLIFICADOR", "GANANCIA", "POLARIZACION", "IMPEDANCIA", "RESONANCIA", "EXPEDICION", "ZONA DE SILENCIO", "CARGA ARTIFICIAL" };
static const char *const PAL_EN[] = { "ANTENNA", "DIPOLE", "TRANSCEIVER", "MICROPHONE", "LOUDSPEAKER", "REPEATER", "MODULATION", "FREQUENCY", "CONTEST", "CALLSIGN", "PROPAGATION", "IONOSPHERE", "WAVELENGTH",
    "BEACON", "WATERFALL", "FILTER", "STRAIGHT KEY", "AMPLIFIER", "TUNER", "STANDING WAVES", "POWER", "WATT", "SIDEBAND", "NOISE", "TUNING", "DECIBEL", "COAXIAL", "CONNECTOR", "COIL", "CAPACITOR",
    "TRANSISTOR", "VALVE", "SATELLITE", "METEOR SCATTER", "LOCATOR", "LOGBOOK", "QSL CARD", "TELEGRAPHY", "AMATEUR RADIO", "LYNX", "MULTIBAND", "GROUND", "RADIALS", "ROTATOR", "TOWER", "SUN", "SUNSPOTS",
    "SPORADIC", "TELETYPE", "SLOW SCAN", "OSCILLATOR", "MIXER", "DETECTOR", "ATTENUATOR", "PREAMPLIFIER", "GAIN", "POLARIZATION", "IMPEDANCE", "RESONANCE", "DXPEDITION", "SKIP ZONE", "DUMMY LOAD" };
static const char *ah_p;
static uint32_t ah_l;                                    /* letras dichas */
static int ah_f;
static void ah_palabra(int todo)
{
    const int n = (int)strlen(ah_p), k = n > 14 ? 2 : 3, w = 6 * k + 4;
    J_rect(130, 40, 350, 46, NEGRO);
    for (int i = 0; i < n; i++) {
        const int x = 305 - n * w / 2 + i * w;
        const char t[2] = { ah_p[i], 0 };
        if (t[0] == ' ') continue;
        J_rect(x, 74, w - 4, 2, GRIS);
        if (ah_l >> (t[0] - 'A') & 1) J_txt(x, 48, t, k, BLANCO); else if (todo) J_txt(x, 48, t, k, ROJO);
    }
}
static void ah_torre(void)                               /* una torre que se va cayendo a trozos: siete fallos */
{
    static const uint8_t P[7][4] = { { 52, 40, 4, 22 }, { 30, 52, 48, 3 }, { 36, 62, 36, 3 }, { 48, 66, 12, 24 }, { 44, 90, 20, 20 }, { 40, 110, 28, 20 }, { 34, 130, 40, 8 } };
    J_rect(20, 36, 100, 104, NEGRO);
    for (int i = ah_f; i < 7; i++) { J_rect(P[i][0], P[i][1], P[i][2], P[i][3], i < 3 ? CIAN : ROJO); if (i > 2 && i < 6) J_rect(P[i][0] + 3, P[i][1] + 3, P[i][2] - 6, P[i][3] - 6, NEGRO); }
    J_rect(84, 124, 30, 16, NEGRO);
    J_num(90, 126, 7 - ah_f, 2, ah_f > 4 ? ROJO : VERDE);
}
static void ah_tecla(int i)
{
    const char t[2] = { (char)('A' + i), 0 };
    const int x = 6 + 52 * (i % 9), y = 146 + 41 * (i / 9);
    if (ah_l >> i & 1) { J_rect(x, y, 49, 38, NEGRO); J_centro(x, 49, y + 12, t, 2, strchr(ah_p, 'A' + i) ? VERDE : 0xFF703030u); }
    else J_boton(x, y, 49, 38, t, 0);
}
static void ah_otra(void)
{
    ah_p = idioma ? PAL_EN[J_rnd(sizeof PAL_EN / sizeof *PAL_EN)] : PAL_ES[J_rnd(sizeof PAL_ES / sizeof *PAL_ES)];
    ah_l = 0; ah_f = 0;
    ah_torre(); ah_palabra(0);
    for (int i = 0; i < 26; i++) ah_tecla(i);
}
static void ah_ini(void) { J_limpia(NEGRO); ah_otra(); }
static uint32_t ah_ms;
static void ah_toca(int x, int y, int ev)
{
    if (ev != EV_BAJA || ah_ms || y < 146 || x < 6) return;
    const int i = (y - 146) / 41 * 9 + (x - 6) / 52;
    if ((x - 6) / 52 > 8 || i > 25 || ah_l >> i & 1) return;
    ah_l |= 1u << i;
    ah_tecla(i);
    if (!strchr(ah_p, 'A' + i)) {
        beep(180, 120);
        ah_f++;
        ah_torre();
        if (ah_f > 6) { ah_palabra(1); J_fin(0, T("SE CAYO LA TORRE", "THE TOWER FELL")); }
        return;
    }
    beep(800, 50);
    ah_palabra(0);
    for (const char *p = ah_p; *p; p++) if (*p != ' ' && !(ah_l >> (*p - 'A') & 1)) return;
    J_suma(10 + 5 * (7 - ah_f));
    bien();
    ah_ms = J_ms + 1500u;
    if (!ah_ms) ah_ms = 1;
}
static void ah_paso(uint32_t dt) { (void)dt; if (ah_ms && (int32_t)(J_ms - ah_ms) >= 0) { ah_ms = 0; ah_otra(); } }
static void ah_ini2(void) { ah_ms = 0; ah_ini(); }
static const Zona ahorcado_z[1] = { { 6, 146, 49, 38, 52, 41, 9, 3, 26 } };
const Juego g_ahorcado = { "AHORCADO", "HANGMAN", ah_ini2, ah_paso, ah_toca, 0, 0,
    "Adivina la palabra de radio, letra a letra.\nCada fallo quita un trozo de la torre.\nCon siete fallos, la torre cae.",
    "Guess the radio word, letter by letter.\nEach miss removes a piece of the tower.\nSeven misses bring it down.", 0, ahorcado_z, 1, 0, 0 };

/* ---- preguntas con cuatro respuestas: paises y codigo Q ---- */
typedef struct { const char *p, *es, *en; } Par;
static const Par PAIS[] = { { "EA", "ESPANA", "SPAIN" }, { "EA6", "BALEARES", "BALEARIC IS." }, { "EA8", "CANARIAS", "CANARY IS." }, { "EA9", "CEUTA Y MELILLA", "CEUTA AND MELILLA" }, { "CT", "PORTUGAL", "PORTUGAL" }, { "CU", "AZORES", "AZORES" },
    { "CT3", "MADEIRA", "MADEIRA IS." }, { "F", "FRANCIA", "FRANCE" }, { "TK", "CORCEGA", "CORSICA" }, { "I", "ITALIA", "ITALY" }, { "IS0", "CERDENA", "SARDINIA" }, { "DL", "ALEMANIA", "GERMANY" }, { "G", "INGLATERRA", "ENGLAND" }, { "GM", "ESCOCIA", "SCOTLAND" },
    { "GW", "GALES", "WALES" }, { "GI", "IRLANDA NORTE", "N. IRELAND" }, { "EI", "IRLANDA", "IRELAND" }, { "ON", "BELGICA", "BELGIUM" }, { "PA", "PAISES BAJOS", "NETHERLANDS" }, { "LX", "LUXEMBURGO", "LUXEMBOURG" }, { "HB9", "SUIZA", "SWITZERLAND" },
    { "HB0", "LIECHTENSTEIN", "LIECHTENSTEIN" }, { "OE", "AUSTRIA", "AUSTRIA" }, { "OK", "CHEQUIA", "CZECHIA" }, { "OM", "ESLOVAQUIA", "SLOVAKIA" }, { "SP", "POLONIA", "POLAND" }, { "HA", "HUNGRIA", "HUNGARY" }, { "S5", "ESLOVENIA", "SLOVENIA" },
    { "9A", "CROACIA", "CROATIA" }, { "YU", "SERBIA", "SERBIA" }, { "YO", "RUMANIA", "ROMANIA" }, { "LZ", "BULGARIA", "BULGARIA" }, { "SV", "GRECIA", "GREECE" }, { "SV9", "CRETA", "CRETE" }, { "TA", "TURQUIA", "TURKEY" }, { "UA", "RUSIA", "RUSSIA" },
    { "UR", "UCRANIA", "UKRAINE" }, { "LY", "LITUANIA", "LITHUANIA" }, { "YL", "LETONIA", "LATVIA" }, { "ES", "ESTONIA", "ESTONIA" }, { "OH", "FINLANDIA", "FINLAND" }, { "SM", "SUECIA", "SWEDEN" }, { "LA", "NORUEGA", "NORWAY" }, { "OZ", "DINAMARCA", "DENMARK" },
    { "TF", "ISLANDIA", "ICELAND" }, { "OY", "ISLAS FEROE", "FAROE IS." }, { "OX", "GROENLANDIA", "GREENLAND" }, { "9H", "MALTA", "MALTA" }, { "C3", "ANDORRA", "ANDORRA" }, { "3A", "MONACO", "MONACO" }, { "HV", "VATICANO", "VATICAN" }, { "T7", "SAN MARINO", "SAN MARINO" },
    { "ZB", "GIBRALTAR", "GIBRALTAR" }, { "CN", "MARRUECOS", "MOROCCO" }, { "7X", "ARGELIA", "ALGERIA" }, { "3V", "TUNEZ", "TUNISIA" }, { "SU", "EGIPTO", "EGYPT" }, { "D4", "CABO VERDE", "CAPE VERDE" }, { "ZS", "SUDAFRICA", "SOUTH AFRICA" }, { "5Z", "KENIA", "KENYA" },
    { "K", "ESTADOS UNIDOS", "UNITED STATES" }, { "KL", "ALASKA", "ALASKA" }, { "KH6", "HAWAI", "HAWAII" }, { "KP4", "PUERTO RICO", "PUERTO RICO" }, { "VE", "CANADA", "CANADA" }, { "XE", "MEXICO", "MEXICO" }, { "CO", "CUBA", "CUBA" }, { "HI", "REP. DOMINICANA", "DOMINICAN REP." },
    { "TI", "COSTA RICA", "COSTA RICA" }, { "HP", "PANAMA", "PANAMA" }, { "HK", "COLOMBIA", "COLOMBIA" }, { "YV", "VENEZUELA", "VENEZUELA" }, { "HC", "ECUADOR", "ECUADOR" }, { "OA", "PERU", "PERU" }, { "CP", "BOLIVIA", "BOLIVIA" }, { "CE", "CHILE", "CHILE" },
    { "LU", "ARGENTINA", "ARGENTINA" }, { "CX", "URUGUAY", "URUGUAY" }, { "ZP", "PARAGUAY", "PARAGUAY" }, { "PY", "BRASIL", "BRAZIL" }, { "JA", "JAPON", "JAPAN" }, { "HL", "COREA DEL SUR", "SOUTH KOREA" }, { "BY", "CHINA", "CHINA" }, { "BV", "TAIWAN", "TAIWAN" },
    { "VU", "INDIA", "INDIA" }, { "HS", "TAILANDIA", "THAILAND" }, { "YB", "INDONESIA", "INDONESIA" }, { "DU", "FILIPINAS", "PHILIPPINES" }, { "VK", "AUSTRALIA", "AUSTRALIA" }, { "ZL", "NUEVA ZELANDA", "NEW ZEALAND" }, { "4X", "ISRAEL", "ISRAEL" },
    { "5B", "CHIPRE", "CYPRUS" }, { "A6", "EMIRATOS ARABES", "UNITED ARAB EM." }, { "HZ", "ARABIA SAUDI", "SAUDI ARABIA" } };
static const Par CODQ[] = { { "QRL", "ESTOY OCUPADO", "I AM BUSY" }, { "QRM", "INTERFERENCIAS", "INTERFERENCE" }, { "QRN", "RUIDO ATMOSFERICO", "STATIC NOISE" }, { "QRO", "SUBIR POTENCIA", "MORE POWER" }, { "QRP", "BAJA POTENCIA", "LOW POWER" },
    { "QRQ", "MAS RAPIDO", "SEND FASTER" }, { "QRS", "MAS DESPACIO", "SEND SLOWER" }, { "QRT", "DEJO DE EMITIR", "CLOSING DOWN" }, { "QRU", "NADA PARA TI", "NOTHING FOR YOU" }, { "QRV", "ESTOY LISTO", "I AM READY" }, { "QRX", "ESPERA", "STAND BY" },
    { "QRZ", "QUIEN ME LLAMA", "WHO CALLS ME" }, { "QSB", "DESVANECIMIENTO", "FADING" }, { "QSL", "CONFIRMADO", "CONFIRMED" }, { "QSO", "COMUNICADO", "A CONTACT" }, { "QSP", "RETRANSMITIR", "RELAY MESSAGE" }, { "QSY", "CAMBIO FRECUENCIA", "CHANGE FREQUENCY" },
    { "QTC", "TENGO MENSAJES", "I HAVE TRAFFIC" }, { "QTH", "MI SITUACION", "MY LOCATION" }, { "QTR", "HORA EXACTA", "EXACT TIME" }, { "QRG", "FRECUENCIA EXACTA", "EXACT FREQUENCY" }, { "QRK", "SE TE ENTIENDE", "READABILITY" }, { "QSK", "ENTRE SIGNOS", "FULL BREAK-IN" },
    { "73", "SALUDOS", "BEST REGARDS" }, { "88", "BESOS Y ABRAZOS", "LOVE AND KISSES" }, { "CQ", "LLAMADA GENERAL", "GENERAL CALL" }, { "DX", "LARGA DISTANCIA", "LONG DISTANCE" }, { "PSE", "POR FAVOR", "PLEASE" }, { "TNX", "GRACIAS", "THANKS" }, { "OM", "AMIGO", "OLD MAN" } };
static const Par *qz;
static uint32_t qz_n, qz_ult[8], qz_u, qz_ms;
static int qz_r[4], qz_ok, qz_rev, qz_vid, qz_seg, qz_t, qz_est, qz_racha;
static void qz_vidas(void) { J_rect(4, 28, 80, 14, NEGRO); for (int i = 0; i < qz_vid; i++) J_disco(12 + 18 * i, 34, 6, ROJO); }
static void qz_boton(int i, uint32_t c)
{
    const Par *const p = &qz[qz_r[i]];
    const int x = 6 + 236 * (i & 1), y = 140 + 66 * (i / 2);
    ic_gfx_rrect((uint32_t)x, (uint32_t)y, 232, 60, 6, c, c, 0xFF606870u);
    J_centro(x + 4, 224, y + 22, qz_rev ? p->p : T(p->es, p->en), 2, BLANCO);
}
static void qz_pregunta(void)
{
    int rep;
    do { qz_r[0] = (int)J_rnd(qz_n); rep = 0; for (int i = 0; i < 8; i++) rep |= qz_ult[i] == (uint32_t)qz_r[0] + 1u; } while (rep);
    qz_ult[qz_u++ % 8u] = (uint32_t)qz_r[0] + 1u;
    const int buena = qz_r[0];
    for (int i = 1; i < 4; i++) do { qz_r[i] = (int)J_rnd(qz_n); rep = 0; for (int k = 0; k < i; k++) rep |= qz_r[k] == qz_r[i]; } while (rep);
    qz_ok = (int)J_rnd(4);
    qz_r[0] = qz_r[qz_ok]; qz_r[qz_ok] = buena;
    qz_rev = J_rnd(3) == 0;
    J_rect(0, 44, 480, 90, NEGRO);
    J_centro(0, 480, 50, qz == PAIS ? qz_rev ? T("QUE PREFIJO TIENE", "WHICH PREFIX HAS") : T("DE DONDE ES EL PREFIJO", "WHERE IS THE PREFIX FROM") : qz_rev ? T("COMO SE DICE", "HOW DO YOU SAY") : T("QUE SIGNIFICA", "WHAT DOES IT MEAN"), 2, GRIS);
    J_centro(0, 480, 80, qz_rev ? T(qz[buena].es, qz[buena].en) : qz[buena].p, qz_rev ? 3 : 4, AMAR);
    for (int i = 0; i < 4; i++) qz_boton(i, 0xFF283038u);
    qz_t = qz_racha > 20 ? 6000 : 12000 - 300 * qz_racha;
    qz_seg = -1; qz_est = 0;
}
static void qz_empieza(const Par *p, uint32_t n) { qz = p; qz_n = n; qz_vid = 3; qz_racha = 0; memset(qz_ult, 0, sizeof qz_ult); J_limpia(NEGRO); qz_vidas(); qz_pregunta(); }
static void qz_responde(int i)
{
    qz_boton(qz_ok, 0xFF207838u);
    qz_est = 1;
    if (i == qz_ok) { J_suma(10 + qz_t / 1000); qz_racha++; bien(); qz_ms = J_ms + 700u; return; }
    if (i >= 0) qz_boton(i, 0xFF902020u);
    qz_vid--; qz_racha = 0;
    qz_vidas();
    mal_();
    qz_ms = J_ms + 1800u;
}
static void qz_toca(int x, int y, int ev) { if (ev == EV_BAJA && !qz_est && J_en(x, y, 6, 140, 468, 126)) qz_responde((x >= 240) + 2 * (y >= 203)); }
static void qz_paso(uint32_t dt)
{
    if (qz_est) { if ((int32_t)(J_ms - qz_ms) >= 0) { if (!qz_vid) J_fin(0, T("SE ACABO", "GAME OVER")); else qz_pregunta(); } return; }
    qz_t -= (int)dt;
    if (qz_t <= 0) { qz_responde(-1); return; }
    if (qz_t / 60 != qz_seg) { qz_seg = qz_t / 60; J_rect(100, 32, qz_seg, 5, VERDE); J_rect(100 + qz_seg, 32, 210 - qz_seg, 5, OSCURO); }
}
static void pa_ini(void) { qz_empieza(PAIS, sizeof PAIS / sizeof *PAIS); }
static void cq_ini(void) { qz_empieza(CODQ, sizeof CODQ / sizeof *CODQ); }
static const Zona pais_z[1] = { { 6, 140, 232, 60, 236, 66, 2, 2, 0 } };
const Juego g_pais = { "PREFIJOS", "PREFIXES", pa_ini, qz_paso, qz_toca, 0, 0,
    "Elige el país de cada prefijo.\nSi contestas antes, ganas más puntos.\nCon tres fallos se acaba.",
    "Choose the country of each prefix.\nA faster answer gives more points.\nThree misses end the game.", 0, pais_z, 1, 0, 0 };
static const Zona codq_z[1] = { { 6, 140, 232, 60, 236, 66, 2, 2, 0 } };
const Juego g_codq = { "CODIGO Q", "Q CODE", cq_ini, qz_paso, qz_toca, 0, 0,
    "Elige lo que significa cada código.\nSi contestas antes, ganas más puntos.\nCon tres fallos se acaba.",
    "Choose the meaning of each code.\nA faster answer gives more points.\nThree misses end the game.", 0, codq_z, 1, 0, 0 };

/* ---- CAZA DEL ZORRO: la antena gira con el dial y el medidor dice por donde anda la baliza ---- */
static int zx, zy, yx, yy, za, za_v, z_n, z_s, z_hu;     /* zorro, quien busca (1/16 de punto), antena */
static uint32_t z_ms, z_t;
static int z_anda;                                       /* ms que quedan de andar hacia donde apunta la antena */
static struct { int16_t x, y; } z_h[40];
#define ZW 330
static void z_mapa(void)
{
    J_rect(0, Y0, ZW, 248, HIERBA);
    for (int i = 0; i < 26; i++) J_disco(12 + (i * 97 + z_n * 31) % (ZW - 24), 38 + (i * 61 + z_n * 17) % 218, 4 + i % 4, 0xFF1C5824u);
    z_hu = 0;
}
static void z_otro(void)
{
    do { zx = (16 + (int)J_rnd(ZW - 32)) * 16; zy = (44 + (int)J_rnd(212)) * 16; } while (absi(zx - yx) + absi(zy - yy) < 170 * 16);
    z_t = 60000u - (z_n > 10 ? 30000u : 3000u * (uint32_t)z_n);
    z_mapa();
    za_v = -1;
}
static int z_senal(void)                                 /* 0-100 */
{
    const int dx = (zx - yx) / 16, dy = (zy - yy) / 16, a = J_ang(dx, dy), d = absi((((a - za) & 255) + 128) % 256 - 128), d1 = absi(dx) + absi(dy);
    int g = d < 64 ? 100 - d * 100 / 70 : d > 116 ? 18 : 8;                  /* un lobulo delante y un poco detras, como una yagi */
    return lim(g * 100 / (60 + d1 / 3), 2, 100);
}
static void z_ini(void) { z_n = 0; yx = 165 * 16; yy = 150 * 16; za = 192; z_s = -1; z_anda = 0; z_ms = J_ms; J_limpia(NEGRO); J_txt(340, 34, T("SENAL", "SIGNAL"), 1, GRIS); J_txt(340, 214, T("TIEMPO", "TIME"), 1, GRIS); z_otro(); }
static void z_mando(int m) { if (m < M_ARR) za = (za + (m == M_IZQ ? -8 : 8)) & 255; else z_anda = m == M_ABA ? 0 : lim(z_anda + (m == M_FUERTE ? 900 : 350), 0, 1500); }
static void z_dial(int d) { za = (za + 3 * d) & 255; }
static void z_flecha(uint32_t c, uint32_t c2)
{
    const int x = yx / 16, y = yy / 16, a = za_v;
    ic_gfx_line(x, y, lim(x + J_cos(a) * 26 / 256, 0, ZW - 1), lim(y + J_sen(a) * 26 / 256, Y0, 271), c);
    ic_gfx_line(x, y, lim(x + J_cos(a + 14) * 18 / 256, 0, ZW - 1), lim(y + J_sen(a + 14) * 18 / 256, Y0, 271), c);
    ic_gfx_line(x, y, lim(x + J_cos(a - 14) * 18 / 256, 0, ZW - 1), lim(y + J_sen(a - 14) * 18 / 256, Y0, 271), c);
    J_disco(x, y, 5, c2);
}
static void z_paso(uint32_t dt)
{
    const int vx = yx, vy = yy;
    static uint32_t ac;
    ac += dt;
    if (ac < 40u) return;
    const int k = (int)ac;
    ac = 0;
    z_t = z_t > (uint32_t)k ? z_t - (uint32_t)k : 0u;
    int nx = yx, ny = yy;
    if (J_dedo && J_x < ZW) {
        const int dx = J_x - yx / 16, dy = J_y - yy / 16, l = absi(dx) + absi(dy);
        if (l > 5) { nx = lim(yx + dx * k * 2 / 3 / l * 1, 8 * 16, (ZW - 8) * 16); ny = lim(yy + dy * k * 2 / 3 / l, 32 * 16, 263 * 16); }
    } else if (z_anda > 0) {
        z_anda -= k;
        nx = lim(yx + J_cos(za) * k / 384, 8 * 16, (ZW - 8) * 16); ny = lim(yy + J_sen(za) * k / 384, 32 * 16, 263 * 16);
    } else if (J_dedo) za = (za + (J_x < 405 ? -k / 12 : k / 12)) & 255;
    if (nx != vx || ny != vy || za != za_v) {
        if (za_v >= 0) z_flecha(HIERBA, HIERBA);
        if (z_hu < 40 && (!z_hu || absi(z_h[z_hu - 1].x - yx / 16) + absi(z_h[z_hu - 1].y - yy / 16) > 14)) { z_h[z_hu].x = (int16_t)(yx / 16); z_h[z_hu++].y = (int16_t)(yy / 16); }
        yx = nx; yy = ny; za_v = za;
        for (int i = 0; i < z_hu; i++) J_rect(z_h[i].x, z_h[i].y, 2, 2, 0xFFA0A070u);
        z_flecha(BLANCO, AMAR);
    }
    const int s = z_senal();
    if (J_ms - z_ms > (uint32_t)(700 - 6 * s)) { z_ms = J_ms; Son_Nota1((uint32_t)(300 + 9 * s), 70, SON_SENO); }
    if (s != z_s) {
        z_s = s;
        for (int i = 0; i < 20; i++) J_rect(350, 192 - 7 * i, 50, 5, i * 5 < s ? i < 11 ? VERDE : i < 16 ? AMAR : ROJO : OSCURO);
    }
    J_rect(340, 230, 130, 8, OSCURO);
    J_rect(340, 230, (int)(z_t / 500u), 8, z_t < 10000u ? ROJO : CIAN);
    if (absi(zx - yx) + absi(zy - yy) < 14 * 16) {
        z_n++;
        J_suma(50 + (int)(z_t / 1000u));
        bien();
        z_otro();
        return;
    }
    if (!z_t) { J_disco(zx / 16, zy / 16, 7, NARAN); J_fin(0, T("SE ESCAPO", "IT GOT AWAY")); }
}
const Juego g_zorro = { "EL ZORRO", "FOX HUNT", z_ini, z_paso, 0, z_dial, 0,
    "Busca la baliza escondida.\nGira la antena con el dial y mira la señal.\nMantén el dedo donde quieres andar.",
    "Find the hidden beacon.\nTurn the antenna with the dial and watch the signal.\nHold your finger where you want to walk.", z_mando, 0, 0,
    "`DIAL`, `TWIN PBT`: antena.\n`M.SCOPE`, flecha arriba o `MULTI`: andar hacia donde apunta.", "`DIAL`, `TWIN PBT`: antenna.\n`M.SCOPE`, up arrow or `MULTI`: walk where it points." };

/* ---- SINTONIZA: a batido cero antes de que acabe el tiempo ---- */
static int st_f, st_s, st_v, st_n, st_t, st_bien, st_vf;
static uint32_t st_ac, st_son;
static uint8_t st_y[120];
static void st_otra(void) { do st_s = (20 + (int)J_rnd(440)) * 16; while (absi(st_s - st_f * 16) < 90 * 16); st_v = st_n < 2 ? 0 : ((int)J_rnd(2) ? 1 : -1) * (2 + st_n); st_bien = 0; }
static void st_ini(void)
{
    st_f = 240; st_vf = -1; st_n = 0; st_t = 45000; st_ac = 0; st_son = J_ms;
    memset(st_y, 0, sizeof st_y);
    J_limpia(NEGRO);
    J_rect(0, 40, 480, 130, 0xFF081018u);
    J_boton(6, 214, 110, 52, "<", 0);
    J_boton(364, 214, 110, 52, ">", 0);
    st_otra();
}
static void st_dial(int d) { st_f = lim(st_f + (absi(d) > 6 ? 2 * d : d), 4, 475); }
static void st_mando(int m) { if (m < M_OK) st_f = lim(st_f + (m == M_IZQ || m == M_ARR ? -3 : 3), 4, 475); }
static void st_paso(uint32_t dt)
{
    st_ac += dt;
    if (st_ac < 40u) return;
    const int k = (int)st_ac;
    st_ac = 0;
    st_t -= k;
    if (J_dedo && J_y > 205) { if (J_x < 120) st_f = lim(st_f - k / 20, 4, 475); else if (J_x > 360) st_f = lim(st_f + k / 20, 4, 475); }
    st_s += st_v * k / 25;
    if (st_s < 12 * 16 || st_s > 468 * 16) { st_v = -st_v; st_s = lim(st_s, 12 * 16, 468 * 16); }
    const int s = st_s / 16, e = st_f - s, tol = st_n > 7 ? 2 : 3;
    if (st_vf >= 0) J_rect(st_vf, 40, 2, 130, 0xFF081018u);
    for (int i = 0; i < 120; i++) {                      /* ruido, y la senal como una montana */
        const int d = absi(i * 4 + 2 - s), h = lim(6 + (int)J_rnd(16) + (d < 14 ? 70 - 5 * d - 3 * lim(st_n, 0, 10) : 0), 2, 118);
        if (h < st_y[i]) J_rect(i * 4, 168 - st_y[i], 3, st_y[i] - h, 0xFF081018u);
        J_rect(i * 4, 168 - h, 3, h, d < 14 && h > 30 ? AMAR : 0xFF3070A0u);
        st_y[i] = (uint8_t)h;
    }
    J_rect(st_f, 40, 2, 130, absi(e) <= tol ? VERDE : ROJO);
    st_vf = st_f;
    if (J_ms - st_son > 110u) {
        st_son = J_ms;
        if (absi(e) < 60) Son_Nota1(absi(e) <= tol ? 600u : (uint32_t)(600 + (e > 0 ? 9 : -7) * absi(e)), 120, SON_SENO);      /* desafina hacia el lado del error */
    }
    st_bien = absi(e) <= tol ? st_bien + k : 0;
    J_rect(150, 180, 180, 10, OSCURO);
    J_rect(150, 180, lim(st_bien * 180 / 700, 0, 180), 10, VERDE);
    J_rect(6, 196, 468, 6, OSCURO);
    J_rect(6, 196, lim(st_t / 100, 0, 468), 6, st_t < 10000 ? ROJO : CIAN);
    if (st_bien >= 700) { st_n++; J_suma(10 + st_n); bien(); st_t = lim(st_t + 5000 - 200 * lim(st_n, 0, 20), 0, 46000); st_otra(); }
    if (st_t <= 0) J_fin(0, T("SIN TIEMPO", "TIME OUT"));
}
const Juego g_sintoniza = { "SINTONIZA", "TUNE IT", st_ini, st_paso, 0, st_dial, 0,
    "Lleva la raya a la señal con el dial.\nNo la muevas hasta que se llene la barra.\nDespués las señales se mueven y son más débiles.",
    "Move the line to the signal with the dial.\nKeep it there until the bar is full.\nLater the signals drift and get weaker.", st_mando, 0, 0,
    "`DIAL`: ajuste fino.\n`MULTI`, `TWIN PBT`, `MENU`, `FUNCTION`: a saltos.", "`DIAL`: fine tuning.\n`MULTI`, `TWIN PBT`, `MENU`, `FUNCTION`: in steps." };
