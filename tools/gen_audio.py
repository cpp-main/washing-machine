#!/usr/bin/env python3

# Copyright (c) 2026 Hevake Lee <hevake@126.com>
#
# This file is part of washing_machine.
# Use of this source code is governed by the MIT license,
# see the LICENSE file in the project root for full license text.
#

"""Generate the washing machine buzzer audio files.

Usage:
    python3 tools/gen_audio.py

Outputs:
    res/audio/done.wav   - three short high beeps (cycle finished)
    res/audio/fault.wav  - two long low beeps (fault)
"""

import math
import os
import struct
import wave

SAMPLE_RATE = 22050
AMPLITUDE = 0.35


def tone(freq_hz, duration_ms, volume=AMPLITUDE):
    count = int(SAMPLE_RATE * duration_ms / 1000)
    samples = []
    for i in range(count):
        # Linear fade in/out to avoid clicks
        fade = min(i, count - i - 1) / max(1, SAMPLE_RATE * 0.005)
        fade = min(1.0, fade)
        value = volume * fade * math.sin(2 * math.pi * freq_hz * i / SAMPLE_RATE)
        samples.append(int(value * 32767))
    return samples


def silence(duration_ms):
    return [0] * int(SAMPLE_RATE * duration_ms / 1000)


def write_wav(path, samples):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with wave.open(path, "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(SAMPLE_RATE)
        wav.writeframes(b"".join(struct.pack("<h", s) for s in samples))


def main():
    base = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "res", "audio")

    done = (tone(880, 120) + silence(100) +
            tone(880, 120) + silence(100) +
            tone(880, 120) + silence(200))
    write_wav(os.path.join(base, "done.wav"), done)

    fault = (tone(440, 500) + silence(200) +
             tone(440, 500) + silence(200))
    write_wav(os.path.join(base, "fault.wav"), fault)

    print("generated:", os.path.join(base, "done.wav"))
    print("generated:", os.path.join(base, "fault.wav"))


if __name__ == "__main__":
    main()