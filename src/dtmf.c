#include "dtmf.h"

/* 2*cos(2*pi*f/8000) in Q14, for the four row tones then the four column tones. */
const int16_t dtmf_coef[8] = {
    27980, 26956, 25701, 24219,     /*  697  770  852  941 Hz */
    19073, 16325, 13085,  9315      /* 1209 1336 1477 1633 Hz */
};
static const char KEYS[4][4] = {
    {'1', '2', '3', 'A'}, {'4', '5', '6', 'B'}, {'7', '8', '9', 'C'}, {'*', '0', '#', 'D'}
};

#define MIN_MEAN_SQUARE 2500u       /* ignore blocks quieter than 50 RMS (-56 dBFS) */

static void clear_block(dtmf_t *d) {
    for (int i = 0; i < 8; i++) d->s1[i] = d->s2[i] = 0;
    d->energy = 0;
    d->n = 0;
}

void dtmf_init(dtmf_t *d) {
    clear_block(d);
    d->candidate = d->held = 0;
}

/* Squared magnitude of tone i over the block. |s| stays below 2^23, so this fits. */
static uint64_t tone_power(const dtmf_t *d, int i) {
    const int64_t a = d->s1[i], b = d->s2[i];
    const int64_t p = a * a + b * b - ((a * dtmf_coef[i]) >> 14) * b;
    return p > 0 ? (uint64_t)p : 0;
}

/* Strongest of four tones, or -1 unless it beats the other three by 6 dB. */
static int strongest(const uint64_t p[4]) {
    int best = 0;
    for (int i = 1; i < 4; i++) if (p[i] > p[best]) best = i;
    for (int i = 0; i < 4; i++) if (i != best && p[i] > p[best] / 4) return -1;
    return best;
}

static char classify(const dtmf_t *d) {
    if (d->energy < (uint64_t)MIN_MEAN_SQUARE * DTMF_BLOCK) return 0;

    uint64_t p[8];
    for (int i = 0; i < 8; i++) p[i] = tone_power(d, i);
    const int row = strongest(p), col = strongest(p + 4);
    if (row < 0 || col < 0) return 0;

    /* The two tones of a key have similar strength: allow 8 dB (x6.3) either way. */
    const uint64_t r = p[row], c = p[4 + col];
    if (r * 10 > c * 63 || c * 10 > r * 63) return 0;

    /* Two clean tones put all the block's energy E into r + c = E * N / 2.
     * Ask for 30% of that, so music, speech and noise are turned away. */
    if ((r + c) * 20 < d->energy * DTMF_BLOCK * 3) return 0;
    return KEYS[row][col];
}

char dtmf_push(dtmf_t *d, int16_t x) {
    for (int i = 0; i < 8; i++) {
        const int32_t s = x + (int32_t)(((int64_t)dtmf_coef[i] * d->s1[i]) >> 14) - d->s2[i];
        d->s2[i] = d->s1[i];
        d->s1[i] = s;
    }
    d->energy += (uint32_t)((int32_t)x * x);
    if (++d->n < DTMF_BLOCK) return 0;

    /* Change state only when two blocks in a row agree, so one noisy block can
     * neither invent a key press nor split a long one in two. */
    const char key = classify(d);
    char event = 0;
    if (key == d->candidate && key != d->held) {
        d->held = key;
        event = key;
    }
    d->candidate = key;
    clear_block(d);
    return event;
}
