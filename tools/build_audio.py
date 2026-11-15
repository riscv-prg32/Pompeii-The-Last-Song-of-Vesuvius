#!/usr/bin/env python3
"""Compose and encode the SID-like stereo soundtrack and the sound effects of
Pompeii: The Last Song of Vesuvius.

  python3 tools/build_audio.py

Outputs (deterministic; both are committed):
  audio/audio.json   the synth instruments, for PRG32's AUD0 packer
  src/gen/music.inc  patterns, songs and effects for src/music.c

Every melody below was written for this game. No sample is used: each sound
is an oscillator of the PRG32 synth (triangle, saw, pulse or noise through a
resonant filter, with an ADSR envelope), in the manner of the 8-bit home
computer sound chips. The arrangement is derived from each song's chord chart
by fixed rules: a pumping bass, a pulse lead whose notes cycle through three
pulse widths (pulse-width modulation), an arpeggio that ping-pongs across the
stereo field, a saw pad whose notes cycle through four filter cutoffs (a slow
filter sweep), off-beat comping on the right and drums.

The score follows the action. Each part of the route has its theme (the
streets of the east, the high town, the flight from the Forum through Porta
Marina, the road down to the sea), and every voice carries a mask of the
moods it plays in (src/game.c game_mood): CALM exploration has the band
without drums, DANGER (a looter gives chase) brings the drums in, COMBAT
(a looter winds up, or a fight is locked) adds sixteenth hats and speeds the
tempo up, PERIL (low health) leaves bass, pad and a slower heartbeat kick,
and QUIET (the city plan, a conversation) hushes the band to bass, pad and
arpeggio. src/music.c applies the masks.

The pattern/order design and the chord-tone check follow tools/build_audio.py
of Azzurra's Pro Tennis Challenge (PRG32 project family, MIT).
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STEPS = 16          # one pattern: a 4/4 bar in sixteenth notes
HOLD, OFF = 0, 1
CHANNELS = 6        # music voices on channels 0..5; effects use 6 and 7

NOTE = {"C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "F": 5, "F#": 6, "Gb": 6,
        "G": 7, "G#": 8, "Ab": 8, "A": 9, "A#": 10, "Bb": 10, "B": 11}
TRI, SAW, PULSE, NOISE = 0, 1, 2, 3


def synth(wave: int, width: int, cutoff: int, resonance: int) -> int:
    """PRG32_AUDIO_SYNTH_ID: waveform, pulse width, filter cutoff and resonance."""
    return 0x8000 | (resonance << 10) | (cutoff << 6) | (width << 2) | wave


# name, wave, pulse width, cutoff, resonance, attack, decay, sustain, release.
# Envelope bytes follow the firmware law: time_ms = 1 + v * v * 2000 / 65025.
INSTRUMENTS = [
    ("bass", PULSE, 6, 8, 1, 0, 70, 110, 22),
    ("lead_a", PULSE, 3, 13, 2, 3, 80, 170, 36),
    ("lead_b", PULSE, 5, 13, 2, 3, 80, 170, 36),
    ("lead_c", PULSE, 7, 13, 2, 3, 80, 170, 36),
    ("arp", PULSE, 4, 15, 0, 0, 36, 0, 14),
    ("pad_a", SAW, 8, 4, 2, 40, 110, 160, 90),
    ("pad_b", SAW, 8, 6, 2, 40, 110, 160, 90),
    ("pad_c", SAW, 8, 8, 2, 40, 110, 160, 90),
    ("pad_d", SAW, 8, 6, 2, 40, 110, 160, 90),
    ("comp", PULSE, 10, 11, 1, 0, 42, 0, 16),
    ("kick", NOISE, 8, 2, 3, 0, 40, 0, 10),
    ("snare", NOISE, 8, 11, 0, 0, 32, 0, 12),
    ("hat", NOISE, 8, 15, 0, 0, 12, 0, 6),
    ("tibia", PULSE, 2, 11, 2, 12, 70, 200, 60),     # the reed of the tibia
    ("tibia2", PULSE, 6, 9, 1, 18, 70, 170, 60),     # its second pipe
    # Effects.
    ("sfx_chime", TRI, 8, 15, 0, 0, 62, 0, 40),
    ("sfx_whoosh", NOISE, 8, 13, 1, 4, 24, 0, 10),
    ("sfx_hit", NOISE, 8, 9, 2, 0, 22, 0, 8),
    ("sfx_stone", NOISE, 8, 4, 2, 0, 44, 0, 20),
    ("sfx_buzz", SAW, 8, 7, 2, 0, 60, 60, 16),
    ("sfx_blip", PULSE, 4, 14, 1, 0, 18, 0, 8),
    ("sfx_rumble", NOISE, 8, 1, 3, 60, 160, 150, 120),
    ("sfx_fall", TRI, 8, 15, 0, 0, 30, 120, 10),
    ("sfx_creak", SAW, 8, 5, 3, 10, 60, 80, 30),
]
INST = {row[0]: i for i, row in enumerate(INSTRUMENTS)}
assert len(INSTRUMENTS) <= 32

CHORDS = {"Am": (9, "min"), "Dm": (2, "min"), "Gm": (7, "min"), "Em": (4, "min"), "Bm": (11, "min"),
          "C": (0, "maj"), "F": (5, "maj"), "G": (7, "maj"), "D": (2, "maj"), "A": (9, "maj"),
          "Bb": (10, "maj"), "E": (4, "maj"), "B": (11, "maj"), "Eb": (3, "maj"), "Cm": (0, "min")}
TONES = {"min": (0, 3, 7), "maj": (0, 4, 7)}


def midi(token: str) -> int:
    name, octave = token[:-1], int(token[-1])
    return 12 * (octave + 1) + NOTE[name]


def melody(line: str) -> list[int]:
    """'A4:2 C5:2 -:4' into one byte per step: a note, HOLD while it lasts, OFF for a rest."""
    out: list[int] = []
    for token in line.split():
        name, _, dur = token.partition(":")
        length = int(dur or 1)
        out += ([OFF] if name == "-" else [midi(name)]) + [HOLD] * (length - 1)
    if len(out) != STEPS:
        raise SystemExit(f"pattern {line!r} has {len(out)} steps, not {STEPS}")
    return out


# ---- the score ----------------------------------------------------------------------

# "The Last Song": the title. D dorian, unhurried, under the mountain.
TITLE = {"fps": 4, "loop": True, "drums": "none",
         "chart": ["Dm", "C", "Bb", "C", "Dm", "F", "G", "A"],
         "lead": ["D5:4 F5:2 A5:2 A5:4 G5:2 F5:2", "E5:4 G5:2 C6:2 C6:4 Bb5:2 A5:2",
                  "D5:4 F5:2 Bb5:2 Bb5:4 A5:2 G5:2", "E5:6 G5:2 C5:8",
                  "A5:4 D6:4 F5:6 E5:2", "F5:4 A5:2 C6:2 A5:6 G5:2",
                  "G5:4 B5:2 D6:2 D6:4 C6:2 B5:2", "A5:8 C#6:4 E6:4"]}

# "Bread and Games": the Amphitheatre, Via dell'Abbondanza, the Baths.
STREETS = {"fps": 4, "loop": True, "drums": "danger",
           "chart": ["Dm", "Dm", "C", "C", "Bb", "Bb", "A", "A", "Dm", "F", "C", "G", "Bb", "C", "A", "Dm"],
           "lead": ["D5:2 -:2 F5:2 A5:2 A5:4 G5:2 F5:2", "F5:4 E5:2 D5:2 D5:6 -:2",
                    "E5:2 -:2 G5:2 C6:2 C6:4 A5:2 G5:2", "G5:4 F5:2 E5:2 E5:6 -:2",
                    "F5:2 -:2 Bb5:2 D6:2 D6:4 C6:2 Bb5:2", "Bb5:4 A5:2 G5:2 F5:6 -:2",
                    "E5:4 C#5:2 E5:2 A5:4 G5:2 E5:2", "C#6:6 B5:2 A5:6 -:2",
                    "A5:2 D6:2 F6:4 D6:2 C6:2 A5:4", "C6:2 A5:2 F5:4 A5:2 C6:2 F6:4",
                    "G5:2 C6:2 E6:4 G6:2 E6:2 C6:4", "D6:2 B5:2 G5:4 B5:2 D6:2 G6:4",
                    "F6:4 D6:2 Bb5:2 D6:4 F5:4", "E6:4 C6:2 G5:2 C6:4 E5:4",
                    "E5:2 A5:2 C#6:4 E6:4 C#6:4", "D6:8 -:4 A5:2 C6:2"]}

# "Ash on the Aqueduct": the Castellum Aquae and Regio VI. A minor, tense.
ASHFALL = {"fps": 3, "loop": True, "drums": "danger",
           "chart": ["Am", "Am", "F", "G", "Am", "Am", "Em", "E", "F", "G", "Am", "Am", "F", "E", "Am", "E"],
           "lead": ["A4:2 C5:2 E5:2 G5:2 A5:2 E5:2 C5:2 E5:2", "C5:4 B4:2 A4:2 E5:6 -:2",
                    "F5:2 A5:2 C6:2 A5:2 F5:4 E5:2 F5:2", "G5:4 D5:2 B4:2 D5:4 G5:4",
                    "E5:2 A5:2 C6:2 B5:2 A5:4 G5:2 E5:2", "A5:4 E5:2 C5:2 A4:6 -:2",
                    "B4:2 E5:2 G5:2 B5:2 B5:4 A5:2 G5:2", "G#5:4 E5:2 B4:2 E5:6 -:2",
                    "A5:2 C6:2 F6:4 C6:2 A5:2 F5:4", "B5:2 D6:2 G6:4 D6:2 B5:2 G5:4",
                    "C6:2 E6:2 A6:4 E6:2 C6:2 A5:4", "A5:6 G5:2 E5:4 C5:4",
                    "C6:4 A5:2 F5:2 A5:4 C6:4", "B5:4 G#5:2 E5:2 G#5:4 B5:4",
                    "A5:4 C6:2 E6:2 A6:4 E6:4", "E6:6 D6:2 B5:4 G#5:4"]}

# "Flight to the Sea": the Forum and Porta Marina. E phrygian, urgent.
FLIGHT = {"fps": 3, "loop": True, "drums": "always",
          "chart": ["Em", "F", "Em", "F", "Em", "D", "C", "B", "Em", "F", "Em", "F", "C", "D", "Em", "B"],
          "lead": ["E5:2 G5:2 B5:2 E6:2 B5:2 G5:2 E5:2 G5:2", "F5:2 A5:2 C6:2 F6:2 C6:2 A5:2 F5:2 A5:2",
                   "G5:4 F#5:2 E5:2 B5:6 -:2", "A5:4 G5:2 F5:2 C6:6 -:2",
                   "B5:2 E6:2 G6:4 E6:2 B5:2 G5:4", "A5:2 D6:2 F#6:4 D6:2 A5:2 F#5:4",
                   "G5:2 C6:2 E6:4 C6:2 G5:2 E5:4", "F#5:4 B5:4 D#6:4 B5:4",
                   "E5:2 G5:2 B5:2 E6:2 B5:2 G5:2 E5:2 G5:2", "F5:2 A5:2 C6:2 F6:2 C6:2 A5:2 F5:2 A5:2",
                   "E6:4 D6:2 B5:2 G5:4 B5:4", "F6:4 E6:2 C6:2 A5:4 C6:4",
                   "E6:2 G6:2 E6:2 C6:2 G5:4 C6:4", "F#6:2 A6:2 F#6:2 D6:2 A5:4 D6:4",
                   "E6:8 B5:4 G5:4", "F#5:4 A5:2 B5:2 D#6:8"]}

# "The Sea Road": outside the walls, past the Suburban Baths, across the plain
# to the mouth of the Sarno. G minor, swelling like the swell.
SHORE = {"fps": 4, "loop": True, "drums": "danger",
         "chart": ["Gm", "Eb", "Bb", "F", "Gm", "Eb", "Cm", "D", "Gm", "Eb", "Bb", "F", "Eb", "F", "Gm", "D"],
         "lead": ["G5:4 A5:2 Bb5:2 D6:6 C6:2", "Bb5:4 G5:2 F5:2 Eb5:6 -:2",
                  "D5:2 F5:2 Bb5:4 D6:4 C6:2 Bb5:2", "A5:6 G5:2 F5:8",
                  "D6:4 C6:2 Bb5:2 G5:4 Bb5:4", "G5:4 Bb5:2 G5:2 Eb5:4 G5:4",
                  "Eb5:4 G5:2 C6:2 C6:4 Bb5:2 G5:2", "F#5:6 A5:2 D6:6 -:2",
                  "Bb5:2 D6:2 G6:4 D6:2 C6:2 Bb5:4", "G6:4 F6:2 Eb6:2 Bb5:4 G5:4",
                  "F5:2 Bb5:2 D6:4 F6:4 D6:4", "C6:4 A5:2 F5:2 A5:6 -:2",
                  "Eb6:4 D6:2 Bb5:2 G5:4 Bb5:4", "F6:4 Eb6:2 C6:2 A5:4 C6:4",
                  "G5:8 D6:4 Bb5:4", "A5:4 F#5:2 A5:2 D6:8"]}

# "Ash and Silence": defeat. Played once.
DEATH = {"fps": 6, "loop": False, "drums": "none",
         "chart": ["Dm", "Gm", "A", "Dm"],
         "lead": ["A5:6 F5:2 D5:8", "Bb5:6 G5:2 D5:8", "C#6:6 A5:2 E5:4 G5:4", "D5:12 -:4"]}

# "The Boats Pull Away": the ending. D major, the whole band.
VICTORY = {"fps": 4, "loop": True, "drums": "always",
           "chart": ["D", "A", "Bm", "G", "D", "G", "A", "D"],
           "lead": ["D5:2 F#5:2 A5:2 D6:2 D6:4 C#6:2 B5:2", "C#6:4 A5:2 E5:2 A5:6 -:2",
                    "B5:2 D6:2 F#6:4 F#6:4 E6:2 D6:2", "D6:4 B5:2 G5:2 G5:6 -:2",
                    "F#6:4 E6:2 D6:2 A5:4 D6:4", "G6:4 F#6:2 E6:2 D6:4 B5:4",
                    "E6:4 C#6:2 A5:2 C#6:4 E6:4", "D6:8 A5:4 F#5:4"]}

SONGS = [("TITLE", TITLE), ("STREETS", STREETS), ("ASHFALL", ASHFALL), ("FLIGHT", FLIGHT),
         ("SHORE", SHORE), ("DEATH", DEATH), ("VICTORY", VICTORY)]


def chord_tone_check(name: str, song: dict) -> list[str]:
    """The notes on beats 1 and 3 must belong to the chord: a checked rule of the style."""
    problems = []
    if len(song["chart"]) != len(song["lead"]):
        return [f"{name}: chart and lead lengths differ"]
    for bar, (chart, line) in enumerate(zip(song["chart"], song["lead"])):
        root, quality = CHORDS[chart]
        allowed = {(root + t) % 12 for t in TONES[quality]}
        steps = melody(line)
        for strong in (0, 8):
            note = steps[strong]
            if note >= 12 and note % 12 not in allowed:
                problems.append(f"{name} bar {bar + 1} step {strong}: {note} not in {chart}")
    return problems


class Encoder:
    def __init__(self) -> None:
        self.patterns: list[tuple[int, ...]] = []

    def add(self, steps: list[int]) -> int:
        key = tuple(steps)
        if key not in self.patterns:
            self.patterns.append(key)
        return self.patterns.index(key)


# ---- accompaniment, derived from the chart --------------------------------------------

def bass_pattern(variant: int, approach: int) -> list[int]:
    """Written on D and transposed: eighth notes on the root with the octave on the
    off-beat (variant 0), or root-fifth-octave-fifth (variant 1); the last eighth
    steps into the next bar's root."""
    d = midi("D2")
    p = [HOLD] * STEPS
    if variant == 0:
        for k in range(0, 14, 2):
            p[k], p[k + 1] = d + (12 if k in (6, 12) else 0), OFF
    else:
        for k, v in zip(range(0, 14, 2), (0, 7, 12, 7, 0, 7, 12)):
            p[k], p[k + 1] = d + v, OFF
    target = d + approach
    while target - d > 6:
        target -= 12
    while target - d < -6:
        target += 12
    p[14] = target - 2 if target > d else target + 2
    p[15] = OFF
    return p


def slow_bass(approach: int) -> list[int]:
    d = midi("D2")
    return [d] + [HOLD] * 7 + [d + 7] + [HOLD] * 5 + [d + 12, OFF]


def comp_pattern(tones: tuple[int, ...], held: bool) -> list[int]:
    """Off-beat stabs on the third and fifth (the 'skank'), or the chord held."""
    n = midi("D4") + tones[1]
    p = [HOLD] * STEPS
    if held:
        p[0], p[5], p[6], p[13] = n, OFF, n + tones[2] - tones[1], OFF
    else:
        for k in (2, 6, 10, 14):
            p[k], p[k + 1] = (n if k % 4 == 2 and k < 8 else n + tones[2] - tones[1]), OFF
    return p


def arp_pattern(tones: tuple[int, ...], down: bool) -> list[int]:
    """Sixteenths up the chord and back: root, third, fifth, octave."""
    d = midi("D5")
    t = list(tones)
    seq = [t[0], t[1], t[2], t[0] + 12, t[2], t[1]] if not down else [t[0] + 12, t[2], t[1], t[0], t[1], t[2]]
    return [d + v for v in (seq * 3)[:STEPS]]


def pad_pattern(tones: tuple[int, ...]) -> list[int]:
    d = midi("D3")
    return [d + tones[0]] + [HOLD] * 7 + [d + tones[2] - 12 + 12] + [HOLD] * 7


KICK, SNARE, HAT = 36, 74, 96   # drum notes; at or above SPLIT they play the snare/hat noise


def drum_pattern(kind: int) -> list[int]:
    """Kick on 1 and 3, snare on 2 and 4, hats on the off-beats; kind 1 ends a phrase
    with a fill, kind 2 drives sixteenth hats (the flight)."""
    p = [KICK, OFF, HAT, OFF, SNARE, OFF, HAT, OFF, KICK, OFF, KICK, OFF, SNARE, OFF, HAT, HAT]
    if kind == 1:
        p[8:] = [KICK, OFF, SNARE, SNARE, SNARE, OFF, SNARE, SNARE]
    elif kind == 2:
        p = [KICK, HAT, HAT, HAT, SNARE, HAT, KICK, HAT, KICK, HAT, HAT, HAT, SNARE, HAT, SNARE, HAT]
    return p


def transpose_for(root: int) -> int:
    t = (root - 2) % 12
    return t - 12 if t > 6 else t


# Moods (src/game.h MOOD_*), as bits of a voice's mask.
CALM, DANGER, COMBAT, PERIL, QUIET = (1 << k for k in range(5))
ALL = CALM | DANGER | COMBAT | PERIL | QUIET
BAND = CALM | DANGER | COMBAT
# Voice: instrument, alternate instrument at or above `split` (drums), instruments
# cycled per note (PWM / filter sweep), volume, pan, ping-pong swing, mood mask.
VOICES = {
    "bass": ("bass", 0, 0, 1, 230, 0, 0, ALL),
    "lead": ("lead_a", 0, 0, 3, 200, 10, 14, BAND),
    "arp": ("arp", 0, 0, 1, 150, 0, 50, BAND | QUIET),
    "pad": ("pad_a", 0, 0, 4, 165, -44, 0, ALL),
    "comp": ("comp", 0, 0, 1, 160, 44, 0, BAND),
    "perc": ("kick", "snare", 60, 1, 190, 0, 0, BAND | PERIL),
}
# The drums of a song that brings them in only for a fight.
DRUMS_IN_DANGER = DANGER | COMBAT | PERIL
FULL = ["bass", "lead", "arp", "pad", "comp", "perc"]


def encode_song(enc: Encoder, song: dict, voices: list[str]) -> dict:
    orders: dict[str, list[tuple[int, int]]] = {v: [] for v in voices}
    leads = [melody(line) for line in song["lead"]]
    bars = len(song["chart"])
    slow = song["fps"] >= 6
    for bar, chart in enumerate(song["chart"]):
        root, quality = CHORDS[chart]
        t = transpose_for(root)
        tones = TONES[quality]
        nxt = CHORDS[song["chart"][(bar + 1) % bars]][0]
        second = bars >= 8 and bar >= bars // 2
        phrase_end = bar % 4 == 3
        for v in voices:
            if v == "bass":
                pat = slow_bass(0) if slow else bass_pattern(1 if second else 0, (nxt - root) % 12)
                orders[v].append((enc.add(pat), t))
            elif v == "lead":
                orders[v].append((enc.add(leads[bar]), 0))
            elif v == "arp":
                orders[v].append((enc.add(arp_pattern(tones, second)), t))
            elif v == "pad":
                orders[v].append((enc.add(pad_pattern(tones)), t))
            elif v == "comp":
                orders[v].append((enc.add(comp_pattern(tones, second and not phrase_end)), t))
            elif v == "perc":
                kind = 2 if song["fps"] <= 3 and second else 1 if phrase_end else 0
                orders[v].append((enc.add(drum_pattern(kind)), 0))
    return orders


# Effects: (instrument, note, frames) steps, played on channels 6 and 7 with the
# stereo position of their source. Indexed by the game's sound events.
SND = ["NONE", "KEY", "SWING", "DOOR", "HURT", "RESCUE", "VICTORY", "HIT", "BREAK", "SONG", "ROLL",
       "FOCUS", "IMPACT", "LOCKED", "TALK", "RUMBLE", "WHISTLE", "MAP"]
SFX = {
    "KEY": [("sfx_chime", 79, 2), ("sfx_chime", 84, 2), ("sfx_chime", 88, 2), ("sfx_chime", 91, 5)],
    "SWING": [("sfx_whoosh", 86, 2), ("sfx_whoosh", 76, 3)],
    "DOOR": [("sfx_stone", 40, 3), ("sfx_creak", 47, 6), ("sfx_creak", 45, 8)],
    "HURT": [("sfx_buzz", 52, 2), ("sfx_buzz", 47, 5)],
    "RESCUE": [("sfx_chime", 67, 3), ("sfx_chime", 71, 3), ("sfx_chime", 74, 3), ("sfx_chime", 79, 8)],
    "VICTORY": [("sfx_chime", 74, 3), ("sfx_chime", 78, 3), ("sfx_chime", 81, 3), ("sfx_chime", 86, 10)],
    "HIT": [("sfx_hit", 64, 1), ("sfx_hit", 54, 3)],
    "BREAK": [("sfx_stone", 50, 2), ("sfx_stone", 42, 3), ("sfx_stone", 36, 6)],
    "SONG": [("sfx_chime", 62, 3), ("sfx_chime", 65, 3), ("sfx_chime", 69, 3), ("sfx_chime", 74, 3),
             ("sfx_chime", 77, 3), ("sfx_chime", 81, 10)],
    "ROLL": [("sfx_whoosh", 70, 2), ("sfx_whoosh", 60, 4)],
    "FOCUS": [("sfx_blip", 88, 1), ("sfx_blip", 93, 2)],
    "IMPACT": [("sfx_stone", 38, 2), ("sfx_stone", 30, 6)],
    "LOCKED": [("sfx_buzz", 45, 3), ("sfx_buzz", 44, 5)],
    "TALK": [("sfx_blip", 79, 1), ("sfx_blip", 76, 2)],
    "RUMBLE": [("sfx_rumble", 28, 30)],
    "WHISTLE": [("sfx_fall", 98, 2), ("sfx_fall", 95, 2), ("sfx_fall", 92, 2), ("sfx_fall", 89, 2),
                ("sfx_fall", 86, 2), ("sfx_fall", 83, 2)],
    "MAP": [("sfx_blip", 79, 1), ("sfx_chime", 84, 3)],
}


def bytes_c(data, indent: str = " ") -> str:
    data = list(data)
    return "\n".join(indent + ",".join(str(v) for v in data[i:i + 24]) + "," for i in range(0, len(data), 24))


def main() -> int:
    problems = []
    for name, song in SONGS:
        problems += chord_tone_check(name, song)
    if problems:
        print("\n".join(problems))
        return 1

    enc = Encoder()
    blob: list[int] = []
    offsets: list[int] = []
    for name, song in SONGS:
        voices = [v for v in FULL if not (v == "perc" and song["drums"] == "none")]
        if song["fps"] >= 6:
            voices = ["bass", "lead", "pad"]
        assert len(voices) <= CHANNELS
        orders = encode_song(enc, song, voices)
        offsets.append(len(blob))
        bars = len(song["chart"])
        blob += [song["fps"], bars, len(voices), 1 if song["loop"] else 0]
        for v in voices:
            inst, alt, split, cycle, volume, pan, swing, flags = VOICES[v]
            if v == "perc" and song["drums"] == "danger":
                flags = DRUMS_IN_DANGER
            blob += [INST[inst], INST[alt] if alt else INST[inst], split, cycle, volume, pan & 255, swing, flags]
            for pattern, transpose in orders[v]:
                blob += [pattern, transpose & 255]
    assert len(enc.patterns) < 256 and len(blob) < 65536

    sfx_blob: list[int] = []
    sfx_offsets: list[int] = []
    for name in SND:
        sfx_offsets.append(len(sfx_blob))
        for inst, note, frames in SFX.get(name, []):
            sfx_blob += [INST[inst], note, frames]
        sfx_blob.append(255)
    assert len(sfx_blob) < 65536

    out = ["/* Generated by tools/build_audio.py. Do not edit: change the score. */"]
    for i, (name, _song) in enumerate(SONGS):
        out.append(f"#define SONG_{name} {i}")
    out.append(f"#define SONG_COUNT {len(SONGS)}\n#define MUSIC_STEPS {STEPS}\n#define MUSIC_HOLD {HOLD}\n#define MUSIC_OFF {OFF}")
    out.append(f"#define MUSIC_VOICE_HEADER 8\n#define MUSIC_COMBAT_HAT {HAT}\n#define SFX_EVENTS {len(SND)}")
    out.append(f"#define INST_TIBIA {INST['tibia']}\n#define INST_TIBIA2 {INST['tibia2']}\n#define INST_COUNT {len(INSTRUMENTS)}")
    flat = [b for p in enc.patterns for b in p]
    out.append(f"static const uint8_t music_patterns[{len(flat)}] = {{\n" + bytes_c(flat) + "\n};")
    out.append(f"static const uint16_t song_offsets[{len(offsets)}] = {{" + ",".join(map(str, offsets)) + "};")
    out.append(f"static const uint8_t song_data[{len(blob)}] = {{\n" + bytes_c(blob) + "\n};")
    out.append(f"static const uint16_t sfx_offsets[{len(sfx_offsets)}] = {{" + ",".join(map(str, sfx_offsets)) + "};")
    out.append(f"static const uint8_t sfx_data[{len(sfx_blob)}] = {{\n" + bytes_c(sfx_blob) + "\n};")
    (ROOT / "src/gen").mkdir(parents=True, exist_ok=True)
    (ROOT / "src/gen/music.inc").write_text("\n".join(out) + "\n", encoding="utf-8")

    instruments = []
    for name, wave, width, cutoff, res, a, d, s, r in INSTRUMENTS:
        instruments.append({"name": name, "sample_id": synth(wave, width, cutoff, res), "default_volume": 255,
                            "default_pan": 0, "attack": a, "decay": d, "sustain": s, "release": r})
    (ROOT / "audio").mkdir(exist_ok=True)
    (ROOT / "audio/audio.json").write_text(json.dumps({"samples": [], "instruments": instruments, "tracks": []},
                                                      indent=2) + "\n", encoding="utf-8")
    print(f"audio: {len(INSTRUMENTS)} instruments, {len(enc.patterns)} patterns ({len(flat)} B), "
          f"{len(SONGS)} songs ({len(blob)} B), {len(SFX)} effects ({len(sfx_blob)} B)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
