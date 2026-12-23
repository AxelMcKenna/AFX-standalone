# Design

A concept. The renders show intent, not a finished product.

![Assembled](assets/complete.jpg)

## Screen

![Screen](assets/screen.png)

| Area | Why it is there |
| --- | --- |
| Waveforms, top third | Always visible, because there is no laptop to look at |
| Left rail | Library, bypass, tempo, meters and power stay put in every view |
| Scene | Choose an effect on top, shape it underneath |
| X-Pad and Release | Along the edges your hands rest on |

- **White** means selected. **Yellow** means it is changing the sound now. Both also carry a bar, so state never depends on colour alone.
- Everything else is neutral grey, so the RGB waves are the only other colour: red for bass, green for mids, blue for highs.
- Touch targets are about 75 px (9 mm) or larger.
- Tap, Quantize and Nudge open from the Tempo tile.

## Waveforms

Mixxx draws them. `mixxx/AFXStrip` is an original skin with two waveforms and nothing else. To try it, copy it to `~/.mixxx/skins/` and pick it in Mixxx's preferences.

Tested with unmodified Mixxx 2.4.0 on x86 Linux: two tracks scrolling with beat grids in a 1188 x 256 window, with audio reaching the engine. Not tested: a Pi, Mixxx 2.5, or the strip beside our own screen.

## Case

`case/enclosure.scad` holds the dimensions. Its `hit_*` parts check that the main parts do not collide. Do not print it yet:

- Screen and cooler sizes are published figures. The Pi's port positions still need checking against the official drawing.
- The cooler's fan sits 3 to 6 mm below the screen, which may restrict its air.
- The display cable, its power lead and plug clearances are not modelled.
- The screen is held by tabs and the lid. Its real mounting holes are not used yet.

To render, install `bpy` 5.3 and Pillow, export the `base` and `lid` parts as STL files into one folder, then:

```sh
python case/screen.py out/screen.png
python case/studio.py -- out complete exploded
```

## Open questions

1. **Isolate.** The FLX4 already has LOW, MID and HI per deck. Replacing the panel with one BASS KILL button would free space for the waves and scenes, but would drop Cut/Add, Trans/Roll and Gate/Drive.
2. **Library view.** The waveform skin has no library. Switching between it and a full Mixxx view needs a design.
