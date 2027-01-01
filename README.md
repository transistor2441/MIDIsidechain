# MIDIsidechain

![MIDIsidechain tile](docs/images/tile.png)

**MIDI-triggered sidechain curves for Akai MPC standalone**, by transistor2441.
Version **0.2.1** · MPC Plugin SDK **1.2** · MIT licence · [Français](README.fr.md)

> **In development.** Tested on an **MPC Live III** (Gen 2, 64-bit), where it works. The 32-bit build for Gen 1 MPCs is included but has
> not been tried on a machine. Some details have not been measured: see [Not measured yet](#not-measured-yet).

**[Download the latest version](https://github.com/transistor2441/MIDIsidechain/raw/main/download/midisidechain-0.2.1-mpc.zip)** · **[User manual](docs/MANUAL.md)**

A trigger note (**C-2** by default) starts a ducking curve. While the curve runs, the plugin sends a **MIDI Control
Change** whose value follows it, on its own MIDI port called **MIDIsidechain**. The MPC lists that port as a MIDI
input, like a USB keyboard. Map the CC with **MIDI Learn** to a track volume, or to anything else MIDI Learn reaches
(insert effect parameters, sends, plugin parameters), and every kick ducks it: sidechain without an audio key, with
the curve you choose.

![The CURVE page](docs/images/page-curve.png)

*The CURVE page with the default settings (Exp, 1/4): the curve over one bar at the MPC's tempo, then the shape and
timing controls. Picture drawn by the SDK's preview tool from the built plugin, with the graph the plugin computes.*

## Requirements

- A standalone MPC with **MPC OS 3.10.1** or later: MPC Live III, XL (64-bit) or MPC X, Live, Live II, One, Key 61,
  Key 37, Force (32-bit). Tested on: **MPC Live III** only.
- **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support** on.
- It is an **instrument** plugin (only instruments receive MIDI notes), so it does **not** run on the MPC Sample.
- **Not for the MPC desktop software**: its MIDI port is a Linux (ALSA) port, which exists only on standalone MPCs.

## Install

1. Download [`midisidechain-0.2.1-mpc.zip`](https://github.com/transistor2441/MIDIsidechain/raw/main/download/midisidechain-0.2.1-mpc.zip) and unzip it.
2. Copy the folder `transistor2441 - VST - MIDIsidechain` into a folder called `VST2 Plugins` at the top of a drive
   the MPC uses (internal drive, SSD, SD card or USB drive).
3. Restart the MPC. MIDIsidechain appears under **External Plugins** in Sounds mode, with its own tile.

To update, copy the new folder over the old one.

## Quick start: duck a bass with the kick

1. Load MIDIsidechain on a new plugin track and put a **C-2** wherever the kick plays.
2. In **Preferences → MIDI / Sync**, turn **Control** on for the input **MIDIsidechain**.
3. Open MIDI Learn, choose the bass track's **volume**, tap **LEARN**, then switch **Test** on in the plugin.
4. On the **LEVEL** page, set **Max** for the normal volume and **Min** for how far it drops.
5. On the **CURVE** page, choose the shape and the length.

**Every control, the curves, recipes and troubleshooting are in the [user manual](docs/MANUAL.md).**

## Limits

- Standalone MPCs only (ALSA port). Not in the MPC desktop software.
- 7-bit CC only (no 14-bit, no NRPN).
- One trigger note and one CC per instance; use more instances for more curves.
- The graph shows one bar at full velocity; it does not show Vel Sens or the exact note-off in Held mode.
- The port route is not official (see [How it works](docs/MANUAL.md#how-it-works)).

## Not measured yet

The plugin works on an MPC Live III. These details have not been checked one by one; reports are welcome in the
[issues](https://github.com/transistor2441/MIDIsidechain/issues), with your MPC model and OS version.

- [ ] The port appears in Preferences → MIDI / Sync, and MIDI Learn accepts its CC.
- [ ] No zipper noise on track volume; how much the MPC smooths MIDI-learned changes.
- [ ] Real delay between the kick and the duck (record the output and measure).
- [ ] Two instances: ports "MIDIsidechain" and "MIDIsidechain 2"; routing kept after reloading the project.
- [ ] The graph redraws while a knob turns, and its 48 parameters write no automation while recording.
- [ ] The switch captions (ms / Sync, One Shot / Held, Off / Key Tone), the tile and the Track Edit icon show.
- [ ] CPU: about 0.01 % of a block in the host simulator on a desktop CPU; check the MPC's CPU meter.

## Build and test

Needs **MPC Plugin SDK 1.2** or later (1.1 does not draw the switch captions). From the SDK root:

```
python3 tools/build.py plugins/MIDIsidechain              # arm32 + arm64 for the MPC, plus a native test build
.sdk-tools/host_sim plugins/MIDIsidechain/build/native/midisidechain.so test --notes 0 --playing
python3 tools/preview_ui.py plugins/MIDIsidechain         # PNGs of the pages in build/preview/
python3 tools/package.py plugins/MIDIsidechain            # dist/midisidechain-<version>-mpc.zip

# the plugin's own tests
g++ -std=c++17 -O1 -DMIDISC_TEST -Iframework -Iplugins/MIDIsidechain/src plugins/MIDIsidechain/tests/curve_test.cpp -ldl -lpthread -o /tmp/curve_test
/tmp/curve_test /tmp                                        # 36 checks: curves, MIDI filter, velocity, Held, graph = engine
g++ -std=c++17 -Iplugins/MIDIsidechain/src plugins/MIDIsidechain/tests/layout_test.cpp -o /tmp/layout_test && /tmp/layout_test
                                                            # ALSA event layout vs the real headers (needs libasound2-dev)

# pictures
python3 plugins/MIDIsidechain/art.py                       # assets/graph_*.png (page graph)
python3 tools/make_tile.py plugins/MIDIsidechain --background plugins/MIDIsidechain/tile_src/pump.png --dim 0.25
python3 plugins/MIDIsidechain/docs/make_images.py          # docs/images/ (after build.py)
```

The host simulator reports one warning, "instrument produced silence": expected, the plugin is silent unless Aud Out
is Key Tone.

## Project files

| Path | What it is |
|---|---|
| `src/MIDIsidechain.cpp` | The plugin: parameters, envelope, MIDI filter, CC queue, worker thread, graph. |
| `src/alsa_seq_lite.h` | The ALSA sequencer port, loaded at run time. |
| `ui.json` | The three pages (CURVE, LEVEL, MIDI) and the graph pictures. |
| `art.py`, `assets/` | The graph pictures: background and the 25-frame column. |
| `browser_images/`, `tile_src/` | Sounds mode tile and Track Edit icon, and the picture they are made from. |
| `tests/curve_test.cpp` | Plays trigger notes and checks the CC values sent and the graph. |
| `tests/layout_test.cpp` | Checks `alsa_seq_lite.h` against the real ALSA headers. |
| `tests/graph_dump.cpp` | Prints the graph columns for given settings (used by `docs/make_images.py`). |
| `docs/MANUAL.fr.md` | User manual in French. |
| `docs/make_images.py`, `docs/images/` | The pictures in this README. |
| `CHANGELOG.md` | Versions. |

Parameter ids and order are permanent: new parameters go at the end (projects store them by position).

## Licence

MIT. No code copied from other plugins. The ALSA port approach follows the one documented by the Open MPC project.
