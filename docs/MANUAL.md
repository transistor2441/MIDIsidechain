# MIDIsidechain: user manual

**English** · [Français](MANUAL.fr.md) · [Back to the README](../README.md)

Version 0.2.1. MIDIsidechain is **in development**: settings can still change. Tested on an MPC Live III only.

## Controls that are easy to confuse

| These | Difference |
|---|---|
| **Min, Max** / **Depth** | Min and Max are the two ends of the CC: ducked and at rest. Depth is how much of that distance a hit covers. |
| **Hold** / **Trig Mode: Held** | Hold is a fixed time at the bottom. Held stays down for as long as the note is held. |
| **Length** / **Len Sync** | The same length, in ms or as a note value. Len Mode chooses which one counts and shows. |
| **In Ch, In Note** / **Out Ch, Out CC** | What starts the curve / where the curve is sent. |
| **Learn** (MIDI page) / the MPC's **MIDI Learn** | Learns the trigger **note** / links the **CC** to a volume or another target. |
| **Test** | Fires one curve without a note. It is the way to send a CC during the MPC's MIDI Learn. |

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

![The LEVEL page](images/page-level.png)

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

![The MIDI page](images/page-midi.png)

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

![The six curves](images/curves.png)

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
