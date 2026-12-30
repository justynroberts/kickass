# KickAss

A kick drum instrument: a synthesised body, a click, noise and two sample layers, then a filter, drive, dynamics and EQ.
For long sub booms, punchy dance kicks, hard distorted ones, layered acoustic ones and anything between. By Fintonlabs.
VST3, Audio Unit and standalone on Mac, VST3 on Windows.

![The KickAss window, with the pitch and level envelopes drawn as points](docs/kickass.png)

## Install

- **Mac and Windows**: [Audio by Fintonlabs](https://github.com/justynroberts/audio-by-fintonlabs#readme) installs KickAss and
  keeps it up to date. Tick KickAss and press Install.
- **Mac, by hand**: download the disk image from the [latest release](https://github.com/justynroberts/kickass/releases/latest)
  and follow `Install.txt` inside it. macOS 11 or newer, Apple silicon or Intel, signed and notarised.
- **Windows, by hand**: unzip [KickAss-Windows.zip](https://github.com/justynroberts/audio-by-fintonlabs/releases/latest/download/KickAss-Windows.zip)
  into `C:\Program Files\Common Files\VST3`. Windows 10 or newer, 64-bit.

You can hear four of the presets at [audio.apps.fintonlabs.com](https://audio.apps.fintonlabs.com/#kickass).

## Quick start

1. Put KickAss on a MIDI track and play any key, or click the picture of the kick. Every key plays the same kick.
2. Pick a preset from the list at the top, or step through with the arrows. **Vary** makes a near relation of the one loaded.
3. Shape the body: **Tune** is where the pitch lands, **Sweep** how far above it starts, **Time** and **Snap** how it falls,
   and **Decay** how long it rings.
4. Tick **Draw pitch** or **Draw level** to shape those by hand: drag a point, drag a line to bend it, double-click a line
   for a new point and a point to remove it.
5. Add the click, noise or a sample with the tick box on its panel, and give any layer its own **Drive** and **EQ**.
6. When it is right, drag **Drag WAV** onto an audio track or into a folder.

## What is in it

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
