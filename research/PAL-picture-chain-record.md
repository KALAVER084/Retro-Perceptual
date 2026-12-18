# The PAL Picture Chain from Game Console to CRT Phosphor

## A consolidated data record for anyone who wants to rebuild it

Compiled December 2026 by KALAVER084.

---

## Abstract

This report consolidates the quantitative data needed to reconstruct how PAL B/G/I video from home game consoles and computers of 1977–2005 appeared on cathode-ray tube televisions and monitors in 625-line countries. It covers console and computer clocks and their subcarrier phase, the SCART RGB connection common in Europe, notch and two-line (2H) comb separation, PAL decoding with phase alternation and one-line delay lines, the electron-beam spot at 625-line spacing, scan velocity modulation, masks, phosphor decay and afterglow at 50 Hz, glass halation and beam current limiting. Every value is given with its source, its kind and a confidence grade; derived values are recomputed in worked derivations and an accompanying program that tests them against the text; assumed values are collected in a single register with their plausible ranges; and gaps are listed with a protocol for the measurements that would close them. It is a companion to an equivalent NTSC record and stands on its own.

**Keywords:** PAL; composite video; SCART; CRT; cathode-ray tube; video game consoles; delay line; comb filter; phosphor persistence; P22; EBU primaries; shadow mask; aperture grille; halation; display simulation.

**Document type:** technical report and data compilation, December 2026. Not peer reviewed; two independent technical reviews were incorporated.

**Licence:** CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/).

## 0. About this document

### 0.1 Purpose

From the late 1970s to the mid-2000s, game consoles and home computers sold in Europe, Australia and much of Asia and Africa produced an analog PAL television signal. That signal travelled through a cable into a cathode-ray tube ([CRT](#gl-crt)) television or monitor, and the picture people saw was shaped by every stage of that path: the console's clocks and [encoder](#gl-encoder), the cable, the television's filters and PAL decoder, the electron beam, the mask, the [phosphors](#gl-phosphor) and the glass.

This document gathers in one place every number found useful for reconstructing that picture, with what each number means, where it came from, how certain it is, how derived numbers were computed, and what is still unknown. It is meant to stand alone: a reader with no access to its sources, and with no knowledge of the software that motivated it, should be able to understand and use it.

A companion document covers the [NTSC](#gl-ntsc) system used in North America and Japan. The two are written to the same plan, section by section, so they can be compared. The physics of the tube (sections 8 and 9) is the same in both; it is repeated here in full so that this document does not depend on the other.

### 0.2 Scope

- **Television system:** [PAL B, G and I](#gl-bgi): 625 lines, 50 [fields](#gl-field) per second, 4.43361875 MHz colour [subcarrier](#gl-subcarrier). B and G were used in most of continental Europe, Australia and many other countries; I in the United Kingdom and Ireland. PAL-M (Brazil), PAL-N (Argentina, Uruguay, Paraguay), SECAM and the "PAL-60" mode of some late consoles are out of scope.
- **Sources of signal:** home consoles from the Atari 2600 to the PlayStation 2 and GameCube; the Commodore 64 and Amiga home computers.
- **Displays:** European consumer televisions of the 1980s to early 2000s, professional studio monitors, and the Commodore 1084S monitor.
- **Time scales:** from tens of nanoseconds (pixel edges) to about a second (phosphor [afterglow](#gl-afterglow)).

### 0.3 How to read the data tables

- **Value**, with units.
- **Kind**:
  - *Standard*: fixed by a broadcast or industry standard.
  - *Datasheet*, *Manual*, *Service manual*: the maker's own document.
  - *Patent*: printed in a patent.
  - *Measured*: an instrument measurement.
  - *Community*: documented by a hardware community (nesdev, emulator authors), usually from measurements or reverse engineering.
  - *Derived*: computed from other values; Appendix A shows the arithmetic.
  - *Assumed* or *Estimated*: chosen without direct evidence; the reason is given.
- **Source**: a code such as [W-NESDEV-PAL], listed in full in section 13.
- **Confidence**: **A** exact or standard; **B** one solid primary source, or consistent community documentation from reverse engineering or measurement; **C** secondary, indirect, a single sample, or borrowed from a similar device; **D** an assumption or an order of magnitude.

Community documentation is rated B at most unless a standard or a maker's document confirms it. A value marked *Assumed* or *Estimated* is never above C, and section 12.3 lists every such value in one place.

### 0.4 Verification status

Sources marked **Read 2026-12** were read for this document. Values carried over from the companion NTSC record for the tube (section 8) were checked against their patents in December 2026 for that record. Where a value could not be traced to a source, the text says so. PAL hardware is less thoroughly documented in public than NTSC hardware, and several tables here are thinner than their NTSC counterparts; section 12 lists what is missing.

[SHA-256](#gl-sha) fingerprints of the source PDFs (Appendix C, item 8) were not computed: the PDFs could not be downloaded where it was prepared. They remain to be added.

### 0.5 Notation

- [fsc](#gl-fsc): the PAL colour subcarrier, 4.43361875 MHz.
- H: one line period, 64 µs.
- "line" as a unit of length: the spacing between the lines of one field on the screen (about 288 visible lines per field in PAL).
- L: [linear light](#gl-linearlight), with reference white = 1.
- v: signal voltage after normalisation, black = 0 and white = 1.
- [U, V](#gl-uv): the scaled colour-difference signals, U = 0.493 ([B − Y](#gl-bmy)), V = 0.877 (R − Y).
- s: the fractional part of the number of subcarrier cycles in one line, i.e. how far the subcarrier phase advances from one line to the next, in cycles.
- Formulas are written in plain notation so they survive any file format: `x^(3/8)` is x to the power 3/8, `exp(x)` is e to the power x.

---

## 1. Primer: how the picture was made

### 1.1 The PAL composite signal

A PAL line lasts 64 µs: a horizontal [sync](#gl-sync) pulse, a [back porch](#gl-backporch) carrying the colour [burst](#gl-burst), and about 52 µs of picture. A frame has 625 lines sent as two [interlace](#gl-interlace)d fields of 312.5 lines, 50 fields per second.

Brightness ([luma](#gl-luma), Y) is the signal level. Colour ([chroma](#gl-chroma)) rides on top as a sine wave at fsc; its amplitude is saturation and its phase is [hue](#gl-hue):

```
S = Y + U sin(phi) ± V cos(phi)
```

This is a normalised form, black 0 and white 1. In volts, measured from [blanking](#gl-blanking) level into 75 Ω, the [composite](#gl-composite) signal of PAL B/G/I is

```
E = 0.7 × [ Y + U sin(phi) ± V cos(phi) ]   (V),   sync tip at −0.3 V
```

with black at 0 V (PAL has no [setup](#gl-setup) pedestal) and white at 0.7 V [S-BT470].

The sign of the V term alternates from line to line. This is the "[phase alternation](#gl-palt) by line" that gives PAL its name. It is what makes PAL robust: if transmission shifts the chroma phase by some angle, the hue error has opposite sign on alternate lines, and averaging two lines cancels it, leaving only a small loss of saturation.

To tell the receiver which sign the current line uses, the burst also swings: its phase alternates between 135° and 225° (±45° around the −U axis).

### 1.2 Lines, fields and 288p

Most game consoles sent 312 or 313 lines per field with no half line, so every field landed on the same [scan lines](#gl-scanline): a progressive picture usually called "[288p](#gl-240p)", although games drew only 224 to 256 of those lines and left the rest as borders. Many games designed for 60 Hz NTSC were sold in Europe with the same picture height, so they appeared with wide black borders and ran about 17 % slower.

The subcarrier phase advances by s cycles from one line to the next. The PAL standard sets 283.75 cycles per line plus a 25 Hz offset (s ≈ 0.75); consoles did not always follow it (section 3). s decides the pattern of colour artefacts and whether a [comb filter](#gl-comb) can separate luma and chroma.

### 1.3 Inside the console

A console's video chip outputs pixels at a [pixel clock](#gl-pixelclock) derived from the same master crystal as the subcarrier. Either it outputs RGB, which an encoder chip turns into PAL composite and [S-Video](#gl-svideo), or it generates the composite waveform directly (NES, Atari 2600, Commodore 64). Many European machines also offered RGB through a [SCART](#gl-scart) cable.

### 1.4 The cable

- **[RF](#gl-rf)**: composite [modulated](#gl-modulator) onto a [UHF](#gl-uhf) channel (B/G, I), received through the antenna input.
- **Composite**: luma and chroma on one wire.
- **S-Video (Y/C)**: luma and chroma on separate wires.
- **RGB via SCART**: the 21-pin SCART (Péritel, Euroconnector) socket, standard on European sets from the 1980s, carried RGB at 0.7 V into 75 Ω plus a [fast-switching](#gl-fastblank) signal. Unlike in North America, RGB was a normal home connection, so many European players saw console games through RGB, with no encoding, separation or decoding at all.

### 1.5 Inside the television

1. **[Y/C separ](#gl-yc)ation.** A [notch](#gl-notch) filter at 4.43 MHz, or (in better sets of the late 1990s) a comb filter. Because of the V alternation, a PAL comb compares lines two apart (a ["2H"](#gl-2h) comb), not adjacent lines.
2. **Luma processing**: [sharpness](#gl-aperture) (peaking).
3. **PAL decoding.** Two synchronous [demodulators](#gl-demod) recover U and V; a V-switch flips the sign of V on alternate lines; and a **[delay line](#gl-delayline)** of one line period averages each line with the one before. Early sets used a glass ultrasonic delay line on the modulated chroma; from the 1990s, [baseband](#gl-baseband) delay-line chips averaged the demodulated U and V. Sets without a delay line ("simple PAL") showed hue errors as alternating light and dark line pairs, "[Hanover bars](#gl-hanover)".
4. **Matrix** to R, G and B, plus brightness and contrast. PAL receivers demodulated on the standard axes: PAL's own error correction made the hue rotations used in NTSC sets unnecessary, and most PAL sets had no hue control.
5. **RGB insertion** from SCART, switched in by the fast-blanking signal after decoding.

### 1.6 The cathode-ray tube

The tube is the same device as in NTSC countries; only the number of lines differs.

- **[Electron guns](#gl-gun)** emit three beams; current sets brightness. A TV tube peaks at about 4 mA.
- **[Deflection](#gl-deflection)** coils sweep the beams across and down the screen, [15 625](#gl-15khz) times and 50 times per second.
- **Spot.** Where a beam lands it forms a roughly [Gaussian](#gl-gaussian) spot some 2 to 3.5 mm across on a 27-inch tube (measured on one tube design, section 8.1), growing with current. With 288 lines per field instead of 240, the lines are 15 % closer together than in NTSC, so the same spot fills the gaps between them more: scanlines show less on a PAL set.
- **Mask.** Aperture grille (Sony [Trinitron](#gl-trinitron)), [slot mask](#gl-slotmask) (most other TVs) or [dot mask](#gl-dotmask) (most PC monitors).
- **Phosphors.** [P22](#gl-p22) family; PAL specified [EBU](#gl-ebu) [primaries](#gl-primaries), close to the NTSC SMPTE C set.
- **Glass.** Light reflected inside the faceplate makes a [halo](#gl-halo) around bright areas ([halation](#gl-halation)).
- **[Beam current](#gl-beamcurrent) limiter ([ABL](#gl-abl))** and **scan velocity modulation ([SVM](#gl-svm))** as in NTSC sets.

### 1.7 50 Hz

At 50 fields per second, large bright areas flicker visibly to many people, more than at 60 Hz. From the mid-1990s, European high-end sets ("[100 Hz](#gl-100hz)" sets) stored each field digitally and showed it twice. That removed large-area flicker but changed motion and added processing; such sets are outside the analog chain described here.

### 1.8 Measurement basics

- **Decibels.** Amplitude ratios as 20 × log10(ratio): −3 [dB](#gl-db) ≈ 0.71, −6 dB ≈ 0.5, −20 dB = 0.1.
- **Signal values and light.** Video signals are [gamma](#gl-gamma)-encoded; arithmetic on light (adding glows, averaging, energy conservation) must be done in linear light.
- **Spots and pulses.** A Gaussian of width parameter [σ](#gl-sigma) has a full width at half maximum of 2.3548 σ and a full width at 5 % of its peak of 4.895 σ.
- **Filters and edges.** A single resistor–capacitor stage responds to a step exponentially with [time constant](#gl-risetime) τ; its [10–90 %](#gl-10-90) rise time is 2.197 τ.
- **Colour.** A [chromaticit](#gl-chromaticity)y is an (x, y) position in the CIE 1931 diagram; a display is described by the chromaticities of its primaries and of its [white point](#gl-whitepoint).

---

## 2. Standards and constants

| Quantity | Value | Kind | Source | Conf. | Notes |
| --- | --- | --- | --- | --- | --- |
| Colour subcarrier fsc | 4.43361875 MHz = 283.75 × 15 625 Hz + 25 Hz; tolerance ±5 Hz | Standard | [S-BT470], [W-WIKI-PAL] | A | The 25 Hz offset adds one cycle every 625 lines. |
| Line rate, line period | 15 625 Hz; 64 µs | Standard | [S-BT470] | A | |
| Active line | 51.95 µs (+0.4 / −0.1) | Standard | [S-BT470], [W-WIKI-PAL] | A | |
| Lines | 625 per frame, [576](#gl-480i) visible; 312.5 per field | Standard | [S-BT470] | A | Consoles: 312 or 313 per field, no half line. |
| Field rate | 50 Hz | Standard | [S-BT470] | A | |
| Colour burst | 10 ± 1 cycles (2.25 ± 0.23 µs), starting about 0.9 µs after sync; phase 135° and 225° on alternate lines (±45° around −U) | Standard | [W-WIKI-PAL] | A | |
| Luma | Y = 0.299 R + 0.587 G + 0.114 B | Standard | [S-BT470] | A | Same weights as NTSC, although EBU primaries would give 0.222, 0.707, 0.071 (Appendix A.10). |
| Colour difference scaling | U = 0.493 (B − Y), V = 0.877 (R − Y) | Standard | [S-BT470] | A | |
| Signal levels | composite 1.0 V p-p into 75 Ω; sync 0.3 V below blanking; white 0.7 V above blanking; black = blanking (no setup) | Standard | [S-BT470], [W-SCART] | A | |
| Luma bandwidth | 5.0 MHz (B/G), 5.5 MHz (I) | Standard | [W-WIKI-PAL] | A | |
| Chroma bandwidth | about 1.3 MHz for each colour-difference signal | Standard | [W-WIKI-PAL] | A | |
| Sound carrier above vision | 5.5 MHz (B/G), 6.0 MHz (I); channel 7 MHz (B), 8 MHz (G, I) | Standard | [W-WIKI-PAL] | A | |
| Assumed [display gamma](#gl-gammaassumed) | 2.8 (B/G) | Standard | [W-WIKI-PAL] | B | Real sets were closer to 2.2–2.5; the 2.8 is the figure in the standard. |
| Reference transfer (BT.1886) | L = a × max(V + b, 0)^2.4, with a = (Lw^(1/2.4) − Lb^(1/2.4))^2.4 and b = Lb^(1/2.4) / (Lw^(1/2.4) − Lb^(1/2.4)) | Standard, used here as an approximation of a CRT | [S-1886] | B | A reference for studio displays, not a measurement of any historical set. With Lb = 0 it reduces to L = Lw × V^2.4. Example: Lw = 100, Lb = 0.1 [cd/m²](#gl-cdm2) gives a = 87.0, b = 0.0596 (Appendix A.14). |
| Primaries (EBU) | R (0.64, 0.33), G (0.29, 0.60), B (0.15, 0.06) | Standard | [W-WIKI-PAL] | A | |
| White point | [D65](#gl-d65) (0.3127, 0.3290) | Standard | [W-WIKI-PAL] | A | Factory whites of consumer sets are not documented here. |
| Digital sampling (625 lines) | 13.5 MHz, 864 samples per line (720 active) | Standard | [S-601] | A | Used by later consoles and DVD players. |

---

## 3. Console video signals

### 3.1 Clocks and subcarrier phase

For each console: [master clock](#gl-masterclock), pixel clock, subcarrier cycles per line, per-line advance s, lines and frame rate. All values are community documentation from reverse engineering and measurement, except the BT.601 row, which is a standard. The PAL standard's own s is 0.7516 (283.75 cycles plus the 25 Hz offset); a console with s = 0.75 follows it.

| Console | Master / video clock | Pixel clock | Cycles per line; s | Lines per field; frame rate | Source | Conf. |
| --- | --- | --- | --- | --- | --- | --- |
| NES (2C07 [PPU](#gl-vdp)) | 26.6017125 MHz = 6 fsc | master / 5 = 5.3203 MHz (1.2 fsc); 341 dots per line | 341 × 5/6 = 284⅙; s = 1/6 (60° per line) | 312; 50.007 Hz | [W-NESDEV-PAL] | B |
| Super NES | 21.28137 MHz = 4.8 fsc (17.734475 MHz crystal × 6/5) | 1364 master clocks per line, 340 dots (4 of them 5 clocks long) | 1364 / 4.8 = 284⅙; s = 1/6 | 312 (313 on even frames with interlace); 50.007 Hz | [W-SNESDEV-TIMING] | B |
| Mega Drive | 53.203424 MHz = 12 fsc | 6.6504 MHz (320 mode, 1.5 fsc); 5.3203 MHz (256 mode, 1.2 fsc) | 3420 / 12 = 285 exactly; s = 0 | 312; 49.86 Hz | [W-SEGARETRO-MD], [F-GENDEV] | B |
| Master System | same master clock | 5.3203 MHz (1.2 fsc); 342 dots per line | 285; s = 0 | 313; 49.70 Hz | [W-SEGARETRO-SMS] | B |
| PlayStation | 53.203425 MHz = 12 fsc (nominal) | video clock ÷ 10, 8, 7, 5, 4 for 256, 320, 368, 512, 640 pixels | 3406 / 12 = 283.833; s = 0.833 (300° per line) | 314 (312.5 interlaced); 49.76 Hz (50.00 interlaced) | [W-PSXSPX] | B |
| Nintendo 64 | VI clock 17.734475 MHz × 14/5 = 49.6565 MHz = 11.2 fsc | depends on mode | 3178 / 11.2 = 283.75 exactly; ["leap" lines](#gl-leap) of 3182–3183 clocks add about half a cycle per field; s = 0.75 (standard) | 312 / 313; 50 Hz | [W-N64BREW-VI] | B |
| Sega Saturn | 28.4375 MHz or 26.8426 MHz; dot clock = video clock / 4 | 7.109375 MHz (352 mode) | 352 mode: 455 dots = 64.000 µs = 283.75 cycles; s = 0.75 (standard) in 352 mode; 320 mode not documented | 312 (256 lines visible possible); 50 Hz | [W-SEGARETRO-SATURN], [F-GENDEV-SATURN] | C |
| PlayStation 2, GameCube, Dreamcast | 13.5 MHz sampling (assumed for Dreamcast) | — | 864 samples = 283.75; s = 0.75 | 312 / 313; 50 Hz | [S-601] | B |
| Atari 2600 (PAL TIA) | [colour clock](#gl-colourclock) 3.546894 MHz = 0.8 fsc | 1 dot per clock; 228 clocks per line, 160 visible | 228 × 1.25 = 285; s = 0 | 312; 49.86 Hz | [W-TIA-PAL], [F-ATARIAGE] | B |
| Commodore 64 (6569 VIC-II) | colour clock 17.734475 MHz; dot clock 7.881984 MHz = 16/9 fsc | 504 dots per line (63 CPU cycles × 8) | 504 × 9/16 = 283.5; s = 1/2 | 312; 50.125 Hz | [W-VIC-BAUER], [W-MAME-VIC] | B |
| Amiga (OCS/ECS, PAL) | colour clock 3.546895 MHz = 0.8 fsc | 7.09379 MHz (low resolution, 2 per colour clock); 14.18758 MHz (high) | 227 colour clocks × 1.25 = 283.75; s = 0.75 (standard) | 312, or 312/313 alternating when interlaced; 50 Hz | [W-AMIGA-HRM], [W-AMIGA-FACTS] | B |

Notes:

- **Clock ratios.** Every master clock above except the Saturn's is an exact small multiple of fsc, so the subcarrier phase of each pixel is fixed by its position (Appendix A.3).
- **PlayStation clock.** One reference derives the PAL video clock as the CPU clock × 11/7 = 53.2224 MHz rather than 12 fsc; it uses that figure for dot clocks and frame rates [W-PSXSPX]. The difference is 0.04 %.
- **NES.** The pre-render line is never shortened on PAL, and 312 is a multiple of 6, so the colour artefact pattern is identical on every field ("dirty stills, clean motion") [W-NESDEV-PAL].
- **Consequences of s** (section 5): s = 0 (Mega Drive, Master System, Atari 2600) puts the same subcarrier phase on every line, so a comb filter cannot separate luma and chroma; s = 0.75 (N64, Amiga, later consoles) follows the standard and combs separate it fully; s = 1/6 (NES, Super NES) and 0.833 (PlayStation) give a 6-line artefact pattern and partial separation.

### 3.2 NES PAL waveform (2C07)

[W-NESDEV-PAL], read 2026-12:

- The 2C07 generates composite directly, as the NTSC 2C02 does: a square wave between two levels per pixel, from twelve oscillators at fsc phases. The colour generator runs at about 53.2 MHz (twice the master clock); a dot lasts 10 generator cycles (about 188 ns) against 12 per subcarrier cycle.
- Because V alternates every line, there is no fixed mapping from palette entry to a single phase. Hues share oscillators in pairs that swap between alternate lines: 3 and 2, 4 and 1, 5 and C, 6 and B, 7 and A, 8 and 9.
- Burst: the standard puts it 135° from the U axis; the NES outputs about 120°, a non-standard burst. It has the phase of colour 7 (−U + V). The result is a hue shift of about 15° relative to NTSC NES colours, partly cancelled by differential phase distortion on brighter colours.
- Line timing (in dots, 341 per line): horizontal sync from dot 277 for 25 dots; burst from dot 306 for 15 dots; picture from dot 5 for 252 dots.
- Pixel aspect ratio about 1.386 : 1 (wider than tall), against 1.143 : 1 on NTSC.
- Output voltages of the 2C07 are not documented separately; the NTSC 2C02 measurements in the companion record are the closest data.

### 3.3 Encoders

PAL consoles with an internal RGB stage used encoder chips that support both standards. The Sony CXA1645 (Saturn, PlayStation) and CXA1145 (Mega Drive) datasheets give their colour-bar specifications for NTSC; no PAL-specific encoder tolerances were found. Encoders' typical values follow the standard, so a standard PAL encoder is the right starting point (C). The luma [traps](#gl-trap) documented for the NTSC versions of these consoles have not been confirmed on PAL boards (section 12).

Many PAL consoles and computers also delivered RGB on SCART or a DIN socket (Mega Drive, Super NES, PlayStation, Amiga, and others), bypassing the encoder.

---

## 4. Connections

### 4.1 RF

| Quantity | Value | Kind | Source | Conf. |
| --- | --- | --- | --- | --- |
| Video bandwidth through the channel | 5.0 MHz (B/G), 5.5 MHz (I) nominal | Standard | [W-WIKI-PAL] | B |
| Sound carrier | 5.5 MHz (B/G), 6.0 MHz (I) above vision | Standard | [W-WIKI-PAL] | B |
| Channel width | 7 MHz (B, VHF), 8 MHz (G and I, UHF) | Standard | [W-WIKI-PAL] | B |

Console RF modulators were usually UHF (channel 36 was a common default in the UK and much of Europe). Their measured response and noise were not found; the NTSC record's [TASO](#gl-taso)-based noise grades describe the visual effect of [carrier-to-noise](#gl-cn) ratio and apply to PAL reception in the same way.

### 4.2 SCART (Euroconnector)

Standard EN 50049-1 (CENELEC), also [IEC](#gl-iec) 933-1 [W-SCART], read 2026-12:

| Pin | Signal | Level, impedance |
| --- | --- | --- |
| 7, 11, 15 | Blue, green, red inputs | 0.7 V p-p, 75 Ω (pin 15 also carries S-Video chroma, 0.3 V burst, on sets that support it) |
| 16 | Fast switching (RGB select) | 0–0.4 V: composite; 1–3 V: RGB; 75 Ω; may switch at up to 3 MHz to overlay RGB on composite |
| 8 | Status (slow switching) | 0–2 V: internal TV; 4.5–7 V: external source, 16:9; 9.5–12 V: external source, 4:3 |
| 19 | Composite video output | 1 V p-p including sync, 75 Ω |
| 20 | Composite video input (also luma for S-Video, and sync for RGB) | 1 V p-p including sync, 75 Ω |

RGB entered after the decoder, into the [jungle chip](#gl-jungle)'s RGB insertion inputs. The bandwidth of those inputs is not documented here.

### 4.3 Receiver bandwidths

| Quantity | Value | Kind | Source | Conf. |
| --- | --- | --- | --- | --- |
| Luma | 5.0 MHz (B/G), 5.5 MHz (I): the broadcast limit; individual sets were not measured | Standard | [W-WIKI-PAL] | B |
| Chroma (each colour difference) | about 1.3 MHz in the standard; receivers' demodulation bandwidth not found. NTSC consumer decoders of the period documented 0.5–1.5 MHz; PAL sets will have varied similarly | Standard | [W-WIKI-PAL] | C |

---

## 5. Separating luma and chroma

### 5.1 Notch separator

Most PAL sets separated luma and chroma with a trap at 4.43 MHz and a chroma [band-pass](#gl-bandpass) around it; Philips' integrated TV processors of the 1990s (TDA8362/TDA884x families) contain an integrated chroma trap and band-pass [D-TDA884X]. The trap's width and depth in those chips were not recorded.

### 5.2 Comb filters

Because the V component inverts on every line, adjacent PAL lines cannot simply be subtracted. A PAL comb uses lines two apart ("2H"): with the standard s = 0.75, the subcarrier advances 1.5 cycles over two lines, so chroma is exactly inverted while the V alternation has returned to the same sign.

```
C = (S(n) − S(n−2)) / 2,     Y = S − C
chroma left in luma = |cos(2π s)|
```

**Philips TDA9181, "Integrated multistandard comb filter"** (objective specification, 2000-11-22) [D-TDA9181], read 2026-12: an [adaptive](#gl-adaptive) PAL/NTSC comb with two internal delay lines; one delay line delays by 1H for NTSC and 2H for PAL; it supports PAL B, G, H, D, I, M, N and NTSC M; it has no chroma trap, giving sharper vertical luma transients; luma processing delay in comb mode is 650 ns for PAL B/G/H/D/I. It accepts fsc or 2 fsc as clock reference.

Chroma left in luma by a 2H comb, for each console's s (Appendix A.6):

| Console | s | Residue |
| --- | --- | --- |
| Nintendo 64, Amiga, Saturn (352), PS2, GameCube, Dreamcast | 0.75 | 0 % |
| NES, Super NES | 1/6 | 50 % |
| PlayStation | 0.833 | 50 % |
| Mega Drive, Master System, Atari 2600 | 0 | 100 % (a comb would also cancel the colour) |
| Commodore 64 | 1/2 | 100 % |

Real combs were adaptive and fell back to a notch where lines differed. The adaptation logic of one commercial comb is published: Raytheon's US 5,663,771, *Adaptive video comb filter with legalized output signals* (D. L. Raby; filed 1996-06-13, granted 1997-09-02) [P-5663771]. It forms several comb outputs from the current and stored lines (for NTSC six architectures, from two-tap combs with the line above or below to a three-tap comb; for PAL, C − (A + B)/2 and C + (A + B)/2 over a two-line delay), compares the magnitude and phase of each with a plain band-pass filtered version of the composite signal, and treats a comb output as "illegal" when it exceeds the band-pass signal in either. The illegal output is replaced by another comb or cross-faded toward the band-pass output, pixel by pixel. No numeric thresholds are given. Other makers' logic remains unpublished, so the table is still the worst case. Some European Sony sets list "PAL comb" as a model option that was switched off in some regional variants [M-SONY-KV21FT1].

---

## 6. PAL decoding

### 6.1 Demodulation axes

PAL decoders demodulated on the standard axes.

**Philips TDA3561A, PAL decoder** (product specification, September 1982) [D-TDA3561A], read 2026-12:

| Quantity | Value |
| --- | --- |
| (B−Y)/(R−Y) demodulated amplitude | 1.78 ± 10 % (standard: 2.032/1.140 = 1.78) |
| (G−Y)/(R−Y), no B−Y signal | −0.51 ± 10 % |
| (G−Y)/(B−Y), no R−Y signal | −0.19 ± 25 % |
| Phase between R−Y and B−Y references | 90° (85–95°) |
| Burst input amplitude | 100 mV p-p typical |

These are the standard's matrix values (G − Y = −0.51 (R − Y) − 0.19 (B − Y)).

**Sanyo LA76810A, PAL chroma block** (datasheet No. A0252) [D-LA76810A], checked 2026-12: demodulation output ratio R−Y/B−Y 0.56 (0.50–0.67); G−Y/B−Y −0.19 (−0.21 to −0.17); G−Y/R−Y −0.51 (−0.56 to −0.46); angle between R−Y and B−Y 90° (85–95°). The same chip demodulates NTSC at 104° (99–109°) with an R−Y/B−Y ratio of 0.90, the Japanese-style axes of section 7.2 of the NTSC record: one chip, standard axes for PAL and non-standard axes for NTSC. The later Philips TDA8366 states that its demodulation angle and gain ratio "are adapted to the standard" for PAL and NTSC [D-TDA8366]; the TDA884x family offers a "PAL/NTSC (Japan)" matrix and, in some versions, a separate "NTSC Japan/USA" matrix [D-TDA884X].

Other PAL decoders of the period: Philips TDA3565 (PAL decoder, 1986) [D-TDA3565]; Philips / SGS-Thomson TDA3562A (PAL/NTSC one-chip decoder) [D-TDA3562A].

### 6.2 The delay line

| Quantity | Value | Kind | Source | Conf. |
| --- | --- | --- | --- | --- |
| Glass (ultrasonic) delay line on modulated chroma | 283.5 subcarrier cycles = 63.943 µs | Derived | — | A |
| Philips TDA4661 baseband delay line | two switched-capacitor comb filters, one line (64 µs) delay; 3 MHz internal clock from a 6 MHz oscillator line-locked by the [sandcastle](#gl-sandcastle) pulse; inputs ±(R−Y) 525 mV and ±(B−Y) 665 mV p-p; gain 5.8 dB typ. (5.3–6.3) for PAL and NTSC | Datasheet (December 1994), read 2026-12 | [D-TDA4661] | A |
| Later equivalents | TDA4662, TDA4665 (PAL/NTSC/SECAM) | Datasheet | [D-TDA4661] | B |

Philips' TDA8362 jungle sends R−Y and B−Y to a TDA4661 and takes them back [D-TDA8366]. The TDA4661 also comb-filters NTSC colour-difference signals to reduce [cross-colour](#gl-crosscolour).

**Effect.** Averaging two lines whose V components were transmitted with opposite signs turns a phase error θ into no hue error and a saturation factor of cos θ: 0.985 at 10°, 0.940 at 20°, 0.866 at 30° (Appendix A.7). The price is lower vertical colour resolution: colour is averaged over two lines. A decoder without a delay line ("[PAL-S](#gl-pald)") shows the error as alternating line pairs, Hanover bars [W-WIKI-PAL].

### 6.3 Black level, hue, transfer

- **Black level.** PAL has no setup: black equals blanking. There is no equivalent of the NTSC 7.5 [IRE](#gl-ire) problem.
- **Hue control.** Not needed for PAL. Multistandard jungle chips have a hue control (for example the TDA8362 [D-TDA8366]); in such chips it typically acts in NTSC mode only (C).
- **Transfer.** The standard assumes a display gamma of 2.8; actual sets were nearer 2.2–2.5 (C).

---

## 7. Television sets

Fewer European sets have been documented in public with their jungle chip, separator and tube than North American ones. The entries below are those for which a service manual or database page was found; section 12 lists what would fill the gap.

| Set | Colour systems | Y/C separation | Inputs | Tube | Other | Source | Conf. |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Sony KV-29E1 (29", Super Trinitron) | PAL, SECAM; NTSC 3.58 and 4.43 on video input only; B/G/H, D/K, I variants | "Digital comb filter (high resolution)" | 21-pin Euro connector (SCART) | Super Trinitron, about 68 cm visible | "100 Hz Digital Plus": field-doubling digital processing | [M-SONY-KV29E1] | B |
| Sony KV-21FT1 (B, E, K, U variants) | PAL, SECAM; NTSC 3.58 / 4.43 on video input | "PAL comb" listed as a variant option, OFF on these variants | SCART | Trinitron | | [M-SONY-KV21FT1] | B |
| Sony KV-24LS35 (B, E, U variants) | PAL, SECAM; NTSC 3.58 / 4.43 on video input | "PAL comb" OFF on these variants | SCART, S-Video (4-pin DIN), RGB priority option | Trinitron | | [M-SONY-KV24LS35] | B |
| Sony KV-2585AS (Australia, GP-1A chassis) | PAL, PAL 60, NTSC 4.43, NTSC 3.58; B/G | — | video in | Trinitron | | [M-SONY-KV2585AS] | B |
| Sony PVM-14M2E, PVM-20M2E (European versions of the PVM-14M2U / 20M2U) | PAL, NTSC | — | composite, S-Video, RGB | assumed the same tubes as the U models: [aperture grille](#gl-grille) 0.25 mm and 0.40 mm | | — | C |
| Commodore 1084S, PAL (13" monitor) | PAL | notch | composite, separate luma/chroma, RGB (DIN) | slot mask, 0.42 mm (the NTSC version's Philips M34EAQ) | PAL decoder chip not identified | [W-CRTDB] | C |

**Common features of European sets.** SCART with RGB was standard from the 1980s. Multistandard decoding (PAL, SECAM, NTSC 4.43 and 3.58 on the video inputs) was common in the 1990s, so NTSC consoles and video players could be shown on European sets, usually at 60 Hz with NTSC colour. Many late-1990s sets processed the picture digitally at 100 Hz; those are outside the analog model of this document.

**Decoders in European sets.** Philips integrated TV processors (TDA8362 and TDA884x families) with an external or integrated baseband delay line were widespread in non-Sony sets [D-TDA884X], [D-TDA8366]. Sony sets used Sony jungle chips whose PAL datasheets were not found.

---

## 8. The tube

The tube's physics is the same as in NTSC sets. Values here are the same data as in the companion NTSC record, with the PAL line count applied where it matters.

### 8.1 Electron beam spot size

**Measured spot sizes, 27-inch 110° tube (27V110°), centre of screen, 4 mA beam current, full width at 5 % of peak current density** [P-EP0443582] (RCA Thomson Licensing; priority US 07/483,487, 1990-02-22):

| Gun | Width × height |
| --- | --- |
| Prior-art gun (rectangular G4 apertures) | 2.30 × 3.49 mm |
| Embodiment 1 (race-track recesses) | about 2.5 × 4.2 mm |
| Embodiment 2 (slotted electrodes) | about 2.26 × 3.68 mm |
| Embodiment 3 (race-track recesses in G3/G5) | 1.94 × 3.44 mm |
| Embodiment 4 (rectangular slots in G4) | about 1.96 × 3.49 mm |

- For a Gaussian, the full width at 5 % of peak is 4.895 σ.
- A 27" tube's visible height is about 405.6 mm. With about 287.5 visible lines per PAL field the line spacing is 1.41 mm (1.80 mm in NTSC). In units of line spacing the prior-art spot is σ = 0.33 wide × 0.51 tall (Appendix A.5).
- The patent does not say whether 4 mA is one gun or all three: sizes may be off by about ±20 % for that reason.

**Spot size against current** [P-5814930] (Hitachi; 21" and 18" monitor tubes): 0.45 mm at 100 µA, 0.57 mm at 300 µA, 0.70 mm at 500 µA.

**Growth with current.** [Space charge](#gl-spacecharge) makes spot size grow as the 3/8 power of current (Morrell et al., RCA, 1974 [B-MORRELL]); current is proportional to light:

```
σ(L) = σ_white × max(L^(3/8), m)
```

The floor m is not documented for TV tubes; about 0.35 is an estimate (D). It is a free parameter, not a measured property of any tube, and a simulation should expose it as experimental.

**Gap between lines in a PAL field** (σ = 0.505 lines at white; Appendix A.5):

| Light L | 1.00 | 0.50 | 0.25 | 0.10 |
| --- | --- | --- | --- | --- |
| Gap (dip between lines as a fraction of the peak) | 3 % | 18 % | 50 % | 87 % |

On the same tube with NTSC's line spacing the gaps would be 18, 50, 80 and 98 %. On a PAL set, scan lines are barely visible in bright areas and much less prominent in mid-tones. A game that draws only 224 or 240 of the 288 available lines keeps the same line spacing and simply leaves borders.

**Shape of the spot.** The Gaussian above is a convenience, not a measurement:

- Real spots have a bright core and a dim, wide halo. Hitachi engineers who measured colour-CRT beam profiles at six screen points for each of the three guns found that two levels, 3 % of peak (the halo) and 30 % of peak (the core), predicted inspectors' focus ratings; a single width did not [B-ASANO1995]. A one-σ model describes the core only.
- How wide a "line" is depends on the profile. IBM noted that the shrinking-raster method gives the width at about 60 % of peak for a Gaussian spot, but anywhere from 50 to 85 % of peak on shadow-mask tubes, whose spots are not Gaussian [P-4408163].
- The spot changes over the screen. Hitachi describes a round spot at the centre, a laterally stretched spot with halo at the left and right edges, a sideways bulge with halo at the top and bottom, and a larger, rotated spot with halo in the corners [P-5461278]; Samsung's dynamic-focus gun was designed against the core-plus-halo spot that the deflection field produces toward the periphery [P-5523648].
- The three guns of an in-line gun are not identical: the outer two are off the tube axis and see the deflection field differently. No per-gun spot sizes for consumer tubes were found.

No halo amplitudes or edge spot sizes for a consumer TV tube were found. A model that adds a second, wide component of a few per cent of the core's energy, and lets the spot grow toward the edges, would be closer to a real tube; its numbers would be estimates (D).

**A design rule linking spot and mask.** Rockwell's US 4,853,592 (L. R. Strathman; filed 1988-03-10, granted 1989-08-01) [P-4853592] models the beam as Gaussian, J = exp(−12 (r/d)²) with d the diameter at 5 % of the centre current density, and states that the 5 % diameter is about twice the 50 % diameter (a Gaussian gives 2.08); that on shadow-mask tubes the width at 50 % should not be smaller than the mask [pitch](#gl-pitch) (1.1 to 1.2 times the pitch for text); and that the spot at 50 % should not subtend less than 1 minute of arc, nor the spot at 5 % less than 2. The 27" spots of this section meet the mask rule: their widths at 50 % are 1.11 mm (prior art) and 0.93 mm (embodiment 3), 1.1 to 1.5 times the horizontal pitches of 27" consumer tubes: 0.75 mm on a later curved Trinitron, 0.80–0.87 mm on slot masks [W-CRTDB] (Appendix A.19).

### 8.2 Scan velocity modulation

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

**Note.** Some SVM figures that circulate in secondary notes (a "1 to 3 mm/A" coil sensitivity, a "±0.29 MHz" trap width, a "±30 ns" alignment tolerance, a "1.4 A" coil current) could not be found in the patents checked; the values above are the ones that could. Philips' trap patent was written with SECAM in mind (trap at 4.33 MHz); in a PAL set the trap sits at the PAL subcarrier, 4.43 MHz.

**Source of the coil figures.** The coil data come from US 5,223,769, *Scan velocity modulation apparatus* (Videocolor S.A.; inventors B. Priere, J.-P. Fourche and A. Dossot; priority EP 90403183, 1990-11-09; granted 1993-06-29) [P-5223769], written for a "34 V" 16:9 tube. A blog also reproduces the patent text, without its number [W-THOMSON-29DF45E]. They describe one maker's coil; other makers' coils may have been stronger or weaker.

**Mechanism.** The SVM coil is fed with the time derivative of luma. On a dark-to-bright edge the beam slows down on the bright side and speeds up on the dark side, so bright areas become narrower and brighter and edges steeper. Light is redistributed, not added.

### 8.3 Masks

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
| Rule against [moiré](#gl-moire) | vertical slot pitch ≈ 8/(2n − 1) times the scan-line pitch (n integer: 8, 8/3, 8/5, 8/7…) | [P-4186326] |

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

### 8.4 Phosphors: fast decay

P22 is not one material. It is the JEDEC designation for the group of red, green and blue phosphors used in colour picture tubes, and the materials behind it changed over the decades. Each curve in this document is tied to a formulation.

**Early P22 (RCA, 1961)** [R-RCA-TPM1508A], read 2026-12, page 8, time to decay to 10 % of initial brightness:

| Type | Blue | Green | Red |
| --- | --- | --- | --- |
| Sulfide–silicate–phosphate | ZnS:Ag, 22 µs | Zn₂SiO₄:Mn, 25 ms | Zn₃(PO₄)₂:Mn, 28 ms |
| All-sulfide (introduced 1960) | ZnS:Ag, 22 µs | (Zn,Cd)S:Ag, 60 µs | (Zn,Cd)S:Ag, 60 µs |

The 25–28 ms silicate and phosphate phosphors smeared moving pictures; the all-sulfide screen replaced them from late 1960 with higher brightness and shorter persistence [R-RCA-COLOR]. Neither 1961 formulation is what the consoles of this document were seen on.

**Rare-earth P22 (late 1960s onward; the tubes of the 1980s–2000s)**: red Y₂O₂S:Eu (europium-doped yttrium oxysulfide), green ZnS:Cu,Al, blue ZnS:Ag. These are the materials named in the Sony patent of section 8.5. Their fast decay, from secondary tables:

| Phosphor | Composition | Decay to 10 % | Shape | Source | Conf. |
| --- | --- | --- | --- | --- | --- |
| Red | Y₂O₂S:Eu | about 850 µs (a few hundred µs to 1 ms by blend) | exponential | [W-EPANORAMA], [D-NICHIA] (transcribed) | C |
| Green | ZnS:Cu,Al (some blends with Au) | about 35 µs | fast drop and long tail | same | C |
| Blue | ZnS:Ag | about 0.2 µs | fast drop and long tail | same | C |

Sources do not always say whether a time is to 10 % or to 1/e, and exact values depend on the activator concentrations each maker used. The red value can be cross-checked against the Sony patent's time to fall to 1/100 (1.9 ms, section 8.5): an exponential reaching 10 % at 850 µs reaches 1 % at 1.70 ms, 11 % short of it (Appendix A.15). The green and blue "time to 10 %" values describe the first microseconds only; their slow tail is the separate phenomenon of section 8.5.

**Cross-check from vision science.** A study of display timing for vision experiments quotes 1.5 to 6 ms to 10 % for P22 (from Sherr, 1993), describes the decay as exponential at first and then following a power law, and shows the red channel of an Iiyama HM204DT monitor reaching full light about 0.18 ms after the beam and falling to zero within 2 ms [B-ELZE2010]. The red measurement agrees with the 850 µs and 1.9 ms above, and the exponential-then-power-law shape is the split between this section and section 8.5. The 1.5–6 ms range is far longer than the green and blue times above; it probably describes a different quantity (the light of an area including the start of the slow tail) or older formulations, and is not used (C).

Suggested curves (Appendix A.11):

```
red:          I(t) = exp(−t / τR),            τR = 850 µs / ln 10 = 369 µs
green, blue:  I(t) = 1 / (1 + t/t0)^2,         t0 = t10 / (√10 − 1)  (16.2 µs green, 0.09 µs blue)
```

At five line periods (318 µs) after the beam passes, red keeps 42 % and green 0.2 %: the moving spot leaves a short trail that ends in red.

### 8.5 Phosphors: long afterglow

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

The exponents are log(I8/I16) / log 2 (Appendix A.12). A tail made to end near 1.5 s can be approximated, for frame-by-frame simulation, by four exponentials with τ = 15, 60, 240 and 800 ms:

| Phosphor | a₁ (15 ms) | a₂ (60 ms) | a₃ (240 ms) | a₄ (800 ms) |
| --- | --- | --- | --- | --- |
| Green | 0.007433 | 0.003105 | 0.000077 | 0.001216 |
| Blue | 0.008222 | 0.002132 | 0.000294 | 0.000470 |

```
per frame of length T, for each term i:   y_i ← y_i × d_i + a_i × L × (1 − d_i),   d_i = exp(−T/τ_i)
displayed light:                           L' = L × (1 − Σ a_i) + Σ y_i
```

This conserves energy: a still picture is unchanged, and after a bright object disappears the residue is Σ aᵢ dᵢᵏ after k frames. Checked against the power law (Appendix A.12): within 6.5 % (green) and 7.4 % (blue) from 16 to 800 ms; 10 % and 7 % low at 1 s, and about 35 % low at 1.5 s, as intended. At 8 ms it gives 0.84 % and 0.74 %, 12–17 % below the patent; 8 ms is inside one 60 Hz frame and does not matter at that rate.

**At 50 Hz.** Frames last 20 ms instead of 16.7 ms, so each frame samples the tail later. Residue of a long-lit object after 1, 2, 4 and 8 frames (Appendix A.9): green 0.54 %, 0.33 %, 0.20 %, 0.13 %; blue 0.44 %, 0.24 %, 0.12 %, 0.07 % (at 60 Hz: green 0.61, 0.38, 0.23, 0.14 %; blue 0.51, 0.28, 0.15, 0.08 %). In time the tail is the same; per frame it is slightly fainter.

Visible result: behind a bright object that was lit for a few frames, about 0.4–0.5 % of its brightness remains (roughly 12 to 17 levels out of 255 on an 8-bit display after gamma encoding), falling to a few levels within about 80 ms. It shows as a faint blue-green trail over dark backgrounds. This was first noticed on video of an NTSC set; the phosphors are the same in PAL sets.

**Limits of the extrapolation.** Only two points are measured, at 8 and 16 ms, for one formulation in one patent. Everything later than 16 ms is a power law through those two points, chosen to end near 1.5 s. The real tail could fall faster (if one decay process dominates) or slower (if deep traps release charge for longer), and other makers' phosphors may differ by a factor of several. The visible part of the effect, the first 100 ms or so, therefore rests on two numbers (D).

### 8.6 Glass: halation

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
| Halation h | 3.5 % (IEC limit, small black square surrounded by white) | Standard (via [NIDL](#gl-nidl) reports) | [R-NIDL-F520] | C for TVs |
| Measured | 3.88 % on a 21" Sony GDM-F520 colour monitor; 1.8 % on a monochrome monitor | Measured | [R-NIDL-F520], [R-NIDL-DS2100] (transcribed) | B |
| Glass transmission classes | dark [tint](#gl-tint) 40–50 %; semi-tint 50–60 %; clear 80–90 % (about 85 % preferred in that patent) | Patent, re-read | [P-6639346] (Samsung, granted 2003-10-28) | B |
| Glass thickness at centre | about 10 mm assumed for a 27" tube | Assumed | — | D |
| Ring start | 2 × 10 mm × tan 41.1° = 17.5 mm = 0.043 of a 27" picture height; about 80 % of the ring's light within 0.08 of picture height (with T = 0.55) | Derived | — | C |

No halation measurement of a consumer TV was found; the value may differ with glass thickness and tint.

**Sensitivity to the glass.** The ring crosses the glass twice at a slant, so its strength depends steeply on the transmission T. With the formula above, the light returned in the ring, as a fraction of the light sent into the glass, is 2.9 % for T = 0.45 (dark tint), 5.8 % for T = 0.55 and 27.8 % for T = 0.85 (clear): clear glass gives about five times the ring of semi-tint glass (Appendix A.16). Thickness moves the ring outward: it begins 14, 17.5 or 21 mm from the source for 8, 10 or 12 mm of glass. Curved faceplates were thicker at the edges than at the centre, and flat-face tubes used thicker glass again; neither the thickness profile nor the curvature is modelled here. The 3.5 % figure is a monitor limit, used only as a reference level for h, not as a property of TV tubes.

### 8.7 Beam current limiter

**RCA Licensing, US 5,313,294, "Beam current limiting arrangement having a peak amplitude responsive threshold"** (inventor Peter E. Haferl; priority 1990-03-20; granted 1994-05-17), re-read 2026-12 [P-5313294]:

| Quantity | Value |
| --- | --- |
| Average beam current limit, worked example | 1.4 mA |
| Peak-sensed current with a large white window | about 1.8 mA (about 25 % above average) |
| Peak limiter engages | about 2 mA summed [cathode](#gl-cathode) current |
| Threshold with a staircase pattern / highest-peak pattern | about 1 mA / about 0.7 mA |
| Another example | 2 mA average threshold ↔ 2.6 mA peak threshold |
| Time constants | not stated |

**RCA, US 4,514,659** (inventor Hsing-Yao Chen; filed 1982-03-04; granted 1985-04-30) [P-4514659], re-read 2026-12: commercial colour picture tubes generally operate at a peak beam current of 3.5 to 4.0 mA; colour display (monitor) tubes mostly under 150 µA.

Derived threshold in light units (Appendix A.13): with 4 mA at full white and 75 % of the frame time carrying picture, an average limit of 1.4 mA starts acting when average light exceeds 1.4 / (4 × 0.75) = 0.467 of full white, and then scales contrast by g = min(1, 0.467 / L̄), where L̄ is the mean of R, G and B light over the frame. The actual threshold depended on each set's contrast setting.

**Response time.** Sony's US 3,980,822, *Automatic brightness control circuit* (inventors T. Suzuki and M. Sato; priority 1973-02-28; granted 1976-09-14) [P-3980822], gives the time constant of an average-current limiter as normally 50 to 60 ms, three or four vertical periods (about three fields at 50 Hz), so that brief bright flashes pass unlimited. The same patent adds a second limiter with a time constant of about 50 µs and a much higher threshold, which acts only on large, sudden increases. This record uses 55 ms for the average limiter (C: one maker's statement of usual practice). The fast peak limiter is described but not modelled. The RCA patent above states no time constants.

Not covered: the brightness limiter that some sets used to raise black, and the interaction with the high-voltage supply. Under heavy beam current the anode voltage sags: the picture grows slightly ("breathing") and the spot widens. How much depended on each set's high-voltage regulation, and no figures were found.


---

## 9. Monitors and computers

- **Commodore 1084S (PAL).** RGB and composite monitor widely used with the Amiga and Commodore 64. Slot mask, 0.42 mm (crtdatabase lists this for the Philips M34EAQ tube of the NTSC version) [W-CRTDB]. The NTSC version decoded with a Philips TDA4570; the PAL version's decoder was not identified (C).
- **Monitor phosphors.** Philips M34EAQ: red (0.635, 0.340), green (0.315, 0.600), blue (0.150, 0.060) [D-M34EAQ] — close to the EBU primaries.
- **Amiga video.** Low resolution 320 × 256 (PAL) at 7.09 MHz; high resolution 640 × 256 at 14.19 MHz; interlace gives 512 lines. The Amiga's PAL timing follows the standard exactly (s = 0.75).

---

## 10. Viewing conditions and perception

How the picture was seen depends on the eye and the distance as much as on the set.

### 10.1 Resolution of the eye

- **Upper limit.** Patterns finer than about 60 [cycles per degree](#gl-cpd) of visual angle cannot be seen; sensitivity is lower again below about 4 cycles per degree [W-WATSON-VIS].
- **Conventional acuity.** Normal (6/6, 20/20) vision resolves letters whose strokes subtend 1 minute of arc [W-WEBVISION-ACUITY].
- **Recent measurement.** A 2024 study with a high-quality display found the foveal limit at about 94 pixels per degree (47 cycles per degree) for black-and-white patterns and 89 for red–green patterns, and lower for a third colour direction [B-ASHRAF2025]. Colour detail is resolved less finely than luminance detail, which is what allowed television to send chroma in a narrower band.
- **Optics.** The [line spread function](#gl-lsf) of the eye is given by Westheimer (1986) [B-WESTHEIMER].

### 10.2 Viewing distance

Television standards express viewing distance in picture heights, written H (in this section only; elsewhere in this record H is the line period). [ITU-R](#gl-itu) BT.1127 characterises standard-definition (525- and 625-line) systems by a viewing distance of 6 H [S-BT1127]; ITU-R BT.500, the method for subjective picture tests, asks for the "preferred viewing distance", an empirical curve of the distance viewers choose for each screen size [S-BT500]. A 27" 4:3 tube has a picture about 411 mm high (0.6 of the diagonal), so 6 H is about 2.5 m.

### 10.3 Scan lines in visual angle

The line structure is a grating with one cycle per line. Its frequency in cycles per degree, for a 27" 4:3 tube (Appendix A.17):

| Distance | 240 lines in the picture height | 288 lines in the picture height |
| --- | --- | --- |
| 6 H (2.47 m) | 25.2 per degree | 30.2 per degree |
| 4 H (1.65 m) | 16.8 per degree | 20.2 per degree |
| 2 H (0.82 m) | 8.5 per degree | 10.3 per degree |

At 6 H the line structure lies inside the visible range but well above the frequencies where the eye is most sensitive, and in bright areas, where the gaps between lines are small (section 8.1), it reads as texture. At 2 H it falls near the eye's most sensitive range and the lines are plain. This is why a set looked smoother from the couch than from close up. The reasoning is qualitative: no measurement of how visible CRT scan lines were at given distances and brightness was found (C).

On a PAL set the line structure is 20 % finer than on an NTSC set of the same size, and the spot is wider in units of line spacing (section 8.1): both make the lines less visible.

### 10.4 50 Hz and the display used for viewing now

| Quantity | Value | Kind | Conf. |
| --- | --- | --- | --- |
| Field rate | 50 Hz; large bright areas flicker visibly to many viewers | Standard / general knowledge | B |
| 100 Hz sets | stored each field and showed it twice (late 1990s onward); outside the analog model | Manual | B |
| Line structure | 288 visible lines per field; on a 27" set at 2.3 m, about 2.1 [arc minutes](#gl-arcmin) per line (2.7 in NTSC) | Derived | B |

---

## 11. Observations from photographs of real sets

None are recorded for PAL sets in this document. Photographs of a PAL set showing a console's 240p or 288p output, with known camera settings and no clipped highlights, would be the most useful addition (section 12).

---

## 12. Gaps and wanted measurements

### 12.1 Missing data

| What | Section | What would settle it |
| --- | --- | --- |
| European sets with jungle chip, separator and tube identified | 7 | Service manuals of common sets (Sony KV-M and KV-X series, Philips chassis, Grundig, Panasonic, Toshiba); crtdatabase entries |
| Sony PAL jungle-chip datasheets (demodulation, sharpness, comb options) | 6, 7 | Datasheets of the Sony chips in the sets above |
| Notch trap width and depth at 4.43 MHz | 5.1 | TDA884x datasheet characteristics, or a measurement |
| Receiver chroma demodulation bandwidth | 4.3 | Jungle-chip datasheet value, or a multiburst measurement |
| RGB insertion bandwidth of SCART inputs | 4.2 | Datasheet or measurement |
| PAL encoder tolerances and board traps (Mega Drive, Saturn, PlayStation PAL boards) | 3.3 | Board schematics and measurements |
| NES 2C07 output voltages | 3.2 | Measurement into 75 Ω, as was done for the 2C02 |
| Saturn PAL 320-mode dot timing (the NTSC 427-dot line is now sourced in the NTSC record) | 3.1 | Hardware notes or measurement |
| Factory white point of European consumer sets | 2 | Service-manual white-balance targets |
| Commodore 1084S PAL decoder | 9 | 1084S PAL schematic |
| Photographs of PAL sets with consoles | 11 | Unclipped photographs of a 240p/288p test pattern (Appendix E) |
| Halo amplitude and edge spot sizes of a TV tube | 8.1 | Beam-profile measurement or a maker's data |
| Glass thickness profile and transmission of specific tubes | 8.6 | Maker's data or measurement |
| Measured phosphor decay curves of colour CRTs | 8.5 | Vision-science literature (for example Vingrys and King-Smith, 1986, cited by [B-ELZE2010]) |

### 12.2 Points of uncertainty

- **PlayStation PAL clock**: 53.203425 MHz nominal (12 fsc) or 53.2224 MHz (CPU × 11/7), per [W-PSXSPX].
- **NES PAL lines**: nesdev states 312 lines per field; one passage reads as 312 per frame [W-NESDEV-PAL].
- **Super NES PAL dots per line**: 340 (with four 5-clock dots) per one passage, 341 per another [W-SNESDEV-TIMING].
- **N64 PAL VI clock**: 49.56 MHz in one table, 17.734475 × 14/5 = 49.6565 MHz by its formula [W-N64BREW-VI]; the formula matches the 283.75-cycle line.

### 12.3 Parameter register with uncertainty

Every value in this document that rests on an assumption, an estimate, or a single sample taken as typical, with the range that the evidence allows. A simulation built from this document should expose these as adjustable parameters, with these ranges as their limits. "Evidence" gives the kind of support: standard, patent, datasheet, measurement of one unit, community documentation, derived, or assumed.

| Parameter | Value used | Plausible range or known spread | Evidence | Conf. | Section |
| --- | --- | --- | --- | --- | --- |
| Spot size at white, 27" tube | σ 0.33 wide × 0.505 tall (PAL lines) | ±20 % (one gun or three at 4 mA); other tubes unknown | Patent, one tube | C | 8.1 |
| Spot growth with current | current^(3/8) | measured shrinkage is smaller than the law | Theory + patent | C | 8.1 |
| Minimum spot at low current | 0.35 of white size | 0.25–0.65 (no data) | Assumed | D | 8.1 |
| Spot shape | Gaussian, same everywhere and for all guns | real spots have a halo and grow and rotate toward the edges | Simplification | D | 8.1 |
| SVM maximum shift | 2.2 mm | one maker's coil; 0.05–0.30 µs on a 27" picture | Patent, one maker | C | 8.2 |
| Receiver luma and chroma bandwidth | 5.0 / 5.5 MHz; 1.3 MHz | luma lower with a notch; chroma 1.0–1.5 MHz | Broadcast limits | C | 4.3 |
| Notch trap width at 4.43 MHz | — | not documented | — | — | 5.1 |
| Adaptive combs | plain 2H combs | adaptive logic removes most artefacts on edges; one published logic (US 5,663,771) | Assumed (worst case) | D | 5.2 |
| Screen uniformity | uniform | 13 % to more than 20 % lower at the edges (monitors) | Survey of monitors | C | 12.4 |
| Transfer function | γ 2.8 (standard) or 2.4 (BT.1886) | 2.2–2.8 | References | C | 2 |
| White point of consumer sets | D65 | factory whites not documented; often bluer | Standard | C | 2 |
| Primaries of consumer tubes | EBU | close to EBU for European tubes | Standard as proxy | C | 2 |
| Encoders | follow the standard | no PAL tolerances found | Datasheet typical values | C | 3.3 |
| Sony PVM E models | use the U models' tubes | — | Assumed | C | 7 |
| Halation h | 3.5 % | 1.8–3.9 % measured on monitors; scales about 0.5–5× with glass transmission | Monitor standard | C | 8.6 |
| Glass thickness and transmission | 10 mm; T = 0.55 | 8–16 mm (16 mm in a display design study [B-FLYNN1999]); T = 0.40–0.90 | Assumed within patent ranges | D | 8.6 |
| Limiter threshold | 1.4 mA average, 0.467 of full-white light | depends on each set's contrast setting | Patent example | C | 8.7 |
| Limiter time constant | 55 ms | 50–60 ms | Patent, statement of usual practice | C | 8.7 |
| Fast decay of rare-earth P22 | red 850 µs, green 35 µs, blue 0.2 µs to 10 % | to 10 % or to 1/e not always stated | Secondary tables | C | 8.4 |
| Afterglow beyond 16 ms | power law through the 8 and 16 ms points | could fall faster or slower by a factor of several | Extrapolation | D | 8.5 |
| Slot-mask vertical pitch and bridge | 0.75 mm; 0.2 of pitch | 0.6–1.0 mm (NEC patent) | Patent ranges | C | 8.3 |

### 12.4 Limits of the models

The models in this record simplify the physics. What each one leaves out:

- **Beam spot**: Gaussian core only; no halo, no growth or rotation toward the edges, the same spot for all three guns (section 8.1). The minimum size at low current is an estimate.
- **Scan velocity modulation**: one coil's sensitivity, scaled by picture width; reduction toward the edges and the sets' level menus are not modelled (8.2).
- **Halation**: flat glass of uniform thickness and transmission; the amount h is a monitor limit (8.6).
- **Beam current limiter**: one average-current limiter with a single time constant; no fast peak limiter, no high-voltage sag or breathing (8.7).
- **Phosphors**: fast decay from secondary tables; the long afterglow is extrapolated from two points (8.4, 8.5).
- **Combs and decoders**: plain 2H combs instead of adaptive ones; ideal delay-line decoding.
- **Screen uniformity**: not modelled. On monitors surveyed for vision research, luminance fell by 13 % (a Sony 17se) to more than 20 % toward the edges of the screen [B-BACH1997].

**Two kinds of error.** An *arithmetic* error is a wrong calculation or a mistyped number; the self-tests at the end of Appendix D.1 compare every derived value with the number printed in the text and stop if they disagree (they found no error in this record). A *physical* uncertainty is a limit of the evidence: a patent example taken as typical, a guessed time constant. Computation cannot reduce it; only measurement can. The ranges in section 12.3 are the physical uncertainties; Appendix E describes measurements that would narrow them.

### 12.5 Outside the scope on purpose

PAL-M, PAL-N, SECAM, PAL-60; 100 Hz digital processing; adaptive comb logic beyond the one published example; geometry and convergence errors.

---

## 13. Source catalogue

Each entry gives what is needed to find the source again without its link. Patents can always be retrieved from their number at any patent office; US government reports from their [DTIC](#gl-dtic) accession number. Patents and US government reports are public documents; datasheets, manuals and web pages are copyrighted, so this record keeps the values they contain, not the documents.

### 13.1 Standards

- **[S-BT1127]** ITU-R Recommendation BT.1127 (1994), *Relative quality requirements of television broadcast systems*. Standard-definition (625/525-line) systems characterised by a viewing distance of 6 H. Read 2026-12. <https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.1127-0-199407-I!!PDF-E.pdf>
- **[S-BT500]** ITU-R Recommendation BT.500, *Methodology for the subjective assessment of the quality of television pictures* (editions -8, 1998, to -14, 2019). Viewing conditions: preferred viewing distance against screen size; maximum observation angle 30° for CRT displays. Read 2026-12. <https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.500-10-200003-S!!PDF-E.pdf>
- **[S-BT470]** ITU-R Recommendation BT.470, *Conventional analogue television systems* (later BT.1700 for the composite signal). PAL B, G, I parameters.
- **[S-1886]** ITU-R Recommendation BT.1886 (03/2011), *Reference electro-optical transfer function for flat panel displays used in HDTV studio production*. L = a × max(V + b, 0)^2.4 with a and b set by Lw and Lb. Read 2026-12 (equation via the ITU text and the colour-science library's implementation). <https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.1886-0-201103-I!!PDF-E.pdf>
- **[S-601]** ITU-R Recommendation BT.601, *Studio encoding parameters of digital television*. 13.5 MHz sampling, 864 samples per 625-line line.
- **[W-WIKI-PAL]** Wikipedia, *PAL* (English), as of December 2026: subcarrier formula, line and field timing, burst, bandwidths, levels, gamma, EBU primaries, decoder types. Read 2026-12. <https://en.wikipedia.org/wiki/PAL>
- **[W-SCART]** SCART pin assignment and levels per CENELEC EN 50049-1 / IEC 933-1, as compiled on Wikipedia (*SCART*) and in HB9DUL's quick reference (2007). Read 2026-12. <https://en.wikipedia.org/wiki/SCART> <https://www.giangrandi.org/electronics/quickdoc/scart.pdf>

### 13.2 Console and computer timing

- **[W-NESDEV-PAL]** nesdev wiki, *PAL video* (revision 23684), drawing on Breaking NES reverse engineering of the 2C07-0 and captures of a UMC 6538. Read 2026-12. <https://www.nesdev.org/wiki/PAL_video>
- **[W-SNESDEV-TIMING]** SNESdev wiki, *Timing*. PAL master clock, line and frame lengths. Read 2026-12. <https://snes.nesdev.org/wiki/Timing>
- **[W-SEGARETRO-MD]** Sega Retro, *Sega Mega Drive/Technical specifications*: master clock cycles per frame 1 067 040 (PAL), 3420 per line, PAL clocks. Read 2026-12 (search excerpt). <https://segaretro.org/Sega_Mega_Drive/Technical_specifications>
- **[W-SEGARETRO-SMS]** Sega Retro, *Sega Master System/Technical specifications*: PAL pixel clock 5.3203424 MHz, 228 CPU cycles per line, 71 364 per frame. Read 2026-12 (search excerpt). <https://segaretro.org/Sega_Master_System/Technical_specifications>
- **[F-GENDEV]** SpritesMind / gendev forum, *Megadrive video timings* and related threads (PAL master clock 53 203 424 Hz; 3420 master clocks per line). <https://gendev.spritesmind.net/forum/viewtopic.php?p=8431> <https://gendev.spritesmind.net/forum/viewtopic.php?p=7842>
- **[W-PSXSPX]** psx-spx (Nocash PlayStation specifications), *Graphics Processing Unit (GPU)*: video clocks, cycles per line, lines per field, dot clock dividers, frame rates. Read 2026-12. <https://psx-spx.consoledev.net/graphicsprocessingunitgpu/>
- **[W-N64BREW-VI]** N64brew wiki, *Video Interface*: VI clocks, PAL line length 3178 VI clocks, leap lines, relation to the subcarrier. Read 2026-12. <https://n64brew.dev/wiki/Video_Interface>
- **[W-SEGARETRO-SATURN]** Sega Retro, *Sega Saturn/Technical specifications*: PAL video clocks 28.4375 / 26.8426 MHz; PAL dot clock 7.109375 MHz (low resolution). Read 2026-12 (search excerpt). <https://www.segaretro.org/Sega_Saturn/Technical_specifications>
- **[F-GENDEV-SATURN]** SpritesMind forum, *Some questions about Saturn HW*: VDP2 dot clock = input clock / 4; encoder subcarrier from the input clock / 4. <https://gendev.spritesmind.net/forum/viewtopic.php?p=33449>
- **[W-TIA-PAL]** Atari 2600 TIA timing, NTSC and PAL (colour clock 3.546894 MHz, 228 clocks per line, 312 lines), as compiled in the Hemulator TIA reference and the Stella programmer's guide. <https://hemulator.56k.guru/references/tia>
- **[F-ATARIAGE]** AtariAge forums, threads on PAL 2600 frame timing (312 lines, 49.86 Hz). <https://forums.atariage.com/topic/106191-ntsc-vs-pal-vs-secam/>
- **[W-VIC-BAUER]** Christian Bauer, *The MOS 6567/6569 video controller (VIC-II) and its application in the Commodore 64* (1996, revised 2024). PAL dot clock 7.88 MHz; 17.734472 MHz colour clock input. <https://cebix.net/VIC-Article.txt>
- **[W-MAME-VIC]** MAME source, `vic4567.h`: 6569 clock 985 248 Hz = 7 881 984 / 8; 63 cycles per line; 312 lines; 504 columns; 50.1245 Hz. <https://git.redump.net/mame/tree/src/devices/video/vic4567.h>
- **[W-AMIGA-HRM]** Commodore, *Amiga Hardware Reference Manual* (1985–1992 editions): PAL fields of 312 then 313 lines in interlace. <https://manualmachine.com/commodore/amigaa1000/21795507-hardware-reference-manual>
- **[W-AMIGA-FACTS]** CLK emulator wiki, *Amiga Graphics: Fragments of Facts*: PAL lines are 227 slots (colour clocks) long; 312 lines, 312/313 interlaced. <https://git.applefritter.com/6502/CLK/wiki/Amiga-Graphics%3A-Fragments-of-Facts>

### 13.3 Datasheets and manuals (PAL)

- **[D-LA76810A]** Sanyo LA76810A datasheet, ordering number ENA0252, PAL and NTSC chroma blocks: PAL R−Y/B−Y 0.56 (0.50–0.67), G−Y/B−Y −0.19, G−Y/R−Y −0.51, angle 90° (85–95°); NTSC angle 104° (99–109°), ratio 0.90. Checked 2026-12. <https://datasheet.eeworld.com.cn/view/1532873.html>
- **[D-TDA3561A]** Philips TDA3561A, *PAL decoder*, product specification, September 1982. Demodulator ratios and reference phase. Read 2026-12 (characteristics excerpt). <https://dtsheet.com/model/3561968>
- **[D-TDA3565]** Philips TDA3565, *PAL decoder*, product specification, April 1986. <https://dtsheet.com/doc/1180343/philips-tda3565>
- **[D-TDA3562A]** SGS-Thomson TDA3562A, *PAL/NTSC one-chip decoder*, June 1993. <https://dtsheet.com/model/3561969>
- **[D-TDA4661]** Philips TDA4661, *Baseband delay line*, product specification, December 1994 (also TDA4662, 1996; TDA4665). Read 2026-12. <https://www.cieri.net/Documenti/Data%20Sheets/Radio%20and%20Video%20ICs/TDA4661%20(Philips).pdf> <https://datasheetspdf.com/pdf/378456/NXP/TDA4662/1>
- **[D-TDA8366]** Philips TDA8360/TDA8362/TDA8366, *Integrated PAL and PAL/NTSC TV processors*: R−Y and B−Y to and from a TDA4661; demodulation angle and gain ratio adapted to the standard. <https://dtsheet.com/model/3563252> <https://www.scribd.com/doc/59587881/TDA8366>
- **[D-TDA884X]** Philips TDA884x/5x-N2 series, *I²C-bus controlled PAL/NTSC/SECAM TV processors*, December 1997: integrated chroma trap, integrated baseband delay line in some versions, colour matrix options. <https://dtsheet.com/model/3563611>
- **[D-TDA9181]** Philips TDA9181, *Integrated multistandard comb filter*, objective specification, 2000-11-22. Read 2026-12. <https://radioled.com/image/catalog/pdf/TDA9181_PHI.pdf>
- **[M-SONY-KV29E1]** Sony KV-29E1 service manual (specifications page). Read 2026-12 (search excerpt). <https://archive.org/download/manual_KV29E1D_SM_SONY/KV29E1D_SM_SONY_text.pdf>
- **[M-SONY-KV21FT1]** Sony KV-21FT1 B/E/K/U service manual (specifications and model options). <https://www.scribd.com/doc/250697147/Sony-Kv-21ft1x>
- **[M-SONY-KV24LS35]** Sony KV-24LS35 B/E/U service manual (specifications and model options). <https://manualzilla.com/doc/7243749/kv-24ls35e>
- **[M-SONY-KV2585AS]** Sony KV-2585AS service manual, Australian model, GP-1A chassis. <https://archive.org/download/manual_KV2585AS_SONY/KV2585AS_SONY_text.pdf>
- **[D-M34EAQ]** Philips M34EAQ colour monitor tube datasheet. Phosphor chromaticities. Transcribed; URL not recorded.
- **[W-CRTDB]** crtdatabase.com, set and tube pages (Commodore 1084S; tube references). <https://crtdatabase.com/>

### 13.4 Tube physics (shared with the NTSC record)

- **[P-5663771]** US 5,663,771, *Adaptive video comb filter with legalized output signals*. Raytheon Co.; D. L. Raby; filed 1996-06-13, granted 1997-09-02. Adaptive comb selection by comparing comb and band-pass chroma in magnitude and phase; NTSC and PAL. Read 2026-12. <https://patents.google.com/patent/US5663771A/en>
- **[P-4853592]** US 4,853,592, *Flat panel display having pixel spacing and luminance levels providing high resolution*. Rockwell International Corp.; L. R. Strathman; filed 1988-03-10, granted 1989-08-01. CRT spot rules: 5 % width about twice the 50 % width; 50 % width not below the shadow-mask pitch; 1 and 2 minutes of arc minimum. Read 2026-12. <https://patents.google.com/patent/US4853592>
- **[B-ELZE2010]** T. Elze, *Achieving precise display timing in visual neuroscience experiments*, Journal of Neuroscience Methods 191, 171–179 (2010), doi:10.1016/j.jneumeth.2010.06.018. P22 decay: 1.5–6 ms to 10 % (quoting Sherr 1993); red of an Iiyama HM204DT to zero within 2 ms. Read 2026-12. <https://sites.socsci.uci.edu/~wpsych/205b/Wk6Files/Elze2010-Monitors.pdf>
- **[B-BACH1997]** M. Bach, T. Meigen, H. Strasburger, *Raster-scan cathode-ray tubes for vision research: limits of resolution in space, time and intensity, and some solutions*, Spatial Vision 10, 403–414 (1997). Luminance falloff toward the screen edges (13 % to over 20 %). Read 2026-12 (online version). <https://michaelbach.de/misc/crtlimits/>
- **[B-FLYNN1999]** M. J. Flynn, J. Kanicki, A. Badano, W. R. Eyler, *High-fidelity electronic display of digital radiographs*, RadioGraphics 19 (6), 1653–1669 (1999). Light spread in a CRT with a 16 mm faceplate. Read 2026-12 (abstract and figure captions). <https://pubs.rsna.org/doi/abs/10.1148/radiographics.19.6.g99no081653>
- **[P-5223769]** US 5,223,769, *Scan velocity modulation apparatus*. Videocolor S.A.; B. Priere, J.-P. Fourche, A. Dossot; priority EP 90403183 (1990-11-09), filed 1991-11-01, granted 1993-06-29. SVM coil about 1.7 mm/A at the screen centre, about 1.3 A maximum, about 2.2 mm deflection; 0.15 Ω, 1.8 µH, about 6 turns per winding, 42 × 25 mm; for a "34 V" 16:9 tube. Read 2026-12. <https://patents.google.com/patent/US5223769>
- **[P-3980822]** US 3,980,822, *Automatic brightness control circuit*. Sony Corporation; T. Suzuki, M. Sato; priority 1973-02-28, granted 1976-09-14. Average-current limiter time constant normally 50–60 ms (three or four vertical periods); second limiter of about 50 µs with a much higher threshold. Read 2026-12. <https://patents.google.com/patent/US3980822A/en>
- **[P-4408163]** US 4,408,163, *Method and apparatus for determining beam dimensions at the screen of a shadow mask cathode-ray tube*. IBM; P. Burr, B. D. Chase, A. Paton, B. R. Sowter; priority 1979-12-07, granted 1983-10-04. Line width at about 60 % of peak for a Gaussian spot; 50–85 % on shadow-mask tubes. Read 2026-12. <https://patents.google.com/patent/US4408163>
- **[P-5461278]** US 5,461,278, *Electron gun and cathode-ray tube comprising the same*. Hitachi Ltd and Hitachi Device Engineering; M. Misono, A. Tsuruoka; filed 1993-11-22, granted 1995-10-24. Spot shape at the centre, edges and corners. Read 2026-12. <https://patents.google.com/patent/US5461278>
- **[P-5523648]** US 5,523,648, *Electron gun with dynamic focus*. Samsung Electron Devices; W.-J. Son, Y.-S. Kim; priority 1992-05-19, granted 1996-06-04. Core and halo of the spot toward the periphery. Read 2026-12. <https://patents.google.com/patent/US5523648>
- **[B-ASANO1995]** T. Asano, J. Mochizuki, T. Ohta, N. Fukuhara (Hitachi), *High speed measurement of color CRT beam profile and its application to focus evaluation*, IEEJ Transactions on Electronics, Information and Systems 115 (3), 481–487 (1995), doi:10.1541/ieejeiss1987.115.3_481. Abstract read 2026-12. <https://www.jstage.jst.go.jp/article/ieejeiss1987/115/3/115_3_481/_article/-char/en>
- **[B-ASHRAF2025]** M. Ashraf et al., *Resolution limit of the eye: how many pixels can we see?*, arXiv 2410.06068 (2024). Foveal limit about 94 pixels per degree (achromatic), 89 (red–green). Read 2026-12 (abstract and introduction). <https://arxiv.org/abs/2410.06068>
- **[W-WATSON-VIS]** A. B. Watson, NASA Ames Research Center, *The windows of visibility* (2009): spatial visibility from about 0.1 to 60 cycles per degree. Read 2026-12. <https://human-factors.arc.nasa.gov/techareas/tech_faq/watson_visibility.php>
- **[W-WEBVISION-ACUITY]** M. Kalloniatis and C. Luu, *Visual acuity*, in Webvision (University of Utah): Snellen notation, letter strokes of 1 minute of arc. Read 2026-12. <https://webvision.med.utah.edu/?p=156>
- **[B-WESTHEIMER]** G. Westheimer (1986), line spread function of the human eye, as presented in B. Wandell's ISETCam optics tutorial, Stanford. <https://web.stanford.edu/~wandell/data/isetcam/optics/t_opticsImageFormation.html>
- **[B-MORRELL]** A. M. Morrell et al., *Color Television Picture Tubes*, Supplement 1, Academic Press / RCA, 1974. Space-charge limit, current against spot size. Transcribed. <https://www.worldradiohistory.com/BOOKSHELF-ARH/Color-Television-Picture-Tubes-Supplement-1-Morrell-1974.pdf>
- **[D-NICHIA]** Nichia, colour CRT phosphor table ("CRT Phosphors" PDF). Transcribed. <https://curtpalme.com/forum_archived/CRT%20Phosphors.pdf> — **no archive snapshot found**.
- **[P-4186326]** US 4,186,326, *Shadow mask having vertical pitch about 8/(2n−1) times horizontal pitch*. Matsushita Electronics Corp.; K. Hosokoshi; JP priority 1973-06-18, filed 1978-10-19, granted 1980-01-29. Example 18" slot mask; moiré rule. <https://patents.google.com/patent/US4186326>
- **[P-4514659]** US 4,514,659, *Inline electron gun for high resolution color display tube*. RCA Corporation; H.-Y. Chen; filed 1982-03-04, granted 1985-04-30. Peak beam current of TV tubes 3.5–4.0 mA. <https://patents.justia.com/patent/4514659>
- **[P-4641195]** US 4,641,195 A, *Scanning speed modulating apparatus for television receiver*. Hitachi Ltd; F. Inoue, M. Eto, S. Shimaoka, N. Sakai; filed 1985-04-19, granted 1987-02-03. SVM signal range 1–3 MHz. <https://patents.google.com/patent/US4641195A/en>
- **[P-5313294]** US 5,313,294, *Beam current limiting arrangement having a peak amplitude responsive threshold*. RCA Licensing Corp.; P. E. Haferl; priority 1990-03-20, filed 1991-03-19, granted 1994-05-17. Average and peak beam current limits. <https://patents.google.com/patent/US5313294>
- **[P-5600381]** US 5,600,381, *Scan velocity modulation circuit*. Thomson Consumer Electronics Inc.; D. F. Griepentrog; filed 1994-06-20, granted 1997-02-04. SVM reduction toward screen edges. <https://patents.google.com/patent/US5600381>
- **[P-5619279]** US 5,619,279 A, *Video circuit using scan velocity modulation*. U.S. Philips Corporation; P. Vacher, P. Vilard; priority 1994-10-26, filed 1995-10-23, granted 1997-04-08. Trap before the differentiator, about −6 dB; 70 ns compensating delays. <https://patents.google.com/patent/US5619279A/en>
- **[P-5682079]** US 5,682,079, *Phosphor layer structure of a CCRT*. LG Electronics; S. W. Kang; application 08/514,101, Korean priority 1994. Phosphor to black matrix 3:2. <https://patents.google.com/patent/US5682079>
- **[P-5814930]** US 5,814,930 A, *Color cathode ray tube*. Hitachi Ltd; K. Watanabe, S. Shirai, S. Kato, A. Tobe; filed 1997-05-27, granted 1998-09-29. Spot size against current; moiré. <https://patents.google.com/patent/US5814930A/en>
- **[P-5825124]** US 5,825,124 A, *Cathode-ray tube having activated green and blue phosphors*. Sony Corporation; K. Ohno, T. Kusunoki, K. Takayanagi, M. Ihara; JP priority 1995-03-23 (JP 7-064416), filed 1996-03-21, granted 1998-10-20. Afterglow tables. <https://patents.google.com/patent/US5825124>
- **[P-6342759]** US 6,342,759, *Color cathode ray tube having an improved phosphor screen*. Hitachi Ltd; N. Hosotani; filed 2000-04-13, granted 2002-01-29. Diagonal dot pitch definition. <https://patents.google.com/patent/US6342759>
- **[P-6486596]** US 6,486,596, *Braun color cathode ray tube having shadow mask horizontal pitch novelty*. Hitachi Ltd; Y. Inoue, K. Tamura; filed 2000-08-23, granted 2002-11-26. Pmh = √3 Pmv. <https://patents.google.com/patent/US6486596>
- **[P-6570310]** US 6,570,310 B1, *Shadow-mask type color cathode-ray tube*. NEC Corporation; N. Aibara; filed 1997-11-03 (continuation of a 1996 application), granted 2003-05-27. Slot mask pitches and offset. <https://patents.google.com/patent/US6570310>
- **[P-6639346]** US 6,639,346 B2, *CRT panel and a method for manufacturing the same*. Samsung Display Devices Co.; S.-R. Bae, J.-H. Park, Y.-H. Kim; filed 2001-05-01, granted 2003-10-28. Glass transmission classes. <https://patents.google.com/patent/US6639346B2/en>
- **[P-6781301]** US 6,781,301, *Cathode-ray tube*. LG Philips Displays Korea; H. Jeong; filed 2002-11-18, granted 2004-08-24. Bridge to pitch ratios (Table 2). <https://patents.google.com/patent/US6781301>
- **[P-6972515]** US 6,972,515 B2, *Flat type color cathode ray tube*. LG Philips Displays Korea; H. Jeong; application 10/156,116, Korean priority 2001-12-19. Stripe and black matrix widths, 29" flat tube. <https://patents.google.com/patent/US6972515>
- **[P-7012360]** US 7,012,360 B2, *Cathode ray tube apparatus having velocity modulation coil*. Matsushita Electric Industrial Co.; K. Iwasaki, K. Taniwa; priority 2003-03-20, filed 2004-03-16, granted 2006-03-14. SVM coil test conditions. <https://patents.google.com/patent/US7012360B2/en>
- **[P-EP0443582]** EP 0 443 582 A2, *Color picture tube having an inline electron gun with an astigmatic prefocusing lens*. RCA Thomson Licensing Corporation; European application EP91102552, priority US 07/483,487 filed 1990-02-22. Spot sizes at 5 % of peak current density on a 27V 110° tube at 4 mA (section 9.1). <https://patents.google.com/patent/EP0443582A2/en>
- **[R-NIDL-DS2100]** NIDL, evaluation of the Clinton DS2100HB monochrome monitor, DTIC accession ADA406951. Halation 1.8 %. Transcribed. <https://web.archive.org/web/20181030135929/http://www.dtic.mil/dtic/tr/fulltext/u2/a406951.pdf>
- **[R-NIDL-F520]** National Information Display Laboratory (NIDL), evaluation of the Sony GDM-F520 monitor, DTIC accession ADA415161. Halation 3.88 %; IEC limit 3.5 %. Transcribed. <https://web.archive.org/web/2024/https://apps.dtic.mil/sti/tr/pdf/ADA415161.pdf>
- **[R-RCA-COLOR]** RCA, *Color TV, Conversion and Power Tubes* (history of RCA colour tubes; the all-sulfide screen of the 21FBP22, late 1960). Read 2026-12 (search excerpt). <https://www.earlytelevision.org/pdf/rca_lancaster_color_tv_conversion_power_tubes.pdf>
- **[R-RCA-TPM1508A]** Radio Corporation of America, Electron Tube Products, *RCA Phosphors: Phosphors for Cathode-Ray Tubes, Black-and-White and Color Picture Tubes, and Other Applications*, form TPM-1508A (about October 1961). P22 compositions and time to 10 % (page 8). Read 2026-12. <http://bitsavers.trailing-edge.com/components/rca/crt/TPM-1508A_RCA_Phosphors_Oct61.pdf>
- **[W-EPANORAMA]** ePanorama, *Phosphor decay times*. <https://www.epanorama.net/documents/video/phosphor_decay.html> — Archive: <http://web.archive.org/web/20250325072159/https://www.epanorama.net/documents/video/phosphor_decay.html>
- **[W-THOMSON-29DF45E]** "Obsolete Technology Tellye" blog, *Thomson 29DF45E "Scenium" chassis ICC20, CRT tube Thomson A68EJZ011X121* (2011), reproducing Thomson patent text on the SVM coil. Re-read 2026-12. <https://obsoletetellyemuseum.blogspot.com/2011/02/thomson-29df45e-scenium-chassis-icc20_2452.html>. The underlying patent is US 5,223,769 [P-5223769].

---

## Appendix A. Worked derivations

Every derived number in this document, with its inputs and arithmetic. Appendix D.1 lists a short program that recomputes them; its output is reproduced in A.20.

**A.1 The standard.** fsc = 283.75 × 15 625 + 25 = 4 433 618.75 Hz. One 64 µs line holds 283.7516 cycles. A glass delay line for PAL is cut to 283.5 cycles, 283.5 / fsc = 63.943 µs, so that the delayed and direct signals are in the phase relation the PAL adder needs.

**A.2 Consoles.** Cycles per line = line length in clocks ÷ clocks per subcarrier cycle; s is the fractional part. NES: 341 dots × 5 master clocks / 6 = 284⅙ → s = 1/6. Super NES: 1364 / 4.8 = 284⅙. Mega Drive and Master System: 3420 / 12 = 285 → 0. PlayStation: 3406 / 12 = 283.833 → 0.833. Nintendo 64: 3178 / 11.2 = 283.75 → 0.75. Commodore 64: 504 × 9/16 = 283.5 → 0.5. Amiga: 227 × 1.25 = 283.75. Atari 2600: 228 × 1.25 = 285. BT.601: 864 / 13.5 MHz × fsc = 283.75. Saturn 352 mode: 455 / 7.109375 MHz = 64.000 µs → 283.75.

**A.3 Clock ratios.** 26.6017125 / 4.43361875 = 6; 21.28137 / 4.43361875 = 4.8; 53.203424 / 4.43361875 = 12; 49.6565 / 4.43361875 = 11.2; 7.881984 / 4.43361875 = 16/9; 3.546895 / 4.43361875 = 0.8. The Saturn's 28.4375 MHz is 6.414 fsc, not a simple ratio; its 352-mode line is nonetheless exactly 64 µs.

**A.4 Frame rates.** NES 26.6017125 MHz / 5 / 341 / 312 = 50.007 Hz; Super NES 21.28137 MHz / 1364 / 312 = 50.007 Hz; Mega Drive 53.203424 MHz / 3420 / 312 = 49.861 Hz; Master System / 313 lines = 49.701 Hz; PlayStation 53.203425 MHz / 3406 / 314 = 49.747 Hz; Commodore 64 7.881984 MHz / 504 / 312 = 50.125 Hz.

**A.5 Line spacing and spot.** 405.6 mm / 287.5 lines = 1.411 mm per PAL line on a 27" tube. Prior-art spot: σ = 3.49 / 4.895 / 1.411 = 0.505 lines tall and 2.30 / 4.895 / 1.411 = 0.333 wide. Line gap = 1 − (sum of Gaussians halfway between lines)/(sum on a line), with σ = 0.505 × max(L^(3/8), 0.35): 3 %, 18 %, 50 %, 87 % at L = 1, 0.5, 0.25, 0.1.

**A.6 2H comb residue.** Over two lines the subcarrier advances 2s cycles and V returns to the same sign, so subtracting line n − 2 cancels chroma by (1 − exp(−i 2π · 2s))/2, leaving |cos(2π s)| of the chroma in the luma output: 0 for s = 0.75, 0.5 for s = 1/6 or 0.833, 1 for s = 0 or 0.5.

**A.7 Delay-line decoding.** A phase error θ rotates the chroma of line n by +θ and, after the V-switch, the next line by −θ in the V direction. Their average has the correct hue and an amplitude of cos θ: 0.996, 0.985, 0.940, 0.866 for 5°, 10°, 20°, 30°.

**A.8 TDA4661 gain.** 5.8 dB = 10^(5.8/20) = ×1.95 (5.3 to 6.3 dB).

**A.9 Afterglow at 50 Hz.** With the four-exponential approximation of A.12, the residue k frames after a long-lit object goes dark is Σ aᵢ exp(−kT/τᵢ). T = 20 ms: green 0.544 %, 0.333 %, 0.201 %, 0.125 % after 1, 2, 4, 8 frames; blue 0.442 %, 0.236 %, 0.124 %, 0.068 %.

**A.10 EBU luminance.** Solving the EBU primaries and D65 white for the luminance row of the RGB-to-XYZ matrix gives 0.2220 R + 0.7067 G + 0.0713 B. PAL kept the 1953 NTSC luma weights (0.299, 0.587, 0.114) instead, so luma is not exact luminance for EBU primaries; the difference is part of the standard, not an error of a set.

**A.11 Fast phosphor decay.** Red τ = 850/ln 10 = 369 µs; green and blue I = 1/(1 + t/t0)², t0 = t10/(√10 − 1) = 16.2 µs and 0.092 µs. Five PAL lines (320 µs) after the beam: red 42 %, green 0.23 %.

**A.12 Long afterglow.** Exponents log(0.95/0.6)/log 2 = 0.663 (green), log(0.9/0.5)/log 2 = 0.848 (blue). The four-exponential sums stay within 6.5 % (green) and 7.4 % (blue) of the power law from 16 to 800 ms.

**A.13 Halation and limiter.** θc = arcsin(1/1.52) = 41.1°; ring start 2 × 10 mm × tan 41.1° = 17.5 mm = 0.043 of a 27" picture height. Fraction of time with picture in PAL: 52/64 × 576/625 = 0.749, so the limiter threshold 1.4 mA / (4 mA × 0.75) = 0.467 applies as in NTSC.

**A.14 BT.1886 example.** Lw = 100, Lb = 0.1, γ = 2.4: Lw^(1/γ) = 6.8129, Lb^(1/γ) = 0.3831; a = (6.8129 − 0.3831)^2.4 = 87.0; b = 0.3831 / 6.4298 = 0.0596.

**A.15 Red decay cross-check.** An exponential that reaches 10 % at 850 µs reaches 1 % at 850 µs × 2 = 1.70 ms; the Sony patent gives 1.9 ms to 1/100.

**A.16 Halation ring against glass transmission.** Ring light as a fraction of the light sent into the glass = ∫ 2 sin θ cos θ T^(2/cos θ) dθ from θc to 90°: 0.029, 0.058 and 0.278 for T = 0.45, 0.55 and 0.85 (ratios 0.51 and 4.84 to the 0.55 value). Ring start 2 t tan θc = 14.0, 17.5 and 21.0 mm for t = 8, 10 and 12 mm.

**A.17 Scan lines per degree.** Picture height of a 27" 4:3 tube 0.6 × 27 × 25.4 = 411 mm. Angle of the picture at k picture heights: 2 atan(1/(2k)); lines per degree = lines / angle. 6 H: 9.53°, 30.2 (288 lines) and 25.2 (240 lines); 4 H: 14.25°, 20.2 and 16.8; 2 H: 28.07°, 10.3 and 8.5.

**A.18 Limiter smoothing per field.** With time constant τ and field rate f, each field moves the limiter's average by α = 1 − exp(−1/(f τ)): 0.305 at 50 Hz and 0.262 at 59.94 Hz for τ = 55 ms.

**A.19 Spot width against mask pitch.** Width at 50 % of a Gaussian = 2√(2 ln 2) σ = 2.355 σ; width at 5 % / width at 50 % = 4.895 / 2.355 = 2.08. With J = exp(−12 (r/d)²), the density at r = d/2 is exp(−3) = 0.050. Prior-art gun: 2.30 / 4.895 × 2.355 = 1.11 mm = 1.47 × 0.75 mm, 1.27 × 0.87 mm; embodiment 3: 0.93 mm = 1.24 × 0.75 mm, 1.07 × 0.87 mm.

**A.20 Output of the program in Appendix D.1**

```

A.1  The standard: subcarrier and line
--------------------------------------
283.75 x 15625 + 25 = 4433618.75 Hz
cycles per 64 us line = 283.7516; per frame (625 lines) offset gives +1 cycle per 625 lines
1H glass delay line for PAL = 283.5 cycles = 63.9433 us

A.2  Consoles: colour cycles per line and per-line advance s (fractional part)
------------------------------------------------------------------------------
NES 2C07: 341 dots x 5 master clocks / 6 per cycle    284.1667  s = 0.1667  ( 60.0 deg/line)
Super NES: 1364 master clocks / 4.8 per cycle         284.1667  s = 0.1667  ( 60.0 deg/line)
Mega Drive / Master System: 3420 master clocks / 12   285.0000  s = 0.0000  (  0.0 deg/line)
PlayStation: 3406 video clocks / 12                   283.8333  s = 0.8333  (300.0 deg/line)
Nintendo 64: 3178 VI clocks / 11.2                    283.7500  s = 0.7500  (270.0 deg/line)
Commodore 64 6569: 504 dots x 9/16                    283.5000  s = 0.5000  (180.0 deg/line)
Amiga OCS: 227 colour clocks x 1.25                   283.7500  s = 0.7500  (270.0 deg/line)
Atari 2600 PAL TIA: 228 clocks x 1.25                 285.0000  s = 0.0000  (  0.0 deg/line)
BT.601 625-line: 864 samples at 13.5 MHz              283.7516  s = 0.7516  (270.6 deg/line)
Saturn PAL 352 mode: 455 dots at 7.109375 MHz         283.7516  s = 0.7516  (270.6 deg/line)

A.3  Clock ratios to fsc
------------------------
NES master 26.6017125 MHz          = 6.0000 fsc
SNES master 21.28137 MHz           = 4.8000 fsc
Mega Drive master 53.203424 MHz    = 12.0000 fsc
PlayStation 53.203425 MHz          = 12.0000 fsc
N64 VI 17.734475 x 14/5 MHz        = 11.2000 fsc
C64 dot 7.881984 MHz               = 1.7778 fsc
Amiga colour clock 3.546895 MHz    = 0.8000 fsc
Saturn 28.4375 MHz                 = 6.4141 fsc

A.4  Frame rates
----------------
NES: 26.6017125 MHz / 5 / 341 / 312              50.007 Hz
Super NES: 21.28137 MHz / 1364 / 312             50.007 Hz
Mega Drive: 53.203424 MHz / 3420 / 312           49.861 Hz
Master System: 53.203424 MHz / 3420 / 313        49.701 Hz
PlayStation: 53.203425 MHz / 3406 / 314          49.747 Hz
Commodore 64: 7.881984 MHz / 504 / 312           50.125 Hz
Amiga: 3.546895 MHz / 227 / 312.5 (interlace)    50.000 Hz

A.5  Line spacing and spot on a 27-inch tube, PAL
-------------------------------------------------
287.5 visible lines per field -> spacing 1.411 mm; prior-art spot sigma_h 0.505 lines, sigma_w 0.333
240 visible lines per field -> spacing 1.690 mm; prior-art spot sigma_h 0.422 lines, sigma_w 0.278
gap between lines at sigma_h = 0.505 lines: L 1.0: 3 %, L 0.5: 18 %, L 0.25: 50 %, L 0.1: 87 %

A.6  Comb residues for PAL
--------------------------
A 2H (two-line) comb subtracts lines n and n-2; chroma inverts between them when 2 x s is a half cycle.
NES 2C07: 341 dots x 5 master clocks / 6 2H residue |cos(2 pi s)| =  50.0 %
Super NES: 1364 master clocks / 4.8 per  2H residue |cos(2 pi s)| =  50.0 %
Mega Drive / Master System: 3420 master  2H residue |cos(2 pi s)| = 100.0 %
PlayStation: 3406 video clocks / 12      2H residue |cos(2 pi s)| =  50.0 %
Nintendo 64: 3178 VI clocks / 11.2       2H residue |cos(2 pi s)| =   0.0 %
Commodore 64 6569: 504 dots x 9/16       2H residue |cos(2 pi s)| = 100.0 %
Amiga OCS: 227 colour clocks x 1.25      2H residue |cos(2 pi s)| =   0.0 %
Atari 2600 PAL TIA: 228 clocks x 1.25    2H residue |cos(2 pi s)| = 100.0 %
BT.601 625-line: 864 samples at 13.5 MHz 2H residue |cos(2 pi s)| =   1.0 %

A.7  PAL delay-line decoding: hue error to saturation
-----------------------------------------------------
phase error  5 deg -> hue error 0, saturation x cos = 0.996
phase error 10 deg -> hue error 0, saturation x cos = 0.985
phase error 20 deg -> hue error 0, saturation x cos = 0.940
phase error 30 deg -> hue error 0, saturation x cos = 0.866

A.8  TDA4661 delay line gain
----------------------------
5.8 dB typ = x1.95 (5.3-6.3 dB)

A.9  Long afterglow sampled at 50 Hz (20 ms frames)
---------------------------------------------------
green: residue after 1, 2, 4, 8 frames of 20 ms: 0.544 %, 0.333 %, 0.201 %, 0.125 %
      (60 Hz, 16.7 ms frames: 0.606 %, 0.382 %, 0.228 %, 0.141 %)
blue: residue after 1, 2, 4, 8 frames of 20 ms: 0.442 %, 0.236 %, 0.124 %, 0.068 %
      (60 Hz, 16.7 ms frames: 0.505 %, 0.282 %, 0.145 %, 0.080 %)

A.10  EBU primaries and D65 white: RGB-to-XYZ matrix
----------------------------------------------------
luminance weights (row Y): R: 0.2220, G: 0.7067, B: 0.0713
compare the luma coefficients 0.299, 0.587, 0.114 (inherited from 1953 NTSC primaries, not EBU)

A.11  Fast phosphor decay
-------------------------
red tau = 850/ln10 = 369 us; green t0 = 35/(sqrt10-1) = 16.2 us; blue t0 = 0.092 us
at 5 PAL lines (320 us): red 42 %, green 0.23 %

A.12  Long afterglow fit (same phosphors as NTSC)
-------------------------------------------------
green: exponent 0.663; fit 8 ms 0.836 %, 16 ms 0.620 %; worst 16-800 ms 6.5 %; 1 s -10 %
blue: exponent 0.848; fit 8 ms 0.744 %, 16 ms 0.520 %; worst 16-800 ms 7.4 %; 1 s -7 %

A.13  Halation ring and beam current limiter
--------------------------------------------
critical angle 41.1 deg; ring start 2 x 10 mm x tan = 17.5 mm = 0.043 of 27-inch height
PAL fraction of time with picture: 52/64 x 576/625 = 0.749; limiter 1.4 mA / (4 mA x 0.75) = 0.467

A.14  BT.1886 constants
-----------------------
Lw 100, Lb 0.1: a = 87.03, b = 0.0596
Lw 100, Lb 0.0: a = 100.00, b = 0.0000

A.15  Red decay cross-check
---------------------------
exponential with 10 % at 850 us reaches 1 % at 1.70 ms (Sony patent: 1.9 ms)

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
6 H (2.47 m): 288 lines 30.2/deg, 240 lines 25.2/deg
4 H (1.65 m): 288 lines 20.2/deg, 240 lines 16.8/deg
2 H (0.82 m): 288 lines 10.3/deg, 240 lines 8.5/deg

A.18  Beam current limiter: per-field smoothing coefficient
-----------------------------------------------------------
50.0 Hz, tau 55 ms: alpha = 0.305
59.94 Hz, tau 55 ms: alpha = 0.262

A.19  Spot width against mask pitch (US 4,853,592 rule)
-------------------------------------------------------
Gaussian: width at 5 % / width at 50 % = 2.079; exp(-12 x 0.25) = 0.0498
prior art     FWHM 1.106 mm = 1.48 x 0.75 mm pitch, 1.27 x 0.87 mm pitch
embodiment 3  FWHM 0.933 mm = 1.24 x 0.75 mm pitch, 1.07 x 0.87 mm pitch

Self-tests against the values printed in the document
-----------------------------------------------------
all 40 self-tests passed
```

---

## Appendix B. Glossary

Each term below is linked from its first appearance in the text. Entries are alphabetical.

- <a id="gl-100hz"></a>**100 Hz set.** Television that stores each field digitally and shows it twice to remove 50 Hz flicker.
- <a id="gl-10-90"></a>**10–90 % rise time.** Time a step takes to go from 10 % to 90 % of its final value. For a first-order response it equals 2.197 τ.
- <a id="gl-15khz"></a>**15 kHz, 31 kHz.** Horizontal scan rates: 15.625 kHz for PAL TV-rate signals and about 31.5 kHz for VGA-rate signals.
- <a id="gl-240p"></a>**288p.** Progressive picture of up to about 288 visible lines, made by sending every field on the same scan lines. Typical of game consoles in PAL countries; games often drew only 224–256 of them.
- <a id="gl-2h"></a>**2H comb.** Comb filter for PAL that compares lines two apart, because V changes sign between adjacent lines.
- <a id="gl-480i"></a>**576i.** Interlaced picture of 576 visible lines: two fields of 288 lines, the second offset by half a line.
- <a id="gl-abl"></a>**ABL (automatic beam limiter).** Circuit that reduces contrast when the average beam current exceeds a limit, protecting the tube and the high-voltage supply.
- <a id="gl-adaptive"></a>**Adaptive comb.** Comb filter that falls back to a notch where adjacent lines differ, to avoid smearing vertical detail.
- <a id="gl-afterglow"></a>**Afterglow.** Light a phosphor keeps emitting long after the beam has passed, from milliseconds to about a second, at a small fraction of its peak.
- <a id="gl-aperture"></a>**Aperture correction (sharpness, peaking).** Luma filter that boosts frequencies around a few MHz so edges look sharper, usually with a small dip (pre- and overshoot) on each side of an edge.
- <a id="gl-grille"></a>**Aperture grille.** Mask made of fine vertical wires under tension, used in Sony Trinitron tubes. Phosphors are continuous vertical stripes.
- <a id="gl-arcmin"></a>**Arc minute.** One sixtieth of a degree of visual angle.
- <a id="gl-backporch"></a>**Back porch.** Short interval after the horizontal sync pulse and before the picture; it carries the colour burst.
- <a id="gl-bandpass"></a>**Band-pass filter.** Filter that passes a range of frequencies and attenuates those above and below.
- <a id="gl-baseband"></a>**Baseband.** Demodulated signals (here the colour differences), as opposed to the modulated subcarrier.
- <a id="gl-beamcurrent"></a>**Beam current.** Electron current of a gun, in milliamperes or microamperes. Light output is proportional to it.
- <a id="gl-blackmatrix"></a>**Black matrix.** Black graphite coating between the phosphor stripes or dots. It improves contrast and does not emit light.
- <a id="gl-blanking"></a>**Blanking.** Parts of each line and field that carry no picture, during which the beam returns. Blanking level is 0 IRE.
- <a id="gl-bridge"></a>**Bridge.** Strip of mask metal between two vertically adjacent slots of a slot mask.
- <a id="gl-bmy"></a>**B − Y, R − Y, G − Y (colour-difference signals).** Each colour's gamma-corrected value minus luma. Two of them plus luma are enough to rebuild R, G and B.
- <a id="gl-cathode"></a>**Cathode; cathode drive.** The electrode in each gun that emits electrons. The video signal drives the voltage between cathode and grid, which sets the beam current.
- <a id="gl-cdm2"></a>**cd/m².** Candela per square metre, the unit of luminance (screen brightness).
- <a id="gl-chroma"></a>**Chroma.** The colour part of a composite signal: a subcarrier whose amplitude is saturation and whose phase is hue.
- <a id="gl-chromaticity"></a>**Chromaticity (x, y).** Coordinates of a colour in the CIE 1931 diagram, independent of its brightness. Used for primaries and white points.
- <a id="gl-cn"></a>**C/N, S/N.** Carrier-to-noise ratio of a radio signal and signal-to-noise ratio of the video signal, both in dB.
- <a id="gl-burst"></a>**Colour burst.** About ten cycles of subcarrier on the back porch of each line. In PAL its phase swings between 135° and 225° on alternate lines, which tells the decoder the sign of V.
- <a id="gl-colourclock"></a>**Colour clock.** Clock at (or a simple fraction of) the subcarrier frequency from which a machine times its pixels.
- <a id="gl-comb"></a>**Comb filter.** Y/C separator that adds and subtracts adjacent lines (or frames). Where chroma inverts from one line to the next it cancels in one output and doubles in the other.
- <a id="gl-composite"></a>**Composite video.** Luma and chroma combined on one wire.
- <a id="gl-critical"></a>**Critical angle.** Angle beyond which light inside glass is totally reflected at the glass–air surface: arcsin(1/n).
- <a id="gl-crosscolour"></a>**Cross-colour (rainbow).** False colour produced when fine luma detail near the subcarrier frequency is decoded as chroma.
- <a id="gl-crt"></a>**CRT (cathode-ray tube).** Vacuum tube in which electron beams strike a phosphor screen to make light.
- <a id="gl-cpd"></a>**cycles per degree.** Spatial frequency of a pattern measured by the angle it subtends at the eye: the number of light–dark cycles in one degree of visual angle. Independent of screen size and distance.
- <a id="gl-d65"></a>**D65, D93.** CIE standard illuminants of about 6500 K and 9300 K, used as reference white points.
- <a id="gl-db"></a>**Decibel (dB).** Logarithmic ratio. For amplitudes, 20 × log10(ratio): −3 dB ≈ 0.71, −6 dB ≈ 0.5, −20 dB = 0.1.
- <a id="gl-deflection"></a>**Deflection, yoke.** Coils around the tube neck that steer the beams across the screen. A self-converging yoke keeps the three beams together by shaping the field, at the cost of extra vertical focusing.
- <a id="gl-delayline"></a>**Delay line (PAL).** Element that delays the chroma (glass ultrasonic line, 63.943 µs) or the demodulated colour-difference signals (baseband line, 64 µs) by one line, so each line can be averaged with the previous one.
- <a id="gl-demod"></a>**Demodulator (synchronous).** Circuit that multiplies chroma by a reference sine at a chosen phase to recover one colour-difference signal.
- <a id="gl-gammaassumed"></a>**Display gamma.** The exponent relating signal to light assumed by a standard: 2.8 for PAL B/G, although real sets were nearer 2.2–2.5.
- <a id="gl-dotmask"></a>**Dot (delta) mask.** Shadow mask with round holes in a triangular pattern; phosphors are dots in triads. Used in most PC monitors.
- <a id="gl-dtic"></a>**DTIC.** Defense Technical Information Center, the US government archive of technical reports. Its accession numbers (e.g. ADA415161) retrieve a report.
- <a id="gl-ebu"></a>**EBU primaries.** Red (0.64, 0.33), green (0.29, 0.60), blue (0.15, 0.06): the phosphor primaries specified for PAL by the European Broadcasting Union.
- <a id="gl-gun"></a>**Electron gun.** Assembly of cathode and electrodes (G1, G2, G3…) that forms and focuses one electron beam. Colour tubes have three, usually in a row (inline).
- <a id="gl-encoder"></a>**Encoder.** Chip that converts RGB into composite and S-Video.
- <a id="gl-fastblank"></a>**Fast switching (fast blanking).** SCART pin 16 signal: 1–3 V selects the RGB inputs, 0–0.4 V composite; it can switch within a line to overlay RGB graphics.
- <a id="gl-field"></a>**Field, frame.** A field is one vertical scan (about 1/60 s). In interlaced video two fields make a frame; in 240p every field is a complete frame.
- <a id="gl-fsc"></a>**fsc.** PAL colour subcarrier frequency, 4.43361875 MHz (283.75 × 15 625 Hz + 25 Hz).
- <a id="gl-gamma"></a>**Gamma.** Exponent relating signal voltage to light. A CRT produces light roughly as voltage to the power 2.2–2.8; video signals are pre-corrected for it.
- <a id="gl-gaussian"></a>**Gaussian.** Bell-shaped curve exp(−x²/2σ²). Used as a model of the beam spot and of some filters.
- <a id="gl-halation"></a>**Halation.** Glow around bright areas caused by light reflected inside the faceplate glass back onto the phosphor.
- <a id="gl-halo"></a>**halo (of a beam spot).** The dim, wide skirt of light around the bright core of an electron-beam spot. It makes the spot's profile non-Gaussian.
- <a id="gl-hanover"></a>**Hanover bars.** Alternating light and dark horizontal line pairs on a PAL set without a delay line, caused by phase errors.
- <a id="gl-hue"></a>**Hue, saturation.** Hue is the kind of colour (red, yellow…), carried by chroma phase. Saturation is its purity, carried by chroma amplitude.
- <a id="gl-iec"></a>**IEC.** International Electrotechnical Commission, which publishes measurement standards for displays.
- <a id="gl-interlace"></a>**Interlace.** Scanning one frame as two fields whose lines fall between each other.
- <a id="gl-ia"></a>**Internet Archive.** Non-profit digital library whose Wayback Machine (web.archive.org) keeps dated copies of web pages and files.
- <a id="gl-ire"></a>**IRE.** Unit of video level. Blanking is 0 IRE, reference white 100 IRE, sync tip −40 IRE; 140 IRE = 1 V.
- <a id="gl-itu"></a>**ITU-R, SMPTE.** International Telecommunication Union (radio sector) and the Society of Motion Picture and Television Engineers, which publish video standards.
- <a id="gl-jungle"></a>**Jungle chip.** Single integrated circuit doing most of a TV's video processing: Y/C separation, luma filtering, colour demodulation, matrix and sync.
- <a id="gl-leap"></a>**Leap lines (N64).** Slightly longer lines the Nintendo 64 inserts so the subcarrier phase follows the PAL 25 Hz offset.
- <a id="gl-linearlight"></a>**Linear light.** Light measured in proportion to physical energy, as opposed to gamma-encoded signal values.
- <a id="gl-lsf"></a>**Line spread function.** Profile of the blur that an optical system (here, the eye) gives to an infinitely thin line.
- <a id="gl-luma"></a>**Luma (Y).** The brightness part of a video signal, a weighted sum of gamma-corrected R, G and B.
- <a id="gl-masterclock"></a>**Master clock.** Crystal frequency from which a console derives its pixel clock and subcarrier.
- <a id="gl-moire"></a>**Moiré.** Interference pattern between two fine regular structures, here the mask and the scan lines or the picture's pixels.
- <a id="gl-nidl"></a>**NIDL.** National Information Display Laboratory (US), which tested displays for government use in the 1990s and 2000s.
- <a id="gl-notch"></a>**Notch (band-stop) filter.** Filter that removes a narrow band of frequencies. In a TV it removes chroma from luma around fsc.
- <a id="gl-ntsc"></a>**NTSC, PAL, SECAM.** The three analog colour TV systems. PAL (most of Europe, Australia, much of Asia and Africa) is the subject of this document.
- <a id="gl-p22"></a>**P22.** Family of red, green and blue phosphors used in colour picture tubes.
- <a id="gl-bgi"></a>**PAL B, G, I.** Transmission variants of PAL that share 625 lines and the 4.43 MHz subcarrier but differ in channel width and sound carrier (5.5 MHz for B/G, 6.0 MHz for I).
- <a id="gl-pald"></a>**PAL-D, PAL-S.** Decoders with (D, "delay") and without (S, "simple") the one-line delay line.
- <a id="gl-palt"></a>**Phase alternation (V-switch).** Inversion of the sign of the V component on every other line. Averaging two lines then cancels phase errors.
- <a id="gl-phosphor"></a>**Phosphor.** Material that emits light when struck by electrons.
- <a id="gl-photodiode"></a>**photodiode.** A semiconductor light sensor whose current is proportional to the light falling on it, fast enough to follow phosphor decay from microseconds onward.
- <a id="gl-pitch"></a>**Pitch (mask pitch).** Distance between repeats of the same colour in the mask: stripes for a grille, columns or rows for a slot mask, dots for a dot mask.
- <a id="gl-pixelclock"></a>**Pixel clock (dot clock).** Frequency at which a video chip outputs pixels.
- <a id="gl-ppm"></a>**ppm.** Parts per million, here the concentration of an activator such as nickel in a phosphor.
- <a id="gl-primaries"></a>**Primaries.** The chromaticities of the red, green and blue light a display emits.
- <a id="gl-rf"></a>**RF.** Radio frequency; here, a TV channel carrying modulated picture and sound.
- <a id="gl-modulator"></a>**RF modulator.** Circuit that puts composite video and sound onto a TV channel carrier so a set can receive it through the antenna input.
- <a id="gl-sandcastle"></a>**Sandcastle pulse.** Combined timing pulse inside a TV (line blanking, burst gate, field blanking) used to clock chips such as delay lines.
- <a id="gl-scanline"></a>**Scan line.** One horizontal pass of the beam. In 240p the dark gaps between them are visible.
- <a id="gl-scart"></a>**SCART (Euroconnector, Péritel).** 21-pin European audio-video connector (EN 50049-1) carrying composite, RGB, S-Video on some sets, audio and switching signals.
- <a id="gl-setup"></a>**Setup.** A 7.5 IRE black pedestal used in US NTSC. PAL has none: black equals blanking.
- <a id="gl-sha"></a>**SHA-256.** Cryptographic hash: a 64-character fingerprint that changes if a single bit of a file changes.
- <a id="gl-shadow"></a>**Shadow mask.** Perforated metal sheet behind the screen that lets each beam reach only its own phosphor colour. Slot and dot masks are both shadow masks.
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
- <a id="gl-uhf"></a>**UHF.** Ultra-high frequency TV band (470–860 MHz) used by most PAL broadcasting and console modulators.
- <a id="gl-uv"></a>**U, V.** Scaled colour-difference signals: U = 0.493 (B − Y), V = 0.877 (R − Y).
- <a id="gl-vdp"></a>**Video chip (PPU, VDP, TIA, VIC-II, GS, VI).** The console's picture generator: Picture Processing Unit (Nintendo), Video Display Processor (Sega), Television Interface Adaptor (Atari), Video Interface Chip (Commodore), Graphics Synthesizer (Sony), Video Interface (Nintendo 64).
- <a id="gl-whitepoint"></a>**White point.** The chromaticity a display shows for full white.
- <a id="gl-yc"></a>**Y/C separation.** Splitting composite video back into luma and chroma, with a notch or comb filter.

---

## Appendix C. Continuing this document

This document is not maintained by its author. It is released so that others can correct it, extend it and publish their own versions without asking permission. Whoever does so should follow these points so that the history of the evidence is not lost.

1. **New versions.** Give your version a date and a label that set it apart from this edition. Name yourself as the continuator next to the original author (for example: "Compiled by KALAVER084, December 2026; revised by …, 2031"). Keep the attribution required by the CC BY 4.0 licence and cite this December 2026 edition as the origin.
2. **Corrections.** When a value changes, keep the old value in section 12.2 with the reason.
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

Both programs use only the Python 3 standard library. Units are stated at the top of D.1. D.1 ends with self-tests that compare each derived value with the number printed in the text; `python3 derivations_pal.py --test` runs only the tests. A failed test is an arithmetic or transcription error, not a statement about the physics.

### D.1 Recompute the derived numbers

```python
#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 KALAVER084. MIT licence: free to use, copy, modify and
# redistribute, with this notice; provided "as is", without warranty of any kind.
"""Recompute every derived number in "The PAL Picture Chain from Game Console
to CRT Phosphor" (Appendix A). Standard library only.  Run: python3 derivations_pal.py

Units: frequencies in Hz, times in seconds unless a name ends in _us or _ms,
lengths in mm, light L linear with reference white = 1.
"line" as a length is the spacing between the lines of one PAL field.

The last block ("Self-tests") compares the computed numbers with the values
printed in the document and stops with an error if any differs by more than
its rounding. A failed test is an arithmetic or transcription error; it says
nothing about whether the physical assumption behind a number is right.
Run "python3 derivations_pal.py --test" to run only the tests.
"""

import math
import sys

FSC = 4.43361875e6  # PAL B/G/I colour subcarrier, Hz
FH = 15625.0  # line rate, Hz


QUIET = "--test" in sys.argv


def head(t):
    if not QUIET:
        print("\n" + t + "\n" + "-" * len(t))


_print = print


def print(*a, **k):  # noqa: A001 - silenced in --test mode
    if not QUIET:
        _print(*a, **k)


head("A.1  The standard: subcarrier and line")
print(f"283.75 x 15625 + 25 = {283.75*FH+25:.2f} Hz")
print(
    f"cycles per 64 us line = {FSC/FH:.4f}; "
    f"per frame (625 lines) offset gives +1 cycle per 625 lines"
)
print(f"1H glass delay line for PAL = 283.5 cycles = {283.5/FSC*1e6:.4f} us")

head("A.2  Consoles: colour cycles per line and per-line advance s (fractional part)")
rows = [
    ("NES 2C07: 341 dots x 5 master clocks / 6 per cycle", 341 * 5 / 6),
    ("Super NES: 1364 master clocks / 4.8 per cycle", 1364 / 4.8),
    ("Mega Drive / Master System: 3420 master clocks / 12", 3420 / 12),
    ("PlayStation: 3406 video clocks / 12", 3406 / 12),
    ("Nintendo 64: 3178 VI clocks / 11.2", 3178 / 11.2),
    ("Commodore 64 6569: 504 dots x 9/16", 504 * 9 / 16),
    ("Amiga OCS: 227 colour clocks x 1.25", 227 * 1.25),
    ("Atari 2600 PAL TIA: 228 clocks x 1.25", 228 * 1.25),
    ("BT.601 625-line: 864 samples at 13.5 MHz", 864 / 13.5e6 * FSC),
    ("Saturn PAL 352 mode: 455 dots at 7.109375 MHz", 455 / 7.109375e6 * FSC),
]
for name, c in rows:
    print(
        f"{name:52s} {c:9.4f}  s = {c-math.floor(c):.4f}  ({(c-math.floor(c))*360:5.1f} "
        f"deg/line)"
    )

head("A.3  Clock ratios to fsc")
for name, f in (
    ("NES master 26.6017125 MHz", 26.6017125e6),
    ("SNES master 21.28137 MHz", 21.28137e6),
    ("Mega Drive master 53.203424 MHz", 53.203424e6),
    ("PlayStation 53.203425 MHz", 53.203425e6),
    ("N64 VI 17.734475 x 14/5 MHz", 17.734475e6 * 14 / 5),
    ("C64 dot 7.881984 MHz", 7.881984e6),
    ("Amiga colour clock 3.546895 MHz", 3.546895e6),
    ("Saturn 28.4375 MHz", 28.4375e6),
):
    print(f"{name:34s} = {f/FSC:.4f} fsc")

head("A.4  Frame rates")
for name, f in (
    ("NES: 26.6017125 MHz / 5 / 341 / 312", 26.6017125e6 / 5 / 341 / 312),
    ("Super NES: 21.28137 MHz / 1364 / 312", 21.28137e6 / 1364 / 312),
    ("Mega Drive: 53.203424 MHz / 3420 / 312", 53.203424e6 / 3420 / 312),
    ("Master System: 53.203424 MHz / 3420 / 313", 53.203424e6 / 3420 / 313),
    ("PlayStation: 53.203425 MHz / 3406 / 314", 53.203425e6 / 3406 / 314),
    ("Commodore 64: 7.881984 MHz / 504 / 312", 7.881984e6 / 504 / 312),
    ("Amiga: 3.546895 MHz / 227 / 312.5 (interlace)", 3.546895e6 / 227 / 312.5),
):
    print(f"{name:48s} {f:.3f} Hz")

head("A.5  Line spacing and spot on a 27-inch tube, PAL")
k5 = 2 * math.sqrt(2 * math.log(20))
h = 405.6
for n in (287.5, 240):
    sp = h / n
    print(
        f"{n} visible lines per field -> spacing {sp:.3f} mm; "
        f"prior-art spot sigma_h {3.49/k5/sp:.3f} lines, sigma_w {2.30/k5/sp:.3f}"
    )


def gap(Lv, s0):
    s = s0 * max(Lv**0.375, 0.35)
    g = lambda x: sum(math.exp(-0.5 * ((x - n) / s) ** 2) for n in range(-6, 7))
    return 1 - g(0.5) / g(0.0)


s0 = 3.49 / k5 / (h / 287.5)
print(
    "gap between lines at sigma_h = %.3f lines:" % s0,
    ", ".join(f"L {L}: " f"{gap(L, s0)*100:.0f} " f"%" for L in (1.0, 0.5, 0.25, 0.1)),
)

head("A.6  Comb residues for PAL")
print(
    "A 2H (two-line) comb subtracts lines n and n-2; "
    "chroma inverts between them when 2 x s is a half cycle."
)
for name, c in rows[:9]:
    s = c - math.floor(c)
    print(f"{name[:40]:40s} 2H residue |cos(2 pi s)| = {abs(math.cos(2*math.pi*s))*100:5.1f} %")

head("A.7  PAL delay-line decoding: hue error to saturation")
for err in (5, 10, 20, 30):
    print(
        f"phase error {err:2d} deg -> hue error 0, "
        f"saturation x cos = {math.cos(math.radians(err)):.3f}"
    )

head("A.8  TDA4661 delay line gain")
print(f"5.8 dB typ = x{10**(5.8/20):.2f} (5.3-6.3 dB)")

head("A.9  Long afterglow sampled at 50 Hz (20 ms frames)")
TAU = (15, 60, 240, 800)
AMP = {
    "green": (0.007433, 0.003105, 0.000077, 0.001216),
    "blue": (0.008222, 0.002132, 0.000294, 0.000470),
}
for ph, a in AMP.items():
    f = lambda t: sum(ai * math.exp(-t / ti) for ai, ti in zip(a, TAU))
    print(
        f"{ph}: residue after 1, 2, 4, 8 frames of 20 ms: "
        f"" + ", ".join(f"{f(20*k)*100:.3f} %" for k in (1, 2, 4, 8))
    )
    print(
        f"      (60 Hz, 16.7 ms frames: "
        f"" + ", ".join(f"{f(16.683*k)*100:.3f} %" for k in (1, 2, 4, 8)) + ")"
    )

head("A.10  EBU primaries and D65 white: RGB-to-XYZ matrix")
prim = {"R": (0.64, 0.33), "G": (0.29, 0.60), "B": (0.15, 0.06)}
W = (0.3127, 0.3290)


def xyz(x, y):
    return (x / y, 1.0, (1 - x - y) / y)


cols = [xyz(*prim[c]) for c in "RGB"]
Wv = xyz(*W)
M = [[cols[j][i] for j in range(3)] for i in range(3)]


def solve(A, b):
    A = [r[:] + [b[i]] for i, r in enumerate(A)]
    for i in range(3):
        p = max(range(i, 3), key=lambda r: abs(A[r][i]))
        A[i], A[p] = A[p], A[i]
        for r in range(3):
            if r != i:
                f = A[r][i] / A[i][i]
                A[r] = [x - f * y for x, y in zip(A[r], A[i])]
    return [A[i][3] / A[i][i] for i in range(3)]


S = solve(M, list(Wv))
print(
    "luminance weights (row Y):",
    ", ".join(f"{c}: " f"{cols[k][1]*S[k]:.4f}" for k, c in enumerate("RGB")),
)
print(
    "compare the luma coefficients 0.299, 0.587, 0.114 "
    "(inherited from 1953 NTSC primaries, not EBU)"
)

head("A.11  Fast phosphor decay")
tR = 850 / math.log(10)
print(
    f"red tau = 850/ln10 = {tR:.0f} us; "
    f"green t0 = 35/(sqrt10-1) = {35/(math.sqrt(10)-1):.1f} us; "
    f"blue t0 = {0.2/(math.sqrt(10)-1):.3f} us"
)
t5 = 5 * 64.0
print(
    f"at 5 PAL lines ({t5:.0f} us): red {math.exp(-t5/tR)*100:.0f} %, "
    f"green {100/(1+t5/(35/(math.sqrt(10)-1)))**2:.2f} %"
)

head("A.12  Long afterglow fit (same phosphors as NTSC)")
PAT = {"green": (0.0095, 0.006), "blue": (0.009, 0.005)}
for ph, a in AMP.items():
    p8, p16 = PAT[ph]
    n = math.log(p8 / p16) / math.log(2)
    f = lambda t: sum(ai * math.exp(-t / ti) for ai, ti in zip(a, TAU))
    law = lambda t: p16 * (t / 16) ** (-n)
    worst = max(abs(f(t) / law(t) - 1) for t in (16, 25, 40, 63, 100, 160, 250, 400, 630, 800))
    print(
        f"{ph}: exponent {n:.3f}; fit 8 ms {f(8)*100:.3f} %, 16 ms {f(16)*100:.3f} %; "
        f"worst 16-800 ms {worst*100:.1f} %; 1 s {(f(1000)/law(1000)-1)*100:+.0f} %"
    )

head("A.13  Halation ring and beam current limiter")
tc = math.degrees(math.asin(1 / 1.52))
print(
    f"critical angle {tc:.1f} deg; "
    f"ring start 2 x 10 mm x tan = {20*math.tan(math.radians(tc)):.1f} mm = "
    f"{20*math.tan(math.radians(tc))/405.6:.3f} of 27-inch height"
)
print(
    f"PAL fraction of time with picture: 52/64 x 576/625 = {52/64*576/625:.3f}; "
    f"limiter 1.4 mA / (4 mA x 0.75) = {1.4/3:.3f}"
)

head("A.14  BT.1886 constants")


def bt1886(lw, lb, g=2.4):
    n = lw ** (1 / g) - lb ** (1 / g)
    return n**g, lb ** (1 / g) / n


for lw, lb in ((100, 0.1), (100, 0.0)):
    a, b = bt1886(lw, lb)
    print(f"Lw {lw}, Lb {lb}: a = {a:.2f}, b = {b:.4f}")

head("A.15  Red decay cross-check")
print(f"exponential with 10 % at 850 us reaches 1 % at {0.85 * 2:.2f} ms (Sony patent: 1.9 ms)")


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
        f"{k} H ({k*H/1000:.2f} m): 288 lines {lines_per_degree(288, k):.1f}/deg, "
        f"240 lines {lines_per_degree(240, k):.1f}/deg"
    )

head("A.18  Beam current limiter: per-field smoothing coefficient")


def abl_alpha(fps, tau):
    return 1 - math.exp(-1 / (fps * tau))


for fps in (50.0, 59.94):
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


check("A.1 fsc", 283.75 * FH + 25, 4433618.75, 1e-6)
check("A.1 delay line us", 283.5 / FSC * 1e6, 63.943, 5e-4)
for name, want in (
    ("NES", 284 + 1 / 6),
    ("Super NES", 284 + 1 / 6),
    ("Mega Drive", 285.0),
    ("PlayStation", 283.8333),
    ("Nintendo 64", 283.75),
    ("Commodore 64", 283.5),
    ("Amiga", 283.75),
    ("Atari 2600", 285.0),
):
    got = [c for n, c in rows if n.startswith(name)][0]
    check(f"A.2 {name} cycles per line", got, want, 5e-5)
check("A.3 NES ratio", 26.6017125e6 / FSC, 6.0, 1e-6)
check("A.3 SNES ratio", 21.28137e6 / FSC, 4.8, 1e-5)
check("A.3 Mega Drive ratio", 53.203424e6 / FSC, 12.0, 1e-6)
check("A.4 NES Hz", 26.6017125e6 / 5 / 341 / 312, 50.007, 5e-4)
check("A.4 Mega Drive Hz", 53.203424e6 / 3420 / 312, 49.861, 5e-4)
check("A.4 Master System Hz", 53.203424e6 / 3420 / 313, 49.701, 5e-4)
check("A.5 line spacing", h / 287.5, 1.411, 5e-4)
check("A.5 sigma tall", s0, 0.505, 5e-4)
check("A.5 sigma wide", 2.30 / k5 / (h / 287.5), 0.333, 5e-4)
for Lv, want in ((1.0, 3), (0.5, 18), (0.25, 50), (0.1, 87)):
    check(f"A.5 gap at L={Lv}", gap(Lv, s0) * 100, want, 0.6)
for err, want in ((5, 0.996), (10, 0.985), (20, 0.940), (30, 0.866)):
    check(f"A.7 cos {err}", math.cos(math.radians(err)), want, 5e-4)
check("A.8 TDA4661 gain", 10 ** (5.8 / 20), 1.95, 0.005)
check("A.13 critical angle", tc, 41.1, 0.05)
check("A.13 picture fraction", 52 / 64 * 576 / 625, 0.749, 5e-4)
check("A.13 limiter threshold", 1.4 / 3, 0.467, 5e-4)
a, b = bt1886(100, 0.1)
check("A.14 BT.1886 a", a, 87.03, 0.005)
check("A.14 BT.1886 b", b, 0.0596, 5e-5)
check("A.16 ring T=0.55", ring(0.55) * 100, 5.8, 0.05)
check("A.16 ring ratio 0.85/0.55", ring(0.85) / ring(0.55), 4.84, 0.005)
check("A.17 288 lines at 6 H", lines_per_degree(288, 6), 30.2, 0.05)
check("A.18 alpha 50 Hz", abl_alpha(50.0, 0.055), 0.305, 5e-4)
check("A.19 5 %/50 % width ratio", k5 / FWHM, 2.08, 0.005)
check("A.19 prior-art FWHM mm", 2.30 / k5 * FWHM, 1.11, 0.005)
check("A.19 embodiment 3 FWHM mm", 1.94 / k5 * FWHM, 0.93, 0.005)
_print(f"all {len(CHECKS)} self-tests passed")
```

### D.2 Check archive copies and fingerprint PDFs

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

The weakest values in this record (section 12.1 and the ranges of section 12.3) could be settled by measuring real sets. This appendix describes how, so that measurements made by different people can be compared and added to the record. One set is one sample: report each set separately.

**E.1 Record the setup.** Write down, for every measurement:

- Television: maker, model, chassis, tube part number, date of manufacture, region; any modification (RGB mod, recapping, replaced flyback); service-menu values if they can be read.
- Settings: picture or contrast, brightness, colour, tint, sharpness, SVM or "velocity modulation" setting, picture mode, colour temperature.
- Signal: console and board revision, region, cable type (RF, composite, S-video, RGB) and length, any switch or upscaler in the path.
- Room: light level, and whether the set had been on for at least 30 minutes.
- Camera or meter: body, lens and focal length, ISO, shutter, aperture, fixed white balance, raw files; distance to the screen and angle; meter model and calibration date.

**E.2 Test patterns.** Use patterns whose pixel values are known exactly: full-field black, white and grey steps (10, 25, 50, 75, 100 %); a grey ramp; single-pixel horizontal and vertical lines; alternating one-pixel columns; colour bars; a small black square on white; white windows of 1 %, 10 %, 25 %, 50 % and 100 % of the screen area. Freely available 240p test-pattern programs for the common consoles provide most of these.

**E.3 Spot and line gaps.** Photograph the screen centre perpendicularly with a macro lens, at grey steps of 100, 50, 25 and 10 %. Use a shutter time that is a whole number of fields (1/25 or 1/12.5 s at 50 Hz) so that every line is exposed equally. Bracket the exposure so that no step is clipped; clipped highlights hide the gaps. Put a ruler on the glass for scale. Measure the dip between lines as a fraction of the peak, and compare with the gap table of section 8.1. Repeat at a corner to see the spot change.

**E.4 Fine detail and moiré.** Photograph single-pixel lines and alternating columns at the centre and the corners, at a distance where the mask is resolved and at one where it is not.

**E.5 Phosphor persistence.** A [photodiode](#gl-photodiode) (for example a BPW34) with a transimpedance amplifier into an oscilloscope, in a dark room, covered by a red, green or blue full-field. Show a white box for several frames, then black, and record from the first microseconds to two seconds; a logarithmic time axis and several sweep speeds are needed. Subtract the dark level. A high-speed camera of 1000 frames per second or more can replace the photodiode for the slow part. Compare with sections 8.4 and 8.5.

**E.6 Halation.** Measure the luminance at the centre of black squares of several sizes inside a white field, with a spot meter or a calibrated raw photograph, and the luminance of a full black field. The excess over black, against square size, gives both h and the ring profile of section 8.6.

**E.7 Beam current limiter.** Measure the luminance at the centre of white windows of increasing area. The window size at which the centre starts to dim gives the threshold; the photodiode of E.5, recording a step from black to a full white field, gives the time constant (8.7).

**E.8 Cables.** Repeat E.3 and E.4 with the same pattern through each available connection, with identical framing and exposure.

**E.9 Report.** Publish the raw files, the patterns, every field of E.1, and the meter's stated accuracy. Say which values in this record the measurement confirms or contradicts.

---

*End of document. December 2026.*
