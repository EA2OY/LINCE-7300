/* SPDX-License-Identifier: GPL-3.0-only
 * EA2OY - la hora de los turnos segun las estaciones que se oyen. No toca el reloj de la radio. */
#ifndef FT8_SYNC_H
#define FT8_SYNC_H
#include <stdint.h>
#define SYNC_N 32u
struct sync {
    struct { uint32_t id; int16_t ms; uint8_t age, used; } t[SYNC_N];   /* ms: retraso de esa estacion respecto al reloj de la radio */
    int32_t adj, want;                   /* ajuste en uso; salto grande a la espera de que otro turno lo confirme */
    uint8_t waiting, mode, far, seen;    /* far: el reloj va demasiado mal, hay que ponerlo a mano. seen: estaciones de acuerdo */
};
uint32_t Sync_Id(const char *text);      /* la estacion que transmite el mensaje; 0 = no se sabe */
void Sync_Reset(struct sync *s);
/* Un turno: id y retraso (ms, medido con el ajuste run_adj) de cada senal. qso: hay un contacto en marcha.
 * Devuelve el ajuste que hay que usar, en ms. mode: 0 FT8, 1 FT4, 2 FT2 */
int32_t Sync_Slot(struct sync *s, uint32_t mode, int32_t run_adj, const uint32_t *id, const int16_t *dt, uint32_t n, int qso);
#endif
