# Design

A concept. The renders show intent, not a finished product.

![Assembled](assets/complete.jpg)

## Screen

![Screen](assets/screen.png)

| Area | Why it is there |
| --- | --- |
| Waveforms, top half | Always visible and full width, because there is no laptop to look at |
| Effects | One stack: choose on top, shape underneath |
| Drums | One stack: pick a sound, play it on the strip, then hold or layer it |
| Bass Kill | One large button for the most-used isolator move |
| Release | A full-height pull, at the edge your hand rests on |
| Menu | Things set once: tempo, quantize, bypass, release type and power |

- Every button is graphite. One that is on turns a lighter graphite and shows a bar: **white** for selected, **yellow** for changing the sound now.
- With no coloured buttons, the RGB waves stand out: red for bass, green for mids, blue for highs.
- Buttons are at least 80 px (about 10 mm) in both directions. Each step on the drum strip is 70 px wide.

## Left to the FLX4

Checked against the DDJ-FLX4 mapping that ships with Mixxx 2.4.0.

| Taken off the screen | Do it on the FLX4 |
| --- | --- |
| Library button | Turn BROWSE, then press LOAD. The screen should show the library while you browse. |
| Input and output meters | Channel level lights. MENU should turn red if our own output clips, because the FLX4 cannot show that. |
| Tempo tile | Tempo sliders and SYNC. The effects follow the tempo they hear, and MENU keeps tap and nudge in case they get it wrong. |
| Plain Echo | BEAT FX. The filter echoes stay, and so does the Release echo. |
| Isolator bands | LOW, MID and HI on each deck |

Bass Kill does overlap with the two LOW knobs. It stays because it cuts both decks with one tap. The drums stay because the FLX4's sampler pads do not have the timed strip.

## Bass Kill

Tap to take the bass out of the master, tap again to bring it back. It replaces the full isolator panel, because the FLX4 already has LOW, MID and HI on each deck. The engine still has Cut/Add, Trans/Roll and Gate/Drive; this screen just does not show them.

The app should set Isolate mode 0, Low to -1, the low minimum to full kill and Isolate on. Measured with the pinned engine:

| Frequency | Change |
| --- | --- |
| 40 Hz | -68 dB |
| 60 Hz | -54 dB |
| 100 Hz | -36 dB |
| 200 Hz | -14 dB |
| 284 Hz | -6 dB |
| 500 Hz | -0.9 dB |
| 1 kHz and up | 0 dB |

## Waveforms

Mixxx draws them. `mixxx/AFXStrip` is an original skin with two waveforms and nothing else. To try it, copy it to `~/.mixxx/skins/` and pick it in Mixxx's preferences.

Tested with unmodified Mixxx 2.4.0 on x86 Linux: two tracks scrolling with beat grids in a 1280 x 340 window, with audio reaching the engine. Not tested: a Pi, Mixxx 2.5, or the strip beside our own screen.

## Case

`case/enclosure.scad` holds the dimensions. Its `hit_*` parts check that the main parts do not collide. `hit_lid` and `hit_parts` come out empty. `hit_base` comes out as four flat discs with no volume, where the Pi rests on its posts.

Do not print it yet:

- Screen and cooler sizes are published figures. The Pi's port positions still need checking against the official drawing.
- The cooler's fan sits 3 to 6 mm below the screen, which may restrict its air.
- The display cable, its power lead and plug clearances are not modelled.
- The screen is held by tabs and the lid. Its real mounting holes are not used yet.

To render, install OpenSCAD, the Inter font (`fonts-inter` on Debian), and `bpy` 5.3 and Pillow for Python. Then, from the top of the repository:

```sh
mkdir -p case/build
openscad -D 'part="base"' -o case/build/base.stl case/enclosure.scad
openscad -D 'part="lid"' -o case/build/lid.stl case/enclosure.scad
python case/screen.py case/build/screen.png
python case/studio.py -- case/build complete exploded
```

## Open questions

1. **Library view.** The waveform skin has no library. Turning BROWSE needs to bring up a full Mixxx view and then go back, which has not been tried.
