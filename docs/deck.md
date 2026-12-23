# The deck

A first prototype. It has run with real Mixxx on x86 Linux, with a stand-in for the FLX4 and a mouse instead of fingers. **It has not run on a Pi, with a real FLX4 or on a touchscreen.**

![The deck running](assets/deck.png)

## Set up the Pi

You need the Pi with its own power supply, a screen, a mouse and keyboard, and the FLX4. No touchscreen is needed: the mouse works as one finger.

1. Use 64-bit Raspberry Pi OS with desktop (Debian 13).
2. Switch the desktop to X11: `sudo raspi-config`, **Advanced Options**, **Wayland**, **X11**, then reboot.
3. Sign in to GitHub and get the code. This repository is private.

   ```sh
   sudo apt update && sudo apt install -y git gh
   gh auth login && gh auth setup-git
   git clone --recurse-submodules --shallow-submodules https://github.com/AxelMcKenna/afx-standalone.git
   cd afx-standalone
   pi/deck.sh install
   ```

4. Plug in the FLX4 and run `pi/deck.sh run` in a terminal on the Pi's own desktop, not over SSH. The first time, Mixxx opens on its own: choose your music folder, enable the DDJ-FLX4 under **Options, Preferences, Controllers**, and close it. The deck then starts by itself.

Ctrl-C in that terminal stops it. `pi/deck.sh autostart on` starts it at login. The deck keeps its own Mixxx settings and library in `~/.config/afx-deck`, so a normal Mixxx setup is left alone.

## Use it

| Control | What it does |
| --- | --- |
| Effects | Tap to turn on, tap again to turn off. Turn up DEPTH, or you will hear little. Moving DEPTH also turns the effect on. |
| Sliders | Drag from anywhere on them. They never jump to your finger. |
| Drums | Tap a drum to play it. Touch the strip to repeat it at that length. HOLD keeps it going after you let go. |
| Bass Kill | Tap for no bass, tap again to bring it back. |
| Release | Pull down, then let go. Letting go also ends the effect, the drums and Bass Kill. |
| BROWSE on the FLX4 | Shows the library under the waveforms. It closes when you press LOAD, or after 10 seconds without turning. |
| MENU | Tempo, quantize, bypass, release style, drum level, library and power off. ALL OFF stops every effect and drum. |

MENU reads **CLIP** in red when our output is too loud, and **CHECK** when sound has dropped out since you last opened it.

## If something goes wrong

| You see | Do this |
| --- | --- |
| Dropouts, or CHECK keeps coming back | Start it with `AFX_FRAMES=512 pi/deck.sh run` |
| No sound from the FLX4 | Read the terminal: it should list `link afx-1000:out_1 -> ...FLX4...`. If not, unplug and reconnect the FLX4. |
| BROWSE does not open the library | Use MENU, LIBRARY. Then check that the FLX4 is enabled in Mixxx. |
| A portrait screen is upside down | `AFX_ROTATE=left pi/deck.sh run` |
| The first-time steps need repeating | Delete `~/.config/afx-deck/mixxx/.ready` and run it again |

## How it fits together

```text
FLX4 --MIDI--> Mixxx --4 channels--> afx-deck --4 channels--> FLX4
                                     1-2 effects
                                     3-4 headphones, delayed 32 samples to match
```

- `afx-deck` is the panel and the engine. It covers the bottom 380 pixels of a full-screen Mixxx and never takes the keyboard focus, because Mixxx ignores BROWSE without it.
- `afx-router` makes every audio connection. If `afx-deck` crashes, it connects Mixxx straight to the FLX4 until the panel is back.
- `pi/deck.sh` starts both, starts Mixxx, and restarts whatever crashes.

Build and test on a desktop:

```sh
cmake -S . -B build/app -G Ninja && cmake --build build/app
ctest --test-dir build/app -j3 --output-on-failure
build/app/afx-deck --windowed
```

## Not done

- **Beat sync from Mixxx.** The effects follow the tempo they hear, or the one you tap.
- **Waveforms on the Pi.** Drawing them costs graphics time that has not been measured there.
