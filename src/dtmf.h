/* Streaming DTMF (touch-tone) decoder for 8 kHz, 16-bit mono audio.
 * Integer math only, no heap, no C library: meant for small microcontrollers. */
#ifndef DTMF_H
#define DTMF_H
#include <stdint.h>

#define DTMF_RATE  8000
#define DTMF_BLOCK 205          /* samples per decision: 25.6 ms, bins 39 Hz wide */

typedef struct {
    int32_t  s1[8], s2[8];      /* Goertzel filter state, one pair per tone */
    uint64_t energy;            /* sum of squared samples in this block */
    uint16_t n;                 /* samples seen in this block */
    char     candidate;         /* key in the previous block, 0 if none */
    char     held;              /* key currently reported as down, 0 if none */
} dtmf_t;

void dtmf_init(dtmf_t *d);

/* Feed one sample. Returns the key ('0'-'9', 'A'-'D', '*', '#') once per press,
 * at the moment it is recognised, and 0 otherwise. */
char dtmf_push(dtmf_t *d, int16_t sample);

#endif
