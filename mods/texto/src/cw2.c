/* EA2OY - CW decoder, one channel. GPLv3. From FENIX for mcHF (original code: generic DSP + ITU-R M.1677
 * Morse table), which had one channel with its state in a fixed place and its own tone search (Goertzel,
 * 300..1200 Hz). For the 7300: any number of channels, each in the caller's memory with its own output;
 * the tone search is cwmulti.c's, over the whole passband.
 *
 * Samples -> complex mixer at the channel's tone, 30 samples -> one tick (2.5 ms) -> envelope smoothing (the
 * window follows the dot length), mark/space levels, threshold with hysteresis and debounce -> adaptive dot
 * length, gap classification, Morse lookup. */
#include "cw2.h"
#include <math.h>
#include <string.h>

#define TV(i, d) (d)
#define CW2_FS       12000.0f
#define TWO_PI_F     6.2831853f
#define TICK_N       30            /* samples per envelope tick (400 Hz) */
#define SM_N         32            /* smoothing history */
#define AFC_M        8             /* the tone is measured on 8-tick sums: 50 Hz to the first null, deaf to neighbours */
#define WARM_N       400           /* ticks of warm-up after a lock (1 s) */


typedef struct {
    bool     locked;
    float    f_lock;
    /* envelope */
    float    hist_i[SM_N], hist_q[SM_N];
    int      hist_w;
    int      warm;                    /* ticks left of warm-up after a lock */
    int      skip;                    /* ticks to ignore right after a retune */
    float    wi[WARM_N], wq[WARM_N];
    float    ai, aq;                  /* sum of the last AFC_M ticks */
    float    mark_e;                  /* highest level of the mark in progress */
    float    zpi, zpq;                /* previous tick (for the frequency discriminator) */
    float    afc_re, afc_im; int afc_n;
    int      last_space;              /* duration of the space before the current mark */
    float    e_long;                  /* envelope smoothed over ~1 dot (low noise, for level tracking) */
    float    hs;                      /* slowly decaying copy of hi, for the signal-present gate */
    float    hi, sp;                  /* leaky peak of the smoothed envelope / mean level in space */
    int      state;                   /* 0 space, 1 mark */
    int      t_state;                 /* ticks in current state */
    int      flip;                    /* consecutive ticks on the other side of the threshold */
    /* timing */
    float    dot;                     /* ticks */
    float    cgap;                    /* mean char gap (ticks) */
    int      nmarks;
    uint16_t code;
    int      nel;
    bool     sig_ok;                  /* mark level clearly above the noise */
    bool     char_pending;            /* elements collected, char not emitted yet */
    float    char_e;                  /* highest mark of the character */
    bool     word_done;
    bool     text_started;
    float    snr_db;
    uint32_t ticks_total;
} Cw2State;

/* ------------------------------------------------------------------ Morse table */
typedef struct { const char* pat; const char* txt; } MorseDef;
static const MorseDef morse_defs[] = {
    {".-","A"},{"-...","B"},{"-.-.","C"},{"-..","D"},{".","E"},{"..-.","F"},{"--.","G"},{"....","H"},
    {"..","I"},{".---","J"},{"-.-","K"},{".-..","L"},{"--","M"},{"-.","N"},{"---","O"},{".--.","P"},
    {"--.-","Q"},{".-.","R"},{"...","S"},{"-","T"},{"..-","U"},{"...-","V"},{".--","W"},{"-..-","X"},
    {"-.--","Y"},{"--..","Z"},
    {"-----","0"},{".----","1"},{"..---","2"},{"...--","3"},{"....-","4"},{".....","5"},
    {"-....","6"},{"--...","7"},{"---..","8"},{"----.","9"},
    {".-.-.-","."},{"--..--",","},{"..--..","?"},{".----.","'"},{"-.-.--","!"},{"-..-.","/"},
    {"---...",":"},{"-.-.-.",";"},{"-....-","-"},{"..--.-","_"},{".-..-.","\""},{"...-..-","$"},{".--.-.","@"},
    {".-.-.","<AR>"},{"...-.-","<SK>"},{"-...-","<BT>"},{"-.--.","<KN>"},{".-...","<AS>"},
    {"...---...","<SOS>"},{"........","<ERR>"}
};
#define N_MORSE ((int)(sizeof(morse_defs) / sizeof(morse_defs[0])))

struct Cw2Ws {
    float             nco_c, nco_s, nco_cr, nco_sr;
    float             acc_i, acc_q;
    int               tick_n;
    float             noise;
    void            (*put)(void *ctx, const char *s);
    void             *ctx;
    uint16_t          morse_code[N_MORSE];
    Cw2State          s;
    float             warm_ms[WARM_N];
};

uint32_t Cw2_Bytes(void) { return (uint32_t)sizeof(Cw2Ws); }

static void set_nco_now(Cw2Ws* W, float hz)
{
    float w = TWO_PI_F * hz / CW2_FS;
    W->nco_cr = cosf(w);
    W->nco_sr = sinf(w);
}

static void morse_build(Cw2Ws* W)
{
    for (int i = 0; i < N_MORSE; i++)
    {
        uint16_t c = 1;
        for (const char* p = morse_defs[i].pat; *p; p++) { c = (uint16_t)((c << 1) | (*p == '-' ? 1u : 0u)); }
        W->morse_code[i] = c;
    }
}


/* ------------------------------------------------------------------ main loop side */
#define DOT_MIN   8.0f             /* ticks; 50 WPM = 9.6 */
#define DOT_MAX   110.0f           /* 5 WPM = 96 */
#define TICK_MS   2.5f

#define S (W->s)

static void flush_char(Cw2Ws* W);

static void state_reset_timing(Cw2Ws* W)
{
    S.dot = 1200.0f / 18.0f / TICK_MS;
    S.cgap = 3.0f * S.dot;
    S.nmarks = 0;
    S.code = 1; S.nel = 0;
    S.char_pending = false; S.word_done = true;
    S.state = 0; S.t_state = 0; S.flip = 0;
}

static void apply_tone(Cw2Ws* W, float hz)
{
    set_nco_now(W, hz);
    S.f_lock = hz;
}

/* a new signal at hz: 1 s of it is kept to find level, speed and exact tone, then decoded from its start */
void Cw2_Lock(Cw2Ws* W, float hz, void (*put)(void *ctx, const char *s), void *ctx)
{
    memset(W, 0, sizeof(*W));
    W->put = put; W->ctx = ctx;
    morse_build(W);
    W->nco_c = 1.0f;
    apply_tone(W, hz);
    S.locked = true;
    S.warm = WARM_N;
    state_reset_timing(W);
}

void Cw2_Flush(Cw2Ws* W) { if (S.warm == 0) { flush_char(W); } }
float Cw2_Wpm(const Cw2Ws* W)    { return 1200.0f / (S.dot * TICK_MS); }
float Cw2_ToneHz(const Cw2Ws* W) { return S.f_lock; }
float Cw2_Snr(const Cw2Ws* W)    { return S.snr_db; }
bool  Cw2_Good(const Cw2Ws* W)   { return S.warm == 0 && S.sig_ok; }

/* level a mark must exceed: 3 times the mean of what band noise gives in the smoothing window of now */
static float noise_gate(const Cw2Ws* W)
{
    int M = (int)(S.dot * TV(0, 0.85f));
    if (M > 14) { M = 14; }
    return 3.0f * 0.886f * sqrtf(4.0f * W->noise / (float)(TICK_N * (M < 1 ? 1 : M)));
}

/* variance per sample of the band noise around the tone, as if it were white */
void Cw2_Noise(Cw2Ws* W, float var) { W->noise = var; }

/* ---- text output */
static void flush_char(Cw2Ws* W)
{
    if (!S.char_pending) { return; }
    S.char_pending = false;
    const uint16_t code = S.code;
    S.code = 1; S.nel = 0;
    if (!S.sig_ok || S.char_e < 0.3f * S.hs || S.char_e < 2.8f * S.sp || S.char_e < noise_gate(W)) { return; }   /* noise once the signal has gone */
    for (int i = 0; i < N_MORSE; i++)
    {
        if (W->morse_code[i] == code) { W->put(W->ctx, morse_defs[i].txt); S.word_done = false; S.text_started = true; return; }
    }
    W->put(W->ctx, "*");
    S.word_done = false; S.text_started = true;
}

static void clampf(float* v, float lo, float hi)
{
    if (*v < lo) { *v = lo; }
    if (*v > hi) { *v = hi; }
}

/* returns ticks to add to the following space (a rejected glitch is merged into the gap) */
static int on_mark_end(Cw2Ws* W, int dur)
{
    const float d = (float)dur;
    if (S.nmarks >= 6 && d < 0.5f * S.dot) { return dur + S.last_space; }
    if (d > 14.0f * S.dot) { S.code = 1; S.nel = 0; S.char_pending = false; return 0; }   /* carrier / key-down */
    const bool dah = d > 2.0f * S.dot;
    const float rate = (S.nmarks < 8) ? 0.4f : 0.12f;
    S.nmarks++;
    S.dot += ((dah ? d / 3.0f : d) - S.dot) * rate;
    clampf(&S.dot, DOT_MIN, DOT_MAX);
    if (S.nel < 10)
    {
        S.code = (uint16_t)((S.code << 1) | (dah ? 1u : 0u));
        S.nel++;
        S.char_pending = true;
        if (S.nel == 1 || S.mark_e > S.char_e) { S.char_e = S.mark_e; }
    }
    else { S.char_pending = false; S.code = 1; S.nel = 0; W->put(W->ctx, "*"); }
    return 0;
}

static float word_threshold(Cw2Ws* W)
{
    float wthr = 5.0f * S.dot;
    if (1.7f * S.cgap > wthr) { wthr = 1.7f * S.cgap; }
    return wthr;
}

static void on_space_end(Cw2Ws* W, int dur)
{
    const float d = (float)dur;
    if (!S.char_pending && S.text_started == false) { return; }
    if (d < 2.0f * S.dot)
    {
        if (d > 0.5f * S.dot) { S.dot += (d - S.dot) * 0.05f; clampf(&S.dot, DOT_MIN, DOT_MAX); }
    }
    else if (d < word_threshold(W))
    {
        S.cgap += (d - S.cgap) * 0.2f;
    }
}

static void space_progress(Cw2Ws* W)
{
    /* called each tick while in space state: emit char / word space live */
    const float t = (float)S.t_state;
    if (S.char_pending && t >= 2.0f * S.dot) { flush_char(W); }
    const float wthr = word_threshold(W);
    if (!S.char_pending && !S.word_done && S.text_started && t >= wthr)
    {
        W->put(W->ctx, " ");
        S.word_done = true;
    }
}

/* decision stage: smoothed envelope value e -> threshold, debounce, run lengths, text */
static void decide(Cw2Ws* W, float e)
{
    const float span = S.hi - S.sp;
    const float thr = S.sp + TV(1, 0.38f) * span;
    const float hyst = TV(3, 0.06f) * span;
    S.t_state++;

    if (S.hi > S.hs) { S.hs = S.hi; } else { S.hs -= (S.hs - S.hi) * 0.0005f; }
    S.sig_ok = (S.hs > TV(6, 1.6f) * S.sp) && (S.hi > TV(7, 1.5f) * S.sp);     /* contrast gate: do not print decoded noise */
    if (S.state == 1 && e > S.mark_e) { S.mark_e = e; }
    if (S.state == 0) { S.mark_e = 0.0f; }
    const bool want_mark = (S.state == 0) ? (e > thr + hyst) : !(e < thr - hyst);
    if (want_mark != (S.state == 1))
    {
        S.flip++;
        int mint = (int)(S.dot * TV(2, 0.25f));
        if (mint < 2) { mint = 2; }
        if (S.flip >= mint)
        {
            const int old_dur = S.t_state - S.flip;
            int extra = 0;
            if (S.state == 1) { extra = on_mark_end(W, old_dur); }
            else { on_space_end(W, old_dur); S.last_space = old_dur; }
            S.state = want_mark ? 1 : 0;
            S.t_state = S.flip + extra;
            S.flip = 0;
        }
    }
    else { S.flip = 0; }

    /* levels: space = mean of the envelope while in space, mark = leaky peak hold (follows QSB) */
    if (S.e_long > S.hi) { S.hi += (S.e_long - S.hi) * TV(4, 0.08f); }
    else if (S.state == 1 && (float)S.t_state >= S.dot) { S.hi -= (S.hi - S.e_long) * TV(5, 0.03f); }
    else { S.hi -= (S.hi - S.sp) * 0.0012f; }
    if (S.state == 0)
    {
        if ((float)S.t_state >= 0.4f * S.dot) { S.sp += (e - S.sp) * 0.006f; }
        space_progress(W);
    }
    if (S.hi < S.sp * 1.25f) { S.hi = S.sp * 1.25f; }

    if (S.sp > 1e-9f)
    {
        const float m = 0.85f * S.hi;
        const float r = (m * m - S.sp * S.sp) / (S.sp * S.sp);
        S.snr_db = 10.0f * log10f(r > 1e-3f ? r : 1e-3f);
    }

}

/* coherent smoothing: complex sums over the last M ticks; returns |sum|/M */
static float smooth_push(Cw2Ws* W, float ti, float tq)
{
    S.hist_i[S.hist_w] = ti;
    S.hist_q[S.hist_w] = tq;
    S.hist_w = (S.hist_w + 1) % SM_N;
    S.ai = S.aq = 0.0f;
    for (int i = 1; i <= AFC_M; i++)
    {
        S.ai += S.hist_i[(S.hist_w - i + SM_N) % SM_N];
        S.aq += S.hist_q[(S.hist_w - i + SM_N) % SM_N];
    }
    int M = (int)(S.dot * TV(0, 0.85f));
    if (M < 1) { M = 1; }
    if (M > 14) { M = 14; }
    int M2 = (int)(S.dot);
    if (M2 < M) { M2 = M; }
    if (M2 > 18) { M2 = 18; }
    float si = 0.0f, sq = 0.0f, li = 0.0f, lq = 0.0f;
    for (int i = 1; i <= M2; i++)
    {
        const int ix = (S.hist_w - i + SM_N) % SM_N;
        li += S.hist_i[ix]; lq += S.hist_q[ix];
        if (i <= M) { si += S.hist_i[ix]; sq += S.hist_q[ix]; }
    }
    S.e_long = sqrtf(li * li + lq * lq) / (float)M2;
    return sqrtf(si * si + sq * sq) / (float)M;
}

static void kmeans2(const float* v, int n, float* c0, float* c1)
{
    float lo = v[0], hi = v[0];
    for (int i = 1; i < n; i++)
    {
        if (v[i] < lo) { lo = v[i]; }
        if (v[i] > hi) { hi = v[i]; }
    }
    float a = lo, b = hi;
    for (int it = 0; it < 10; it++)
    {
        float s0 = 0.0f, s1 = 0.0f; int n0 = 0, n1 = 0;
        const float mid = 0.5f * (a + b);
        for (int i = 0; i < n; i++)
        {
            if (v[i] > mid) { s1 += v[i]; n1++; } else { s0 += v[i]; n0++; }
        }
        if (n0) { a = s0 / (float)n0; }
        if (n1) { b = s1 / (float)n1; }
    }
    *c0 = a; *c1 = b;
}

/* coherent |sum of k ticks ending at i| / k over the stored warm-up ticks */
static void warm_env(Cw2Ws* W, float* out, int k)
{
    for (int i = 0; i < WARM_N; i++)
    {
        float a = 0.0f, b = 0.0f; int n = 0;
        for (int j = 0; j < k && j <= i; j++) { a += S.wi[i - j]; b += S.wq[i - j]; n++; }
        out[i] = sqrtf(a * a + b * b) / (float)n;
    }
}

/* frequency offset (Hz) of the tone relative to the NCO from phase steps between consecutive ticks;
 * only ticks flagged as mark take part. */
static float afc_hz(float re, float im)
{
    return -atan2f(im, re) / (TWO_PI_F * TICK_MS * 0.001f);   /* z = I + jQ rotates by -2 pi df T per tick */
}

/* end of warm-up: initial levels, frequency correction and dot length from the stored raw ticks,
 * then replay them through the decoder so that nothing is lost */
static void warm_finish(Cw2Ws* W)
{
    float* ms = W->warm_ms;
    float c0, c1;
    /* 1. non-coherent 3-tick envelope -> mark/space split */
    for (int i = 0; i < WARM_N; i++)
    {
        float sum = 0.0f; int k = 0;
        for (int j = 0; j < 3 && j <= i; j++) { sum += sqrtf(S.wi[i - j] * S.wi[i - j] + S.wq[i - j] * S.wq[i - j]); k++; }
        ms[i] = sum / (float)k;
    }
    kmeans2(ms, WARM_N, &c0, &c1);
    float mid = 0.5f * (c0 + c1);
    /* 2. residual frequency from the mark ticks, then derotate the stored ticks */
    {
        float re = 0.0f, im = 0.0f;
        float pi0 = 0.0f, pq0 = 0.0f;
        for (int i = AFC_M; i < WARM_N; i++)
        {
            float a = 0.0f, b = 0.0f;
            for (int j = 0; j < AFC_M; j++) { a += S.wi[i - j]; b += S.wq[i - j]; }
            re += a * pi0 + b * pq0;               /* the strong sums weigh by themselves */
            im += b * pi0 - a * pq0;
            pi0 = a; pq0 = b;
        }
        float df = afc_hz(re, im);
        clampf(&df, -20.0f, 20.0f);
        const float dph = TWO_PI_F * df * TICK_MS * 0.001f;
        const float cr = cosf(dph), sr = sinf(dph);
        float pr = 1.0f, pi_ = 0.0f;                    /* e^{+j dph n} cancels the -dph per tick rotation */
        for (int i = 0; i < WARM_N; i++)
        {
            const float zi = S.wi[i] * pr - S.wq[i] * pi_;
            const float zq = S.wq[i] * pr + S.wi[i] * pi_;
            S.wi[i] = zi; S.wq[i] = zq;
            const float npr = pr * cr - pi_ * sr;
            pi_ = pi_ * cr + pr * sr;
            pr = npr;
        }
        apply_tone(W, S.f_lock + df);
    }
    /* 3. coherent 4-tick envelope -> run lengths -> dot */
    warm_env(W, ms, 4);
    kmeans2(ms, WARM_N, &c0, &c1);
    mid = 0.5f * (c0 + c1);
    {
        int runs[96]; int nr = 0;
        int cur = 0, st = ms[0] > mid; bool first = true;
        for (int i = 0; i < WARM_N && nr < 96; i++)
        {
            const int sv = ms[i] > mid;
            if (sv == st) { cur++; }
            else
            {
                if (!first && cur >= 5) { runs[nr++] = cur; }   /* first run is partial; very short ones are glitches */
                first = false; st = sv; cur = 1;
            }
        }
        if (nr >= 5)
        {
            for (int i = 1; i < nr; i++)
            {
                const int v = runs[i]; int j = i - 1;
                while (j >= 0 && runs[j] > v) { runs[j + 1] = runs[j]; j--; }
                runs[j + 1] = v;
            }
            S.dot = (float)runs[nr / 3];
            clampf(&S.dot, DOT_MIN, DOT_MAX);
        }
    }
    /* 4. levels from the envelope at the final window length */
    {
        int M = (int)(S.dot * TV(0, 0.85f));
        if (M < 1) { M = 1; }
        if (M > 14) { M = 14; }
        warm_env(W, ms, M);
        kmeans2(ms, WARM_N, &c0, &c1);
    }
    S.nmarks = 0;
    S.cgap = 3.0f * S.dot;
    S.sp = c0;
    S.hi = c1;
    S.hs = c1;
    if (S.hi < S.sp * 1.25f) { S.hi = S.sp * 1.25f; }
    memset(S.hist_i, 0, sizeof(S.hist_i));
    memset(S.hist_q, 0, sizeof(S.hist_q));
    S.hist_w = 0;
    S.t_state = 0; S.flip = 0; S.state = 0;
    S.afc_re = 0.0f; S.afc_im = 0.0f; S.afc_n = 0;
    for (int i = 0; i < WARM_N; i++) { decide(W, smooth_push(W, S.wi[i], S.wq[i])); }
    S.zpi = S.ai; S.zpq = S.aq;
}

static void process_tick(Cw2Ws* W, float ti, float tq)
{
    S.ticks_total++;
    if (S.warm > 0)
    {
        S.wi[WARM_N - S.warm] = ti;
        S.wq[WARM_N - S.warm] = tq;
        S.warm--;
        if (S.warm == 0) { warm_finish(W); }
        return;
    }
    decide(W, smooth_push(W, ti, tq));
    /* continuous AFC from the phase step between consecutive mark ticks */
    if (S.state == 1)
    {
        S.afc_re += S.ai * S.zpi + S.aq * S.zpq;
        S.afc_im += S.aq * S.zpi - S.ai * S.zpq;
        if (++S.afc_n >= 80)
        {
            float df = afc_hz(S.afc_re, S.afc_im);
            clampf(&df, -8.0f, 8.0f);
            apply_tone(W, S.f_lock + 0.5f * df);
            S.afc_re = 0.0f; S.afc_im = 0.0f; S.afc_n = 0;
        }
    }
    S.zpi = S.ai; S.zpq = S.aq;
}

void Cw2_Feed(Cw2Ws* W, const float* x, int n)
{
    float c = W->nco_c, s = W->nco_s;
    for (int i = 0; i < n; i++)
    {
        W->acc_i += x[i] * c;
        W->acc_q += x[i] * s;
        const float nc = c * W->nco_cr - s * W->nco_sr;
        s = s * W->nco_cr + c * W->nco_sr;
        c = nc;
        if (++W->tick_n == TICK_N)
        {
            const float ti = W->acc_i * (2.0f / (float)TICK_N), tq = W->acc_q * (2.0f / (float)TICK_N);
            const float k = 1.5f - 0.5f * (c * c + s * s);   /* keep |phasor| = 1 */
            c *= k; s *= k;
            W->tick_n = 0;
            W->acc_i = W->acc_q = 0.0f;
            process_tick(W, ti, tq);
        }
    }
    W->nco_c = c; W->nco_s = s;
}
