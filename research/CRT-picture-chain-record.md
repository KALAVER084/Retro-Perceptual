# The NTSC Picture Chain from Game Console to CRT Phosphor

## A consolidated data record for anyone who wants to rebuild it

Compiled December 2026 by KALAVER084.

---

## Abstract

This report consolidates the quantitative data needed to reconstruct how NTSC video from home game consoles and computers of 1977–2005 appeared on cathode-ray tube televisions and monitors. It covers each stage of the analog chain: console pixel clocks and subcarrier phase, encoders and luma traps, RF and baseband connections, luma/chroma separation by notch and comb filters, the demodulation axes of consumer jungle chips, aperture correction, the electron-beam spot and its growth with current, scan velocity modulation, shadow masks and aperture grilles, phosphor decay and long afterglow, glass halation, and beam current limiting. Every value is given with its source, its kind (standard, datasheet, patent, measurement, community documentation, derivation or assumption) and a confidence grade; derived values are recomputed in worked derivations and in an accompanying program that tests them against the text; assumed values are collected in a single register with their plausible ranges; and open gaps are listed with a protocol for the measurements that would close them. Sources are identified by durable identifiers so the record survives the loss of web links.

**Keywords:** NTSC; composite video; CRT; cathode-ray tube; video game consoles; jungle chip; comb filter; phosphor persistence; P22; shadow mask; aperture grille; halation; scan velocity modulation; display simulation.

**Document type:** technical report and data compilation, December 2026. Not peer reviewed; two independent technical reviews were incorporated.

**Licence:** CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/).

## 0. About this document

### 0.1 Purpose

Between the late 1970s and the mid-2000s, home video game consoles and computers produced an analog television signal that travelled through a cable into a cathode-ray tube ([CRT](#gl-crt)) television or monitor. The picture people saw was shaped by every stage of that path: the console's clock and [encoder](#gl-encoder), the cable, the television's filters and colour decoder, the electron beam, the [phosphor](#gl-phosphor) mask, the phosphors themselves and the glass in front of them.

By the time this document was written, those machines were no longer made and the knowledge about them was scattered across datasheets, patents, service manuals, community wikis and forum posts, many of which were disappearing. This document gathers in one place every number that was found useful for reconstructing that picture, together with:

- what each number means and where it sits in the chain;
- where it came from, with enough bibliographic detail to find the original again;
- how certain it is;
- how derived numbers were computed, with the arithmetic written out;
- what is still unknown, and which measurements would settle it.

It is meant to be self-contained. A reader with no access to any of the sources, and with no knowledge of the software that motivated it, should be able to understand the material and use it. It was originally gathered while building a CRT simulator, but nothing here depends on that program.

### 0.2 Scope

- **Television system:** [NTSC](#gl-ntsc) (North America and Japan), 525 lines, about 60 [fields](#gl-field) per second. PAL and SECAM are out of scope.
- **Sources of signal:** home consoles from the Atari 2600 (1977) to the PlayStation 2 and GameCube (early 2000s), 8-bit and 16-bit home computers, IBM PC display adapters and monitors, [15 kHz](#gl-15khz) and 31 kHz arcade monitors.
- **Displays:** consumer colour televisions of the 1990s and early 2000s, professional studio monitors, and PC monitors.
- **Time scales:** from tens of nanoseconds (pixel edges) to about a second (phosphor [afterglow](#gl-afterglow)).

### 0.3 How to read the data tables

Most data appear in tables with these columns:

- **Value**, with units.
- **Kind**, which says where the number comes from:
  - *Standard*: fixed by a broadcast or industry standard.
  - *Datasheet*, *Manual*, *Service manual*, *Brochure*: the maker's own document.
  - *Patent*: printed in a patent, usually as a measurement or worked example.
  - *Measured*: an instrument measurement by a named person or lab.
  - *Community*: documented by a hardware community, normally from measurements.
  - *Derived*: computed from other values in this document; the computation is in Appendix A.
  - *Assumed* or *Estimated*: chosen without direct evidence; the reason is given.
  - *Observed*: read from photographs or video of a real set, with the conditions stated.
- **Source**: a code such as [P-5825124] or [D-CXA1645], listed in full in section 14.
- **Confidence**:
  - **A**: exact by definition, or a standard.
  - **B**: one solid primary source, or consistent community documentation from reverse engineering or measurement.
  - **C**: secondary or indirect source, a single sample, or data borrowed from a similar device.
  - **D**: an assumption or an order of magnitude.

Community documentation (nesdev, emulator authors, hardware wikis) is rated B at most, however reliable it has proved, unless a standard or a maker's document confirms it. A value marked *Assumed* or *Estimated* is never above C, and section 13.5 lists every such value in one place.

### 0.4 Verification status

Each source in section 14 carries one of these marks:

- **Re-read 2026-12**: the values were checked against the original document while this document was written. That applies to thirteen patents, three datasheets and the nesdev measurement table. The check found several errors in earlier notes; they are corrected here and listed in section 13.2.
- **Transcribed**: the value was copied from notes made when the source was first read, and was not re-read for this document.

Where a value could not be traced to its source, the text says so.

[SHA-256](#gl-sha) fingerprints of the source PDFs (Appendix C, item 8) were not computed: the PDFs could not be downloaded where it was prepared. They remain to be added.

### 0.5 Notation

- [fsc](#gl-fsc): the NTSC colour [subcarrier](#gl-subcarrier) frequency, 3.579545 MHz.
- H: one horizontal line period, 63.556 µs.
- "line" as a unit of length: the spacing between the lines of one 240-line field on the screen.
- L: [linear light](#gl-linearlight), with reference white = 1.
- v: signal voltage after normalisation, black = 0 and white = 1.
- [IRE](#gl-ire): the NTSC unit of video level; [blanking](#gl-blanking) = 0 IRE, reference white = 100 IRE, [sync](#gl-sync) tip = −40 IRE. 140 IRE = 1.0 V peak to peak.
- [U, V](#gl-uv): the scaled colour-difference signals, U = 0.492 ([B − Y](#gl-bmy)) and V = 0.877 (R − Y).
- Angles of colour axes are measured from the B − Y axis toward R − Y, as in most jungle-chip datasheets.
- Formulas are written in plain notation so they survive any file format. For example, `x^(3/8)` means x raised to the power 3/8 and `exp(x)` means e to the power x.

---

## 1. Primer: how the picture was made

This section explains the chain for a reader who has never seen a CRT. Sections 2 to 12 hold the data.

### 1.1 The composite video signal

A television line lasts H = 63.556 µs. It starts with a horizontal sync pulse that tells the set to return the beam to the left edge, then a short "[back porch](#gl-backporch)", then about 52.6 µs of picture. In the back porch sits the **colour [burst](#gl-burst)**: about 9 cycles of a 3.579545 MHz sine wave that gives the receiver a phase reference.

Brightness ([luma](#gl-luma), Y) is the signal's level. Colour ([chroma](#gl-chroma)) rides on top as a sine wave at fsc: its amplitude is saturation and its phase relative to the burst is [hue](#gl-hue). Mathematically, a [composite](#gl-composite) sample is

```
S = Y + U sin(phi) + V cos(phi)
```

where phi is the subcarrier phase at that instant. This is a normalised form, with black at 0 and white at 1 and no pedestal. [SMPTE](#gl-itu) 170M writes the same signal in IRE units, with the 7.5 IRE [setup](#gl-setup) of US broadcasting:

```
N = 7.5 + 0.925 Y + 0.4552 (B − Y) sin(phi) + 0.8115 (R − Y) cos(phi)        (IRE)
```

The factor 0.925 = 92.5/100 squeezes the 0–100 range into 7.5–100 IRE, and 0.4552 = 0.925 × 0.4921, 0.8115 = 0.925 × 0.8773 (Appendix A.13). To go from the normalised form to IRE: N = 7.5 + 92.5 × S. Game consoles generally put black at about 0 IRE rather than 7.5 (section 7.3), so for them N ≈ 100 × S. The two colour components are said to be in [quadrature](#gl-quadrature): they are 90° apart, so they can be separated again.

The chroma sine wave sits inside the luma band (luma extends to about 4.2 MHz). A receiver has to decide which part of the signal is brightness detail and which is colour. Any mistake shows on screen: fine luma detail near 3.58 MHz turns into false colour ("[rainbow](#gl-crosscolour)" or "cross-colour"), and chroma left in the luma path shows as a moving checkerboard of dots along colour edges ("[dot crawl](#gl-crossluma)" or "cross-luminance").

### 1.2 Lines, fields and 240p

Broadcast NTSC sends 525 lines per frame as two [interlace](#gl-interlace)d fields of 262.5 lines, 59.94 fields per second. Most game consoles instead sent 262 (or 263) lines per field and no half line, so every field landed on the same [scan lines](#gl-scanline): a progressive picture of about 240 visible lines, usually called "[240p](#gl-240p)". Gaps between those lines are the visible "scanlines" associated with retro games.

Because the subcarrier frequency is not a whole multiple of the line rate in most consoles, the subcarrier's phase at the start of each line shifts by a fixed fraction of a cycle. That fraction, called **s** in this document, decides how colour artefacts look: whether dots crawl, stand still or alternate, and whether a [comb filter](#gl-comb) can separate them. It is the single most important number per console.

### 1.3 Inside the console

A console's video chip produces pixels at a **[pixel clock](#gl-pixelclock)** derived from the same master crystal as the subcarrier. The ratio between the two clocks fixes the size of colour artefacts per pixel. The video chip outputs either RGB, which an **encoder** chip turns into composite and [S-Video](#gl-svideo), or (for example in the NES and Atari 2600) the composite waveform directly.

Some encoders had a **luma [trap](#gl-trap)**: a filter that removed luma energy near 3.58 MHz before adding chroma, to reduce rainbow artefacts. The trap softens the picture.

### 1.4 The cable

- **[RF](#gl-rf)**: the composite signal [modulated](#gl-modulator) onto a TV channel (3 or 4 in North America, 1 or 2 in Japan), received through the antenna input. Adds channel band-limiting and noise ("snow").
- **Composite**: luma and chroma on one wire. The receiver must separate them.
- **S-Video (Y/C)**: luma and chroma on separate wires. No separation needed; chroma is still band-limited.
- **RGB**: three colour signals plus sync. No encoding, separation or decoding.

### 1.5 Inside the television

A 1990s television placed most of its signal processing in one integrated circuit, called a **[jungle chip](#gl-jungle)**. In order:

1. **[Y/C separ](#gl-yc)ation.** Either a **[notch](#gl-notch)** (a band-stop filter that removes luma near 3.58 MHz and a [band-pass](#gl-bandpass) that takes chroma from 2 to 4 MHz) or a **comb filter**, which subtracts adjacent lines. A comb works because, when s = 1/2, the chroma of adjacent lines is in opposite phase while the luma is nearly the same.
2. **Luma processing.** [Aperture correction](#gl-aperture) ("sharpness"), a filter that boosts edges around 2.5 to 4 MHz.
3. **Chroma [demodulation](#gl-demod).** Two synchronous demodulators, locked to the burst, recover two colour-difference signals. Consumer sets often did not demodulate on the textbook axes: they rotated and scaled them to make flesh tones and reds look better under the cool (bluish) [white point](#gl-whitepoint) of consumer sets. Each chip's axes are therefore part of its "look".
4. **Matrix** to R, G and B drive signals, with brightness and contrast.

### 1.6 The cathode-ray tube

- **[Electron guns](#gl-gun).** Three [cathodes](#gl-cathode) (one per colour) emit electron beams. [Beam current](#gl-beamcurrent) sets brightness; a TV tube peaks at about 4 mA.
- **[Deflection](#gl-deflection).** Magnetic coils sweep the beams left to right along each line and top to bottom over each field.
- **Spot.** Where a beam lands it forms a spot roughly 2 to 3.5 mm across on a 27-inch tube (measured on one tube design, section 9.1; other tubes differ). The spot is roughly [Gaussian](#gl-gaussian) and grows with current, because the electrons repel each other ([space charge](#gl-spacecharge)). This is why scanlines show in dark areas and fill in on bright ones.
- **Mask.** A metal sheet just behind the screen lets each beam hit only its own colour of phosphor. Three types: the **[aperture grille](#gl-grille)** (vertical wires, Sony [Trinitron](#gl-trinitron)), the **[slot mask](#gl-slotmask)** (vertical slots in columns, most other TVs) and the **[dot (shadow) mask](#gl-dotmask)** (round holes in a triangular pattern, most PC monitors).
- **Phosphors.** The screen is coated with stripes or dots of red, green and blue phosphors (the [P22](#gl-p22) family). Each glows when hit and fades over a characteristic time, from under a microsecond (blue) to about a millisecond (red), with a faint tail lasting much longer.
- **Glass.** Light from the phosphor that strikes the outer glass surface at a steep angle is reflected back and lands on the screen in a [halo](#gl-halo) around bright areas (**[halation](#gl-halation)**).
- **Beam current limiter ([ABL](#gl-abl)).** A circuit that turns contrast down when the average beam current gets too high, protecting the tube and power supply.
- **Scan velocity modulation ([SVM](#gl-svm)).** In many 1990s sets, a small extra coil on the tube neck sped up or slowed down the beam at edges, making edges look sharper.

### 1.7 PC and arcade monitors

PC and arcade monitors took RGB directly. They had no decoder or separator. Their spot was sized for their design resolution, and many ran at 31 kHz (twice the TV line rate), drawing low-resolution games with each pixel row doubled.

### 1.8 Measurement basics

A few ideas recur throughout the data.

- **Decibels.** Ratios of amplitudes are given as 20 × log10(ratio). −3 [dB](#gl-db) is about 0.71 of the original amplitude, −6 dB about half, −20 dB a tenth. A filter's "−3 dB frequency" is where it passes 71 % of the amplitude.
- **Signal values and light.** Video signals are [gamma](#gl-gamma)-encoded: the voltage is roughly the light raised to the power 1/2.2 to 1/2.4, and the tube undoes it. Arithmetic on light (adding glows, averaging, energy conservation) must be done in linear light, not on signal values.
- **Spots and pulses.** A beam spot is described by a Gaussian of width parameter [σ](#gl-sigma). Its full width at half maximum is 2.3548 σ and its full width at 5 % of the peak is 4.895 σ.
- **Filters and edges.** A single resistor–capacitor stage responds to a step exponentially with [time constant](#gl-risetime) τ; its [10–90 %](#gl-10-90) rise time is 2.197 τ. Two such stages in cascade are a reasonable model of a receiver's bandwidth limit.
- **Colour.** A colour's [chromaticit](#gl-chromaticity)y is its (x, y) position in the CIE 1931 diagram. A display is described by the chromaticities of its three primaries and of its white point. Colour temperature in kelvin names a white by the black body it resembles.

---

## 2. Standards and constants

| Quantity | Value | Kind | Source | Conf. | Notes |
| --- | --- | --- | --- | --- | --- |
| Colour subcarrier fsc | 315/88 MHz = 3.5795454… MHz | Standard | [S-170M] | A | |
| Line rate | fsc × 2/455 = 15 734.26 Hz; H = 63.556 µs | Standard | [S-170M] | A | Broadcast. Consoles use their own line lengths, section 3. |
| Field rate | 59.94 Hz (262.5 lines) | Standard | [S-170M] | A | Consoles: about 60.1 Hz with 262 lines. |
| Active line | about 52.6 µs | Standard | [S-170M] | A | |
| Sync + back porch before picture | about 9.4 µs | Standard | [S-170M] | B | Used to place pixels in time. |
| Vertical blanking before picture | about 20 lines | Standard | [S-170M] | B | |
| Luma | Y = 0.299 R + 0.587 G + 0.114 B | Standard | [S-170M] | A | R, G, B gamma-corrected. |
| Colour difference scaling | U = 0.492 (B − Y), V = 0.877 (R − Y) | Standard | [S-170M] | A | B − Y = 2.032 U; R − Y = 1.140 V. |
| Burst | 40 IRE peak to peak, phase 180° (−U axis) | Standard | [S-170M] | A | |
| Setup (black pedestal) | 7.5 IRE in the US; 0 IRE in Japan | Standard | [S-170M] | A | Game consoles output black near 0 IRE (section 7.3). |
| Broadcast luma bandwidth | 4.2 MHz | Standard | [S-170M] | A | |
| Digital video sampling | 13.5 MHz; 858 samples per line, 720 (704 active) | Standard | [S-601] | A | Used by later consoles and DVD players. |
| Primaries for NTSC receivers | [SMPTE C](#gl-primaries) | Standard | [S-170M] | B | Used as a proxy for consumer CRT phosphors; Japanese tubes differed somewhat. |
| White points | [D65](#gl-d65) (x 0.3127, y 0.3290); D93 (0.283, 0.298); "[9300 K](#gl-colourtemp) + 27 [MPCD](#gl-mpcd)" (0.281, 0.311) | Standard / industry practice | [S-170M] | B | Consumer sets in the US and Japan were commonly set to 9300 K + 27 MPCD; per-model factory whites are not documented here. |
| Reference transfer (BT.1886) | L = a × max(V + b, 0)^2.4, with a and b set by the white and black luminance (section 7.6) | Standard, used here as an approximation of a CRT | [S-1886] | B | BT.1886 is a reference for studio displays, not a description of any historical CRT. With black luminance 0 it reduces to L = V^2.4. Real sets varied with their brightness and contrast settings, roughly 2.2 to 2.8. |

---

## 3. Console video signals

### 3.1 Clocks and subcarrier phase

For each console: the pixel clock, the number of subcarrier cycles per line, the per-line phase advance s (the fractional part of the cycles per line) and the phase change from one frame to the next. Pixel clocks are written as multiples of fsc because that ratio sets how many pixels share one colour cycle.

| Console | Pixel clock | Cycles per line | Advance s | Frame phase | Kind | Source | Conf. |
| --- | --- | --- | --- | --- | --- | --- | --- |
| NES (Famicom), 2C02 [PPU](#gl-vdp) | 1.5 fsc (5.37 MHz). Each pixel = 8 colour-generator clocks; one colour cycle = 12 | 341 dots = 227⅓ | 1/3 | alternates 0 and 2/3 (one dot skipped every other frame) | Community, measured | [W-NESDEV-NTSC] | B |
| Super NES (SFC) | 1.5 fsc (3.0 fsc in 512-wide modes) | 1364 [master clocks](#gl-masterclock) / 6 = 227⅓ | 1/3 | alternates 0 and 1/3 (line 240 is 4 master clocks short every other frame) | Community | [W-NESDEV-NTSC], [W-SNESDEV-VER] | B |
| Mega Drive / Genesis; Master System | 1.875 fsc (320-wide mode) or 1.5 fsc (256-wide mode and Master System) | 3420 master clocks / 15 = 228 exactly | 0 | 0 (fixed) | Community | [W-SEGARETRO-MD], [W-RADDAD-VDP] | B |
| Sega 32X | as Mega Drive | 228 | 0 | 0 | Community | — | B |
| PlayStation | 15 fsc ÷ mode divider (4 to 10); video clock 53.69 MHz = 15 fsc | 3412.5 / 15 = 227.5 | 1/2 | 1/2 | Community, measured on hardware (video clock 53.693175 MHz; 3412.5 clocks per line; Mednafen 63.55456 µs per line = 227.497 cycles; 263 lines) | [W-PSXSPX], [W-MEDNAFEN-PSX], [R-BEANS] | B |
| Nintendo 64 | 3.4 fsc (640) or 1.7 fsc (320); video clock 48.68 MHz = 13.6 fsc, one dot every 4 | 227.5 | 1/2 | 1/2 | Community (VI clock 14.31818 MHz × 17/5 = 48.68 MHz = 13.6 fsc; line = 227.5 × 13.6 = 3094 VI clocks) | [W-N64BREW-VI] | B |
| PlayStation 2 | width × 54/2560 MHz; GS clock 54 MHz = 4 × 13.5 MHz | 3432 / 15.09 = 227.5 | 1/2 | 1/2 (also in [480i](#gl-480i)) | Derived | [S-601] | B |
| Sega Saturn | 2 fsc (352 mode) or 2 × 61/65 = 1.877 fsc (320 mode); doubled in 704 and 640; video clocks 28.636 MHz (8 fsc) and 28.636 × 61/65 = 26.874 MHz, one dot every 4 | 455 dots (352 mode) or 427 dots (320 mode) = 227.5 | 1/2 | 1/2 | Modes from Sega's manual; 320-mode clock from the PLL ratio 1708/1820 (community); 427 dots per line from capture-device settings | [M-SATURN-VDP2], [M-SATURN-FAQ], [W-SEGARETRO-SATURN], [F-SPRITESMIND-SATURN], [F-OSSC-SATURN], [R-BEANS] | B |
| GameCube | 13.5 MHz sampling, 858 samples per line (3.77 fsc for 640 wide) | 227.5 | 1/2 | 1/2 (also in 480i) | Standard | [S-601] | B |
| Dreamcast (TV output) | assumed 13.5 MHz for 640 dots | 227.5 | 1/2 | 1/2 | Assumed | — | C |
| Atari 2600 (TIA) | 1 dot = 1 colour clock (fsc) | 228 exactly | 0 | 0 (colour dots stand still) | Community | [W-TIA] | B |
| PC Engine / TurboGrafx-16 (HuC6260) | 1.5, 2 or 3 fsc (5.37, 7.16, 10.74 MHz) | 1365 master clocks of 21.477 MHz = 227.5 | 1/2 | 1/2 per 263-line frame (control register bit 2 selects 262 or 263 lines; most games use 263) | Community: MAME source and PCEdev wiki | [W-MAME-HUC6260], [W-PCEDEV-TIMING], [R-BEANS] | B |
| Commodore 64, NTSC VIC-II | 8.18 MHz = 16/7 fsc | 520 dots = 227.5 | 1/2 | 1/2 per 263-line frame | Community (6567: 65 cycles × 8 = 520 dots, 263 lines) | [W-MAME-VIC], [W-VIC-BAUER] | B |
| IBM PC with [CGA](#gl-cga), composite output | 4 fsc (14.318 MHz half-dots) | 228 | 0 | 0; the monitor locks to the CGA burst | Community, measured model | [W-REENIGNE-CGA] | B |

**Frame phase of the NES and Super NES.** "Frame phase" is the subcarrier phase at the start of a frame, relative to the frame before last, in cycles. NES: one colour cycle is 12 colour-generator clocks and one dot is 8. A full frame of 341 × 262 dots lasts 714 736 clocks, which is 4 clocks past a whole number of cycles; the frame with one skipped dot lasts 8 clocks less than a full frame, 714 728 clocks, which is 8 clocks past. Successive frames therefore advance 4 and 8 clocks (1/3 and 2/3 cycle) in turn, and the frame start alternates between two phases 8 clocks (2/3 cycle) apart: the "0 and 2/3" in the table. This is the same sequence nesdev describes as alternating 8- and 4-clock shifts. Super NES: one cycle is 6 master clocks; a frame of 262 lines of 1364 clocks is 357 368 clocks, 2 past a whole number of cycles; with the 4-clock short line it is 357 364, 4 past. The frame start alternates between phases 1/3 cycle apart (Appendix A.14). Both apply to a non-interlaced 262-line picture; the NES skips the dot only while rendering is enabled.

**Phase in 480i.** In an interlaced picture the horizontal syncs never stop and the half line belongs to the vertical interval, so every active line starts a whole number of lines after the first and its phase is a multiple of s. The second field's lines start 263 lines after the first field's, and a two-field colour frame of 525 lines advances 525 × s. For 227.5 cycles per line this gives frames that start at 0 and 1/2 cycle in turn, the four-field sequence of broadcast NTSC (frame A at 0°, frame B at 180°) [W-POYNTON-4FIELD]; field starts at lines 0, 263, 525 and 788 have phases 0, 1/2, 1/2 and 0 [R-BEANS]. For the Super NES in 480i (227⅓ cycles), the odd field's lines are 263 × 1/3 = 2/3 cycle from the even field's. Up to 1.0.0-beta.4 this record gave 0.75 per frame for 480i, which assumed a quarter-cycle offset that a line-locked sync cannot produce.

*PC Engine*: MAME's HuC6260 driver states that a full line lasts 1365 master cycles at 21.47727 MHz, with horizontal sync low for 237 of them and vertical sync low for 4095 (3 lines) [W-MAME-HUC6260]; the PCEdev wiki gives the master clock as six times the colour subcarrier and the pixel clocks as master/2, /3 and /4 [W-PCEDEV-TIMING]. 1365/6 = 227.5 cycles per line. The number of lines per frame is not stated in either source; MAME starts at 263 lines (its line count from the control register's bit 2 is commented out), and bit 2 selects 262 or 263 [R-BEANS]. *Saturn*: Sega's VDP2 manual lists the 320- and 352-dot modes ("normal graphic A and B") for NTSC and PAL [M-SATURN-VDP2]. Sega's own developer FAQ says that rainbow colours on meshes in the 320-dot mode come from interference between the dot period and the NTSC frequency, and advises the 352-dot mode [M-SATURN-FAQ]. Both modes have s = 1/2; the difference is the dot clock: at exactly 2 fsc a one-dot mesh repeats once per subcarrier cycle and gives a fixed colour, at 1.877 fsc it drifts through the subcarrier and gives rainbows. The 320-mode clock is the 352-mode clock times 61/65 (a 1708/1820 PLL ratio), 26.874 MHz; up to 1.0.0-beta.4 this record used 26.847 MHz (7.5 fsc) and s = 0.733 [F-SPRITESMIND-SATURN], [R-BEANS]. Owners of a line-sampling capture device found the Saturn's lines to be 427 samples long in the 320 mode and 455 in the 352 mode [F-OSSC-SATURN].

Consequences, explained in section 6: s = 0 (Mega Drive, CGA, 2600) gives colour dots that stand still and cannot be separated by a comb; s = 1/2 (N64, PS2, GameCube, Saturn 352) gives dots that a comb removes completely; s = 1/3 (NES, SNES) is in between.

### 3.2 NES composite waveform

The NES has no RGB stage: the PPU (2C02) generates the composite waveform directly as a square wave between two voltage levels per pixel.

**Measured output voltages** (lidnariq, into a properly terminated 75 Ω load, about ±2 IRE error) [W-NESDEV-NTSC], re-read 2026-12:

| Signal | Voltage | IRE |
| --- | --- | --- |
| Sync | 48 mV | −37 |
| Colour burst low | 148 mV | −23 |
| Colour burst high | 524 mV | +30 |
| Black (colour $1D, blanking) | 312 mV | 0 by definition |
| White (colour $20) | 1100 mV | 110 |

| Level | Low | High | Low, [emphasis](#gl-emphasis)ed | High, emphasised |
| --- | --- | --- | --- | --- |
| 0 | 228 mV ($0D) | 616 mV ($00) | 192 mV | 500 mV |
| 1 | 312 mV ($1D) | 840 mV ($10) | 256 mV | 676 mV |
| 2 | 552 mV ($2D) | 1100 mV ($20) | 448 mV | 896 mV |
| 3 | 880 mV ($3D) | 1100 mV ($20) | 712 mV | 896 mV |

Normalised with black (312 mV) = 0 and white (1100 mV) = 1, i.e. v = (mV − 312) / 788:

| Level | Low | High | Low, emph. | High, emph. |
| --- | --- | --- | --- | --- |
| 0 | −0.107 | 0.386 | −0.152 | 0.239 |
| 1 | 0.000 | 0.670 | −0.071 | 0.462 |
| 2 | 0.305 | 1.000 | 0.173 | 0.741 |
| 3 | 0.721 | 1.000 | 0.508 | 0.741 |

**Waveform rules** [W-NESDEV-NTSC]:

- Colour number $LH: L (0–3) is the level, H (0–15) the hue.
- The colour generator runs on both edges of the 21.477 MHz master clock (about 42.95 MHz). One pixel = 8 of those clocks (about 186 ns); one subcarrier cycle = 12.
- Hues 1 to 12 are twelve square waves at regular phases, 30° apart. Hue 0 is constantly high, hues 13 to 15 constantly low (14 and 15 at level 1 regardless of L).
- A convenient rule: for phase position x in cycles, the wave is high when frac(x + hue/12 + 1/24) < 0.5.
- The burst has the phase of hue 8: a decoder rotates so hue 8 lands at 180°.
- The three emphasis bits attenuate the signal during the phases of particular hues, giving the "emphasised" levels above.

**Automatic colour control ([ACC](#gl-acc)).** A television sets chroma gain from the burst amplitude. The NES burst is a square wave, not a sine; a receiver's chroma filter passes only its fundamental. Derived (Appendix A.2): the NES chroma reaching the decoder is ×0.712 of its square-wave amplitude in black-to-white units, assuming the set's contrast maps NES white to reference white. If the set instead scaled by sync height, the factor would be about 0.60. Confidence B; verify against a capture from a real TV.

### 3.3 Encoders

Consoles with an internal RGB stage used an encoder chip to produce composite and S-Video. All encoder datasheets found give the standard's values as their typical values, so a standard encoder is the right starting point; what set consoles apart was board-level filtering.

**Sony CXA1645P/M "RGB Encoder"** (Saturn; PlayStation) [D-CXA1645], re-read 2026-12, page 7, colour bars:

| Bar | Phase, typ. (min–max) | Chroma amplitude relative to burst, typ. (min–max) | NTSC standard |
| --- | --- | --- | --- |
| Red | 104° (94–114°) | 3.16 (2.84–3.48) | 103.5° |
| Green | 241° (231–251°) | 2.95 (2.65–3.25) | 240.7° |
| Blue | 347° (337–357°) | 2.24 (2.01–2.47) | 347.1° |

The typical amplitudes are in the standard's ratio (0.632 : 0.589 : 0.447). The tolerance (±10°, ±10 %) is unit-to-unit spread, not a design choice.

**CXA1645 luma trap (YTRAP pin 17)** [D-CXA1645], page 13, "Notes on operation" no. 8: when the composite output is used, connect either a single capacitor of 30–68 pF to ground, or a capacitor and inductor in series to ground with f0 = 1/(2π√(LC)); for NTSC the datasheet recommends L = 68 µH and C = 28 pF. The S-Video Y output is not affected.

- The datasheet does **not** give the pin's internal source resistance. The 1.5 kΩ it lists belongs to the SYNC IN pin (pin 10, page 3). Earlier notes wrongly attributed it to YTRAP.
- With an assumed 1.5 kΩ source (Assumed, confidence D), H(f) = jX / (R + jX) with X = 2πfL − 1/(2πfC) gives: −0.3 dB at 1 MHz, −2.0 at 2, −8.4 at 3, −28 at 3.58, −5.1 at 5 MHz; resonance 3.65 MHz (Appendix A.3).
- Saturn: whether Sega fitted the recommended values is not known (assumed).
- PlayStation: the PU-18 board (SCPH-5500/5501/5503) fits L507 = 33 µH (parts list of its service manual [M-PS1-PU18]) and C523 = 62 pF (read by beans in the same manual; not legible in the scan consulted) [R-BEANS]: resonance 3.52 MHz, −2.9 dB at 1.41 MHz, −6.0 at 2, −16.3 at 3, −35.5 at 3.58 MHz with the same assumed 1.5 kΩ (Appendix A.3). Later boards change chip: PU-22 and PU-23 (SCPH-7500/9000) use a ROHM BH7240AKV-E2 with L507 = 56 µH and C523 = 33 pF (47 µH, and 27 pF on some units, for the SCPH-9002 models) [M-PS1-SCPH9000]; the last PU-23 and the PSone use a CXA2106R. Up to 1.0.0-beta.4 this record assumed the datasheet values for the PlayStation too.

**Other consoles' encoders:**

| Console | Encoder | Luma trap | Kind | Conf. |
| --- | --- | --- | --- | --- |
| Mega Drive model 1 | Sony CXA1145 (Y response 5.0 MHz [D-CXA1145]) | parallel LC on the board, about 100 µH and 18 pF, plus a 180 pF shunt capacitor after R47 = 1.2 kΩ ∥ R55 = 1 kΩ ([first-order](#gl-firstorder) low-pass, fc = 1.62 MHz; values from the Mega Drive II service manual for the NTSC-S CXA1145 board [M-MD2-SERVICE], assumed the same on model 1). The trap's resistance is refitted to 4718 Ω so the total keeps the −19 dB at 3.36 MHz of a capture of a real console; total −3 dB at 1.52 MHz (beans: 1.42) [R-BEANS] | Measured fit (capture not identified) and service manual | C |
| Mega Drive model 2 | CXA1145, CXA1645, KA2195 or MB3514 depending on revision | depends on the board | — | C |
| Nintendo 64 (NUS-CPU-01 to -04) | Rohm BA7242F | the chip has no trap pin | Datasheet (transcribed) | B |
| Super NES | Nintendo S-ENC (BA6592F) | not documented; photographs show no trap softening | Observed | C |
| PlayStation 2, GameCube, later N64, 32X | custom parts, no public datasheet | unknown | — | D |

### 3.4 Super NES board variants: edge speed

On the SHVC-CPU-01 ("2-chip") board there are no filter capacitors between the video chip (S-PPU2) and the encoder, only two follower transistors per colour; the slow part is the chip's own output. Chris Covell's oscilloscope captures show that the speed depends on the level reached, not on the direction: black to white about 113 ns, white to black 90 ns, grey to black or white 87–120 ns, but black to grey 335–382 ns and white to grey 277–337 ns (10–90 %, read from the captures by beans) [W-COVELL-SNESBLUR], [R-BEANS].

| Quantity | Value | Kind | Source | Conf. |
| --- | --- | --- | --- | --- |
| 10–90 % time to black, white or a primary, 2-chip board | about 100 ns | Measured (oscilloscope captures of one console) | [W-COVELL-SNESBLUR], [R-BEANS] | C |
| 10–90 % time to medium grey, 2-chip board | about 330 ns | same | same | C |
| Earlier single measurement (rise / fall, used up to 1.0.0-beta.4) | about 100 / 250 ns | Measured (one console; measuring point not stated) | [F-SHMUPS-2CHIP], [W-RETRORGB-SNES] | C |
| Edge time, single-chip (1CHIP) boards | about 20 ns | same | same | C |
| Pixel duration | 186 ns | Derived from the pixel clock | — | A |

The model is a first-order response whose 10–90 % time is set by the target level c (0 to 1): t = 100 + 230 · 4c(1 − c) ns, so τ = t / 2.197 is 45.5 ns toward black, white or a primary and 150.2 ns toward medium grey; one pixel later 1.7 % or 29 % of the step remains (Appendix A.4). The 4c(1 − c) shape between the two measured ends is assumed. This level-dependent smear is the commonly reported "blurrier" look of 2-chip consoles.

### 3.5 Other systems

- **Arcade boards** sent RGB to a 15 kHz monitor. Pixel clocks: CPS-2 8 MHz for 384 dots; Neo Geo 6 MHz for 320 dots (Transcribed, B).
- **Sega Naomi** output 640 × 480 progressive at 31 kHz (DIP switch selects 15 or 31 kHz) (Transcribed, B).
- **IBM EGA** (5154 monitor), mode 2: 640 × 350, 21.85 kHz, 16.257 MHz dot clock; 93 characters of 8 dots per line (45.77 µs), 80 visible; horizontal sync at character 82, so the picture starts 88 dots (5.41 µs) after sync; 366 lines per frame, 59.7 Hz; vertical sync at line 350, picture 16 lines later (register values of standard mode 10h; A).
- **IBM CGA** (5153 monitor): 912 half-dots of 14.318 MHz per line (63.70 µs), 640 visible, picture 192 half-dots (13.41 µs) after the start of sync, 262 lines per frame, picture starts 38 lines after vertical sync (standard [6845](#gl-6845) register values; A).
- **VGA**: 31.78 µs lines (31.47 kHz), 25.42 µs visible, 3.81 µs sync + 1.91 µs back porch; picture starts 2 + 34 lines after the start of vertical sync in 400-line modes, 59 in 350-line and 32 in 480-line modes ([M-SONY-CPD1304] timing table, transcribed; B). In 320 × 200 modes each pixel row is drawn as two scan lines.

---

## 4. Cable and RF

### 4.1 RF channel

| Quantity | Value | Kind | Source | Conf. |
| --- | --- | --- | --- | --- |
| Modulator video input limit | 4.2 MHz, ±1 to 1.5 dB response | Datasheet (transcribed) | [D-RFCHIPS] | B |
| Demodulated video response, example | −3 dB at 3.95 MHz with a 4.5 MHz sound trap (Philips TDA9885) | Datasheet (transcribed) | [D-RFCHIPS] | B |
| Suggested overall shape | flat to 3.8 MHz, cosine roll-off to zero at 4.6 MHz, linear phase (receivers equalised the [IF](#gl-if) filter's [group delay](#gl-groupdelay)) | Assumed shape fitted to the above | — | C |
| Effect of that shape | 0 dB to 3.58 MHz, −1.5 dB at 4.08 MHz, −3.1 dB at 4.2 MHz, −14 dB at 4.5 MHz (computed with a Hann-windowed [FIR](#gl-fir)) | Derived | — | — |
| IF filter attenuation of the colour subcarrier | 0.9 dB (EPCOS M3654K) to 2.4 dB (EPCOS M3568M); also applied to the burst, so ACC restores saturation | Datasheet (transcribed) | [D-RFCHIPS] | B |
| 920 kHz beat (4.5 MHz sound against 3.58 MHz colour) | 40–64 dB below chroma in demodulator datasheets (NJM2542 40 dB typ.; Philips TDA9808 64 dB), measured with sound 10–24 dB under picture carrier. With a typical modulator (sound ~15 dB under picture) and the IF sound trap (24–43 dB more), about 60–80 dB below chroma: invisible unless the set is mistuned toward the sound carrier | Datasheet + derived | [D-RFCHIPS] | C |

### 4.2 Noise ("snow")

Receiver noise is white and enters before the channel filter, so it passes through the Y/C separator and contaminates colour too. [TASO](#gl-taso) (the US Television Allocations Study Organization, 1959) related picture quality grades to [carrier-to-noise](#gl-cn) ratio [B-TASO]. Video signal-to-noise (blanking to white against RMS noise) is about 4 dB below the RF figure, from the equivalence in the Jerrold CATV handbook (39 dB video ≈ 43 dB RF) [B-JERROLD].

| TASO grade | RF C/N | Video S/N | RMS noise, white = 1 (σ = 10^(−S/N / 20)) |
| --- | --- | --- | --- |
| Excellent: no perceptible snow | 45 dB | 41 dB | 0.0089 |
| Fine: snow just perceptible | 35 dB | 31 dB | 0.028 |
| Passable | 29 dB | 25 dB | 0.056 |
| Marginal | 25 dB | 21 dB | 0.089 |

Commercial modulators gave 40–60 dB video S/N; US cable rules asked for 43 dB carrier to noise (transcribed, B). A console on a short coaxial cable is near the "excellent" grade.

**Not documented here for lack of measurements:** loss of sync and [colour kill](#gl-colourkiller)ing at very weak signal; vertical bars ("[jail bars](#gl-jailbars)") produced by some modulators.

---

## 5. Receiver bandwidths

| Quantity | Value | Kind | Source | Conf. | Notes |
| --- | --- | --- | --- | --- | --- |
| Luma bandwidth | 4.2 MHz | Standard | [S-170M] | B | The broadcast limit. Individual receivers were not measured; cheaper sets were often lower, and sets with comb filters could pass more. |
| Chroma demodulation bandwidth, consumer | documented range 0.5–1.5 MHz; 0.8 MHz typical for that chip | Datasheet | [D-NTE7150] (transcribed) | B for the chip, C as a value for consumer sets in general | One chip's datasheet, supported by one photographic check (section 12.1). Different sets will have sat anywhere in the range; 0.8 MHz is a starting point, not a property of all consumer sets. |
| Chroma bandwidth, studio monitors (PVM, BVM) | 1.3 MHz | Assumed | — | D | No source found. |
| RGB input bandwidth of jungle chips (RGB-modified sets) | unknown; the CXA2025AS datasheet gives no RGB response | — | [D-CXA2025AS] | — | Photographs of a modified KV-27S22 look sharper horizontally than a 4.2 MHz limit predicts (section 12.3). |

A convenient realisation is two cascaded first-order RC stages, impulse response h(t) = (t/τ²) exp(−t/τ), whose −3 dB frequency is fc = 0.6436 / (2πτ): τ = 128 ns for 0.8 MHz, 78.8 ns for 1.3 MHz, 24.4 ns for 4.2 MHz (Appendix A.5). This response is causal: it smears to the right, in the scan direction, like a real receiver.

---

## 6. Separating luma and chroma

### 6.1 Notch (band-stop) separator

Used in most sets up to the mid-1990s and in cheaper sets afterwards.

| Quantity | Value | Kind | Source | Conf. |
| --- | --- | --- | --- | --- |
| Chroma band-pass | 2 to 4 MHz, centred at 3.0 MHz, gain 1 at fsc | Assumed from typical designs | — | C |
| Luma trap width | ±0.31 MHz around fsc | Patent (transcribed; source patent to be re-identified) | — | C |
| Luma trap depth, Sony CXA2025AS | −37.5 dB at fsc | Datasheet (transcribed) | [D-CXA2025AS] | B |

Chroma [sidebands](#gl-sidebands) outside the narrow trap remain in luma: they are the dot-crawl dots along edges. Gaussian band-passes modulated at fsc, with σ = 0.1325 / width (σ in µs, width in MHz, −3 dB at ±width), are one practical realisation.

### 6.2 Comb filters

A comb filter subtracts lines. Write S(n) for the composite sample at the same horizontal position on line n of the same field, and s for the per-line advance of section 3.1.

**2-line comb** (high-end sets of the 1990s):

```
C = (S(n) − S(n−1)) / 2,    Y = S − C
chroma gain g = (1 − exp(−i 2π s)) / 2
chroma left in luma = |cos(π s)| of its amplitude
```

The burst passes through the same filter, so the receiver locks to the rotated colour: phase arg(g) and gain 1/|g| are compensated automatically.

**3-line comb** (2000s sets, digital combs):

```
C = (2 S(n) − S(n−1) − S(n+1)) / 4
chroma left in luma = (1 + cos(2π s)) / 2
```

Its gain is real: no phase rotation.

| Console | s | Chroma left in luma, 2-line | 3-line |
| --- | --- | --- | --- |
| N64, PS2, GameCube, PlayStation, Saturn, PC Engine, C64 | 1/2 | 0 % | 0 % |
| NES, Super NES | 1/3 | 50 % | 25 % |
| Mega Drive, CGA, Atari 2600 | 0 | 100 % (the comb would also cancel the colour itself) | 100 % |

Notes:

- Real combs were **[adaptive](#gl-adaptive)**: they fell back to a notch where adjacent lines differed. The adaptation logic of one commercial comb is published: Raytheon's US 5,663,771, *Adaptive video comb filter with legalized output signals* (D. L. Raby; filed 1996-06-13, granted 1997-09-02) [P-5663771]. It forms several comb outputs from the current and stored lines (for NTSC six architectures, from two-tap combs with the line above or below to a three-tap comb; for PAL, C − (A + B)/2 and C + (A + B)/2 over a two-line delay), compares the magnitude and phase of each with a plain band-pass filtered version of the composite signal, and treats a comb output as "illegal" when it exceeds the band-pass signal in either. The illegal output is replaced by another comb or cross-faded toward the band-pass output, pixel by pixel. No numeric thresholds are given. Other makers' logic remains unpublished, so the table is still the worst case.
- crtdatabase.com reports many dots on sets with 2-line combs in 240p over composite [W-CRTDB].
- With s = 0 the chroma repeats on every line and an adaptive comb falls back to its notch: the Mega Drive is effectively always seen through a notch.
- ["3D" combs](#gl-3dcomb) (e.g. Sony KV-32XBR48) also compare frames. In 240p the chroma phase does not invert from frame to frame, so the frame comb has nothing to work with and the set behaves as a line comb (inference, C).

---

## 7. Colour decoding

### 7.1 How the axes are expressed

After demodulation with the burst as reference, U = 2C sin(phi) and V = 2C cos(phi). Each colour difference is demodulated on an axis at angle α (from B − Y toward R − Y) with gain g relative to B − Y = 2.032 U:

```
(X − Y) = g × 2.032 × (U cos α + V sin α)
```

For the standard decoder, R − Y sits at 90° with gain 1.140 / 2.032 = 0.561, and G − Y = −0.395 U − 0.581 V.

### 7.2 Demodulation axes by chip

| Decoder | R − Y | G − Y | B − Y | Kind | Source | Conf. |
| --- | --- | --- | --- | --- | --- | --- |
| NTSC standard | 90° × 0.56 | −0.395 U − 0.581 V | 0° × 1 | Standard | [S-170M] | A |
| Sony CXA2025AS, register AXIS = 0 (Japan) | 95° × 0.78 | 240° × 0.30 | 0° × 1 | Datasheet (transcribed) | [D-CXA2025AS] | B |
| Sony CXA2025AS, AXIS = 1 (US) | 112° × 0.83 | 252° × 0.30 | 0° × 1 | Datasheet (transcribed) | [D-CXA2025AS] | B |
| Sanyo LA7610 / LA7615 / LA7625 | 104° (96–112°) × 0.90 (0.81–0.98) | −122° (−132 to −112°) × 0.30 (0.24–0.38) | 0° × 1 | Datasheet, checked 2026-12 (LA7625/7626, EN 2289B, p. 3; LA7615 "demodulation angle 104°") | [D-LA7610], [F-DOGWAY] | A |
| Sanyo LA76814 | 105° (95–115°) × 0.90 (0.80–1.00) | −118° × 0.30 (0.24–0.36) | 0° × 1 | Datasheet, checked 2026-12 (R − Y angle and both ratios; G − Y angle transcribed) | [D-LA76814], [F-DOGWAY] | B |
| RCA ColorTrak E13169GM (1989), measured | about 97° × 0.90 | about 257° × 0.30 | 0° × 1 | Colorimeter measurement of one set; angles from the published phase offsets (the post's text gives about 237° for G − Y, which its own offsets do not support) | [F-PANTS-COLORIMETER] | C |
| Philips TDA837x / TDA884x, US matrix (MAT = 1) | 100°, gain equal to B − Y | 235° × 0.30 / 1.14 | −10° × 1 | Datasheet (transcribed) | [D-TDA884X], [F-DOGWAY] | B |
| Panasonic AN5308NK | 88° × 0.56 | −0.509 (R − Y) − 0.194 (B − Y) | −2.5° × 1 | Datasheet (transcribed) | [D-AN5308], [F-DOGWAY] | B |
| Philips TDA4570 (NTSC decoder, 1986) | 90° × 0.56 (0.50–0.62) | matrix to standard | 0° × 1 | Datasheet, re-read 2026-12 (p. 2 features; p. 6 characteristics) | [D-TDA4570] | A |
| Toshiba TB1253AN | four matrices, see the full table below | | | Datasheet, re-read 2026-12 | [D-TB1253AN] | A |

The TDA4570 datasheet states its ratio differently: (R − Y)/(B − Y) = 0.79 typ. (0.71–0.87) is the ratio of the two colour-difference signals themselves, whose standard value is 0.701 / 0.886 = 0.79. The other rows give the demodulator gain ratio, whose standard value is 0.56. On that scale the TDA4570's figure is 0.56 (0.50–0.62), with its demodulator references exactly 90° apart, so this chip demodulates on standard axes.

**Toshiba TB1253AN "NTSC 1-chip (IF + VCD processor)", revision 1, 2002-11-14, page 26, relative phase and amplitude matrix** (sub-address 07h, bits D7–D6 select the mode; D5 = B − Y attenuation, D4 = R − Y attenuation) [D-TB1253AN]:

| Mode | B−Y att / R−Y att | R − Y phase | R − Y gain | G − Y phase | G − Y gain |
| --- | --- | --- | --- | --- | --- |
| 1 | 0 / 0 | 90° | 0.58 | 240° | 0.33 |
| 1 | 0 / 1 | 90° | 0.56 | 240° | 0.33 |
| 1 | 1 / 0 | 90° | 0.66 | 243° | 0.36 |
| 1 | 1 / 1 | 90° | 0.63 | 243° | 0.36 |
| 2 | 0 / 0 | 93° | 0.82 | 240° | 0.32 |
| 2 | 0 / 1 | 93° | 0.79 | 240° | 0.32 |
| 2 | 1 / 0 | 93° | 0.93 | 243° | 0.35 |
| 2 | 1 / 1 | 93° | 0.89 | 243° | 0.35 |
| 3 | 0 / 0 | 105° | 0.83 | 247° | 0.27 |
| 3 | 0 / 1 | 105° | 0.80 | 247° | 0.27 |
| 3 | 1 / 0 | 105° | 0.94 | 250° | 0.30 |
| 3 | 1 / 1 | 105° | 0.90 | 250° | 0.30 |
| 4 | 0 / 0 | 105° | 0.81 | 237° | 0.32 |
| 4 | 0 / 1 | 105° | 0.78 | 237° | 0.31 |
| 4 | 1 / 0 | 105° | 0.92 | 240° | 0.34 |
| 4 | 1 / 1 | 105° | 0.89 | 240° | 0.34 |

The JVC AV-27D302 (2001) ships from the factory with service-menu values CD MATRIX 003, R Y GAIN 001 and G Y PHAS 001 [M-JVC-AV27D302] (transcribed), read as mode 4 with both attenuations: R − Y 105° × 0.89, G − Y 240° × 0.34. This mapping from menu codes to modes is an interpretation (C); a service manual that spells it out would settle it.

**Check of the US axes.** The NES sky colour $22 decodes to sRGB A679FF with the standard axes and 5F91FF with the CXA2025AS US axes; palettes captured from real consoles on such sets give about 5C94FC (Observed, C).

### 7.3 Black level

The US standard put black at 7.5 IRE, but game consoles output black at about 0 IRE and games were designed in Japan, where there is no setup. On a set calibrated for 7.5 IRE broadcasts, everything near black would be crushed:

```
v' = (v − 0.075) / (1 − 0.075)
```

At home the brightness knob was set by eye. Observation (section 12.2): areas of a real Sony WEGA photographed with a Super NES game match a decoder without the 7.5 IRE step much better than one with it.

### 7.4 Tint (hue) control

The [tint](#gl-tint) knob shifts the phase of the demodulators' 3.58 MHz reference, which rotates the (U, V) vector around grey before the matrix:

```
U' = U cos θ − V sin θ,   V' = U sin θ + V cos θ
```

| Chip | Range | Source | Conf. |
| --- | --- | --- | --- |
| Panasonic AN5192K | ±50° typical (30–65°) | [D-TINT] (transcribed) | B |
| NTE1890 | ±50° minimum | [D-TINT] (transcribed) | B |
| Philips I²C-bus jungle chips | ±40° | [D-TINT] (transcribed) | B |

With θ > 0, skin tones (about 123°) move toward yellow-green; with θ < 0, toward red-purple. Tint has no effect on RGB input.

### 7.5 Aperture correction (sharpness)

TV chips boosted luma edges with a delay-line filter. A three-tap form with taps at ±τ, τ = 1/(2 f0):

```
h = [ −k/2,  1 + k,  −k/2 ]
H(f) = 1 + k (1 − cos(2π f τ))
```

**Sony CXA2025AS** [D-CXA2025AS] (transcribed):

| Parameter | Value |
| --- | --- |
| SHARPNESS control | −8 dB (minimum), +1 dB (centre), +5.1 dB (maximum) |
| Peaking frequency SHP-F0 | 2.5 MHz (minimum) to 4.0 MHz |
| Preshoot : overshoot | up to 5 : 1 (the datasheet contradicts itself on the initial value) |
| Chroma trap in luma | −37.5 dB at fsc |

The factory f0 is not in the datasheet. With f0 = 2.5 MHz and a 4.2 MHz two-pole luma filter, the centre setting (+1 dB at f0) needs k = 0.143 (Appendix A.6). The resulting total luma response is about +0.6 dB at 1 MHz, +1.2 at 2, +1.0 at 2.5, +0.3 at 3, −1.0 at 3.58 and −2.6 dB at 4.2 MHz. Sets applied no peaking to RGB input.

### 7.6 Tube transfer

ITU-R BT.1886 defines the reference transfer for studio displays as

```
L = a × max(V + b, 0)^γ,   γ = 2.4
a = (Lw^(1/γ) − Lb^(1/γ))^γ
b = Lb^(1/γ) / (Lw^(1/γ) − Lb^(1/γ))
```

where L is screen luminance ([cd/m²](#gl-cdm2)), Lw and Lb the luminance of white and black, and V the normalised signal (0 to 1) [S-1886]. The constants are chosen so that V = 0 gives Lb and V = 1 gives Lw. With a perfectly black screen (Lb = 0), a = Lw and b = 0, and the function reduces to L = Lw × V^2.4. Example: Lw = 100 cd/m², Lb = 0.1 cd/m² gives a = 87.0 and b = 0.0596 (Appendix A.15).

BT.1886 was written to make flat panels behave like the CRTs used in studios. It is a reference, not a measurement of any particular historical set: real sets ran with γ roughly 2.2 to 2.8 depending on their brightness and contrast settings, and their black level depended on room light and the brightness knob (C).

---

## 8. Television sets catalogue

Sets for which the jungle chip, Y/C separator and tube were identified. "White" is the factory white point where known; consumer sets of the period commonly used 9300 K + 27 MPCD.

| Set (year) | Jungle / decoder | Y/C separator | Tube | Mask, [pitch](#gl-pitch) | SVM | Other | Sources | Conf. |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Sony Trinitron KV-27S22 (1997) | CXA2025AS | notch (no comb chip; antenna and composite inputs only) | A68KZJ50X | aperture grille, pitch not published | no | Same chip and tube as KV-27S25. RGB entry point for modifications: CXA2025AS pins 17–20 (on-screen display input, after decoding and sharpness); S-Video enters through the IC1261 switch (Mitsumi MM1311A) | [W-CRTDB], [W-SUNTHAR-27S22] | B |
| Sony Trinitron KV-27S25 (1996) | CXA2025AS | 2-line comb | A68KZJ50X | aperture grille, not published | no | | [W-CRTDB] | B |
| Sony WEGA KV-27FS series, e.g. KV-27FS210 (2001–2005) | not identified | 3-line comb | M68LNH050X (FD Trinitron, flat) | aperture grille, finer than curved 27" tubes; not published | no | Photographs fit standard decoding axes better than the CXA2025AS US axes (section 12.1) | [W-CRTDB] | C |
| Sony WEGA KV-32FV16 / KV-36FS12 | — | 3-line and 3D combs | — | — | — | "FV" 16:9 mode: vertical scan reduced to 3/4 for anamorphic material | [M-SONY-KV32FV16] | B |
| Sony Trinitron KV-32XBR48 (1997, 32") | CXA2025AS | digital 3D comb | A80JYV50X | aperture grille; 0.90 mm assumed from the PVM-3230's A80JYV10X of the same family | yes, cannot be disabled even in the service menu | | [W-CRTDB], [W-SUNTHAR-XBR] | C |
| Sony KV-32S45, KV-20V80 | — | 2-line comb (KV-32S45: dots in 240p over composite reported) | — | — | — | | [W-CRTDB] | C |
| Panasonic CT-27SF35 (1998) | AN5308NK | 2-line comb (assumed: the service manual has a comb filter schematic; the CT-27SF25W, same jungle and tube, uses the Panasonic MN8284 2-line digital comb) | M68LNK161X | slot, not published | yes | | [M-PANA-SF35], [W-CRTDB] | C |
| RCA F27676BC / G27681CK (late 1990s) | Sanyo LA7610 | notch | A68ADT27X01 | slot, not published | no | | [W-CRTDB] | B |
| Philips-Magnavox TP2784 (1999) | Philips TDA8846, US matrix | notch | A68AJB82X | slot, not published | no | | [W-CRTDB] | B |
| JVC AV-27D302, D-Series (2001) | Toshiba TB1253AN, mode 4 | 3-line digital comb, Toshiba TC90A53N | A68QDN891X (Samsung) | slot, 0.87 mm | no (absent from service menu) | Comb with vertical edge enhancement | [D-TB1253AN], [M-JVC-AV27D302], [W-CRTDB] | B |
| Commodore 1084S (1988, 13" monitor, Philips CM8500 chassis) | Philips TDA4570 (NTSC version, per the 1084 schematic) | notch | Philips M34EAQ | slot, 0.42 mm | no | Composite, separate luma/chroma and RGB inputs | [D-TDA4570], [W-CRTDB] | B |
| Sony PVM-20M2U (1997) | standard decoding | 2-line comb | M49KGH11X | aperture grille, 0.40 mm | no | P-22 phosphors, D65 white | [W-CRTDB], [B-SONY-PVM] | B |
| Sony PVM-14M2U (13") | standard | 2-line comb | M34KBE11X | aperture grille, 0.25 mm | no | P-22, D65 | [W-CRTDB], [B-SONY-PVM] | B |
| Sony PVM-20M4U | standard | 2-line comb | M49LCB20X (HR Trinitron) | aperture grille, 0.31 mm | no | SMPTE C, D65 | [W-CRTDB] | B |
| Sony BVM-20F1U / D20F1U | standard | trap/band-pass, 2-line or 3-line comb, chosen in the menu; composite needs an optional input card | "super fine pitch" Trinitron | aperture grille, 0.30 mm | no | SMPTE C, D65 | [M-SONY-BVM], [W-CRTDB] | B |

The studio monitors' "improved" gun refers to the narrower spot of section 9.1; that assignment is an assumption (C).

### 8.1 Mask pitches: reference values for unpublished tubes

Consumer TV makers rarely published mask pitch.

| Tube class | Reference values | Source | Conf. |
| --- | --- | --- | --- |
| 27" curved Trinitron | 0.75 mm (later 27" curved Trinitron, KV-27S46); 0.73 mm (27" "fine pitch" PVM-2530) | [W-CRTDB] | C |
| 27" slot mask | 0.87 mm (Samsung, e.g. Panasonic CT-27G6); 0.80 mm (Hitachi 27CX01B) | [W-CRTDB] | C |
| 19" arcade (Wells-Gardner K7000; Zenith tubes varied) | 0.74 mm (A48ACB32X), 0.81 mm (A48ACB02X) | [W-CRTDB] | C |
| 29" Nanao MS-2932 (Sega Naomi cabinets), Toshiba A68KJU96X | not published; related A68KZN696X (MS-2930/2931): slot, 0.80–0.96 mm horizontal, 0.75 mm vertical (NEC 4PG page) | [W-CRTDB] | D |

---

## 9. The tube

### 9.1 Electron beam spot size

**Measured spot sizes, 27-inch 110° tube (27V110°), centre of screen, 4 mA beam current, full width at 5 % of peak current density** [P-EP0443582] (RCA Thomson Licensing; priority US 07/483,487, 1990-02-22), re-read 2026-12:

| Gun | Width × height |
| --- | --- |
| Prior-art gun (rectangular G4 apertures) | 2.30 × 3.49 mm |
| Embodiment 1 (race-track recesses) | about 2.5 × 4.2 mm |
| Embodiment 2 (slotted electrodes; 103.2 V cathode drive, 7650 V focus) | about 2.26 × 3.68 mm |
| Embodiment 3 (race-track recesses in G3/G5) | 1.94 × 3.44 mm |
| Embodiment 4 (rectangular slots in G4; 103.2 V drive, 7700 V focus) | about 1.96 × 3.49 mm |

- The prior-art gun stands for a typical late-1980s TV gun; embodiment 3 for an improved one.
- For a Gaussian, the full width at 5 % of peak is 2√(2 ln 20) σ = 4.895 σ.
- A 27" tube has a visible height of about 405.6 mm; with about 225 visible lines per field the line spacing is 1.80 mm. In units of line spacing: prior art σ = 0.26 (wide) × 0.40 (tall); embodiment 3 σ = 0.22 × 0.39 (Appendix A.7).
- The spot is taller than wide by design, to offset the extra vertical focusing of the self-converging yoke.
- The patent does not say whether 4 mA is one gun or all three: sizes may be off by about ±20 % for that reason.

**Spot size against current, low-current range** [P-5814930] (Hitachi, filed 1997-05-27, granted 1998-09-29; 51 cm and 46 cm monitor tubes, 0.25–0.28 mm mask pitch), re-read 2026-12:

| Beam current | Spot size |
| --- | --- |
| 100 µA | 0.45 mm |
| 300 µA | 0.57 mm |
| 500 µA | 0.70 mm |

The same patent describes [moiré](#gl-moire) between the mask and the scan lines when the spot gets too small, mainly at low current.

**Growth with current.** Space charge limits the current that fits through a spot to grow as the 8/3 power of its size (Morrell et al., RCA, 1974 [B-MORRELL]), so the size grows as the 3/8 power of current. Current is proportional to light from that gun:

```
σ(L) = σ_white × max(L^(3/8), m)
```

The floor m is not documented for TV tubes. The Hitachi data above give 0.45/0.70 = 0.64 from 100 to 500 µA, where the 3/8 law predicts (1/5)^(3/8) = 0.55: the law already overestimates shrinkage at low current. A floor of about 0.35 of the white size was used as an estimate (D). It is a free parameter, not a measured property of any tube, and a simulation should expose it as experimental.

Resulting gap between 240p lines, for vertical σ = 0.39 lines at white (Appendix A.8):

| Light L | 1.00 | 0.50 | 0.25 | 0.10 |
| --- | --- | --- | --- | --- |
| Gap (dip between lines as a fraction of the peak) | 18 % | 50 % | 80 % | 98 % |

**Context.** Making the spot larger hides the lines at the cost of vertical resolution; this trade-off is discussed in BBC Engineering Monograph 45 (1962) [B-BBC45].

**Shape of the spot.** The Gaussian above is a convenience, not a measurement:

- Real spots have a bright core and a dim, wide halo. Hitachi engineers who measured colour-CRT beam profiles at six screen points for each of the three guns found that two levels, 3 % of peak (the halo) and 30 % of peak (the core), predicted inspectors' focus ratings; a single width did not [B-ASANO1995]. A one-σ model describes the core only.
- How wide a "line" is depends on the profile. IBM noted that the shrinking-raster method gives the width at about 60 % of peak for a Gaussian spot, but anywhere from 50 to 85 % of peak on shadow-mask tubes, whose spots are not Gaussian [P-4408163].
- The spot changes over the screen. Hitachi describes a round spot at the centre, a laterally stretched spot with halo at the left and right edges, a sideways bulge with halo at the top and bottom, and a larger, rotated spot with halo in the corners [P-5461278]; Samsung's dynamic-focus gun was designed against the core-plus-halo spot that the deflection field produces toward the periphery [P-5523648].
- The three guns of an in-line gun are not identical: the outer two are off the tube axis and see the deflection field differently. No per-gun spot sizes for consumer tubes were found.

No halo amplitudes or edge spot sizes for a consumer TV tube were found. A model that adds a second, wide component of a few per cent of the core's energy, and lets the spot grow toward the edges, would be closer to a real tube; its numbers would be estimates (D).

**A design rule linking spot and mask.** Rockwell's US 4,853,592 (L. R. Strathman; filed 1988-03-10, granted 1989-08-01) [P-4853592] models the beam as Gaussian, J = exp(−12 (r/d)²) with d the diameter at 5 % of the centre current density, and states that the 5 % diameter is about twice the 50 % diameter (a Gaussian gives 2.08); that on shadow-mask tubes the width at 50 % should not be smaller than the mask pitch (1.1 to 1.2 times the pitch for text); and that the spot at 50 % should not subtend less than 1 minute of arc, nor the spot at 5 % less than 2. The 27" spots of this section meet the mask rule: their widths at 50 % are 1.11 mm (prior art) and 0.93 mm (embodiment 3), 1.1 to 1.5 times the 0.75–0.87 mm pitches of section 8.1 (Appendix A.19).

**PC monitors.** Makers set the spot by a rule: spot width at 50 % ([FWHM](#gl-fwhm)) divided by the pixel spacing at the design resolution, the resolution-addressability ratio ([RAR](#gl-rar)). [NIDL](#gl-nidl) measured twelve 1990s monitors at 1.0 to 2.1 at the centre, with typical displays set to 1.2–1.3 [R-NIDL-RAR] (transcribed). A value of 1.3 gives FWHM = 1.3 × visible width / design horizontal pixels; σ = FWHM / 2.3548.

### 9.2 Scan velocity modulation

| Quantity | Value | Kind | Source | Conf. |
| --- | --- | --- | --- | --- |
| Coil sensitivity | about 1.7 mm of deflection per ampere ("at least 1.7 mm per ampere" in a claim) | Patent, re-read 2026-12 | [P-5223769] | B |
| Maximum coil current | about 1.3 A | same | same | B |
| Maximum deflection | about 2.2 mm, on a 34" 16:9 tube | same | same | B |
| Coil | about 0.15 Ω, 1.8 µH; windings about 6 turns, 42 × 25 mm | same | same | B |
| Maximum time shift | 2.2 mm on a 753 mm wide picture = 0.15 µs of a 52.6 µs line; the same 2.2 mm on a 27" 4:3 picture (549 mm wide) would be 0.21 µs | Derived (Appendix A.9) | — | C |
| Test current, Matsushita SVM coil patent | 0.8 A constant per coil; ferrite rings give 1.2× (NiZn) to 1.5× (MgZn) the effect of an air core over 1–5 MHz; spot measured by cutting the lowest 5 % of the luminance peak | Patent, re-read | [P-7012360] | B |
| SVM reduction toward the screen edges | up to 50 % horizontally and 20 % vertically from the centre value, on a 35" 4:3 flat screen | Patent, re-read | [P-5600381] | B |
| SVM signal frequency range | generally 1 to 3 MHz | Patent, re-read | [P-4641195] | B |
| Trap before the differentiator (Philips) | band-stop at the chroma subcarrier, depth about the "reserve", a factor of 2 (−6 dB); practical range −3 to −9 dB; compensating delays of about 70 ns in each colour path | Patent, re-read | [P-5619279] | B |
| Level options | one Sanyo set offers 4 SVM levels in its service menu; some sets disabled SVM when sharpness was lowered | Service manuals (transcribed) | — | C |

**Corrections to earlier notes** (section 13.2): a "1 to 3 mm/A" range attributed to an RCA patent, a "±0.29 MHz" trap width and a "±30 ns" alignment tolerance attributed to Philips' US 5,619,279, and a "1.4 A peak to peak" current attributed to Thomson could not be found in the patents checked. The values above replace them.

**Source of the coil figures.** The coil data come from US 5,223,769, *Scan velocity modulation apparatus* (Videocolor S.A.; inventors B. Priere, J.-P. Fourche and A. Dossot; priority EP 90403183, 1990-11-09; granted 1993-06-29) [P-5223769], written for a "34 V" 16:9 tube. A blog also reproduces the patent text, without its number [W-THOMSON-29DF45E]. They describe one maker's coil; other makers' coils may have been stronger or weaker.

**Mechanism.** The SVM coil is fed with the time derivative of luma. On a dark-to-bright edge the beam slows down on the bright side and speeds up on the dark side, so bright areas become narrower and brighter and edges steeper. Light is redistributed, not added.

### 9.3 Masks

**Slot ([shadow](#gl-shadow)) mask geometry, re-read 2026-12:**

| Quantity | Value | Source |
| --- | --- | --- |
| Vertical slot pitch, conventional tubes | typically 0.6 to 1.0 mm (the patent itself claims 0.2–0.5 mm for monitors, 0.2–0.28 mm for 15") | [P-6570310] (NEC, granted 2003-05-27) |
| Bridge (vertical length), that patent | 0.02–0.08 mm claimed; 0.1 mm in tests | [P-6570310] |
| Neighbouring columns | offset vertically by half the vertical pitch | [P-6570310] |
| Horizontal pitch, slot width (first embodiment) | 0.65 mm; slot 0.175 mm | [P-6570310] |
| Bridge / vertical pitch, related art | 0.149 / 0.595 mm = 0.25; 0.142 / 0.595 mm = 0.24 | [P-6781301] (LG Philips Displays, granted 2004-08-24), Table 2 |
| Bridge / vertical pitch, embodiments | 0.149 / 0.720 = 0.21; 0.120 / 0.595 = 0.20; claimed range 0.16–0.23, preferred [bridge](#gl-bridge) 0.10–0.14 mm | [P-6781301] |
| Example 18" tube (490 slots across, centre) | slot width 0.195 mm, horizontal pitch 0.7 mm, vertical pitch 0.9 mm, bridge 0.13 mm | [P-4186326] (Matsushita, granted 1980-01-29) |
| Rule against moiré | vertical slot pitch ≈ 8/(2n − 1) times the scan-line pitch (n integer: 8, 8/3, 8/5, 8/7…) | [P-4186326] |

A representative TV slot mask for simulation: 0.75 mm vertical pitch (the measured vertical pitch of the Nanao MS-2930's tube), bridge 0.2 of the pitch, half-pitch offset (Assumed, C).

**Phosphor and [black matrix](#gl-blackmatrix) (stripe screens), re-read 2026-12:**

| Quantity | Value | Source |
| --- | --- | --- |
| Phosphor stripe width : black matrix width, conventional | about 3 : 2 | [P-5682079] (LG Electronics, Korean priority 1994) |
| Example | black matrix about 90 µm; phosphor stripes 160 µm each (conventional) | [P-5682079] |
| Flat 29" tube, centre | phosphor 150 µm, black matrix 103 µm | [P-6972515] (LG Philips Displays) |
| Same tube, edge | phosphor 210 µm, black matrix 185 µm | [P-6972515] |

Phosphor therefore covers roughly 60 % of each third of a [triad](#gl-triad) at the centre.

**Dot (delta) masks.** In a regular triangular arrangement the horizontal aperture pitch equals √3 times the vertical pitch (Pmh = √3 Pmv) [P-6486596] (Hitachi, granted 2002-11-26). Hitachi's US 6,342,759 defines the diagonal pitch as Pd = √(Ph² + Pv²) between same-colour dots in adjacent rows [P-6342759]. The monitor-trade convention quotes "dot pitch" as that diagonal distance and a horizontal pitch of 0.866 × dot pitch (for example 0.28 mm → 0.24 mm); neither patent states the 0.866 figure, so it is recorded as an industry convention (C).

**Trinitron damper wires.** Aperture grilles were held by one or two thin horizontal wires (two on larger tubes), visible as faint lines. Their exact positions were not documented here.

### 9.4 Phosphors: fast decay

P22 is not one material. It is the JEDEC designation for the group of red, green and blue phosphors used in colour picture tubes, and the materials behind it changed over the decades. Each curve in this document is tied to a formulation.

**Early P22 (RCA, 1961)** [R-RCA-TPM1508A], read 2026-12, page 8, time to decay to 10 % of initial brightness:

| Type | Blue | Green | Red |
| --- | --- | --- | --- |
| Sulfide–silicate–phosphate | ZnS:Ag, 22 µs | Zn₂SiO₄:Mn, 25 ms | Zn₃(PO₄)₂:Mn, 28 ms |
| All-sulfide (introduced 1960) | ZnS:Ag, 22 µs | (Zn,Cd)S:Ag, 60 µs | (Zn,Cd)S:Ag, 60 µs |

The 25–28 ms silicate and phosphate phosphors smeared moving pictures; the all-sulfide screen replaced them from late 1960 with higher brightness and shorter persistence [R-RCA-COLOR]. Neither 1961 formulation is what the consoles of this document were seen on.

**Rare-earth P22 (late 1960s onward; the tubes of the 1980s–2000s)**: red Y₂O₂S:Eu (europium-doped yttrium oxysulfide), green ZnS:Cu,Al, blue ZnS:Ag. These are the materials named in the Sony patent of section 9.5. Their fast decay, from secondary tables:

| Phosphor | Composition | Decay to 10 % | Shape | Source | Conf. |
| --- | --- | --- | --- | --- | --- |
| Red | Y₂O₂S:Eu | about 850 µs (a few hundred µs to 1 ms by blend) | exponential | [W-EPANORAMA], [D-NICHIA] (transcribed) | C |
| Green | ZnS:Cu,Al (some blends with Au) | about 35 µs | fast drop and long tail | same | C |
| Blue | ZnS:Ag | about 0.2 µs | fast drop and long tail | same | C |

Sources do not always say whether a time is to 10 % or to 1/e, and exact values depend on the activator concentrations each maker used. The red value can be cross-checked against the Sony patent's time to fall to 1/100 (1.9 ms, section 9.5): an exponential reaching 10 % at 850 µs reaches 1 % at 1.70 ms, 11 % short of it (Appendix A.10). The green and blue "time to 10 %" values describe the first microseconds only; their slow tail is the separate phenomenon of section 9.5.

**Cross-check from vision science.** A study of display timing for vision experiments quotes 1.5 to 6 ms to 10 % for P22 (from Sherr, 1993), describes the decay as exponential at first and then following a power law, and shows the red channel of an Iiyama HM204DT monitor reaching full light about 0.18 ms after the beam and falling to zero within 2 ms [B-ELZE2010]. The red measurement agrees with the 850 µs and 1.9 ms above, and the exponential-then-power-law shape is the split between this section and section 9.5. The 1.5–6 ms range is far longer than the green and blue times above; it probably describes a different quantity (the light of an area including the start of the slow tail) or older formulations, and is not used (C).

Suggested curves (Appendix A.10):

```
red:          I(t) = exp(−t / τR),            τR = 850 µs / ln 10 = 369 µs
green, blue:  I(t) = 1 / (1 + t/t0)^2,         t0 = t10 / (√10 − 1)  (16.2 µs green, 0.09 µs blue)
```

At five line periods (318 µs) after the beam passes, red keeps 42 % and green 0.2 %: the moving spot leaves a short trail that ends in red.

### 9.5 Phosphors: long afterglow

**Sony, US 5,825,124, "Cathode-ray tube having activated green and blue phosphors"** (inventors Ohno, Kusunoki, Takayanagi, Ihara; Japanese priority 1995-03-23, filed 1996-03-21, granted 1998-10-20), Table 1, afterglow relative to peak, re-read 2026-12 [P-5825124]:

| Phosphor | Time to fall to 1/100 (column header; the text says 1/1000) | 8 ms | 16 ms |
| --- | --- | --- | --- |
| Red, Y₂O₂S:Eu | 1.9 ms | 0.25 % | 0 % |
| Green, ZnS:Cu,Al | 7.5 ms | 0.95 % | 0.6 % |
| Blue, ZnS:Ag | 7.0 ms | 0.9 % | 0.5 % |

The patent aims at 0.5 % or less at 8 ms for 120 Hz displays, by adding nickel. Its Tables 2 and 3 give the 8 ms afterglow against nickel content:

| Ni ([ppm](#gl-ppm)) | Green ZnS:Cu,Al at 8 ms | Blue ZnS:Ag at 8 ms |
| --- | --- | --- |
| 0 | 0.966 % | 0.885 % |
| 1 | — | 0.541 % |
| 1.75 | 0.553 % | — |
| 2 | 0.220 % | 0.295 % |
| 3 | — | 0.100 % |
| 3.5 | 0.162 % | — |
| 5 | 0.071 % | 0.060 % |
| 10 | 0.072 % | 0.052 % |

Relative luminance falls to 43 % (green) and 39 % (blue) at the highest nickel content. The nickel was the patent's proposed improvement for 120 Hz tubes; this document uses only the 0 ppm (untreated) values, the patent's own baseline for ordinary ZnS:Cu,Al and ZnS:Ag of the mid-1990s. Whether every maker's phosphors had the same tail is not known (C).

**Beyond 16 ms** no measurement was found. Assuming a power law through the two points (Assumed, D):

```
green: I(t) = 0.006 × (t / 16 ms)^(−0.66)
blue:  I(t) = 0.005 × (t / 16 ms)^(−0.85)
```

The exponents are log(I8/I16) / log 2 (Appendix A.11). A tail made to end near 1.5 s can be approximated, for frame-by-frame simulation, by four exponentials with τ = 15, 60, 240 and 800 ms:

| Phosphor | a₁ (15 ms) | a₂ (60 ms) | a₃ (240 ms) | a₄ (800 ms) |
| --- | --- | --- | --- | --- |
| Green | 0.007433 | 0.003105 | 0.000077 | 0.001216 |
| Blue | 0.008222 | 0.002132 | 0.000294 | 0.000470 |

```
per frame of length T, for each term i:   y_i ← y_i × d_i + a_i × L × (1 − d_i),   d_i = exp(−T/τ_i)
displayed light:                           L' = L × (1 − Σ a_i) + Σ y_i
```

This conserves energy: a still picture is unchanged, and after a bright object disappears the residue is Σ aᵢ dᵢᵏ after k frames. Checked against the power law (Appendix A.11): within 6.5 % (green) and 7.4 % (blue) from 16 to 800 ms; 10 % and 7 % low at 1 s, and about 35 % low at 1.5 s, as intended. At 8 ms it gives 0.84 % and 0.74 %, 12–17 % below the patent; 8 ms is inside one 60 Hz frame and does not matter at that rate.

Visible result: behind a bright object that was lit for a few frames, about 0.4–0.5 % of its brightness remains (12 to 17 levels out of 255 on an 8-bit display after gamma encoding), falling to 1–5 levels in about 80 ms. It shows as a faint blue-green trail over dark backgrounds, for example behind the Rare logo in *Donkey Kong Country* on a Sony KV-27S42 over composite (Observed on video, C; the camera exaggerates low levels).

**Limits of the extrapolation.** Only two points are measured, at 8 and 16 ms, for one formulation in one patent. Everything later than 16 ms is a power law through those two points, chosen to end near 1.5 s. The real tail could fall faster (if one decay process dominates) or slower (if deep traps release charge for longer), and other makers' phosphors may differ by a factor of several. The visible part of the effect, the first 100 ms or so, therefore rests on two numbers (D).

### 9.6 Glass: halation

Light from the phosphor that enters the faceplate glass beyond the [critical angle](#gl-critical) is totally reflected at the outer surface and returns to the screen in a ring, where the phosphor scatters it forward again.

```
critical angle θc = arcsin(1/n) = 41.1°   (n = 1.52)
ring radius ρ(θ) = 2 t tan θ               (t = glass thickness)
ring light per unit area, θ > θc:  f(ρ) = 2 sin θ cos θ × T^(2/cos θ) / (2π ρ × dρ/dθ)
displayed light: L_out = (L + h × (f * L)) / (1 + h)
```

where T is the glass transmission per pass, h the halation fraction and `*` convolution. The normalisation keeps full white unchanged, and a small black area inside white receives h/(1 + h).

| Quantity | Value | Kind | Source | Conf. |
| --- | --- | --- | --- | --- |
| Halation h | 3.5 % ([IEC](#gl-iec) limit, small black square surrounded by white) | Standard (via NIDL reports) | [R-NIDL-F520] | C for TVs |
| Measured | 3.88 % on a 21" Sony GDM-F520 colour monitor; 1.8 % on a monochrome monitor | Measured | [R-NIDL-F520], [R-NIDL-DS2100] (transcribed) | B |
| Glass transmission classes | dark tint 40–50 %; semi-tint 50–60 %; clear 80–90 % (about 85 % preferred in that patent) | Patent, re-read | [P-6639346] (Samsung, granted 2003-10-28) | B |
| Glass thickness at centre | about 10 mm assumed for a 27" tube | Assumed | — | D |
| Ring start | 2 × 10 mm × tan 41.1° = 17.5 mm = 0.043 of a 27" picture height; about 80 % of the ring's light within 0.08 of picture height (with T = 0.55) | Derived | — | C |

No halation measurement of a consumer TV was found; the value may differ with glass thickness and tint.

**Sensitivity to the glass.** The ring crosses the glass twice at a slant, so its strength depends steeply on the transmission T. With the formula above, the light returned in the ring, as a fraction of the light sent into the glass, is 2.9 % for T = 0.45 (dark tint), 5.8 % for T = 0.55 and 27.8 % for T = 0.85 (clear): clear glass gives about five times the ring of semi-tint glass (Appendix A.16). Thickness moves the ring outward: it begins 14, 17.5 or 21 mm from the source for 8, 10 or 12 mm of glass. Curved faceplates were thicker at the edges than at the centre, and flat-face tubes used thicker glass again; neither the thickness profile nor the curvature is modelled here. The 3.5 % figure is a monitor limit, used only as a reference level for h, not as a property of TV tubes.

### 9.7 Beam current limiter

**RCA Licensing, US 5,313,294, "Beam current limiting arrangement having a peak amplitude responsive threshold"** (inventor Peter E. Haferl; priority 1990-03-20; granted 1994-05-17), re-read 2026-12 [P-5313294]:

| Quantity | Value |
| --- | --- |
| Average beam current limit, worked example | 1.4 mA |
| Peak-sensed current with a large white window | about 1.8 mA (about 25 % above average) |
| Peak limiter engages | about 2 mA summed cathode current |
| Threshold with a staircase pattern / highest-peak pattern | about 1 mA / about 0.7 mA |
| Another example | 2 mA average threshold ↔ 2.6 mA peak threshold |
| Time constants | not stated |

**RCA, US 4,514,659** (inventor Hsing-Yao Chen; filed 1982-03-04; granted 1985-04-30) [P-4514659], re-read 2026-12: commercial colour picture tubes generally operate at a peak beam current of 3.5 to 4.0 mA; colour display (monitor) tubes mostly under 150 µA.

Derived threshold in light units (Appendix A.12): with 4 mA at full white and 75 % of the frame time carrying picture, an average limit of 1.4 mA starts acting when average light exceeds 1.4 / (4 × 0.75) = 0.467 of full white, and then scales contrast by g = min(1, 0.467 / L̄), where L̄ is the mean of R, G and B light over the frame. The actual threshold depended on each set's contrast setting.

**Response time.** Sony's US 3,980,822, *Automatic brightness control circuit* (inventors T. Suzuki and M. Sato; priority 1973-02-28; granted 1976-09-14) [P-3980822], gives the time constant of an average-current limiter as normally 50 to 60 ms, three or four vertical periods, so that brief bright flashes pass unlimited. The same patent adds a second limiter with a time constant of about 50 µs and a much higher threshold, which acts only on large, sudden increases. This record uses 55 ms for the average limiter (C: one maker's statement of usual practice). The fast peak limiter is described but not modelled. The RCA patent above states no time constants.

Not covered: the brightness limiter that some sets used to raise black, and the interaction with the high-voltage supply. Under heavy beam current the anode voltage sags: the picture grows slightly ("breathing") and the spot widens. How much depended on each set's high-voltage regulation, and no figures were found.

---

## 10. PC and arcade monitors

| Monitor | Visible area | Design resolution | Spot FWHM (RAR 1.3) | Line pitch at 200 game lines | Bandwidth | Mask | Kind | Conf. |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| IBM 5153 (1983, CGA, [RGBI](#gl-rgbi), 15.7 kHz) | 244 × 183 mm (assumed, 12" class) | 640 | 0.50 mm | 200 lines at 0.92 mm (drawn once) | 16 MHz (assumed) | dot, 0.38 mm | Maker + assumed | C |
| IBM 5154 (1984, EGA) | assumed equal to 5153 | 640 × 350 | 0.50 mm | 200 lines at 0.92 mm (mode 1) | 14.318 / 16.257 MHz listed by IBM as "bandwidth" (these are dot clocks) | dot, 0.31 mm | Maker + assumed | C |
| IBM 8513 (1987, VGA) | 212 × 155 mm | 640 × 480 | 0.43 mm | 400 lines at 0.39 mm ([double scan](#gl-doublescan)) | 30 MHz (assumed) | dot, 0.28 mm; P22 | Maker + assumed | C |
| NEC MultiSync 3D (1990, 13") | 264 × 198 mm | 1024 × 768 | 0.34 mm | 400 lines at 0.50 mm | 45 MHz | dot, 0.28 mm | Maker | B |
| Sony Multiscan 15sf (1994, Trinitron) | 285 × 213 mm | 1024 × 768 | 0.36 mm | 400 lines at 0.53 mm | 60 MHz (assumed) | aperture grille, 0.25 mm | Maker + assumed | C |
| Wells-Gardner K7000 (19" arcade, 15 kHz) | — | — | as a TV tube (arcade monitors used TV tubes) | — | 12 MHz typical (−3 dB); rise time under 50 ns; 15.1–16.8 kHz; P22; RGB input only | slot, 0.74–0.81 mm (Zenith tubes) | Manual (transcribed) | B |
| Nanao MS-2932 (29", Sega Naomi, 31 kHz) | 520 × 390 mm (assumed) | 640 × 480 | 1.3 × pixel pitch | — | 30 MHz (assumed); VGA timing 25.175 MHz (assumed) | slot, see 8.1 | Assumed | D |

Sources: [M-IBM], [M-WG-K7000], [W-CRTDB]. Gap between lines at full white, from the spot and line pitch above: 81 % on the 5153 and 5154 at 200 lines, 5 % on the 8513 at 400 lines, 56 % on the NEC and Sony at 400 lines; at 480 lines, 32 % on the NEC and Sony and 1 % on the 8513. A monitor built for higher resolution than the game shows the lines more.

**Monitor phosphors and glass.** Philips M34EAQ monitor tube: red (0.635, 0.340), green (0.315, 0.600), blue (0.150, 0.060) [D-M34EAQ] (transcribed), close to SMPTE C; white 9300 K + 27 MPCD. Halation as section 9.6 with dark glass (46 %). No data were found for a monitor's current limiter.

**Arcade notes.** Vertical games were played on a monitor mounted on its side, so scan lines ran vertically on the player's screen. On the 29" Naomi tube the slot rows (0.75 mm) are close to the line spacing at 480 lines (about 0.81 mm over 390 mm), so vertical moiré is possible on the real tube.

---

## 11. Viewing conditions and perception

How the picture was seen depends on the eye and the distance as much as on the set. This section collects what is documented about both; section 12 compares the record with photographs.

### 11.1 Resolution of the eye

- **Upper limit.** Patterns finer than about 60 [cycles per degree](#gl-cpd) of visual angle cannot be seen; sensitivity is lower again below about 4 cycles per degree [W-WATSON-VIS].
- **Conventional acuity.** Normal (6/6, 20/20) vision resolves letters whose strokes subtend 1 minute of arc [W-WEBVISION-ACUITY].
- **Recent measurement.** A 2024 study with a high-quality display found the foveal limit at about 94 pixels per degree (47 cycles per degree) for black-and-white patterns and 89 for red–green patterns, and lower for a third colour direction [B-ASHRAF2025]. Colour detail is resolved less finely than luminance detail, which is what allowed television to send chroma in a narrower band.
- **Optics.** The [line spread function](#gl-lsf) of the eye is given by Westheimer (1986) [B-WESTHEIMER].

### 11.2 Viewing distance

Television standards express viewing distance in picture heights, written H (in this section only; elsewhere in this record H is the line period). ITU-R BT.1127 characterises standard-definition (525- and 625-line) systems by a viewing distance of 6 H [S-BT1127]; ITU-R BT.500, the method for subjective picture tests, asks for the "preferred viewing distance", an empirical curve of the distance viewers choose for each screen size [S-BT500]. A 27" 4:3 tube has a picture about 411 mm high (0.6 of the diagonal), so 6 H is about 2.5 m.

### 11.3 Scan lines in visual angle

The line structure is a grating with one cycle per line. Its frequency in cycles per degree, for a 27" 4:3 tube (Appendix A.17):

| Distance | 240 lines in the picture height | 288 lines in the picture height |
| --- | --- | --- |
| 6 H (2.47 m) | 25.2 per degree | 30.2 per degree |
| 4 H (1.65 m) | 16.8 per degree | 20.2 per degree |
| 2 H (0.82 m) | 8.5 per degree | 10.3 per degree |

At 6 H the line structure lies inside the visible range but well above the frequencies where the eye is most sensitive, and in bright areas, where the gaps between lines are small (section 9.1), it reads as texture. At 2 H it falls near the eye's most sensitive range and the lines are plain. This is why a set looked smoother from the couch than from close up. The reasoning is qualitative: no measurement of how visible CRT scan lines were at given distances and brightness was found (C).

### 11.4 Adaptation and the display used for viewing now

| Quantity | Value | Kind | Source | Conf. |
| --- | --- | --- | --- | --- |
| Angle per scan line, 27" TV at 2.3 m | 2.7 [arc minutes](#gl-arcmin) | Derived | — | B |
| Adaptation to a 9300 K white in a dim room | about 1–2 minutes | Assumed | — | C |
| Typical modern LCD black in a dark room | a few tenths of cd/m², lighter than a CRT's | General knowledge | — | C |

A CRT was seen from a distance at which the beam spot was near the eye's resolution. Reproducing the impression on a different display means either matching the angular size of the picture, or accepting that, seen closer, the scan lines and spot show more than they did from the couch.

---

## 12. Observations from real sets

These are comparisons against photographs, useful as checks. Photographs are limited evidence: cameras lift shadows, and clipped highlights hide line gaps and glow.

### 12.1 Sony WEGA KV-27FS210, single-chip Super NES (*Super Ghouls'n Ghosts*)

- **Y/C separator.** Notch, 2-line and 3-line combs barely change the rainbow in the grass; the excess colour detail is set by chroma bandwidth instead.
- **Chroma bandwidth.** Fine colour detail in the grass relative to RGB: ×0.8 on the real set over S-Video. A two-pole chroma filter gives ×0.84 at 0.8 MHz and ×1.1 at 1.3 MHz. Supports about 0.8 MHz.
- **Decoder axes.** Over S-Video and RGB, standard axes reproduce the colours with half the error of the CXA2025AS US axes.
- **Hue.** All colour appears rotated about 12° toward red over S-Video. The cause (tint setting, chip, or the console's encoder) could not be separated.

### 12.2 Same set: black level

Fraction of white measured in three areas:

| Area | Decoder with 7.5 IRE setup | Without setup | Real set |
| --- | --- | --- | --- |
| Dirt | 52 % | 64 % | 68 % |
| Large trunk | 35 % | 48 % | 60 % |
| Background trees | 5 % | 10 % | 27 % |

The remaining gap in dark areas is attributed mainly to the camera lifting shadows.

### 12.3 RGB-modified Sony KV-27S22

Photographs published with an RGB modification guide [W-SUNTHAR-27S22] (*Super Mario World*, *Super Metroid*, *Mega Man X*, *Sonic*) match a simulation with this document's data in colours, scan lines and [overscan](#gl-overscan). Two differences remain: the real set looks sharper horizontally over RGB (the RGB input bandwidth is unknown, section 5), and the photographs' whites are clipped (254 of 255), so line gaps and glow cannot be measured from them.

### 12.4 Colorimeter measurements of consumer sets

One collector measured his own sets with a colorimeter (a used X-Rite i1Display 2) and published the numbers [F-PANTS-COLORIMETER]. Each set is one sample, measured through its own picture settings; the values are not factory specifications.

| Set (year) | Red (x, y) | Green (x, y) | Blue (x, y) | White | Notes |
| --- | --- | --- | --- | --- | --- |
| RCA ColorTrak Remote E13169GM (1989) | 0.599, 0.356 | 0.304, 0.594 | 0.153, 0.066 | about 9300 K (0.280, 0.295) | No comb filter. Demodulation relative to B − Y: R − Y about 97° × 0.90 and G − Y about 257° × 0.30 from the published phase offsets (R − Y 54.5°, G − Y 214.6°, B − Y 317.5°, measured from I); the post's text says about 237° for G − Y (section 7.2). Grayscale exponent about 2.1 as measured. |
| Panasonic CT-36D30B (2000) | 0.642, 0.340 | 0.295, 0.608 | 0.148, 0.067 | normal about 9800 K (0.280, 0.292); warm about 7100 K (0.306, 0.315); cool about 14 400 K (0.261, 0.274) | Comb filter, probably adaptive. |
| Toshiba FST Blackstripe CF2005 (1985) | 0.639, 0.341 | 0.303, 0.611 | 0.144, 0.070 | about 8300 K (estimated) | Grayscale fitted piecewise with exponents 2.36, 1.68 and 1.4. |

What they show: the factory whites were well above D65 even on the "warm" setting of a 2000 set, which supports the 9300 K default of this record and extends the range of section 13.5; the 1985 and 2000 phosphors lie within about 0.01 of SMPTE C, while the 1989 RCA's red (0.599, 0.356) is noticeably more orange; and the RCA's measured demodulation axes fall among the datasheet values of section 7.2. Colorimeters of this kind are not designed for CRTs and may drift; the confidence is C.

---

## 13. Gaps, corrections and wanted measurements

### 13.1 Weakest values

| Value | Section | What would settle it |
| --- | --- | --- |
| Minimum spot size at low current, TV tubes | 9.1 | Macro photographs of single scan lines at several grey levels on a 27" TV, with a scale and no clipping |
| SVM displacement on consumer 4:3 sets | 9.2 | Macro photograph of a thin white line on black, SVM on and off, on a set that can switch it |
| Beam current limiter time constant | 9.7 | Photodiode on a small grey patch while a large white area switches on and off |
| Halation on consumer TVs | 9.6 | IEC-style test (small black square in white) on a TV with a calibrated camera |
| Afterglow beyond 16 ms | 9.5 | Photodiode or high-speed camera on full green and full blue fields switched to black, 16 ms to 1 s |
| RGB input bandwidth of jungle chips | 5 | Frequency sweep into the RGB inputs of a modified set |
| Mask pitch of consumer tubes | 8, 8.1 | Macro photographs with a ruler in frame, or tube datasheets |
| Studio monitor chroma bandwidth | 5 | Service manual, or a multiburst pattern over composite |
| CXA1645 YTRAP pin source impedance | 3.3 | Measurement on a board, or a datasheet revision that lists it |
| Which trap Sega and Sony fitted on Saturn and PlayStation boards | 3.3 | A readable board schematic or a measurement of the parts |
| Notch trap width of ±0.31 MHz | 6.1 | Identify the patent it came from, or take a jungle-chip datasheet value |

### 13.2 Corrections to earlier notes

| Earlier note | Finding |
| --- | --- |
| SVM coil sensitivity "1–3 mm/A" from an RCA patent | Not found in the patents checked (US 4,641,195 is Hitachi's and gives no such figure; US 5,600,381 is Thomson's, also none). The documented figure is about 1.7 mm/A (Thomson, via [W-THOMSON-29DF45E]). |
| SVM coil current "1.4 A peak to peak" (Thomson) | The documented figure is a maximum of about 1.3 A for about 2.2 mm deflection on a 34" 16:9 tube. US 7,012,360 (Matsushita) used 0.8 A per coil as a test current. |
| Philips SVM trap "±0.29 MHz" and coil/video alignment "±30 ns" (US 5,619,279) | Neither figure is in that patent. It gives the trap depth (about −6 dB, range −3 to −9 dB) and compensating delays of about 70 ns per colour path. |
| CXA1645 YTRAP "1.5 kΩ pin input resistance" | 1.5 kΩ belongs to the SYNC IN pin; the YTRAP source impedance is not given. The datasheet also offers a single 30–68 pF capacitor as an alternative trap. |
| Beam current limiter patent US 5,313,294 attributed to Thomson | Assignee is RCA Licensing Corp (inventor P. E. Haferl). RCA's consumer business belonged to Thomson by then, which explains the earlier label. |
| Slot mask related art "0.142 mm bridge on 0.600 mm pitch" | The pitch is 0.595 mm (ratio 0.24). |
| Dot-mask horizontal pitch 0.866 × stated pitch "from patents US 6,342,759 and US 6,486,596" | Neither patent states 0.866. It is a monitor-trade convention; the patents give Pd = √(Ph² + Pv²) and Pmh = √3 Pmv. |
| EP 0443582 "improved gun" | It is the patent's embodiment 3; the patent shows four embodiments (all listed in 9.1). |
| Afterglow fit "within about 5 % between 16 ms and 1 s" | Within 6.5–7.4 % up to 800 ms; 7–10 % low at 1 s. |
| Line-gap table 17 / 49 / 80 / 98 % | Recomputed 18 / 50 / 80 / 98 % (rounding of σ). |

### 13.3 Missing primary citations

- PC Engine lines per frame (262 or 263); the master-clock count per line is now sourced (section 3.1).
- Saturn: a hardware document giving the 427-dot line of the 320 mode; section 3.1 cites capture-device settings and Sega's own advice instead.
- Mega Drive model 1: the capture to which the 100 µH / 18 pF trap was fitted.
- Datasheets transcribed without a recorded URL or revision: Philips TDA837x/884x, Panasonic AN5308NK and AN5192K, NTE1890, Philips TDA9885 and TDA9808, NJM2542, EPCOS M3654K and M3568M, Philips M34EAQ, Wells-Gardner K7000 manual, IBM monitor references, Sony CPD-1304 manual.
- The IEC standard number for the halation test.
- Page and table locations for transcribed values, and SHA-256 fingerprints of the PDFs that were read (not possible where this document was prepared).
- Halo amplitude and edge spot sizes of a consumer TV tube (section 9.1).
- Measured phosphor decay curves of colour CRTs from the vision-science literature (for example Vingrys and King-Smith, 1986, cited by [B-ELZE2010]), to replace the two-point extrapolation of section 9.5.
- Glass thickness profile and transmission of specific TV tubes (section 9.6).
- The photographs of the WEGA KV-27FS210 (section 12) and the KV-27S42 video (section 9.5) are not public.

### 13.4 Outside the scope on purpose

PAL and SECAM; the adaptive logic of comb filters beyond the one published example; geometry, convergence and edge focus errors; unit-to-unit encoder spread; chromatic adaptation in lit rooms.

### 13.5 Parameter register with uncertainty

Every value in this document that rests on an assumption, an estimate, or a single sample taken as typical, with the range that the evidence allows. A simulation built from this document should expose these as adjustable parameters, with these ranges as their limits. "Evidence" gives the kind of support: standard, patent, datasheet, measurement of one unit, community documentation, derived, or assumed.

| Parameter | Value used | Plausible range or known spread | Evidence | Conf. | Section |
| --- | --- | --- | --- | --- | --- |
| Spot size at white, 27" tube | σ 0.22–0.26 wide × 0.39–0.40 tall (lines) | ±20 % (one gun or three at 4 mA); other tubes unknown | Patent, one tube | C | 9.1 |
| Spot growth with current | current^(3/8) | measured shrinkage is smaller: 0.64 against 0.55 from 100 to 500 µA | Theory + patent | C | 9.1 |
| Minimum spot at low current | 0.35 of white size | 0.25–0.65 (no data) | Assumed | D | 9.1 |
| Spot shape | Gaussian, same everywhere and for all guns | real spots have a halo (3 % level) and grow and rotate toward the edges | Simplification | D | 9.1 |
| Monitor spot RAR | 1.3 | 1.0–2.1 (twelve monitors); 1.2–1.3 typical | Measurement survey | C | 9.1, 10 |
| SVM maximum shift | 2.2 mm | one maker's coil; other coils unknown; 0.05–0.30 µs on a 27" picture | Patent, one maker | C | 9.2 |
| Chroma bandwidth | 0.8 MHz (consumer), 1.3 MHz (studio) | 0.5–1.5 MHz | Datasheet range; studio value unsourced | C / D | 5 |
| Luma bandwidth in receivers | 4.2 MHz | 3.0–4.2 MHz with a notch; RGB inputs wider | Broadcast limit | C | 5 |
| RGB input bandwidth of jungle chips | — | unknown | — | — | 5 |
| Notch band-pass and trap | 2–4 MHz; ±0.31 MHz | trap width and depth vary by set | Typical design; unidentified patent | C | 6.1 |
| Adaptive combs | modelled as plain combs | adaptive logic removes most artefacts on edges; one published logic (US 5,663,771) | Assumed (worst case) | D | 6.2 |
| Screen uniformity | uniform | 13 % to more than 20 % lower at the edges (monitors) | Survey of monitors | C | 13.6 |
| Peaking frequency and shape | f0 = 2.5 MHz; preshoot:overshoot 1:1 | 2–3.5 MHz | Assumed | D | 7.5 |
| CXA1645 trap source impedance | 1.5 kΩ | not documented; the 1.5 kΩ is the sync pin's | Assumed | D | 3.3 |
| Board trap values (Sega, Sony) | the datasheet's recommended values | unknown until a schematic is read | Assumed | D | 3.3 |
| Factory white | 9300 K + 27 MPCD | 6500–9800 K, to 14 400 K on "cool" settings (measured sets) | Industry practice; three measured sets | C | 2, 8, 12.4 |
| Primaries of consumer tubes | SMPTE C | Japanese tubes differed; measured US sets within about 0.01, one 1989 red more orange (0.599, 0.356) | Standard as proxy | C | 2 |
| Transfer function | BT.1886, γ = 2.4 | 2.2–2.8 in measured sets of the period | Standard | C | 7.6 |
| Halation h | 3.5 % | 1.8–3.9 % measured on monitors; scales about 0.5–5× with glass transmission | Monitor standard | C | 9.6 |
| Glass thickness and transmission | 10 mm; T = 0.55 | 8–16 mm (16 mm in a display design study [B-FLYNN1999]); T = 0.40–0.90 | Assumed within patent ranges | D | 9.6 |
| Limiter threshold | 1.4 mA average, 0.467 of full-white light | depends on each set's contrast setting | Patent example | C | 9.7 |
| Limiter time constant | 55 ms | 50–60 ms | Patent, statement of usual practice | C | 9.7 |
| Fast decay of rare-earth P22 | red 850 µs, green 35 µs, blue 0.2 µs to 10 % | to 10 % or to 1/e not always stated | Secondary tables | C | 9.4 |
| Afterglow beyond 16 ms | power law through the 8 and 16 ms points | could fall faster or slower by a factor of several | Extrapolation | D | 9.5 |
| NES chroma ACC factor | 0.712 | depends on how the set scaled the NES's square-wave burst | Derived from an assumption | C | 3.2 |
| Super NES 2-chip edges | 100 ns to the extremes, 330 ns to grey; 4c(1 − c) in between | one console measured; the shape in between is assumed | Measurement, one unit | C | 3.4 |
| Mask pitches of consumer tubes | values of similar tubes | ±20 % | Assumed | D | 8.1 |
| Slot-mask vertical pitch and bridge | 0.75 mm; 0.2 of pitch | 0.6–1.0 mm (NEC patent) | Patent ranges | C | 9.3 |

### 13.6 Limits of the models

The models in this record simplify the physics. What each one leaves out:

- **Beam spot**: Gaussian core only; no halo, no growth or rotation toward the edges, the same spot for all three guns (section 9.1). The minimum size at low current is an estimate.
- **Scan velocity modulation**: one coil's sensitivity, scaled by picture width; reduction toward the edges and the sets' level menus are not modelled (9.2).
- **Halation**: flat glass of uniform thickness and transmission; the amount h is a monitor limit (9.6).
- **Beam current limiter**: one average-current limiter with a single time constant; no fast peak limiter, no high-voltage sag or breathing (9.7).
- **Phosphors**: fast decay from secondary tables; the long afterglow is extrapolated from two points (9.4, 9.5).
- **Combs and decoders**: plain combs instead of adaptive ones; one chip's axes per set.
- **Screen uniformity**: not modelled. On monitors surveyed for vision research, luminance fell by 13 % (a Sony 17se) to more than 20 % toward the edges of the screen [B-BACH1997].

**Two kinds of error.** An *arithmetic* error is a wrong calculation or a mistyped number; the self-tests at the end of Appendix D.1 compare every derived value with the number printed in the text and stop if they disagree (they found one rounding error while this document was prepared, now corrected). A *physical* uncertainty is a limit of the evidence: a patent example taken as typical, a guessed time constant. Computation cannot reduce it; only measurement can. The ranges in section 13.5 are the physical uncertainties; Appendix E describes measurements that would narrow them.

---

## 14. Source catalogue

Each entry gives what is needed to find the source again without its link: author or assignee, title, date, document number. URLs are where it was read; "Archive" is an Internet Archive (web.archive.org) snapshot confirmed to exist. Patents can always be retrieved from their number at any patent office (USPTO, EPO Espacenet, Google Patents). US government reports ([DTIC](#gl-dtic)) can be retrieved from their accession number.

Copies: patents and US government reports are public documents and can be kept alongside this record. Datasheets, manuals and web pages are copyrighted; this record keeps the values they contain, not the documents.

### 14.1 Standards

- **[S-BT1127]** ITU-R Recommendation BT.1127 (1994), *Relative quality requirements of television broadcast systems*. Standard-definition (625/525-line) systems characterised by a viewing distance of 6 H. Read 2026-12. <https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.1127-0-199407-I!!PDF-E.pdf>
- **[S-BT500]** ITU-R Recommendation BT.500, *Methodology for the subjective assessment of the quality of television pictures* (editions -8, 1998, to -14, 2019). Viewing conditions: preferred viewing distance against screen size; maximum observation angle 30° for CRT displays. Read 2026-12. <https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.500-10-200003-S!!PDF-E.pdf>
- **[S-170M]** SMPTE ST 170M, *Composite Analog Video Signal — NTSC for Studio Applications*; with FCC rules 47 CFR 73.682. Subcarrier, line and field timing, setup, burst, YUV weighting. Status: standard knowledge.
- **[S-601]** ITU-R Recommendation BT.601, *Studio encoding parameters of digital television*. 13.5 MHz sampling, 858 samples per line.
- **[S-1886]** ITU-R Recommendation BT.1886 (03/2011), *Reference electro-optical transfer function for flat panel displays used in HDTV studio production*. L = a × max(V + b, 0)^2.4 with a and b set by Lw and Lb. Read 2026-12 (equation via the ITU text and the colour-science library's implementation). <https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.1886-0-201103-I!!PDF-E.pdf>

### 14.2 Patents (all re-read 2026-12 unless noted)

- **[P-5663771]** US 5,663,771, *Adaptive video comb filter with legalized output signals*. Raytheon Co.; D. L. Raby; filed 1996-06-13, granted 1997-09-02. Adaptive comb selection by comparing comb and band-pass chroma in magnitude and phase; NTSC and PAL. Read 2026-12. <https://patents.google.com/patent/US5663771A/en>
- **[P-4853592]** US 4,853,592, *Flat panel display having pixel spacing and luminance levels providing high resolution*. Rockwell International Corp.; L. R. Strathman; filed 1988-03-10, granted 1989-08-01. CRT spot rules: 5 % width about twice the 50 % width; 50 % width not below the shadow-mask pitch; 1 and 2 minutes of arc minimum. Read 2026-12. <https://patents.google.com/patent/US4853592>
- **[P-5223769]** US 5,223,769, *Scan velocity modulation apparatus*. Videocolor S.A.; B. Priere, J.-P. Fourche, A. Dossot; priority EP 90403183 (1990-11-09), filed 1991-11-01, granted 1993-06-29. SVM coil about 1.7 mm/A at the screen centre, about 1.3 A maximum, about 2.2 mm deflection; 0.15 Ω, 1.8 µH, about 6 turns per winding, 42 × 25 mm; for a "34 V" 16:9 tube. Read 2026-12. <https://patents.google.com/patent/US5223769>
- **[P-3980822]** US 3,980,822, *Automatic brightness control circuit*. Sony Corporation; T. Suzuki, M. Sato; priority 1973-02-28, granted 1976-09-14. Average-current limiter time constant normally 50–60 ms (three or four vertical periods); second limiter of about 50 µs with a much higher threshold. Read 2026-12. <https://patents.google.com/patent/US3980822A/en>
- **[P-4408163]** US 4,408,163, *Method and apparatus for determining beam dimensions at the screen of a shadow mask cathode-ray tube*. IBM; P. Burr, B. D. Chase, A. Paton, B. R. Sowter; priority 1979-12-07, granted 1983-10-04. Line width at about 60 % of peak for a Gaussian spot; 50–85 % on shadow-mask tubes. Read 2026-12. <https://patents.google.com/patent/US4408163>
- **[P-5461278]** US 5,461,278, *Electron gun and cathode-ray tube comprising the same*. Hitachi Ltd and Hitachi Device Engineering; M. Misono, A. Tsuruoka; filed 1993-11-22, granted 1995-10-24. Spot shape at the centre, edges and corners. Read 2026-12. <https://patents.google.com/patent/US5461278>
- **[P-5523648]** US 5,523,648, *Electron gun with dynamic focus*. Samsung Electron Devices; W.-J. Son, Y.-S. Kim; priority 1992-05-19, granted 1996-06-04. Core and halo of the spot toward the periphery. Read 2026-12. <https://patents.google.com/patent/US5523648>
- **[P-EP0443582]** EP 0 443 582 A2, *Color picture tube having an inline electron gun with an astigmatic prefocusing lens*. RCA Thomson Licensing Corporation; European application EP91102552, priority US 07/483,487 filed 1990-02-22. Spot sizes at 5 % of peak current density on a 27V 110° tube at 4 mA (section 9.1). <https://patents.google.com/patent/EP0443582A2/en>
- **[P-5814930]** US 5,814,930 A, *Color cathode ray tube*. Hitachi Ltd; K. Watanabe, S. Shirai, S. Kato, A. Tobe; filed 1997-05-27, granted 1998-09-29. Spot size against current; moiré. <https://patents.google.com/patent/US5814930A/en>
- **[P-4641195]** US 4,641,195 A, *Scanning speed modulating apparatus for television receiver*. Hitachi Ltd; F. Inoue, M. Eto, S. Shimaoka, N. Sakai; filed 1985-04-19, granted 1987-02-03. SVM signal range 1–3 MHz. <https://patents.google.com/patent/US4641195A/en>
- **[P-5600381]** US 5,600,381, *Scan velocity modulation circuit*. Thomson Consumer Electronics Inc.; D. F. Griepentrog; filed 1994-06-20, granted 1997-02-04. SVM reduction toward screen edges. <https://patents.google.com/patent/US5600381>
- **[P-5619279]** US 5,619,279 A, *Video circuit using scan velocity modulation*. U.S. Philips Corporation; P. Vacher, P. Vilard; priority 1994-10-26, filed 1995-10-23, granted 1997-04-08. Trap before the differentiator, about −6 dB; 70 ns compensating delays. <https://patents.google.com/patent/US5619279A/en>
- **[P-7012360]** US 7,012,360 B2, *Cathode ray tube apparatus having velocity modulation coil*. Matsushita Electric Industrial Co.; K. Iwasaki, K. Taniwa; priority 2003-03-20, filed 2004-03-16, granted 2006-03-14. SVM coil test conditions. <https://patents.google.com/patent/US7012360B2/en>
- **[P-5313294]** US 5,313,294, *Beam current limiting arrangement having a peak amplitude responsive threshold*. RCA Licensing Corp.; P. E. Haferl; priority 1990-03-20, filed 1991-03-19, granted 1994-05-17. Average and peak beam current limits. <https://patents.google.com/patent/US5313294>
- **[P-4514659]** US 4,514,659, *Inline electron gun for high resolution color display tube*. RCA Corporation; H.-Y. Chen; filed 1982-03-04, granted 1985-04-30. Peak beam current of TV tubes 3.5–4.0 mA. <https://patents.justia.com/patent/4514659>
- **[P-6639346]** US 6,639,346 B2, *CRT panel and a method for manufacturing the same*. Samsung Display Devices Co.; S.-R. Bae, J.-H. Park, Y.-H. Kim; filed 2001-05-01, granted 2003-10-28. Glass transmission classes. <https://patents.google.com/patent/US6639346B2/en>
- **[P-5825124]** US 5,825,124 A, *Cathode-ray tube having activated green and blue phosphors*. Sony Corporation; K. Ohno, T. Kusunoki, K. Takayanagi, M. Ihara; JP priority 1995-03-23 (JP 7-064416), filed 1996-03-21, granted 1998-10-20. Afterglow tables. <https://patents.google.com/patent/US5825124>
- **[P-6570310]** US 6,570,310 B1, *Shadow-mask type color cathode-ray tube*. NEC Corporation; N. Aibara; filed 1997-11-03 (continuation of a 1996 application), granted 2003-05-27. Slot mask pitches and offset. <https://patents.google.com/patent/US6570310>
- **[P-6781301]** US 6,781,301, *Cathode-ray tube*. LG Philips Displays Korea; H. Jeong; filed 2002-11-18, granted 2004-08-24. Bridge to pitch ratios (Table 2). <https://patents.google.com/patent/US6781301>
- **[P-4186326]** US 4,186,326, *Shadow mask having vertical pitch about 8/(2n−1) times horizontal pitch*. Matsushita Electronics Corp.; K. Hosokoshi; JP priority 1973-06-18, filed 1978-10-19, granted 1980-01-29. Example 18" slot mask; moiré rule. <https://patents.google.com/patent/US4186326>
- **[P-5682079]** US 5,682,079, *Phosphor layer structure of a CCRT*. LG Electronics; S. W. Kang; application 08/514,101, Korean priority 1994. Phosphor to black matrix 3:2. <https://patents.google.com/patent/US5682079>
- **[P-6972515]** US 6,972,515 B2, *Flat type color cathode ray tube*. LG Philips Displays Korea; H. Jeong; application 10/156,116, Korean priority 2001-12-19. Stripe and black matrix widths, 29" flat tube. <https://patents.google.com/patent/US6972515>
- **[P-6486596]** US 6,486,596, *Braun color cathode ray tube having shadow mask horizontal pitch novelty*. Hitachi Ltd; Y. Inoue, K. Tamura; filed 2000-08-23, granted 2002-11-26. Pmh = √3 Pmv. <https://patents.google.com/patent/US6486596>
- **[P-6342759]** US 6,342,759, *Color cathode ray tube having an improved phosphor screen*. Hitachi Ltd; N. Hosotani; filed 2000-04-13, granted 2002-01-29. Diagonal dot pitch definition. <https://patents.google.com/patent/US6342759>

### 14.3 Datasheets and manuals

- **[M-SATURN-VDP2]** Sega, *VDP2 User's Manual*, chapter 1 table 1.1 and chapter 2 table 2.1 (TV screen modes: normal graphic A 320 dots, B 352 dots; 256-line modes PAL only), as transcribed at infochunk.com. Read 2026-12. <https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p02_10.htm>
- **[M-SATURN-FAQ]** Sega Saturn developer FAQ, *Program in general*: rainbow colours on meshes in the 320-dot mode caused by interference between the dot period and the NTSC frequency; use the 352-dot mode. Read 2026-12. <https://www.infochunk.com/saturn/segahtml_en/faq/prog/p04_10.htm>
- **[D-CXA1645]** Sony CXA1645P/M, *RGB Encoder*, document code E93411A41-ST. Bar phases and amplitudes (p. 7), YTRAP (p. 13), SYNC IN input resistance (p. 3). Re-read 2026-12. <https://consolemods.org/wiki/images/1/10/CXA1645.pdf> — Archive: <http://web.archive.org/web/20260516102159/https://consolemods.org/wiki/images/1/10/CXA1645.pdf>. Also at <https://wiki.console5.com/tw/images/2/2f/CXA1645P-M.pdf> — Archive: <http://web.archive.org/web/20260516062536/https://wiki.console5.com/tw/images/2/2f/CXA1645P-M.pdf>
- **[D-CXA2025AS]** Sony CXA2025AS, *Y/C/RGB/Sync/Deflection for Color TV* (37 pages). Demodulation axes, sharpness, chroma trap. Transcribed. <https://www.alldatasheet.com/datasheet-pdf/pdf/46738/SONY/CXA2025AS.html> — a 2019-02-09 archive snapshot exists.
- **[D-TB1253AN]** Toshiba TB1253AN, *NTSC 1-chip (IF + VCD processor) IC*, revision 1, 2002-11-14, Japanese. Matrix table on p. 26. Re-read 2026-12. <https://cdn.sunthar.com/documents/shared/6ba60dee-f5af-44d4-a7ca-c068df2883c7-TOSHIBA_1253AN_DS_JP.pdf> — Archive: <http://web.archive.org/web/20260111191320/https://cdn.sunthar.com/documents/shared/6ba60dee-f5af-44d4-a7ca-c068df2883c7-TOSHIBA_1253AN_DS_JP.pdf>
- **[D-TDA4570]** Philips Semiconductors TDA4570, *NTSC decoder*, product specification, August 1986. 90° references (p. 2); (R−Y)/(B−Y) 0.79 (p. 6). Re-read 2026-12. <https://rcl-radio.ru/wp-content/uploads/2014/09/TDA4570.pdf> — Archive: <http://web.archive.org/web/20251016160150/http://rcl-radio.ru/wp-content/uploads/2014/09/TDA4570.pdf>
- **[D-NTE7150]** NTE Electronics NTE7150 (TV signal processor). Chroma demodulation bandwidth 0.5–1.5 MHz, typical 0.8 MHz. Transcribed. NTE closed in 2024; archive copy: <https://web.archive.org/web/2023/https://www.nteinc.com/specs/7100to7199/pdf/nte7150.pdf>
- **[D-LA7610]** Sanyo LA7625 / LA7626 datasheet, *Video, chroma and deflection circuit for color television sets*, ordering number EN 2289B: demodulation output ratios R−Y/B−Y 0.90 (0.81–0.98) and G−Y/B−Y 0.30 (0.24–0.38); angles 104° (96–112°) and −122° (−132 to −112°). Sanyo LA7615 datasheet (No. 5841): demodulation angle 104°. Checked 2026-12. <https://www.cieri.net/Documenti/Data%20Sheets/Radio%20and%20Video%20ICs/LA7625%20(Sanyo).pdf>
- **[D-LA76814]** Sanyo LA76814 datasheet (NTSC chroma block): R−Y/B−Y angle 105° (95–115°), ratio 0.90 (0.80–1.00); G−Y/B−Y ratio 0.30 (0.24–0.36). Checked 2026-12. <https://akizukidenshi.com/goodsaffix/la76814.pdf>
- **[D-TDA884X]** Philips TDA8375 / TDA884x family datasheet, US matrix (MAT = 1). Transcribed; URL not recorded.
- **[D-AN5308]** Panasonic AN5308NK datasheet. Transcribed; URL not recorded.
- **[D-TINT]** Panasonic AN5192K; NTE1890; Philips I²C-bus TV processors. Tint ranges. Transcribed; URLs not recorded.
- **[D-RFCHIPS]** Philips TDA9885 and TDA9808 (IF demodulators); New Japan Radio NJM2542; EPCOS M3654K and M3568M ([SAW](#gl-saw) IF filters); RF modulator datasheets. Transcribed; URLs not recorded.
- **[D-M34EAQ]** Philips M34EAQ colour monitor tube datasheet. Phosphor chromaticities. Transcribed; URL not recorded.
- **[D-NICHIA]** Nichia, colour CRT phosphor table ("CRT Phosphors" PDF). Transcribed. <https://curtpalme.com/forum_archived/CRT%20Phosphors.pdf> — **no archive snapshot found**.
- **[M-JVC-AV27D302]** JVC AV-27D302 service manual, service menu (page 8 on the hosting site). Transcribed. <https://www.manualslib.com/manual/772834/Jvc-Av-27d302.html?page=8> — an archive snapshot of the manual's first page (2025-10-05) exists.
- **[M-SONY-KV32FV16]** Sony KV-32FV16 / KV-36FS12 service manual. Comb types, FV 16:9 mode. Transcribed. <https://manualmachine.com/sony/kv32fv16/8526490-schematic>
- **[M-PANA-SF35]** Panasonic CT-27SF35W / CT-27XF35CW service manual, chassis AMEDP323; the schematic index lists a "Comb Filter" sheet. <https://archive.org/details/ct27sf35w>
- **[M-SONY-BVM]** Sony BVM-14F5U / 14F5E manual. "Super fine pitch" Trinitron, 0.30 mm. The Y/C separation menu offers TRAP/BPF, 2 LINES COMB and 3 LINES COMB (same series as the BVM-20F1U; menu page: <https://www.manualslib.com/manual/745469/Sony-Bvm-14f5u.html?page=39>). Transcribed. <https://caraudio.manualsonline.com/manuals/mfg/sony/bvm_14f5u_14f5e.html?p=8>
- **[B-SONY-PVM]** Sony PVM-20M2MD / PVM-14M2MD brochure. Grille pitches 0.40 and 0.25 mm. Transcribed. <https://ConsoleMods.org/wiki/images/b/bb/PVM-20M2MD_PVM-14M2MD_Brochure.pdf>
- **[M-SONY-CPD1304]** Sony CPD-1304 monitor manual, timing table. Transcribed; URL not recorded.
- **[M-IBM]** IBM technical references for the 5153, 5154 and 8513 displays. Transcribed; URLs not recorded.
- **[M-WG-K7000]** Wells-Gardner K7000 monitor manual. Transcribed; URL not recorded.

- **[D-CXA1145]** Sony, *CXA1145P/M RGB Encoder* datasheet: Y frequency response 5.0 MHz. Read 2026-12. <https://consolemods.org/wiki/images/3/3d/CXA1145.pdf>
- **[M-MD2-SERVICE]** Sega, *Service Manual Genesis II / Mega Drive II*, No. 001, June 1993, parts list: C32 180 pF 50 V CH, R47 1.2 kΩ and R55 1 kΩ for the NTSC-S board with the CXA1145M. Read 2026-12. <https://consolemods.org/wiki/images/b/b5/Sega_Genesis_Model_2_VA0_Service_Manual.pdf>
- **[M-PS1-PU18]** Sony, PlayStation SCPH-5500/5501/5502/5503 service manual (PU-18 board): L507 33 µH. Read 2026-12 (OCR text; C523 not legible). <https://archive.org/details/scph-5500-5501-5502-5503_202109>
- **[M-PS1-SCPH9000]** Sony, *SCPH-9000 Series Service Manual*, 3rd edition, 1999: L507 56 µH (47 µH for SCPH-9002), C523 33 pF (27 pF listed for one SCPH-9002A entry), IC502 BH7240AKV-E2 on the schematic and CXA2106R-T4 in the parts list. Read 2026-12. <https://psx.arthus.net/docs/service_manuals/service_manual_scph_9000_3rd_ed.pdf>

### 14.4 Reports and books

- **[B-ELZE2010]** T. Elze, *Achieving precise display timing in visual neuroscience experiments*, Journal of Neuroscience Methods 191, 171–179 (2010), doi:10.1016/j.jneumeth.2010.06.018. P22 decay: 1.5–6 ms to 10 % (quoting Sherr 1993); red of an Iiyama HM204DT to zero within 2 ms. Read 2026-12. <https://sites.socsci.uci.edu/~wpsych/205b/Wk6Files/Elze2010-Monitors.pdf>
- **[B-BACH1997]** M. Bach, T. Meigen, H. Strasburger, *Raster-scan cathode-ray tubes for vision research: limits of resolution in space, time and intensity, and some solutions*, Spatial Vision 10, 403–414 (1997). Luminance falloff toward the screen edges (13 % to over 20 %). Read 2026-12 (online version). <https://michaelbach.de/misc/crtlimits/>
- **[B-FLYNN1999]** M. J. Flynn, J. Kanicki, A. Badano, W. R. Eyler, *High-fidelity electronic display of digital radiographs*, RadioGraphics 19 (6), 1653–1669 (1999). Light spread in a CRT with a 16 mm faceplate. Read 2026-12 (abstract and figure captions). <https://pubs.rsna.org/doi/abs/10.1148/radiographics.19.6.g99no081653>
- **[B-ASANO1995]** T. Asano, J. Mochizuki, T. Ohta, N. Fukuhara (Hitachi), *High speed measurement of color CRT beam profile and its application to focus evaluation*, IEEJ Transactions on Electronics, Information and Systems 115 (3), 481–487 (1995), doi:10.1541/ieejeiss1987.115.3_481. Abstract read 2026-12. <https://www.jstage.jst.go.jp/article/ieejeiss1987/115/3/115_3_481/_article/-char/en>
- **[B-ASHRAF2025]** M. Ashraf et al., *Resolution limit of the eye: how many pixels can we see?*, arXiv 2410.06068 (2024). Foveal limit about 94 pixels per degree (achromatic), 89 (red–green). Read 2026-12 (abstract and introduction). <https://arxiv.org/abs/2410.06068>
- **[R-RCA-TPM1508A]** Radio Corporation of America, Electron Tube Products, *RCA Phosphors: Phosphors for Cathode-Ray Tubes, Black-and-White and Color Picture Tubes, and Other Applications*, form TPM-1508A (about October 1961). P22 compositions and time to 10 % (page 8). Read 2026-12. <http://bitsavers.trailing-edge.com/components/rca/crt/TPM-1508A_RCA_Phosphors_Oct61.pdf>
- **[R-RCA-COLOR]** RCA, *Color TV, Conversion and Power Tubes* (history of RCA colour tubes; the all-sulfide screen of the 21FBP22, late 1960). Read 2026-12 (search excerpt). <https://www.earlytelevision.org/pdf/rca_lancaster_color_tv_conversion_power_tubes.pdf>

- **[R-NIDL-F520]** National Information Display Laboratory (NIDL), evaluation of the Sony GDM-F520 monitor, DTIC accession ADA415161. Halation 3.88 %; IEC limit 3.5 %. Transcribed. <https://web.archive.org/web/2024/https://apps.dtic.mil/sti/tr/pdf/ADA415161.pdf>
- **[R-NIDL-DS2100]** NIDL, evaluation of the Clinton DS2100HB monochrome monitor, DTIC accession ADA406951. Halation 1.8 %. Transcribed. <https://web.archive.org/web/20181030135929/http://www.dtic.mil/dtic/tr/fulltext/u2/a406951.pdf>
- **[R-NIDL-RAR]** NIDL, survey of twelve monitors, resolution-addressability ratio, DTIC accession ADA361066. Transcribed. <https://web.archive.org/web/2024/https://apps.dtic.mil/sti/pdfs/ADA361066.pdf>
- **[B-MORRELL]** A. M. Morrell et al., *Color Television Picture Tubes*, Supplement 1, Academic Press / RCA, 1974. Space-charge limit, current against spot size. Transcribed. <https://www.worldradiohistory.com/BOOKSHELF-ARH/Color-Television-Picture-Tubes-Supplement-1-Morrell-1974.pdf>
- **[B-BBC45]** BBC Engineering Division, Monograph No. 45 (1962). Spot size against vertical resolution. <https://worldradiohistory.com/UK/BBC/BBC-Technical/BBC-Monograph/bbc-monograph-45-OCR.pdf>
- **[B-TASO]** Television Allocations Study Organization, report to the FCC (1959). Picture grades against carrier-to-noise. Transcribed; edition not recorded.
- **[B-JERROLD]** Jerrold Electronics, CATV handbook. Video S/N against RF C/N equivalence. Transcribed; edition not recorded.
- **[B-WESTHEIMER]** G. Westheimer (1986), line spread function of the human eye, as presented in B. Wandell's ISETCam optics tutorial, Stanford. <https://web.stanford.edu/~wandell/data/isetcam/optics/t_opticsImageFormation.html>

### 14.5 Community and web sources

- **[R-BEANS]** beans (aduffey, author of the crt-beans shader), review of this record and of Retro Perceptual 1.0.0-beta.4, December 2026: PlayStation and Saturn line lengths, 480i phase, PC Engine 263 lines, Commodore 64 wide-mode clock, Mega Drive 1 shunt capacitor, PlayStation PU-18 trap values, Super NES level-dependent edges. Each point was checked against the sources cited with it. <https://gist.github.com/aduffey/2d25e76643ce1889e96c5965f8a15c88>
- **[W-MEDNAFEN-PSX]** Mednafen source, `src/psx/gpu.cpp`, header comment: about 63.55456 µs per NTSC line on average. Read 2026-12. <https://grok.dragonflybsd.org/source/xref/dports/emulators/mednafen/mednafen/src/psx/gpu.cpp?a=true>
- **[F-SPRITESMIND-SATURN]** SpritesMind forum, Saturn video clocks: 320-mode dot clock from the 352-mode clock through a 1708/1820 ratio. Read 2026-12. <https://gendev.spritesmind.net/forum/viewtopic.php?p=33449>
- **[W-COVELL-SNESBLUR]** Chris Covell, *SNES blur* (oscilloscope captures of 2-chip Super NES RGB edges). Read 2026-12. <https://www.chrismcovell.com/gotRGB/snesblur.html>
- **[W-POYNTON-4FIELD]** C. Poynton, *Four-field NTSC sequence*: frame A starts at 0° of subcarrier and frame B at 180°. Read 2026-12. <https://poynton.ca/notes/video/Four-field_NTSC_sequence/index.html>
- **[F-PANTS-COLORIMETER]** PlainOldPants, libretro forum thread *PlainOldPants's Shader Presets*, posts 91 (2024-12-21), 94, 96 and 97 (2025): colorimeter measurements of an RCA ColorTrak E13169GM (1989), a Panasonic CT-36D30B (2000) and a Toshiba CF2005 (1985). Read 2026-12. <https://forums.libretro.com/t/plainoldpantss-shader-presets/45498/91>
- **[W-WATSON-VIS]** A. B. Watson, NASA Ames Research Center, *The windows of visibility* (2009): spatial visibility from about 0.1 to 60 cycles per degree. Read 2026-12. <https://human-factors.arc.nasa.gov/techareas/tech_faq/watson_visibility.php>
- **[W-WEBVISION-ACUITY]** M. Kalloniatis and C. Luu, *Visual acuity*, in Webvision (University of Utah): Snellen notation, letter strokes of 1 minute of arc. Read 2026-12. <https://webvision.med.utah.edu/?p=156>
- **[W-MAME-HUC6260]** MAME source, `src/devices/video/huc6260.cpp` (HuC6260 video colour encoder): a line lasts 1365 master cycles at 21.47727 MHz; horizontal sync low 237 and high 1128 cycles; vertical sync low 4095 cycles (3 lines). Read 2026-12. <https://git.redump.net/mame/tree/src/devices/video/huc6260.cpp>
- **[W-PCEDEV-TIMING]** PCEdev wiki, *Timing* (page created 2023-08-28): master clock six times the NTSC colour subcarrier; VCE pixel clocks master/2, /3 and /4. Read 2026-12. <https://pce.nesdev.org/wiki/Timing>
- **[F-OSSC-SATURN]** videogameperfection.com forum, *Saturn optimal settings*: OSSC line sample rates of 427 (320 mode) and 455 (352 mode). Read 2026-12. <https://videogameperfection.com/forums/topic/saturn-optimal-settings/>
- **[W-PSXSPX]** psx-spx (Nocash PlayStation specifications), *Graphics Processing Unit (GPU)*: video clocks 53.693175 MHz (NTSC) and 53.203425 MHz (PAL), 3413 / 3406 clocks per line, 263 / 314 lines, dot clock dividers. Read 2026-12. <https://psx-spx.consoledev.net/graphicsprocessingunitgpu/>
- **[W-N64BREW-VI]** N64brew wiki, *Video Interface*: VI clock from 14.31818 MHz × 17/5 (NTSC) and 17.734475 MHz × 14/5 (PAL). Read 2026-12. <https://n64brew.dev/wiki/Video_Interface>
- **[W-SEGARETRO-SATURN]** Sega Retro, *Sega Saturn/Technical specifications*: NTSC video clocks 28.63636 MHz and 26.8465875 MHz. Read 2026-12 (search excerpt). <https://www.segaretro.org/Sega_Saturn/Technical_specifications>
- **[W-TIA]** Atari 2600 TIA timing (228 colour clocks per line, 160 visible, 3.579545 MHz NTSC), as compiled in the Hemulator TIA reference from the Stella programmer's guide. <https://hemulator.56k.guru/references/tia>
- **[W-VIC-BAUER]** Christian Bauer, *The MOS 6567/6569 video controller (VIC-II) and its application in the Commodore 64* (1996, revised 2024). <https://cebix.net/VIC-Article.txt>
- **[W-MAME-VIC]** MAME source, `vic4567.h`: 6567 clock 1 022 700 Hz = 8 181 600 / 8, 65 cycles per line, 263 lines. <https://git.redump.net/mame/tree/src/devices/video/vic4567.h>

- **[W-NESDEV-NTSC]** nesdev wiki, *NTSC video*. Measured NES voltages (by lidnariq), waveform rules. Re-read 2026-12. <https://www.nesdev.org/wiki/NTSC_video> — Archive: <http://web.archive.org/web/20261010151705/https://www.nesdev.org/wiki/NTSC_video>
- **[W-SNESDEV-VER]** SNES development wiki, *Version differences*. <https://snes.nesdev.org/wiki/Version_differences>
- **[W-SEGARETRO-MD]** Sega Retro, *Sega Mega Drive/Technical specifications*. <https://segaretro.org/Sega_Mega_Drive/Technical_specifications>
- **[W-RADDAD-VDP]** Raddad772, *Genesis VDP, part 3*, 2024-07-21. <https://raddad772.github.io/2024/07/21/genesis-vdp-pt-3.html>
- **[W-REENIGNE-CGA]** A. Jenner (reenigne), CGA composite colour model, as implemented in the DOSBox emulator. Not recorded as a URL.
- **[W-CRTDB]** crtdatabase.com, set and tube pages: Sony KV-32S45, KV-27S25, KV-20V80, KV-27S22, KV-27S46, KV-27FS210, KV-27FS12, PVM-20M2U, PVM-14M2U, PVM-20M4U, BVM-D20F1U (composite only with an optional input card); Panasonic CT-27SF35, CT-27SF25W (AN5308NK jungle, MN8284 2-line digital comb), CT-27G6E; Hitachi 27CX01B; tube A68ADT27X01; Philips TP2784; Zenith A19A02D and SE1911W; NEC MultiSync PG 2740 (4PG); IBM 5153. Base address <https://crtdatabase.com/>.
- **[W-SUNTHAR-27S22]** Sunthar, *Sony KV-27S22 RGB mod* guide with photographs. <https://sector.sunthar.com/guides/crt-rgb-mod/sony-kv-27s22.html> — Archive: <http://web.archive.org/web/20261005185713/https://sector.sunthar.com/guides/crt-rgb-mod/sony-kv-27s22.html>
- **[W-SUNTHAR-XBR]** Sunthar, notes on the Sony KV-32XBR48 (SVM cannot be disabled). URL not recorded.
- **[W-THOMSON-29DF45E]** "Obsolete Technology Tellye" blog, *Thomson 29DF45E "Scenium" chassis ICC20, CRT tube Thomson A68EJZ011X121* (2011), reproducing Thomson patent text on the SVM coil. Re-read 2026-12. <https://obsoletetellyemuseum.blogspot.com/2011/02/thomson-29df45e-scenium-chassis-icc20_2452.html>. The underlying patent is US 5,223,769 [P-5223769].
- **[W-EPANORAMA]** ePanorama, *Phosphor decay times*. <https://www.epanorama.net/documents/video/phosphor_decay.html> — Archive: <http://web.archive.org/web/20250325072159/https://www.epanorama.net/documents/video/phosphor_decay.html>
- **[W-RETRORGB-SNES]** RetroRGB, Super NES version comparison. <https://www.retrorgb.com/?p=968>
- **[F-SHMUPS-2CHIP]** shmups.system11.org forum, *SNES 2-CHIP filter mod*, with oscilloscope measurements. <https://shmups.system11.org/viewtopic.php?p=1373128>
- **[F-DOGWAY]** libretro forum, thread *Dogway's grading shader (slang)*, page 28: consumer jungle-chip axes collected from datasheets. <https://forums.libretro.com/t/dogways-grading-shader-slang/27148?page=28>

---

## Appendix A. Worked derivations

Every derived number in this document, with its inputs and arithmetic. Appendix D.1 lists a short program that recomputes them all; its output is reproduced in A.20.

**A.1 Per-line phase advance.** s = cycles per line − floor(cycles per line). NES and Super NES: 1364/6 = 227.333 → s = 1/3. Mega Drive: 3420/15 = 228 → 0. PlayStation: 3412.5/15 = 227.5 → 1/2. Saturn 320 mode: 427 dots at 2 × 61/65 fsc = 227.5 → 1/2. Other 227.5 → 1/2.

**A.2 NES automatic colour control.** Burst square wave from 0.148 to 0.524 V = 0.376 V peak to peak. A square wave's fundamental has 4/π times its amplitude: 0.479 V. In black-to-white units (0.312 to 1.100 V, a span of 0.788 V): 0.608. A standard burst is 40 IRE on a 92.5 IRE black-to-white span (7.5 to 100): 0.432. Gain = 0.432 / 0.608 = 0.712. Normalised levels are (mV − 312) / 788.

**A.3 CXA1645 trap.** X = 2πfL − 1/(2πfC), H = jX/(R + jX), with an assumed R = 1.5 kΩ. Datasheet values (Saturn), L = 68 µH, C = 28 pF: resonance 1/(2π√(LC)) = 3.647 MHz; attenuation −0.3, −2.0, −8.4, −28.2, −5.1 dB at 1, 2, 3, 3.58, 5 MHz. PlayStation PU-18, L = 33 µH, C = 62 pF: resonance 3.519 MHz; −1.5, −2.9, −6.0, −16.3, −35.5, −9.6 dB at 1, 1.41, 2, 3, 3.58, 5 MHz. Mega Drive 1 shunt: R = 1.2 kΩ ∥ 1 kΩ = 545 Ω with 180 pF, fc = 1/(2πRC) = 1.62 MHz.

**A.4 Super NES edges.** For a first-order response the 10–90 % time is τ ln 9 = 2.197 τ. Toward black or white, 100 ns → τ = 45.5 ns; toward medium grey, 330 ns → τ = 150.2 ns. Remaining after one pixel (186 ns): exp(−186/45.5) = 1.7 %; exp(−186/150.2) = 29.0 %.

**A.5 Combs, filters and noise.** 2-line residue |cos πs|; 3-line residue (1 + cos 2πs)/2. Two-pole RC: τ = 0.6436/(2π fc) → 128.0 ns (0.8 MHz), 78.8 ns (1.3 MHz), 24.4 ns (4.2 MHz). Snow: σ = 10^(−S/N/20) → 0.0089, 0.0282, 0.0562, 0.0891 for 41, 31, 25, 21 dB.

**A.6 Aperture correction.** Two-pole filter at 4.2 MHz: |H(2.5 MHz)| = 1/(1 + (2π × 2.5 MHz × 24.4 ns)²) = 0.872. The three-tap filter gives 1 + 2k at f0. For a total of +1 dB: (1 + 2k) × 0.872 = 10^(1/20) = 1.122, so k = 0.143.

**A.7 Spot size.** For a Gaussian, the full width at a fraction p of the peak is 2σ√(2 ln(1/p)); at 5 %, 4.895 σ. Line spacing 405.6 mm / 225 = 1.803 mm. Prior-art gun: 2.30/4.895/1.803 = 0.261 lines wide, 3.49/4.895/1.803 = 0.395 tall. Embodiment 3: 0.220 × 0.390. Hitachi data: 0.45/0.70 = 0.64 between 100 and 500 µA against (100/500)^(3/8) = 0.55 from the 3/8 law.

**A.8 Line gap.** Sum Gaussian lines of σ = 0.39 × max(L^(3/8), 0.35) lines at unit spacing; gap = 1 − (value halfway between lines)/(value on a line). 18.1 %, 50.2 %, 80.4 %, 98.0 % for L = 1, 0.5, 0.25, 0.1.

**A.9 SVM shift.** 1.7 mm/A × 1.3 A = 2.2 mm. A 34" 16:9 picture is 34 × 16/√(16² + 9²) × 25.4 = 753 mm wide; 2.2 mm is 2.2/753 × 52.6 µs = 0.154 µs. A 27" 4:3 picture is 27 × 0.8 × 25.4 = 549 mm wide; the same 2.2 mm would be 0.211 µs.

**A.10 Fast phosphor decay.** Red, exponential, to 10 % in 850 µs: τ = 850/ln 10 = 369 µs; it reaches 1 % at τ ln 100 = 1.70 ms (the Sony patent gives 1.9 ms to 1/100). Green and blue, I = 1/(1 + t/t0)², which reaches 10 % when (1 + t/t0)² = 10: t0 = t10/(√10 − 1) = 16.2 µs (green, 35 µs) and 0.092 µs (blue, 0.2 µs). After five lines (318 µs): red exp(−318/369) = 42 %; green 1/(1 + 318/16.2)² = 0.23 %.

**A.11 Long afterglow.** Power-law exponent n = log(I8/I16)/log 2: green log(0.95/0.6)/log 2 = 0.663; blue log(0.9/0.5)/log 2 = 0.848. The four-exponential sums Σ aᵢ exp(−t/τᵢ) give, green: 0.836 % at 8 ms, 0.620 % at 16 ms; blue: 0.744 %, 0.520 %. Largest deviation from the power law between 16 and 800 ms: 6.5 % (green), 7.4 % (blue). At 1 s: −10 % and −7 %; at 1.5 s: −37 % and −32 %. Σ aᵢ = 1.18 % (green), 1.11 % (blue) of steady light is held in the tail.

**A.12 Halation and limiter.** θc = arcsin(1/1.52) = 41.1°. Ring start 2 × 10 mm × tan 41.1° = 17.5 mm = 17.5/405.6 = 0.043 of a 27" picture height. Limiter threshold 1.4 mA/(4 mA × 0.75) = 0.467.

**A.13 SMPTE 170M coefficients.** Setup scale 92.5/100 = 0.925; 0.925 × 0.4921 = 0.4552; 0.925 × 0.8773 = 0.8115.

**A.14 NES and Super NES frame phase.** NES: 341 × 262 × 8 = 714 736 colour-generator clocks; 714 736 mod 12 = 4. With one dot skipped: 714 728 mod 12 = 8. Super NES: 262 × 1364 = 357 368 master clocks; mod 6 = 2; with the short line 357 364 mod 6 = 4.

**A.15 BT.1886 example.** Lw = 100, Lb = 0.1, γ = 2.4: Lw^(1/γ) = 6.8129, Lb^(1/γ) = 0.3831; a = (6.8129 − 0.3831)^2.4 = 87.0; b = 0.3831 / 6.4298 = 0.0596.

**A.16 Halation ring against glass transmission.** Ring light as a fraction of the light sent into the glass = ∫ 2 sin θ cos θ T^(2/cos θ) dθ from θc to 90°: 0.029, 0.058 and 0.278 for T = 0.45, 0.55 and 0.85 (ratios 0.51 and 4.84 to the 0.55 value). Ring start 2 t tan θc = 14.0, 17.5 and 21.0 mm for t = 8, 10 and 12 mm.

**A.17 Scan lines per degree.** Picture height of a 27" 4:3 tube 0.6 × 27 × 25.4 = 411 mm. Angle of the picture at k picture heights: 2 atan(1/(2k)); lines per degree = lines / angle. 6 H: 9.53°, 25.2 (240 lines) and 30.2 (288 lines); 4 H: 14.25°, 16.8 and 20.2; 2 H: 28.07°, 8.5 and 10.3.

**A.18 Limiter smoothing per field.** With time constant τ and field rate f, each field moves the limiter's average by α = 1 − exp(−1/(f τ)): 0.262 at 59.94 Hz and 0.305 at 50 Hz for τ = 55 ms.

**A.19 Spot width against mask pitch.** Width at 50 % of a Gaussian = 2√(2 ln 2) σ = 2.355 σ; width at 5 % / width at 50 % = 4.895 / 2.355 = 2.08. With J = exp(−12 (r/d)²), the density at r = d/2 is exp(−3) = 0.050. Prior-art gun: 2.30 / 4.895 × 2.355 = 1.11 mm = 1.47 × 0.75 mm, 1.27 × 0.87 mm; embodiment 3: 0.93 mm = 1.24 × 0.75 mm, 1.07 × 0.87 mm.

**A.20 Output of the program in Appendix D.1**

```text

A.1  Subcarrier advance per line s = fractional part of cycles per line
-----------------------------------------------------------------------
NES / Super NES (1364/6)              227.3333 cycles  s = 0.3333
Mega Drive (3420/15)                  228.0000 cycles  s = 0.0000
PlayStation (3412.5/15)               227.5000 cycles  s = 0.5000
N64, PS2, GameCube, PCE, C64          227.5000 cycles  s = 0.5000
Saturn 320 mode (427 / (2 x 61/65))   227.5000 cycles  s = 0.5000

A.2  NES chroma gain from automatic colour control
--------------------------------------------------
square-wave burst 0.376 V p-p; fundamental x 4/pi = 0.479 V = 0.608 black-white units
standard burst 40 IRE over 92.5 IRE (7.5 to 100) = 0.432; gain = 0.712
NES levels normalised (mV - 312) / 788:
    228 mV -> -0.107
    616 mV -> +0.386
    192 mV -> -0.152
    500 mV -> +0.239
    840 mV -> +0.670
    256 mV -> -0.071
    676 mV -> +0.462
    552 mV -> +0.305
    448 mV -> +0.173
    896 mV -> +0.741
    880 mV -> +0.721
    712 mV -> +0.508

A.3  CXA1645 series-LC luma trap, assumed 1.5 kOhm source
---------------------------------------------------------
Saturn, datasheet values 68 uH + 28 pF
   1.00 MHz   -0.3 dB
   1.41 MHz   -0.8 dB
   2.00 MHz   -2.0 dB
   3.00 MHz   -8.4 dB
   3.58 MHz  -28.2 dB
   5.00 MHz   -5.1 dB
  resonance 3.647 MHz
PlayStation PU-18, 33 uH + 62 pF
   1.00 MHz   -1.5 dB
   1.41 MHz   -2.9 dB
   2.00 MHz   -6.0 dB
   3.00 MHz  -16.3 dB
   3.58 MHz  -35.5 dB
   5.00 MHz   -9.6 dB
  resonance 3.519 MHz
Mega Drive 1 shunt RC: R47 || R55 = 545 Ohm, 180 pF -> fc = 1.62 MHz

A.4  2-chip Super NES edges: first order, tau = t(10-90 %) / 2.197, t set by the target level
---------------------------------------------------------------------------------------------
to black or white: t(10-90 %) 100 ns, tau 45.5 ns; after one 186 ns pixel 1.7 % remains
to medium grey: t(10-90 %) 330 ns, tau 150.2 ns; after one 186 ns pixel 29.0 % remains

A.5  Comb residues and two-pole RC time constants
-------------------------------------------------
s = 1/2    2-line   0.0 %  3-line   0.0 %
s = 1/3    2-line  50.0 %  3-line  25.0 %
s = 0      2-line 100.0 %  3-line 100.0 %
fc 0.8 MHz -> tau = 0.6436 / (2 pi fc) = 128.0 ns
fc 1.3 MHz -> tau = 0.6436 / (2 pi fc) = 78.8 ns
fc 4.2 MHz -> tau = 0.6436 / (2 pi fc) = 24.4 ns
snow: sigma = 10^(-S/N/20): 41 dB 0.0089, 31 dB 0.0282, 25 dB 0.0562, 21 dB 0.0891

A.6  Aperture correction k for +1 dB at 2.5 MHz with a 4.2 MHz two-pole filter
------------------------------------------------------------------------------
|H_RC(2.5 MHz)| = 0.872; k = (10^(1/20)/|H| - 1)/2 = 0.143

A.7  Spot sigma from width at 5 % of peak
-----------------------------------------
width(5 %) = 4.895 sigma; line spacing 405.6/225 = 1.803 mm
prior art     sigma 0.261 x 0.395 lines
embodiment 3  sigma 0.220 x 0.390 lines
Hitachi 100 vs 500 uA: measured 0.64, 3/8 law 0.55

A.8  Gap between 240p lines (sigma 0.39 lines at white, L^(3/8), floor 0.35)
----------------------------------------------------------------------------
L 1.00: gap  18.1 %
L 0.50: gap  50.2 %
L 0.25: gap  80.4 %
L 0.10: gap  98.0 %

A.9  SVM time shift
-------------------
1.7 mm/A x 1.3 A = 2.21 mm (documented maximum about 2.2 mm)
34-inch 16:9 width 753 mm: 2.2 mm = 0.154 us; 27-inch 4:3 width 549 mm: 0.211 us

A.10  Fast phosphor decay
-------------------------
red tau = 850/ln10 = 369 us; green t0 = 35/(sqrt10-1) = 16.2 us; blue t0 = 0.092 us
at 5 lines (318 us): red 42 %, green 0.23 %

A.11  Long afterglow
--------------------
green: exponent log(I8/I16)/log2 = 0.663; 4-exp fit at 8 ms 0.836 %, 16 ms 0.620 %
   worst deviation 16-800 ms 6.5 %; at 1 s -10 %; at 1.5 s -37 %; sum a = 1.18 %
blue: exponent log(I8/I16)/log2 = 0.848; 4-exp fit at 8 ms 0.744 %, 16 ms 0.520 %
   worst deviation 16-800 ms 7.4 %; at 1 s -7 %; at 1.5 s -32 %; sum a = 1.11 %

A.12  Halation ring and beam current limiter threshold
------------------------------------------------------
critical angle 41.1 deg; ring start 2 x 10 mm x tan = 17.5 mm = 0.043 of 27-inch height
limiter: 1.4 mA / (4 mA x 0.75) = 0.467 of full-white average light
R-Y standard gain 1.140/2.032 = 0.561

A.13  SMPTE 170M coefficients (IRE form with 7.5 IRE setup)
-----------------------------------------------------------
0.925 x 0.4921 = 0.4552; 0.925 x 0.8773 = 0.8115

A.14  NES and Super NES frame phase
-----------------------------------
NES: 714736 clocks, mod 12 = 4; with skipped dot 714728, mod 12 = 8
Super NES: 357368 clocks, mod 6 = 2; with short line 357364, mod 6 = 4

A.15  BT.1886 constants
-----------------------
Lw 100, Lb 0.1: a = 87.03, b = 0.0596
Lw 100, Lb 0.0: a = 100.00, b = 0.0000
red exponential reaches 1 % at 1.70 ms (Sony: 1.9 ms)

A.16  Halation ring strength against glass transmission
-------------------------------------------------------
T 0.45: ring 2.9 % (0.51 x the T = 0.55 value)
T 0.55: ring 5.8 % (1.00 x the T = 0.55 value)
T 0.85: ring 27.8 % (4.84 x the T = 0.55 value)
glass 8 mm: ring starts 14.0 mm from the source
glass 10 mm: ring starts 17.5 mm from the source
glass 12 mm: ring starts 21.0 mm from the source

A.17  Scan lines per degree of visual angle, 27-inch 4:3 tube
-------------------------------------------------------------
6 H (2.47 m): 240 lines 25.2/deg, 288 lines 30.2/deg
4 H (1.65 m): 240 lines 16.8/deg, 288 lines 20.2/deg
2 H (0.82 m): 240 lines 8.5/deg, 288 lines 10.3/deg

A.18  Beam current limiter: per-field smoothing coefficient
-----------------------------------------------------------
59.94 Hz, tau 55 ms: alpha = 0.262
50.0 Hz, tau 55 ms: alpha = 0.305

A.19  Spot width against mask pitch (US 4,853,592 rule)
-------------------------------------------------------
Gaussian: width at 5 % / width at 50 % = 2.079; exp(-12 x 0.25) = 0.0498
prior art     FWHM 1.106 mm = 1.48 x 0.75 mm pitch, 1.27 x 0.87 mm pitch
embodiment 3  FWHM 0.933 mm = 1.24 x 0.75 mm pitch, 1.07 x 0.87 mm pitch

Self-tests against the values printed in the document
-----------------------------------------------------
all 36 self-tests passed
```

---

## Appendix B. Glossary

Each term below is linked from its first appearance in the text. Entries are alphabetical.

- <a id="gl-10-90"></a>**10–90 % rise time.** Time a step takes to go from 10 % to 90 % of its final value. For a first-order response it equals 2.197 τ.
- <a id="gl-15khz"></a>**15 kHz, 31 kHz.** The two common horizontal scan rates: about 15.7 kHz for TV-rate signals (240p, 480i) and about 31.5 kHz for VGA-rate signals (480p).
- <a id="gl-240p"></a>**240p.** Progressive picture of about 240 visible lines, made by sending every field on the same scan lines instead of interlacing them. Typical of game consoles.
- <a id="gl-3dcomb"></a>**3D comb.** Comb filter that also compares the same point in the previous frame, not only adjacent lines.
- <a id="gl-480i"></a>**480i.** Interlaced picture of about 480 visible lines: two fields of about 240 lines, the second offset by half a line.
- <a id="gl-6845"></a>**6845.** Motorola CRT controller chip whose registers set the line and frame timing of IBM CGA and similar adapters.
- <a id="gl-abl"></a>**ABL (automatic beam limiter).** Circuit that reduces contrast when the average beam current exceeds a limit, protecting the tube and the high-voltage supply.
- <a id="gl-acc"></a>**ACC (automatic colour control).** Receiver circuit that sets chroma gain so the colour burst reaches a fixed amplitude.
- <a id="gl-adaptive"></a>**Adaptive comb.** Comb filter that falls back to a notch where adjacent lines differ, to avoid smearing vertical detail.
- <a id="gl-afterglow"></a>**Afterglow.** Light a phosphor keeps emitting long after the beam has passed, from milliseconds to about a second, at a small fraction of its peak.
- <a id="gl-aperture"></a>**Aperture correction (sharpness, peaking).** Luma filter that boosts frequencies around a few MHz so edges look sharper, usually with a small dip (pre- and overshoot) on each side of an edge.
- <a id="gl-grille"></a>**Aperture grille.** Mask made of fine vertical wires under tension, used in Sony Trinitron tubes. Phosphors are continuous vertical stripes.
- <a id="gl-arcmin"></a>**Arc minute.** One sixtieth of a degree of visual angle.
- <a id="gl-backporch"></a>**Back porch.** Short interval after the horizontal sync pulse and before the picture; it carries the colour burst.
- <a id="gl-bandpass"></a>**Band-pass filter.** Filter that passes a range of frequencies and attenuates those above and below.
- <a id="gl-beamcurrent"></a>**Beam current.** Electron current of a gun, in milliamperes or microamperes. Light output is proportional to it.
- <a id="gl-blackmatrix"></a>**Black matrix.** Black graphite coating between the phosphor stripes or dots. It improves contrast and does not emit light.
- <a id="gl-blanking"></a>**Blanking.** Parts of each line and field that carry no picture, during which the beam returns. Blanking level is 0 IRE.
- <a id="gl-bridge"></a>**Bridge.** Strip of mask metal between two vertically adjacent slots of a slot mask.
- <a id="gl-bmy"></a>**B − Y, R − Y, G − Y (colour-difference signals).** Each colour's gamma-corrected value minus luma. Two of them plus luma are enough to rebuild R, G and B.
- <a id="gl-cathode"></a>**Cathode; cathode drive.** The electrode in each gun that emits electrons. The video signal drives the voltage between cathode and grid, which sets the beam current.
- <a id="gl-cdm2"></a>**cd/m².** Candela per square metre, the unit of luminance (screen brightness).
- <a id="gl-cga"></a>**CGA, EGA, VGA.** IBM PC display standards of 1981, 1984 and 1987: Colour Graphics Adapter, Enhanced Graphics Adapter, Video Graphics Array.
- <a id="gl-chroma"></a>**Chroma.** The colour part of a composite signal: a subcarrier whose amplitude is saturation and whose phase is hue.
- <a id="gl-chromaticity"></a>**Chromaticity (x, y).** Coordinates of a colour in the CIE 1931 diagram, independent of its brightness. Used for primaries and white points.
- <a id="gl-cn"></a>**C/N, S/N.** Carrier-to-noise ratio of a radio signal and signal-to-noise ratio of the video signal, both in dB.
- <a id="gl-burst"></a>**Colour burst.** About nine cycles of subcarrier on the back porch of each line. The receiver locks its colour demodulators to its phase.
- <a id="gl-colourkiller"></a>**Colour killer.** Receiver circuit that switches chroma off when the burst is too weak, giving a black-and-white picture instead of noisy colour.
- <a id="gl-colourtemp"></a>**Colour temperature (K).** Temperature in kelvin of a heated black body whose light has the same colour. 6500 K is neutral daylight; 9300 K is bluer.
- <a id="gl-comb"></a>**Comb filter.** Y/C separator that adds and subtracts adjacent lines (or frames). Where chroma inverts from one line to the next it cancels in one output and doubles in the other.
- <a id="gl-composite"></a>**Composite video.** Luma and chroma combined on one wire.
- <a id="gl-critical"></a>**Critical angle.** Angle beyond which light inside glass is totally reflected at the glass–air surface: arcsin(1/n).
- <a id="gl-crosscolour"></a>**Cross-colour (rainbow).** False colour produced when fine luma detail near the subcarrier frequency is decoded as chroma.
- <a id="gl-crossluma"></a>**Cross-luminance (dot crawl).** Pattern of small dots along colour edges, produced by chroma left in the luma path; it moves when the subcarrier phase changes between frames.
- <a id="gl-crt"></a>**CRT (cathode-ray tube).** Vacuum tube in which electron beams strike a phosphor screen to make light.
- <a id="gl-cpd"></a>**cycles per degree.** Spatial frequency of a pattern measured by the angle it subtends at the eye: the number of light–dark cycles in one degree of visual angle. Independent of screen size and distance.
- <a id="gl-d65"></a>**D65, D93.** CIE standard illuminants of about 6500 K and 9300 K, used as reference white points.
- <a id="gl-db"></a>**Decibel (dB).** Logarithmic ratio. For amplitudes, 20 × log10(ratio): −3 dB ≈ 0.71, −6 dB ≈ 0.5, −20 dB = 0.1.
- <a id="gl-deflection"></a>**Deflection, yoke.** Coils around the tube neck that steer the beams across the screen. A self-converging yoke keeps the three beams together by shaping the field, at the cost of extra vertical focusing.
- <a id="gl-demod"></a>**Demodulator (synchronous).** Circuit that multiplies chroma by a reference sine at a chosen phase to recover one colour-difference signal.
- <a id="gl-dotmask"></a>**Dot (delta) mask.** Shadow mask with round holes in a triangular pattern; phosphors are dots in triads. Used in most PC monitors.
- <a id="gl-doublescan"></a>**Double scan.** Drawing each row of a low-resolution picture as two scan lines, as 31 kHz monitors did with 200-line modes.
- <a id="gl-dtic"></a>**DTIC.** Defense Technical Information Center, the US government archive of technical reports. Its accession numbers (e.g. ADA415161) retrieve a report.
- <a id="gl-gun"></a>**Electron gun.** Assembly of cathode and electrodes (G1, G2, G3…) that forms and focuses one electron beam. Colour tubes have three, usually in a row (inline).
- <a id="gl-emphasis"></a>**Emphasis (NES).** Three NES register bits that darken the signal during certain hue phases, tinting the picture.
- <a id="gl-encoder"></a>**Encoder.** Chip that converts RGB into composite and S-Video.
- <a id="gl-field"></a>**Field, frame.** A field is one vertical scan (about 1/60 s). In interlaced video two fields make a frame; in 240p every field is a complete frame.
- <a id="gl-fir"></a>**FIR filter, Hann window.** Finite impulse response filter (a weighted sum of neighbouring samples); a Hann window is a common taper used to design one.
- <a id="gl-firstorder"></a>**First-order response.** Response of a single resistor–capacitor stage: an exponential approach with time constant τ.
- <a id="gl-fsc"></a>**fsc.** NTSC colour subcarrier frequency, 315/88 MHz ≈ 3.579545 MHz.
- <a id="gl-fwhm"></a>**FWHM.** Full width at half maximum: width of a spot or pulse where it is half its peak. For a Gaussian, 2.3548 σ.
- <a id="gl-gamma"></a>**Gamma.** Exponent relating signal voltage to light. A CRT produces light roughly as voltage to the power 2.2–2.8; video signals are pre-corrected for it.
- <a id="gl-gaussian"></a>**Gaussian.** Bell-shaped curve exp(−x²/2σ²). Used as a model of the beam spot and of some filters.
- <a id="gl-groupdelay"></a>**Group delay.** Delay a filter imposes on each frequency. Unequal group delay smears edges.
- <a id="gl-halation"></a>**Halation.** Glow around bright areas caused by light reflected inside the faceplate glass back onto the phosphor.
- <a id="gl-halo"></a>**halo (of a beam spot).** The dim, wide skirt of light around the bright core of an electron-beam spot. It makes the spot's profile non-Gaussian.
- <a id="gl-hue"></a>**Hue, saturation.** Hue is the kind of colour (red, yellow…), carried by chroma phase. Saturation is its purity, carried by chroma amplitude.
- <a id="gl-iec"></a>**IEC.** International Electrotechnical Commission, which publishes measurement standards for displays.
- <a id="gl-if"></a>**IF.** Intermediate frequency: the fixed frequency to which a TV tuner converts any channel before demodulating it.
- <a id="gl-interlace"></a>**Interlace.** Scanning one frame as two fields whose lines fall between each other.
- <a id="gl-ia"></a>**Internet Archive.** Non-profit digital library whose Wayback Machine (web.archive.org) keeps dated copies of web pages and files.
- <a id="gl-ire"></a>**IRE.** Unit of video level. Blanking is 0 IRE, reference white 100 IRE, sync tip −40 IRE; 140 IRE = 1 V.
- <a id="gl-itu"></a>**ITU-R, SMPTE.** International Telecommunication Union (radio sector) and the Society of Motion Picture and Television Engineers, which publish video standards.
- <a id="gl-jailbars"></a>**Jail bars.** Faint vertical stripes across the picture, caused in some modulators and consoles by interference.
- <a id="gl-jungle"></a>**Jungle chip.** Single integrated circuit doing most of a TV's video processing: Y/C separation, luma filtering, colour demodulation, matrix and sync.
- <a id="gl-linearlight"></a>**Linear light.** Light measured in proportion to physical energy, as opposed to gamma-encoded signal values.
- <a id="gl-lsf"></a>**Line spread function.** Profile of the blur that an optical system (here, the eye) gives to an infinitely thin line.
- <a id="gl-luma"></a>**Luma (Y).** The brightness part of a video signal, a weighted sum of gamma-corrected R, G and B.
- <a id="gl-masterclock"></a>**Master clock.** Crystal frequency from which a console derives its pixel clock and subcarrier.
- <a id="gl-moire"></a>**Moiré.** Interference pattern between two fine regular structures, here the mask and the scan lines or the picture's pixels.
- <a id="gl-mpcd"></a>**MPCD.** Minimum perceptible colour difference. "9300 K + 27 MPCD" is a white 27 MPCD greener than the 9300 K black-body colour.
- <a id="gl-nidl"></a>**NIDL.** National Information Display Laboratory (US), which tested displays for government use in the 1990s and 2000s.
- <a id="gl-notch"></a>**Notch (band-stop) filter.** Filter that removes a narrow band of frequencies. In a TV it removes chroma from luma around fsc.
- <a id="gl-ntsc"></a>**NTSC, PAL, SECAM.** The three analog colour TV systems. NTSC (North America, Japan) is the subject of this document.
- <a id="gl-overscan"></a>**Overscan.** Part of the picture hidden behind the bezel because the scan extends past the visible screen.
- <a id="gl-p22"></a>**P22.** Family of red, green and blue phosphors used in colour picture tubes.
- <a id="gl-phosphor"></a>**Phosphor.** Material that emits light when struck by electrons.
- <a id="gl-photodiode"></a>**photodiode.** A semiconductor light sensor whose current is proportional to the light falling on it, fast enough to follow phosphor decay from microseconds onward.
- <a id="gl-pitch"></a>**Pitch (mask pitch).** Distance between repeats of the same colour in the mask: stripes for a grille, columns or rows for a slot mask, dots for a dot mask.
- <a id="gl-pixelclock"></a>**Pixel clock (dot clock).** Frequency at which a video chip outputs pixels.
- <a id="gl-ppm"></a>**ppm.** Parts per million, here the concentration of an activator such as nickel in a phosphor.
- <a id="gl-primaries"></a>**Primaries; SMPTE C.** The chromaticities of the red, green and blue light a display emits. SMPTE C is the set standardised for NTSC studio monitors.
- <a id="gl-quadrature"></a>**Quadrature.** Two signals 90° apart in phase, which can be carried together and separated again.
- <a id="gl-rar"></a>**RAR.** Resolution-addressability ratio: spot FWHM divided by pixel pitch.
- <a id="gl-rf"></a>**RF.** Radio frequency; here, a TV channel carrying modulated picture and sound.
- <a id="gl-modulator"></a>**RF modulator.** Circuit that puts composite video and sound onto a TV channel carrier so a set can receive it through the antenna input.
- <a id="gl-rgbi"></a>**RGB, RGBI.** Separate red, green and blue signals; RGBI adds an intensity bit (IBM CGA).
- <a id="gl-saw"></a>**SAW filter.** Surface acoustic wave filter, used in TV IF stages to shape the channel.
- <a id="gl-scanline"></a>**Scan line.** One horizontal pass of the beam. In 240p the dark gaps between them are visible.
- <a id="gl-setup"></a>**Setup.** The 7.5 IRE black pedestal of US NTSC. Japan used 0 IRE.
- <a id="gl-sha"></a>**SHA-256.** Cryptographic hash: a 64-character fingerprint that changes if a single bit of a file changes.
- <a id="gl-shadow"></a>**Shadow mask.** Perforated metal sheet behind the screen that lets each beam reach only its own phosphor colour. Slot and dot masks are both shadow masks.
- <a id="gl-sidebands"></a>**Sidebands.** Frequencies on either side of a carrier that carry its modulation. Chroma sidebands extend about ±0.5–1.5 MHz around fsc.
- <a id="gl-sigma"></a>**σ (sigma).** Standard deviation of a Gaussian: its width parameter.
- <a id="gl-slotmask"></a>**Slot mask.** Shadow mask with vertical slots arranged in columns and separated by bridges; phosphors are vertical stripes. Used in most non-Sony TVs.
- <a id="gl-spacecharge"></a>**Space charge.** Mutual repulsion of the electrons in a beam, which widens it as current grows.
- <a id="gl-subcarrier"></a>**Subcarrier.** The 3.58 MHz sine wave whose amplitude and phase carry colour inside the composite signal.
- <a id="gl-svideo"></a>**S-Video (Y/C).** Luma and chroma on separate wires, so the receiver needs no Y/C separator.
- <a id="gl-svm"></a>**SVM (scan velocity modulation).** Small extra deflection coil fed with the derivative of luma, which slows the beam on bright sides of edges and speeds it on dark sides.
- <a id="gl-sync"></a>**Sync.** Pulses below black level that start each line (horizontal sync) and each field (vertical sync).
- <a id="gl-taso"></a>**TASO.** Television Allocations Study Organization, a US industry group that studied reception quality for the FCC in the late 1950s.
- <a id="gl-risetime"></a>**Time constant τ.** Characteristic time of an exponential response: the signal covers 63 % of a step in τ.
- <a id="gl-tint"></a>**Tint.** User control that rotates decoded hue by shifting the demodulator reference phase.
- <a id="gl-trap"></a>**Trap.** Narrow notch filter, e.g. a luma trap at fsc or a sound trap at 4.5 MHz.
- <a id="gl-triad"></a>**Triad.** One group of red, green and blue phosphor elements.
- <a id="gl-trinitron"></a>**Trinitron; damper wires.** Sony's aperture-grille tube. One or two thin horizontal damper wires steady the grille and are faintly visible.
- <a id="gl-uv"></a>**U, V.** Scaled colour-difference signals: U = 0.492 (B − Y), V = 0.877 (R − Y).
- <a id="gl-vdp"></a>**Video chip (PPU, VDP, TIA, VIC-II, GS, VI).** The console's picture generator: Picture Processing Unit (Nintendo), Video Display Processor (Sega), Television Interface Adaptor (Atari), Video Interface Chip (Commodore), Graphics Synthesizer (Sony), Video Interface (Nintendo 64).
- <a id="gl-whitepoint"></a>**White point.** The chromaticity a display shows for full white.
- <a id="gl-yc"></a>**Y/C separation.** Splitting composite video back into luma and chroma, with a notch or comb filter.

---

## Appendix C. Continuing this document

This document is not maintained by its author. It is released so that others can correct it, extend it and publish their own versions without asking permission. Whoever does so should follow these points so that the history of the evidence is not lost.

1. **New versions.** Give your version a date and a label that set it apart from this edition. Name yourself as the continuator next to the original author (for example: "Compiled by KALAVER084, December 2026; revised by …, 2031"). Keep the attribution required by the CC BY 4.0 licence and cite this December 2026 edition as the origin.
2. **Corrections.** When a value changes, keep the old value in section 13.2 with the reason.
3. **Tests.** When a derived value changes, change its self-test in Appendix D.1 as well, and run the program before publishing.
4. **Measurements.** Add measurements made with the protocol of Appendix E as new sources, one entry per set measured.
5. **Formats.** Keep the text as plain text (Markdown, UTF-8) and as PDF. Formulas are written in plain notation so they survive any format.
6. **Identifiers before links.** Every source has a document number, chip part number, report number or standard number. Search for those when links die.
7. **Archive copies.** Request [Internet Archive](#gl-ia) captures of the URLs in the source catalogue; the program in Appendix D.2 lists which have a snapshot and requests the missing ones.
8. **Fingerprints.** When a source PDF is saved, record its SHA-256 hash next to its entry, so later readers can tell whether they found the same revision; Appendix D.2 computes them. None are recorded yet (section 0.4).
9. **Public copies.** Patents and US government reports may be stored next to this document. Datasheets, manuals and web pages are copyrighted: keep their values, as this document does, not the files.
10. **Permanent deposit.** Deposit each new version in a repository that assigns a persistent identifier (for example Zenodo, which issues a DOI and keeps every version), and cite that identifier.

---

## Appendix D. Program listings

Both programs use only the Python 3 standard library. Units are stated at the top of D.1: frequencies in Hz, times in seconds unless a name says otherwise, lengths in millimetres, light linear with white = 1. D.1 ends with self-tests that compare each derived value with the number printed in the text; `python3 derivations.py --test` runs only the tests. A failed test is an arithmetic or transcription error, not a statement about the physics.

### D.1 Recompute the derived numbers

```python
#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 KALAVER084. MIT licence: free to use, copy, modify and
# redistribute, with this notice; provided "as is", without warranty of any kind.
"""Recompute every derived number in "The NTSC Picture Chain from Game Console
to CRT Phosphor" (Appendix A). Standard library only.  Run: python3 derivations.py
Each block is labelled with its Appendix A section.

Units: frequencies in Hz, times in seconds unless a name ends in _us or _ms,
lengths in mm, light L linear with reference white = 1, voltages in volts.
"line" as a length is the spacing between the lines of one 240-line field.

The last block ("Self-tests") compares the computed numbers with the values
printed in the document and stops with an error if any differs by more than
its rounding. A failed test is an arithmetic or transcription error; it says
nothing about whether the physical assumption behind a number is right.
Run "python3 derivations.py --test" to run only the tests.
"""

import math
import sys

FSC = 315e6 / 88  # NTSC colour subcarrier, Hz


QUIET = "--test" in sys.argv


def head(t):
    if not QUIET:
        print("\n" + t + "\n" + "-" * len(t))


_print = print


def print(*a, **k):  # noqa: A001 - silenced in --test mode
    if not QUIET:
        _print(*a, **k)


head("A.1  Subcarrier advance per line s = fractional part of cycles per line")
for name, cyc in (
    ("NES / Super NES (1364/6)", 1364 / 6),
    ("Mega Drive (3420/15)", 3420 / 15),
    ("PlayStation (3412.5/15)", 3412.5 / 15),
    ("N64, PS2, GameCube, PCE, C64", 227.5),
    ("Saturn 320 mode (427 / (2 x 61/65))", 427 / (2 * 61 / 65)),
):
    print(f"{name:36s} {cyc:9.4f} cycles  s = {cyc - math.floor(cyc):.4f}")

head("A.2  NES chroma gain from automatic colour control")
lo, hi, black, white = 0.148, 0.524, 0.312, 1.100
fund = (hi - lo) * 4 / math.pi
fund_n = fund / (white - black)
std = 40 / 92.5
print(
    f"square-wave burst {hi-lo:.3f} V p-p; "
    f"fundamental x 4/pi = {fund:.3f} V = {fund_n:.3f} black-white units"
)
print(f"standard burst 40 IRE over 92.5 IRE (7.5 to 100) = {std:.3f}; gain = {std/fund_n:.3f}")
print("NES levels normalised (mV - 312) / 788:")
for mv in (228, 616, 192, 500, 840, 256, 676, 552, 448, 896, 880, 712):
    print(f"  {mv:5d} mV -> {(mv-312)/788:+.3f}")

head("A.3  CXA1645 series-LC luma trap, assumed 1.5 kOhm source")
Rs = 1500.0
for label, L, C in (("Saturn, datasheet values 68 uH + 28 pF", 68e-6, 28e-12),
                    ("PlayStation PU-18, 33 uH + 62 pF", 33e-6, 62e-12)):
    print(label)
    for f in (1e6, 1.41e6, 2e6, 3e6, FSC, 5e6):
        X = 2 * math.pi * f * L - 1 / (2 * math.pi * f * C)
        print(f"  {f/1e6:5.2f} MHz {20*math.log10(abs(1j*X/(Rs+1j*X))):6.1f} dB")
    print(f"  resonance {1/(2*math.pi*math.sqrt(L*C))/1e6:.3f} MHz")
Rsh = 1200 * 1000 / 2200
print(f"Mega Drive 1 shunt RC: R47 || R55 = {Rsh:.0f} Ohm, 180 pF -> fc = "
      f"{1/(2*math.pi*Rsh*180e-12)/1e6:.2f} MHz")

head("A.4  2-chip Super NES edges: first order, tau = t(10-90 %) / 2.197, t set by the target level")
def snes_t(c):
    return 100e-9 + (330e-9 - 100e-9) * 4 * c * (1 - c)
for name, c in (("to black or white", 0.0), ("to medium grey", 0.5)):
    tau = snes_t(c) / 2.197
    print(
        f"{name}: t(10-90 %) {snes_t(c)*1e9:.0f} ns, tau {tau*1e9:.1f} ns; "
        f"after one 186 ns pixel {math.exp(-186e-9/tau)*100:.1f} % remains"
    )

head("A.5  Comb residues and two-pole RC time constants")
for name, s in (
    ("s = 1/2", 0.5),
    ("s = 1/3", 1 / 3),
    ("s = 0", 0.0),
):
    print(
        f"{name:10s} 2-line {abs(math.cos(math.pi*s))*100:5.1f} %  3-line "
        f"{(1+math.cos(2*math.pi*s))/2*100:5.1f} %"
    )
for fc in (0.8e6, 1.3e6, 4.2e6):
    print(
        f"fc {fc/1e6:.1f} MHz -> tau = 0.6436 / (2 pi fc) = {0.6436/(2*math.pi*fc)*1e9:.1f} "
        f"ns"
    )
print(
    "snow: sigma = 10^(-S/N/20):",
    ", ".join(f"{sn} dB " f"{10**(-sn/20):.4f}" for sn in (41, 31, 25, 21)),
)

head("A.6  Aperture correction k for +1 dB at 2.5 MHz with a 4.2 MHz two-pole filter")
tau = 0.6436 / (2 * math.pi * 4.2e6)
hrc = 1 / (1 + (2 * math.pi * 2.5e6 * tau) ** 2)
print(f"|H_RC(2.5 MHz)| = {hrc:.3f}; k = (10^(1/20)/|H| - 1)/2 = {(10**(1/20)/hrc - 1)/2:.3f}")

head("A.7  Spot sigma from width at 5 % of peak")
k5 = 2 * math.sqrt(2 * math.log(20))
line = 405.6 / 225
print(f"width(5 %) = {k5:.3f} sigma; line spacing 405.6/225 = {line:.3f} mm")
for gun, w, h in (("prior art", 2.30, 3.49), ("embodiment 3", 1.94, 3.44)):
    print(f"{gun:13s} sigma {w/k5/line:.3f} x {h/k5/line:.3f} lines")
print(f"Hitachi 100 vs 500 uA: measured {0.45/0.70:.2f}, 3/8 law {(100/500)**0.375:.2f}")

head("A.8  Gap between 240p lines (sigma 0.39 lines at white, L^(3/8), floor 0.35)")


def gap(Lv, s0=0.39):
    s = s0 * max(Lv**0.375, 0.35)
    g = lambda x: sum(math.exp(-0.5 * ((x - n) / s) ** 2) for n in range(-6, 7))
    return 1 - g(0.5) / g(0.0)


for Lv in (1.0, 0.5, 0.25, 0.10):
    print(f"L {Lv:4.2f}: gap {gap(Lv)*100:5.1f} %")

head("A.9  SVM time shift")
w34 = 34 * 16 / math.hypot(16, 9) * 25.4
w27 = 27 * 0.8 * 25.4
print(f"1.7 mm/A x 1.3 A = {1.7*1.3:.2f} mm (documented maximum about 2.2 mm)")
print(
    f"34-inch 16:9 width {w34:.0f} mm: 2.2 mm = {2.2/w34*52.6:.3f} us; "
    f"27-inch 4:3 width {w27:.0f} mm: {2.2/w27*52.6:.3f} us"
)

head("A.10  Fast phosphor decay")
tR = 850 / math.log(10)
print(
    f"red tau = 850/ln10 = {tR:.0f} us; "
    f"green t0 = 35/(sqrt10-1) = {35/(math.sqrt(10)-1):.1f} us; "
    f"blue t0 = {0.2/(math.sqrt(10)-1):.3f} us"
)
t5 = 5 * 63.556
print(
    f"at 5 lines ({t5:.0f} us): red {math.exp(-t5/tR)*100:.0f} %, "
    f"green {100/(1+t5/(35/(math.sqrt(10)-1)))**2:.2f} %"
)

head("A.11  Long afterglow")
TAU = (15, 60, 240, 800)
AMP = {
    "green": (0.007433, 0.003105, 0.000077, 0.001216),
    "blue": (0.008222, 0.002132, 0.000294, 0.000470),
}
PAT = {"green": (0.0095, 0.006), "blue": (0.009, 0.005)}
for ph in ("green", "blue"):
    a = AMP[ph]
    p8, p16 = PAT[ph]
    n = math.log(p8 / p16) / math.log(2)
    f = lambda t: sum(ai * math.exp(-t / ti) for ai, ti in zip(a, TAU))
    law = lambda t: p16 * (t / 16) ** (-n)
    worst = max(abs(f(t) / law(t) - 1) for t in (16, 25, 40, 63, 100, 160, 250, 400, 630, 800))
    print(
        f"{ph}: exponent log(I8/I16)/log2 = {n:.3f}; 4-exp fit at 8 ms {f(8)*100:.3f} %, "
        f"16 ms {f(16)*100:.3f} %"
    )
    print(
        f"   worst deviation 16-800 ms {worst*100:.1f} %; "
        f"at 1 s {(f(1000)/law(1000)-1)*100:+.0f} %; "
        f"at 1.5 s {(f(1500)/law(1500)-1)*100:+.0f} %; sum a = {sum(a)*100:.2f} %"
    )

head("A.12  Halation ring and beam current limiter threshold")
tc = math.degrees(math.asin(1 / 1.52))
print(
    f"critical angle {tc:.1f} deg; "
    f"ring start 2 x 10 mm x tan = {20*math.tan(math.radians(tc)):.1f} mm = "
    f"{20*math.tan(math.radians(tc))/405.6:.3f} of 27-inch height"
)
print(f"limiter: 1.4 mA / (4 mA x 0.75) = {1.4/3:.3f} of full-white average light")
print(f"R-Y standard gain 1.140/2.032 = {1.140/2.032:.3f}")

head("A.13  SMPTE 170M coefficients (IRE form with 7.5 IRE setup)")
print(f"0.925 x 0.4921 = {0.925*0.4921:.4f}; 0.925 x 0.8773 = {0.925*0.8773:.4f}")

head("A.14  NES and Super NES frame phase")
nes = 341 * 262 * 8
print(
    f"NES: {nes} clocks, mod 12 = {nes % 12}; with skipped dot {nes - 8}, "
    f"mod 12 = {(nes - 8) % 12}"
)
snes = 262 * 1364
print(
    f"Super NES: {snes} clocks, mod 6 = {snes % 6}; with short line {snes - 4}, "
    f"mod 6 = {(snes - 4) % 6}"
)

head("A.15  BT.1886 constants")


def bt1886(lw, lb, g=2.4):
    n = lw ** (1 / g) - lb ** (1 / g)
    return n**g, lb ** (1 / g) / n


for lw, lb in ((100, 0.1), (100, 0.0)):
    a, b = bt1886(lw, lb)
    print(f"Lw {lw}, Lb {lb}: a = {a:.2f}, b = {b:.4f}")
print(
    f"red exponential reaches 1 % at "
    f"{850 / math.log(10) * math.log(100) / 1000:.2f} ms (Sony: 1.9 ms)"
)


head("A.16  Halation ring strength against glass transmission")


def ring(T, n=1.52, steps=20000):
    """Light returned in the ring, as a fraction of the light emitted into the glass."""
    t0 = math.asin(1 / n)
    d = (math.pi / 2 - t0) / steps
    tot = 0.0
    for i in range(steps):
        th = t0 + (i + 0.5) * d
        tot += 2 * math.sin(th) * math.cos(th) * T ** (2 / math.cos(th)) * d
    return tot


for T in (0.45, 0.55, 0.85):
    print(f"T {T:.2f}: ring {ring(T)*100:.1f} % ({ring(T)/ring(0.55):.2f} x the T = 0.55 value)")
for t in (8, 10, 12):
    print(f"glass {t} mm: ring starts {2*t*math.tan(math.asin(1/1.52)):.1f} mm from the source")

head("A.17  Scan lines per degree of visual angle, 27-inch 4:3 tube")
H = 27 * 0.6 * 25.4


def lines_per_degree(lines, k):
    return lines / (2 * math.degrees(math.atan(1 / (2 * k))))


for k in (6, 4, 2):
    print(
        f"{k} H ({k*H/1000:.2f} m): 240 lines {lines_per_degree(240, k):.1f}/deg, "
        f"288 lines {lines_per_degree(288, k):.1f}/deg"
    )

head("A.18  Beam current limiter: per-field smoothing coefficient")


def abl_alpha(fps, tau):
    return 1 - math.exp(-1 / (fps * tau))


for fps in (59.94, 50.0):
    print(f"{fps} Hz, tau 55 ms: alpha = {abl_alpha(fps, 0.055):.3f}")

head("A.19  Spot width against mask pitch (US 4,853,592 rule)")
FWHM = 2 * math.sqrt(2 * math.log(2))
print(f"Gaussian: width at 5 % / width at 50 % = {k5 / FWHM:.3f}; exp(-12 x 0.25) = {math.exp(-3):.4f}")
for gun, w in (("prior art", 2.30), ("embodiment 3", 1.94)):
    fw = w / k5 * FWHM
    print(f"{gun:13s} FWHM {fw:.3f} mm = {fw/0.75:.2f} x 0.75 mm pitch, {fw/0.87:.2f} x 0.87 mm pitch")


# ---------------------------------------------------------------- self-tests
head("Self-tests against the values printed in the document")
CHECKS = []


def check(name, got, want, tol):
    CHECKS.append(name)
    if abs(got - want) > tol:
        raise SystemExit(f"FAILED {name}: computed {got!r}, document says {want!r}")


check("A.1 NES s", 1364 / 6 % 1, 1 / 3, 1e-9)
check("A.1 Mega Drive s", 3420 / 15 % 1, 0.0, 1e-9)
check("A.1 PlayStation s", 3412.5 / 15 % 1, 0.5, 1e-9)
check("A.1 Saturn 320 s", 427 / (2 * 61 / 65) % 1, 0.5, 1e-9)
check("A.1 PC Engine 1365/6", 1365 / 6, 227.5, 1e-9)
check("A.2 ACC gain", std / fund_n, 0.712, 5e-4)
check("A.3 trap resonance MHz", 1 / (2 * math.pi * math.sqrt(68e-6 * 28e-12)) / 1e6, 3.65, 0.01)
check("A.3 PU-18 resonance MHz", 1 / (2 * math.pi * math.sqrt(33e-6 * 62e-12)) / 1e6, 3.52, 0.01)
check("A.3 Mega Drive shunt fc MHz", 1 / (2 * math.pi * 1200 * 1000 / 2200 * 180e-12) / 1e6, 1.62, 0.005)
check("A.4 SNES tau to grey ns", snes_t(0.5) / 2.197 * 1e9, 150.2, 0.05)
check("A.7 width at 5 %", k5, 4.895, 5e-4)
check("A.7 prior-art sigma wide", 2.30 / k5 / line, 0.26, 0.005)
check("A.7 prior-art sigma tall", 3.49 / k5 / line, 0.40, 0.005)
check("A.7 embodiment 3 wide", 1.94 / k5 / line, 0.22, 0.005)
for Lv, want in ((1.0, 18), (0.5, 50), (0.25, 80), (0.10, 98)):
    check(f"A.8 gap at L={Lv}", gap(Lv) * 100, want, 0.6)
check("A.9 SVM 34-inch us", 2.2 / w34 * 52.6, 0.15, 0.005)
check("A.9 SVM 27-inch us", 2.2 / w27 * 52.6, 0.21, 0.005)
check("A.12 critical angle", tc, 41.1, 0.05)
check("A.12 ring start mm", 20 * math.tan(math.radians(tc)), 17.5, 0.05)
check("A.12 limiter threshold", 1.4 / 3, 0.467, 5e-4)
check("A.14 NES frame mod 12", nes % 12, 4, 0)
check("A.14 NES short frame mod 12", (nes - 8) % 12, 8, 0)
check("A.14 SNES frame mod 6", snes % 6, 2, 0)
check("A.14 SNES short frame mod 6", (snes - 4) % 6, 4, 0)
a, b = bt1886(100, 0.1)
check("A.15 BT.1886 a", a, 87.03, 0.005)
check("A.15 BT.1886 b", b, 0.0596, 5e-5)
check("A.16 ring T=0.55", ring(0.55) * 100, 5.8, 0.05)
check("A.16 ring ratio 0.85/0.55", ring(0.85) / ring(0.55), 4.84, 0.005)
check("A.17 240 lines at 6 H", lines_per_degree(240, 6), 25.2, 0.05)
check("A.18 alpha 59.94 Hz", abl_alpha(59.94, 0.055), 0.262, 5e-4)
check("A.19 5 %/50 % width ratio", k5 / FWHM, 2.08, 0.005)
check("A.19 prior-art FWHM mm", 2.30 / k5 * FWHM, 1.11, 0.005)
check("A.19 embodiment 3 FWHM mm", 1.94 / k5 * FWHM, 0.93, 0.005)
_print(f"all {len(CHECKS)} self-tests passed")
```

### D.2 Check archive copies and fingerprint PDFs

Reads the `<https://…>` addresses of a source list and asks the Internet Archive for snapshots. Save section 14 as `sources.md` next to it, or adapt the parser.

```python
#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 KALAVER084. MIT licence: free to use, copy, modify and
# redistribute, with this notice; provided "as is", without warranty of any kind.
"""Check (and optionally request) Internet Archive copies of every source URL,
and fingerprint saved PDFs. Standard library only.

    python3 check_archive.py DOCUMENT.md            report which sources have a snapshot
    python3 check_archive.py DOCUMENT.md --save     also request captures of missing ones
    python3 check_archive.py --hash FOLDER          SHA-256 of every PDF in FOLDER

DOCUMENT.md is the record itself: the script reads the source catalogue lines
that start with "- **[KEY]**" and every <https://...> address on them, skipping
addresses that are already archive copies. The archive limits request rates,
so the script waits between calls; a requested capture can take minutes to appear.
"""

import hashlib, json, os, re, sys, time, urllib.parse, urllib.request

UA = {"User-Agent": "crt-record-archive-check/1.0"}


def sources(path):
    out, seen = [], set()
    for line in open(path, encoding="utf-8"):
        m = re.match(r"- \*\*\[([^\]]+)\]\*\*", line)
        if not m:
            continue
        for u in re.findall(r"<(https?://[^>]+)>", line):
            if "web.archive.org" in u or u in seen:
                continue
            seen.add(u)
            out.append((m.group(1), u))
    return out


def get(url, timeout=60):
    with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=timeout) as r:
        return r.read()


def snapshot(u):
    d = json.loads(
        get("https://archive.org/wayback/available?url=" + urllib.parse.quote(u, safe=""))
    )
    c = d.get("archived_snapshots", {}).get("closest")
    return c["url"] if c and c.get("available") else None


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == "--hash":
        folder = sys.argv[2]
        for name in sorted(os.listdir(folder)):
            if name.lower().endswith(".pdf"):
                print(
                    hashlib.sha256(open(os.path.join(folder, name), "rb").read()).hexdigest(),
                    name,
                )
        return
    if len(sys.argv) < 2:
        print(__doc__)
        return
    save = "--save" in sys.argv
    for key, u in sources(sys.argv[1]):
        try:
            snap = snapshot(u)
        except Exception as e:
            print(f"{key}\t{u}\terror: {e}")
            time.sleep(5)
            continue
        if snap:
            print(f"{key}\t{u}\t{snap}")
        elif save:
            try:
                get("https://web.archive.org/save/" + u, timeout=180)
                print(f"{key}\t{u}\tcapture requested")
            except Exception as e:
                print(f"{key}\t{u}\tcapture failed: {e}")
        else:
            print(f"{key}\t{u}\tNO SNAPSHOT")
        time.sleep(2)


if __name__ == "__main__":
    main()
```

---

## Appendix E. Measurement protocol for real hardware

The weakest values in this record (section 13.1 and the ranges of section 13.5) could be settled by measuring real sets. This appendix describes how, so that measurements made by different people can be compared and added to the record. One set is one sample: report each set separately.

**E.1 Record the setup.** Write down, for every measurement:

- Television: maker, model, chassis, tube part number, date of manufacture, region; any modification (RGB mod, recapping, replaced flyback); service-menu values if they can be read.
- Settings: picture or contrast, brightness, colour, tint, sharpness, SVM or "velocity modulation" setting, picture mode, colour temperature.
- Signal: console and board revision, region, cable type (RF, composite, S-video, RGB) and length, any switch or upscaler in the path.
- Room: light level, and whether the set had been on for at least 30 minutes.
- Camera or meter: body, lens and focal length, ISO, shutter, aperture, fixed white balance, raw files; distance to the screen and angle; meter model and calibration date.

**E.2 Test patterns.** Use patterns whose pixel values are known exactly: full-field black, white and grey steps (10, 25, 50, 75, 100 %); a grey ramp; single-pixel horizontal and vertical lines; alternating one-pixel columns; colour bars; a small black square on white; white windows of 1 %, 10 %, 25 %, 50 % and 100 % of the screen area. Freely available 240p test-pattern programs for the common consoles provide most of these.

**E.3 Spot and line gaps.** Photograph the screen centre perpendicularly with a macro lens, at grey steps of 100, 50, 25 and 10 %. Use a shutter time that is a whole number of fields (1/30 or 1/15 s at 60 Hz; 1/25 s at 50 Hz) so that every line is exposed equally. Bracket the exposure so that no step is clipped; clipped highlights hide the gaps. Put a ruler on the glass for scale. Measure the dip between lines as a fraction of the peak, and compare with the gap table of section 9.1. Repeat at a corner to see the spot change.

**E.4 Fine detail and moiré.** Photograph single-pixel lines and alternating columns at the centre and the corners, at a distance where the mask is resolved and at one where it is not.

**E.5 Phosphor persistence.** A [photodiode](#gl-photodiode) (for example a BPW34) with a transimpedance amplifier into an oscilloscope, in a dark room, covered by a red, green or blue full-field. Show a white box for several frames, then black, and record from the first microseconds to two seconds; a logarithmic time axis and several sweep speeds are needed. Subtract the dark level. A high-speed camera of 1000 frames per second or more can replace the photodiode for the slow part. Compare with sections 9.4 and 9.5.

**E.6 Halation.** Measure the luminance at the centre of black squares of several sizes inside a white field, with a spot meter or a calibrated raw photograph, and the luminance of a full black field. The excess over black, against square size, gives both h and the ring profile of section 9.6.

**E.7 Beam current limiter.** Measure the luminance at the centre of white windows of increasing area. The window size at which the centre starts to dim gives the threshold; the photodiode of E.5, recording a step from black to a full white field, gives the time constant (9.7).

**E.8 Cables.** Repeat E.3 and E.4 with the same pattern through each available connection, with identical framing and exposure.

**E.9 Report.** Publish the raw files, the patterns, every field of E.1, and the meter's stated accuracy. Say which values in this record the measurement confirms or contradicts.

---

*End of document. December 2026.*
