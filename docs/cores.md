# Bundled cores: versions, build and changes

The release bundles 16 libretro cores. Fifteen were built from source with MinGW-w64 (x86_64) at the commits below;
Dolphin is the libretro buildbot's own Windows build. Four cores carry small local changes, published in
[`patches/`](../patches) as required by their licenses. The others are unmodified.

| File | Core (systems) | Repository | Commit | Date | Changes |
| --- | --- | --- | --- | --- | --- |
| `snes9x_libretro.dll` | Snes9x (Super Nintendo) | [libretro/snes9x](https://github.com/libretro/snes9x) | `f79edac` | 2026-12-06 | none |
| `fceumm_libretro.dll` | FCEUmm (NES) | [libretro/libretro-fceumm](https://github.com/libretro/libretro-fceumm) | `fb919fb` | 2026-11-22 | none |
| `genesis_plus_gx_libretro.dll` | Genesis Plus GX (Mega Drive, Master System) | [libretro/Genesis-Plus-GX](https://github.com/libretro/Genesis-Plus-GX) | `51348f6` | 2026-11-25 | none |
| `picodrive_libretro.dll` | PicoDrive (Sega 32X) | [libretro/picodrive](https://github.com/libretro/picodrive) | `1890c29` | 2026-09-26 | none |
| `mednafen_psx_libretro.dll` | Beetle PSX (PlayStation) | [libretro/beetle-psx-libretro](https://github.com/libretro/beetle-psx-libretro) | `fc93458` | 2026-12-11 | none |
| `mednafen_saturn_libretro.dll` | Beetle Saturn (Sega Saturn) | [libretro/beetle-saturn-libretro](https://github.com/libretro/beetle-saturn-libretro) | `eaf2679` | 2026-12-14 | none |
| `mednafen_pce_fast_libretro.dll` | Beetle PCE Fast (PC Engine) | [libretro/beetle-pce-fast-libretro](https://github.com/libretro/beetle-pce-fast-libretro) | `2e08e70` | 2026-11-27 | none |
| `mupen64plus_next_libretro.dll` | Mupen64Plus-Next (Nintendo 64) | [libretro/mupen64plus-libretro-nx](https://github.com/libretro/mupen64plus-libretro-nx) | `8623e49` | 2026-11-24 | none |
| `parallel_n64_libretro.dll` | ParaLLEl-N64 (Nintendo 64, Angrylion renderer) | [libretro/parallel-n64](https://github.com/libretro/parallel-n64) | `df52ac4` | 2026-12-10 | [dither at native pixel](../patches/parallel-n64.patch) |
| `pcsx2_libretro.dll` | LRPS2 (PlayStation 2) | [libretro/ps2](https://github.com/libretro/ps2) | `ec28b02` | 2026-12-12 | [build without Direct3D 12](../patches/lrps2.patch) |
| `flycast_libretro.dll` | Flycast (Dreamcast, Naomi, Atomiswave) | [flyinghead/flycast](https://github.com/flyinghead/flycast) | `3ca6089` | 2026-12-12 | none |
| `dolphin_libretro.dll` | Dolphin (GameCube) | [libretro/dolphin](https://github.com/libretro/dolphin) | buildbot | 2026-12-14 | none (prebuilt) |
| `stella_libretro.dll` | Stella (Atari 2600) | [stella-emu/stella](https://github.com/stella-emu/stella) | `69bdd46` | 2026-12-13 | none |
| `vice_x64sc_libretro.dll` | VICE x64sc (Commodore 64) | [libretro/vice-libretro](https://github.com/libretro/vice-libretro) | `9dba373` | 2026-11-28 | [MinGW build flag](../patches/vice-libretro.patch) |
| `fbneo_libretro.dll` | FinalBurn Neo (arcade) | [libretro/FBNeo](https://github.com/libretro/FBNeo) | `23f5deb` | 2026-12-13 | none |
| `dosbox_pure_libretro.dll` | DOSBox Pure (DOS) | [libretro/dosbox-pure](https://github.com/libretro/dosbox-pure) | `e39497e` | 2026-11-06 | [static runtime](../patches/dosbox-pure.patch) |

Dolphin also needs its `dolphin-emu/Sys` folder (from the buildbot's `assets/system/Dolphin.zip`) next to the program;
Retro Perceptual copies it to its data folder the first time a GameCube game opens.

## What each patch does

- **parallel-n64**: when the Angrylion renderer runs at 2× or 4×, the dither pattern is taken from the native pixel,
  as on the console, so averaging the subpixels keeps it instead of erasing it.
- **lrps2**: builds with MinGW without the Direct3D 12 renderer and without linking `onecore`; Direct3D 11 is the
  only renderer Retro Perceptual uses.
- **vice-libretro**: adds `-DNEED_STRCASESTR` to the `wincross64` platform, which MinGW needs.
- **dosbox-pure**: links the C++ runtime statically, so the DLL needs no MinGW runtime DLLs next to it.

## Building a core

Example (Linux, MinGW-w64 cross compiler):

```sh
git clone https://github.com/libretro/beetle-saturn-libretro
cd beetle-saturn-libretro
git checkout eaf2679
make platform=win CC=x86_64-w64-mingw32-gcc CXX=x86_64-w64-mingw32-g++ AR=x86_64-w64-mingw32-ar -j4
```

For a patched core, apply its patch after the checkout: `git apply ../patches/<core>.patch`.
