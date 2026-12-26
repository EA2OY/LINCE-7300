/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: que avisos NAVTEX se ven. Se incluye detras de menu.inc.
 * Los de seguridad (A, B, D y L) salen siempre: las normas de la OMI no dejan que un receptor los quite por tipo. */
#include "filtros.h"
enum { MP_TIPOS = MP_PROPIA, MP_ESTAC };
static volatile uint32_t f_tipos, f_estac, f_guarda;     /* un bit por letra: las que NO se ven */

static const struct { const char *letras, *es, *en; } f_t[9] = {
    { "C", "HIELOS", "ICE" }, { "E", "PRONOSTICO", "FORECASTS" }, { "F", "PRACTICOS", "PILOTS" },
    { "G", "AIS", "AIS" }, { "H", "LORAN", "LORAN" }, { "J", "GPS", "GPS" },
    { "K", "OTRAS AYUDAS", "OTHER NAVAIDS" }, { "VWXY", "ESPECIALES", "SPECIAL" }, { "Z", "SIN NOVEDAD", "NO MESSAGES" } };

static uint32_t f_masc(const char *s)
{
    uint32_t m = 0;
    for (; *s; s++)
        if (*s >= 'A' && *s <= 'Z')
            m |= 1u << (*s - 'A');
    return m;
}

static void f_letras(uint32_t m, char b[27])
{
    for (uint32_t i = 0; i < 26u; i++)
        if (m >> i & 1u)
            *b++ = (char)('A' + i);
    *b = 0;
}

int Fil_Oculto(char est, char tipo)
{
    if (est < 'A' || est > 'Z' || tipo < 'A' || tipo > 'Z')
        return 0;
    return (f_estac >> (est - 'A') & 1u) || ((f_tipos & ~f_masc("ABDL")) >> (tipo - 'A') & 1u);
}

static int f_dibuja(uint32_t p, uint32_t i)
{
    char b[2] = { 0, 0 };
    if (!i) {
        ic_gfx_text(8, 6, p == MP_TIPOS ? T("QUE AVISOS ENSENAR", "MESSAGES TO SHOW") : T("QUE ESTACIONES ENSENAR", "STATIONS TO SHOW"), 2, IC_COL_TEXT_SUB);
        if (p == MP_TIPOS) {
            ic_gfx_text(8, 176, T("LOS DE SEGURIDAD (A, B, D, L), SIEMPRE.", "SAFETY ONES (A, B, D, L): ALWAYS."), 2, IC_COL_TEXT);
            ic_gfx_text(8, 194, T("LO QUE NO SE VE SE GUARDA EN LA SD.", "HIDDEN ONES ARE STILL SAVED."), 2, IC_COL_TEXT);
        }
        return 0;
    }
    i--;
    if (p == MP_TIPOS && i < 9u) {
        boton(8u + 157u * (i % 3u), 28u + 47u * (i / 3u), 150, 43, !(f_tipos & f_masc(f_t[i].letras)), T(f_t[i].es, f_t[i].en), f_t[i].letras);
        return 0;
    }
    if (p == MP_ESTAC && i < 26u) {
        b[0] = (char)('A' + i);
        boton(8u + 67u * (i % 7u), 28u + 47u * (i / 7u), 62, 43, !(f_estac >> i & 1u), b, 0);
        return 0;
    }
    boton(8, PIE, 150, PIE_H, 0, T("VOLVER", "BACK"), 0);
    boton(322, PIE, 150, PIE_H, 0, p == MP_TIPOS ? T("ESTACIONES", "STATIONS") : f_estac ? T("TODAS", "ALL") : T("NINGUNA", "NONE"), 0);
    return 1;
}

static void f_atras(uint32_t p) { if (p == MP_ESTAC) Men_Abre(MP_TIPOS); else Men_Cierra(); }

static int f_toca(uint32_t p, uint32_t x, uint32_t y)
{
    if (y >= PIE) {
        if (x < 160u) {
            f_atras(p);
        } else if (x >= 320u && p == MP_TIPOS) {
            Men_Abre(MP_ESTAC);
        } else if (x >= 320u) {
            f_estac = f_estac ? 0u : 0x3FFFFFFu;
            f_guarda = 1;
            Men_Abre(p);
        }
        return MEN_NADA;
    }
    if (y < 28u || x < 8u)
        return MEN_NADA;
    if (p == MP_TIPOS) {
        const uint32_t i = rejilla(x, y, 47);
        if (i > 8u)
            return MEN_NADA;
        f_tipos ^= f_masc(f_t[i].letras);
    } else {
        const uint32_t c = (x - 8u) / 67u, i = (y - 28u) / 47u * 7u + c;
        if (c > 6u || i > 25u)
            return MEN_NADA;
        f_estac ^= 1u << i;
    }
    f_guarda = 1;
    Men_Abre(p);
    return MEN_NADA;
}

void Fil_Abre(void) { Men_Abre(MP_TIPOS); }

void Fil_Carga(void)
{
    static const Men_Propia pag = { f_dibuja, f_toca, f_atras };
    f_tipos = f_masc(ic_setting_str("hide_types"));
    f_estac = f_masc(ic_setting_str("hide_stations"));
    men_propia = &pag;
}

void Fil_Hilo(void)
{
    char b[27];
    if (!f_guarda || men_pag >= MP_PROPIA)               /* al salir de la pagina, una vez */
        return;
    f_guarda = 0;
    f_letras(f_tipos, b);
    ic_setting_set("hide_types", b);
    f_letras(f_estac, b);
    ic_setting_set("hide_stations", b);
    ic_log_u32("navtex.ajustes", (uint32_t)ic_settings_save());
}
