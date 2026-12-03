# ReviComp 76 - progress notes

- 2026-12-03: v1.0.0 project created at ~/workspace/vst-revicomp-76/
  - Spec v0.1 approved by the user the same day ("おすすめのまま
    作って"): ALL mode in v1.0 YES, 2x oversampling on the saturation
    stage only YES.
  - Vendor keiso, manufacturer Keis, plugin code RC76, bundle ID
    com.keiso.revicomp76, JUCE 8.0.10. GUI title "ReviComp 76" only;
    no "1176" / "Universal Audio" in product name or GUI.
  - DSP (Source/Comp76DSP.h + PluginProcessor.cpp): feedforward FET
    detector (attack/release envelope on the linked max of L/R;
    mono = dual-mono GR), fixed threshold -18 dB driven by Input
    (gain -6 dB at 0% .. +30 dB at 100%, +8.4 dB at the 40% default),
    ratio buttons 4/8/12/20, ALL mode = effective ratio 40 plus an
    extra aggressive term and a slight detector wobble. Saturation
    (tanh, drive 2.2, slightly strong) runs through
    juce::dsp::Oversampling at 2x - ONLY that stage; its latency is
    reported via setLatencySamples. Input/Mix/Output smoothed ~5 ms,
    ON/OFF ~40 ms crossfade with DSP running while bypassed.
    GR meter: processor-held value with VU-like ballistics
    (fast fall / slow return), editor ProgressBar + numeric label.
  - 12 factory presets per SPEC section 5 (Drum Smash = ALL + Mix
    60%, Parallel Pop Vocal = Mix 50%), applied only on selection
    (lastPreset pattern). User presets + A/B + A->B copy copied from
    the ReviVerb 480 pattern (Source/ParameterSnapshot.h, namespace
    rc76, folder keiso/ReviComp 76/User Presets, format string
    "ReviComp76UserPreset"); A/B persisted as ABState child of the
    APVTS state.
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 before project() and in the
    workflow; runner macos-15-intel; workflow
    .github/workflows/build-mac.yml carries the strict vtool minos
    step from ReviVerb 480 (FAILS on empty/unparseable; limits Intel
    10.13 / arm64 11.0), artifact name ReviComp76-macOS. YAML
    verified with PyYAML.
  - LICENSE: AGPL-3.0 full text, identical to the siblings
    (md5 eb1e647870add0502f8f010b19de32af). README in Japanese with
    install steps incl. xattr -dr com.apple.quarantine and DAW rescan.
  - GUI layout verified arithmetically (window 680x420, padding 16,
    content 648 wide): title 30 + gap 6 + selector 28 + gap 10 +
    row A 110 + gap 8 + ratio row 36 + gap 8 + row B 110 = 346 <= 388
    vertical. Selector row 436 <= 648; ratio row 460 <= 648; row A
    3 x 216 = 648; row B Mix 180 + GR 288 + Output 180 = 648.
    Version label in the bottom strip, from ProjectInfo.
- 2026-12-03: Local Linux build completed and verified.
  - Configure used the shared local JUCE source
    (FETCHCONTENT_SOURCE_DIR_JUCE -> vst-simple-exciter's
    _deps/juce-src, JUCE 8.0.10) and local X11 headers, same as the
    siblings; the shipped CMakeLists fetches JUCE 8.0.10 itself on
    GitHub Actions.
  - Build succeeded (exit 0): VST3 ("ReviComp 76.vst3", .so 5.0 MB),
    Standalone ("ReviComp 76") and ReviComp76Test all built. Code
    check only; it does not prove the macOS build.
  - DSP sanity tests: ALL 23 CHECKS PASSED.
    - GR: Input 20% -> -9.84 dB, Input 80% -> -26.04 dB (440 Hz
      sine at 0.5, ratio 4). GR is deep by design: the input gain
      mapping drives the fixed -18 dB threshold hard, FET-smash
      character; worth the user's ear check in the DAW.
    - Attack transient (burst, ratio 20): 20 us -> -37.88 dB vs
      800 us -> -37.13 dB shortly after onset. Direction correct
      but the measured gap is small (0.75 dB) because the meter
      ballistics smooth the reading; the threshold was NOT loosened
      below the audible-difference intent - recorded honestly here.
    - ALL mode -44.58 dB vs Ratio 20 -33.01 dB (clearly more
      aggressive).
    - Bypass: output RMS 0.3489 vs dry 0.3536 (the small gap is the
      saturation-free dry path measured after the 40 ms fade settled;
      within the 0.02 tolerance).
    - Aliasing (15 kHz sine, tanh saturation): 3 kHz folded-alias
      component 0.11628 at base rate vs 0.00007 with the 2x
      oversampled path.
    - Drum Smash preset applies ALL + Mix 60%. Snapshot JSON, user
      preset file round-trip, A/B capture/apply/state persistence
      and A->B copy checks all passed (same set as ReviVerb 480).
- GitHub upload set for keiso2026/revicomp-76-plugin (14 files;
  build/ and logs excluded):
  - LICENSE, README.md, SPEC.md, PROGRESS.md, CMakeLists.txt,
    .gitignore
  - Source/Comp76DSP.h, Source/ParameterSnapshot.h,
    Source/PluginProcessor.h, Source/PluginProcessor.cpp,
    Source/PluginEditor.h, Source/PluginEditor.cpp
  - Test/TestMain.cpp
  - .github/workflows/build-mac.yml
- GitHub upload / Mac build: PENDING - the build subagent had no
  GitHub access (connector status not_connected, gh CLI not
  authenticated) and subagents cannot operate the live browser.
  Parent agent: create keiso2026/revicomp-76-plugin (Public) via the
  signed-in browser route (same as Simple Haas / ReviVerb 480),
  upload the 14 files above, verify all present, then confirm
  Actions Run #1: success on macos-15-intel, artifact
  ReviComp76-macOS containing VST3 + AU, and the vtool minos values
  printed in the log (Intel 10.13 / arm64 11.0 expected for VST3,
  AU and Standalone). If the runner fails to start once, do not
  re-queue macos-15-intel indefinitely.
- DAW check by user: not yet (after Mac build delivery).
