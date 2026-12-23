# AFX Standalone

A self-contained effects unit for the DDJ-FLX4: a Raspberry Pi 4 Model B and a 7" touchscreen running Mixxx and the [AFX engine](https://github.com/AxelMcKenna/afx-engine). No laptop.

![Exploded view](docs/assets/exploded.jpg)

**Status: feasibility.** There is no app yet, and nothing here has run on a real Pi, FLX4 or touchscreen. The [Pi probe](docs/pi-probe.md) comes first, because it decides whether the design works.

| Path | Contents |
| --- | --- |
| [`docs/pi-probe.md`](docs/pi-probe.md), `pi/` | Audio and touch checks to run on the Pi |
| [`docs/design.md`](docs/design.md) | Screen layout, waveforms and open questions |
| `case/` | Case for a first test print, screen artwork and render script |
| `mixxx/AFXStrip` | Mixxx skin that shows only the two waveforms |
| `engine/` | The engine, pinned as a submodule |

```sh
git clone --recurse-submodules --shallow-submodules https://github.com/AxelMcKenna/afx-standalone.git
```

To move to a newer engine: `git submodule update --remote engine`, test, then commit the new pin.

This is proprietary; see [LICENSE](LICENSE). Mixxx is a separate program. It is not modified, linked or copied here.
