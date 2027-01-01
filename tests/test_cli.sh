#!/bin/sh
# Round trip through a real WAV file, clean and noisy, plus bad input.
set -eu
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
for noise in 0 3000; do
    ./build/dtmf encode '18005550199*#ABCD' "$t/a.wav" $noise
    got=$(./build/dtmf decode "$t/a.wav" | cut -d' ' -f2 | tr -d '\n')
    [ "$got" = '18005550199*#ABCD' ] || { echo "FAIL  WAV round trip, noise $noise: got $got"; exit 1; }
    echo "ok    WAV round trip, noise RMS $noise"
done
echo 'not audio' > "$t/b.wav"
if ./build/dtmf decode "$t/b.wav" 2>/dev/null; then echo 'FAIL  bad file accepted'; exit 1; fi
echo 'ok    a file that is not WAV audio is refused'
