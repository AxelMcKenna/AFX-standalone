"""Draw the proposed screen, used as artwork in the renders. Not the app.

Colour carries meaning: white = selected, yellow = changing the sound now.
Everything else is neutral, so the RGB waves are the only other colour.
"""
import math
import random
import sys

from PIL import Image, ImageDraw, ImageFont

K = 2
BG, CARD, KEY, WELL = (9, 9, 10), (21, 21, 23), (38, 38, 41), (30, 30, 33)
INK, DIM, LIVE, RED = (240, 240, 238), (146, 146, 152), (255, 208, 40), (255, 70, 60)
im = Image.new("RGB", (1280 * K, 720 * K), BG)
d = ImageDraw.Draw(im)


def text(x, y, s, size=15, c=INK, a="mm", w="SemiBold"):
    f = ImageFont.truetype(f"/usr/share/fonts/opentype/inter/InterDisplay-{w}.otf", size * K)
    d.text((x * K, y * K), s, font=f, fill=c, anchor=a)


def box(x, y, w, h, c, r=6):
    d.rounded_rectangle([x * K, y * K, (x + w) * K - 1, (y + h) * K - 1], r * K, fill=c)


def key(x, y, w, h, s, state="", size=15):
    fill = {"": KEY, "sel": INK, "live": LIVE}[state]
    ink = BG if state else INK
    box(x, y, w, h, fill)
    lines = s.split("\n")
    for i, l in enumerate(lines):
        text(x + w / 2, y + h / 2 + (i - (len(lines) - 1) / 2) * (size + 3), l, size, ink)
    if state:  # A bar as well, so state never depends on colour alone.
        box(x + w / 2 - 12, y + h - 11, 24, 4, ink, 2)


def slider(x, y, w, h, v, name, main=False):
    fill, ink = (LIVE, BG) if main else ((92, 78, 28), INK)
    box(x, y, w, h, WELL)
    box(x, y, w * v, h, fill)
    box(x + w * v - 8, y + 12, 3, h - 24, ink, 1)
    text(x + 14, y + 21, name, 14, ink, "lm")
    text(x + 14, y + h - 23, str(round(v * 100)), 24, ink, "lm", "Bold")


def fader(x, y, w, h, v, name):
    box(x, y, w, h, WELL)
    mid, at = y + h / 2 + 8, y + 36 + (h - 56) * (1 - v)
    d.rectangle([(x + 22) * K, min(mid, at) * K, (x + w - 22) * K, max(mid, at) * K], fill=(84, 84, 90))
    d.rectangle([(x + 10) * K, mid * K - 1, (x + w - 10) * K, mid * K], fill=(110, 110, 116))
    box(x + 10, at - 7, w - 20, 14, INK, 4)
    text(x + w / 2, y + 17, name, 14)


def header(x, y, s, note="", c=DIM):
    text(x, y, s, 13, DIM, "lm", "Bold")
    if note:
        text(x + 62, y, note, 13, c, "lm", "Bold")


def deck(y, h, n, title, artist, remain, bpm, seed, shift, plan):
    x0, x1, play, beat = 256, 1280, 600, 64
    box(92, y, 1192, h, CARD, 0)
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
    box(92, y, 158, h, CARD, 0)
    text(106, y + 22, str(n), 24, INK, "lm", "Bold")
    text(130, y + 15, title, 14, INK, "lm")
    text(130, y + 32, artist, 12, DIM, "lm", "Medium")
    text(106, y + 70, bpm, 30, INK, "lm", "Bold")
    text(106, y + 104, remain, 17, DIM, "lm")


# Rail: global controls, in the same place in every view.
key(6, 6, 78, 78, "LIBRARY", size=13)
key(6, 90, 78, 78, "BYPASS", size=13)
box(6, 174, 78, 96, CARD)
text(45, 198, "128.0", 23, INK, w="Bold")
text(45, 222, "AUTO", 13, INK)
text(45, 246, "TEMPO", 12, DIM)
box(6, 276, 78, 354, CARD)
for x, name, level in ((24, "IN", 0.70), (52, "OUT", 0.62)):
    text(x + 7, 292, name, 12, DIM)
    for i in range(26):
        on = i / 26 < level
        box(x, 602 - i * 11.4, 14, 9, (RED if i > 23 else INK) if on else KEY, 2)
text(45, 620, "OK", 12, DIM)
key(6, 636, 78, 78, "OFF\nHOLD", size=13)

A = [(1, .9, .8, .5), (1, .9, .8, .55), (1, .9, .8, .6), (.0, .35, .25, .8), (.0, .45, .4, .95), (1, .9, .85, .6)]
B = [(1, .4, .0, .0), (1, .5, .0, .15), (1, .7, .0, .2), (1, .8, .85, .3), (1, .9, .85, .45), (1, .9, .85, .6)]
deck(0, 127, 1, "Track A", "Artist", "-2:41", "128.0", 3, 34.4, A)
deck(129, 127, 2, "Track B", "Artist", "-5:08", "128.0", 9, 18.4, B)

# Scene: choose on top, shape underneath.
box(92, 262, 640, 288, CARD, 10)
header(106, 278, "SCENE", "ECHO  ON", LIVE)
names = ["BPF\nECHO", "ECHO", "NOISE", "SPIRAL\nUP", "REVERB\nUP", "HPF\nECHO", "LPF\nECHO", "CRUSH\nECHO", "SPIRAL\nDOWN", "REVERB\nDOWN"]
for i, n in enumerate(names):
    key(100 + i % 5 * 125.5, 294 + i // 5 * 81, 122, 77, n, "live" if i == 1 else "")
slider(100, 460, 311, 82, 0.72, "DEPTH", True)
slider(415, 460, 153, 82, 0.5, "SUB 1")
slider(572, 460, 152, 82, 0.62, "SUB 2")

box(738, 262, 408, 288, CARD, 10)
header(752, 278, "ISOLATE")
for i, n in enumerate(["ISOLATE", "CUT\nADD", "TRANS\nROLL", "GATE\nDRIVE"]):
    key(746 + i * 98.5, 294, 96, 77, n, "sel" if i == 0 else "", 14)
for i, (n, v) in enumerate([("LOW", 0.12), ("MID", 0.5), ("HIGH", 0.72)]):
    fader(746 + i * 131.5, 375, 129, 167, v, n)

box(92, 556, 1054, 164, CARD, 10)
for i, n in enumerate(["KICK", "SNARE", "CLAP", "HI-HAT"]):
    key(100 + i * 79, 560, 76, 156, n, "sel" if i == 1 else "", 14)
box(424, 560, 552, 156, WELL)
for i, n in enumerate(["1/16", "1/8", "1/4", "1/2", "3/4", "1", "2", "4"]):
    if i == 3:
        box(424 + i * 69, 560, 69, 156, LIVE)
        box(424 + i * 69 + 22, 705, 24, 4, BG, 2)
    elif i not in (0, 4):
        box(424 + i * 69 - 1, 584, 2, 108, (62, 62, 67), 1)
    text(458.5 + i * 69, 638, n, 20, BG if i == 3 else INK, w="Bold")
key(984, 560, 76, 156, "HOLD", "sel", 14)
key(1063, 560, 76, 76.5, "BANK", size=13)
key(1063, 639.5, 76, 76.5, "OVER\nDUB", size=13)

box(1152, 262, 128, 458, CARD, 10)
text(1216, 278, "RELEASE", 13, DIM, w="Bold")
key(1160, 294, 112, 77, "ECHO", "sel")
box(1160, 379, 112, 333, WELL)
for i in range(5):
    box(1206, 504 + i * 38, 20, 3, (74, 74, 80), 1)
text(1216, 696, "PULL", 13, DIM)
box(1160, 379, 112, 96, (92, 92, 98))
for i in range(3):
    box(1194, 417 + i * 9, 44, 3, INK, 1)
im.save(sys.argv[1])
