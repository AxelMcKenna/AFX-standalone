# Design

The renders show intent, not a finished product.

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

Drawn for a Raspberry Pi 4 Model B and the 7" Touch Display 2, using Raspberry Pi's own drawing of the board and 3D model of the display. This is a first test print: nothing has been printed or fitted yet.

| Print | How | Size |
| --- | --- | --- |
| `bracket`, twice | Flat | 38 x 80 x 3 mm |
| `lid` | Face down, as exported | 212 x 140 x 12 mm |
| `base` | Floor down | 212 x 137 x 61 mm |

Use PETG, 0.2 mm layers and three walls, with no supports. The bed has to be at least 220 x 220 mm.

**Print the brackets and lid first.** Fit the screen to them before spending time on the base. Raspberry Pi says its display dimensions are approximate.

You also need:

- 12 M2.5 x 6 mm screws: four for the Pi, four for the display, four from the brackets to the lid.
- 4 M3 x 10 mm screws for the lid.
- A 5 V, 40 x 40 x 10 mm fan with 4 M3 x 16 mm screws and nuts, and a stick-on heatsink up to 15 mm tall.
- Four 12 mm stick-on feet. The air comes in through the floor, so do not leave them off.

**Do not use longer screws in the display.** Through the 3 mm bracket, an M2.5 x 6 screw goes in 3 mm. At 3.5 mm it reaches the back of the panel.

To assemble:

1. Lay the lid face down and the display face down in it, with its ribbon socket on the same side as the Pi's USB ports once the lid is turned over.
2. Screw the brackets to the display, then to the lid posts, with the recessed holes facing you.
3. Fix the fan to the rear wall, blowing out.
4. Lower the Pi in about 10 mm to the right and forward, then slide it left and back onto its posts.
5. Connect the ribbon, the display power lead and the fan, then close the lid.

`case/check.sh` checks for collisions, plug clearance, that the Pi can be fitted, and at least 8 mm of height between the Pi and the screen.

What only the print can answer:

- **The ribbon.** The two sockets line up side to side but are 37 mm apart front to back. There is room for the ribbon to curve across, but its length is not published.
- **Cooling.** The airflow has not been tested.
- **Screw holes.** They are sized for screws to cut their own thread, which depends on the printer.

The headphone jack has no opening, because sound goes through the FLX4. The SD card can only be reached with the lid off.

To render, install OpenSCAD, the Inter font (`fonts-inter` on Debian), and `bpy` 5.3 and Pillow for Python. Then, from the top of the repository:

```sh
mkdir -p case/build
openscad -D 'part="base"' -o case/build/base.stl case/enclosure.scad
openscad -D 'part="lid"' -o case/build/lid.stl case/enclosure.scad
openscad -D 'part="bracket"' -o case/build/bracket.stl case/enclosure.scad
python case/screen.py case/build/screen.png
python case/studio.py -- case/build complete exploded
```

## Open questions

1. **Library view.** The waveform skin has no library. Turning BROWSE needs to bring up a full Mixxx view and then go back, which has not been tried.
