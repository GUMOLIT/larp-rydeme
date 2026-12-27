"""Writes the chime of a new order: two rising bell notes, twice. Made here, so it is nobody else's recording."""

import math
import struct
import sys
import wave

RATE = 44100
NOTES = [(0.00, 880.0), (0.11, 1318.5), (0.42, 880.0), (0.53, 1318.5)]  # seconds, hertz
PARTIALS = [(1.0, 1.0, 5.5), (2.0, 0.35, 8.0), (3.01, 0.15, 12.0)]  # of the note, loudness, how fast it dies


def sample(t):
    value = 0.0
    for start, pitch in NOTES:
        age = t - start
        if age < 0:
            continue
        attack = min(1.0, age / 0.004)
        value += attack * sum(loud * math.exp(-fade * age) * math.sin(2 * math.pi * pitch * part * age) for part, loud, fade in PARTIALS)
    return 0.32 * value


if __name__ == "__main__":
    frames = [sample(i / RATE) for i in range(int(RATE * 1.3))]
    with wave.open(sys.argv[1], "wb") as out:
        out.setparams((1, 2, RATE, 0, "NONE", ""))
        out.writeframes(b"".join(struct.pack("<h", round(max(-1.0, min(1.0, v)) * 32000)) for v in frames))
