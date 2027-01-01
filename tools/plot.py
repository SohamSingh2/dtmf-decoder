"""Draws docs/decoder.png from a real decoder run. Needs numpy and matplotlib.
Run `make && make sweep` first."""
import csv
import subprocess
import wave

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.colors import LinearSegmentedColormap

KEYS, NOISE = "18005550199", "3000"
SURFACE, INK, MUTED, GRID, BLUE = "#ffffff", "#191919", "#666666", "#e7e7e7", "#257de0"
plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10, "text.color": INK,
                     "axes.labelcolor": MUTED, "xtick.color": MUTED, "ytick.color": MUTED})

subprocess.run(["build/dtmf", "encode", KEYS, "build/demo.wav", NOISE], check=True)
out = subprocess.run(["build/dtmf", "decode", "build/demo.wav"], check=True,
                     capture_output=True, text=True).stdout
events = [(float(t), k) for t, k in (line.split() for line in out.splitlines())]
with wave.open("build/demo.wav") as w:
    x = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(float)

fig, (a, b) = plt.subplots(2, 1, figsize=(9, 7.6), dpi=160, facecolor=SURFACE,
                           gridspec_kw={"height_ratios": [1.15, 1], "hspace": 0.5})
ramp = LinearSegmentedColormap.from_list("blue", [SURFACE, "#9ec5f4", BLUE, "#0d366b"])
a.specgram(x, NFFT=256, noverlap=224, Fs=8000, cmap=ramp, vmin=18, vmax=62)
a.set(ylim=(500, 1900), xlim=(0, len(x) / 8000), ylabel="Frequency (Hz)", xlabel="Time (seconds)")
for t, k in events:
    a.text(t, 1765, k, ha="center", va="center", fontsize=15, fontweight="bold",
           bbox={"boxstyle": "round,pad=0.25", "fc": SURFACE, "ec": GRID})
a.set_title("What the decoder heard: each key is one low tone plus one high tone",
            loc="left", fontweight="bold", pad=10)

rows = list(csv.DictReader(open("docs/noise.csv")))
snr = [int(r["snr_db"]) for r in rows]
ok = [100 * float(r["correct"]) for r in rows]
b.plot(snr, ok, color=BLUE, lw=2, marker="o", ms=6, mec=SURFACE, mew=1.2, clip_on=False, zorder=3)
b.set(xlim=(-10, 10), ylim=(0, 100), xlabel="Signal-to-noise ratio (dB): noisier on the left",
      ylabel="Keys decoded correctly (%)", xticks=range(-10, 11, 2))
b.grid(axis="y", color=GRID, lw=0.8)
at0 = ok[snr.index(0)]
b.annotate(f"{at0:.1f}% when the noise is\nas strong as the tones", (0, at0), (1.2, 62),
           arrowprops={"arrowstyle": "-", "color": MUTED, "lw": 0.8})
b.set_title("Accuracy against white noise (4,000 key presses per point)",
            loc="left", fontweight="bold", pad=10)
for ax in (a, b):
    ax.set_facecolor(SURFACE)
    ax.tick_params(length=0)
    for side, spine in ax.spines.items():
        spine.set_visible(side == "bottom")
        spine.set_color(GRID)
fig.savefig("docs/decoder.png", bbox_inches="tight", facecolor=SURFACE)
print("decoded:", "".join(k for _, k in events), "| expected:", KEYS)
