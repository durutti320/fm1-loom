#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Every built-in sound of a track's engine, rendered in the simulator and measured: is it audible, does it last.

  BOARD=smk37 ./build.sh --host
  tools/preset_audit.py app/build/host/spider-smk37_host 2,3,4,5,6 [KEY] [HOLD_MS]

One line a sound (K4's list on that track, the key held HOLD_MS, 250 by default): the peak, the loudest 10 ms, the
A-weighted level of its first 400 ms (how loud it is to an ear: compare sounds of one kind), and how long it stays
within 20 dB of its loudest. SHORT: 60 ms or less, a click unless it is meant as one. (22 Dec 2026: four chords were:
a decay of 62 with no sustain is down 20 dB in 30 ms.) A pad needs a longer key: HOLD_MS 2500."""
import re
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

import numpy as np


def a_weighted(x, sr):
    f2 = np.fft.rfftfreq(len(x), 1 / sr) ** 2
    a = (12194**2 * f2**2) / ((f2 + 20.6**2) * np.sqrt((f2 + 107.7**2) * (f2 + 737.9**2)) * (f2 + 12194**2) + 1e-9) * 1.2589
    return 10 * np.log10((abs(np.fft.rfft(x) * a) ** 2).sum() * 2 / len(x) ** 2 + 1e-12)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    exe, key = str(Path(sys.argv[1]).resolve()), sys.argv[3] if len(sys.argv) > 3 else "C4"
    hold = int(sys.argv[4]) if len(sys.argv) > 4 else 250
    slot_ms = hold + 1150
    db = lambda v: 20 * np.log10(v + 1e-9)
    with tempfile.TemporaryDirectory() as d:
        def run(track, n):
            s = ["master 4096", "wait 300", "listen", f"turn ALGO {track - 1}", "tap EDIT", "wait 100", "wav a.wav"]
            for _ in range(n):
                s += [f"key {key} down", f"wait {hold}", f"key {key} up", f"wait {slot_ms - hold}", "turn PRESET 1", "wait 20"]
            Path(d, "a.xy").write_text("\n".join(s + ["wavstop", ""]))
            out = subprocess.run([exe, f"{d}/a.xy", d], capture_output=True, text=True).stdout
            return [m for m in re.findall(r"said!: (.*)", out) if re.match(r"\w+ \d+/\d+ ", m)]
        for track in map(int, sys.argv[2].split(",")):
            n = int(re.match(r"\w+ \d+/(\d+) ", run(track, 2)[-1])[1])
            names = run(track, n + 1)
            with wave.open(f"{d}/a.wav") as w:
                sr = w.getframerate()
                x = np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, w.getnchannels()) / 32768
            slot, k = len(x) // (n + 1), sr // 100
            print(f"T{track}: {n} sounds")
            for i in range(1, n + 1):
                s = x[i * slot:(i + 1) * slot]
                m = s.mean(1)
                e = np.sqrt((m[:len(m) // k * k].reshape(-1, k) ** 2).mean(1))
                if e.max() < 1e-5:
                    print(f"  {names[i - 1][:34]:34s} SILENT")
                    continue
                loud = np.flatnonzero(e > e.max() / 10)
                ms = int(loud[-1] - loud[0] + 1) * 10
                print(f"  {names[i - 1][:34]:34s} peak {db(abs(s).max()):6.1f}  loudest {db(e.max()):6.1f}  "
                      f"dBA {a_weighted(m[:int(.4 * sr)], sr):6.1f}  {ms:5d} ms{'  SHORT' if ms <= 60 else ''}")


if __name__ == "__main__":
    main()
