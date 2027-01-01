/* Test signals. Floating point is fine here: this side plays the telephone. */
#ifndef SIGNAL_H
#define SIGNAL_H
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define TAU 6.283185307179586

static const double ROW[4] = {697, 770, 852, 941}, COL[4] = {1209, 1336, 1477, 1633};
static const char ALL_KEYS[] = "123A456B789C*0#D";

/* Deterministic generator, so results are the same on every machine. */
static uint64_t rng_state = 88172645463325252ull;
static double uniform(void) {
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17;
    return ((rng_state >> 11) + 0.5) / 9007199254740992.0;
}
static double gauss(void) { return sqrt(-2 * log(uniform())) * cos(TAU * uniform()); }

static int16_t clip(double v) {
    return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : lrint(v));
}
/* Adds `n` samples of a key. Amplitudes are per tone; `detune` scales both tones. */
static void add_key(double *out, int n, char key, double row_amp, double col_amp, double detune) {
    const int k = (int)(strchr(ALL_KEYS, key) - ALL_KEYS);
    const double a = TAU * uniform(), b = TAU * uniform();
    for (int i = 0; i < n; i++)
        out[i] += row_amp * sin(TAU * ROW[k / 4] * detune * i / 8000 + a)
                + col_amp * sin(TAU * COL[k % 4] * detune * i / 8000 + b);
}
#endif
