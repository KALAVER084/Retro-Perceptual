#!/bin/sh
# Compila Retro Perceptual con MinGW-w64 (desde Linux, o en Windows con MSYS2).
# Uso: SDL2=/ruta/a/sdl2 ./build.sh   (SDL2 estático: include/ y lib/ con libSDL2.a)
set -e
SDL2=${SDL2:-../sdl2/inst}
CROSS=${CROSS:-x86_64-w64-mingw32-}
${CROSS}windres res.rc -O coff -o res.o          # icono, manifiesto y los sombreadores de shaders/
${CROSS}gcc -O2 -c miniz.c -o miniz.o
${CROSS}g++ -O2 -std=c++17 -municode -mwindows -I"$SDL2/include" -I"$SDL2/include/SDL2" main.cpp res.o miniz.o \
  -o "Retro Perceptual.exe" -static -L"$SDL2/lib" -lSDL2 -ld3d11 -ldxgi -lwinhttp -lbcrypt -ld3dcompiler -ldwmapi -lcomctl32 -lcomdlg32 \
  -lwinmm -lole32 -loleaut32 -limm32 -lversion -lsetupapi -lgdi32 -luser32 -lshell32 -luuid -lcfgmgr32 -lpsapi -lruntimeobject
echo "listo: Retro Perceptual.exe"
