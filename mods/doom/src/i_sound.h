/* SPDX-License-Identifier: GPL-2.0-or-later - EA2OY: los efectos y la musica del WAD, a 8 kHz (i_sonido.c) */
#ifndef I_SOUND_H
#define I_SOUND_H
#include "doomtype.h"
#define MAX_CHANNELS 8
void I_InitSound(void);
void I_StartSound(int id, int canal, int vol, int sep);
bool I_SoundIsPlaying(int canal);
void I_CallaCanal(int canal);
void I_SetMusicVolume(int v);
void I_PauseSong(int h);
void I_ResumeSong(int h);
void I_PlaySong(int cual, int otra_vez);
void I_StopSong(int h);
void I_Toca(void);                                       /* en cada cuadro: lo que suena no se quita de la memoria */
int32_t I_Muestra(void);
extern bool i_calla;
#endif
