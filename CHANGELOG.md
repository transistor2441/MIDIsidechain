# Changelog

## 0.2.1 (1 January 2027)
- **Q-Links** on lists and switches turn as a plain knob: each value takes an equal share of the travel, the value always sits exactly on one and never jumps back and forth, and the MPC is told the new value (the data wheel goes the same way). Built with the SDK framework's Q-Link rule (transistor2441/mpc-plugin-builder-sdk, branch `transistor2441`).

## 0.2.0 (17 December 2026)

Built with MPC Plugin SDK 1.2.

- **Graph** of the curve over one bar on the CURVE and LEVEL pages, following every setting and the MPC's tempo
  (48 read-only parameters G01..G48, appended after the 0.1 parameters).
- **Min** and **Max** thresholds (formerly Duck Val and Rest Val; same ids, so projects keep their values).
  Min above Max turns the curve upside down.
- Pages reorganised: **CURVE** (shape and timing), **LEVEL** (thresholds, depth, velocity, trigger mode, audio out,
  test), **MIDI** (input, output, port).
- Switch captions (ms / Sync, One Shot / Held, Off / Key Tone) now show on the MPC: the SDK 1.1 UI generator left
  them unbound.
- Larger buttons and faders and lighter text (SDK 1.2 UI kit).
- **Sounds mode tile** and **Track Edit icon**.
- `plugin.json` records the SDK version; plugin version 0.2.0.
- Documentation: README rewritten with pictures of the real pages, French user guide (`docs/GUIDE-FR.md`), pictures
  generated from the plugin (`docs/make_images.py`, `tests/graph_dump.cpp`).
- Tests: the graph is checked against the CC values the engine sends (36 checks in all).

## 0.1 (17 December 2026)

First prototype, built with MPC Plugin SDK 1.1.

- Trigger note (C-2 by default, any or one channel, Learn), six curves (Linear, Exp, Log, S-Curve, Sine, Gate) with
  Tension, Attack, Hold, length in ms or synced to the tempo, Depth, velocity sensitivity, One Shot or Held.
- CC (channel and number selectable) sent on the plugin's own ALSA MIDI port "MIDIsidechain", for MIDI Learn.
- Test button, optional key tone on the audio output for Mother Ducker, seven built-in programs.
