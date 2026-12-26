/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - la hora de los turnos segun las estaciones que se oyen.
 *
 * Reglas, para que nadie pueda liarla:
 *  - cada indicativo cuenta una vez, con lo ultimo que se le ha oido en el ultimo minuto;
 *  - hacen falta tres estaciones o mas que coincidan, y que sean al menos el 60 % de las oidas;
 *  - un cambio de mas de 0,3 s tiene que salir igual en dos turnos seguidos, y nunca se hace en medio de un contacto;
 *  - lo demas se corrige a medias y con 0,1 s de tope por turno;
 *  - mas de 3 s no se corrige: se avisa.
 * FT2: Decodium arranca hasta 0,7 s tarde a proposito, asi que ahi solo se corrige lo que se sale de ese margen. */
#include "sync.h"
#include <string.h>

#define LIMIT 3000
#define BIG   300
#define DEAD  60

uint32_t Sync_Id(const char *p)
{
    uint32_t k = 0, h = 0;
    const int cq = !strncmp(p, "CQ ", 3);
    const uint32_t cual = strchr(p, ';') ? 3u : 1u;                /* A RR73; B <FOX> -08 */
    while (*p) {
        const char *a = p;
        int num = 0, let = 0;
        uint32_t x = 2166136261u, n = 0;
        for (; *p && *p != ' '; p++) {
            if (*p == '<' || *p == '>')
                continue;
            num |= *p >= '0' && *p <= '9';
            let |= *p >= 'A' && *p <= 'Z';
            x = (x ^ (uint8_t)*p) * 16777619u;
            n++;
        }
        while (*p == ' ')
            p++;
        if (cq ? k > 0 && num && let && n >= 3u : k == cual) {       /* CQ [DX] EA2OY IN91; EA1ABC EA2OY IN91 */
            h = num && let && n >= 3u && a[0] != '.' ? x | 1u : 0u;
            break;
        }
        k++;
    }
    return h;
}

void Sync_Reset(struct sync *s) { memset(s, 0, sizeof *s); }

int32_t Sync_Slot(struct sync *s, uint32_t mode, int32_t run_adj, const uint32_t *id, const int16_t *dt, uint32_t n, int qso)
{
    static const uint8_t keep[3] = { 4, 8, 16 };          /* turnos: un minuto */
    int32_t v[SYNC_N];
    uint32_t fresh[SYNC_N], m = 0;
    if (mode != s->mode) {                                /* en FT2 los retrasos se leen de otra manera */
        memset(s->t, 0, sizeof s->t);
        s->mode = (uint8_t)mode;
        s->waiting = 0;
    }
    for (uint32_t i = 0; i < SYNC_N; i++)
        if (s->t[i].used && ++s->t[i].age >= keep[mode % 3u])
            s->t[i].used = 0;
    for (uint32_t k = 0; k < n; k++) {
        uint32_t at = SYNC_N, old = 0;
        int32_t ms = run_adj + dt[k];
        if (!id[k] || ms > 32000 || ms < -32000)
            continue;
        for (uint32_t i = 0; i < SYNC_N; i++) {
            if (s->t[i].used && s->t[i].id == id[k]) {
                at = i;
                break;
            }
            if (s->t[old].used && (!s->t[i].used || s->t[i].age > s->t[old].age))
                old = i;
        }
        if (at == SYNC_N)
            at = old;
        s->t[at].id = id[k];
        s->t[at].ms = (int16_t)ms;
        s->t[at].age = 0;
        s->t[at].used = 1;
    }
    for (uint32_t i = 0; i < SYNC_N; i++) {               /* por orden de retraso */
        if (!s->t[i].used)
            continue;
        uint32_t k = m++;
        for (; k && v[k - 1u] > s->t[i].ms; k--) {
            v[k] = v[k - 1u];
            fresh[k] = fresh[k - 1u];
        }
        v[k] = s->t[i].ms;
        fresh[k] = s->t[i].age == 0;
    }
    /* el grupo mas numeroso que cabe en la ventana */
    const int32_t width = mode == 2u ? 900 : 400;
    uint32_t best = 0, a = 0, now = 0;
    for (uint32_t i = 0; i < m; i++) {
        uint32_t c = 0, f = 0;
        while (i + c < m && v[i + c] - v[i] <= width)
            f += fresh[i + c++];
        if (c > best) {
            best = c;
            a = i;
            now = f;
        }
    }
    s->seen = (uint8_t)best;
    if (best < 3u || best * 10u < m * 6u || now < 2u)     /* now: que algo de esto sea de este turno */
        return s->adj;
    int32_t to = v[a + best / 2u];
    if (mode == 2u) {
        const int32_t first = v[a + 1u], late = v[a + best - 2u];
        to = first < s->adj - 150 ? first : late > s->adj + 850 ? late - 700 : s->adj;
        if (to - s->adj > 1500 || to - s->adj < -1500)
            return s->adj;                                /* con turnos de 3,75 s ya no se sabe de cual es */
    }
    s->far = to > LIMIT || to < -LIMIT;
    const int32_t d = to - s->adj, z = d < 0 ? -d : d;
    if (s->far || z <= DEAD) {
        s->waiting = 0;
        return s->adj;
    }
    if (z > BIG) {
        const int32_t e = to - s->want;
        if (qso)
            return s->adj;
        if (s->waiting && e < 150 && e > -150) {
            s->waiting = 0;
            s->adj = to;
        } else {
            s->waiting = 1;
            s->want = to;
        }
        return s->adj;
    }
    s->waiting = 0;
    s->adj += d / 2 > 100 ? 100 : d / 2 < -100 ? -100 : d / 2;
    return s->adj;
}
