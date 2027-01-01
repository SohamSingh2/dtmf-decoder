/* Prints CSV: share of 100 ms key presses decoded exactly right at each noise level.
 * SNR is total tone power over white-noise power across the 0-4 kHz band. */
#include "../src/dtmf.h"
#include "signal.h"
#include <stdio.h>

int main(void) {
    const int trials = 4000, n = 2400;
    static double buf[2400];
    puts("snr_db,correct,wrong_key,missed");
    for (int snr = -10; snr <= 10; snr++) {
        const double amp = 4000, noise = sqrt(amp * amp / pow(10, snr / 10.0));
        int good = 0, wrong = 0, missed = 0;
        for (int t = 0; t < trials; t++) {
            const char key = ALL_KEYS[t % 16];
            for (int i = 0; i < n; i++) buf[i] = noise * gauss();
            add_key(buf + (int)(uniform() * 400), 800, key, amp, amp, 1);
            dtmf_t d; dtmf_init(&d);
            int count = 0, bad = 0;
            for (int i = 0; i < n; i++) { char k = dtmf_push(&d, clip(buf[i])); if (k) { count++; bad |= k != key; } }
            if (bad || count > 1) wrong++; else if (count) good++; else missed++;
        }
        printf("%d,%.4f,%.4f,%.4f\n", snr, good / (double)trials, wrong / (double)trials, missed / (double)trials);
    }
}
