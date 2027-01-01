# Write-up: DTMF Decoder

*January 1, 2027.*

**What it is.** A decoder that turns touch-tone phone sounds back into the keys that were pressed.

**How it was made.** The decoder came first, as one small C file that takes one audio sample at a time. Next came a test program that generates key presses with noise, pitch errors and uneven volume, then a command-line tool that reads and writes WAV files. A sweep over 21 noise levels measures where it stops working.

**Tech stack.** C11 for the decoder, tests and tool; GCC's address and undefined-behaviour sanitizers; the ARM GCC compiler to measure size on a Cortex-M0; Python with matplotlib for the picture; GitHub Actions to run the tests on every push.

**Why these choices**

- **Goertzel algorithm instead of an FFT:** only eight frequencies matter. Goertzel measures just those, one sample at a time, without storing the audio.
- **Integer math:** chips like the Cortex-M0 have no floating-point hardware. The tone constants are stored as whole numbers scaled by 16,384 (Q14).
- **205 samples per decision:** this separates the closest tones, 73 Hz apart, and is a common choice for DTMF at 8 kHz. The cost is that very short presses can be missed.
- **Two matching blocks before reporting:** one noisy block can't invent a key or split a long press in two.

**Good next step.** Run it on a real microcontroller with a microphone, and overlap the blocks to catch 40 ms presses.
