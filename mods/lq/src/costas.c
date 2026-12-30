/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: las tablas de ft8_lib valen para LQ (mismo codigo LDPC, mismo Gray, mismo CRC), menos los
 * grupos de Costas, que son otros: asi un receptor de FT8 no confunde una senal con la otra */
#define kFT8_Costas_pattern costas_de_ft8
#define kFT4_Costas_pattern costas_de_ft4
#include "ft8/constants.c"
#undef kFT8_Costas_pattern
#undef kFT4_Costas_pattern
extern const uint8_t kFT8_Costas_pattern[7], kFT4_Costas_pattern[4][4];
const uint8_t kFT8_Costas_pattern[7] = { 2, 5, 6, 1, 3, 0, 4 };
const uint8_t kFT4_Costas_pattern[4][4] = { { 1, 3, 2, 0 }, { 3, 1, 0, 2 }, { 0, 2, 3, 1 }, { 2, 0, 1, 3 } };
