# KickAss

A kick drum instrument: a synthesised body, a click, noise and two sample layers, then a filter, drive, dynamics and EQ.
For long sub booms, punchy dance kicks, hard distorted ones, layered acoustic ones and anything between. By Fintonlabs.
VST3, Audio Unit and standalone.

- **Body**: sine, triangle, square or saw, with a two-stage pitch fall, attack, hold, decay and curve, shaping, a sub octave,
  a tone filter and a start phase.
- **Hang** on the body's pitch sweep holds the pitch up near 200 Hz before it falls: the knock of a club kick.
- **Click**: eight kinds (Tick, Blip, Snap, Knock, Zap, Pulse, Metal, Rim) with tone, decay, sweep and a high cut.
- **Noise**: band-limited, with attack and decay.
- **Samples A and B**: 15 built-in recorded drums or a file of your own, each with tune, start, length, low and high cut and
  polarity. Your own file is kept in the session.
- **Chain**: five filters with a sweep, eight drive shapes at twice the sample rate with tone and mix, punch, glue, three-band
  EQ and a soft limit.
- **Draw pitch** and **Draw level** turn the body's envelopes into points on the display: drag a point, drag a line to bend
  it, double-click a line for a new point or a point to remove it. They start from the envelope the knobs made.
- Every layer has its own **Drive** and two-band **EQ** before the shared chain, so the body can be driven and the click left clean.
- **Drag WAV**: drag the kick out of the window into a project or a folder. Files are kept in `Music/KickAss`.
- 105 presets in thirteen groups, the first of them Club, and **Vary**, which makes a near relation of the kick that is loaded.
- Any key plays the kick. **Key track** plays it at the key's pitch (C1 is as tuned), and **Gate** ends it when the key comes up,
  for bass lines.

## Build and test

```sh
cmake -B build                       # fetches JUCE 8.0.9, or pass -DKICKASS_JUCE_PATH=<checkout>
cmake --build build -j8
ctest --test-dir build --output-on-failure
```

Add `-DKICKASS_INSTALL=ON` to copy the plug-ins to `~/Library/Audio/Plug-Ins` after each build.

## Licence

MIT. Built with [JUCE](https://juce.com), which has its own licence. The built-in samples are CC0 (public domain): see
`assets/samples/SOURCES.md`. The typeface is Atkinson Hyperlegible, under the SIL Open Font License (`assets/fonts/OFL.txt`).
