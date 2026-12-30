/* FT8 QSO log on the SD card, ADIF 3, MIT.
 * C:\IC-705\FT8LOG.ADI: a header when the file is made, then one record per
 * QSO, appended. At start the file is read once: the calls in it, with their band and
 * mode, are the stations worked (trabajados.c). Worker thread
 * only (the file calls wait for the card).
 * Times: the radio's clock is local time; `utc_offset` (hours) turns it into
 * UTC for QSO_DATE / TIME_ON, as ADIF wants. */
#include <stdint.h>
#include <string.h>
#include "ic705.h"
#include "ft8_shared.h"

#define REC_BYTES 320u                 /* one ADIF record */
#define BUF_BYTES 512u                 /* reading the log back */
static char *rec, *buf;                 /* from the heap (ft8_log_load, worker start) */

static int buffers(void)                 /* once, from the heap */
{
    if (!rec)
        rec = ic_alloc(REC_BYTES);
    if (!buf)
        buf = ic_alloc(BUF_BYTES);
    return rec && buf;
}

static char ultimo[12];
static const char PATH[] = "C:\\IC-705\\FT8LOG.ADI";

static char *put_n(char *p, uint32_t v, int digits)
{
    for (int i = digits - 1; i >= 0; i--) {
        p[i] = (char)('0' + v % 10u);
        v /= 10u;
    }
    p[digits] = 0;
    return p + digits;
}

static char *field(char *p, const char *name, const char *value)
{
    uint32_t n = (uint32_t)strlen(value);
    if (!n)
        return p;
    *p++ = '<';
    p = stpcpy(p, name);
    *p++ = ':';
    char t[4];
    int k = 0;
    do { t[k++] = (char)('0' + n % 10u); n /= 10u; } while (n);
    while (k) *p++ = t[--k];
    *p++ = '>';
    p = stpcpy(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static int leap(uint32_t y) { return (y % 4u == 0 && y % 100u != 0) || y % 400u == 0; }

static uint32_t mdays(uint32_t y, uint32_t m)
{
    static const uint8_t d[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return m == 2u && leap(y) ? 29u : d[(m - 1u) % 12u];
}

/* local clock -> UTC (whole hours) */
void ft8_log_utc(const struct ic_clock *local, struct ic_clock *u)
{
    *u = *local;
    int h = (int)local->hour - ft8_cfg.utc_offset;
    if (u->month < 1 || u->month > 12 || u->day < 1)
        return;                                  /* clock not set: leave as is */
    if (h < 0) {
        h += 24;
        if (u->day > 1) {
            u->day--;
        } else {
            if (u->month > 1) u->month--; else { u->month = 12; u->year--; }
            u->day = (uint8_t)mdays(u->year, u->month);
        }
    } else if (h >= 24) {
        h -= 24;
        if (u->day < mdays(u->year, u->month)) {
            u->day++;
        } else {
            u->day = 1;
            if (u->month < 12) u->month++; else { u->month = 1; u->year++; }
        }
    }
    u->hour = (uint8_t)h;
}

/* one QSO; 1 = written */
int ft8_log_qso(const struct ft8_log_entry *e)
{
    strcpy(ultimo, e->call);                     /* su pais, en cuanto haya un rato */
    if (!ft8_cfg.log)
        return 0;
    if (!buffers())
        return 0;
    char date[9], time[7], freq[16];
    struct ic_clock u;
    ft8_log_utc(&e->start, &u);
    char *q = put_n(date, u.year, 4); q = put_n(q, u.month, 2); put_n(q, u.day, 2);
    q = put_n(time, u.hour, 2); q = put_n(q, u.min, 2); put_n(q, u.sec, 2);
    /* the dial frequency plus the audio offset, in MHz with 6 decimals */
    uint32_t hz = e->dial_hz + e->audio_hz;
    q = freq;
    uint32_t mhz = hz / 1000000u;
    char t[5]; int k = 0;
    do { t[k++] = (char)('0' + mhz % 10u); mhz /= 10u; } while (mhz);
    while (k) *q++ = t[--k];
    *q++ = '.';
    put_n(q, hz % 1000000u, 6);
    char *p = rec;
    p = field(p, "CALL", e->call);
    p = field(p, "GRIDSQUARE", e->grid);
    if (e->mode || APP_N[0] == 'L') {                                /* ADIF: FT4 is a submode of MFSK; FT2 as Decodium writes it */
        p = field(p, "MODE", "MFSK");
        p = field(p, "SUBMODE", ft8_mode_name((int)e->mode));
    } else {
        p = field(p, "MODE", "FT8");
    }
    p = field(p, "QSO_DATE", date);
    p = field(p, "TIME_ON", time);
    if (e->dial_hz) {
        p = field(p, "FREQ", freq);
        p = field(p, "BAND", Tr_NombreBanda(hz));
    }
    p = field(p, "RST_SENT", e->sent);
    p = field(p, "RST_RCVD", e->rcvd);
    p = field(p, "STATION_CALLSIGN", ft8_cfg.mycall);
    p = field(p, "MY_GRIDSQUARE", ft8_cfg.mygrid);
    p = stpcpy(p, "<EOR>\r\n");
    int f = ic_file_open(PATH, 2);              /* append */
    if (f < 0) {                                 /* no file yet: make it with a header */
        f = ic_file_open(PATH, 1);
        if (f < 0) {
            ic_log_u32("ft8.log_open_failed", (uint32_t)-f);
            return 0;
        }
        static const char head[] = "LINCE FT8/FT4/FT2, IC-7300\r\n<ADIF_VER:5>3.1.4 <PROGRAMID:10>LINCE-7300 <EOH>\r\n";
        ic_file_write(f, head, sizeof head - 1);
    }
    uint32_t n = (uint32_t)(p - rec);
    int w = ic_file_write(f, rec, n);
    int c = ic_file_close(f);
    ic_log_u32("ft8.log_written", (uint32_t)(w == (int)n && c == 0));
    return w == (int)n && c == 0;
}

/* worker start: every record of the log goes into the table of worked stations (trabajados.c), with its band and mode.
 * The countries need the card's table, a few reads for each callsign: ft8_log_paises, later on. */
static Adif *ad;
static uint32_t pos, bi, bn;
static enum { P_NO, P_SIGUE, P_OK } paso;

void ft8_log_load(void)
{
    if (!ft8_cfg.log || !buffers())
        return;
    ad = ic_alloc(sizeof *ad);
    if (!ad)
        return;
    memset(ad, 0, sizeof *ad);
    uint32_t count = 0;
    int f = ic_file_open(PATH, 0);
    if (f >= 0) {
        int n;
        while ((n = ic_file_read(f, buf, BUF_BYTES)) > 0)
            for (int i = 0; i < n; i++)
                if (Adif_Byte(ad, buf[i])) {
                    if (ad->call[0]) {
                        Tr_Apunta(ad->call, Adif_Banda(ad), Adif_Modo(ad));
                        count++;
                    }
                    Adif_Otro(ad);
                }
        ic_file_close(f);
    }
    ic_log_u32("ft8.log_calls", count);
    ic_log_u32("ft8.log_stations", Tr_Cuantos());
    memset(ad, 0, sizeof *ad);
    paso = P_SIGUE;
}

int ft8_log_paises_ok(void) { return paso == P_OK; }

static int pais(const char *call)                /* 0: no hay tabla */
{
    uint32_t ent;
    if (!ft8_cty_ent(call, &ent))
        return 0;
    Tr_Pais(ent);
    return 1;
}

void ft8_log_paises(void)
{
    if (ultimo[0]) {
        if (Tr_PaisPendiente(ultimo) && pais(ultimo))
            ft8_ui_dirty();
        ultimo[0] = 0;
        return;
    }
    if (paso != P_SIGUE)
        return;
    if (bi >= bn) {                              /* otro trozo del log */
        int f = ic_file_open(PATH, 0), n = 0;
        if (f >= 0) {
            if (ic_file_seek(f, pos) >= 0)
                n = ic_file_read(f, buf, BUF_BYTES);
            ic_file_close(f);
        }
        if (n <= 0) {
            paso = P_OK;
            ic_log("ft8.log_countries_done");
            ft8_ui_dirty();
            return;
        }
        pos += (uint32_t)n;
        bn = (uint32_t)n;
        bi = 0;
    }
    while (bi < bn)
        if (Adif_Byte(ad, buf[bi++])) {
            const int mira = ad->call[0] && Tr_PaisPendiente(ad->call);
            const int bien = !mira || pais(ad->call);
            Adif_Otro(ad);
            if (!bien)
                paso = P_NO;                     /* sin CTY.BIN no se sabe que pais es nuevo */
            if (mira)
                return;
        }
}
