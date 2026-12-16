// Retro Perceptual (antes SNES Perceptual) — anfitrión libretro con reconstrucción perceptual
//
// Cada cuadro se procesa a la resolución nativa del sistema, con varias muestras por píxel
// sincronizadas con su reloj de píxel real, y solo el último paso conoce la resolución del monitor.
//   · Super Nintendo (Snes9x): señal de televisor (compuesto, S-Video o RGB) a 5.37 MHz.
//   · PC con DOS (DOSBox Pure): monitor VGA, RGB de banda ancha, doble barrido, imagen 4:3.
// Cadena: señal -> filtros -> curva del tubo (voltaje a luz) -> foco del haz -> perfil vertical del punto
// medido (las líneas de barrido salen de su alto, desde la versión 24) -> ojo. Sin máscara: la tríada de una
// tele de 27" (~0.75 mm) mide 1.1 minutos de arco desde el sofá, donde el ojo deja pasar menos del 5 %. (Desde la
// versión 93 hay rejilla de fósforo por perfil: shaders/40_present.hlsl.)
//
// Organización (versión 97): este archivo junta las partes de parts/ en orden, en una sola unidad de compilación;
// los sombreadores están en shaders/ y van dentro del ejecutable como recursos (res.rc).
//
// Mandos: Xbox, PlayStation (DualShock 4 / DualSense), Switch Pro y otros, mediante SDL.
// Atajos (Super Nintendo): Ctrl+O abrir · F1 reiniciar · F2 píxeles crudos · F3 ajustes · F4 velocidad
//         F5 guardar estado · F7 cargar estado · F11 o Alt+Enter pantalla completa · Esc salir de ella
// En DOS el teclado es del juego: los mismos atajos con Ctrl+Alt delante (Ctrl+Alt+F3...).
// Ratón en DOS: clic en la ventana para capturarlo, Ctrl+F10 para soltarlo.

#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <unordered_set>
#include <map>
#include <csignal>
#include <exception>
#include <shellapi.h>
#include <shlobj.h>
#include <deque>
#include "version.h"
#include <shobjidl.h>
#include <commctrl.h>
#include <commdlg.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <mmsystem.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dxgi1_3.h>
#include <dxgi1_4.h>
#include <dxgi1_6.h>
#include <psapi.h>
#include <d3d10.h>
#include <dwmapi.h>
#include <d3dcompiler.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <string>
#include <vector>
#include <algorithm>
#include <functional>
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "libretro.h"
#include "miniz.h"   // lectura de .zip (miniz, dominio público / MIT)
#include <unordered_map>
#include <random>

#include "parts/00_i18n.inl"
#include "parts/01_log.inl"
#include "parts/02_settings.inl"
#include "parts/03_libretro.inl"
#include "parts/04_hwrender.inl"
#include "parts/05_audio.inl"
#include "parts/06_input.inl"
#include "parts/07_gpu.inl"
#include "parts/07b_capture.inl"
#include "parts/08_games.inl"
#include "parts/09_emulation.inl"
#include "parts/10_folders.inl"
#include "parts/11_settings_window.inl"
#include "parts/12_pads_window.inl"
#include "parts/12b_recorder.inl"
#include "parts/13_main_window.inl"
