/* dtmf encode <keys> <out.wav> [noise_rms]   make a dialling sound
 * dtmf decode <in.wav>                       print each key and when it was heard */
#include "../src/dtmf.h"
#include "../tests/signal.h"
#include <stdio.h>

static uint32_t le(const uint8_t *p, int n) { uint32_t v = 0; while (n--) v = v << 8 | p[n]; return v; }
static void put(FILE *f, uint32_t v, int n) { while (n--) { fputc((int)(v & 255), f); v >>= 8; } }

static int encode(const char *keys, const char *path, double noise) {
    const int len = (int)strlen(keys), n = len * 1600 + 1600;   /* 120 ms on, 80 ms off */
    for (int i = 0; i < len; i++)
        if (!strchr(ALL_KEYS, keys[i])) { fprintf(stderr, "not a key: %c\n", keys[i]); return 1; }
    double *buf = calloc((size_t)n, sizeof *buf);
    FILE *f = fopen(path, "wb");
    if (!buf || !f) { perror(path); return 1; }
    for (int i = 0; i < n; i++) buf[i] = noise * gauss();
    for (int i = 0; i < len; i++) add_key(buf + 800 + i * 1600, 960, keys[i], 6000, 6000, 1);
    fputs("RIFF", f); put(f, 36 + 2 * (uint32_t)n, 4); fputs("WAVEfmt ", f);
    put(f, 16, 4); put(f, 1, 2); put(f, 1, 2); put(f, 8000, 4); put(f, 16000, 4); put(f, 2, 2); put(f, 16, 2);
    fputs("data", f); put(f, 2 * (uint32_t)n, 4);
    for (int i = 0; i < n; i++) put(f, (uint16_t)clip(buf[i]), 2);
    free(buf);
    return fclose(f) != 0;
}

static int decode(const char *path) {
    FILE *f = fopen(path, "rb");
    uint8_t h[16];
    int format_ok = 0;
    if (!f) { perror(path); return 1; }
    if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) goto bad;
    while (fread(h, 1, 8, f) == 8) {
        const uint32_t size = le(h + 4, 4);
        if (!memcmp(h, "fmt ", 4)) {
            if (size < 16 || fread(h, 1, 16, f) != 16) goto bad;
            format_ok = le(h, 2) == 1 && le(h + 2, 2) == 1 && le(h + 4, 4) == 8000 && le(h + 14, 2) == 16;
            if (fseek(f, (long)(size - 16 + (size & 1)), SEEK_CUR)) goto bad;
        } else if (!memcmp(h, "data", 4)) {
            if (!format_ok) goto bad;
            dtmf_t d; dtmf_init(&d);
            for (uint32_t i = 0; i < size / 2 && fread(h, 1, 2, f) == 2; i++) {
                const char k = dtmf_push(&d, (int16_t)le(h, 2));
                if (k) printf("%.3f %c\n", (i + 1) / 8000.0, k);
            }
            fclose(f);
            return 0;
        } else if (fseek(f, (long)(size + (size & 1)), SEEK_CUR)) goto bad;
    }
bad:
    fprintf(stderr, "%s: need an 8 kHz, 16-bit, mono PCM WAV file\n", path);
    fclose(f);
    return 1;
}

int main(int argc, char **argv) {
    if (argc >= 4 && !strcmp(argv[1], "encode")) return encode(argv[2], argv[3], argc > 4 ? atof(argv[4]) : 0);
    if (argc == 3 && !strcmp(argv[1], "decode")) return decode(argv[2]);
    fprintf(stderr, "usage: %s encode <keys> <out.wav> [noise_rms]\n       %s decode <in.wav>\n", argv[0], argv[0]);
    return 2;
}
