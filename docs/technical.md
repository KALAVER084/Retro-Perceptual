# Retro Perceptual: technical document

Version 1.0.0-beta.5 · December 2026 · [En español](tecnico.md)

## Summary and processing chain

Retro Perceptual (version 1.0.0-beta.5) reproduces the physical chain that formed the picture on a CRT TV or monitor: it generates each console's electrical signal, passes it through the cable and the TV's circuits, and draws it with a measured electron beam. Every stage has an equation, a source or a stated assumption. The versions cited in the text ("since version 52") are build numbers; 1.0.0-beta.1 is build 115, 1.0.0-beta.2 is build 117, 1.0.0-beta.3 is build 123, 1.0.0-beta.4 is build 134 and 1.0.0-beta.5 is build 148; 1.0.0-beta.6, in progress, is at build 155.

Processing happens per native console pixel, in signal samples, and only at the end is it brought to the monitor's pixels. The stages, in order:

1. **Console:** each pixel becomes a signal with that console's real pixel clock and color phase (composite), or Y/C (S-Video) or RGB.
2. **Cable and separator:** the TV separates luma and chroma with a notch filter or a comb filter.
3. **Decoder:** luma and chroma filters, aperture correction (peaking), demodulation with the TV chip's axes, black level, tube curve (gamma).
4. **Beam:** Gaussian spot of measured size that grows with current, scan velocity modulation (SVM), scanlines that come from the spot's height.
5. **Tube:** the tube's phosphors and white, glass halation, beam current limiter.
6. **Time:** field by field in 480i, optional beam scan, minimum lag and run-ahead.

Each stage takes the previous stage's output.

Units used throughout the document: fsc = 3.579545 MHz (NTSC subcarrier); "line" = spacing between lines of a 240-line field; L = linear light with white = 1.

## Each console's signal

Each console is modeled with its pixel clock and with how many subcarrier cycles fit in a line and in a frame; that gives the color phase at each sample, and the phase gives the dot crawl and the color fringes.

**Subcarrier phase** at sample k of line ℓ, with spc = samples per color cycle, s = advance per line (fractional part of the cycles per line) and φ = frame phase:

```latex
\phi(k,\ell) = 2\pi\left(\frac{k}{\mathrm{spc}} + \ell\, s + \varphi_{\text{frame}}\right)
```

**Composite encoding** (consoles with internal RGB), with the standard matrix:

```latex
Y = 0.299R + 0.587G + 0.114B,\quad U = 0.492(B-Y),\quad V = 0.877(R-Y)\\
S = Y + U\sin\phi + V\cos\phi
```

8 samples per native pixel are used (4 or 2 in wide modes); in 480i each row belongs to its field.

**Phase in 480i (build 135, review by [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88)).** Horizontal syncs never stop: the half line belongs to the vertical sync, so each active line starts on a whole number of lines and its phase is 0 or 1/2 cycle, never 1/4 or 3/4. The second field (odd rows) comes 263 lines after the first, and a two-field color frame (525 lines) advances 525 × the cycles per line: 1/2 at 227.5 (frames A at 0° and B at 180°, [Poynton](https://poynton.ca/notes/video/Four-field_NTSC_sequence/index.html)). Before, the program advanced 0.75 per frame and put the second field at +1 line; at 227.5 the difference was the dot motion, and in the Super Nintendo's 480i (227⅓) the odd rows' phase was wrong (1/3 instead of 2/3).

| Console | Pixel clock | Cycles per line → advance s | Phase per frame | Source or assumption |
| --- | --- | --- | --- | --- |
| Super Nintendo | 1.5 fsc (3.0 in hi-res) | 1364/6 = 227.33 → 1/3 | alternates 0 and 1/3 (short line every 2 frames) | PPU timing (4 master cycles fewer on line 240) |
| NES | 1.5 fsc (8 color-clock steps per pixel, 12 per cycle) | 341 dots = 227⅓ → 1/3 | alternates 0 and 2/3 | [nesdev: NTSC video](https://www.nesdev.org/wiki/NTSC_video) |
| Mega Drive / Master System | 1.875 fsc (320 mode) or 1.5 fsc (256 mode and SMS) | 3420 master cycles / 15 = 228 → 0 | 0 (fixed) | [Technical sheet and gendev forum](https://segaretro.org/Sega_Mega_Drive/Technical_specifications) |
| PlayStation | 15 / mode divider (4 to 10) × fsc | 3412.5 / 15 = 227.5 → 1/2 | 1/2 | Video clock 53.69 MHz = 15 fsc; 3412.5 cycles per line measured on hardware (psx-spx, pcsx-redux; [Mednafen](https://grok.dragonflybsd.org/source/xref/dports/emulators/mednafen/mednafen/src/psx/gpu.cpp?a=true): 63.55456 µs per line = 227.497 cycles). Up to build 134, 3413 (227.53), which made the dots crawl. The subcarrier is locked to the GPU clock: on PU-7 to PU-18 boards the GPU itself generates it (pin 145 on the 160-pin GPU, 154 on the 208-pin one), and on later boards and the PSone it comes from IC204, which uses a single crystal (14.318 MHz = 4 fsc on NTSC) for the CPU, GPU and color clocks ([psx-spx, pinouts](https://psx-spx.consoledev.net/pinouts/); for PU-8 and PU-18 also [nfggames](https://nfggames.com/forum2/index.php?msg=46266)). So the 227.5 is exact and the pattern only inverts every frame, without moving. The NTSC IC204 dividers are not published. The crawl mentioned on forums comes from consoles with an added color oscillator that runs free ([psxdev](https://www.psxdev.net/forum/viewtopic.php?p=18634)); in that thread nocash says Sony's color clock is not in sync with the GPU, with no measurements and against psx-spx, so it is not used |
| Nintendo 64 | 3.4 fsc (640) or 1.7 fsc (320) | 227.5 → 1/2 | 1/2 | Video clock 48.68 MHz = 13.6 fsc, one dot every 4 |
| PlayStation 2 | width × 54/2560 MHz | 3432 / 15.09 = 227.5 → 1/2 | 1/2 (also in 480i, per color frame) | GS clock 54 MHz (4 × 13.5 MHz) |
| PC with CGA | 4 fsc (half dot of 14.318 MHz) | 228 → 0 | 0, decoder locked to the CGA burst | reenigne's measured model (the one in DOSBox) |
| Sega Saturn | 2 fsc (352 mode) or 2 × 61/65 = 1.877 fsc (320 mode); double in 704 and 640 | 455 dots (352) or 427 dots (320) = 227.5 → 1/2 | 1/2 | 28.636 MHz clock (8 fsc); in 320 the PLL passes it through 1708/1820 = 61/65 = 26.874 MHz ([Spritesmind](https://gendev.spritesmind.net/forum/viewtopic.php?p=33449); [Sega Retro](https://www.segaretro.org/Sega_Saturn/Technical_specifications): 1708 clocks per line); one dot every 4. Up to build 134, 26.847 MHz (7.5 fsc) and 227.73 cycles |
| GameCube | width × 13.5/640 MHz (3.77 fsc native) | 858 samples = 227.5 → 1/2 | 1/2 (also in 480i) | Standard video sampling rate, 13.5 MHz |

**NES:** the console has no RGB. The FCEUmm core delivers the color number (hue 0–15, level 0–3, 3 emphasis bits) and the program generates the 2C02 chip's square wave with nesdev's measured voltages, normalized with black at 0.312 V and white at 1.100 V:

| Level | Low | High | Low with emphasis | High with emphasis |
| --- | --- | --- | --- | --- |
| 0 | −0.107 | 0.386 | −0.152 | 0.239 |
| 1 | 0.000 | 0.670 | −0.071 | 0.462 |
| 2 | 0.305 | 1.000 | 0.173 | 0.741 |
| 3 | 0.721 | 1.000 | 0.508 | 0.741 |

The wave is high when frac(x + hue/12 + 1/24) < 0.5 (hue 0 always high; 13–15 always low; 14–15 at level 1). The color burst is hue 8: the decoder rotates 75° so it lands at 180°. Verified: the 12 hues match nesdev's reference decoder (30° per hue).

**Automatic color control (ACC), from version 64:** the TV sets chroma gain so the color burst, after filtering (fundamental only), measures 40 IRE. The NES burst is a square wave from 0.148 to 0.524 V: its fundamental is 0.376 × 4/π = 0.479 V p-p, or 0.608 in black-to-white units (0.312 to 1.100 V). A standard burst is 40/92.5 = 0.432 in those units (black at 7.5 IRE, white at 100), so NES chroma is multiplied by 0.432/0.608 = 0.712 on composite, S-Video, RGB and raw pixels. nesdev's reference decoder normalizes with fixed voltages and leaves this correction optional (and computes it on the square wave, not its fundamental). Stated assumption: the TV's contrast takes NES white to 1; if the TV scaled luma by sync, the gain would differ (0.60). To be checked against photos of a real TV.

**Units audit (version 64):** with SMPTE 75 % bars, the encoder gives the standard's luma and chroma p-p within 0.05 IRE, and phases within 0.6° (coefficient rounding). The 16 NES voltages match nesdev within 0.0004. All 18 shaders are compiled before each release with DXC, Microsoft's compiler, under HLSL 2018 rules (the same as FXC).

**2-chip and 1CHIP Super Nintendo.** On the SHVC-CPU-01 board there are no filter capacitors between the video chip (S-PPU2) and the encoder: only two follower transistors per color. The slow part is the chip's own output. Since build 135 (review by [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88), with [Chris Covell's](https://www.chrismcovell.com/gotRGB/snesblur.html) oscilloscope captures), the slowness depends on the level being reached, not on rising or falling: steps to black, white or a pure primary are fast (black to white ~113 ns, white to black ~90 ns, leaving grey 87–120 ns, 10 to 90 %) and steps ending at an intermediate level are slow (black to grey 335–382 ns, white to grey 277–337 ns; Covell: black to medium grey, about 0.6 µs to settle). Single-chip boards, about 20 ns. A pixel lasts 186 ns. The program models it per color, before the encoder, as a first-order response with the destination level's constant; the shape of the curve between the extremes and medium grey is assumed:

```latex
o_{k} = o_{k-1} + (c_k - o_{k-1})\,\bigl(1 - e^{-\Delta t/\tau(c_k)}\bigr),\qquad \tau(c) = \tfrac{1}{2.197}\bigl[100 + (330 - 100)\cdot 4c(1-c)\bigr]\ \mathrm{ns}
```

Result: 100 ns from 10 to 90 % toward the extremes and 330 ns toward medium grey (93 and 326 ns measured in the program, because of sampling); one pixel later 1.7 % or 29 % of the step remains. Up to build 134: a fixed 100 ns rise and 250 ns fall (which over-softened edges to black and under-softened those reaching a grey). The "1-chip Super Nintendo" checkbox removes this trail. The 1CHIP's encoder has no published data: the 2-chip one is used.

**Sega Saturn.** Sony CXA1645M encoder; over composite, with a luma trap (see below). At 352 wide the clock is exactly 2 fsc: a one-pixel dither falls on the subcarrier and comes out as a fixed color, with no rainbow. At 320 (1.877 fsc, almost like the Mega Drive in 320) the dither makes rainbows.

**CXA1645 trap (Saturn and PlayStation, composite).** The [datasheet](https://wiki.console5.com/tw/images/2/2f/CXA1645P-M.pdf) requires, when the composite output is used, a capacitor or a capacitor and an inductor in series from the YTRAP pin (17) to ground; it does not affect the S-Video Y output. Recommended NTSC values: L = 68 µH, C = 28 pF. With an assumed 1.5 kΩ source resistance (the datasheet does not give the YTRAP pin's: the 1.5 kΩ it lists belongs to the SYNC IN pin; it also allows a single 30 to 68 pF capacitor instead of the LC circuit):

```latex
H(f) = \frac{jX}{R_s + jX},\qquad X = 2\pi f L - \frac{1}{2\pi f C},\qquad R_s = 1.5\ \mathrm{k\Omega}
```

| Frequency | 1 MHz | 2 MHz | 3 MHz | 3.58 MHz | 5 MHz |
| --- | --- | --- | --- | --- | --- |
| Luma | −0.3 dB | −2.0 dB | −8.4 dB | −28 dB | −5.1 dB |

Saturn: the recommended values are assumed (the board's were not found). PlayStation, since build 135 (review by [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88)): the PU-18 (SCPH-5500/5501/5503) fits L507 = 33 µH (parts list of its [service manual](https://archive.org/details/scph-5500-5501-5502-5503_202109)) and C523 = 62 pF (read by beans in that manual; not legible in the scan consulted): resonance at 3.52 MHz, −3 dB at 1.41 MHz, −6.0 at 2 MHz, −16.3 at 3 MHz and −35 at the subcarrier. Later PlayStations change chip: the PU-22 and PU-23 (SCPH-7500/9000) use a ROHM BH7240AKV-E2 with L507 = 56 µH and C523 = 33 pF ([SCPH-9000 manual](https://psx.arthus.net/docs/service_manuals/service_manual_scph_9000_3rd_ed.pdf); 47 µH on the SCPH-9002), and the last PU-23 and the PSone a CXA2106R; they are not modeled separately. Up to version 50 this document said the Saturn had no trap; that holds only for S-Video.

**Each console's encoder, over composite:**

| Console | Encoder | Luma trap | In the model |
| --- | --- | --- | --- |
| Mega Drive 1 | Sony CXA1145 | Board's parallel LC (100 µH, 18 pF) and a 180 pF shunt capacitor | Yes, fitted to a real capture (see below) |
| Mega Drive 2 | CXA1145, CXA1645, KA2195 or MB3514 by revision | Depends on the board | Model 1's is used |
| Saturn, PlayStation | Sony CXA1645 (later PS1: BH7240, CXA2106) | Series LC on the YTRAP pin | Saturn: recommended values (assumption); PS1: the PU-18's (33 µH, 62 pF) |
| Nintendo 64 (NUS-CPU-01 to 04) | Rohm BA7242F (ENC-NUS) | The chip has no trap pin | No trap |
| Super Nintendo | Nintendo S-ENC (BA6592F) | Not documented | No trap (matches the WEGA photos) |
| PS2, GameCube, later N64 | Custom chips with no public datasheet | Unknown | No trap |

**The other encoders (1.0.0-beta.3).** The datasheets give the standard as the typical value. The [Sony CXA1645](https://consolemods.org/wiki/images/1/10/CXA1645.pdf) (Saturn, PlayStation) puts the red, green and blue bars at 104°, 241° and 347° (standard: 103.5°, 240.7° and 347.1°), with relative amplitudes 3.16, 2.95 and 2.24 (the standard's ratio, 0.632 : 0.589 : 0.447) and ±10° and ±10 % tolerance. That spread belongs to each unit, not to each console model: the program's ideal encoder is the datasheets' typical one, not a simplification. What did set each console apart (filters, delay between luma and chroma, board components) is not in those datasheets and is modeled only where there is data: the Mega Drive, Saturn and PlayStation traps and the 2-chip SNES edges.

**GameCube.** The video interface outputs samples at 13.5 MHz, 858 per line. It is treated like the PS2: phase inverted every line, 4:3 picture (or 16:9 with the TV's mode, see "Beam spot").

**Internal resolution (PS1, N64, PS2):** the console draws at 2× or 4× and each X×X block is averaged into one native pixel before the cable; 4×4 dithering is applied at native scale (PS1 via a core option, N64 with a patch to Angrylion, PS2 "Unscaled").

**Mega Drive 1: what softens it (build 135, review by [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88)).** Not the chip: the [CXA1145 datasheet](https://consolemods.org/wiki/images/3/3d/CXA1145.pdf) gives 5.0 MHz for Y. It is the board's 180 pF shunt capacitor (C32, "180PF 50V CH" for the NTSC-S version, the CXA1145 one, in the parts list of the [Mega Drive II service manual](https://consolemods.org/wiki/images/b/b5/Sega_Genesis_Model_2_VA0_Service_Manual.pdf) with the CXA1145; that the Mega Drive 1 has the same one is an assumption) with the path's resistors, R47 = 1.2 kΩ and R55 = 1 kΩ (same list): a first-order low-pass, R = 545 Ω, fc = 1.62 MHz. The trap is refitted so that the total still gives the −19 dB at 3.36 MHz of a real console's capture (Rt = 4718 Ω, previously 2.1 kΩ). Total: −1.5 dB at 1 MHz, −3 dB at 1.52 MHz (beans: 1.42), −4.6 at 2 MHz, −10.9 at 3 MHz (previously −2.4 at 2 MHz and −10 at 3 MHz from the trap alone).

**Limitations:** NTSC only; each console's encoder is treated as ideal, except for the luma traps in the table above and the Mega Drive 1's capacitor; visible width and borders depend on what each core delivers.

**Atari 2600 (since version 56).** The video chip (TIA) generates the signal directly, with a fifteen-angle digital phase shifter for color. Each dot lasts one color clock (3.579545 MHz) and each line is exactly 228 clocks, so the phase advances neither per line nor per frame: color dots stay still. The console only had an RF output, with the modulator inside, and the program starts that way. The core (Stella) delivers each dot twice (320 wide) with its standard palette, which the chain re-encodes. Stella's NTSC filter and frame blending are turned off, because P22 decays in milliseconds and does not blend one frame into the next.

**Dreamcast (since version 56).** It output composite, S-Video or RGB at 15 kHz, and VGA at 31 kHz. The model uses the TV output at 480i. No encoder data is published, so there is no luma trap, and its clock is taken as the standard video sampling rate (13.5 MHz for 640 dots, 227.5 color cycles per line), as on the GameCube. The TV profile is the late-90s one: comb, velocity modulation and the improved gun.

**Arcade (since version 56).** Cabinets did not use a TV but a 15 kHz RGB monitor. The Wells-Gardner K7000 is used, the most common one in the late 80s. According to the maker's manual it has P22 phosphor, 15.1 to 16.8 kHz, 12 MHz typical bandwidth (-3 dB) and a rise time under 50 ns. Since it only has an RGB input, there is no color separator, peaking or velocity modulation.

Vertical games look as in the cabinet: the monitor was mounted turned inside it, so the tube image is rotated on screen and scanlines run vertically.

Arcade assumptions:

- The beam spot is the one measured on a TV, because arcade tubes were TV tubes.
- The picture fills the 52.6 µs visible line, because the core does not report each board's pixel clock (CPS-2: 8 MHz for 384 dots; Neo Geo: 6 MHz for 320).

**PC Engine / TurboGrafx-16 (since version 57).** The video chip (HuC6260) counts 1365 cycles of a 21.477 MHz master clock per line, that is 227.5 color cycles, so the phase inverts every line. It outputs dots at 5.37, 7.16 or 10.74 MHz (1.5, 2 or 3 times the subcarrier). Since build 135 (review by [beans](https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88)), 263-line frames: bit 2 of the HuC6260 control register switches between 262 and 263 lines, most games use 263 and [MAME](https://github.com/mamedev/mame/blob/master/src/devices/video/huc6260.cpp) starts at 263. With 263, the phase inverts every frame. The core does not report that bit. Up to build 134, 262 lines (fixed phase). The TurboGrafx-16 only had an RF output, and it starts that way. The core delivers the chip's RGB palette and the chain does the encoding.

**Sega 32X (since version 57).** It follows Mega Drive timing. The 32X mixes its picture with the console's RGB and sends it through its own encoder, a custom Rohm part with no datasheet, so there is no luma trap.

**Commodore 64 (since version 57).** The NTSC VIC-II has an 8.18 MHz dot clock (16/7 of the subcarrier), 520 dots per line (227.5 color cycles) and 263 lines, so the phase moves half a cycle per frame. In wide modes the core delivers each dot twice: 32/7 of the subcarrier per delivered pixel (up to build 134, 8/7 was used, a 4× error). Besides RF and composite, it had separate luma and chroma for the 1702 monitor, equivalent to S-Video. It starts on RF.

**Naomi and Atomiswave (since version 57).** They run on the same core as the Dreamcast. Naomi outputs 640 × 480 progressive at 31 kHz, and its DIP switch 1 picks 15 or 31 kHz. The Naomi Universal cabinet had a 29" 31 kHz monitor. The spot is computed as for PC monitors: FWHM = 1.3 × pixel pitch.

Naomi assumptions:

- Monitor bandwidth: 30 MHz.
- Visible area: 520 × 390 mm.
- Timing: VGA's (25.175 MHz).

**Windows window (build 120; File → "Show a window on the TV…").** Not a console: any open window (a browser with YouTube, a video player, another program) enters the chain as if it were one. It is captured with Windows.Graphics.Capture (Windows 10 1903 or later), even when another window covers it, and delivered like a DVD player's output: 704 active samples per line at 13.5 MHz (the standard video sampling rate, 4:3 picture), 480 interlaced lines and 59.94 fields per second. Each sample averages the area of the window that falls on it, like a scaler; a window that is not 4:3 gets black bars, like a DVD on a 4:3 TV. A 24 or 30 fps video spreads over the fields on its own, as DVD players did. Color is not converted: it enters as RGB and the NTSC encoder applies its coefficients, as in a real player. It has its own settings and starts from the same factory values as the PS2 and the GameCube. Limits: the sound comes from the captured program and arrives one or two frames ahead of the picture; copy-protected video and, on many PCs, the browser's fullscreen video come out black, because Windows does not hand them to the capture.

## Cable and luma/chroma separation

With composite, luma and chroma travel mixed and the TV separates them; how it separates them decides how much dot crawl and how many color fringes show. With S-Video they arrive separate (Y and C) and with RGB the three colors arrive directly: there is no separator or decoder.

**Notch filter (TVs from the NES, Mega Drive and Super Nintendo era).** Chroma is taken with a 2 to 4 MHz band-pass centered at 3.0 MHz (gain 1 at fsc). Only a narrow ±0.31 MHz trap around fsc is removed from luma (width taken from an RCA patent):

```latex
C = \mathrm{BP}_{2\text{–}4\,\mathrm{MHz}}(S),\qquad Y = S - \mathrm{BP}_{\pm 0.31\,\mathrm{MHz}}(S)
```

What the trap lets through of the chroma sidebands stays in luma: those are the dot-crawl dots on edges. The band-passes are Gaussians modulated at fsc (σ = 0.1325 / width in µs, −3 dB cutoff at ±width).

**2-line comb filter (high-end 90s TVs).** Chroma comes from the difference with the previous line of the same field:

```latex
C = \tfrac12\left(S_\ell - S_{\ell-1}\right),\qquad Y = S - C,\qquad g = \tfrac12\left(1 - e^{-i2\pi s}\right)
```

The reference burst goes through the same filter, so the TV locks to the rotated color: the demodulator compensates the rotation arg(g) and the gain 1/|g|. What remains of the chroma in luma is |cos(π s)| of its amplitude.

**3-line comb filter (2000s TVs, such as the Sony WEGA FS).** It uses the line above and below; its gain is real, with no phase rotation:

```latex
C = \tfrac{1}{4}\,(2S_n - S_{n-1} - S_{n+1}),\qquad \text{chroma left in luma} = \tfrac{1}{2}\,(1 + \cos 2\pi s)
```

| Console | Advance s | Chroma in luma, 2-line comb | 3-line comb | Separator |
| --- | --- | --- | --- | --- |
| N64, PS2, GameCube, Saturn, PlayStation, PC Engine | 1/2 | 0 % | 0 % | The chosen TV's |
| Super Nintendo, NES | 1/3 | 50 % | 25 % | The chosen TV's |
| Mega Drive, CGA | 0 | 100 % (the comb would erase the color) | 100 % | Notch, no option |

The separator is set by the chosen TV profile ("TV profiles" section). Since version 38 the Super Nintendo and NES go through the TV's comb: [crtdatabase](https://crtdatabase.com/crts/sony/sony-kv-32s45) documents many dots with 2-line combs in 240p over composite. The Mega Drive stays on the notch: its phase repeats every line and an adaptive comb falls back to its notch. Real combs were adaptive and their logic is not published, so the model is the worst case.

**Adaptive comb (build 127).** TVs with a comb did not use it blindly: where the neighbouring line had another colour, they switched to the notch. One published logic is Raytheon's ([US 5,663,771](https://patents.google.com/patent/US5663771A/en), 1997): at each point it compares the colour from the comb with that of a plain band-pass filter, in amplitude and in phase, and if the comb's is larger or in another phase it treats it as "illegal" and uses the other, with a cross-fade between the two. The program does that: it estimates amplitude and phase of both by demodulating about two subcarrier cycles (Hann window, mean luma removed), undoes the comb's complex gain and blends with k = sat((1.25 − r)·4) · sat((cos Δ − 0.5)·2), where r is the amplitude ratio and Δ the phase difference. The patent gives no thresholds: the 25 % and 60° are estimates (D). Effect: at a horizontal edge between two colours, or between colour and grey, the comb no longer leaves false colour on the neighbouring line; in even areas the comb stays whole, so the SNES and NES dots in 240p (which the comb does not detect as an error) remain, as on real TVs. **Per TV (build 128):** it is on only where there is a source. Today that is only the KV-32XBR48: a 3D comb falls back to its line comb when the picture changes ([Sony training manual](https://www.manualslib.com/manual/2874453/Sony-Kp-43t70.html?page=16): 2D comb with 1H and 2H delays, plus a frame comb). For the other TVs with a comb, nothing says whether theirs adapted, so they keep the fixed comb, which is the math with no assumptions; the "Adaptive comb" box lets you try the other option and marks the TV as modified by hand.

**Panasonic CT-27SF35 (build 128).** It used to have a notch, with no source. Its [service manual](https://archive.org/details/ct27sf35w) (AMEDP323 chassis) includes a "Comb Filter" schematic, and the [CT-27SF25W](https://crtdatabase.com/crts/panasonic/panasonic-ct-27sf25w), with the same AN5308NK jungle, uses Panasonic's MN8284 2-line digital comb. The same comb is assumed (C).

Compared with photos of a Sony WEGA KV-27FS210 with a 1CHIP SNES, the separator (notch, 2-line or 3-line comb) barely changes the grass rainbow in Super Ghouls'n Ghosts: the remaining excess came from the chroma bandwidth (below).

**Receiver bandwidths.** Luma 4.2 MHz; chroma 0.8 MHz on consumer TVs and 1.3 MHz on PVM and BVM monitors, each with two cascaded RC stages (causal response, which smears in the scan direction, with the mean delay compensated):

```latex
h(t) = \frac{t}{\tau^2}e^{-t/\tau},\qquad f_c = \frac{0.6436}{2\pi\tau}
```

0.8 MHz is the typical chroma demodulation bandwidth in a [jungle chip datasheet, the NTE7150](https://web.archive.org/web/2023/https://www.nteinc.com/specs/7100to7199/pdf/nte7150.pdf) (0.5 to 1.5 MHz). With photos of the WEGA over S-Video, the fine color in the grass relative to RGB was ×0.8 on the real TV; at 1.3 MHz the program gave ×1.1 and at 0.8 MHz it gives ×0.84. That a studio monitor passes 1.3 MHz is an assumption.

**Limitations:** over RF the channel band and snow are modeled (next section), but not sync loss, color killing or some modulators' bars; the adaptive part of the combs is not there (worst case); the 4.2 MHz luma is the standard's and the 0.8 MHz chroma is a datasheet's typical value, not a measured receiver.

## RF connection (antenna or coax)

Since version 52 the cable can be RF: the console's composite goes through its RF modulator and into the TV's antenna input, on channel 3 or 4 (1 or 2 in Japan). Before the Y/C separator, the program applies two things that have data behind them: the channel band and the snow.

**Channel band.** RF modulators limit the video input to 4.2 MHz, with a ±1 to 1.5 dB response. In the TV, the Nyquist slope of the intermediate-frequency (IF) filter leaves the video flat after demodulation, and the sound trap cuts at 4.5 MHz. The Philips TDA9885 demodulator gives -3 dB at 3.95 MHz with its 4.5 MHz trap. Response used, linear phase because TVs equalized the IF filter's group delay:

```latex
H(f) = \begin{cases} 1 & f < 3.8\ \mathrm{MHz} \\ \cos\!\left(\dfrac{\pi}{2}\,\dfrac{f - 3.8}{0.8}\right) & 3.8 \le f \le 4.6\ \mathrm{MHz} \\ 0 & f > 4.6\ \mathrm{MHz} \end{cases}
```

Measured on the program's filter (Hann window): 0 dB up to 3.58 MHz, -1.5 dB at 4.08 MHz (upper edge of the color), -3.1 dB at 4.2 MHz and -14 dB at 4.5 MHz.

**Snow.** It is the receiver's white noise. It is added before the channel filter, generated anew every frame, and goes through the TV's separator, so it also dirties the color. Its level is set as an RF carrier-to-noise ratio. The four values are the ones TASO associated with its picture-quality grades, kept here only as a reference for what reception each one matched:

| Grade | RF | Video | RMS noise (white = 1) |
| --- | --- | --- | --- |
| Excellent: no perceptible snow | 45 dB | 41 dB | 0.0089 |
| Fine: snow just perceptible | 35 dB | 31 dB | 0.028 |
| Passable | 29 dB | 25 dB | 0.056 |
| Marginal | 25 dB | 21 dB | 0.089 |

Video S/N (blanking to white against RMS noise) is taken 4 dB below the RF figure, from the equivalence in Jerrold's CATV handbook (39 dB video ≈ 43 dB RF). With σ the per-sample noise and h the channel filter:

```latex
\sigma_{\text{video}} = 10^{-S/N/20} = \sigma\,\sqrt{\textstyle\sum_n h_n^2}
```

The default is the excellent grade: a console on a short coax. Commercial modulators give 40 to 60 dB of video S/N, and the FCC asks cable systems for 43 dB between carrier and noise.

**What is not modeled, and why.**

- **Color saturation.** The IF filter lowers the color subcarrier by 0.9 dB (EPCOS M3654K) to 2.4 dB (EPCOS M3568M). But it lowers the reference burst equally, and the TV's automatic color control makes up for it.
- **920 kHz beat.** It is the 4.5 MHz sound against the 3.58 MHz color. Demodulator datasheets measure it with the sound 10 to 24 dB under the picture carrier, and give it 40 to 64 dB under the color: NJM2542 40 dB typical; Philips TDA9808, 64 dB. The beat grows with the sound level. With a real modulator's (about 15 dB under the picture) and the IF sound trap (24 to 43 dB more), it ends up about 60 to 80 dB under the color: invisible. It showed when fine tuning was off toward the sound, which is not modeled.
- **Sync loss, color killer and jail bars.** Sync loss and the color killer at very weak signal, and some modulators' vertical bars, are not modeled: I found no measurements.

## Color decoding

The TV demodulates U and V with the burst's phase and converts them to RGB with its chip's axes; by default the Sony CXA2025AS's are used with the US axis, which is what TVs in the Americas had.

**Demodulation** (with the comb's rotation where it applies):

```latex
U = 2C\sin(\phi + \theta_{\text{comb}}),\qquad V = 2C\cos(\phi + \theta_{\text{comb}})
```

**RGB matrix.** Each color difference is demodulated on an axis of angle α and gain g relative to B−Y (which equals 2.032 times U):

```latex
(X - Y) = g \cdot 2.032\,(U\cos\alpha + V\sin\alpha)
```

| Decoder | R−Y | G−Y | B−Y | Source |
| --- | --- | --- | --- | --- |
| NTSC standard | 90° × 0.56 (1.140 V) | −0.395 U − 0.581 V | 0° × 1 (2.032 U) | Studio matrix |
| Sony CXA2025AS, Japan | 95° × 0.78 | 240° × 0.30 | 0° × 1 | [Sony CXA2025AS](https://www.alldatasheet.com/datasheet-pdf/pdf/46738/SONY/CXA2025AS.html), AXIS register = 0 |
| Sony CXA2025AS, US | 112° × 0.83 | 252° × 0.30 | 0° × 1 | Sony CXA2025AS, AXIS register = 1 |
| Sanyo LA7610 / 7615 / 7625 | 104° × 0.90 | −122° × 0.30 | 0° × 1 | Sanyo datasheet |
| Philips TDA837x / 884x, US matrix | 100°, B−Y gain | 235° × 0.30 / 1.14 | −10° × 1 | Philips datasheet (MAT = 1) |
| Sanyo LA76814 | 105° × 0.90 | −118° × 0.30 | 0° × 1 | Sanyo datasheet |
| Panasonic AN5308NK | 88° × 0.56 | −0.509 (R−Y) − 0.194 (B−Y) | −2.5° × 1 | Panasonic datasheet |
| Toshiba TB1253AN (JVC D-Series), mode 4 | 105° × 0.89 | 240° × 0.34 | 0° × 1 | Toshiba datasheet (phase and amplitude table), factory mode of the AV-27D302 |
| RCA ColorTrak E13169GM (1989), measured | 97° × 0.90 | 257° × 0.30 | 0° × 1 | Colorimeter ([PlainOldPants, libretro forum](https://forums.libretro.com/t/plainoldpantss-shader-presets/45498/91)); the G−Y angle follows from his published offsets (his text says "about 237°"). One set (C) |
| RCA CT-100 (1954), I/Q demodulator | 90° × 0.56 (I at 123°, Q at 33°) | −0.395 U − 0.581 V | 0° × 1 | [Kirkwood and Torre, RCA Review, 1954](https://antiqueradio.org/art/THE%20CT-100%20COMMERCIAL%20COLOR%20TELEVISION%20RECEIVER.pdf): the 1953 standard axes; I up to about 1.5 MHz, Q through a 0.5 MHz low-pass |
| Sony CXA1870S (KV-13M20), US axis | 112° × 0.80 | 252° × 0.30 | 0° × 1 | [Sony datasheet](https://manualmachine.com/sony/cxa1870s/3925000-datasheet), typical values with AXIS = 1 (min and max: ±7° and 0.7 to 0.9); almost the CXA2025AS |

Common rule: B−Y with the standard's gain (2.032 U); the other axes relative to it, per each datasheet.

Check: the sky in Super Mario Bros. (NES color $22) comes out A679FF with the standard and 5F91FF with the US axis, nearly equal to the blue of palettes captured from real consoles (5C94FC).

**I/Q demodulator (RCA CT-100, build 132).** The first color TVs demodulated on the I (123°) and Q (33°) axes of the 1953 standard, with different bandwidths: I up to about 1.5 MHz and Q through a 0.5 MHz low-pass ([Kirkwood and Torre](https://antiqueradio.org/art/THE%20CT-100%20COMMERCIAL%20COLOR%20TELEVISION%20RECEIVER.pdf); [antiqueradio.org](https://antiqueradio.org/RCACT-100TelevisionDesign.htm)). The axes are the standard's; what is particular is the filter. The program rotates chroma to I and Q, filters each with its own kernel and rotates back to U and V; with both filters equal, the round trip gives exactly the standard decoder (checked).

**Black at 7.5 IRE (off by default since version 38.5).** The US standard put black at 7.5 IRE and a TV calibrated for broadcasts expected it there; consoles output it at 0 IRE, so with the checkbox on everything below sinks:

```latex
v' = \frac{v - 0.075}{1 - 0.075}
```

At home the brightness knob was set by eye, and games were designed in Japan, where TVs have no such step. So the factory value treats the console's black as black. Measured with Super Ghouls'n Ghosts against a photo of a real WEGA, each area as a fraction of white:

| Area | With 7.5 IRE | Without 7.5 IRE | Real TV |
| --- | --- | --- | --- |
| Dirt | 52 % | 64 % | 68 % |
| Big trunk | 35 % | 48 % | 60 % |
| Background trees | 5 % | 10 % | 27 % |

The remaining difference in the very dark areas is attributed mostly to the camera, which lifts shadows.

**Tube curve:** L = max(v', 0)^γ with γ = 2.4 (adjustable from 2.0 to 2.8).

**Limitations:** eight specific chips; other brands used similar but not identical axes. The skin-tone correction some chips had is not modeled. In photos of a WEGA, all color came out rotated about 12° toward red over S-Video; it is not applied because its origin (tint, chip or the 1CHIP SNES's encoder) cannot be separated.

**Tint knob (since version 53).** Every NTSC TV had a tint control to fix skin tones. The circuit shifts the phase of the demodulator's 3.58 MHz reference, which amounts to rotating the (U, V) vector around gray, before the chip's matrix:

```latex
\begin{pmatrix} U' \\ V' \end{pmatrix} = \begin{pmatrix} \cos\theta & -\sin\theta \\ \sin\theta & \cos\theta \end{pmatrix} \begin{pmatrix} U \\ V \end{pmatrix},\qquad -50^\circ \le \theta \le 50^\circ
```

With positive θ, skin (about 123°) moves toward yellow and green; with negative θ, toward red and purple. The range comes from datasheets: Panasonic AN5192K, ±50° typical (30 to 65); NTE1890, ±50° minimum; Philips I²C-bus chips, ±40°. At 0 it sits at the nominal point. It applies to composite, RF and S-Video, but not to RGB, which has no subcarrier.

## TV profiles

Each profile sets what depends on the TV: decoder, separator, tube color, velocity modulation, gun, peaking, overscan, size and chroma bandwidth. A model is added only if there is data on its chip, its separator and its tube. The default TV is the Sony KV-27S22.

| TV | Decoder | Separator | Tube color | SVM | Gun | Chroma (MHz) |
| --- | --- | --- | --- | --- | --- | --- |
| Sony Trinitron KV-27S22 (1997; default up to build 141) | CXA2025AS, US | Notch | 9300 K + 27 MPCD, SMPTE C | No | Typical | 0.8 |
| Sony Trinitron KV-27S25 (1996) | CXA2025AS, US | 2-line comb | 9300 K + 27 MPCD, SMPTE C | No | Typical | 0.8 |
| Sony WEGA KV-27FS (2001-2005) | Standard (measured from photos) | 3-line comb | 9300 K + 27 MPCD, SMPTE C | No | Typical | 0.8 |
| Panasonic CT-27SF35 (1998) | Panasonic AN5308NK | 2-line comb (assumed, C) | 9300 K + 27 MPCD, SMPTE C | Yes | Typical | 0.8 |
| RCA F27676BC / G27681CK | Sanyo LA7610 | Notch | 9300 K + 27 MPCD, SMPTE C | No | Typical | 0.8 |
| Philips-Magnavox TP2784 | Philips, US matrix | Notch | 9300 K + 27 MPCD, SMPTE C | No | Typical | 0.8 |
| Sony PVM-20M2U | Standard | 2-line comb | P-22, D65 (neutral) | No | Improved | 1.3 |
| Sony PVM-14M2U (13") | Standard | 2-line comb | P-22, D65 (neutral) | No | Improved | 1.3 |
| Sony PVM-20M4U | Standard | 2-line comb | SMPTE C, D65 | No | Improved | 1.3 |
| Sony BVM-20F1U / D20F1U | Standard | 2-line comb | SMPTE C, D65 | No | Improved | 1.3 |
| JVC AV-27D302 (D-Series, 2001) | Toshiba TB1253AN, mode 4 | 3-line comb | 9300 K + 27 MPCD, SMPTE C | No | Typical | 0.8 |
| Sony Trinitron KV-32XBR48 (1997, 32") | CXA2025AS, US | 3D comb, as 3-line | 9300 K + 27 MPCD, SMPTE C | Yes | Typical | 0.8 |
| Commodore 1084S (monitor, 1988, 13") | Philips TDA4570 (standard) | Notch | 9300 K + 27 MPCD, SMPTE C | No | Typical | 0.8 |
| RCA ColorTrak E13169GM (1989, 13") | Measured (97°, 257°) | Notch | Measured phosphors and white | No | Typical | 0.8 |
| RCA CT-100 (1954, 15") | 1953 I/Q (standard) | Notch | 1953 phosphors, Illuminant C | No | Typical | 1.5 (I); Q 0.5 |
| Sony Trinitron KV-13M20 (1996, 13") | CXA1870S, US | Notch | 9300 K + 27 MPCD, SMPTE C | No | Typical | 0.8 |

Settings are applied in layers: the console's signal (fixed), its factory values, the TV profile on top and, finally, manual tweaks. "Factory defaults" returns to the first two layers plus the chosen TV; if something from the profile is changed, the TV shows as "modified by hand". All profiles put black at 0 IRE (see "Black at 7.5 IRE").

The KV-27S22 has the same jungle chip and tube (A68KZJ50X) as the KV-27S25, but only antenna and composite inputs, with no comb chip. The WEGA uses standard axes because, with photos of a KV-27FS210 over S-Video and RGB, the standard reproduces the colors with half the error of the US axes. Left out for lack of chip data: the 1080i Sony KV-34XBR960.

**TVs added in 1.0.0-beta.3 (build 119).** Each comes in with its chip's data; what is missing is a stated assumption.

* **JVC AV-27D302 (D-Series, 2001).** Toshiba TB1253AN jungle chip, Toshiba TC90A53N 3-line digital comb and a 0.87 mm slot-mask tube (crtdatabase). The [TB1253AN datasheet](https://cdn.sunthar.com/documents/shared/6ba60dee-f5af-44d4-a7ca-c068df2883c7-TOSHIBA_1253AN_DS_JP.pdf) gives four bus-selectable color matrices, each with two attenuations. The [AV-27D302 service menu](https://www.manualslib.com/manual/772834/Jvc-Av-27d302.html?page=8) ships with CD MATRIX 003, R Y GAIN 001 and G Y PHAS 001: mode 4 with both attenuations, R−Y at 105° × 0.89 and G−Y at 240° × 0.34. No scan velocity modulation, since it is not in that menu. Assumption: the cool consumer white. The comb's vertical edge enhancement is not modeled.
* **Sony Trinitron KV-32XBR48 (1997, 32").** The same CXA2025AS as the KV-27S25, with the US axis. Its velocity modulation cannot be turned off, not even in the service menu (sector.sunthar.com). Its digital 3D comb uses the previous frame, but in 240p the chroma phase does not flip from frame to frame and an adaptive comb works with lines; assumption: a 3-line comb. Assumption: a 0.90 mm grille, the published pitch of the PVM-3230's A80JYV10X tube, from the same family as its A80JYV50X.
* **Commodore 1084S (1988, 13" monitor).** Philips CM8500 chassis. The NTSC version decodes with the Philips TDA4570, per the 1084 schematic. Its [datasheet](https://rcl-radio.ru/wp-content/uploads/2014/09/TDA4570.pdf) gives axes at 90° and an (R−Y)/(B−Y) ratio of 0.79 typical (0.71 to 0.87), which is the standard's (0.701 / 0.886): standard axes, documented. No comb. A 0.42 mm slot mask, visible only in the magnifier. Assumptions: overscan, chroma bandwidth and spot of an ordinary TV.
* **RCA ColorTrak Remote E13169GM (1989, 13").** Measured with a colorimeter by PlainOldPants (libretro forum): no comb filter, measured demodulation axes (R−Y 97° × 0.90, G−Y 257° × 0.30), measured phosphors and white (red 0.599/0.356, white about 9300 K). The mask is not documented: the 0.42 mm slot mask of the 1084S, also 13", is assumed. It is the only TV in the program with data measured on a real unit (C).
* **RCA CT-100 (1954, 15"), build 132.** The first mass-produced color TV. 15GP22 tube with a flat mask and a phosphor plate separate from the face glass ([Early Television](https://www.earlytelevision.org/Deksnis/the_15gp22.html)): 11½ × 8⅝" picture with rounded ends and 195,000 dot trios ([National Radio Club](https://nationalradioclub.org/articles/tm10a/); [US patent 2,896,109](https://patents.google.com/patent/US2896109A/en)). I/Q decoder (above), subcarrier trap in the luma (notch) and a 1 µs Y delay; chroma band 2.4 to 5.0 MHz ([Kirkwood and Torre](https://antiqueradio.org/art/THE%20CT-100%20COMMERCIAL%20COLOR%20TELEVISION%20RECEIVER.pdf)). 1953 phosphors with their persistence (see Tube color and Long phosphor afterglow) and Illuminant C white, the 1953 standard's ([Early Television](https://www.earlytelevision.org/ct-100_color_setup.html); [VideoKarma](https://videokarma.org/showthread.php?p=3094312)). Assumptions: 0.62 mm dot mask, derived from the trio count (D); the program's typical beam spot (no data found); peaking and SVM off (not on record); tube curve, the same as the other TVs. The rounded ends of the picture and the convergence color fringes, which varied set by set, are not modeled. No console was ever played on a CT-100: it is a historical reference.
* **Sony Trinitron KV-13M20 (1996, 13"), build 136.** The small bedroom Trinitron, chosen because its grille shows at full screen on a 1080 display (3.27 pixels per trio, drawn at 3). BA-3 chassis with the CXA1870S jungle and an A34JBU70X or A34JBU10X tube ([crtdatabase](https://crtdatabase.com/crts/sony/sony-kv-13m20)). The CXA1870S has a chroma trap, no comb and no velocity modulation output ([datasheet](https://manualmachine.com/sony/cxa1870s/3925000-datasheet)): no comb and no SVM. Assumed: consumer white and phosphors, typical beam spot and peaking.

**Comparison with photos of an RGB-modded KV-27S22 (version 89, no changes).** The [Sunthar guide](https://sector.sunthar.com/guides/crt-rgb-mod/sony-kv-27s22.html) shows the mod: S-Video enters through the IC1261 switch (Mitsumi MM1311A) with luma and chroma separate, with no chroma trap, and RGB enters the CXA2025AS on pins 17 to 20, the on-screen menu input, after the decoder and the sharpness peaking. Its photos of Super Mario World, Super Metroid, Mega Man X and Sonic, set beside program captures with the same profile and cable, match in colors, scan lines and overscan. Two differences remain open:

- The TV looks sharper horizontally. The program limits RGB to 4.2 MHz per channel, an assumption: the CXA2025AS datasheet gives no frequency response for the RGB input.
- The program shows more of the gap between lines in light areas, and more glow around bright shapes. The photos cannot measure this: their whites are clipped (254 of 255), which widens everything bright.

Photos without overexposure, ideally of the 240p Test Suite, or the jungle's RGB input bandwidth, are needed before changing any value.

**Mask of each profile (grille data).** Mask type and triad pitch of each tube, as used by the phosphor grille:

| Profile | Tube | Mask | Pitch | Status |
| --- | --- | --- | --- | --- |
| Sony PVM-20M2U | [M49KGH11X](https://crtdatabase.com/crts/sony/sony-pvm-20m2u) | Aperture grille | 0.40 mm | From Sony's series brochure ([PVM-20M2MD](https://ConsoleMods.org/wiki/images/b/bb/PVM-20M2MD_PVM-14M2MD_Brochure.pdf)) |
| Sony PVM-14M2U | [M34KBE11X](https://crtdatabase.com/crts/sony/sony-pvm-14m2u) | Aperture grille | 0.25 mm | Data |
| Sony PVM-20M4U | [M49LCB20X (HR Trinitron)](https://crtdatabase.com/crts/sony/sony-pvm-20m4u) | Aperture grille | 0.31 mm | Data |
| Sony BVM-20F1U | Super fine pitch Trinitron | Aperture grille | 0.30 mm | From [Sony's manual](https://caraudio.manualsonline.com/manuals/mfg/sony/bvm_14f5u_14f5e.html?p=8) |
| Sony KV-27S25 and KV-27S22 | [A68KZJ50X](https://crtdatabase.com/crts/sony/sony-kv-27s22) | Aperture grille | no data | References: later 27" curved Trinitron, 0.75 mm ([KV-27S46](https://crtdatabase.com/crts/sony/sony-kv-27s46)); 27" "fine pitch" PVM-2530, 0.73 mm |
| Sony WEGA KV-27FS | [M68LNH050X (FD Trinitron)](https://crtdatabase.com/crts/sony/sony-kv-27fs210) | Aperture grille | no data | Finer than 27" curved Trinitrons ([KV-27FS12](https://crtdatabase.com/crts/sony/sony-kv-27fs12)) |
| Panasonic CT-27SF35 | [M68LNK161X](https://crtdatabase.com/crts/panasonic/panasonic-ct-27sf35) | Slot | no data | 27" slot references: 0.87 mm (Samsung, [CT-27G6](https://crtdatabase.com/crts/panasonic/panasonic-ct-27g6e)), 0.80 mm ([Hitachi 27CX01B](https://crtdatabase.com/crts/hitachi/hitachi-27cx01b)) |
| RCA F27676BC | [A68ADT27X01](https://crtdatabase.com/tubes/a68adt27x01) | Slot | no data | Same as above |
| Philips-Magnavox TP2784 | [A68AJB82X](https://crtdatabase.com/crts/philips-magnavox/philips-tp2784-c101) | Slot | no data | Same as above |
| JVC AV-27D302 | A68QDN891X (Samsung) | Slot | 0.87 mm | Data (crtdatabase) |
| Sony KV-32XBR48 | A80JYV50X | Aperture grille | 0.90 mm | Assumption: the PVM-3230's A80JYV10X, same family |
| Commodore 1084S | Philips M34EAQ | Slot | 0.42 mm | Data (crtdatabase); magnifier only |
| RCA ColorTrak E13169GM | no data | Slot | 0.42 mm | Assumed: the 1084S's, also 13" |
| RCA CT-100 | 15GP22 | Delta dots | 0.62 mm | Assumed: 195,000 trios ([TM-10A](https://nationalradioclub.org/articles/tm10a/)) over the 292 × 219 mm picture (area per trio 0.866 × pitch²); at 1600 screen lines the real rows fall 2.26 pixels apart and are drawn at 2 (−12 %, see Dot mask) |
| Sony KV-13M20 | A34JBU70X | Aperture grille | 0.60 mm | Single-source figure: crtdatabase lists it for the [KV-13TR28](https://crtdatabase.com/crts/sony/sony-kv-13tr28), with the same tube; at 1080 display lines it gives 3.27 pixels per trio |

Professional monitors have published pitches; consumer TVs do not. The three slot-mask sets need a different shape: columns of vertical slots cut by horizontal bridges and offset half a slot between neighboring columns, so light does not form continuous stripes as on a Trinitron. Consumer tubes' pitch is not published: the table's assumptions are used, to be confirmed with tube datasheets or scaled macro photos. Slot and bridge lengths come from patents (below).

**Grille brightness (versions 92 and 100).** In the tube each stripe gets the whole triad's energy and glows about three times brighter; a monitor cannot push a subpixel past its maximum. Version 91 left the picture at one third of the brightness. Version 92 raised each pixel's gain until its strongest channel touched the maximum, equally in all three channels. Measured on fullscreen captures (stripe row R, G, B):

| Game | Version 91 | Version 92 | Gain |
| --- | --- | --- | --- |
| Super Mario World, sky | 169, 190, 180 | 225, 255, 233 | \~2× (green hits 255) |
| Sonic, sky | 20, 31, 195 | 28, 42, 255 | \~1.8× (blue hits 255) |
| Mega Man X, green floor | 18, 50, 15 | 36, 86, 33 | 2.9× (full) |

That gain flattened bright areas. With K the grille's peak (about 3 times its average), every channel above 1/K came out at the same peak: about 0.33 linear light, around 60 % in screen values. Gradients and detail in bright areas were lost; those were the burned-out areas of Street Fighter II with the arcade grille.

Version 100 lowers the grille's contrast in bright areas instead of clipping. With m the grille at each pixel (average 1, peak K), c the pixel's strongest channel and d the grille's depth:

```latex
L = c\,\bigl(1 - d + d\,m\bigr), \qquad d = \min\!\left(1,\ \frac{1/c - 1}{K - 1}\right)
```

Average light stays exact at every level and the stripes' peak just touches the monitor's maximum. Up to c = 1/K the grille is complete; on pure white it disappears. With the Sony (3 pixels per triad, K = 3):

| Strongest channel light (linear) | Grille depth | Average light | Stripe peak |
| --- | --- | --- | --- |
| 0.10 | 100 % | 0.10 | 0.30 |
| 0.30 | 100 % | 0.30 | 0.90 |
| 0.50 | 50 % | 0.50 | 1.00 |
| 0.70 | 21 % | 0.70 | 1.00 |
| 1.00 | 0 % | 1.00 | 1.00 |

A CRT showed the stripes on white too. That needs light above reference white, which only an HDR output gives; inside the magnifier they show by lowering the exposure (see "Pause and magnifier").

**HDR output (build 111; experimental, untested on a real HDR monitor).** Off by default. When on and Windows HDR is active on that monitor, presentation switches to scRGB (floating-point linear light, 1.0 = 80 nits). The picture's white sits at B nits (200 by default) and H = peak / B is how much more the monitor gives; the peak is the one Windows reports (DXGI), or 1000 nits if it reports none. The grille uses the same calculation as above with H in place of 1:

```latex
d = \min\!\left(1,\ \frac{H/c - 1}{K - 1}\right)
```

With H ≥ K (for example, a 200-nit white on a 1000-nit monitor gives H = 5, with K = 3) the grille stays complete up to pure white: average light 1.0, stripe peak 3.0 times white. In the beam scan (F8), each point emits up to H times white for 1/H of the time, so total light is unchanged and the picture does not dim. Screenshots, recordings and exported videos are computed separately in SDR. These numbers come from a Python model of the same calculation; they have not been measured on screen.

**Which profiles get a** **grille.** Fullscreen on the 16" panel (0.135 mm pixel), a 27" picture is scaled ×0.52: 27" TVs (0.73–0.87 mm pitch) give about 2.9–3.4 pixels per triad and can be drawn; professional monitors (0.25–0.40 mm) give 1.6–2.1 and would only produce moiré, and at their viewing distance the mask was not visible either. The grille computes pixels per triad from the picture's size in pixels and the tube's size in mm, and turns off below about 2.5. Sony sets get continuous stripes; Panasonic, RCA and Philips get slots with bridges offset half a slot.

**The program's vintage monitors.** Pixels per triad fullscreen on the 16" panel (1600 pixels tall over the tube's visible height; on dot masks, the horizontal triad is 0.87 times the published pitch):

| Monitor | Mask and pitch | Pixels per triad | Grille |
| --- | --- | --- | --- |
| 15 kHz arcade (Wells-Gardner K7000, 19") | Slot; the tube varied (Zenith, RCA). Zenith 19": 0.74 mm ([A48ACB32X](https://crtdatabase.com/crts/zenith/zenith-a19a02d)) and 0.81 mm ([A48ACB02X](https://crtdatabase.com/crts/zenith/zenith-se1911w)) | \~4.1–4.5 | Yes, the best to draw |
| Naomi (Nanao MS-2932, 29") | Toshiba A68KJU96X tube, pitch not published. The MS-2930/2931's (A68KZN696X): slot, 0.80–0.96 mm horizontal and 0.75 mm vertical ([NEC 4PG](https://crtdatabase.com/crts/nec/nec-multisync-pg-2740-4pg)) | \~3.1 | Yes, with its relative's data as an assumption |
| IBM 5153 (CGA) | Dot, 0.38 mm ([crtdatabase](https://crtdatabase.com/crts/ibm/ibm-5153)) | \~2.9 horizontal, \~1.7 between rows | Only in the magnifier: the honeycomb rows do not fit at normal size |
| IBM 8513 | Dot, 0.28 mm | \~2.5 | Only in the magnifier |
| IBM 5154 (EGA) | Dot, 0.31 mm (IBM) | \~2.3 | Only in the magnifier |
| NEC MultiSync 3D | Dot, 0.28 mm | \~2.0 | Only in the magnifier |
| Sony Multiscan 15sf | Aperture grille, 0.25 mm | \~1.9 | Only in the magnifier |
| Hypothetical Sony Multiscan 15sf (build 144) | Grille fitted to the picture (assumption) | exactly 3 | Always, sharp |
| Hypothetical IBM 5153 (build 145) | 2 × 2 pixel dots in a triangle (assumption) | 6 per triad along the row, rows every 2 | Always, sharp |

**Hypothetical Sony Multiscan 15sf (build 144).** All the 15sf's values (visible area, spot, bandwidth, 9300 K + 27 MPCD white) and only the grille assumed: exactly 3 pixels per triad with the current picture, like the hypothetical TV. At 1600 picture lines this is about a 0.40 mm pitch on a 213 mm tall tube, against the real 0.25 mm: coarser, but visible at any resolution. No real PC monitor draws its mask below about 1700 picture lines. 
**Hypothetical IBM 5153 (build 145).** All the 5153's values (15 kHz CGA, RGBI colors, visible area, spot, bandwidth) and only the mask assumed: square 2 × 2 pixel dots of a single color, cycling red, blue and green along the row, with each row of dots shifted half a dot (1 pixel): the triangle layout of a dot-mask tube. Every pixel is lit in a single color, so it is sharp and each color concentrates light 3 times, like the 3-pixel grille (round dots with black between them, as in the real profiles, would need about 6). The dot pitch comes to about 3.46 pixels: 0.40 mm at 1600 picture lines on the 5153's 183 mm height, against the real 0.38 mm (the real one needs 1676 lines to be drawn). Assumptions: the size, which changes with the picture; the triangle 15 % taller than it should be (rows every 2 pixels instead of 1.73); and square dots instead of round ones. In the magnifier (build 146) they are drawn round, at the same positions and with black between them (60 % of the area covered, like the real profiles): the squares are what fits of those dots in the screen's pixels. No hypothetical NEC was made: the hypothetical 15sf already covers VGA, and the NEC's pitch (0.28 mm) would be far from the hypothetical one.

On the Naomi, the slot rows (0.75 mm) are close to the line spacing at 480 lines (about 0.86 mm): vertical moiré may appear, which could also be seen on the real tube.

**Typical slot-mask geometry (assumption shared by all slot profiles).** From tube makers' patents: slot vertical pitch of 0.6 to 1.0 mm in TV tubes ([US6570310](https://patents.google.com/patent/US6570310)); a 0.142 mm bridge with a 0.595 mm vertical pitch, a bridge/pitch ratio of 0.24–0.25 ([US6781301](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6781301)); neighboring columns offset by half a slot ([US6570310](https://patents.google.com/patent/US6570310)). Chosen values: 0.75 mm vertical pitch (the one measured on the Nanao MS-2930's tube), bridge 0.2 of the pitch (0.15 mm), half-pitch offset. On the 16" screen a 27" gives slots about 2.9 pixels tall and a bridge about 0.6 pixels: the bridge is drawn as partial darkening by the area it covers in each pixel.

**Grille texture: black matrix and Trinitron wires.** Black graphite sits between phosphor stripes. On stripe screens, phosphor width and black-matrix width are in a ratio of about 3:2 ([US5682079](https://patents.google.com/patent/US5682079)); on a flat tube, 150 µm of phosphor and 103 µm of black at the center ([US6972515](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6972515)). So phosphor fills about 60 % of each third of a triad. Total light does not change (the TV's measured brightness already includes it): it is only concentrated further. With one pixel per stripe, as on a 16" 2560 × 1600 panel, the pixel averages phosphor and black and the picture is unchanged; the black matrix only shows when about 5 or more pixels fit per triad (19" arcade on that panel, or higher-resolution screens), and is then drawn by covered area. Another slot example: 0.7 mm horizontal pitch, 0.9 mm vertical, 0.13 mm bridge, with the vertical pitch chosen from the line spacing to avoid moiré ([US4186326](https://patentimages.storage.googleapis.com/9b/27/c0/3ebe9e34e52fa4/US4186326.pdf)). Trinitron damper wires: on larger tubes, two horizontal wires equally spaced from each other and from the edges, which stop the grille vibrating ([Sony CTV-25 training manual](https://www.manualslib.com/manual/1173519/Sony-Ctv-25.html?page=11)); according to repairfaq, which mostly covers monitors, there is usually one below 15", two between 15" and 21" and up to three above, visible as very fine lines on bright pictures ([repairfaq](https://www.repairfaq.org/sam/crtfaq.htm)). They are tungsten, 10 to 30 µm across ([US5382871](https://patents.google.com/patent/US5382871), [US4682965](https://patents.google.com/patent/US4682965)). Implemented in build 140, only for the hypothetical grille TV ("Damper wires" checkbox, on by default): two wires at 1/3 and 2/3 of the height, 25 µm thick. Their shadow is drawn by covered area: at 27" and 1600 lines it takes about 10 % of the light from a single row, and unlike the grille it does not fade out in white. Two are drawn, as Sony's manual says for its TVs. Assumptions: the position at thirds (the manual says "equally spaced" with no measurements) and the 25 µm thickness (within the patents' range). They are not added to the real Sony profiles because the wire position for each tube was not found.

**Per-profile grille, implemented (version 93).** Pixels per triad come from the picture in pixels and the tube in mm (visible height = 0.6 × visible diagonal); the monitor's physical size is not needed. Under 2.5 pixels per triad it turns off. The triad and the slot pitch are rounded to whole pixels to avoid false stripes; within the triad each pixel shows the phosphor area that falls on it (60 % of the width, black matrix between stripes) and, on slot masks, what the bridges leave (0.2 of the 0.75 mm vertical pitch, offset half a slot between triads). Average light equals the no-grille picture; adaptive gain uses the pattern's most-covered pixel. Result fullscreen on the 16" panel: 27" Sony, 2.9 → 3 pixels; Panasonic, RCA and Philips, 3.1 → 3 with 3-pixel slots; 19" arcade, 4.3 → 4; Naomi, 3.1 → 3; PVM, BVM and PC monitors, off. Pending: the Trinitron damper wires (position unconfirmed).

**The grille in the TV list (build 137).** F3 works out, from the picture height of the last frame (or the monitor's, before the first), how each TV's grille comes out under these same rules, and shows it at the end of its name: sharp if the triad lands on a whole number of pixels that is a multiple of 3 (each color on whole pixels), visible if it is drawn without aligning, magnifier only if it does not fit. Dot masks never give whole pixels per color. Underneath, the chosen one with its pixels per triad and the lowest picture height at which it is drawn.

**Hypothetical TV (build 138; formerly "None in particular"; the default since build 142, on new installs, as the only one that draws the grille at any resolution).** Each console's own values and an aperture grille whose pitch is worked out from the tube height in the current picture: pitch = 3 × (0.6 × diagonal) ÷ height in pixels, so exactly 3 pixels per triad, one pixel per color. At 27": 1.14 mm at 1080 lines, 0.77 mm at 1600, 0.57 mm at 2160 and 0.29 mm at 4320. It is a stated assumption, not a model: the pitch changes with the picture size and, at 1080, is coarser than any 27" TV's. The "TV size" control still only sets the eye blur. The magnifier shows the same mask, enlarged. **Hypothetical Commodore 1084S (build 143; in builds 140 to 142, "hypothetical slot-mask TV" with each console's profile).** All the values of the Commodore 1084S in the table (TDA4570 with the standard axes, notch with no comb, M34EAQ tube with 9300 K + 27 MPCD white, 13"), and only the mask assumed: slots of 3 pixels per triad and 6 high (twice the triad), with a 20 % bridge and a half-slot offset on alternate triads, the brick pattern. That is what the real 1084S draws at 1600 lines (0.42 mm → 3.39 px, rounded to 3; 0.75 mm → 6.06 px, to 6); the hypothetical one keeps it at any resolution, including 1080, where the real one's mask does not fit. The pitch in mm changes with the picture size: that is the only assumption. It is the last one in the list.

**Dot mask (build 133).** The RCA CT-100's and four DOS monitors' masks run in rows every half pitch, much closer than the horizontal pitch. So that the pattern does not beat against the screen's pixels it is rounded to whole pixels. Drawing it at its real size with area sampling leaves moiré bands of 5 to 7 % in brightness (computed at 2560 × 1600), so it is drawn rounded when rows land at 2 pixels or more and the rounding changes the size by 15 % at most, in rows and in the horizontal trio; otherwise only in the magnifier. The log records each case's error. The CT-100: at 1440 and 2160 screen lines, −2 %; at 1600, −12 %; at 1080, +31 % (off). The DOS monitors: at 2160 lines, the 5153, 5154 and 8513 (−11 to +9 %); the NEC, magnifier only.

**Per-profile grille tests (versions 93 and 94).** Sony (stripes, 3 pixels): same as version 92. Panasonic over RGB (slots, 3 pixels): cuts every 3 rows, offset 1.5 rows between triads; no moiré (Super Mario World's sky averaged in 6-row blocks varies only between 61.9 and 63.0). Arcade, Street Fighter II (slots, 4 pixels): red, green across two pixels, blue; bridges every 4 rows, offset 2; channels summed per triad keep the color. White brightness versus the no-grille picture: Sony 33 %, Panasonic 27 %, arcade 22 % (in the 4-pixel triad red and blue concentrate in one pixel and gain must drop further); acceptable to the eye, with some areas looking blown out. Since version 94 the grille is a single setting for all systems, on by default; it turns itself off where it does not apply.

## PC monitors

With DOS games the picture goes through a PC monitor, not a TV; the program has five real models plus the CGA's composite output. The game picks the resolution; the monitor decides how it looks: spot size, line spacing, bandwidth and screen size.

**The spot.** Manufacturers did not publish spot size, but they set it by a measured rule: the spot's 50 % width divided by the pixel spacing at the resolution the monitor was built for (RAR). NIDL measured twelve 90s monitors: 1.0 to 2.1 at the center, and a typical display is set between 1.2 and 1.3 ([NIDL ADA361066](https://web.archive.org/web/2024/https://apps.dtic.mil/sti/pdfs/ADA361066.pdf)). 1.3 is used, the same horizontally and vertically, with the same growth with current as on the TV:

```latex
\mathrm{FWHM} = 1.3\,\frac{\text{visible width}}{N_{\text{monitor}}},\qquad \sigma = \frac{\mathrm{FWHM}}{2.3548}
```

**Double scan.** At 31 kHz, 200-line modes are drawn as 400: each game row is two lines, at ±1/4 row, each with half its energy. The CGA monitor runs at 15.7 kHz and draws 200.

| Monitor | Visible screen | Monitor resolution | Spot (FWHM) | 320 × 200 lines | Gap at white | Bandwidth |
| --- | --- | --- | --- | --- | --- | --- |
| IBM 5153 (1983, CGA RGBI) | 244 × 183 mm (assumed: 12") | 640 | 0.50 mm | 200, at 0.92 mm | 81 % | 16 MHz (assumed) |
| IBM 5154 (1984, EGA) | 244 × 183 mm (assumed: the 5153's) | 640 × 350 | 0.50 mm | 200, at 0.92 mm | 81 % | 16.257 MHz (the mode 2 clock, per IBM) |
| IBM 8513 (1987, VGA) | 212 × 155 mm | 640 × 480 | 0.43 mm | 400, at 0.39 mm | 5 % | 30 MHz (assumed) |
| NEC MultiSync 3D (1990, default) | 264 × 198 mm (13") | 1024 × 768 | 0.34 mm | 400, at 0.50 mm | 56 % | 45 MHz |
| Sony Multiscan 15sf (1994, Trinitron) | 285 × 213 mm | 1024 × 768 physical | 0.36 mm | 400, at 0.53 mm | 56 % | 60 MHz (assumed) |

At 640 × 480 the gap at white drops to 32 % on the NEC and Sony, and to 1 % on the 8513. A monitor built for more resolution than the game's shows the lines more; the 8513, built exactly for VGA, barely shows them.

**Color and glass.** White 9300 K + 27 MPCD and phosphors from a Philips monitor tube datasheet (M34EAQ: red 0.635, 0.340; green 0.315, 0.600; blue 0.150, 0.060), nearly the consumer TV's SMPTE C. Halation 3.5 % (the IEC limit, which is for monitors), with 46 % dark glass and the ring at 17.4 mm from the spot (\~10 mm glass, assumed) scaled to each screen's height. No current limiter: there is no data for a monitor's.

**Limitations:** the 1.3 RAR comes from late-90s 21" monitors and is also applied to the 5153 and 8513; the 5153, 8513 and Sony bandwidths were not published; the dot mask and aperture grille are not fit at normal size on a 2560 × 1600 panel and are drawn only inside the magnifier; beam slow motion does not work with the CGA's composite TV.

**IBM 5154 (EGA, since version 53).** It is a 13" tube with a 0.31 mm mask and two modes, which the monitor picks from the vertical sync polarity:

- **Mode 1:** 16 colors, 640 × 200, at 15.75 kHz. The program treats it like the 5153: no double scan, at 14.318 MHz.
- **Mode 2:** 64 colors, 640 × 350, at 21.85 kHz, with a 16.257 MHz clock.

IBM lists 14.318 and 16.257 MHz as "bandwidth". The second is used, since IBM does not publish the analog bandwidth. Choosing this monitor boots DOSBox with an EGA card.

Slow-motion timings in mode 2, from the standard mode 10h registers:

- 93 characters of 8 dots per line, that is 45.77 µs (21.85 kHz), 80 of them with picture.
- Horizontal sync starts at character 82, so the picture arrives 88 dots (5.41 µs) later.
- 366 lines per frame, which gives 59.7 Hz: the same figure the mode tables publish.
- Vertical sync is at line 350, so the picture starts 16 lines later.

Assumption: the 5154's visible area is not published, so the 5153's (244 × 183 mm) is used, with the same tube size. With 350 lines in 183 mm, the spot (FWHM ≈ 0.50 mm) almost fills the 0.52 mm line pitch: lines barely show. At 200 lines (0.92 mm pitch) they show as much as on the 5153.

## Edge peaking (aperture correction)

Peaking is that of TV chips: a three-tap delay line that raises luma around f0 = 2.5 MHz and leaves flat areas alone; the default, +1 dB at f0, is the center of the Sony CXA2025AS's control.

```latex
h_{\text{ap}} = \left[-\tfrac{k}{2},\; 1 + k,\; -\tfrac{k}{2}\right]\ \text{with taps at } \pm\tau,\quad \tau = \frac{1}{2f_0}\\
H_{\text{ap}}(f) = 1 + k\left(1 - \cos 2\pi f\tau\right)
```

k is chosen so the total luma response (4.2 MHz RC filter times aperture) at f0 equals what the control asks for: (1 + 2k) · |H\_RC(f0)| = 10^(dB/20).

| CXA2025AS data | Value |
| --- | --- |
| Sharpness control (SHARPNESS) | −8 dB (minimum), +1 dB (center), +5.1 dB (maximum) |
| Frequency f0 (SHP-F0) | 2.5 MHz (minimum) to 4.0 MHz |
| Chroma trap in luma | −37.5 dB at fsc |

Total response measured in the program at +1 dB:

| Frequency | 1.0 MHz | 2.0 MHz | 2.5 MHz | 3.0 MHz | 3.58 MHz | 4.2 MHz |
| --- | --- | --- | --- | --- | --- | --- |
| Gain | +0.6 dB | +1.2 dB | +1.0 dB | +0.3 dB | −1.0 dB | −2.6 dB |

**Limitations:** f0 fixed at 2.5 MHz (the chip allows up to 4.0 MHz; the factory value is not in the datasheet). Preshoot:overshoot ratio 1:1 (the chip allows up to 5:1; the datasheet contradicts itself on the initial value). No peaking on RGB, as on TVs.

## Beam spot and scanlines

The beam spot is a Gaussian with the size measured on a 27" TV tube, taller than wide, that grows with each gun's current; scanlines are not a separate setting, they come from the spot's height.

**Model scope.** It is an approximation of the beam's energy profile, not a reconstruction of the electron optics. A real spot is not exactly Gaussian or symmetric, and it changes with the focus type (electrostatic or magnetic), each gun's current, the tube geometry and the position on screen: it distorts at the edges. The model uses one spot measured at the center of a 27" tube, the same for all three guns and across the whole screen. The shadow or aperture mask is drawn separately, as the phosphor grille (see the TV profiles).

**Measured sizes** at the center of a 27" tube at 4 mA (a TV's peak current), width at 5 % of peak, from [RCA patent EP0443582](https://patents.google.com/patent/EP0443582A2/en):

| Gun | Width × height (mm) | σ width (lines) | σ height (lines) |
| --- | --- | --- | --- |
| Typical (older) | 2.30 × 3.49 | 0.26 | 0.39 |
| Improved | 1.94 × 3.44 | 0.22 | 0.39 |

Conversion: for a Gaussian, width at 5 % = 4.895 σ; line spacing of a 240-line field on that tube is 1.81 mm (visible height 405.6 mm, about 225 visible lines). The "improved" gun is the third of the four variants the patent shows. The spot is taller than wide on purpose: it offsets the extra vertical focusing of the self-converging yoke.

**Growth with current.** The current that fits in a spot grows with the 8/3 power of its size because of space charge (Morrell, RCA, 1974), so size grows with the 3/8 power of current, which is proportional to each gun's light:

```latex
\sigma(L) = \sigma_{\text{white}} \cdot \max\!\left(L^{3/8},\ 0.35\right)
```

**Horizontal beam:** each sample spreads its light with its own Gaussian; energy is conserved. **Vertical beam:** each line is an energy-conserving Gaussian stroke; in bright areas the spot grows and fills the gaps, in dark areas it shrinks and they show. Gap between lines in 240p, in physical light on the tube face:

| Light | 1.00 | 0.50 | 0.25 | 0.10 |
| --- | --- | --- | --- | --- |
| Gap | 18 % | 50 % | 80 % | 98 % |

In 480i the lines of the two fields touch. A control (0.8 to 1.2) multiplies the size, for tube-to-tube variation.

**16:9 mode (PS2 and GameCube).** Widescreen games send the same 640-wide picture squeezed horizontally. Some 4:3 TVs, such as the Sony WEGA FV, had a mode that shrank the vertical scan to 3/4. The "16:9" option under "Aspect ratio" simulates that mode: the picture becomes a letterbox with its correct shape, the spot is the same and the lines sit at 3/4 of their spacing. Measured in lines, spot widths grow by 4/3, and halation uses that geometry.

**Limitations:** the 35 % minimum is estimated and, since build 125, adjustable in F3 (only monitor data was found: 0.45 mm at 100 µA versus 0.70 mm at 500 µA, which shrinks less than the 3/8 law gives: 0.64 against 0.55). The patent does not say whether the 4 mA is for one gun or all three: sizes may vary by about ±20 %. Screen center only: the more distorted spot at the edges is not modeled. Each tube's mask is drawn as the phosphor grille (see the TV profiles); at 2560 × 1600 a 27" TV gives about 3 pixels per triad.

## Scan velocity modulation (SVM)

Many 90s TVs had an auxiliary coil on the tube neck, fed with the derivative of luma, which moves the beam at each edge: it slows on the bright side and speeds up on the dark side, so bright areas get narrower and brighter. It is on by default for PS1, N64 and PS2 (late-90s TVs).

**Model.** Beam displacement is proportional to the derivative of luma, with a limiter; each sample's light lands where the deflected beam left it, so energy is conserved (redistributed, not added):

```latex
x(t) = t + D\cdot\operatorname{clamp}\!\left(T_r\,\frac{dY'}{dt},\,-1,\,1\right),\qquad T_r = \frac{0.35}{B_Y}
```

Y' is luma in voltage (L^(1/γ)); T\_r is the rise time of a full edge with the luma bandwidth B\_Y, so a black-to-white edge gives the maximum displacement.

**Magnitude.** No on-screen displacement measurement is published, but both of its factors are. The only documented figures are for one Videocolor/Thomson coil (patent US 5,223,769): about 1.7 mm per ampere (at least 1.7 mm/A per its claim), a maximum current of about 1.3 A and a maximum deflection of about 2.2 mm, on a 34" 16:9 tube. Since build 125 the default comes from that figure and each set's width: D = 2.2 mm / visible width × 52.6 µs, i.e. 0.21 µs on 27" and 0.18 µs on 32" (before, 0.12 µs, from a "1 to 3 mm/A" sensitivity and a "1.4 A" current that the patents do not contain). It is adjustable in F3 from 0.05 to 0.30 µs. The sets themselves varied it: a Sanyo picks one of 4 levels in its service menu and others turn it off when sharpness is lowered. Philips' patent adds delays of about 70 ns in each colour path so coil and video coincide; the model aligns them exactly.

**Trap before the differentiator.** Philips' circuit (patent US 5,619,279) puts a second trap centered on the subcarrier, about −6 dB, before the differentiator, because chroma residue deflected the beam at every dot:

```latex
Y'_{\text{SVM}} = Y' - 0.5\,\mathrm{BP}_{\pm 0.31\,\mathrm{MHz}}(Y')
```

Measured in the program: with typical chroma residue in a flat area, the push drops from 0.23 to 0.12 (1 = black-to-white edge).

**Limitations:** D is estimated from a single documented coil, not a measurement of a TV; each model had its own gain. Philips' patent gives its trap's depth (about −6 dB; −3 to −9 dB in practice) but not its width: the model uses the separator's trap width (±0.31 MHz). The coil's lower efficiency at the edges of flat screens is not modeled.

## Tube color

Tube color converts the TV phosphors' light to your monitor's primaries (sRGB), with the tube's white and without compensating for the eye's adaptation; by default the consumer TV white is used, 9300 K + 27 MPCD.

```latex
M = M_{\text{sRGB}}^{-1}\, M_{\text{phosphors}}(\text{white}),\qquad \text{normalized so the white's maximum is } 1
```

| Option | Phosphors | White (x, y) | Use |
| --- | --- | --- | --- |
| Neutral | sRGB (no change) | D65 | With room light or in a window |
| Japanese TV | SMPTE C | D93: 0.283, 0.298 | What artists in Japan saw |
| US standard TV | SMPTE C | D65: 0.3127, 0.3290 | Studio reference |
| Consumer TV (default) | SMPTE C | 9300 K + 27 MPCD: 0.281, 0.311 | Many US and Japanese TVs |
| RCA ColorTrak 1989, measured | Measured: red 0.599, 0.356; green 0.304, 0.594; blue 0.153, 0.066 | 0.280, 0.295 (about 9300 K) | A real TV measured with a colorimeter (C); its red is more orange than SMPTE C |
| 1953 phosphors (RCA CT-100) | Sulfide, silicate and phosphate: red Zn₃(PO₄)₂:Mn 0.674, 0.326; green Zn₂SiO₄:Mn 0.218, 0.712; blue ZnS:Ag 0.146, 0.052 | Illuminant C: 0.3101, 0.3162 | [RCA phosphor bulletin, 1961](http://bitsavers.trailing-edge.com/components/rca/crt/TPM-1508A_RCA_Phosphors_Oct61.pdf); the 1955 21" tube lists the same ([RCA Review](http://earlytelevision.org/pdf/development_of_21_inch_metal_envelope_rca_review_3-55.pdf)). Red and green fall outside sRGB: they are clipped on your monitor |

Checked with flat colors: D93 white comes out D0E2FF in sRGB, 9300K+27 comes out CBEEFF and D65 stays the same.

**Viewing assumption:** in fullscreen and low light, the eye adapts to that white within 1 or 2 minutes, as in front of the TV, so showing it as is is the faithful choice. With room light or in a window, the eye stays adapted to the monitor's white and it looks bluer than it did.

**Limitations:** the phosphors are the US standard's (SMPTE C) for every option except the measured RCA; Japanese tubes used somewhat different phosphors (not measured here). There is no option with computed chromatic adaptation (for example with CIECAM02) for playing with lights on. An IPS panel's black (a few tenths of cd/m²) is lighter than a CRT's in a dark room; the program cannot correct it.

## Glass halation and beam current limiter

Two tube effects change contrast based on the whole picture: halation lifts black next to large bright areas (3.5 %), and the current limiter lowers the whole picture when average light exceeds 47 % of white. Both are on by default.

### Halation

Phosphor light that enters the glass at more than the critical angle is fully reflected at the outer face and returns to the screen in a ring; the phosphor sends it back forward.

```latex
\theta_c = \arcsin(1/n) = 41.1^\circ\ (n = 1.52),\qquad \rho(\theta) = 2t\tan\theta\\
f(\rho) = \frac{2\sin\theta\cos\theta\; T^{\,2/\cos\theta}}{2\pi\rho\; d\rho/d\theta}\quad (\theta > \theta_c)\\
L_{\text{out}} = \frac{L + h\,(f * L)}{1 + h},\qquad h = 0.035
```

- **Amount h = 3.5 %:** in the IEC standard's test (a small black square surrounded by white) the limit is 3.5 %; a 21" Sony GDM-F520 monitor measured 3.88 % and a monochrome one 1.8 % ([NIDL reports](https://web.archive.org/web/2024/https://apps.dtic.mil/sti/tr/pdf/ADA415161.pdf)).
- **Shape:** ring starting at 0.043 of picture height (\~10 mm glass on a 27" tube) and semi-tinted glass transmission T = 0.55 per pass (patents: 40–50 % dark, 50–60 % semi-tinted, 80–90 % clear). 80 % of that light falls within 0.08 of picture height.
- **Normalization:** full white does not change; a small black inside white receives h / (1 + h), i.e., halation = h.
- **Computation:** on a reduced copy of the picture (80 × 60) with the ring integrated per cell.

**Validity for TVs.** That the glass returns light through internal reflection is established, but the 3.5 % and the ring shape come from monitors: no halation measurements of consumer TVs are published. The value may differ from set to set with glass thickness and tint, and it is not validated for any specific model.

### Beam current limiter (ABL)

The TV measures the average beam current and, if it exceeds the limit, lowers contrast:

```latex
I_{\text{avg}} \propto \overline{L}\ \ (\text{mean of R, G and B}),\qquad g = \min\!\left(1,\ \frac{0.467}{\overline{L}}\right),\qquad 0.467 = \frac{1.4\ \text{mA}}{4\ \text{mA}\times 0.75}
```

- **1.4 mA limit** of average current: example from [RCA Licensing patent US 5,313,294](https://patents.google.com/patent/US5313294).
- **4 mA at white:** peak current of TV tubes (3.5 to 4.0 mA).
- **0.75:** fraction of time with picture (the rest is beam retrace).
- **Time filter:** 55 ms constant since build 126 (Sony patent US 3,980,822: 50 to 60 ms, 3 or 4 fields). Previously 0.1 s, estimated.
- **Checked:** on Mario 64's star select screen (average light \~0.8), the background went from 247 to 195 in pixel value; average light ended at 0.51.

**Limitations:** halation uses monitor data; a TV may differ. Glass thickness and tint change the ring. The limiter depends on how much current white drew at each TV's contrast setting: at low contrast it acted less. The brightness limiter (which raises black) and picture "breathing" from high-voltage sag are not modeled.

## Eye blur from the couch (experimental, outside the model)

The program has an option, off by default, that adds eye blur so each scanline has on your retina the same blur it had from the couch. It uses [Westheimer's (1986)](https://web.stanford.edu/~wandell/data/isetcam/optics/t_opticsImageFormation.html) eye line spread function and the difference between 2.7 arc minutes per line (27" TV at 2.3 m) and 6.6 (16" monitor at 50 cm).

It is not part of the model because it matches blur per line, not per angle. From the couch the whole picture took an angle 2.4 times smaller in the eye; spreading that blur over a picture 2.4 times larger makes it visible, and it looks blurrier than the TV did. Seeing what the couch saw would require showing the picture at the same angular size (about 6" diagonal at 50 cm). Up close you see the scanlines and the beam spot: that is what was on the tube when you sat close to it.

## Time: interlacing, scan and lag

In time, the program shows each 480i field at its moment, can simulate the beam scan on 120 Hz or faster monitors, and reduces lag with a one-frame presentation queue and, optionally, with run-ahead.

**480i field by field** (PS1, N64 and PS2, on by default): the cores deliver each field in its position ("bob" modes), with a beam one field line tall. No combing in motion, and with the slight flicker of fine horizontal lines of real 480i.

**Beam scan (F8, experimental, off by default).** Blur Busters and Timothy Lottes simulator (MIT license): with K monitor refreshes per game frame, each point lights when the beam passes its height and emits for a time proportional to its brightness:

```latex
t_b = y\,K,\qquad \text{light in refresh } f_0 = \max\!\big(0,\ \min(t_b + L K g,\ f_0 + 1) - \max(t_b,\ f_0)\big)
```

With g = brightness (0.7 by default). If refreshes are lost, the scan pauses at the same brightness, and every so often there is a K + 1 refresh period with the same light output (against panel image retention).

**Own-clock beam scan (1.0.0-beta.6, build 149, test; off by default).** "F8 with its own clock" checkbox in F3 (advanced view). The beam stops counting refreshes and keeps its own clock, at the console's exact rate; its position is measured in game frames. Emulation follows the beam: the next frame is emulated in the loop pass where the beam is about to enter it (with the separate thread, one pass earlier). Each refresh is seen from the next vblank to the one after and shows the light the beam emitted between where the previous refresh stopped and that second vblank:

```latex
\text{brightness} = K\left[\max\big(0,\ \min(y + Lg,\ t_e) - \max(y,\ t_s)\big) + \max\big(0,\ \min(y - 1 + L'g,\ t_e) - \max(y - 1,\ t_s)\big)\right]
```

with t_s and t_e in frames since the beam started the current frame, and K = monitor Hz / game frames per second, which no longer has to be an integer (3.993 at 240 Hz with the SNES; 2.4 at 144 Hz). With the locked pace the formula is the same, with t_s and t_e on whole refreshes. What changes:
- The game runs at its exact speed: it no longer needs to be locked to K refreshes (the SNES ran 0.16 % slow).
- It works on monitors whose rate is not a multiple of the game's (144, 165 Hz).
- A lost refresh no longer repeats a band: the next interval is wider and restores the missing light.
- The non-integer ratio moves the bands by itself, which avoids LCD image retention; the extra-refresh trick is not used in this mode.

Vblanks are estimated with a grid: the queue wait ends just after each one, it is rounded to the grid, and the grid is corrected 2 % per pass. In a simulation of the pacing (240, 165 and 144 Hz, with a random 0.3 to 0.7 ms delay on the wait), every refresh showed one refresh of light (between 0.999 and 1.001) and the refresh after a lost one, two; with the separate thread and one lost refresh in 500, the beam had to wait for the next frame 3 to 5 times in 30 s. It still has to be tested on a real monitor. It does not yet make up for the extra light of a refresh that arrives late (stage 2 of the plan) or work with variable refresh (stage 3). The background (Blur Busters is experimenting with CRT-VRR through temporal scaling; their spec asks for game and refresh-cycle timestamps) is in the project's research.

Build 153: the lead with which each frame is requested is measured (how many loop passes it takes to arrive; with the PS1 and run-ahead, 4) instead of fixed; in 154 it is the largest of the last 60 arrivals not counting the 2 slowest, so a single core spike does not drive it up; since 155 it only drops if no arrival in 3 s took the current lead (dropping at once made the next frame arrive late, a stray flicker).

**Whole bands (builds 154 to 157; removed in 158).** With the non-integer ratio, the joins between bands fall on another row every frame (with the PS1 at 59.826 on 240 Hz, 4.011 refreshes per frame, they rise 0.3 % of the screen per frame) and showed as thin walking lines: a dark row near the join splits its light between two refreshes in a different proportion than its neighbor, and the panel does not give exactly the same total light for different splits. With the "F8 with whole bands" checkbox, each row starts glowing at the start of the refresh in which the beam passes (t₀ = t_e − ⌈(t_e − y)K⌉/K instead of y), so every row of a band splits its light the same way; the total light does not change and bright dots still last longer. The cost: each row's start moves up to one refresh earlier (4.2 ms at 240 Hz) and the band edge is no longer a gradient. It still has to be checked on a real monitor whether it removes the lines.

**Integer ratio within 0.3 % (build 156).** On the real monitor whole bands did not remove the line (build 155 log): the cause is not how light is split but the non-integer ratio itself. With 4.011 refreshes per frame, the rows that fall on the boundary between bands sometimes light up 3 or 5 refreshes after the previous time instead of 4, and that timing jerk shows as a line that rises with the boundary. So, if the game is within 0.3 % of a divisor of the monitor (the same margin as the locked pace), the beam clock runs at that exact divisor: PS1 Doom runs at 60.000 instead of 59.826 (+0.29 %, the same as the beta 5 locked pace) and the sound absorbs it with its ±0.5 % correction. It lets go if it drifts beyond 0.45 %. Outside that margin (a 50 Hz PAL game on 240 Hz, 4.8) the game keeps its exact speed. Since 156 the lead uses the slowest of the last 60 arrivals (capped at 6 passes): with the third largest, the 2 slowest of every 60 made the beam wait (7 to 24 waits every 10 s with Doom). Since 157, with the integer ratio the beam counts refreshes instead of measuring time: with the clock and a refresh rate read once, a 0.01 % difference from the real one made the band boundaries rise slowly. So the beam behaves as with regular F8. In the 156 test, the bright fixed lines at the boundaries showed with "whole bands" checked; in 157, without that checkbox, they do not show with regular F8 or with the own clock (the regular F8 formula is identical to beta 5's: every row gets the same total light). With whole bands, each row's light starts abruptly at the start of the refresh, and moving the eyes reveals the steps between bands; so the checkbox was removed in 158.

**Own-clock stability (build 158).** Windows sometimes gives a stray reading of the monitor's refresh rate (241.7 or 238.9 Hz in the build 157 log), and the clock dropped the integer ratio and took it back at once: the beam moved and a flicker showed. Now, like the locked pace, it drops it or changes rate only after 3 s in a row out of range. Opening a menu or switching between window and fullscreen freezes the program for about 130 ms (Windows holds the window); the beam restarts and for 2 s frames are requested one pass earlier. The log states the cause of each restart.

**Exposure accounting (build 159, stage 2).** When Windows loses a refresh, the monitor repeats the previous image and the rows in the beam interval it showed get their light twice: the stray flicker that was still visible. Each present stores the time of the call and its interval [t_s, t_e]. The presentation statistics tell when there was a gap and the time of the vblank before it (SyncQPCTime); the repeated image is the last one presented before that vblank (the statistics' present number is not used, because Microsoft does not guarantee it matches the calls). In the first frame the beam has not started yet, each row emits less by the share of its light that fell in the repeated interval: it is multiplied by 1 − n·d/L, with d the overlap of [y − m, y − m + L] (m = 1 to 3 frames back) with the repeated interval and n the number of repeats (1 or 2; a longer stall restarts the beam). With a still image every row gets exactly its usual light (Python simulation, zero error for L from 0.05 to 0.8 frames); with motion it is an approximation, since it is discounted using the new frame's light. The correction lands one or two frames after the flicker (about 17 to 33 ms): it does not erase it, but the eye averages and it should be less visible. In the build 159 test the compensated ones matched the lost ones almost one to one. The refreshes still lost are not the program's: in the traces, the pass that loses the refresh was not emulating or drawing (the card takes 0.5 ms of 4.17), only the vblank wait lasted two refreshes. On the test laptop (RTX 4080 Laptop) dedicated-GPU-only mode (MUX) cut them a lot: with the integrated graphics in between, Windows lost more.

**Variable refresh (build 160, stage 3, test).** With G-SYNC or FreeSync a late frame stretches the refresh instead of repeating it, and Windows' refresh counter (SyncRefreshCount) cannot measure that. Now each image's time on screen is measured from the time of its vblank (SyncQPCTime) when exactly one present advanced: with a fixed refresh it comes out as a whole number of extra refreshes, with variable refresh as a fraction, and exposure accounting discounts that fraction (simulation: zero error with a refresh stretched by 30 %). The log notes when refreshes stretched by fractions appear, which only happens with variable refresh. The program still presents the same way (sync interval 1); with the game at exactly 4 refreshes per frame it presents at the monitor's maximum, and G-SYNC only acts when an image is late. Tested with G-SYNC on (build 160 log): intense flicker. With variable refresh each refresh lasts the time between two presents, and the program presented "as soon as it could" (passes of 1.5 to 5.4 ms) and at 4 × 60.1 = 240.4 Hz, above the monitor's maximum: each band lasted a different time (200 to 400 stretched refreshes every 10 s, sound with 390 dropouts).

**F8 with G-SYNC or FreeSync (build 161, test).** A separate checkbox in F3 (advanced view); it works with the own clock and in fullscreen. The program sets the pace: it picks the largest whole number of refreshes per frame that fits 3 % below the monitor's maximum (240 Hz → 3 per frame, 180.3 Hz; 144 or 165 Hz → 2, 120 Hz), with the game at its exact speed, and presents without sync (DXGI_PRESENT_ALLOW_TEARING, as Microsoft requires for variable refresh) at exact times: a high-resolution timer and a busy wait for the last millisecond. Each image shows when presented, so each refresh's beam interval ends one refresh later, not two. If a present is late by δ, the previous image was on screen δ too long and this one δ too short: exposure accounting discounts one and restores the other (negative n). So as not to tear the picture if G-SYNC is not active, for the first 2.5 s the presentation statistics are checked for how long each image lasts: if under 70 % last the chosen period (±0.3 ms), it goes back to fixed refresh. The cost at 240 Hz: 3 bands per frame instead of 4 (5.5 ms each instead of 4.2), somewhat less motion clarity. In the build 161 test the check failed (6 and 7 of 120 images with the chosen period) even though Windows reported the monitor at 181.4 Hz, almost the requested pace: with variable refresh SyncQPCTime does not give each image's time. Since 162 it also confirms when the rate Windows reports (DwmGetCompositionTimingInfo) is within 3 % of the requested pace, the monitor's maximum is taken from the display mode (EnumDisplaySettings), and the log records how the durations were distributed. In the build 162 test Windows still reported 240 Hz during the check, but only 13 of 120 durations fell on 1 or 2 fixed refreshes (which is what unsynced presentation gives with a fixed refresh) and the mean was 6.04 ms for a 5.55 ms period: since 163 it also confirms when under 40 % fall on fixed refreshes and the mean is within 15 % of the period.

**Stage 3 removed (build 164).** In the build 163 test variable refresh was confirmed and the pacing was clean (exactly 180.3 presents per second, 0 lost refreshes, 0 to 5 late presents every 10 s), but the test screen showed a lot of flicker: this points to the panel (off its nominal rate, with overdrive tuned for 240 Hz), and the program cannot correct it. The checkbox and the tearing permission on the swap chain were removed; the self-paced code stays disabled for research. Also, the SyncQPCTime measurement from 160 counted as lost refreshes the stray fractions that the noise in that time gives with a fixed refresh, and compensated them needlessly (it showed three times in the build 163 fixed-refresh test); since 164 it only serves to warn in the log when there are many (20 or more in 10 s: G-SYNC or FreeSync on). With that the fixed-refresh path is back to build 159's.

**Old dot crawl (build 165, aesthetic).** A checkbox in F3 (advanced view), off by default and saved in the settings. It brings back the color-phase values of 1.0.0-beta.4, taken from the published code (tag v1.0.0-beta.4), in everything the beans review changed: PlayStation, 3413 clocks per line (227.533 color cycles, frame advance fmod(263 × 227.533, 1)); Saturn at 320 wide, 1.875 × subcarrier and 427 dots (227.733 cycles, frame advance of 263 or 262.5 lines); PC Engine, 262-line frame (advance 0); PS2, GameCube, Dreamcast and the Windows window in 480i, 0.75 advance per frame; and in 480i the second field at +1 line instead of 263, with each console's frame advance (the Super Nintendo alternates 0 and 1/3 again in 480i too). It does not include the Commodore 64 width (8/7 was a 4× error, not a phase value). In 240p the Super Nintendo has not changed since 1.0.0-beta.1. It is not faithful to the console: the PlayStation's slow crawl came from a clock count that is not the one measured on hardware.

**Against image retention (build 166).** After using F8 at exactly 4 refreshes per frame, silhouettes stayed on the test screen (an LCD) and went away after a restart. LCDs invert polarity every refresh; with an even number of refreshes per frame, each row always lights up in refreshes of the same sign and the liquid crystal builds up charge (Blur Busters warns about it in its simulator and adds an offset: 4 → 4.001). Up to build 155 the own clock ran at 4.011 and broke the parity by accident; from 156 it ran at exactly 4. Regular F8 had an extra refresh every ~1000 frames, removed in version 86 on suspicion of flicker (never confirmed). Since 166, in both modes and only with an even K, one frame in 150 lasts K+1 refreshes with the same light power (the shader uses K+1 for that frame): the row then lights up with the other sign. Simulation: the conversion between refreshes and frames round-trips exactly, parity alternates every cycle and the mean light per refresh does not change. Cost: the game 1/(150·K) slower (0.17 % at K = 4), which the sound absorbs with its ±0.5 % correction. The log notes it when locking or when the own clock starts. Still to be checked on the monitor that it does not show and that retention does not come back.

**Playing the captured window (build 167).** A user tried to play a PC game (a Phantasy Star recompilation) shown on the TV and the controls did not respond: Windows sends the keyboard and mouse to the window that has focus, which was Retro Perceptual, and many games also ignore the controller when they are not focused. File › Give control to the window (Ctrl+Alt+F11) puts the TV on top of everything (HWND_TOPMOST) without letting it take focus (WS_EX_NOACTIVATE) and gives focus back to the game, which stays covered underneath; Windows window capture keeps delivering its frames while the window is covered. Since the TV no longer receives keys, the way out is a global hotkey (RegisterHotKey) with the same combination; it also ends if the TV takes focus (Alt+Tab), if the captured window closes, or when something else is loaded. Limits: the game has to be windowed or borderless (exclusive fullscreen cannot be captured or covered), and the mouse reaches the game's real window, not the picture on the TV. Video sites with DRM still show black: Windows blocks capturing them on purpose. Still to be tested on Windows with a real game.

**Cropping the window's black borders (build 168).** With a 4:3 game in a borderless window on a wide screen, the captured window already has black bars at the sides; fitting it whole into the TV's 4:3 picture added bars above and below, and the picture ended up small. Every 15 frames the whole window is reduced to 704 × 480 in another texture and read one analysis later: the shader looks for the rectangle where anything exceeds 10/255. Eight analyses (about 2 s) are joined; nearly black analyses (under 2 % lit samples, such as a fade) do not count. The crop changes when the same rectangle repeats in two batches in a row (about 4 s), and never goes below a quarter of the width or height; if picture appears outside the crop, it widens at the next analysis. It is stored as fractions of the window's interior. On by default; it is turned off in File › Crop the window's black borders. Still to be tested on Windows. Build 169: removing all the black also removed the game's own black (dark rows above or below its picture); the picture grew and the TV's overscan cut the status bar (the user saw it with Super Metroid). Now the rectangle found is widened around its centre to 4:3 in window pixels: only the bars the window adds are removed, and the game's picture fits whole, with the same overscan as with the console.

**Pace and refresh.** A tube TV has no refresh rate of its own: it follows the signal's sync pulses. The rate is set by the console (for example, 60.10 frames per second for NES and SNES, 59.92 for Mega Drive, 59.83 for PlayStation in 240p), and the core reports it to the program. Without beam scan, the game runs in real time at that rate and each frame goes out on the monitor's nearest refresh. With beam scan, the program locks to one frame every K refreshes (4 on a 240 Hz monitor) only if the measured rate is within ±0.3 % of the game's, and presents on every refresh; the SNES then runs 0.16 % slow. Sound corrects up to ±0.5 % and adds or skips a frame if the buffer empties or fills.

**Why it is experimental: lost refreshes.** Beam scan assumes every monitor refresh lasts the same and brings a new frame. If Windows drops one, the monitor repeats the previous band, which gets double light and shows as a flash. The losses do not come from the program: the GPU draws each refresh in 0.2 to 1.3 ms of the 4.17 ms available at 240 Hz.

Since version 85 the program does not guess losses from timing: it reads, in DXGI's presentation statistics, which refresh each frame came out on. A single lost refresh does not move the cycle, and sound absorbs the difference. More than 5 in one second pause the scan for 2 s; more than 24 in 2 s release it until switching between windowed and fullscreen or turning F8 on again. A single stray monitor-rate reading no longer releases it: the rate must stay out of range for 3 s in a row.

| Mode | Game | Lost refreshes per 10 s |
| --- | --- | --- |
| Fullscreen | Super Nintendo (Donkey Kong Country 2) | 0 to 2; minutes in a row with none |
| Windowed | Super Nintendo (Donkey Kong Country 2) | 11 to 47 |
| Fullscreen | PlayStation (Doom), core at 5 to 6 ms per frame | about 10 |

Measured on the laptop RTX 4080 with a 240 Hz panel and fixed refresh in the NVIDIA control panel. In fullscreen, frames go straight to the monitor; windowed, they pass through the Windows compositor, which uses the same GPU on every refresh. Recommendation: fullscreen and fixed refresh, without G-Sync or FreeSync, which stretch late refreshes and would give each band different light.

**Lag.**

| Mechanism | What it does | Effect |
| --- | --- | --- |
| 1-frame queue (always) | At most 1 image waiting (Windows allows up to 3) and waits for room before reading the controller | Up to \~12 ms less at 240 Hz |
| Run-ahead (F3) | Emulates the real frame without showing it, saves state, emulates N more frames with the same input, shows the last and goes back to the state | 16.7 ms (N = 1) or 33.4 ms (N = 2) less |

Run-ahead checked with the NES: the run-ahead frame matched the next normal one in 199 of 200 frames, at a cost of \~0.6 ms per frame. Default: 1 frame on NES, Super Nintendo, Mega Drive and PS1; not available on N64, PS2 (drawn by the graphics card) or DOS. F4 shows the "program lag": from reading the controller to the middle of the monitor's screen.

**Limitations:** the lag shown excludes the controller's and the panel's. Run-ahead also removes the game's own lag: it responds faster than the original console; with more run-ahead than that lag, jumps appear when pressing. On heavy cores (N64, PS2) emulation runs on a separate thread, which adds a frame.

## Beam slow motion

Slow-motion mode (Ctrl+M) freezes a frame and scans it again with its own clock, from one eighth of a line per second to real time, to watch the raster scan point by point. In real time it would take a refresh of about 3.7 MHz to show it pixel by pixel. Each point of the picture receives the beam at the moment:

```latex
t_p = c\,T_f + (v_0 + j)\,T_l + h_0 + x\,T_a
```

T\_l is the console's line duration (63.6 µs in NTSC), T\_a its active part (width / pixel clock), h\_0 = 9.4 µs (sync and back porch) plus centering within the 52.6 µs active time, v\_0 = about 20 lines of vertical blanking (plus centering if the game uses fewer than 240) and T\_f the field. In 480i, c = 0 for even lines and 1 for odd lines. Each phosphor's light is the picture's times its decay since t\_p:

**PC monitors (DOS, Ctrl+Alt+M).** VGA: 31.78 µs lines (31.47 kHz, twice as fast as the TV) with 25.42 µs of picture, h₀ = 3.81 µs sync + 1.91 back porch, v₀ = 2 + 34 lines in 400-line modes (59 in 350, 32 in 480), from a Sony monitor manual's timing table (CPD-1304). In 320 × 200 modes each game row is two physical lines, scanned one after the other. IBM 5153 (CGA): 912 half-dots of 14.318 MHz per line (63.70 µs), 640 with picture, h₀ = 192 half-dots (13.41 µs), 262 lines per frame and v₀ = 38, from the standard 6845 register values. Monitors also use P22 phosphors (IBM 8513 datasheet).

| P22 phosphor | Composition | Decay to 10 % | Shape | In lines |
| --- | --- | --- | --- | --- |
| Red | Y2O2S:Eu | 850 µs | Exponential | About 13 |
| Green | ZnS:Cu,Al,Au | 35 µs | Fast drop, long tail | Half a line |
| Blue | ZnS:Ag | 0.2 µs | Fast drop, long tail | One pixel |

**High-speed camera (from version 68):** each phosphor gives the same total light per field as in the normal frame; only its spread over time differs. The fraction emitted up to e µs after the beam passes is the normalized integral of its curve: C(e) = (1 − e^(−e/τ))/(1 − e^(−P/τ)) for red and C(e) = (1 − 1/(1 + e/τ))/(1 − 1/(1 + P/τ)) for green and blue (P = scan period). Each monitor refresh shows C(e) − C(e − D), the light emitted in its window D = speed / monitor refresh rate (16.7 µs of TV time at the default speed on 240 Hz). Checked: the windows of one period add up to 1.00000 for all three phosphors, i.e. the normal frame. Before (up to version 67) each phosphor started at 100 % and faded along its curve, which added up to red : green : blue = 23 : 1 : 0.006 and exaggerated the red trail. Exposure can be amplified (×2 per step) to see the trail, with an on-screen warning.

```latex
R(e) = e^{-e/\tau_R},\ \tau_R = \frac{850\ \mu s}{\ln 10};\qquad G, B(e) = \frac{1}{(1 + e/t_0)^2},\ t_0 = \frac{t_{10\%}}{\sqrt{10} - 1}
```

Behind the spot there is a trail that ends in red. At 5 lines, red keeps 42 % and green 0.2 %. The "visual aid" (G key) leaves what is already drawn at 20 % to watch the picture form; it is not physics. The real spot was thousands of times brighter than the average and here it is shown at the picture's brightness. Sources do not always say whether the time is to 10 % or to 37 %, and red ranges from a few hundred µs to 1 ms depending on the blend.

**1953 phosphors (RCA CT-100, build 132).** Red Zn₃(PO₄)₂:Mn and green Zn₂SiO₄:Mn are exponential, reaching 10 % at 28 and 25 ms; blue ZnS:Ag reaches 10 % in 22 µs, with the sulfide shape ([RCA, 1961](http://bitsavers.trailing-edge.com/components/rca/crt/TPM-1508A_RCA_Phosphors_Oct61.pdf)). In slow motion the screen keeps glowing red and green almost two fields after the beam passes. The same bulletin gives 22 µs for ZnS:Ag blue, while the program uses 0.2 µs for modern P22 blue (secondary tables); the CT-100 uses RCA's value.

**"Eye" step and game advance.** The fastest step exposes a whole field: each point gets exactly one full emission, the picture does not flicker and the clock runs in real time. In slow motion the console advances one frame each time the scan finishes a field. Where the beam has passed, the new frame shows; where it has not arrived yet, the previous one's tail. The two only mix in the band the beam has just crossed, mostly through red, which takes about 0.85 ms to fall to 10 %. While slow motion lasts there is no sound and the controllers do not reach the game, and the refreshes it presents less often do not count as lost for F8.

**Pause and magnifier (version 103).** Ctrl+P stops the game and leaves the picture with the full TV simulation, without the F8 beam scan; Ctrl+period advances one frame. The magnifier (Ctrl+L) enlarges the picture under the mouse 2 to 16 times. Since build 114 it does not blow up monitor pixels: it recomputes the tube's last stage (beam profile, grille, slow motion and F8) for its square alone, with Z times more pixels. The grille is computed with P·Z pixels per triad, so it shows even where it does not fit at normal size (P < 2.5): a mask at 1.6 pixels per triad becomes 6.4 with the magnifier at 4×. This is what the eye saw up close to the glass, which is why the eye blur is not applied inside the magnifier. The signal, cable and TV are not recomputed: the magnifier reads the same results as the normal picture. With the magnifier on, F12 also saves its square separately. PC monitors (build 115): the Sony Multiscan 15sf is a Trinitron with a 0.25 mm aperture grille (stripes, like the Trinitron TVs); the IBM 5153 (0.38 mm), IBM 5154 (0.31 mm), IBM 8513 and NEC MultiSync 3D (0.28 mm) have dot masks. On these the spec-sheet pitch is the diagonal distance between two dots of the same color, and horizontally it gives 0.866 of that (0.28 mm → 0.24 mm; a trade convention; patents US6342759 and US6486596 define the diagonal pitch but do not give the 0.866). The dots sit in regular triangles, in horizontal rows every half pitch, each p/√3 from the next in its row, with the color rotating so that same-colored dots form triangles of side p. The same 60 % covered area as the stripes is assumed. Each pixel averages 4 × 4 samples; the row repeats every 3 dots and the pattern every p vertically, and both are rounded to whole pixels. It is drawn when the dot rows (half a pitch) are 2.5 pixels apart or more: at normal size none of the four gets there (the 5153 has 2.9 pixels per triad horizontally, but its rows are 1.7 apart), so it shows only in the magnifier. CGA over composite goes to a TV and has no monitor mask. Since build 121 the grille is drawn whole inside the magnifier, on white too, like a well-exposed macro photo: the magnifier's exposure drops by a fixed amount, 1/K (with HDR, min(1, H/K)), so the brightest phosphor of white just reaches the screen's maximum. White shows as pure, separate stripes and dark areas keep their ratio to white; before, the grille faded out in bright areas (see "Grille brightness") and in the magnifier a dark gray shone almost as bright as white.

**Long phosphor afterglow (build 118; "Phosphor afterglow" checkbox, on by default).** The zinc-sulfide green (ZnS:Cu,Al) and blue (ZnS:Ag) phosphors do not go fully dark within a frame: they leave a faint, slow tail, seen as a blue-green trail behind anything moving over a dark background. Sony measured it in its [patent US5825124](https://patents.google.com/patent/US5825124), written for 120 Hz tubes (light left after the excitation stops):

| Phosphor | At 8 ms | At 16 ms |
| --- | --- | --- |
| Red, Y₂O₂S:Eu | 0.25 % | 0 % |
| Green, ZnS:Cu,Al | 0.95 % | 0.6 % |
| Blue, ZnS:Ag | 0.9 % | 0.5 % |

There is no measurement past 16 ms. Assumption: the tail follows the power law through those two points (t^−0.66 for green, t^−0.85 for blue) and ends around 1.5 s. It is approximated with four exponentials of 15, 60, 240 and 800 ms, within 6.5 % (green) and 7.4 % (blue) between 16 and 800 ms, and 7 to 10 % low at 1 s. Red has no tail. Each term is a first-order filter per point of the line:

```latex
y_i \leftarrow y_i\,d_i + a_i L\,(1 - d_i),\qquad d_i = e^{-T/\tau_i},\qquad L' = L\Big(1 - \sum_i a_i\Big) + \sum_i y_i
```

With a still picture L' = L: total light does not change, it is only spread over time, and when something goes dark what is left is Σ aᵢ dᵢᵏ, the curve above. Amplitudes: green 0.0074, 0.0031, 0.0001 and 0.0012; blue 0.0082, 0.0021, 0.0003 and 0.0005. Behind something that was lit for a few frames, about 0.4 to 0.5 % of its brightness remains (12 to 17 of 255 on an ordinary screen), down to 1 to 5 of 255 in about 80 ms; over bright areas it does not show, as on the TV. While paused the tail does not advance. The starting point was a video of a KV-27S42 over composite with Donkey Kong Country's Rare logo, which leaves that blue-green trail; the camera amplifies low levels, so in person it was shorter than in the video.

**Afterglow of the 1953 phosphors (RCA CT-100, build 132).** With the "1953 phosphors" color the afterglow changes: red and green decay exponentially to 10 % in 28 and 25 ms (τ = 12.2 and 10.9 ms), and blue leaves no afterglow. Each is a single term of amplitude 1, so the filter is exactly the light of an exponential decay integrated over each field. 25 % of the red and 22 % of the green pass to the next field, and 6.5 % and 4.7 % to the one after. A yellow trail follows anything white that moves; an RCA patent describes that "tolerable" yellow trailing in tubes with willemite green ([US 2,991,383](https://patents.google.com/patent/US2991383)).

**Persistence in the eye and the persistence curiosity (build 134).** The eye sums light over short windows: by Bloch's law (1885), within a critical duration brightness depends on the product of luminance and time; Bloch measured it from 1.7 to 52 ms, and it is longer in dim light ([Webvision](https://webvision.med.utah.edu/?p=159); [Gorea, 2015](https://pmc.ncbi.nlm.nih.gov/articles/PMC4934648)). And a flash repeated faster than the fusion frequency looks as bright as a steady light with the same energy (Talbot-Plateau law; [Greene and Morrison, 2023](https://pmc.ncbi.nlm.nih.gov/articles/PMC10172486)). So the program does not model the retina: your eye integrates your monitor's light as it integrated the tube's, and what has to be reproduced is how the tube emitted over time (the afterglow and, in motion, the F8 beam scan). Open question: microsecond flashes were measured to look brighter than Talbot-Plateau predicts ([Greene, 2015](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC4395448/)); it is not measured on a CRT and is not applied. F3 has a slider marked as a curiosity that multiplies phosphor persistence (afterglow and slow motion) from ×0 to ×8. It is not physics: ×1 is the measured data, it is never saved and it returns to ×1 each time the program opens.

## Scanlines

Scanlines are not an added effect: they come from the vertical profile of the measured spot. Each line is a beam trace with an energy-preserving Gaussian profile. Where the picture is dark the spot is small and gaps remain between lines; where it is bright the spot grows (3/8 power of the current, from space charge) and fills them. That is why lines show more in dark areas than in bright ones, and why they depend on the tube: a larger spot relative to the line pitch erases them.

Broadening the spot to hide the lines costs vertical resolution. That is the design trade-off documented by the BBC ([monograph 45, 1962](https://worldradiohistory.com/UK/BBC/BBC-Technical/BBC-Monograph/bbc-monograph-45-OCR.pdf)); the model does not choose it, it uses the measured spot.

## Assumptions, limitations and sources

The firmest data are the consoles' clocks, the NES signal, the Sony decoder axes, the spot sizes and the measured halation; the weakest are the spot minimum, the SVM magnitude and the limiter's time constant.

| Value | Type | Margin or comment |
| --- | --- | --- |
| Console clocks and phases | Documented | Community documentation (nesdev, emulator authors); exact if those clocks are right |
| NES voltages | Measured (nesdev) | One console's measurement (±2 IRE); verified with the reference decoder |
| Decoder axes | Each chip's datasheet | Seven chips; the WEGA, measured from photos |
| Peaking +1 dB at 2.5 MHz | Datasheet | Factory f0 not documented |
| Trap ±0.31 MHz | RCA patent | Varies by model |
| Spot size | RCA patent (measured) | ±20 % from the 1-or-3-gun doubt |
| Growth with 3/8 power | Space-charge law | The 35 % minimum is estimated (adjustable in F3) |
| SVM 0.07–0.20 µs (0.12 default) | Two patents | Order of magnitude |
| SVM trap −6 dB | Philips patent | Approximate width |
| Halation 3.5 % | IEC standard and NIDL measurements | Measured on monitors |
| Halation ring | Glass physics | 10 mm thickness and 55 % tint assumed |
| Limiter 0.467 | Patents | Depends on each TV's contrast; 55 ms (Sony patent) |
| SMPTE C phosphors | Standard | Japanese ones not measured |
| 2- and 3-line combs | Filter math | Adaptive logic from Raytheon's patent; its thresholds are estimates and other makers used other logic |
| RCA ColorTrak 1989 | Colorimeter measurements of one set | One set, a cheap colorimeter not made for CRTs |
| RCA CT-100 (1954) | RCA Review paper, RCA's 1961 phosphor bulletin, patents and restorers | Mask pitch derived from the trio count; typical spot, peaking and tube curve; the 15GP22 phosphors, per period documentation, the same as the 21AXP22's |
| Sony KV-13M20 (1996) | CXA1870S datasheet and crtdatabase | Grille pitch from a single source (another model with the same tube); consumer white, phosphors, spot and peaking assumed |
| Chroma 0.8 MHz (consumer) and 1.3 MHz (studio) | Datasheet and WEGA photos | The monitors' 1.3 MHz is an assumption |
| 2-chip SNES video chip edges | Oscilloscope captures (Covell), since build 135 | A single console; the curve between the extremes and medium grey is assumed |
| Phosphor decay | Rare-earth P22 phosphor tables (Y₂O₂S:Eu, ZnS:Cu,Al, ZnS:Ag) | Red 0.3 to 1 ms depending on the blend |
| Saturn: 427 dots per line in 320 | Community tables | Affects only the color phase |
| Green and blue phosphor afterglow | Sony patent US5825124 (8 and 16 ms) | Extrapolated past 16 ms |
| TB1253AN and TDA4570 axes | Datasheets and service menu | Factory mode of a single model (AV-27D302) |
| KV-32XBR48 grille | Pitch of the PVM-3230's sibling tube | Assumption |

**Outside the model:** PAL; RF faults without measurements (sync loss, color killing, modulator bars, the 920 kHz beat when detuned); the adaptive part of combs; dot masks and masks too fine for the screen, outside the magnifier; geometry, convergence and edge focus (tube imperfections, left out on purpose); each encoder's own filters and delays (the datasheets give only the typical value, which is the standard), except the Mega Drive, Saturn and PlayStation traps and the 2-chip SNES chip's edges; the 3D mode of combs and the JVC comb's vertical edge enhancement; chromatic adaptation for playing with lights on.

**Recommended monitor:** brightness about 100 to 150 cd/m² (25 % on the Predator Helios 16, \~520 cd/m² IPS panel), no night light or auto brightness, sRGB profile, dim room.

### Related projects

Retro Perceptual is not the only project that rebuilds the CRT from physics, and no single piece is new: what is its own is the whole chain, with data for each console and each TV, inside one program, and beam slow motion, which rescans the frame point by point with each console's real line timing and each phosphor's measured decay.

- [crt-beans](https://forums.libretro.com/t/crt-beans-feedback-and-updates/44500), a RetroArch shader: it also scans a spot whose brightness and width follow the band-limited signal, preserves the picture's brightness, and has masks that redistribute light without changing the average. It focuses on the raster and the screen, not on each TV's circuits.
- [Blur Busters CRT beam simulator](https://github.com/blurbusters/crt-beam-simulator) (Mark Rejhon and Timothy Lottes): the beam scan algorithm (F8), used under its MIT license.
- [nesdev](https://www.nesdev.org/) decoders and palettes: the NES signal and its reference decoder.

Pending comparison: the same pattern (240p Test Suite) through crt-beans and Retro Perceptual, with no mask or filters, to measure how the spot grows with brightness in each.

### Sources

- [nesdev: NTSC video](https://www.nesdev.org/wiki/NTSC_video) — NES signal and reference decoder
- [US 5,663,771, Raytheon](https://patents.google.com/patent/US5663771A/en) — adaptive comb with "legalized" output
- [PlainOldPants, colorimeter measurements](https://forums.libretro.com/t/plainoldpantss-shader-presets/45498/91) — RCA ColorTrak E13169GM (1989): phosphors, white and axes
- [Kirkwood and Torre, "The CT-100 Commercial Color Television Receiver", RCA Review, 1954](https://antiqueradio.org/art/THE%20CT-100%20COMMERCIAL%20COLOR%20TELEVISION%20RECEIVER.pdf) and [antiqueradio.org: CT-100 design](https://antiqueradio.org/RCACT-100TelevisionDesign.htm) — I/Q demodulator, I and Q bandwidths, trap, Y delay
- [RCA, "Phosphors for Cathode-Ray Tubes", TPM-1508A, 1961](http://bitsavers.trailing-edge.com/components/rca/crt/TPM-1508A_RCA_Phosphors_Oct61.pdf) — sulfide, silicate and phosphate P22 phosphors: color and persistence
- [National Radio Club: RCA TM-10A](https://nationalradioclub.org/articles/tm10a/) and [US patent 2,896,109](https://patents.google.com/patent/US2896109A/en) — 195,000 trios, 15GP22 picture size
- [US patent 2,991,383](https://patents.google.com/patent/US2991383) — yellow trailing of willemite green
- [Sega Retro: Mega Drive technical specifications](https://segaretro.org/Sega_Mega_Drive/Technical_specifications) and [Raddad772: Genesis VDP](https://raddad772.github.io/2024/07/21/genesis-vdp-pt-3.html) — 3420 cycles per line
- [Sony CXA2025AS datasheet](https://www.alldatasheet.com/datasheet-pdf/pdf/46738/SONY/CXA2025AS.html) — demodulation axes, sharpness, trap, SVM output
- [libretro forum: consumer chip axes](https://forums.libretro.com/t/dogways-grading-shader-slang/27148?page=28)
- [RCA EP0443582](https://patents.google.com/patent/EP0443582A2/en) — spot size on a 27" tube
- [US 5,814,930](https://patents.google.com/patent/US5814930A/en) — low-current spot and moiré
- [Morrell, RCA, Color Television Picture Tubes (1974)](https://www.worldradiohistory.com/BOOKSHELF-ARH/Color-Television-Picture-Tubes-Supplement-1-Morrell-1974.pdf) — current and spot size
- [US 4,641,195](https://patents.google.com/patent/US4641195A/en), [US 5,600,381](https://patents.google.com/patent/US5600381), [US 5,619,279](https://patents.google.com/patent/US5619279A/en) — velocity modulation and its trap
- [US 5,223,769 (Videocolor SVM coil)](https://patents.google.com/patent/US5223769), [US 3,980,822 (limiter time constant, Sony)](https://patents.google.com/patent/US3980822A/en), [Thomson 29DF45E](https://obsoletetellyemuseum.blogspot.com/2011/02/thomson-29df45e-scenium-chassis-icc20_2452.html), [US 7,012,360](https://patents.google.com/patent/US7012360B2/en) — test current
- [US 5,313,294](https://patents.google.com/patent/US5313294) — beam current limiter; [US 4,514,659](https://patents.justia.com/patent/4514659) — TV tube peak current
- [NIDL: Sony GDM-F520](https://web.archive.org/web/2024/https://apps.dtic.mil/sti/tr/pdf/ADA415161.pdf) and [NIDL: Clinton DS2100HB](https://web.archive.org/web/20181030135929/http://www.dtic.mil/dtic/tr/fulltext/u2/a406951.pdf) — measured halation
- [US 6,639,346](https://patents.google.com/patent/US6639346B2/en) — glass transmission
- [Westheimer, Stanford course (Wandell)](https://web.stanford.edu/~wandell/data/isetcam/optics/t_opticsImageFormation.html) — eye line spread
- [LaptopMedia: Predator Helios 16](https://laptopmedia.com/review/acer-predator-helios-16-ph16-71-review-liquid-metal-meets-a-huge-power-draw/p3/) — measured panel brightness
- [crtdatabase: Sony KV-32S45](https://crtdatabase.com/crts/sony/sony-kv-32s45) (2-line comb dots in 240p)
- [crtdatabase: Sony KV-27S25](https://crtdatabase.com/crts/sony/sony-kv-27s25) and [Sony KV-20V80](https://crtdatabase.com/crts/sony/sony-kv-20v80) (jungle chips and separators)
- [Sony KV-32FV16 / KV-36FS12 service manual](https://manualmachine.com/sony/kv32fv16/8526490-schematic) (3-line and 3D combs, FV 16:9 mode)
- [NTE7150 datasheet](https://web.archive.org/web/2023/https://www.nteinc.com/specs/7100to7199/pdf/nte7150.pdf) (chroma demodulation bandwidth; Internet Archive copy, NTE closed in 2024)
- [RetroRGB: SNES version comparison](https://www.retrorgb.com/?p=968) and [shmups: SNES 2-CHIP filter mod](https://shmups.system11.org/viewtopic.php?p=1373128)
- [nesdev: SNES version differences](https://snes.nesdev.org/wiki/Version_differences)
- [ePanorama: phosphor decay times](https://www.epanorama.net/documents/video/phosphor_decay.html) and [color tube phosphors (Nichia table)](https://curtpalme.com/forum_archived/CRT%20Phosphors.pdf)

* [Sony patent US5825124](https://patents.google.com/patent/US5825124): afterglow of P22 phosphors at 8 and 16 ms.
* [Toshiba TB1253AN datasheet](https://cdn.sunthar.com/documents/shared/6ba60dee-f5af-44d4-a7ca-c068df2883c7-TOSHIBA_1253AN_DS_JP.pdf) (Japanese) and [JVC AV-27D302 service manual](https://www.manualslib.com/manual/772834/Jvc-Av-27d302.html?page=8).
* [Philips TDA4570 datasheet](https://rcl-radio.ru/wp-content/uploads/2014/09/TDA4570.pdf).
* [Sony CXA1645 datasheet](https://consolemods.org/wiki/images/1/10/CXA1645.pdf).
