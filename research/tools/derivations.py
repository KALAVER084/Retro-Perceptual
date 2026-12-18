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
