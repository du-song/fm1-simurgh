# SPDX-License-Identifier: AGPL-3.0-only
"""Pack the mono WAVs as continuous IMA ADPCM streams, low nibble first."""
import csv
import math
import struct
import wave
from pathlib import Path

steps = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,
         60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,
         337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,
         1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,
         5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,
         16818,18500,20350,22385,24623,27086,29794,32767]
bump = [-1,-1,-1,-1,2,4,6,8]


# Millisecond positions chosen from spectrograms, in the gaps between calls.
cuts = [1490,1190,920,980,780,825,600,0,600,0,930,965,0,0,0,
        1300,710,0,0,0,0,0,770,980,0,0,1700,0,0,0]


def encode(samples, cut):
    pred, index = samples[0], 48
    low = 0
    for n, x in enumerate(samples):
        if n == cut:
            assert n <= 65535
            cues.append(f"{{{n},{pred},{index}}}")
        step = steps[index]
        err = abs(x - pred)
        code = 8 if x < pred else 0
        diff = step >> 3
        for bit in (4, 2, 1):
            if err >= step:
                code |= bit
                diff += step
                err -= step
            step >>= 1
        pred = max(-32768, min(32767, pred + (-diff if code & 8 else diff)))
        index = max(0, min(88, index + bump[code & 7]))
        if n & 1:
            yield low | (code << 4)
        else:
            low = code
    if len(samples) & 1:
        yield low


def table(f, kind, name, values):
    print(f"static const {kind} {name}[] = {{", file=f)
    for i in range(0, len(values), 32):
        print(",".join(map(str, values[i:i+32])) + ",", file=f)
    print("};", file=f)


def call_range(samples, rate):
    """Calibrate the display for each recording's noise floor and loud notes."""
    width = rate // 100
    levels = sorted(sum(map(abs, samples[i:i+width])) // width
                    for i in range(0, len(samples)-width+1, width))
    quiet, loud = levels[len(levels)//10], levels[len(levels)*98//100]
    # The display reads mean absolute levels in units of 128. Allow for
    # the smoothing of short peaks when mapping to six beak positions.
    gate = loud // 14 + min(quiet, loud // 8)
    return gate // 128, max(1, round((loud-gate) / (6*128)))


with open("build/bank.h", "w") as out:
    table(out, "int16_t", "steps", steps)
    table(out, "int8_t", "bump", bump)
    table(out, "int16_t", "quarter_sine", [round(32767 * math.sin(i * math.pi/512)) for i in range(257)])
    table(out, "uint32_t", "pitch", [round(2**32 * 440 * 2**((n-69)/12) / 44100) for n in range(98)])
    bank = bytearray()
    entries = []
    cues = []
    ranges = []
    for i, row in enumerate(csv.DictReader(Path("assets/field.csv").open())):
        with wave.open(f"assets/{i+1:02}.wav") as wav:
            n, rate = wav.getnframes(), wav.getframerate()
            assert (wav.getnchannels(), wav.getsampwidth(), rate) == (1, 2, int(row["hz"]))
            assert n == round(rate * float(row["duration"]))
            samples = struct.unpack(f"<{n}h", wav.readframes(n))
        if i < 30:
            gate, step = call_range(samples, rate)
            ranges.append(f"{{{gate},{step}}}")
        stride = round(rate*65536/44100)
        assert 0 < stride <= 65535
        entries.append(f'{{"{row["name"].upper()}", {len(bank)}, {n}, {stride}, {samples[0]}}}')
        bank.extend(encode(samples, rate * cuts[i] // 1000 if i < 30 else -1))
    assert len(entries) == 34
    print("static const Clip clips[] = {\n" + ",\n".join(entries) + "\n};", file=out)
    assert len(cues) == 30
    print("typedef struct { uint16_t pos; int16_t value; uint8_t index; } Cue;", file=out)
    print("static const Cue cues[] = {" + ",".join(cues) + "};", file=out)
    print("static const struct { uint8_t gate, step; } call_ranges[] = {"
          + ",".join(ranges) + "};", file=out)
    table(out, "uint8_t", "bank", bank)
    print(f"{len(bank)} bytes of field recordings")
