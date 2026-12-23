"""Draw the proposed screen, used as artwork in the renders. Not the app.

Every button is graphite. A lit one is a lighter graphite with a bar under its name:
white = selected, yellow = changing the sound now. The RGB waves are the only other colour.
"""
import math
import random
import sys

from PIL import Image, ImageDraw, ImageFont

K = 2
BG, CARD, KEY, WELL = (9, 9, 10), (20, 21, 23), (42, 44, 48), (29, 30, 33)
LIT = (78, 81, 88)
INK, DIM, LIVE = (240, 240, 238), (146, 146, 152), (255, 208, 40)
im = Image.new("RGB", (1280 * K, 720 * K), BG)
d = ImageDraw.Draw(im)


def text(x, y, s, size=15, c=INK, a="mm", w="SemiBold"):
    f = ImageFont.truetype(f"/usr/share/fonts/opentype/inter/InterDisplay-{w}.otf", size * K)
    d.text((x * K, y * K), s, font=f, fill=c, anchor=a)


def box(x, y, w, h, c, r=6):
    d.rounded_rectangle([x * K, y * K, (x + w) * K - 1, (y + h) * K - 1], r * K, fill=c)


def key(x, y, w, h, s, state="", size=15):
    box(x, y, w, h, LIT if state else KEY)
    lines = s.split("\n")
    for i, l in enumerate(lines):
        text(x + w / 2, y + h / 2 + (i - (len(lines) - 1) / 2) * (size + 3), l, size, INK)
    if state:
        box(x + w / 2 - 16, y + h - 12, 32, 5, LIVE if state == "live" else INK, 2)


def slider(x, y, w, h, v, name):
    box(x, y, w, h, WELL)
    box(x, y, w * v, h, LIT)
    box(x + 14, y + h - 8, w * v - 28, 4, LIVE, 2)
    text(x + 14, y + 21, name, 14, INK, "lm")
    text(x + 14, y + h - 28, str(round(v * 100)), 24, INK, "lm", "Bold")


def header(x, y, s, note="", c=DIM):
    text(x, y, s, 13, DIM, "lm", "Bold")
    if note:
        text(x + 74, y, note, 13, c, "lm", "Bold")


def deck(y, h, n, title, artist, remain, bpm, seed, shift, plan):
    x0, x1, play, beat = 172, 1280, 560, 64
    box(0, y, 1280, h, CARD, 0)
    rnd = random.Random(seed)
    mid = y + h / 2
    smooth = 0
    for i in range((x1 - x0) * K):
        px = x0 + i / K
        b = (px - play) / beat + shift
        f, bar = b % 1, math.floor(b / 4)
        kick, hat, bass, lead = plan[min(len(plan) - 1, max(0, math.floor((b - shift) / 4) + 2))]
        low = kick * math.exp(-f * 4.2) * (1 - math.exp(-f * 60)) + bass * (0.62 if (b * 2) % 1 > 0.18 and f > 0.3 else 0.1)
        smooth = smooth * 0.9 + rnd.random() * 0.1
        chord = 0.45 + 0.55 * math.exp(-((b * 1.5) % 1) * 2.2)
        midf = lead * chord * (0.35 + 0.8 * smooth) + kick * 0.3 * math.exp(-f * 20)
        clap = hat * (0.8 * math.exp(-f * 12) if math.floor(b) % 2 else 0)
        high = (hat * 0.6 * math.exp(-((b * 2 + 1) % 2 % 1) * 6) * (0.5 + (b * 2) % 2 // 1 * 0.5) + clap) * (0.5 + 0.7 * rnd.random())
        high += lead * 0.16 * rnd.random()
        level = (low**2 + midf**2 + high**2) ** 0.5
        # Bands sit on slightly softened primaries, so mixed sound blends instead of clipping to neon.
        mix = [low * a + midf * b_ + high * c_ for a, b_, c_ in ((1.0, 0.16, 0.22), (0.20, 0.86, 0.46), (0.26, 0.42, 1.0))]
        top = max(max(mix), 1e-6)
        shade = 0.72 + 0.28 * min(1, level)
        c = tuple(int(250 * shade * (m / top) ** 1.15) for m in mix)
        a = min(1, level) * (h / 2 - 8) * (0.86 + 0.14 * rnd.random())
        d.line([x0 * K + i, (mid - a) * K, x0 * K + i, (mid + a) * K], fill=c)
    first = math.ceil(shift + (x0 - play) / beat)
    for b in range(first, first + (x1 - x0) // beat + 1):
        px = play + (b - shift) * beat
        long = b % 4 == 0
        for top in (y, y + h - (12 if long else 6)):
            d.rectangle([px * K - 1, top * K, px * K + (2 if long else 0), (top + (12 if long else 6)) * K], fill=INK if long else DIM)
    d.rectangle([(play - 1.5) * K, y * K, (play + 1.5) * K, (y + h) * K], fill=INK)
    box(0, y, 166, h, CARD, 0)
    text(16, y + 22, str(n), 24, INK, "lm", "Bold")
    text(40, y + 15, title, 14, INK, "lm")
    text(40, y + 32, artist, 12, DIM, "lm", "Medium")
    text(16, y + 86, bpm, 34, INK, "lm", "Bold")
    text(16, y + 126, remain, 20, DIM, "lm")


A = [(1, .9, .8, .5), (1, .9, .8, .55), (1, .9, .8, .6), (.0, .35, .25, .8), (.0, .45, .4, .95), (1, .9, .85, .6)]
B = [(1, .4, .0, .0), (1, .5, .0, .15), (1, .7, .0, .2), (1, .8, .85, .3), (1, .9, .85, .45), (1, .9, .85, .6)]
deck(0, 169, 1, "Track A", "Artist", "-2:41", "128.0", 3, 34.4, A)
deck(171, 169, 2, "Track B", "Artist", "-5:08", "128.0", 9, 18.4, B)

# Effects, stacked: choose on top, shape underneath.
box(0, 346, 490, 374, CARD, 10)
header(14, 361, "EFFECTS", "HPF ECHO", LIVE)
names = ["HPF\nECHO", "BPF\nECHO", "LPF\nECHO", "SPIRAL\nUP", "REVERB\nUP", "NOISE", "SPIRAL\nDOWN", "REVERB\nDOWN", "CRUSH\nECHO"]
for i, n in enumerate(names):
    key(8 + i % 3 * 159, 374 + i // 3 * 86, 156, 82, n, "live" if i == 0 else "", 17)
slider(8, 632, 234, 80, 0.72, "DEPTH")
slider(246, 632, 116, 80, 0.5, "SUB 1")
slider(366, 632, 116, 80, 0.62, "SUB 2")

# Drums, stacked: pick a sound, play it on the strip, then hold or layer it.
box(496, 346, 576, 374, CARD, 10)
header(510, 361, "DRUMS", "SNARE  1/2", LIVE)
for i, n in enumerate(["KICK", "SNARE", "CLAP", "HI-HAT"]):
    key(504 + i * 141, 374, 137, 82, n, "sel" if i == 1 else "", 17)
box(504, 460, 560, 168, WELL)
for i, n in enumerate(["1/16", "1/8", "1/4", "1/2", "3/4", "1", "2", "4"]):
    x = 504 + i * 70
    if i == 3:
        box(x, 460, 70, 168, LIT)
        box(x + 19, 612, 32, 5, LIVE, 2)
    elif i not in (0, 4):
        box(x - 1, 486, 2, 116, (62, 62, 67), 1)
    text(x + 35, 544, n, 21, INK, w="Bold")
for i, n in enumerate(["HOLD", "OVERDUB", "BANK"]):
    key(504 + i * 188, 632, 184, 80, n, "sel" if i == 0 else "")

# Whole mix. MENU holds what is set once: tempo, quantize, bypass, release type and power.
box(1078, 346, 98, 374, CARD, 10)
text(1127, 361, "MIX", 13, DIM, w="Bold")
key(1086, 374, 82, 254, "BASS\nKILL", size=20)
key(1086, 632, 82, 80, "MENU", size=14)

box(1182, 346, 98, 374, CARD, 10)
text(1231, 361, "RELEASE", 13, DIM, w="Bold")
box(1190, 374, 82, 338, WELL)
for i in range(5):
    box(1221, 498 + i * 38, 20, 3, (74, 74, 80), 1)
text(1231, 694, "PULL", 13, DIM)
box(1190, 374, 82, 82, LIT)
text(1231, 404, "ECHO", 15, INK)
for i in range(3):
    box(1213, 426 + i * 8, 36, 3, INK, 1)
im.save(sys.argv[1])
