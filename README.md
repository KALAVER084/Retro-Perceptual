# Retro Perceptual

A CRT simulator for Windows with built-in emulation (libretro cores) for 16 classic systems. It reproduces the
physical chain that formed the image on a CRT television or monitor: from the console's electrical signal, through the
cable and the TV's circuits, to a measured electron beam drawing on phosphor through the tube's mask.

Every stage is grounded in equations, datasheets, patents or explicitly documented assumptions.

**Current release: 1.0.0-beta.5.** **[Download it from Releases](https://github.com/KALAVER084/Retro-Perceptual/releases/tag/v1.0.0-beta.5)**. What changed is listed in each release.
Saturn, GameCube, the window capture and both video recorders are the least tested parts; reports are very welcome.

![Super Metroid on a Sony Trinitron over composite](docs/images/metroid-compuesto.jpg)
*Super Metroid (Super Nintendo) over composite on a Sony Trinitron, full screen. Screenshots are the program's own
F12 captures, untouched.*

[![Demo video: cables, magnifier and beam slow motion](https://img.youtube.com/vi/SBQ7uXjLWcc/hqdefault.jpg)](https://www.youtube.com/watch?v=SBQ7uXjLWcc)
*Demo video on YouTube: cables, magnifier and beam slow motion.*

### The same picture through every cable

![Raw pixels, RGB, S-Video, composite and RF at 45, 35, 29 and 25 dB](docs/images/cables-metroid.png)
*The same paused frame, 1:1 crops: raw game pixels (F2), RGB, S-Video, composite, and RF from a clean (45 dB) to a
weak (25 dB) signal. Composite brings dot crawl and color fringes; RF adds snow. Ctrl+K steps through the cables.*

![Ocarina of Time through every cable](docs/images/cables-zelda.png)
*The same comparison on the Nintendo 64: The Legend of Zelda: Ocarina of Time, title screen.*

<details>
<summary>Full-screen captures for every cable (both games, 2089–2133 × 1600)</summary>

- **Super Metroid:** [raw pixels (F2)](docs/images/completas/metroid-pixeles.png) · [RGB](docs/images/completas/metroid-rgb.jpg) · [S-Video](docs/images/completas/metroid-svideo.jpg) · [Composite](docs/images/completas/metroid-compuesto.jpg) · [RF 45 dB](docs/images/completas/metroid-rf45.jpg) · [RF 35 dB](docs/images/completas/metroid-rf35.jpg) · [RF 29 dB](docs/images/completas/metroid-rf29.jpg) · [RF 25 dB](docs/images/completas/metroid-rf25.jpg)
- **Ocarina of Time:** [raw pixels (F2)](docs/images/completas/zelda-pixeles.png) · [RGB](docs/images/completas/zelda-rgb.jpg) · [S-Video](docs/images/completas/zelda-svideo.jpg) · [Composite](docs/images/completas/zelda-compuesto.jpg) · [RF 45 dB](docs/images/completas/zelda-rf45.jpg) · [RF 35 dB](docs/images/completas/zelda-rf35.jpg) · [RF 29 dB](docs/images/completas/zelda-rf29.jpg) · [RF 25 dB](docs/images/completas/zelda-rf25.jpg)

The JPEGs are saved at quality 90 from the program's PNG captures; the raw-pixel ones are the original PNGs.
</details>

### Up close: the magnifier

![Magnifier at 2x: raw pixels, RGB, composite and RF 25 dB](docs/images/lupa-metroid.png)
*Magnifier (Ctrl+L) at 2×, same spot: raw pixels, RGB, composite and RF at 25 dB. The magnifier redraws the tube
at its zoom, so the phosphor stripes and the beam's line profile are real, not enlarged screen pixels.*

![Zelda: Ocarina of Time under the magnifier](docs/images/lupa-zelda.png)
*The Legend of Zelda: Ocarina of Time (Nintendo 64) under the magnifier at 2×: Trinitron stripes and scanlines.*

### Beam slow motion

![Super Metroid frame half drawn by the beam](docs/images/camara-lenta-metroid.jpg)
*Beam slow motion (Ctrl+M): the frame is redrawn dot by dot with the console's real line timings. The beam is about
halfway down; above it, the picture shown dimmed is the visual aid (G), not phosphor light.*

![The beam spot and its phosphor trail under the magnifier](docs/images/haz-lupa-metroid.png)
*The same, under the magnifier at 4×: the spot, and the trail it leaves as each P22 phosphor decays at its own rate
(blue in a microsecond, green in tens, red last).*

![Zelda over S-Video](docs/images/zelda-svideo.jpg)
*Ocarina of Time over S-Video, on the same Sony Trinitron.*

---

## What it simulates

| Stage | What is modeled |
| --- | --- |
| **Console signal** | Each console's real timing and video encoder: NTSC subcarrier phase per line, the 2-chip Super Nintendo's slow edges, the NES 2C02 square-wave signal with nesdev's measured voltages, the Mega Drive / Saturn / PlayStation luma traps, the CGA artifact colors. |
| **Cable** | Composite, S-Video, RGB and RF (with the modulator's channel band and snow at a chosen signal level). |
| **TV circuits** | Notch filter or 2- and 3-line comb filters (adaptive where documented), chroma bandwidth, the color decoder of each TV's actual chip (demodulation axes from datasheets or measured), sharpness peaking, black level, tint, brightness and contrast knobs. |
| **Tube** | Phosphor colors and white point, tube gamma, a Gaussian beam spot of measured size that grows with beam current, scan velocity modulation, glass halation, the green and blue phosphors' long afterglow, and the beam current limiter (ABL). Scanlines are not drawn: they come out of the spot's height. |
| **Phosphor mask** | Each tube's own mask: aperture-grille stripes on Sony Trinitrons, staggered slots on the others, with each tube's pitch and the black matrix between stripes. In bright areas the mask's contrast rolls off so average brightness is preserved on an SDR screen; in the magnifier it is drawn whole. |
| **Time** | Real field timing, 480i field by field, an experimental rolling beam scan (F8), and a beam slow-motion mode that rescans the frame point by point with each console's line timing and each phosphor's measured decay. |

The full derivation, with equations, measurements, sources and every assumption, is in the
[technical document](docs/technical.md) ([en español](docs/tecnico.md)). How to use every function, with all the
shortcuts, is in the [user manual](docs/manual-en.md) ([en español](docs/manual.md)).

The [research](research) folder holds two standalone records of the analog picture chain, from console to phosphor,
with every value tied to its source and confidence: [NTSC](research/CRT-picture-chain-record.md) and
[PAL](research/PAL-picture-chain-record.md) (also as PDF). They are released under CC BY 4.0.

## Features

- **Consoles:** NES, Super Nintendo, Mega Drive / Genesis, Master System, Sega 32X, PlayStation, Nintendo 64,
  PlayStation 2, Sega Saturn, GameCube, Dreamcast, Atari 2600, PC Engine / TurboGrafx-16, Commodore 64, arcade
  (FinalBurn Neo; Naomi and Atomiswave via Flycast) and DOS (DOSBox Pure). The cores are bundled in the release.
- **TV profiles**, each built from data on its chip, separator and tube:
  Sony Trinitron KV-27S22 and KV-27S25, Sony Trinitron KV-32XBR48, Sony WEGA KV-27FS, Panasonic
  CT-27SF35, RCA F27676BC, Philips-Magnavox TP2784, JVC AV-27D302 (D-Series), RCA ColorTrak E13169GM (measured with a
  colorimeter), the 1954 RCA CT-100 (the first mass-produced color TV), the Commodore 1084S monitor, Sony
  PVM-14M2U / PVM-20M2U / PVM-20M4U and BVM-20F1U.
- **Arcade monitors:** a 19" Wells-Gardner K7000 (15 kHz) and a 29" Nanao (31 kHz, Naomi).
- **PC monitors for DOS:** IBM 5153 (CGA), IBM 5154 (EGA), IBM 8513 (VGA), NEC MultiSync 3D, Sony Multiscan 15sf (the 15sf and the 5153 also come as hypothetical versions with their mask fitted to any screen),
  and a TV over composite for CGA artifact colors.
- **Phosphor grille** per tube, sized from the tube's real pitch. It turns itself off when the mask is too fine for
  your screen (under 2.5 pixels per triad) instead of producing moiré.
- **TV brightness and contrast knobs** per system and per game, adjustable while playing (Ctrl+arrows).
- **Beam slow motion** (Ctrl+M) with automatic exposure, like a high-speed camera pointed at the tube.
- **Pause and frame advance** (Ctrl+P, Ctrl+period) with the full TV simulation still on screen.
- **Magnifier** (Ctrl+L): redraws the tube under the mouse 2 to 16 times larger (it does not just blow up screen
  pixels), so the phosphor mask, the beam spot and color bleed show even on fine-mask sets. Inside it the mask is drawn
  whole, on white too, like a well-exposed macro photo. With it on, F12 also saves the magnifier square.
- **Phosphor afterglow:** the green and blue phosphors' faint tail (Sony patent data) leaves a short blue-green trail
  behind anything moving over a dark background, as on a real tube.
- **Show any window on the TV** (File menu): a browser with YouTube, a video player or any other program goes through
  the same cable, TV and tube, arriving like a DVD player's 480i output. Windows 10 1903 or later; copy-protected video
  comes out black.
- **HDR output (experimental, untested)**: off by default (F3). With Windows HDR on, the picture's white sits at the
  nits you choose and the extra light is used for the full grille on white and a beam scan without dimming. Nobody
  has seen it work yet: reports from HDR monitor owners are wanted.
- **Video recording**: record the game's output and export it later through the TV chain at up to 4K (the same
  gameplay can be exported again with another TV), or record exactly what you see, slow motion included. Uses
  ffmpeg, which the program finds or offers to download.
- Save states (10 slots per game), auto-resume, multi-disc games, run-ahead, up to two controllers
  (Xbox, PlayStation, Switch Pro).

## Requirements

**Needed:** Windows 10 or 11 (64-bit) and a graphics card with Direct3D 11 (shader model 5.0).

**Tested on** (the only machine it has run on so far):

| Part | Model |
| --- | --- |
| Computer | Acer Predator Helios 16 (laptop) |
| Graphics | NVIDIA GeForce RTX 4080 Laptop GPU |
| Screen | 16" IPS, 2560 × 1600, 240 Hz |
| Controller | Sony DualSense |

Measured there, fullscreen at 2560 × 1600 with Donkey Kong Country 2 (Super Nintendo): the TV simulation takes
1.0 to 3.3 ms per frame on the graphics card and the core 1.2 to 1.6 ms on the processor, out of the 16.7 ms a
frame lasts at 60 Hz; no refreshes were lost at 240 Hz.

**Estimated for other machines (not tested):**

- The graphics card matters most, and the cost grows with the screen's resolution: 1080p takes about half of
  2560 × 1600. A smaller window is the way to lighten it.
- A mid-range dedicated card from a few years ago (GTX 1060, RX 580 class) is roughly 4 to 5 times slower than the
  tested one: it should be fine at 1080p and may be tight above it.
- Integrated graphics (Intel UHD or Iris Xe, laptop Radeon) are roughly 10 to 30 times slower: expect to play in a
  window or at 1080p at best.
- The processor matters by console: 8- and 16-bit consoles and the PlayStation barely use it; PlayStation 2,
  GameCube and Nintendo 64 (with the exact Angrylion renderer) need a modern processor with 4 or more cores,
  because of the emulators themselves, not the TV simulation.

**Other needs:**

- For the phosphor grille: a high-resolution screen. At 2560 × 1600 a 27" TV's grille fits at about 3 pixels per
  triad; professional monitors' finer masks need a 4K screen.
- For the beam scan (F8, experimental): a monitor at 120 Hz or more, fullscreen, with a fixed refresh rate.
- To make videos: ffmpeg (the program finds it or offers to download it).

**Help fill this in:** if you try it, send your `registro.txt` (in `%APPDATA%\RetroPerceptual`) with your graphics
card and screen. It records the TV simulation's time per frame ("cadena en la tarjeta por cuadro") and lost
refreshes, which is enough to turn these estimates into real requirements.

## Getting started

1. Download the [1.0.0-beta.5 release](https://github.com/KALAVER084/Retro-Perceptual/releases/tag/v1.0.0-beta.5) and unzip the whole folder (the program and the core `.dll` files stay together).
2. Open `Retro Perceptual.exe` and drag a game onto the window, or use **File > Open game**.
3. Press **F3** for picture settings and pick a TV under **TV (make and model)**. F3 opens in a simple view with the main choices; everything else is under **Advanced…**.

You supply the games. Some systems need BIOS files from a console you own (PlayStation 2, Saturn, Naomi, Neo Geo,
PC Engine CD); they are not included, and the program tells you which file it needs and where to put it. GameCube
needs no BIOS. Saturn and GameCube are the newest systems and the least tested so far.

The interface is in English by default; Spanish is under **Language / Idioma**. `README.txt` (English) and
`LEEME.txt` (Spanish) in the release cover every setting and the full version history.

### Keys

| Key | Action |
| --- | --- |
| F3 | Picture settings |
| F2 | Compare with raw pixels |
| Ctrl+Up / Down, Ctrl+Left / Right | TV brightness / contrast (saved for the game) |
| Ctrl+M | Beam slow motion |
| Ctrl+P (or Pause), Ctrl+period | Pause, advance one frame |
| Ctrl+L, mouse wheel | Magnifier on/off, zoom |
| Ctrl+K, Ctrl+Shift+K | Next / previous cable (RGB, S-Video, composite, RF from 45 to 25 dB) |
| Ctrl+F12 | Record the game, to export later at any size and with any TV |
| Ctrl+Shift+F12 | Record what you see on screen (slow motion and magnifier included) |
| F8 | Beam scan on/off (experimental) |
| F5 / F7, F9 | Save / load state, change slot |
| F12 | Screenshot |
| F11 or Alt+Enter | Fullscreen |

In DOS the whole keyboard belongs to the game, so shortcuts take Ctrl+Alt in front.

## Which TV for your screen

The phosphor grille is drawn at full screen only when each trio (red, green, blue) covers at least 2.5 pixels of
your display; below that it is turned off, and only the magnifier (**Ctrl+L**) shows it. It looks sharpest when each
color gets whole pixels: 3 pixels per trio (one per color, on top of your panel's own subpixels) or an exact multiple.
Figures are for a 4:3 picture filling the screen height; in a smaller window the grille gets smaller and may switch off.
You don't need the tables to choose: in **F3**, every TV in the list says how its grille comes out with your current
picture (sharp, visible or magnifier only).
For a sharp grille on any screen, keep the first option, the **hypothetical TV** (the default since build 142): each console's own profile with an
aperture grille whose pitch is fitted to exactly 3 pixels per triad. It is not a real model (at 1080 its grille is
coarser than any TV of that size had). The last option, the **hypothetical Commodore 1084S**, keeps that monitor's values and fits its slot mask the same way.

**Recommended TVs** (sharpest grille; pixels per trio and how much the rounding changes its real size):

| Screen | Recommended | Pixels per trio | Also sharp |
| --- | --- | --- | --- |
| 1080 | Sony Trinitron KV-13M20 (consoles); Wells-Gardner K7000 (arcade) | 3 (−8 %); 3 (+3 %) | — |
| 1440 | JVC AV-27D302; Commodore 1084S or RCA ColorTrak | 3 (−1 %); 3 (−2 %) | Panasonic, RCA (1990s), Philips and Nanao: 3 (+7 %) |
| 1600 | Sony Trinitron KV-32XBR48; KV-27S22 / S25 | 3 (+2 %); 3 (+3 %) | Panasonic, RCA (1990s), Philips and Nanao: 3 (−4 %); 1084S and ColorTrak: 3 (−12 %) |
| 2160 (4K) | Sony PVM-20M2U; Wells-Gardner K7000 (arcade) | 3 (+1 %); 6 (+3 %) | PVM-14M2U: 3 (+10 %) |
| 4320 (8K) | JVC AV-27D302; Commodore 1084S or RCA ColorTrak; Sony PVM-20M2U | 9 (−1 %); 9 (−2 %); 6 (+1 %) | K7000: 12 (+3 %) |

**Grille visible from** (lowest screen height, in lines, at which each profile draws its grille):

| Profile | Size | Mask | Visible from |
| --- | --- | --- | --- |
| Sony Trinitron KV-13M20 | 13" | aperture grille 0.60 mm | 1080 (826 lines) |
| Wells-Gardner K7000 (arcade) | 19" | slot 0.74 mm | 1080 (927) |
| Commodore 1084S, RCA ColorTrak E13169GM | 13" | slot 0.42 mm | 1440 (1180) |
| JVC AV-27D302 | 27" | slot 0.87 mm | 1440 (1183) |
| RCA CT-100 | 15" | delta dots 0.62 mm | 1440 (1230) |
| Panasonic CT-27SF35, RCA F27676BC, Philips TP2784 | 27" | slot 0.80 mm | 1440 (1286) |
| Nanao MS-2930 (Naomi, Atomiswave) | 29" | slot 0.80 mm | 1440 (1286) |
| Sony Trinitron KV-32XBR48 | 32" | aperture grille 0.90 mm | 1440 (1355) |
| Sony Trinitron KV-27S22 / KV-27S25 | 27" | aperture grille 0.75 mm | 1440 (1372) |
| Sony WEGA KV-27FS | 27" | aperture grille 0.70 mm | 1600 (1470) |
| IBM 5153 (CGA) | 13" | delta dots 0.38 mm | 2160 (1676) |
| Sony PVM-20M2U | 20" | aperture grille 0.40 mm | 2160 (1810) |
| IBM 8513 (VGA) | 12" | delta dots 0.28 mm | 2160 (1926) |
| Sony PVM-14M2U | 14" | aperture grille 0.25 mm | 2160 (1982) |
| IBM 5154 (EGA) | 13" | delta dots 0.31 mm | 2160 (2054) |
| Sony Multiscan 15sf | 15" | aperture grille 0.25 mm | 2160 (2130) |
| Sony PVM-20M4U | 20" | aperture grille 0.31 mm | 4320 (2336) |
| Sony BVM-20F1U / D20F1U | 20" | aperture grille 0.30 mm | 4320 (2413) |
| NEC MultiSync 3D | 14" | delta dots 0.28 mm | 4320 (2460) |

Everything else (scanlines, color, filters, glow) is the same at every resolution, and the magnifier shows any TV's
grille at any resolution. How the grille is sized and rounded is in the [technical document](docs/technical.md).

## Accuracy: what is measured and what is assumed

Most numbers come from datasheets, service manuals, patents and published measurements; where no data exists the
value is a stated assumption. The weakest points today:

- The RGB-input bandwidth of consumer TVs (4.2 MHz assumed).
- The mask pitch of consumer tubes (Sony did not publish it for its 27" consumer Trinitrons; 0.70–0.80 mm assumed
  from related tubes) and the slot and bridge lengths of slot masks (typical values from tube makers' patents).
- The strength of scan velocity modulation and the beam current limiter's time constant.

Comparisons against photos of real TVs (a Sony KV-27S22 over RGB, a WEGA KV-27FS210) are in the technical document.

## Known limitations

- NTSC only (no PAL).
- No component (YPbPr) input; RGB is the closest.
- The beam scan (F8) is experimental: Windows sometimes skips a refresh and a band of the picture flickers. It is
  reliable only fullscreen with a fixed refresh rate (G-SYNC, FreeSync and dynamic refresh rate off); the program
  warns when the refresh rate varies.
- A monitor cannot drive a phosphor stripe as bright as a tube did. To keep brightness and detail, the grille fades
  in bright areas and disappears on pure white, where a real tube still showed it (inside the magnifier it is drawn
  whole by lowering the exposure). Showing it there at full brightness needs HDR: there
  is an **experimental HDR output, off by default and untested on a real HDR monitor** (see Features above, and the HDR section of the [technical document](docs/technical.md)).
- The beam spot is modeled at the center of the screen only; geometry, convergence and edge focus are left out on
  purpose.

## Why these systems and TVs

The cores were chosen for nostalgia or to test different video signals; the TV and monitor profiles are the best or
best-known models of each kind. Unlike a general libretro frontend such as RetroArch, other cores cannot be loaded:
each system needs its own signal data (pixel clock, color subcarrier, encoder), so the list of systems is built into
the program. Many systems and sets are missing, and adding them is one of the best ways to
contribute: see [CONTRIBUTING.md](CONTRIBUTING.md) for the data each one needs.

## Related projects

No single piece here is new. What is specific to Retro Perceptual is the whole chain, with data for each console and
each TV, inside one program, plus the beam slow motion.

- [crt-beans](https://forums.libretro.com/t/crt-beans-feedback-and-updates/44500): a RetroArch shader that also scans
  a brightness-dependent spot and preserves brightness under its masks.
- [Blur Busters CRT beam simulator](https://github.com/blurbusters/crt-beam-simulator): the algorithm behind the F8
  beam scan, used under its MIT license.
- [nesdev](https://www.nesdev.org/): the NES signal and its reference decoder.

## Building from source

The program is C++17 built with MinGW-w64, cross-compiled from Linux or built on Windows with MSYS2. It needs SDL 2
(static; built and tested with 2.32.10). miniz is included.

```
src/
  main.cpp        joins the files in parts/ in order (one compilation unit)
  parts/          i18n, settings, libretro host, hardware render, audio, input, GPU chain,
                  games, emulation thread, folders, settings window, controllers window, main window
  shaders/        HLSL: common, signal, decode, beam, presentation (packed into the exe by res.rc)
  build.sh        build script
```

```sh
cd src
SDL2=/path/to/sdl2 ./build.sh
```

The libretro cores are built separately from their own repositories and placed next to the executable.
[docs/cores.md](docs/cores.md) lists the exact commit of each one, how it was built, and the four small local
changes, published in [patches/](patches).

## License

Retro Perceptual's own source code is released under the [MIT License](LICENSE).

The release package also bundles third-party libretro cores and libraries under their own licenses. Several of them
are **non-commercial** (Snes9x, Genesis Plus GX, FinalBurn Neo, PicoDrive), so the release package may not be sold,
whatever the license of this program's code.

| Component | License | Source |
| --- | --- | --- |
| Snes9x (Super Nintendo) | Non-commercial | [libretro/snes9x](https://github.com/libretro/snes9x) |
| Genesis Plus GX (Mega Drive, Master System) | Non-commercial | [libretro/Genesis-Plus-GX](https://github.com/libretro/Genesis-Plus-GX) |
| FinalBurn Neo (arcade) | Non-commercial (no sale, no donations, no games) | [libretro/FBNeo](https://github.com/libretro/FBNeo) |
| PicoDrive (Sega 32X) | Non-commercial | [libretro/picodrive](https://github.com/libretro/picodrive) |
| DOSBox Pure (DOS) | GPL 2 or later | [libretro/dosbox-pure](https://github.com/libretro/dosbox-pure) |
| Beetle PSX (PlayStation) | GPL 2 | [libretro/beetle-psx-libretro](https://github.com/libretro/beetle-psx-libretro) |
| Mupen64Plus-Next (Nintendo 64) | GPL 2 | [libretro/mupen64plus-libretro-nx](https://github.com/libretro/mupen64plus-libretro-nx) |
| ParaLLEl-N64 (Nintendo 64) | GPL 2 | [libretro/parallel-n64](https://github.com/libretro/parallel-n64) |
| LRPS2 (PlayStation 2) | GPL 3 | [libretro/ps2](https://github.com/libretro/ps2) |
| FCEUmm (NES) | GPL 2 | [libretro/libretro-fceumm](https://github.com/libretro/libretro-fceumm) |
| Flycast (Dreamcast, Naomi, Atomiswave) | GPL 2 | [flyinghead/flycast](https://github.com/flyinghead/flycast) |
| Stella (Atari 2600) | GPL 2 | [stella-emu/stella](https://github.com/stella-emu/stella) |
| Beetle Saturn (Sega Saturn) | GPL 2 | [libretro/beetle-saturn-libretro](https://github.com/libretro/beetle-saturn-libretro) |
| Dolphin (GameCube) | GPL 2 or later | [libretro/dolphin](https://github.com/libretro/dolphin) |
| Beetle PCE Fast (PC Engine) | GPL 2 | [libretro/beetle-pce-fast-libretro](https://github.com/libretro/beetle-pce-fast-libretro) |
| VICE (Commodore 64) | GPL 2 | [libretro/vice-libretro](https://github.com/libretro/vice-libretro) |
| SDL 2 | zlib | [libsdl-org/SDL](https://github.com/libsdl-org/SDL) |
| miniz | MIT | [richgel999/miniz](https://github.com/richgel999/miniz) |
| Blur Busters CRT Beam Simulator | MIT | [blurbusters/crt-beam-simulator](https://github.com/blurbusters/crt-beam-simulator) |
| libretro.h | MIT | [libretro/RetroArch](https://github.com/libretro/RetroArch) |

Each license text ships in the release as `LICENCIA-*.txt`.
