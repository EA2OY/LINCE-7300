/* SPDX-License-Identifier: GPL-3.0-only - EA2OY (ver vigila.h)
 * Una linea por indicativo: EA8ABC, o EA8* para todos los que empiezan asi. Con un menos delante no se ven: -EA8ABC. Lo que va detras
 * de un punto y coma es un comentario. Un indicativo entero manda mas que uno con asterisco. */
#include <string.h>
#include "vigila.h"

static struct { char c[12]; int8_t que; uint8_t n; } v[VI_MAX];                    /* n: letras del principio que cuentan; 0: todas */
static volatile uint32_t nv;
static char l[16];
static uint32_t nl, sobra;

void Vi_Vacia(void) { nv = nl = sobra = 0; }

static void linea(void)
{
    l[nl] = 0;
    const uint32_t i = nv, menos = l[0] == '-';
    char *p = l + menos;
    uint32_t n = 0;
    while ((p[n] >= '0' && p[n] <= '9') || (p[n] >= 'A' && p[n] <= 'Z') || p[n] == '/')
        n++;
    const int estrella = p[n] == '*';
    if (!sobra && n && n < 12u && !p[n + (estrella ? 1u : 0u)] && i < VI_MAX) {
        p[n] = 0;
        strcpy(v[i].c, p);
        v[i].que = menos ? -1 : 1;
        v[i].n = (uint8_t)(estrella ? n : 0u);
        nv = i + 1u;
    }
    nl = sobra = 0;
}

void Vi_Texto(const char *t, uint32_t n)
{
    static uint32_t nota;
    if (!n) {
        nota = 0;
        linea();
    }
    while (n--) {
        const char c = *t++;
        if (c == '\n' || c == '\r') {
            nota = 0;
            linea();
        } else if (c == ';') {
            nota = 1;
        } else if (!nota && c != ' ' && c != '\t') {
            if (nl < sizeof l - 1u)
                l[nl++] = c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
            else
                sobra = 1;
        }
    }
}

int Vi_Mira(const char *call)
{
    int r = 0;
    for (uint32_t i = 0; i < nv; i++) {
        if (!v[i].n && !strcmp(v[i].c, call))
            return v[i].que;
        if (v[i].n && !r && !strncmp(v[i].c, call, v[i].n))
            r = v[i].que;
    }
    return r;
}

#ifndef VI_PC
#include "ic705.h"
void Vi_Carga(void)
{
    static const char ruta[] = "C:\\IC-705\\FT8VIG.TXT", hecho[] =
        "; LINCE 7300 - FT8, FT4, FT2\r\n"
        "; EA8ABC   vigilado / watched: se resalta y tiene preferencia / highlighted and preferred\r\n"
        "; EA8*     todos los que empiezan asi / every call starting like this\r\n"
        "; -EA8ABC  no se quiere ver / hidden\r\n"
        "; Quita el punto y coma para que cuente / remove the semicolon to use a line\r\n";
    char b[128];
    int n, f = ic_file_open(ruta, 0);
    Vi_Vacia();
    if (f < 0) {
        f = ic_file_open(ruta, 1);
        if (f >= 0) {
            ic_file_write(f, hecho, sizeof hecho - 1u);
            ic_file_close(f);
        }
        return;
    }
    while ((n = ic_file_read(f, b, sizeof b)) > 0)
        Vi_Texto(b, (uint32_t)n);
    Vi_Texto(b, 0);
    ic_file_close(f);
    ic_log_u32("ft8.watched", nv);
}
#endif
