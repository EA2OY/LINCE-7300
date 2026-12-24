/* C library pieces ft8_lib needs, on top of the SDK (MIT). */
#include <stddef.h>
#include <stdint.h>
#include "ic705.h"
#include "ft8_shared.h"

/* The heap gives memory but never takes it back. To set the monitor up again for another mode, the blocks of
 * the first set-up (FT8, the largest) are recorded and handed out again: each request takes the first unused
 * recorded block that is large enough. On the IC-7300 the modules have 1 MB of their own: the radio's heap is
 * not used, and the IC-705's lent picture buffer is gone. */
#define NREC 16
static struct { void *p; size_t n; int used; } rec[NREC];
static int nrec, recording, reusing;

void ft8_alloc_record(int on)
{
    recording = on;
    if (on)
        nrec = 0;
}

void ft8_alloc_reuse(void)
{
    for (int i = 0; i < nrec; i++)
        rec[i].used = 0;
    reusing = 1;
}

void *malloc(size_t n)
{
    if (reusing) {
        for (int i = 0; i < nrec; i++)
            if (!rec[i].used && rec[i].n >= n) {
                rec[i].used = 1;
                for (size_t k = 0; k < rec[i].n; k++)
                    ((uint8_t *)rec[i].p)[k] = 0;
                return rec[i].p;
            }
        ic_log_u32("ft8.reuse_failed", n);
        return 0;
    }
    void *p = ic_alloc(n);
    if (!p)
        ic_log_u32("ft8.alloc_failed", n);
    else if (recording && nrec < NREC) {
        rec[nrec].p = p;
        rec[nrec].n = n;
        nrec++;
    }
    return p;
}
void *calloc(size_t n, size_t m) { return malloc(n * m); }      /* ic_alloc zero-fills */
void free(void *p) { (void)p; }                                    /* nothing is freed */

/* the set-up of the monitor is over (ft8.c) */
void ft8_alloc_done(void)
{
    reusing = 0;
}
void exit(int c) { (void)c; for (;;) ic_sleep_ms(1000); }          /* kiss_fft's error path */
int fprintf(void *f, const char *fmt, ...) { (void)f; ic_log(fmt); return 0; }
int fputs(const char *s, void *f) { (void)f; ic_log(s); return 0; }
/* fprintf(stderr, ...) reads stderr through _impure_ptr: point it at zeros */
static uint32_t impure_dummy[16];               /* _stderr is the 4th word */
void *_impure_ptr = impure_dummy;
