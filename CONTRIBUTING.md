# Contributing to Retro Perceptual

Contributions of every size are welcome: a bug report, a reference photo, a corrected number, a new TV profile or a
whole new system. The one rule that keeps the project what it is: **every value needs a source or a stated
assumption.** A datasheet, a service manual, a patent, a published measurement or a photo of real hardware all count.
When nothing exists, a reasonable value is fine, as long as it is written down as an assumption in the
[technical document](docs/technical.md).

## Reporting a bug

Please attach `registro.txt` from the program's data folder (`%APPDATA%\RetroPerceptual`). It records the version,
the graphics card, the core and its options, the signal chain timings and every error, and it is usually enough to
find the cause. Say which game, which TV profile and which cable you were using, and add a screenshot (Win+Shift+S)
if the problem is visible.

## Reference photos

Photos of real CRTs are the most useful thing for checking the model, especially:

- the [240p Test Suite](https://artemiourbina.itch.io/240p-test-suite) patterns (color bars, grid, sharpness) on a
  known TV, unclipped: whites below 255 in the photo;
- the same scene over composite, S-Video and RGB on one TV;
- macro shots of the phosphor mask, with the TV model and, if possible, the tube's part number.

Note the camera's exposure settings and the TV's picture settings.

## Wanted: HDR monitor owners

The HDR output (F3, off by default) was written without an HDR monitor to test on, so it is experimental and
untested. If you have one, turn on Windows HDR and the option in F3, and send `registro.txt` plus a photo of the
screen (a white area with the phosphor grille, and the same scene in SDR). Tell us the monitor model and its peak
brightness.

## Adding a TV or monitor profile

A profile is one row of `TV_MODELS` and one of `TV_MASKS` in `src/parts/02_settings.inl`. It needs:

| Data | Where it is used | Typical source |
| --- | --- | --- |
| Jungle chip and its demodulation axes (angles and gains of R−Y, G−Y, B−Y) | color decoder | chip datasheet |
| Luma/chroma separator: notch, 2-line or 3-line comb, and its bandwidths | separator | chip datasheet, service manual |
| Sharpness peaking (aperture correction) and scan velocity modulation | edges | service manual, chip datasheet |
| Phosphors and white point | tube color | tube datasheet, service manual |
| Tube size, mask type (aperture grille or slot), horizontal pitch | phosphor mask | tube datasheet, crtdatabase.com |
| Beam spot size at the center | scanlines, sharpness | tube or gun datasheet, patents |

The technical document's "TV profiles" section shows how each existing profile was built.

## Adding a system

A new system is more than a new core. The program keeps a fixed table of systems (`enum Sys` in
`src/parts/02_settings.inl`), and each one needs its signal data so the chain can rebuild its video signal:

- the pixel clock and how many subcarrier cycles fit in a line and in a frame (this sets the color phase and the dot
  crawl);
- the line and frame timings (for the beam slow motion);
- the video encoder chip and any luma trap on the board;
- which cable the console offered (RF, composite, S-Video, RGB) and which one most people used;
- the core's file extensions, BIOS files and the core options that must be fixed (native resolution, no built-in
  NTSC filter or frame blending).

Look at how the Atari 2600, PC Engine or Commodore 64 were added (technical document, "Each console's signal") for
worked examples.

## Code

The program is C++17 and HLSL (Direct3D 11), built with MinGW-w64; see "Building from source" in the
[README](README.md). Comments in the source are in Spanish. Please keep each change small and say in the pull request
what it changes on screen and where the numbers come from.
