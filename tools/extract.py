# SPDX-License-Identifier: AGPL-3.0-only
"""Re-cut the field library with FFmpeg, NumPy and SciPy. Optional for builds."""
import csv
import subprocess
import wave
from pathlib import Path

import numpy as np
from scipy import signal

cache = Path("build/field")
cache.mkdir(parents=True, exist_ok=True)
for i, row in enumerate(csv.DictReader(open("assets/field.csv"))):
    url = row["url"]
    path = cache / url.split("/")[-1]
    if not path.exists():
        subprocess.run(["curl", "-fSL", "--remove-on-error", url, "-o", path], check=True)
    rate = int(row["hz"])
    count = round(rate * float(row["duration"]))
    overlap = 0 if i < 30 else rate
    # Decode from the beginning so variable-rate MP3 seek tables cannot shift a cut.
    cmd = ["ffmpeg", "-v", "error", "-i", path, "-ss", row["start"], "-t",
           str(float(row["duration"]) + 1.1), "-ac", "1", "-ar", str(rate), "-f", "f32le", "-"]
    x = np.frombuffer(subprocess.check_output(cmd), "<f4")[:count + overlap]
    assert len(x) == count + overlap
    sos = signal.butter(4, int(row["low_cut"]), btype="highpass", fs=rate, output="sos")
    x = signal.sosfilt(sos, x)
    if row["name"] == "Market":
        # Four different moments heard together turn foreground speech into crowd murmur.
        crowd = x / np.std(x)
        for second in (4, 58, 83):
            cmd[cmd.index("-ss") + 1] = str(second)
            layer = np.frombuffer(subprocess.check_output(cmd), "<f4")[:len(x)]
            layer = signal.sosfilt(sos, layer)
            crowd += layer / np.std(layer)
        x = crowd
    if overlap:
        # The outgoing tail meets the start in the interior of the loop.
        a = np.linspace(0, np.pi / 2, overlap)
        x[:overlap] = x[:overlap] * np.sin(a) + x[count:] * np.cos(a)
        x = x[:count]
    else:
        x[:rate // 50] *= np.linspace(0, 1, rate // 50)
        x[-(rate // 8):] *= np.linspace(1, 0, rate // 8)**2
    # Gentle peak compression keeps isolated knocks audible on small speakers.
    rms = np.sqrt(np.mean(x*x))
    y = np.tanh(x / (max(rms * 4, np.max(abs(x)) * .50)))
    y *= (0.61 if rate > 15000 else .80) / np.max(abs(y))
    with wave.open(f"assets/{i+1:02}.wav", "wb") as wav:
        wav.setparams((1, 2, rate, count, "NONE", "PCM"))
        wav.writeframes(np.rint(32767 * y).astype("<i2").tobytes())
    print(row["name"], rate, round(20 * np.log10(np.std(y)), 1))
