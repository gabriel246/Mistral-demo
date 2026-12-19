#!/usr/bin/env python3
"""Synthesizes the two Direct-Sound music loops for NEBULA STRIKE.
Outputs src/gen/music.c + music.h (signed 8-bit PCM, 16384 Hz, mono)."""
import os
import numpy as np

SR = 16384
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
GEN = os.path.join(ROOT, "src", "gen")
os.makedirs(GEN, exist_ok=True)


def freq(midi):
    return 440.0 * 2.0 ** ((midi - 69) / 12.0)


def env_ad(n, attack=0.004, decay=0.06, sustain=0.55, release=0.03):
    """Simple ADSR-ish envelope for n samples."""
    e = np.ones(n, dtype=np.float32) * sustain
    a = min(n, int(attack * SR))
    d = min(n - a, int(decay * SR))
    r = min(n, int(release * SR))
    if a > 0:
        e[:a] = np.linspace(0, 1, a)
    if d > 0:
        e[a:a + d] = np.linspace(1, sustain, d)
    if r > 0:
        e[n - r:] *= np.linspace(1, 0, r)
    return e


def osc(kind, f, n, duty=0.5, phase=0.0):
    t = np.arange(n, dtype=np.float32) / SR
    ph = (t * f + phase) % 1.0
    if kind == "square":
        return np.where(ph < duty, 1.0, -1.0).astype(np.float32)
    if kind == "tri":
        return (4.0 * np.abs(ph - 0.5) - 1.0).astype(np.float32)
    if kind == "saw":
        return (2.0 * ph - 1.0).astype(np.float32)
    if kind == "sine":
        return np.sin(2 * np.pi * ph).astype(np.float32)
    raise ValueError(kind)


class Track:
    def __init__(self, bpm, bars):
        self.bpm = bpm
        self.bars = bars
        self.beat = 60.0 / bpm
        self.bar = 4 * self.beat
        self.n = int(round(bars * self.bar * SR))
        self.n += (-self.n) % 4
        self.lead = np.zeros(self.n, dtype=np.float32)
        self.bass = np.zeros(self.n, dtype=np.float32)
        self.pad = np.zeros(self.n, dtype=np.float32)
        self.drums = np.zeros(self.n, dtype=np.float32)

    def add(self, buf, start_s, dur_s, sig):
        start = int(round(start_s * SR)) % self.n
        ln = int(round(dur_s * SR))
        idx = (start + np.arange(ln)) % self.n
        np.add.at(buf, idx, sig[:ln])

    def note(self, buf, start_s, dur_s, midi, kind="square", duty=0.25, vol=0.3,
             attack=0.004, decay=0.05, sustain=0.5, release=0.02):
        ln = max(8, int(round(dur_s * SR)))
        sig = osc(kind, freq(midi), ln, duty) * env_ad(ln, attack, decay, sustain, release) * vol
        self.add(buf, start_s, dur_s, sig)

    def kick(self, start_s, vol=0.9):
        ln = int(0.11 * SR)
        t = np.arange(ln, dtype=np.float32) / SR
        f = 140.0 * np.exp(-t * 28.0) + 45.0
        ph = np.cumsum(f) / SR
        sig = np.sin(2 * np.pi * ph) * np.exp(-t * 24.0) * vol
        self.add(self.drums, start_s, ln / SR, sig.astype(np.float32))

    def snare(self, start_s, vol=0.5):
        ln = int(0.12 * SR)
        t = np.arange(ln, dtype=np.float32) / SR
        rng = np.random.default_rng(int(start_s * 1000) + 7)
        noise = rng.standard_normal(ln).astype(np.float32)
        noise = np.concatenate(([0], np.diff(noise))).astype(np.float32)
        sig = (noise * 0.6 + np.sin(2 * np.pi * 190 * t) * 0.4) * np.exp(-t * 32.0) * vol
        self.add(self.drums, start_s, ln / SR, sig.astype(np.float32))

    def hat(self, start_s, vol=0.18, open_=False):
        ln = int((0.09 if open_ else 0.028) * SR)
        t = np.arange(ln, dtype=np.float32) / SR
        rng = np.random.default_rng(int(start_s * 1000) + 13)
        noise = rng.standard_normal(ln).astype(np.float32)
        noise = np.concatenate(([0], np.diff(noise))).astype(np.float32)
        sig = noise * np.exp(-t * (30.0 if open_ else 90.0)) * vol
        self.add(self.drums, start_s, ln / SR, sig.astype(np.float32))

    def echo(self, delay_s, feedback=0.32):
        d = int(delay_s * SR)
        out = self.lead.copy()
        out += feedback * np.roll(self.lead, d)
        out += feedback * 0.5 * np.roll(self.lead, 2 * d)
        self.lead = out

    def mix(self, lead=0.5, bass=0.55, pad=0.16, drums=0.5):
        mix = self.lead * lead + self.bass * bass + self.pad * pad + self.drums * drums
        mix = np.tanh(mix * 1.2)
        peak = np.max(np.abs(mix))
        if peak > 0:
            mix = mix / peak * 0.82
        return (mix * 127).astype(np.int16).astype(np.int8)


CHORDS = {
    "Am": [57, 60, 64], "F": [53, 57, 60], "C": [48, 52, 55], "G": [55, 59, 62],
    "E": [52, 56, 59], "Dm": [50, 53, 57], "Bb": [46, 50, 53], "A": [45, 49, 52],
}


def build_stage():
    t = Track(138, 8)
    prog = ["Am", "F", "C", "G", "Am", "F", "G", "E"]
    for bar, chord in enumerate(prog):
        tones = CHORDS[chord]
        t0 = bar * t.bar
        root = tones[0] - 12
        # bass: driving 8ths with octave jumps
        pattern = [0, 0, 12, 0, 0, 12, 0, 7]
        for i, off in enumerate(pattern):
            t.note(t.bass, t0 + i * t.beat / 2, t.beat / 2 * 0.9, root + off,
                   kind="tri", vol=0.5, sustain=0.7, release=0.015)
        # lead arpeggio 16ths
        arp = [tones[0] + 12, tones[1] + 12, tones[2] + 12, tones[0] + 24,
               tones[2] + 12, tones[1] + 12, tones[2] + 12, tones[1] + 24]
        for i in range(16):
            m = arp[i % len(arp)]
            if bar >= 4 and i % 4 == 3:
                m += 12
            t.note(t.lead, t0 + i * t.beat / 4, t.beat / 4 * 0.85, m,
                   kind="square", duty=0.25, vol=0.20, sustain=0.35, release=0.012)
        # pad
        for m in tones:
            t.note(t.pad, t0, t.bar * 0.98, m, kind="tri", vol=0.16,
                   attack=0.08, decay=0.2, sustain=0.8, release=0.1)
        # drums
        for beat in range(4):
            if beat in (0, 2):
                t.kick(t0 + beat * t.beat)
            if beat in (1, 3):
                t.snare(t0 + beat * t.beat)
            t.hat(t0 + beat * t.beat, open_=(beat == 3))
            t.hat(t0 + beat * t.beat + t.beat / 2)
        if bar % 2 == 1:
            t.kick(t0 + 3.5 * t.beat, vol=0.6)
    t.echo(t.beat * 0.75)
    return t.mix()


def build_boss():
    t = Track(152, 4)
    prog = ["Dm", "Dm", "Bb", "A"]
    for bar, chord in enumerate(prog):
        tones = CHORDS[chord]
        t0 = bar * t.bar
        root = tones[0] - 12
        for i in range(16):
            off = 0 if i % 4 != 3 else 12
            t.note(t.bass, t0 + i * t.beat / 4, t.beat / 4 * 0.8, root + off,
                   kind="saw", vol=0.34, sustain=0.6, release=0.01)
        arp = [tones[0] + 24, tones[1] + 24, tones[2] + 24, tones[1] + 36]
        for i in range(16):
            t.note(t.lead, t0 + i * t.beat / 4, t.beat / 4 * 0.7, arp[i % 4],
                   kind="square", duty=0.125, vol=0.17, sustain=0.3, release=0.01)
        for m in tones:
            t.note(t.pad, t0, t.bar * 0.98, m - 12, kind="tri", vol=0.18,
                   attack=0.05, decay=0.2, sustain=0.85, release=0.08)
        for beat in range(4):
            t.kick(t0 + beat * t.beat, vol=0.85)
            if beat in (1, 3):
                t.snare(t0 + beat * t.beat, vol=0.55)
            t.hat(t0 + beat * t.beat + t.beat / 2, vol=0.14)
        t.kick(t0 + 2.5 * t.beat, vol=0.5)
        t.kick(t0 + 3.75 * t.beat, vol=0.5)
    t.echo(t.beat * 0.5, feedback=0.25)
    return t.mix(lead=0.55, bass=0.6, pad=0.15, drums=0.55)


def emit(name, data, c_file, h_file, first=False):
    mode = "w" if first else "a"
    with open(c_file, mode) as c:
        if first:
            c.write('#include "music.h"\n\n')
        c.write(f"const s8 {name}[] = {{\n")
        for i in range(0, len(data), 16):
            c.write("    " + ",".join(str(int(v)) for v in data[i:i + 16]) + ",\n")
        c.write("};\n\n")
    with open(h_file, mode) as h:
        if first:
            h.write("#ifndef GEN_MUSIC_H\n#define GEN_MUSIC_H\n\n#include \"../gba.h\"\n\n")
        h.write(f"extern const s8 {name}[];\n#define {name.upper()}_LEN {len(data)}\n\n")
    print(f"{name}: {len(data)} bytes ({len(data) / SR:.2f}s)")


stage = build_stage()
boss = build_boss()
c_path = os.path.join(GEN, "music.c")
h_path = os.path.join(GEN, "music.h")
emit("music_stage", stage, c_path, h_path, first=True)
emit("music_boss", boss, c_path, h_path)
with open(h_path, "a") as h:
    h.write("#endif\n")
