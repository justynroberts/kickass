# Architecture

- `core/` is the whole sound, header-only, no JUCE. `plugin/` wraps it. `tests/` covers both without a DAW.
- `core/Params.h` lists every setting once; the patch, the host parameters, the presets and the window are made from it.
- A hit is five layers (body, click, noise, two samples) summed, then one chain: filter, drive at twice the sample rate, punch,
  glue, EQ, soft limit, output. A new hit chokes the last one over 4 ms. Output is the same on both sides.
- `Engine::process()` never allocates. Every setting is smoothed, and control work runs every 16 samples whatever the block size.
- The drive stage always runs, so the plug-in's delay is a constant 31 samples, which it reports to the host.
- The window draws the kick by running a second engine, and the pitch curve with the function the voice uses.
- Samples are handed to the audio thread as a pointer. A replaced sample is kept for five seconds before it is freed, and the
  engine stops any voice whose sample changed under it.
- Parameter IDs, `PLUGIN_CODE` (`KkAs`), the maker code and the bundle ID never change.
- `kickass_plugin_tests --snapshots <folder>` writes pictures of the window; `--trims` measures the presets; `--render` writes them as WAV.

## Levels and the club shape

- The body's pitch is two falls added: the main one, and a snap that is over in a millisecond or two. Hang raises the main
  fall's exponent so the pitch stays high before it drops. The Club, House and Techno presets were fitted to pitch and
  level curves measured from reference kicks (about 200 Hz at 10 ms, 100 Hz at 40 ms, landing by 100 to 150 ms).
- A body at its default level peaks at `kNominal` (0.84), just under the bend of the limiter. Drive is level-matched to that
  peak, so it adds colour without pushing the kick flat against the limiter. Punch is an attack shape timed from the hit
  (12 ms), not an envelope follower, so it never touches the tail.
- Output trims are measured on the hardest hit: turned down until the loudest 50 ms is at -4.5 dB, never turned up.
