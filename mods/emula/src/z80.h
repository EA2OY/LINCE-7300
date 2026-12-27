/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: EMULA, el Z80 de las Sega */
#ifndef Z80_H
#define Z80_H
#include <stdint.h>
typedef struct {
    uint16_t pc, sp, ix, iy, wz, af2, bc2, de2, hl2;
    uint8_t a, f, b, c, d, e, h, l, i, r, iff1, iff2, im, halt, ei, irq, nmi;      /* irq: la linea, mientras este a 1 */
    int32_t cic;                                         /* ciclos que quedan */
} Z80;
extern Z80 *Z;
void Z80_Reinicia(void);
void Z80_Corre(int32_t n);
/* lo que pone la maquina */
extern uint8_t *z_lee[64];                               /* por trozos de 1 KB; 0: z80_lee */
extern uint32_t z_sucio;                                 /* ha escrito o ha leido algo que cambia solo: z80_lee lo pone a 1 si hace falta */
extern uint8_t (*z80_lee)(uint32_t a);
extern void (*z80_escribe)(uint32_t a, uint8_t v);
extern uint8_t (*z80_entra)(uint32_t p);
extern void (*z80_sale)(uint32_t p, uint8_t v);
#endif
