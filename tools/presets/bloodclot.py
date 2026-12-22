# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Cam Durnsford (BLOODCLOT)
"""BLOODCLOT's presets (the SMK-37 build of the branch with app/bloodclot.c; other builds leave the file out): the horn
section, the trio and the shouts on the sampler (tools/prep_bloodclot.py), the sirens on the mono synth: a square wave
whose pitch the LFO swings, as a dub siren box does. HORN, VOX and SIRN start with the first of each."""
import gen_samples
from lib import P, smp

if gen_samples.DUB:
    # ---- HORN: a stab as played (its own decay), a minor chord on the key; then the major one, a line, a fall
    P("horn stab", "stab", "sample", knobs=dict(sample=smp("horns min"), start=0, length=127, mode=0), volume=112,
      amp=(0, 127, 127, 54), filter=("lp12", 116, 0, 64, 64), sends=(20, 24), genres=("reggae", "dub"))
    P("horns maj", "stab", "sample", knobs=dict(sample=smp("horns maj"), start=0, length=127, mode=0), volume=112,
      amp=(0, 127, 127, 54), filter=("lp12", 116, 0, 64, 64), sends=(20, 24), genres=("reggae", "dub"))
    P("horn line", "brass", "sample", knobs=dict(sample=smp("horns"), start=0, length=127, mode=1), volume=100,
      amp=(6, 90, 112, 54), filter=("lp12", 110, 0, 64, 64), sends=(16, 24), genres=("reggae", "ska"))
    P("horn fall", "stab", "sample", knobs=dict(sample=smp("horn fall"), start=0, length=127, mode=0), volume=116,
      amp=(0, 127, 127, 54), filter=("lp12", 116, 0, 64, 64), sends=(30, 24), genres=("reggae", "ska"))
    # ---- VOX: the trio (an octave down: the middle keys then sing about where the singer did), the shouts, the words
    P("aah min", "voice", "sample", knobs=dict(sample=smp("aah min"), start=0, length=127, mode=1), volume=108,
      amp=(12, 90, 116, 72), filter=("lp12", 108, 0, 64, 64), sends=(30, 40), octave=-1, genres=("reggae", "dub"))
    P("aah maj", "voice", "sample", knobs=dict(sample=smp("aah maj"), start=0, length=127, mode=1), volume=108,
      amp=(12, 90, 116, 72), filter=("lp12", 108, 0, 64, 64), sends=(30, 40), octave=-1, genres=("reggae", "dub"))
    for word in ("hey", "prekeh"):
        P(word, "voice", "sample", knobs=dict(sample=smp(word), start=0, length=127, mode=0), volume=112,
          amp=(0, 127, 127, 54), filter=("lp12", 116, 0, 64, 64), sends=(40, 24), genres=("dub",))
    # ---- SIRN: two tones; a slow wail; a whoop going up; a laser coming down
    for name, speed, swing, shape in (("siren", 71, 5, 0), ("siren wail", 44, 9, 1), ("siren whoop", 74, 12, 2),
                                      ("siren laser", 92, 12, 3)):
        P(name, "fx", "mono", knobs=dict(saw=0, pulse=127, width=0, sub=0), mode="mono", glide=0, volume=84,
          amp=(0, 64, 127, 50), filter=("lp24", 96, 20, 64, 64), sends=(80, 30),
          lfo=("wave", speed, 64 + round(63 * swing / 12), "voice", 1, shape), x=(0, 0, 0, 0), genres=("dub",))
    # ---- a reed over the riddim: a narrow pulse, a little breath, a vibrato that comes in late
    P("far east", "lead", "mono", knobs=dict(saw=24, pulse=127, width=74, sub=0), mode="legato", glide=4, volume=90,
      amp=(12, 80, 114, 44), filter=("lp24", 74, 16, 68, 72), sends=(44, 30), lfo=("wobble", 90, 74, 64, 26, 0),
      x=(0, 6, 0, 12), genres=("reggae", "dub"))
