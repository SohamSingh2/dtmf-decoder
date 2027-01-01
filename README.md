# DTMF Decoder

Works out which phone keys were pressed from the sound alone. Written in C with integer math only, so it can fit on a small microcontroller.

![Spectrogram of a noisy recording with the decoded digits, and accuracy against noise level](docs/decoder.png)

Each phone key plays two tones at once: one of four low tones for its row and one of four high tones for its column. The decoder measures those eight tones in every 25.6 ms of audio and decides which key, if any, is down.

## Try it

You need a C compiler and make.

```bash
make
```

```bash
./build/dtmf encode 18005550199 call.wav 3000
```

```bash
./build/dtmf decode call.wav
```

The `3000` adds loud static. `decode` prints each key and the time it was heard. It also takes your own recordings if they are 8 kHz, 16-bit, mono WAV files.

## Use it in firmware

```c
#include "dtmf.h"

dtmf_t decoder;
dtmf_init(&decoder);

/* for every 8 kHz sample: */
char key = dtmf_push(&decoder, sample);
if (key) handle_key(key);      /* fires once per press */
```

Compiled for an ARM Cortex-M0, the decoder is 700 bytes of code plus the compiler's 64-bit multiply helper, and needs 80 bytes of RAM (`make size`).

## Results

Run `make test` for the checks and `make sweep` for the noise measurements.

- **Noise:** all 4,000 test presses were decoded correctly with white noise as strong as the tones (0 dB), and 97% at -2 dB. Below that it mostly misses keys; in this test it never reported a wrong one.
- **False alarms:** none in 20 simulated minutes of white noise, and no single tone from 300 to 3400 Hz triggers it.
- **Tuning:** tones 1.5% off pitch are accepted and tones 3.5% off are rejected.
- **Timing:** 80 ms presses with 80 ms gaps decode correctly at every alignment.

## Limits

- Tested on generated audio, not on real phone lines, speech or music, and not yet run on a physical microcontroller.
- Presses or gaps shorter than about 77 ms can be missed. Phone standards expect decoders to handle about 40 ms, which would need shorter or overlapping blocks.

See [WRITEUP.md](WRITEUP.md) for the design choices.
