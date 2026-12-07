"""
Generates the sound effects in ../sounds/ (bonus part of the project).

The labs do not contain any audio, so - like generate_models.py - this is a small
offline helper. It only uses the Python standard library (wave, math, random):
every sound is built from sine waves and random noise, then saved as a
22050 Hz, 16-bit, mono .wav file that sound.cpp plays with the Windows API.

Run from the HauntedHouse folder:   python tools/generate_sounds.py
"""
import math
import os
import random
import struct
import wave

RATE = 22050
OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "sounds")
random.seed(7)   # same sounds every time


# ---------------------------------------------------------------- helpers
def silence(seconds):
    return [0.0] * int(seconds * RATE)


def mix_into(target, sound, start_seconds=0.0, volume=1.0):
    """adds 'sound' into 'target' starting at start_seconds"""
    start = int(start_seconds * RATE)
    needed = start + len(sound)
    if needed > len(target):
        target.extend([0.0] * (needed - len(target)))
    for i, s in enumerate(sound):
        target[start + i] += s * volume
    return target


def noise(seconds):
    return [random.uniform(-1.0, 1.0) for _ in range(int(seconds * RATE))]


def lowpass(samples, cutoff):
    """one-pole low-pass filter: keeps the low (muffled) part of a sound"""
    a = 1.0 - math.exp(-2.0 * math.pi * cutoff / RATE)
    out, y = [], 0.0
    for x in samples:
        y += a * (x - y)
        out.append(y)
    return out


def bandpass(samples, low, high):
    """the difference of two low-pass filters keeps the band between low and high"""
    return [b - a for a, b in zip(lowpass(samples, low), lowpass(samples, high))]


def decay(samples, seconds):
    """exponential fade out (time to drop to about 37%)"""
    return [s * math.exp(-(i / RATE) / seconds) for i, s in enumerate(samples)]


def fade(samples, fade_in, fade_out):
    n = len(samples)
    a, b = int(fade_in * RATE), int(fade_out * RATE)
    out = list(samples)
    for i in range(n):
        g = 1.0
        if a > 0 and i < a:
            g = i / a
        if b > 0 and i > n - b:
            g = min(g, (n - i) / b)
        out[i] *= g
    return out


def sine(freq, seconds, phase=0.0):
    return [math.sin(2.0 * math.pi * freq * i / RATE + phase) for i in range(int(seconds * RATE))]


def bell(freq, seconds, length):
    """a bell / chime: a few out-of-tune partials that fade at different speeds"""
    out = silence(seconds)
    for ratio, vol, d in ((1.0, 1.0, length), (2.76, 0.5, length * 0.5), (5.4, 0.25, length * 0.25)):
        mix_into(out, decay(sine(freq * ratio, seconds), d), 0.0, vol)
    return out


def save(name, samples, peak=0.8):
    biggest = max(1e-9, max(abs(s) for s in samples))
    scale = peak / biggest
    path = os.path.join(OUT_DIR, name + ".wav")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s * scale)) * 32767)) for s in samples))
    print("  %-14s %5.2f s" % (name, len(samples) / RATE))


# ---------------------------------------------------------------- sounds
def footstep():
    # a soft thump on old wood: muffled noise + a low knock
    thump = decay(lowpass(noise(0.25), 500), 0.035)
    knock = decay(sine(95, 0.25), 0.05)
    return fade(mix_into(thump, knock, 0.0, 0.6), 0.002, 0.05)


def bump():
    # hitting a wall: a heavier, lower thud
    hit = decay(lowpass(noise(0.5), 300), 0.06)
    low = decay(sine(60, 0.5), 0.12)
    return fade(mix_into(hit, low, 0.0, 1.2), 0.002, 0.1)


def view_click():
    # two short camera "blips"
    out = silence(0.16)
    mix_into(out, decay(sine(1250, 0.06), 0.015), 0.0)
    mix_into(out, decay(sine(900, 0.06), 0.015), 0.07)
    return out


def light_click():
    # a switch: a tiny noise tick + a high ring
    out = decay(noise(0.06), 0.004)
    return mix_into(out, decay(sine(3100, 0.06), 0.01), 0.0, 0.4)


def whoosh():
    # changing rooms: noise that swells and gets brighter, then fades
    n = noise(1.0)
    out, y = [], 0.0
    for i, x in enumerate(n):
        t = i / len(n)
        cutoff = 200 + 2500 * math.sin(math.pi * t)
        a = 1.0 - math.exp(-2.0 * math.pi * cutoff / RATE)
        y += a * (x - y)
        out.append(y * math.sin(math.pi * t) ** 2)
    return out


def ambience():
    # background music: a dark, slowly breathing drone that loops without a click.
    # Every frequency makes a whole number of cycles in 16 s, so the end meets the start.
    length = 16.0
    out = silence(length)
    for freq, vol in ((55.0, 1.0), (65.4375, 0.6), (82.375, 0.45), (110.0625, 0.25)):
        for i in range(len(out)):
            t = i / RATE
            swell = 0.6 + 0.4 * math.sin(2.0 * math.pi * t * (3.0 / length) + freq)
            out[i] += vol * swell * math.sin(2.0 * math.pi * freq * t)
    wind = lowpass(lowpass(noise(length), 400), 600)
    for i in range(len(out)):
        t = i / RATE
        out[i] += 3.0 * wind[i] * (0.5 - 0.5 * math.cos(2.0 * math.pi * t * 2.0 / length))
    return out


def horror_sting():
    # a scary dissonant hit when horror mode turns on
    out = silence(2.6)
    for freq in (110.0, 116.5, 155.6, 233.1, 246.9):
        mix_into(out, decay(sine(freq, 2.6), 0.9), 0.0, 0.5)
    mix_into(out, decay(lowpass(noise(2.6), 900), 0.25), 0.0, 1.5)
    return fade(out, 0.005, 0.4)


def heartbeat():
    # lub-dub, loops while horror mode is on (about 70 beats per minute)
    out = silence(0.85)
    beat = decay(sine(52, 0.3), 0.06)
    mix_into(out, beat, 0.0, 1.0)
    mix_into(out, beat, 0.26, 0.7)
    return fade(out, 0.003, 0.02)


def creak(seconds=1.6, base=170.0):
    # a creaking hinge: a buzzy tone whose pitch wobbles, chopped into tiny "grabs"
    out, phase = [], 0.0
    for i in range(int(seconds * RATE)):
        t = i / RATE
        freq = base + 60.0 * math.sin(2.0 * math.pi * 0.7 * t) + 25.0 * math.sin(2.0 * math.pi * 5.0 * t)
        phase += freq / RATE
        saw = 2.0 * (phase % 1.0) - 1.0
        grab = 0.5 + 0.5 * math.sin(2.0 * math.pi * 28.0 * t) ** 8
        out.append(saw * grab)
    return fade(bandpass(out, 150, 2500), 0.05, 0.3)


def door_creak():
    return creak(1.8, 170.0)


def chest_open():
    out = creak(1.2, 120.0)
    mix_into(out, decay(lowpass(noise(0.4), 400), 0.05), 1.15, 2.0)   # the lid lands
    return out


def thud():
    # the painting drops and knocks against the wall
    out = silence(1.0)
    mix_into(out, decay(sine(70, 1.0), 0.15), 0.0, 1.0)
    mix_into(out, decay(lowpass(noise(1.0), 700), 0.05), 0.0, 1.0)
    mix_into(out, decay(lowpass(noise(0.4), 1200), 0.03), 0.35, 0.5)   # small rattle
    return out


def clock_chime():
    # the old clock strikes twice
    out = silence(3.2)
    mix_into(out, bell(392.0, 2.2, 0.8), 0.0)
    mix_into(out, bell(330.0, 2.2, 0.8), 1.0)
    return fade(out, 0.002, 0.3)


def lamp_buzz():
    # the lamp buzzes electrically while it glows red
    out = silence(2.2)
    mix_into(out, light_click(), 0.0, 1.5)
    buzz, phase = [], 0.0
    for i in range(int(1.9 * RATE)):
        t = i / RATE
        phase += 100.0 / RATE
        flicker = 0.6 + 0.4 * (1.0 if math.sin(2.0 * math.pi * 7.0 * t) * math.sin(2.0 * math.pi * 2.3 * t) > -0.2 else 0.0)
        buzz.append((2.0 * (phase % 1.0) - 1.0) * flicker)
    mix_into(out, fade(lowpass(buzz, 1500), 0.05, 0.3), 0.1, 0.5)
    return out


def music_box():
    # a slow, slightly out-of-tune music box melody for the doll
    notes = (659.3, 784.0, 987.8, 932.3, 880.0, 784.0, 659.3, 622.3)
    out = silence(0.35 * len(notes) + 1.2)
    for k, freq in enumerate(notes):
        tine = bell(freq * 1.004, 1.2, 0.45)
        mix_into(out, tine, k * 0.35, 0.7)
    return fade(out, 0.002, 0.4)


def whisper():
    # a ghostly breath in the mirror: band-pass noise shaped like slow syllables
    length = 2.6
    hiss = bandpass(noise(length), 900, 4000)
    out = []
    for i, s in enumerate(hiss):
        t = i / RATE
        syllables = max(0.0, math.sin(2.0 * math.pi * 1.6 * t)) ** 2
        out.append(s * syllables * math.sin(math.pi * t / length))
    moan = sine(146.8, length)
    for i in range(len(out)):
        t = i / RATE
        out[i] += 0.25 * moan[i] * math.sin(math.pi * t / length) * (1.0 + 0.02 * math.sin(2.0 * math.pi * 5.0 * t))
    return out


def alarm_ring():
    # an old alarm clock: a fast hammer on a bell, two bursts
    out = silence(1.8)
    for start in (0.0, 0.85):
        ring = bell(1800.0, 0.7, 0.3)
        for i in range(len(ring)):
            ring[i] *= 1.0 if math.sin(2.0 * math.pi * 18.0 * i / RATE) > 0.0 else 0.25
        mix_into(out, fade(ring, 0.003, 0.08), start)
    return out


SOUNDS = {
    "footstep": (footstep, 0.55),
    "bump": (bump, 0.8),
    "view_click": (view_click, 0.5),
    "light_click": (light_click, 0.6),
    "whoosh": (whoosh, 0.6),
    "ambience": (ambience, 0.35),
    "horror_sting": (horror_sting, 0.9),
    "heartbeat": (heartbeat, 0.8),
    "door_creak": (door_creak, 0.7),
    "chest_open": (chest_open, 0.7),
    "thud": (thud, 0.85),
    "clock_chime": (clock_chime, 0.6),
    "lamp_buzz": (lamp_buzz, 0.6),
    "music_box": (music_box, 0.6),
    "whisper": (whisper, 0.7),
    "alarm_ring": (alarm_ring, 0.5),
}

if __name__ == "__main__":
    os.makedirs(OUT_DIR, exist_ok=True)
    print("Writing sounds to", os.path.normpath(OUT_DIR))
    for name, (make, peak) in SOUNDS.items():
        save(name, make(), peak)
