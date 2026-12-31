# MIDIsidechain

**MIDI-triggered sidechain curves for Akai MPC standalone**, by transistor2441.
Version **0.2.0** · MPC Plugin SDK **1.2** · MIT licence · Guide en français : [docs/GUIDE-FR.md](docs/GUIDE-FR.md)

> **Tested on an MPC Live III** (Gen 2, 64-bit), where it works. The 32-bit build for Gen 1 MPCs is included but has
> not been tried on a machine. Some details have not been measured: see [Not measured yet](#not-measured-yet).

**[Download the latest version](https://github.com/transistor2441/MIDIsidechain/raw/main/download/midisidechain-0.2.0-mpc.zip)**

A trigger note (**C-2** by default) starts a ducking curve. While the curve runs, the plugin sends a **MIDI Control
Change** whose value follows it, on its own MIDI port called **MIDIsidechain**. The MPC lists that port as a MIDI
input, like a USB keyboard. Map the CC with **MIDI Learn** to a track volume, or to anything else MIDI Learn reaches
(insert effect parameters, sends, plugin parameters), and every kick ducks it: sidechain without an audio key, with
the curve you choose.

![The CURVE page](docs/images/page-curve.png)

*The CURVE page with the default settings (Exp, 1/4): the curve over one bar at the MPC's tempo, then the shape and
timing controls. Picture drawn by the SDK's preview tool from the built plugin, with the graph the plugin computes.*

## Contents

- [Requirements](#requirements)
- [Install](#install)
- [Quick start: duck a bass with the kick](#quick-start-duck-a-bass-with-the-kick)
- [The pages](#the-pages)
- [The curves](#the-curves)
- [Built-in programs](#built-in-programs)
- [Recipes](#recipes)
- [How it works](#how-it-works)
- [Timing and resolution](#timing-and-resolution)
- [Limits](#limits)
- [Troubleshooting](#troubleshooting)
- [Not measured yet](#not-measured-yet)
- [Build and test](#build-and-test)
- [Project files](#project-files)

## Requirements

- A standalone MPC with **MPC OS 3.10.1** or later: MPC Live III, XL (64-bit) or MPC X, Live, Live II, One, Key 61,
  Key 37, Force (32-bit). Tested on: **MPC Live III** only.
- **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support** on.
- It is an **instrument** plugin (only instruments receive MIDI notes), so it does **not** run on the MPC Sample.
- **Not for the MPC desktop software**: its MIDI port is a Linux (ALSA) port, which exists only on standalone MPCs.

## Install

1. Download [`midisidechain-0.2.0-mpc.zip`](https://github.com/transistor2441/MIDIsidechain/raw/main/download/midisidechain-0.2.0-mpc.zip) and unzip it.
2. Copy the folder `transistor2441 - VST - MIDIsidechain` into a folder called `VST2 Plugins` at the top of a drive
   the MPC uses (internal drive, SSD, SD card or USB drive).
3. Restart the MPC. MIDIsidechain appears under **External Plugins** in Sounds mode, with its own tile.

To update, copy the new folder over the old one.

![Sounds mode tile and Track Edit icon](docs/images/tile.png)

## Quick start: duck a bass with the kick

1. **Plugin track.** Make a new plugin track and load MIDIsidechain (Sounds mode → External Plugins). It makes no
   sound.
2. **Trigger notes.** Put a **C-2** wherever the kick plays: on this track, or on your dedicated MIDI track sent to
   it. Another note: **MIDI** page → **Learn** on, play the note.
3. **Enable the port.** **Preferences → MIDI / Sync**: the input **MIDIsidechain** should be listed. Turn **Control**
   on for it (MIDI Learn listens only to inputs set to Control).
4. **MIDI Learn.** Open MIDI Learn, choose the target (the bass track's **volume**), tap **LEARN**, then switch **Test**
   on in MIDIsidechain (LEVEL or MIDI page). The plugin fires one curve; the MPC learns **CC 20**.
5. **Set the levels.** MIDI Learn maps CC 0..127 to the whole volume range (-inf .. +6 dB) and cannot be limited. On
   the **LEVEL** page set **Max** so the bass sits where you want it between kicks (start at 100, adjust by ear or by
   watching the fader), and **Min** to how far it drops on the kick.
6. **Shape it.** On the **CURVE** page choose the curve and the length; the graph shows the result over one bar.

## The pages

The **CURVE** and **LEVEL** pages show the curve over **one bar** at the MPC's tempo, for a trigger at the start of the
bar at full velocity: 48 columns, CC scale 0 / 64 / 127, beats 1 to 4. The graph follows every setting of both pages.
**Held** mode is drawn as a note released at once. Vel Sens is not drawn (full velocity).

### CURVE: shape and timing

| Control | Values | What it does |
|---|---|---|
| **Curve** | Linear, Exp, Log, S-Curve, Sine, Gate | Shape of the return from ducked to rest (see [The curves](#the-curves)). |
| **Tension** | -100 … +100 | Bends the return in time. Below 0: returns sooner. Above 0: stays down longer. No effect on Gate. |
| **Attack** | 0 … 200 ms | Ramp from the current value down to fully ducked. 2 ms by default, so the drop does not click. |
| **Hold** | 0 … 1000 ms | Stays fully ducked before the return starts. One Shot only. |
| **Len Mode** | **ms** / **Sync** | ms: the length is a time. Sync: the length is a note value at the MPC's tempo. |
| **Length** | 10 … 4000 ms | Total length (attack + hold + return), shown when Len Mode = ms. |
| **Len Sync** | 1/64 … 1 Bar (with triplets T and dotted D) | Total length, shown when Len Mode = Sync. |

### LEVEL: thresholds and dynamics

![The LEVEL page](docs/images/page-level.png)

*LEVEL with S-Curve, 1/2, Min 30, Max 110, Depth 80 %: the curve never goes below about 46 because Depth is 80 %.*

| Control | Values | What it does |
|---|---|---|
| **Min** | 0 … 127 | Low threshold: the CC value when fully ducked. |
| **Max** | 0 … 127 | High threshold: the CC value at rest, sent again as soon as it changes. With Min above Max the curve is upside down (it rises on the trigger). |
| **Depth** | 0 … 100 % | How far from Max towards Min a hit goes. |
| **Vel Sens** | 0 … 100 % | 0: every hit ducks fully. 100: depth follows the trigger's velocity. |
| **Trig Mode** | **One Shot** / **Held** | One Shot: the length decides. Held: stays ducked as long as the note is held, then returns over the length. |
| **Aud Out** | **Off** / **Key Tone** | Key Tone: the curve as a 55 Hz tone on the plugin's audio output, to drive the MPC's Mother Ducker (see [Recipes](#recipes)). |
| **Test** | On / Off | Fires the curve once and switches itself off. Use it with MIDI Learn. |

### MIDI: input and output

![The MIDI page](docs/images/page-midi.png)

*Drawn without an MPC, so Port reads "Opening". On the MPC it reads `OK` and two numbers, or `No port`.*

| Control | Values | What it does |
|---|---|---|
| **In Ch** | Omni, 1 … 16 | Channel of the trigger note. Omni: any channel. |
| **In Note** | C-2 … G8 | Trigger note. MPC naming: note 0 = C-2, 60 = C3. |
| **Learn** | On / Off | The next note played becomes In Note; Learn then switches off. |
| **Out Ch** | 1 … 16 | Channel of the CC sent. |
| **Out CC** | CC 0 … CC 119 | Number of the CC sent. CC 20 by default (not assigned to anything in the MIDI standard). |
| **Port** | read only | `OK client:port` when the MIDI port is open; `No port` if it could not be created. |
| **Test** | On / Off | As on LEVEL. |

## The curves

![The six curves](docs/images/curves.png)

*Each curve as the plugin's graph draws it, from the plugin's own code (`docs/make_images.py`). Gate is shown at 1/8:
it stays fully ducked for the whole length, so at 1/4 with a kick on every beat it would never open.*

| Curve | Character | Use |
|---|---|---|
| **Linear** | Even return. | Neutral, predictable. |
| **Exp** | Comes back fast, long soft tail. | The classic "pump": the default. |
| **Log** | Stays down, comes back late and fast. | Heavy, breathing pump. |
| **S-Curve** | Gentle at both ends. | Smooth, less audible ducking. |
| **Sine** | Quarter sine: gentle start, faster end. | Between Linear and Log. |
| **Gate** | Fully down for the length, then open at once. | Hard gating, chopped effects. |

## Built-in programs

| Program | Curve | Length | Notes |
|---|---|---|---|
| Pump 1/4 | Exp | 1/4 | The default. |
| Tight 1/8 | Exp, Tension -30 | 1/8 | Short, for fast kicks. |
| Smooth 1/4 | S-Curve | 1/4 | Depth 90 %, Attack 10 ms. |
| Late 1/2 | Log | 1/2 | Hold 20 ms. |
| Gate 1/16 | Gate | 1/16 | Hard gate. |
| Vel Duck | Linear | 1/4 | Vel Sens 100 %: softer hits duck less. |
| Held Duck | Exp | 150 ms release | Held mode: down while the note is held. |

Programs set only the curve settings (Depth to Trig Mode). They never change **Min**, **Max** or the **MIDI** page,
so your calibration and routing stay as they are.

## Recipes

- **Several tracks, one curve.** MIDI-learn the same CC on each track's volume.
- **Different curves per track.** Add a second MIDIsidechain on its own plugin track: its port is called
  **MIDIsidechain 2**. Give it another Out CC, then learn that CC on the other tracks. Enable Control for that port too.
- **Open a filter on the kick.** Set **Min** above **Max** (for example Min 110, Max 20) and learn the CC on a
  filter's cutoff: the curve rises on each trigger instead of falling.
- **Duck only on some kicks.** Use another note (Learn) or another channel (In Ch) for the kicks that should duck.
- **Fallback without MIDI Learn: Mother Ducker.** If the MPC does not let MIDI Learn use the port, set **Aud Out =
  Key Tone**, put **Mother Ducker Input** on the MIDIsidechain track and **Mother Ducker** on the tracks to duck, on
  the same bus number. The tone follows the curve, so Mother Ducker ducks with your curve. Keep the MIDIsidechain
  track's output out of the mix (send it to an unused output, or turn its level down after the Mother Ducker Input
  insert if the MPC routes it that way).

## How it works

```
trigger note ─► note filter (In Ch, In Note) ─► envelope: Attack → Hold → return (Curve, Tension, Length)
            value = Max + (Min − Max) × curve × Depth × velocity amount
            ─► sent as CC (Out Ch, Out CC) on the ALSA port "MIDIsidechain" ─► MPC MIDI input ─► MIDI Learn
```

- The MPC host discards MIDI that a plugin sends through the VST interface, and effect plugins receive no MIDI (SDK
  `docs/host-contract.md`). So MIDIsidechain is an **instrument** (it receives the trigger notes) that opens its own
  **ALSA sequencer port** (to send the CC). This is the route the Open MPC sequencers use. **It is not part of Akai's
  official SDK**, and a future MPC OS could change it.
- `libasound` is not linked (the SDK allows only libc, libm, libpthread, libdl, librt). `src/alsa_seq_lite.h` opens
  `libasound.so.2` at run time. If that fails, the plugin still loads and shows `No port`.
- The audio thread never makes a system call: it puts each CC change in a lock-free queue, and a worker thread sends it.
- The graph is 48 read-only parameters (G01 … G48, heights 0 … 24) that the worker thread updates when a setting or the
  tempo changes; each column of the picture follows one of them. They are not automatable.

## Timing and resolution

- The trigger is sample-accurate within the audio block. The curve is worked out every 32 samples (0.7 ms) and a CC is
  sent only when its value changes.
- What the MPC receives is at most about one audio block late (2.9 ms at 128 samples) plus 0.5 ms for the worker
  thread, plus however the MPC applies MIDI Learn. If the duck feels late, move the trigger notes slightly earlier.
- A CC has 128 steps. A deep, slow duck on volume could show small steps (zipper) if the MPC does not smooth
  MIDI-learned changes. Smaller steps: narrow the range (Min closer to Max) or use a shorter curve.

## Limits

- Standalone MPCs only (ALSA port). Not in the MPC desktop software.
- 7-bit CC only (no 14-bit, no NRPN).
- One trigger note and one CC per instance; use more instances for more curves.
- The graph shows one bar at full velocity; it does not show Vel Sens or the exact note-off in Held mode.
- The port route is not official (see [How it works](#how-it-works)).

## Troubleshooting

| Symptom | What to check |
|---|---|
| MIDIsidechain is not in Sounds mode | MPC OS 3.10.1+, Enable Enhancements and External Plugin Support on, the folder is directly in `VST2 Plugins`, the MPC was restarted. |
| Port shows `No port` | The ALSA port could not be created. Note the MPC model and OS version and report it. Fallback: Aud Out = Key Tone with Mother Ducker. |
| Port shows `OK` but MIDIsidechain is not in Preferences → MIDI / Sync | Restart the MPC with the project loaded; report it if it persists. |
| MIDI Learn learns nothing | **Control** on for the MIDIsidechain input; tap LEARN **before** switching Test on. |
| Nothing ducks | In Note and In Ch match your trigger notes (Learn); Depth above 0; Min different from Max; the learned CC is the Out CC. |
| The track is too loud or quiet between kicks | Adjust **Max**: MIDI Learn uses the whole volume range. |
| Steps or clicks on the volume | Attack 2 to 10 ms; a gentler curve; Min closer to Max. |
| Duck feels late | Move the trigger notes a few ms earlier. |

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
| `docs/GUIDE-FR.md` | User guide in French. |
| `docs/make_images.py`, `docs/images/` | The pictures in this README. |
| `CHANGELOG.md` | Versions. |

Parameter ids and order are permanent: new parameters go at the end (projects store them by position).

## Licence

MIT. No code copied from other plugins. The ALSA port approach follows the one documented by the Open MPC project.
