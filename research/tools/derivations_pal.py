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
