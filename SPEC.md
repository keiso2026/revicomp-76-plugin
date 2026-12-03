# ReviComp 76 - Specification v0.1 (draft)

Status: APPROVED by the user on 2026-12-03 ("おすすめのまま作って" -
recommended plan as-is, confirming ALL mode in v1.0 and 2x
oversampling on the saturation stage only). v1.0.0 source implemented
and verified locally on Linux (build succeeded, all 23 DSP test
checks passed) on 2026-12-03. GitHub upload / Mac build PENDING:
the GitHub connector was not connected in the build environment, so
the parent agent is to create keiso2026/revicomp-76-plugin (Public)
via the signed-in browser route and run Actions Run #1.
Split from the combined "Simple Vintage Comp" draft: the user
decided on 2026-12-03 that FET (1176-type) and Opto (LA-2A-type)
compressors have different uses and must be separate plugins, named
ReviComp 76 and ReviComp 2A. Series name: ReviComp.
Date: 2026-12-03

## 1. Basic Information
- Name: ReviComp 76
- Series: ReviComp (compressor series)
  - Other member: ReviComp 2A (code RC2A, LA-2A type, separate plugin / separate side chat)
- Type: FET compressor effect (1176 type). The product name and GUI do
  NOT use "1176" or "Universal Audio" / "UA" (trademarks); the 1176 is
  the sonic model only, mentioned only in this internal specification.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: RC76 (proposed)
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
  (macos-15-intel; if that runner fails to start, do not re-queue the
  same runner indefinitely)
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later,
  fixed in both CMakeLists.txt (before project()) and the workflow;
  verified with vtool after the build. An empty/unparseable vtool
  result counts as unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID (proposed): com.keiso.revicomp76
- Repository (proposed): keiso2026/revicomp-76-plugin (Public, needed
  for free GitHub Actions builds)
- Version display: small version label in the bottom-right corner of
  the GUI, taken from the project version definition (no hard-coded copy)
- Licence: AGPLv3 from the start (LICENSE file and README licence
  section, same as all other keiso plugins)

## 2. What is modelled from the 1176
- Gain reduction element is a FET (transistor). Extremely fast attack,
  20-800 microseconds, so it grabs transients hard. That speed is the
  character, not a side effect.
- Threshold is fixed; turning Input up drives the signal harder into
  the fixed threshold, so more compression. This is the hardware's
  operating method and is kept as-is.
- Ratio is switched by push-buttons: 4 / 8 / 12 / 20.
- ALL mode (all ratio buttons in, "British mode"): ratio curve and
  detector behaviour go unstable in the hardware; reproduced as an
  aggressive, heavily distorting compression mode. This is a signature
  1176 sound, so it is in v1.0 (recommended in the combined draft).
- Part of the sound is circuit colouration: FET + output transformer
  style saturation after the gain reduction stage, slightly strong.
- Use case (why this is a separate plugin from the 2A): drums,
  percussive sources, aggressive vocal presence, parallel smash.
  Fast and forward, not smooth levelling.

## 3. Signal flow / DSP
```
Input -> Input gain (drives fixed threshold)
      -> FET level detector (very fast attack / release smoothing)
      -> Gain reduction (ratio buttons / ALL)
      -> GR meter (VU-like ballistics, not peak)
      -> Saturation stage (FET-style, 2x oversampled - see below)
      -> Mix (dry/wet, default 100 %) -> Output -> Out
```
- Detector: feedforward, hardware-style. Attack 20-800 us,
  Release 50-1100 ms.
- Saturation: only the saturation stage is 2x oversampled (not the
  whole signal path) to suppress aliasing while keeping CPU low.
  This was recommended in the combined draft and is kept in v1.0.
- Stereo: stereo in / stereo out, linked gain reduction (link fixed;
  no link switch in v1.0). Mono in is handled as dual-mono GR.
- Sample rates: 44.1 kHz to 192 kHz (coefficients / oversampling
  recomputed per rate).
- Latency: reported honestly if the oversampler adds latency
  (compensated / reported to host, not hidden).
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).
- Parameter smoothing: Input / Mix / Output smoothed over a few ms
  so moving them while playing does not click.

## 4. Parameters
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Input | 0-100 % | 40 % | Drives fixed threshold; higher = deeper compression |
| Attack | 20-800 us (log) | 200 us | Knob direction is honest: clockwise = longer time (hardware is reversed; we do NOT copy that) |
| Release | 50-1100 ms (log) | 200 ms | |
| Ratio | 4 / 8 / 12 / 20 buttons | 4 | Push-button style, one at a time |
| ALL | ON / OFF | OFF | All-buttons-in mode; exclusive behaviour defined in code (overrides ratio) |
| Mix | 0-100 % | 100 % | Lower for parallel compression |
| Output | -24 to +24 dB | 0 dB | Make-up / trim |
| ON/OFF | - | ON | 40 ms crossfade |
| GR meter | 0 to -20 dB approx. | - | Gain reduction display, VU-like ballistics |

Not in v1.0: external sidechain input, sidechain high-pass, stereo
link switch, Attack/Release auto modes. Candidates for v1.1.

## 5. Presets (10 or more from v1.0 - standing user rule)
Factory presets, applied only on selection:
1. Init - Ratio 4, Input 40 %, Attack 200 us, Release 200 ms
2. Vocal Presence - Ratio 4, medium Input, Attack ~300 us, Release ~200 ms
3. Vocal Aggressive - Ratio 8, higher Input, fast Attack
4. Drum Smash - ALL ON, fast Attack, medium Release, Mix ~60 % (parallel)
5. Drum Room Punch - Ratio 20, fast Attack, fast Release
6. Bass Tighten - Ratio 8, Attack ~400 us (lets the pluck through)
7. Acoustic Guitar - Ratio 4, light Input, Attack ~500 us
8. Electric Guitar Crunch - Ratio 12, medium-high Input
9. Snare Crack - Ratio 20, Attack ~100 us, Release ~100 ms
10. Parallel Pop Vocal - Ratio 4, deep Input, Mix 50 %
11. Limiter Wall - Ratio 20, fastest Attack, fastest Release
12. Gentle Levelling - Ratio 4, light Input, slow Attack / Release

Plus the series-standard features (standing user rule, 2026-12-03):
- User presets: save current settings under a user-given name, shown
  in the same preset menu below a separator as "User: <name>", with
  save / delete. Stored as one JSON file per preset in the user's
  application data folder under keiso/ReviComp 76/User Presets.
  No file IO on the audio thread.
- A/B comparison: two snapshots A and B, edits auto-kept in the
  selected side, one-button toggle, A->B copy button, contents stored
  in the plugin state so they survive DAW project save/load.

## 6. GUI (draft)
```
        ReviComp 76                         [ ON/OFF ]
        Preset [________ v]   [A] [->] [B]   GR [======----] -6 dB

        [ Input ] [ Attack ] [ Release ]
        Ratio  [4] [8] [12] [20] [ALL]

        [ Mix ]               [ Output ]
                                            v1.0.0
```
- Title: "ReviComp 76" only (no developer name, no "1176").
- Window size to be fixed at implementation and verified
  arithmetically so nothing overflows (FM Synth lesson).
- GR meter always visible. Ratio / ALL are push-buttons, not a combo box.

## 7. Confirmed decisions (2026-12-03)
1. FET and Opto are SEPARATE plugins (user decision, this date).
   This plugin is only the 1176 type.
2. Name is ReviComp 76, series ReviComp. Code RC76 (proposed).
3. Dedicated side chat for this plugin only.

## 8. Open points carried from the combined draft
- ALL mode in v1.0: recommended YES (signature sound) - included
  above; user approval of this spec confirms it.
- 2x oversampling on the saturation stage only: recommended YES -
  included above; user approval of this spec confirms it.

## 9. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- DSP sanity checks: GR actually increases with Input, Attack time
  measurably changes transient GR, ALL mode is more aggressive than
  Ratio 20, bypass is dry-only, no divergence / NaN, saturation
  aliasing check with/without oversampling.
- GUI layout budget verified arithmetically before the Mac build.
- Mac build on GitHub Actions; vtool minos reported separately for
  Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user is still required after delivery; do not call
  the plugin finished before that confirmation.
