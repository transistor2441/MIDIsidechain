# MIDIsidechain

MIDI-triggered sidechain curves for Akai MPC standalone (target: MPC Live III), by transistor2441.

**Status: PROTOTYPE 0.2.0** (built with MPC Plugin SDK 1.2) - builds and passes the SDK host simulator and its own tests; **not yet tried on an MPC**.

## What it does

A trigger note (**C-2** by default) starts a curve. While the curve runs, the plugin sends a **MIDI Control Change**
whose value follows it, on its own MIDI port called **MIDIsidechain**. The MPC lists that port as a MIDI input, like a
USB keyboard: map the CC with **MIDI Learn** to a track volume (or any parameter MIDI Learn reaches: insert effect
parameters, sends, plugin parameters) and every kick ducks it.

![Curves](curves.png)

*The CC values the plugin actually sent in `tests/curve_test.cpp`: 120 BPM, a kick on every quarter, length 1/4.
Gate lasts the whole length, so at 1/4 with a kick on every beat it never opens: use it at 1/16 or 1/8.*

Why a port of its own: the MPC host discards MIDI that a plugin sends through the VST interface, and effect plugins
receive no MIDI at all (SDK `docs/host-contract.md`). So MIDIsidechain is an **instrument** (to receive the trigger
note) that publishes an **ALSA sequencer port** (to send the CC), the same route the Open MPC sequencers use. That
route is not part of Akai's official SDK and a future MPC OS could change it.

## Pages

The **CURVE** and **LEVEL** pages show the curve over **one bar** at the MPC's tempo, for a trigger at the start of
the bar (velocity 127): 48 columns, CC scale 0 / 64 / 127, beats 1-4. It follows every setting below, including Min,
Max and Depth (Held mode is drawn as a note released at once). The graph is redrawn by the plugin through 48 read-only
parameters (G01..G48) that the page pictures follow.

**CURVE** (shape and timing)

| Control | Range | What it does |
|---|---|---|
| Curve | Linear, Exp, Log, S-Curve, Sine, Gate | Shape of the return from ducked to rest. Exp: fast return, long tail. Log: stays down, returns late. Gate: fully ducked for the whole length, then open at once. |
| Tension | -100..+100 | Bends the curve in time: below 0 it returns sooner, above 0 it stays ducked longer. No effect on Gate. |
| Attack | 0..200 ms | Ramp from the current value to fully ducked (2 ms by default, against clicks). |
| Hold | 0..1000 ms | Stays fully ducked before the return (One Shot only). |
| Len Mode | ms / Sync | Which length is used: a time in ms, or a note value at the MPC's tempo. |
| Length / Len Sync | 10..4000 ms / 1/64..1 Bar | Total length: attack + hold + return. Only the one Len Mode selects is shown. |

**LEVEL** (thresholds and dynamics)

| Control | Range | What it does |
|---|---|---|
| Min | 0..127 | Low threshold: the CC value when fully ducked (0.1 called it Duck Val). |
| Max | 0..127 | High threshold: the CC value at rest, sent again whenever it changes (0.1: Rest Val). Min above Max turns the curve upside down (a curve that opens a filter, for example). |
| Depth | 0..100 % | How far from Max towards Min a hit goes. |
| Vel Sens | 0..100 % | 0: every hit ducks fully. 100: depth follows velocity. |
| Trig Mode | One Shot / Held | One Shot: the length decides. Held: ducked as long as the note is held, then returns over the length. |
| Aud Out | Off / Key Tone | Key Tone: the curve as a 55 Hz tone on the plugin's audio output, to feed the MPC's **Mother Ducker** (Mother Ducker Input on this track) if MIDI Learn cannot use the port. |
| Test | On/Off | Fires the curve once (switches itself off). Use it while MIDI Learn is listening. |

**MIDI**

| Control | Range | What it does |
|---|---|---|
| In Ch | Omni, 1..16 | Channel of the trigger note. |
| In Note | C-2..G8 | Trigger note (MPC naming: 0 = C-2, 60 = C3). |
| Learn | On/Off | The next note played becomes In Note. |
| Out Ch | 1..16 | Channel of the CC sent. |
| Out CC | 0..119 | Number of the CC sent (20 by default, an unassigned CC). |
| Port | read only | `OK client:port` when the MIDI port is open, `No port` if it could not be created. |
| Test | On/Off | As on LEVEL. |

Built-in programs: Pump 1/4, Tight 1/8, Smooth 1/4, Late 1/2, Gate 1/16, Vel Duck, Held Duck. They set only the curve
settings (the first 10 parameters), never Min, Max or the MIDI page.

## Sounds mode tile and Track Edit icon

`browser_images/soundsmode.png` and `trackedit.png` (SDK 1.2): the pumping curve in the plugin's amber, made with
`python3 tools/make_tile.py plugins/MIDIsidechain --background plugins/MIDIsidechain/tile_src/pump.png --dim 0.25`.

## Desktop software

Not built for the MPC 3 desktop software (`--desktop`, new in SDK 1.2) on purpose: the MIDI port is an ALSA port,
which exists only on the standalone MPCs (Linux). On a Mac or PC the plugin would load but show `No port` and send
nothing. A desktop version would need a CoreMIDI (macOS) / Windows MIDI port instead.

## Setting it up on the MPC

1. Copy `transistor2441 - VST - MIDIsidechain` into the `VST2 Plugins` folder of a drive. MPC OS **3.10.1** or later,
   with **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support** on.
2. Make a **plugin track** with MIDIsidechain. Put the trigger notes on it (C-2), or send your dedicated MIDI track to
   it. The plugin makes no sound (unless Aud Out = Key Tone).
3. **Preferences → MIDI / Sync**: the port **MIDIsidechain** should be listed as an input. Turn **Control** on for it
   (MIDI Learn only listens to inputs set to Control).
4. **MIDI Learn**: choose the target (e.g. the bass track's volume), tap LEARN, then switch **Test** on in MIDIsidechain
   (or play a kick). The CC is learned.
5. Calibrate: MIDI Learn spreads 0..127 over the whole volume range (-inf .. +6 dB), with no range setting. Set
   **Max** to the value where the track sits at the level you want (try 100 first and adjust by ear or by
   watching the fader), and **Min** to the lowest level.

For several targets, map the same CC to several parameters, or add a second MIDIsidechain (its port is named
"MIDIsidechain 2") with another CC and another curve.

## Timing

- The trigger is sample-accurate inside the audio block. The value is worked out every 32 samples (0.7 ms) and sent
  only when it changes, by a worker thread that wakes every 0.5 ms (the audio thread never makes a system call).
- What the MPC receives is about one audio block late at most (2.9 ms at 128 samples), plus however MIDI Learn applies
  it. If the duck feels late, move the trigger notes a little earlier (e.g. with the track's timing shift).
- 7-bit CC: 128 steps. A deep, slow duck can show small steps (zipper) if the MPC does not smooth MIDI-learned
  volume changes. To check on the hardware.

## To check on the MPC (not testable here)

- [ ] The port appears in Preferences → MIDI / Sync and MIDI Learn accepts its CC.
- [ ] No zipper noise on track volume; how much smoothing the MPC applies.
- [ ] Real delay between the kick and the duck (record the output and look at it).
- [ ] Two instances: "MIDIsidechain" and "MIDIsidechain 2", and the MPC keeps the routing after a project reload.
- [ ] The graph redraws when a setting changes (the plugin updates 48 read-only parameters; check that this does
      not write automation while recording, and that it stays smooth while a knob turns).
- [ ] CPU: the host simulator shows about 0.01 % of a block on a desktop CPU; the worker thread wakes 2000 times a
      second, which should be negligible.

## Build and test

Needs **SDK 1.2** or later: the 1.1 UI generator leaves the segment captions of the switches (ms / Sync, One Shot /
Held, Off / Key Tone) unbound, and the MPC does not draw them.


```
python3 tools/build.py plugins/MIDIsidechain               # MPC (arm32 + arm64) + native test build
.sdk-tools/host_sim plugins/MIDIsidechain/build/native/midisidechain.so test --notes 0 --playing
g++ -std=c++17 -O1 -DMIDISC_TEST -Iframework -Iplugins/MIDIsidechain/src plugins/MIDIsidechain/tests/curve_test.cpp -ldl -lpthread -o /tmp/curve_test
/tmp/curve_test /tmp                                         # 36 checks (curves, MIDI, graph = engine), writes CSVs
python3 plugins/MIDIsidechain/art.py                         # redraws assets/graph_*.png (needs Pillow)
g++ -std=c++17 -Iplugins/MIDIsidechain/src plugins/MIDIsidechain/tests/layout_test.cpp -o /tmp/layout_test && /tmp/layout_test   # needs libasound2-dev
```

`libasound` is not linked (the SDK validator allows only libc, libm, libpthread, libdl, librt): `src/alsa_seq_lite.h`
opens `libasound.so.2` with `dlopen` at run time. `tests/layout_test.cpp` checks its event layout against the real ALSA
headers, byte for byte.

## Licence

MIT. No code copied from other plugins; the ALSA port approach follows the one documented by the Open MPC project.
