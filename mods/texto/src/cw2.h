/* EA2OY - CW decoder, one channel (cw2.c). GPLv3. 12 kHz float audio in, text out through put(). */
#ifndef CW2_H
#define CW2_H
#include <stdint.h>
#include <stdbool.h>
typedef struct Cw2Ws Cw2Ws;
uint32_t Cw2_Bytes(void);
void  Cw2_Lock(Cw2Ws* W, float hz, void (*put)(void *ctx, const char *s), void *ctx);
void  Cw2_Feed(Cw2Ws* W, const float* x, int n);
void  Cw2_Noise(Cw2Ws* W, float var);
void  Cw2_Flush(Cw2Ws* W);
float Cw2_Wpm(const Cw2Ws* W);
float Cw2_ToneHz(const Cw2Ws* W);
float Cw2_Snr(const Cw2Ws* W);      /* dB in the channel's 400 Hz */
bool  Cw2_Good(const Cw2Ws* W);     /* the marks stand clearly above the gaps now */
#endif
