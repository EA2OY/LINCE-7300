/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: idioma, indicativo y locator. Se incluye en una fuente de cada app. */
#include "datos.h"
#include <string.h>
#include "ic705.h"

volatile uint32_t idioma = 1;                         /* de fabrica, ingles; el castellano se elige en el menu y queda guardado */
char mi_call[12], mi_grid[8], mi_nombre[13], mi_qth[17];
volatile uint32_t mi_nr = 1, mi_grande, mi_verde, mi_callar, mi_sola = 1;
int32_t mi_utc = 1;
static const char PROPIO[] = "C:\\IC-705\\LINCE.SET", DE_FT8[] = "C:\\IC-705\\FT8.SET";

/* el valor de "clave=" en un archivo de ajustes, o "" */
static void lee_clave(const char *path, const char *clave, char *out, uint32_t size)
{
    char b[64], l[64];
    const uint32_t c = (uint32_t)strlen(clave);
    uint32_t k = 0;
    int n = 0;
    out[0] = 0;
    const int f = ic_file_open(path, 0);
    if (f < 0)
        return;
    do {                                                 /* linea a linea: el archivo de FT8 pasa de 500 bytes */
        n = ic_file_read(f, b, sizeof b);
        for (int i = 0; i < (n > 0 ? n : 1); i++) {
            const char x = n > 0 ? b[i] : '\n';
            if (x != '\n' && x != '\r') {
                if (k + 1u < sizeof l)
                    l[k++] = x;
                continue;
            }
            l[k] = 0;
            k = 0;
            if (!strncmp(l, clave, c) && l[c] == '=') {
                strncpy(out, l + c + 1u, size - 1u);
                out[size - 1u] = 0;
                n = 0;
                break;
            }
        }
    } while (n > 0);
    ic_file_close(f);
}

/* solo lo blanco, lo gris y lo azul: el amarillo y el naranja avisan de algo, y se quedan */
uint32_t Col(uint32_t c)
{
    return !mi_verde ? c : c == 0xFFFFFFFFu ? 0xFF38FF38u : c == 0xFF838183u ? 0xFF1C961Cu : c == 0xFF5AA1CDu ? 0xFFC8FFC8u : c;
}

uint32_t Fr_Lejos(uint32_t dial, uint32_t hz)
{
    const uint32_t once = dial >= 26000000u && dial < 28000000u;
    return once && (hz < 26000000u || hz >= 28000000u) ? ~0u : hz > dial ? hz - dial : dial - hz;
}

int Dat_Carga(void)
{
    char v[12];
    lee_clave(PROPIO, "auto", v, sizeof v);
    mi_sola = v[0] != '0';
    lee_clave(PROPIO, "big", v, sizeof v);
    mi_grande = v[0] == '1';
    lee_clave(PROPIO, "green", v, sizeof v);
    mi_verde = v[0] == '1';
    lee_clave(PROPIO, "mute", v, sizeof v);
    mi_callar = v[0] == '1';
    lee_clave(PROPIO, "name", mi_nombre, sizeof mi_nombre);
    lee_clave(PROPIO, "qth", mi_qth, sizeof mi_qth);
    lee_clave(PROPIO, "nr", v, sizeof v);
    uint32_t k = 0;
    for (const char *p = v; *p >= '0' && *p <= '9' && k < 10000u; p++)
        k = k * 10u + (uint32_t)(*p - '0');
    mi_nr = k ? k % 10000u : 1u;
    lee_clave(DE_FT8, "utc_offset", v, sizeof v);
    if (v[0]) {
        const uint32_t menos = v[0] == '-';
        k = 0;
        for (const char *p = v + menos; *p >= '0' && *p <= '9' && k < 100u; p++)
            k = k * 10u + (uint32_t)(*p - '0');
        if (k <= 14u)
            mi_utc = menos ? -(int32_t)k : (int32_t)k;
    }
    lee_clave(PROPIO, "mycall", v, sizeof v);
    if (!Dat_Indicativo(v))
        lee_clave(DE_FT8, "mycall", v, sizeof v);
    strcpy(mi_call, Dat_Indicativo(v) ? v : "");
    lee_clave(PROPIO, "mygrid", v, 5);
    if (!Dat_Locator(v))
        lee_clave(DE_FT8, "mygrid", v, 5);
    strcpy(mi_grid, Dat_Locator(v) ? v : "");
    lee_clave(PROPIO, "lang", v, sizeof v);
    idioma = !(v[0] == 'e' && v[1] == 's');
    return 1;
}

void Dat_Guarda(void)
{
    char b[240], num[8];
    uint32_t k = sizeof num - 1u, u = mi_nr;
    strcpy(b, idioma ? "lang=en\r\nmycall=" : "lang=es\r\nmycall=");
    strcat(b, mi_call);
    strcat(b, "\r\nmygrid=");
    strcat(b, mi_grid);
    strcat(b, "\r\nname=");
    strcat(b, mi_nombre);
    strcat(b, "\r\nqth=");
    strcat(b, mi_qth);
    strcat(b, "\r\nnr=");
    num[k] = 0;
    do { num[--k] = (char)('0' + u % 10u); u /= 10u; } while (u && k);
    strcat(b, num + k);
    strcat(b, mi_grande ? "\r\nbig=1" : "\r\nbig=0");
    strcat(b, mi_verde ? "\r\ngreen=1" : "\r\ngreen=0");
    strcat(b, mi_callar ? "\r\nmute=1" : "\r\nmute=0");
    strcat(b, mi_sola ? "\r\nauto=1\r\n" : "\r\nauto=0\r\n");
    ic_file_delete(PROPIO);
    const int f = ic_file_open(PROPIO, 1);
    const uint32_t n = (uint32_t)strlen(b);
    int ok = f >= 0 && ic_file_write(f, b, n) == (int)n;
    if (f >= 0)
        ok = ic_file_close(f) == 0 && ok;
    ic_log_u32("datos.guardados", (uint32_t)ok);
}

void Dat_Propone(char out[12])
{
    char r[9] = "";
    strcpy(out, mi_call);
    if (!out[0] && ic_my_call(r) > 0 && Dat_Indicativo(r))
        strcpy(out, r);
}

int Dat_Indicativo(const char *s)
{
    uint32_t n = 0, num = 0, bien = 0;                   /* bien: una letra justo despues de una cifra. EA2 esta a medias */
    for (; s[n]; n++) {
        const uint32_t cifra = s[n] >= '0' && s[n] <= '9', letra = s[n] >= 'A' && s[n] <= 'Z';
        if (!cifra && !letra && s[n] != '/')
            return 0;
        bien |= letra && num;
        num = cifra;
    }
    return n >= 3u && n <= 11u && bien;
}

int Dat_Locator(const char *s)
{
    return strlen(s) >= 4u && s[0] >= 'A' && s[0] <= 'R' && s[1] >= 'A' && s[1] <= 'R' && s[2] >= '0' && s[2] <= '9' && s[3] >= '0' && s[3] <= '9';
}
void Dat_Bus(void)                                       /* la cuadricula de un GPS, por LINCE-BUS: vale mientras la app esta abierta */
{
    char g[8] = { 0 };
    if (ic_bus_grid(g) && Dat_Locator(g) && strcmp(g, mi_grid)) strcpy(mi_grid, g);
}
