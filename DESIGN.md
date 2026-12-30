# Design

- **Palette (Charcoal Studio, from the `uncodixfy` tables):** ground `#1c1c1e`, raised `#2c2c2e`, hairline `#48484a`, text
  `#f2f2f7`, quiet text `#b4b4ba`. Colour means a layer and nothing else: body `#ff375f`, click `#ffb340`, noise `#c7c7cc`,
  sample A `#32d74b`, sample B `#66d4cf`. The chain's knobs are plain text colour.
- **Typeface:** Atkinson Hyperlegible (SIL OFL, in `assets/fonts` with its licence), regular and bold. Nothing under 12 px at
  the design size.
- **Layout:** one fixed 1312 x 742 panel, scaled as a whole from 70% to 160%. A header (name, preset arrows and menu, Vary, Play,
  the `i` button), the kick display, five layer panels side by side so every layer is visible at once, and one strip for the
  chain in the order the sound goes through it: filter, drive, dynamics, EQ, output.
- **The one recognisable idea:** the kick is drawn by the engine that plays it. Each layer's outline is in its colour over the
  finished hit in grey, with the body's pitch fall beside it on the same time scale. Click the picture to hear it.
- **Motion:** none. Controls change state and the picture is redrawn when a setting changes, so there is nothing for a
  reduced-motion setting to switch off. A layer that is off is shown faded.
- **"Made by FintonLabs"** is behind the `i` button at the end of the header.
- **Differs from** Minim (graphite with violet and teal, lists and a grid), Tenet (peat brown, mono type, ledger rows), Headcase
  (black, contour map), ChordBlueprint (cyanotype), Sawhenge (slate), Struay (white and pastel), Dark Creatures (indigo) and
  Lothlorien (forest).
- **Logo:** a 30 px block of the body colour holding a kick as the display draws it, fast cycles widening as the pitch falls,
  drawn in code beside the name. No image file.
