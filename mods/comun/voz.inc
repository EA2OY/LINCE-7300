/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - transmitir audio propio con una memoria de voz de la radio. Se incluye en una fuente de cada app.
 *
 * La tecnica es la de tx.c de la app FT8 de JJ1BBY (MIT): la radio emite una memoria de voz con todas sus
 * comprobaciones, y sus muestras se cambian por las nuestras. Aqui, ademas: se usa una memoria vacia si la hay, y el
 * archivo de silencio se hace tan largo como haga falta. El archivo de marca es el mismo que usa FT8 (FT8VTX.INF):
 * tras un corte de corriente, la primera app que transmita deja la memoria como estaba. */
#include "voz.h"
#include "datos.h"
#include <string.h>
#include "ic705.h"

#define NO_HAY  (-5)                              /* "no existe" del programa de la radio */
#define TROZO   8192u

volatile uint32_t voz_estado, voz_n;
volatile int32_t voz_fin;
static volatile uint32_t pide_s, para, acabada, enviando;
static uint32_t hecha_s, limpia, canal;           /* hecha_s: lo que dura la memoria preparada; canal 1-8.
                                                   * limpia: visto que no queda ninguna grabacion del usuario por devolver */
static int pedida;
static int16_t (*volatile fuente_)(int *);
static uint8_t *trozo;
static char vpath[] = "C:\\IC-705\\VoiceTx\\voicetx0.wav";
static const char BAK[] = "C:\\IC-705\\FT8VTX.BAK", INF[] = "C:\\IC-705\\FT8VTX.INF";

static void pon_canal(uint32_t ch) { vpath[sizeof vpath - 6u] = (char)('0' + ch); }

static int lee(int f, void *b, uint32_t n)        /* bytes leidos (menos de n solo al final del archivo); -1 si falla */
{
    uint32_t k = 0;
    while (k < n) {
        const int r = ic_file_read(f, (uint8_t *)b + k, n - k);
        if (r < 0)
            return -1;
        if (!r)
            break;
        k += (uint32_t)r;
    }
    return (int)k;
}

/* bytes de audio de la memoria; -1 no hay; -2 no se pudo abrir (puede haberla) */
static int32_t largo(void)
{
    uint8_t h[44];
    const int f = ic_file_open(vpath, 0);
    if (f < 0)
        return f == NO_HAY ? -1 : -2;
    const int n = lee(f, h, sizeof h);
    ic_file_close(f);
    return n < 0 ? -2 : n != (int)sizeof h ? 0 : (int32_t)((uint32_t)h[40] | (uint32_t)h[41] << 8 | (uint32_t)h[42] << 16 | (uint32_t)h[43] << 24);
}

static int copia(const char *de, const char *a)
{
    int n = 0, ok = 1;
    ic_file_delete(a);
    const int in = ic_file_open(de, 0);
    if (in < 0)
        return 0;
    const int out = ic_file_open(a, 1);
    if (out < 0) {
        ic_file_close(in);
        return 0;
    }
    while (ok && (n = ic_file_read(in, trozo, TROZO)) > 0)
        ok = ic_file_write(out, trozo, (uint32_t)n) == n;
    ic_file_close(in);
    return ic_file_close(out) == 0 && ok && n == 0;
}

/* que la radio vuelva a mirar sus memorias, y esperar a que esta salga como toca (0 grabada, 1 vacia) */
static int mira(int quiere)
{
    for (int i = 0; i < 100 && !ic_voice_tx_rescan(); i++)
        ic_sleep_ms(50);
    for (int i = 0; i < 100 && ic_voice_tx_memory(canal - 1u) != quiere; i++)
        ic_sleep_ms(50);
    return ic_voice_tx_memory(canal - 1u) == quiere;
}

/* 1: la memoria del usuario esta en su sitio. 0: no se ha podido; la marca y la copia se quedan, y mientras sigan ahi
 * no se prepara otra (se escribiria encima de la unica copia de su grabacion) */
static int devuelve(void)
{
    char m[2] = { 0, 0 };
    hecha_s = limpia = 0;
    const int f = ic_file_open(INF, 0);
    if (f < 0)
        return limpia = f == NO_HAY;
    const int n = lee(f, m, 2);
    ic_file_close(f);
    if (n < 0)
        return 0;
    if (n == 2 && m[0] >= '1' && m[0] <= '8') {
        int ok = 0;
        canal = (uint32_t)(m[0] - '0');
        pon_canal(canal);
        for (int i = 0; i < 100 && !ok; i++) {    /* recien cortada, la radio aun tiene el archivo abierto un momento */
            const int d = ic_file_delete(vpath);
            ok = d == 0 || d == NO_HAY;
            if (!ok)
                ic_sleep_ms(50);
        }
        if (ok && m[1] == 'B')
            ok = copia(BAK, vpath);
        ic_log_u32("voz.devuelta", (uint32_t)ok);
        if (!ok)
            return 0;
    }
    const int d = ic_file_delete(INF);            /* antes que la copia: una marca sin copia borraria la grabacion */
    if (d && d != NO_HAY)
        return 0;
    if (m[1] == 'B')
        ic_file_delete(BAK);
    if (n == 2 && m[0] >= '1' && m[0] <= '8')
        mira(m[1] == 'B' ? 0 : 1);
    return limpia = 1;
}

static void le(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> 8 * i); }

static int silencio(uint32_t s)
{
    static const uint8_t cab[44] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0,
                                     0x40, 0x1F, 0, 0, 0x80, 0x3E, 0, 0, 2, 0, 16, 0, 'd', 'a', 't', 'a', 0, 0, 0, 0 };
    uint32_t queda = s * 16000u;
    const int f = ic_file_open(vpath, 1);
    if (f < 0)
        return 0;
    memset(trozo, 0, TROZO);
    memcpy(trozo, cab, sizeof cab);
    le(trozo + 4, 36u + queda);
    le(trozo + 40, queda);
    int ok = ic_file_write(f, trozo, sizeof cab) == (int)sizeof cab;
    memset(trozo, 0, sizeof cab);
    while (ok && queda && !ic_module_stopping()) {
        const uint32_t n = queda < TROZO ? queda : TROZO;
        ok = ic_file_write(f, trozo, n) == (int)n;
        queda -= n;
    }
    return ic_file_close(f) == 0 && ok && !queda;
}

static int prepara(uint32_t s)
{
    if (!trozo && !(trozo = (uint8_t *)ic_alloc(TROZO)))
        return 0;
    if ((!limpia || hecha_s) && !devuelve())      /* lo que dejo un corte de corriente, o la nuestra, mas corta */
        return 0;
    int32_t hay = 0;
    for (canal = 8u; canal; canal--) {            /* una vacia */
        pon_canal(canal);
        if ((hay = largo()) == -1)
            break;
    }
    if (!canal) {
        canal = 8u;
        pon_canal(canal);
        hay = largo();
        if (hay < 0)
            return 0;
        if (hay >= (int32_t)(s * 16000u))         /* del usuario, y bastante larga: no hace falta tocarla */
            return ic_voice_tx_memory(canal - 1u) == 0 || mira(0);
        if (!copia(vpath, BAK))
            return 0;
    }
    const char m[2] = { (char)('0' + canal), hay >= 0 ? 'B' : 'N' };
    ic_file_delete(INF);
    const int f = ic_file_open(INF, 1);
    if (f < 0)
        return 0;
    const int ok = ic_file_write(f, m, 2) == 2;
    if (ic_file_close(f) || !ok)
        return 0;
    limpia = 0;
    if (hay >= 0) {                               /* que la radio la vea vacia: si no, "grabada" seria todavia la de antes, */
        const int d = ic_file_delete(vpath);      /* y se empezaria a emitir mientras revisa las memorias (visto en el emulador) */
        if (d || !mira(1)) {
            devuelve();
            return 0;
        }
    }
    if (!silencio(s) || !mira(0)) {
        devuelve();
        return 0;
    }
    hecha_s = s;
    return 1;
}

void Voz_Pide(uint32_t s)
{
    if (voz_estado == VOZ_EMITE)
        return;
    voz_fin = 0;
    pide_s = s;
    voz_estado = VOZ_PREPARA;
}

void Voz_Hilo(void)
{
    if (voz_estado != VOZ_PREPARA)
        return;
    const uint32_t s = pide_s;
    const int ok = (hecha_s >= s && ic_voice_tx_memory(canal - 1u) == 0) || prepara(s);
    ic_log_u32(ok ? "voz.lista_T" : "voz.no_T", canal);
    if (!ok)
        voz_fin = 1000;
    if (!ok || pide_s == s)                       /* si entretanto se pidio otra duracion, otra vuelta */
        voz_estado = ok ? VOZ_LISTA : VOZ_NADA;
}

void Voz_Cierra(void)
{
    Voz_Para();
    for (int i = 0; i < 40 && enviando; i++)      /* la para ui.tick, o el cargador al sacar la app */
        ic_sleep_ms(50);
    voz_estado = VOZ_NADA;                        /* antes de devolverla: que la pantalla no empiece a emitir entretanto */
    for (int i = 0; i < 5 && trozo && !limpia && !devuelve(); i++)
        ic_sleep_ms(200);
}

int Voz_Empieza(int16_t (*f)(int *), uint32_t s)
{
    if (voz_estado != VOZ_LISTA)
        return 0;
    const struct ic_tx_req r = { IC_TX_VOICE, (uint8_t)(canal - 1u), 0, s * 1000u, 1000u, 0 };
    fuente_ = f;
    voz_n = para = acabada = 0;
    pedida = ic_tx_request(&r);
    voz_fin = pedida > 0 ? 0 : pedida;
    if (pedida <= 0) {
        ic_log_u32("voz.negada", (uint32_t)pedida);
        static const uint8_t Q[2] = { 0x26, 0 };        /* en USB-D la radio no emite sus memorias de voz: que se diga */
        uint8_t a[8] = { 0 };
        if (pedida != IC_TX_E_OTHER && ic_civ(Q, 2, a, sizeof a) >= 5 && a[3] == 1u)
            voz_fin = 1003;
        return 0;
    }
    enviando = 1;
    voz_estado = VOZ_EMITE;
    ic_log("voz.emite");
    return 1;
}

void Voz_Para(void) { para = 1; }

void Voz_Tick(void)
{
    if (voz_estado != VOZ_EMITE)
        return;
    if (para || acabada)
        ic_tx_end(pedida);
    const int st = ic_tx_state_of(pedida);
    if (st == IC_TX_WAITING || st == IC_TX_ON)
        return;
    voz_fin = st == IC_TX_DONE && !acabada && !para ? IC_TX_E_STOPPED : st;     /* la corto el operador con la radio */
    voz_estado = VOZ_LISTA;
    enviando = 0;
    ic_log_u32("voz.fin", (uint32_t)voz_fin);
    ic_log_u32("voz.muestras", voz_n);
}

void on_tx(int16_t *s)
{
    int fin = 0;
    for (uint32_t i = 0; i < IC_AUDIO_TX_BLOCK; i++) {
        s[i] = 0;
        if (voz_estado == VOZ_EMITE && !acabada && !para) {
            if (voz_n >= VOZ_PRE)                 /* la radio aun esta pasando a transmitir */
                s[i] = fuente_(&fin);
            voz_n++;
            if (fin)
                acabada = 1;
        }
    }
}

const char *Voz_Texto(void)
{
    switch (voz_fin) {
    case 0: case IC_TX_DONE: case IC_TX_CANCELLED: return "";
    case 1003: return T("QUITA DATA (-D)", "SET DATA OFF");
    case 1000: return T("SD: NO PUEDO TX", "SD: CANNOT TX");
    case IC_TX_E_INHIBIT: return T("TX NO PERMITIDA", "TX NOT ALLOWED");
    case IC_TX_E_MODE: return T("PON CW Y BK-IN", "SET CW + BK-IN");
    case IC_TX_E_OTHER: return T("RADIO OCUPADA", "RADIO BUSY");
    case IC_TX_E_STOPPED: return T("TX CORTADA", "TX STOPPED");
    default: return T("FALLO DE TX", "TX FAILED");
    }
}
