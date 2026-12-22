#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Cam Durnsford (BLOODCLOT)
"""BLOODCLOT's own samples: the horn section, the harmony trio, the shouts and the hand drums, made from openly licensed
recordings (app/samples/bloodclot/ATTRIBUTION.txt says which file each came from, by whom and under what licence).

A horn stab here is a section playing together: a trumpet, a tenor saxophone and trombones, each note from the nearest
recording, brought to pitch, their starts lined up, a little tape on the sum. The trio is one singer three times, a
chord of three notes. The hand drums are Ghanaian bobobo drums (cousins of the Akan drums behind burru and Nyabinghi) and
an orchestra's bass drum, standing in for the thunder, the funde and the repeater.

Run once, by hand; the results (app/samples/bloodclot/*.wav, mono, 16 bits) are committed. It needs numpy, scipy and
soundfile, and fetches each recording (at the commit named below) into CACHE the first time:

  tools/prep_bloodclot.py CACHE [--no-words]      (without the spoken word)
"""
import struct
import sys
import time
import urllib.parse
import urllib.request
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy import signal

DST = Path(__file__).resolve().parents[1] / "app" / "samples" / "bloodclot"
CC0 = "CC0 1.0 Universal (public domain dedication)"
BYSA = "CC BY-SA 4.0"
# a source: its repository at a commit (or Wikimedia Commons' own address), its name, its licence
SRC = {
    "vsco": ("sgossner/VSCO-2-CE", "440300901dfe9275fd84e0b7763af1f8443ae62e",
             "VSCO 2 Community Edition by Versilian Studios (Sam Gossner, Simon Dalzell)", CC0),
    "vcsl": ("sgossner/VCSL", "c1ea7bcc3c7309650ab0da9d15c9cd1fbc4a4c7e",
             "Versilian Community Sample Library by Versilian Studios", CC0),
    "gogo": ("sfzinstruments/karoryfer.gogodze-phu-vol-i", "7452f62060cd3a468c78bc361d96a4dfb30879c9",
             "Gogodze Phu Vol I by Karoryfer Lecolds: bobobo drums from Ghana", CC0),
    "voice": ("sfzinstruments/legato_vocal_tutorial", "fac6461ee4c7f498b23246eced644616fa58d2ec",
              "Hadzi-Fia's a vowel by Karoryfer Samples", CC0),
    "orks": ("sfzinstruments/karoryfer.272-merry-orks", "a437e2c02014e02710a104a6692193eab8672d0a",
             "272 Merry Orks by Karoryfer Lecolds", CC0),
    "patwa": (None, None, "Wikimedia Commons, by Dentonius (own work)", BYSA),
}
COMMONS = {"Jam-prekeh.oga": "https://upload.wikimedia.org/wikipedia/commons/5/5a/Jam-prekeh.oga"}
CACHE = Path(".")
USED = []                                             # (the files the sample being made read: its credit)


def fetch(lib, path):
    dst = CACHE / lib / path
    USED.append((lib, path))
    if dst.exists() and dst.stat().st_size > 1000:
        return dst
    repo, commit, _, _ = SRC[lib]
    url = COMMONS[path] if repo is None else f"https://raw.githubusercontent.com/{repo}/{commit}/{urllib.parse.quote(path)}"
    dst.parent.mkdir(parents=True, exist_ok=True)
    req = urllib.request.Request(url, headers={"User-Agent": "fm1-loom prep_bloodclot (github.com/durutti320/fm1-loom)"})
    for t in range(4):
        try:
            dst.write_bytes(urllib.request.urlopen(req, timeout=90).read())
            return dst
        except OSError as e:
            err = e
            time.sleep(5 + 25 * t)
    sys.exit(f"{url}: {err}")


def load(lib, path):
    x, sr = sf.read(fetch(lib, path), always_2d=True)
    x = x.mean(1)
    return x - np.mean(x), sr


def onset(x, sr, level=0.06, pre=0.002):
    """from just before it starts: where it first passes level of its peak (in the first second)"""
    n = min(len(x), sr)
    i = int(np.argmax(np.abs(x[:n]) > level * np.abs(x).max()))
    return x[max(0, i - int(pre * sr)):]


def f0(x, sr, near, at=(0.06, 0.26)):
    """the pitch about `near` Hz of the piece at[0] .. at[1] s in: the autocorrelation's peak within a tone of it"""
    y = x[int(at[0] * sr):int(at[1] * sr)]
    y = y * np.hanning(len(y))
    n = 1 << int(np.ceil(np.log2(len(y) * 8)))
    r = np.fft.irfft(np.abs(np.fft.rfft(y, n)) ** 2)
    lo, hi = int(sr / (near * 1.13)), int(sr / (near / 1.13)) + 2
    k = lo + int(np.argmax(r[lo:hi]))
    d = (r[k - 1] - r[k + 1]) / (2 * (r[k - 1] - 2 * r[k] + r[k + 1]))
    return sr / (k + d)


def hz(note):
    return 440.0 * 2 ** ((note - 69) / 12)


def shift(x, sr, ratio, rate):
    """x played ratio times faster (its pitch times that), at rate"""
    pad = int(0.05 * sr)
    y = np.concatenate([np.zeros(pad), x, np.zeros(pad)])
    n = int(round(len(y) * rate / (sr * ratio)))
    return signal.resample(y, n)[int(pad * rate / (sr * ratio)):]


def bands(x, sr, lo=None, hi=None, order=2):
    if lo:
        x = signal.sosfilt(signal.butter(order, lo, "high", fs=sr, output="sos"), x)
    if hi and hi < sr * 0.49:
        x = signal.sosfilt(signal.butter(order, hi, "low", fs=sr, output="sos"), x)
    return x


def rms(x, sr, a=0.0, b=0.25):
    y = x[int(a * sr):int(b * sr)]
    return float(np.sqrt(np.mean(y * y)) + 1e-12)


def tape(x, drive):
    """a soft saturation: drive 1 hardly, 3 plainly (its peak kept)"""
    p = np.abs(x).max()
    return np.tanh(x / p * drive) / np.tanh(drive) * p


def cut(x, sr, length, fade):
    n = min(len(x), int(length * sr))
    nf = min(n, int(fade * sr))
    y = x[:n].copy()
    y[n - nf:] *= 0.5 + 0.5 * np.cos(np.linspace(0, np.pi, nf))
    y[:int(0.0015 * sr)] *= np.linspace(0, 1, int(0.0015 * sr))
    return y


def loop(x, sr, a, b, fade=0.06):
    """x cut at the loop's end, its last `fade` s crossfaded into what comes before the loop's start: the sampler plays
    from start to end round and round. The start is looked for in a = (from, to) s, the end in b = (from, to) s: where
    the waves before both agree best"""
    n = int(fade * sr)
    lo, hi = int(b[0] * sr) - n, int(b[1] * sr)
    seg = x[lo:hi]
    e = np.sqrt(np.convolve(seg * seg, np.ones(n), "valid")) + 1e-12
    best = (-2.0, 0, 0)
    for na in range(int(a[0] * sr), int(a[1] * sr), max(1, sr // 1000)):
        ref = x[na - n:na]
        r = signal.fftconvolve(seg, ref[::-1], "valid") / (e * np.linalg.norm(ref))
        k = int(np.argmax(r))
        if r[k] > best[0]:
            best = (float(r[k]), na, lo + k + n)
    r, na, nb = best
    w = np.linspace(0, np.pi / 2, n)
    up, dn = np.sin(w), np.cos(w)
    y = x[:nb].copy()
    y[nb - n:] = (x[na - n:na] * up + x[nb - n:nb] * dn) / np.sqrt(1 + 2 * up * dn * max(r, 0.0))
    return y, (na, nb - 1), r                         # (the last sample played: gen_samples.py adds one)


# ---- the horns: each player's note from the nearest recording
def tpt(n):
    stac = {67: "G3", 70: "A#3", 74: "D4", 77: "F4", 81: "A4", 84: "C5"}
    k = min(stac, key=lambda s: abs(s - n))
    return "vsco", f"Brass/Trumpet/stac/Sum_SHTrumpet_stac_{stac[k]}_v3_rr1.wav", k


def tpt_long(n):
    sus = {70: "A#3", 74: "D4", 77: "F4", 81: "A4"}
    k = min(sus, key=lambda s: abs(s - n))
    return "vsco", f"Brass/Trumpet/sus/Sum_SHTrumpet_sus_{sus[k]}_v3_rr1.wav", k


def tbn(n):
    stac = {46: "A#1", 53: "F2", 58: "A#2", 62: "D3", 65: "F3"}
    k = min(stac, key=lambda s: abs(s - n))
    return "vsco", f"Brass/Tenor Trombone/stac/tenortbn_stac_{stac[k]}_v4_rr1.wav", k


def tbn_long(n):
    sus = {50: "D2", 53: "F2", 60: "C3", 61: "C#3", 63: "D#3", 65: "F3"}
    k = min(sus, key=lambda s: abs(s - n))
    return "vsco", f"Brass/Tenor Trombone/sus/tenortbn_sus_{sus[k]}_v3_1.wav", k


SAX = "Aerophones/Reed Aerophones/Tenor Saxophone"


def sax(n):
    stac = {57: "A2_vl2_rr4", 60: "C3_vl2_rr4", 62: "D3_vl2_rr5", 64: "E3_vl2_rr3", 70: "A#3_vl2_rr4", 72: "C4_vl2_rr3"}
    k = min(stac, key=lambda s: abs(s - n))
    return "vcsl", f"{SAX}/Staccato/BrettTenor_Staccato_Main_{stac[k]}.wav", k


def sax_long(n):
    sus = {58: "A#2", 60: "C3", 64: "E3", 70: "A#3"}
    k = min(sus, key=lambda s: abs(s - n))
    return "vcsl", f"{SAX}/Non-Vibrato/BrettTenor_NV_Main_{sus[k]}_vl3_rr1.wav", k


def section(players, rate, seconds, late=()):
    """the players together: (who, note, dB), each at the same loudness before its dB, `late` ms behind the first"""
    out = np.zeros(int(rate * (seconds + 0.2)))
    for i, (who, note, db) in enumerate(players):
        lib, path, k = who(note)
        x, sr = load(lib, path)
        x = onset(x, sr)[:int(sr * (seconds * 1.4 + 0.5))]
        p = f0(x, sr, hz(k), (0.05, 0.22) if "tac" in path else (0.3, 0.8))
        y = shift(x, sr, hz(note) / p, rate)
        y = y / rms(y, rate) * 10 ** (db / 20)
        d = int((late[i] if i < len(late) else 0) * rate / 1000)
        n = min(len(y), len(out) - d)
        out[d:d + n] += y[:n]
    return out


def horns(third=None, rate=16000):
    """a stab: the chord on C (third: 3 minor, 4 major) over four horns, the trombone low under it"""
    x = section([(tbn, 60, 0), (sax, 60 + third, 0.5), (tpt, 67, -1.5), (tpt, 72, -4), (tbn, 48, -5)], rate, 0.55,
                (0, 3, 1, 4, 2))
    x = tape(bands(x, rate, 110), 1.6)
    return cut(x, rate, 0.46, 0.16), None, 60


def line(rate=16000):
    """the section on one note: the tenor and a trombone, the trumpet an octave up; it holds (a loop)"""
    x = section([(tbn_long, 60, 0), (sax_long, 60, 1), (tpt_long, 72, -3)], rate, 2.2, (0, 4, 2))
    x = tape(bands(x, rate, 110), 1.5)
    x, lp, r = loop(x, rate, (0.30, 0.52), (0.74, 1.00))
    x[:int(0.0015 * rate)] *= np.linspace(0, 1, int(0.0015 * rate))
    print(f"    the line's loop: its ends agree {r:.3f}")
    return x, lp, 60


def fall(rate=16000):
    """a trombone falling off a note"""
    x, sr = load("vsco", "Brass/OldTrombone/Fall/Trombone_Fall_A#2_1.wav")
    x = onset(x, sr)
    p = f0(x, sr, hz(58), (0.03, 0.16))
    x = tape(bands(shift(x, sr, hz(60) / p, rate), rate, 100), 1.6)
    return cut(x, rate, 0.62, 0.2), None, 60


# ---- the voices
def trio(third, rate=16000):
    """three voices, aah: a chord on E3 (third: 3 minor, 4 major), each a little apart; it holds (a loop)"""
    notes = {52: "e4", 55: "g4", 56: "ab4", 59: "bb4"}
    out = np.zeros(int(rate * 2.6))
    for i, (n, db, cents, late) in enumerate([(52, 0, -5, 0), (52 + third, -0.5, 6, 9), (59, -1, -2, 5)]):
        x, sr = load("voice", f"Samples/vowel_sustain/a/vowel_a_{notes[n]}.wav")
        x = onset(x, sr, 0.05)[:3 * sr]
        k = 58 if n == 59 else n
        p = f0(x, sr, hz(k), (0.5, 1.2))
        y = shift(x, sr, hz(n + cents / 100) / p, rate)
        y = y / rms(y, rate, 0.1, 0.6) * 10 ** (db / 20)
        d = int(late * rate / 1000)
        m = min(len(y), len(out) - d)
        out[d:d + m] += y[:m]
    x = tape(bands(out, rate, 130, 5500), 1.3)
    x, lp, r = loop(x, rate, (0.22, 0.46), (0.66, 0.95), 0.08)
    x[:int(0.012 * rate)] *= np.linspace(0, 1, int(0.012 * rate))
    print(f"    the trio's loop: its ends agree {r:.3f}")
    return x, lp, 52


def squash(x, sr, amount, floor=-34):
    """its quieter parts brought up: by `amount` of their distance under the loudest (nothing under `floor` dB)"""
    w = int(0.012 * sr)
    e = np.sqrt(np.convolve(x * x, np.hanning(2 * w) / np.hanning(2 * w).sum(), "same"))
    g = np.maximum(e / e.max(), 10 ** (floor / 20)) ** -amount
    return x * signal.sosfiltfilt(signal.butter(1, 18, "low", fs=sr, output="sos"), g)


def word(name, a, b, rate=16000, lo=170, hi=6000, gain=1.6):
    x, sr = load("patwa", name)
    x = squash(x[int(a * sr):int(b * sr)], sr, 0.55)
    x = tape(bands(shift(x, sr, 1.0, rate), rate, lo, hi), gain)
    return cut(x, rate, len(x) / rate, 0.04), None, 60


def shout(path, semis, length, rate=11025):
    """a shout through a sound system's horn: a band of it, pushed"""
    x, sr = load("orks", path)
    x = onset(x, sr, 0.10)
    x = shift(x, sr, 2 ** (semis / 12), rate)
    x = tape(bands(x, rate, 260, 3400), 3.0)
    return cut(x, rate, length, 0.10), None, 60


# ---- the hand drums
def drum(lib, path, semis, length, fade, rate, lo=None, hi=None, drive=1.0):
    x, sr = load(lib, path)
    x = shift(onset(x, sr), sr, 2 ** (semis / 12), rate)
    x = bands(x, rate, lo, hi)
    if drive > 1.0:
        x = tape(x, drive)
    return cut(x, rate, length, fade), None, 60


def thunder(length, fade, rate=11025):
    """the bass drum: the orchestra's for its depth, the bobobo bass drum's skin on top"""
    x, sr = load("vcsl", "Membranophones/Struck Membranophones/Bass Drum 1/BDrumNew_hit_v5_rr1_Sum.wav")
    y, sy = load("gogo", "Samples/bobobo/bobobo_bass_vl4_rr1.wav")
    x = shift(onset(x, sr), sr, 0.80, rate)[:int(rate * 1.4)]
    y = shift(onset(y, sy), sy, 0.72, rate)[:int(rate * 1.4)]
    n = max(len(x), len(y))
    s = np.zeros(n)
    s[:len(x)] += x / np.abs(x).max()
    s[:len(y)] += 0.7 * y / np.abs(y).max()
    return cut(tape(bands(s, rate, 32, 3500), 1.8), rate, length, fade), None, 60


BOB = "Samples/bobobo/bobobo_"
# name on the screen, file, what makes it, the rate it keeps
MAKE = [
    ("horns", "horns", line, 16000),
    ("horns min", "horns_min", lambda: horns(3), 16000),
    ("horns maj", "horns_maj", lambda: horns(4), 16000),
    ("horn fall", "horn_fall", fall, 16000),
    ("aah min", "aah_min", lambda: trio(3), 16000),
    ("aah maj", "aah_maj", lambda: trio(4), 16000),
    ("prekeh", "prekeh", lambda: word("Jam-prekeh.oga", *WORDS["prekeh"]), 16000),
    ("hey", "hey", lambda: shout("samples/misc/hey_rr3.wav", -2, 0.46), 11025),
    ("thunder", "thunder", lambda: thunder(0.62, 0.30), 11025),
    ("thunder dmp", "thunder_dmp", lambda: thunder(0.17, 0.09), 11025),
    ("funde", "funde", lambda: drum("gogo", BOB + "tenor_l_vl4_rr1.wav", -4, 0.30, 0.12, 16000, 70), 16000),
    ("funde dmp", "funde_dmp", lambda: drum("gogo", BOB + "tenor_l2_vl4_rr1.wav", -4, 0.16, 0.07, 16000, 70), 16000),
    ("repeater", "repeater", lambda: drum("gogo", BOB + "treble_s_vl4_rr1.wav", 3, 0.26, 0.12, 16000, 90), 16000),
    ("rep slap", "rep_slap", lambda: drum("gogo", BOB + "tenor_s2_vl4_rr1.wav", 4, 0.15, 0.07, 22050, 150), 22050),
    ("vibraslap", "vibraslap", lambda: drum(
        "vcsl", "Idiophones/Struck Idiophones/Vibraslap/Legacy/vibraslap_rr4.wav", 0, 0.62, 0.40, 16000, 500), 16000),
]
WORDS = {"prekeh": (0.0, 9.0)}   # each word's place in its recording, s (found by words())


def write(path, s, rate, lp, root):
    """a mono WAV with its root and its loop (a 'smpl' chunk, as tools/prep_recordings.py's)"""
    b = s.tobytes()
    chunks = b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16)
    if lp:
        smpl = struct.pack("<9I", 0, 0, 0, root, 0, 0, 0, 1, 0) + struct.pack("<6I", 0, 0, lp[0], lp[1], 0, 0)
        chunks += b"smpl" + struct.pack("<I", len(smpl)) + smpl
    chunks += b"data" + struct.pack("<I", len(b)) + b
    path.write_bytes(b"RIFF" + struct.pack("<I", 4 + len(chunks)) + b"WAVE" + chunks)


def words():
    """where each word sits: from 40 ms before it passes 6 % of its peak to 60 ms after it last does"""
    for w in list(WORDS):
        x, sr = load("patwa", f"Jam-{w}.oga")
        e = np.sqrt(np.convolve(x * x, np.ones(int(0.01 * sr)) / int(0.01 * sr), "same"))
        on = np.flatnonzero(e > 0.06 * e.max())
        a, b = on[0] / sr, on[-1] / sr
        gap = np.flatnonzero(np.diff(on) > 0.35 * sr)      # (said twice, or a click after: the first alone)
        if len(gap):
            b = on[gap[0]] / sr
        WORDS[w] = (max(0.0, a - 0.02), b + 0.05)
        print(f"  {w}: {WORDS[w][0]:.2f} .. {WORDS[w][1]:.2f} s of {len(x) / sr:.2f}")


def main():
    global CACHE
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    CACHE = Path(sys.argv[1])
    DST.mkdir(parents=True, exist_ok=True)
    have = [m for m in MAKE if m[1] not in WORDS or "--no-words" not in sys.argv]
    if "--no-words" not in sys.argv:
        words()
    USED.clear()
    lines = ["BLOODCLOT's samples (tools/prep_bloodclot.py makes each from the recordings named under it: mixed to mono,",
             "brought to pitch, layered where several are named, filtered, a little saturation, cut and faded).", ""]
    for lib, (repo, commit, by, lic) in SRC.items():
        lines.append(f"{by}. {lic}." + (f" https://github.com/{repo} at {commit[:12]}" if repo else
                                        " https://commons.wikimedia.org/wiki/File:Jam-prekeh.oga;"
                                        " https://creativecommons.org/licenses/by-sa/4.0/ (cut, filtered, saturated here)"))
    lines += ["", "CC0: https://creativecommons.org/publicdomain/zero/1.0/", ""]
    total = 0
    for name, fn, make, rate in have:
        USED.clear()
        x, lp, root = make()
        x = x / np.abs(x).max() * 0.97
        s = np.round(x * 32767).astype("<i2")
        write(DST / f"{fn}.wav", s, rate, lp, root)
        b = len(s) // 2 + (len(s) + 127) // 128 * 4
        total += b
        print(f"  {name:12s} {len(s) / rate:5.2f} s at {rate}  {b / 1024:5.1f} KB  root {root}  loop {lp}")
        lines.append(f"{fn}.wav  \"{name}\"  root {root}" + (f"  loop {lp[0]} {lp[1]}" if lp else ""))
        for lib, path in dict.fromkeys(USED):
            lines.append(f"    {lib}: {path}  [{SRC[lib][3].split(' (')[0]}]")
    (DST / "ATTRIBUTION.txt").write_text("\n".join(lines) + "\n")
    print(f"{len(have)} samples, {total / 1024:.1f} KB as the firmware keeps them")


if __name__ == "__main__":
    main()
