# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

KickAss is a kick drum instrument plug-in (VST3, AU, Standalone) by Fintonlabs, built with JUCE 8.0.9 and CMake. The folder is
`~/work/boomkick` because that was its working name; the product, targets and namespace are all `KickAss` / `kickass`.
Load the `vst-plugin` skill before changing it, and `uncodixfy` plus `house-style` before touching the window.

## Commands

```sh
# Engine only, no JUCE, a few seconds. Do sound work here first.
clang++ -std=c++17 -O2 -Icore tests/engine_tests.cpp -o /tmp/et && /tmp/et

# Everything. A first build compiles JUCE and takes about four minutes; -DKICKASS_INSTALL=ON also copies the plug-ins to ~/Library.
cmake -B build -DKICKASS_JUCE_PATH=$HOME/work/vst-2026/chordblueprint/external/JUCE
cmake --build build -j8
ctest --test-dir build --output-on-failure            # two tests: engine, plugin

T=build/kickass_plugin_tests_artefacts/Release/kickass_plugin_tests
$T                                # the plug-in checks alone; there is no per-check filter, each prints ok or FAIL
$T --trims core/PresetTrims.h     # after adding or changing a preset: measures all of them, rewrites the trims. Build again after.
$T --snapshots <folder>           # PNGs of the real window in several states and sizes. Read them after any window change.
$T --render renders               # every preset as a WAV

# Load it as hosts do (pluginval level 8 and auval). auval tests the INSTALLED copy, so build with KICKASS_INSTALL=ON first.
~/.claude/skills/vst-plugin/reference/validate-mac.sh build/KickAss_artefacts/Release/VST3/KickAss.vst3 aumu KkAs Fntl
```

After installing an Audio Unit: `codesign --force --sign - ~/Library/Audio/Plug-Ins/Components/KickAss.component` and
`killall -9 AudioComponentRegistrar`. Ableton keeps the old copy until it is quit and reopened.

## How it fits together

`core/` is the whole sound, header-only C++17 with no JUCE. `plugin/` wraps it. `tests/` covers both without a DAW.

- **`core/Params.h` is the single source of every setting.** One X-macro table makes the `Patch` struct, the host parameters
  (`Processor::layout`), the smoothing loop in the engine and the presets. To add a setting, add a row, use it in `Engine.h`,
  and place a knob in `Content::Content` (`plugin/Editor.cpp`). The first column is the parameter ID saved in sessions: never
  rename one, and only add to the end of a choice list.
- **`core/Engine.h`**: a hit is five layers (body, click, noise, sample A, sample B) summed per voice, then one chain per
  engine: filter, drive at 2x through two half-band filters, punch, glue, EQ, soft limit, output. A new hit chokes the last
  over 4 ms. Control work runs every 16 samples on a global counter, so output does not depend on the host's block size.
  The drive stage always runs, so its 31-sample delay is constant and reported (`kLatency`).
- **Levels**: a body at its default level peaks at `kNominal` (0.84), just under the limiter's bend. Drive is level-matched
  to that peak and Punch is an attack shape timed from the hit, so neither flattens the kick against the limiter. Trims only
  ever turn a preset down (loudest 50 ms to -4.5 dB on the hardest hit). Keep presets hot enough inside to need no boost.
- **A new instance plays preset 0** (the constructor applies it); the table defaults in `Params.h` are only what a knob
  resets to. Keep the body and click defaults equal to preset 0.
- **`pitchSemis`, `bodyAmp`, `hitSeconds`** at the top of `Engine.h` are shared by the voice and the window. The display runs a
  real `Engine` and reads `Engine::layers`, so the picture cannot disagree with the sound. Keep it that way.
- **Drawn envelopes** (`Curve` in `Params.h`): up to 16 points with a bend per line, carried in `Patch` beside the
  parameters, not as host parameters. `pitchSemis` and `bodyAmp` use them when `bodyPitchDraw` / `bodyAmpDraw` are on; across is
  0 to 1 over attack + hold + decay, and for pitch up is 0 to 1 of the Sweep knob. The processor keeps them behind a spin lock
  the audio thread only tries, saves them as text in the session, and the window seeds one from `curveFromKnobs` the first
  time Draw goes on. The display edits them (`Display::mouseDrag`); its pitch graph is square-root time.
- **Per-layer drive and EQ** (`Engine::layerFx`) run per voice before each layer's level; coefficients are shared, state is per voice.
- **Drag WAV** (`Processor::exportWav`): renders with its own engine at full velocity into `~/Music/KickAss`, named by a hash
  of the audio, so an exported file is never overwritten with a different kick.
- **`core/Presets.h`** builds presets with a small fluent helper (`make::P`). Add at the end: hosts save the position. A preset
  names up to two built-in samples; one that names none leaves the slots as they were. `core/PresetTrims.h` is generated.
- **Samples** (`Processor::setSample`): a slot holds `builtin:<id>` (FLAC in `assets/samples`, compiled in as binary data) or
  `file:<path>`. The audio thread reads a raw pointer; replaced samples wait in `retired` for five seconds before being freed,
  and the engine drops any voice whose sample pointer changed. A user's file is copied into the session (exact samples,
  gzip), so it survives the file moving. A refused file changes nothing and says why in the display.
- **Window**: one fixed 1312 x 742 layout scaled as a whole. Every control is a direct child of `Content` with a title and
  keyboard focus (a test checks this). Panels and labels are painted, not components.

## Rules that are easy to break

- Built-in samples must be CC0, listed in `assets/samples/SOURCES.md` and fetched by `tools/fetch-samples.sh`.
- No other maker's product names in the window, presets or docs. Presets are named for the style, not the machine.
- `PLUGIN_CODE` (`KkAs`), the maker code (`Fntl`) and the bundle ID never change.
- New engine features default to off, and existing presets must render as before.
- Dance presets are judged against measured reference kicks: pitch near 200 Hz at 10 ms and 100 Hz at 40 ms, as much energy
  in 80-250 Hz as below 80 Hz, level flat for the first 30-60 ms. Measure a new one the same way before trusting it.
- Passing tests say nothing about how it sounds. Say plainly when nobody has listened.
