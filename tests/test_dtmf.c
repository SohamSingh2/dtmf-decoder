#include "../src/dtmf.h"
#include "signal.h"
#include <stdio.h>

extern const int16_t dtmf_coef[8];
static int failures = 0;
static void report(const char *name, int ok) {
    printf("%s  %s\n", ok ? "ok  " : "FAIL", name);
    failures += !ok;
}
static double buf[1 << 20];
static int decode(int n, char *out) {
    dtmf_t d; int len = 0;
    dtmf_init(&d);
    for (int i = 0; i < n; i++) { char k = dtmf_push(&d, clip(buf[i])); if (k && len < 255) out[len++] = k; }
    out[len] = 0;
    return len;
}
/* One key, 100 ms on at a random position. Returns 1 if exactly that key is heard. */
static int one(char key, double ra, double ca, double detune, double noise) {
    char out[256];
    const int start = (int)(uniform() * 400), n = 2400;
    for (int i = 0; i < n; i++) buf[i] = noise * gauss();
    add_key(buf + start, 800, key, ra, ca, detune);
    decode(n, out);
    return out[0] == key && !out[1];
}
static int all(double ra, double ca, double detune) {
    int ok = 0;
    for (int k = 0; k < 16; k++) for (int r = 0; r < 20; r++) ok += one(ALL_KEYS[k], ra, ca, detune, 0);
    return ok;                                      /* out of 320 */
}

int main(void) {
    int ok = 1;
    for (int i = 0; i < 8; i++)
        ok &= dtmf_coef[i] == lrint(32768 * cos(TAU * (i < 4 ? ROW[i] : COL[i - 4]) / 8000));
    report("coefficient table matches 2cos(2*pi*f/fs)", ok);

    report("all 16 keys at normal level", all(6000, 6000, 1) == 320);
    report("full-scale input does not overflow", all(16000, 16000, 1) == 320);
    report("quiet input, 40 dB below full scale", all(160, 160, 1) == 320);
    report("row tone 6 dB stronger than column", all(8000, 4000, 1) == 320);
    report("column tone 6 dB stronger than row", all(4000, 8000, 1) == 320);
    report("tones 1.5% sharp are accepted", all(6000, 6000, 1.015) == 320);
    report("tones 1.5% flat are accepted", all(6000, 6000, 0.985) == 320);
    report("tones 3.5% sharp are rejected", all(6000, 6000, 1.035) == 0);
    report("tones 3.5% flat are rejected", all(6000, 6000, 0.965) == 0);

    /* 80 ms on, 80 ms off, with repeats, at every alignment to the 205-sample block. */
    const char *dial = "5550011223344##**ABCD9876";
    const int len = (int)strlen(dial);
    char out[256];
    ok = 1;
    for (int shift = 0; shift < DTMF_BLOCK; shift++) {
        const int n = shift + len * 1280 + 800;
        memset(buf, 0, n * sizeof *buf);
        for (int i = 0; i < len; i++) add_key(buf + shift + i * 1280, 640, dial[i], 6000, 6000, 1);
        decode(n, out);
        ok &= !strcmp(out, dial);
    }
    report("80 ms keys and gaps, all 205 block alignments", ok);

    memset(buf, 0, sizeof buf);
    add_key(buf, 80000, '7', 6000, 6000, 1);
    report("a key held for 10 s is reported once", decode(81000, out) == 1 && out[0] == '7');

    ok = 1;
    for (int f = 300; f <= 3400; f += 5) {          /* single tones are not keys */
        for (int i = 0; i < 2400; i++) buf[i] = 9000 * sin(TAU * f * i / 8000);
        ok &= decode(2400, out) == 0;
    }
    report("no single tone from 300 to 3400 Hz triggers a key", ok);

    int false_keys = 0;                             /* 10 minutes of each noise level */
    dtmf_t d; dtmf_init(&d);
    for (int level = 300; level <= 9000; level *= 30)
        for (long i = 0; i < 8000L * 600; i++) false_keys += dtmf_push(&d, clip(level * gauss())) != 0;
    printf("      20 minutes of white noise: %d false keys\n", false_keys);
    report("white noise produces no keys", false_keys == 0);

    dtmf_init(&d);                                  /* worst-case input for the integers */
    for (long i = 0; i < 2000000; i++) {
        const double ph = fmod(i * (i / 100000 % 8 < 4 ? ROW[i / 100000 % 4] : COL[i / 100000 % 4]) / 8000.0, 1);
        dtmf_push(&d, ph < 0.5 ? 32767 : -32768);
    }
    report("full-scale square waves (checked by the sanitizer build)", 1);
    return failures != 0;
}
