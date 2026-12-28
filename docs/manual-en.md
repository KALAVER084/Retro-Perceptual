# Retro Perceptual: user manual

Version 1.0.0-beta.5 · December 2026 · [En español](manual.md)

How to use Retro Perceptual (version 1.0.0-beta.5): opening games, controls and shortcuts, choosing the TV, and the slow motion, pause, magnifier and recording tools. How it works inside is in the [technical document](technical.md).

## Getting started

Unzip the package into any folder and open **Retro Perceptual.exe**. Nothing is installed. Each console's core (the .dll files) already sits next to the program.

1. **Open a game:** drag it onto the window, or use **File > Open game…** (Ctrl+O). Loose files and .zip files both work. The program recognizes the console by the extension.
2. **If the console needs a BIOS** (PlayStation 2, Saturn, Naomi, Neo Geo, PC Engine CD), the program says which file is missing and which folder it goes in. BIOS files are not included: they come from a console you own.
3. **Folders:** **File > Game and BIOS folders…** sets where you keep games and BIOS files. By default they are in Documents\\Retro Perceptual.
4. **To continue later:** **Ctrl+R** opens the last game where you left off. An automatic state is saved on exit.

Each console starts with the cable and TV typical of its time, with factory values already set. Nothing needs changing to start.

The program's language is changed in **Language / Idioma** (English or Spanish).

## Controls

Xbox, PlayStation, Switch Pro and compatible controllers work, up to two. Buttons are used **by position**, not by the letter printed on them:

| Controller button | Super Nintendo | Xbox | PlayStation |
| --- | --- | --- | --- |
| Bottom | B | A | cross |
| Right | A | B | circle |
| Left | Y | X | square |
| Top | X | Y | triangle |
| Shoulder buttons | L and R | LB and RB | L1 and R1 |

The other consoles follow the same idea. On the Mega Drive and 32X, with the 6-button pad, L and R are X and Z, and Select is Mode. **Picture > Controllers…** (F6) shows the detected controllers and sets the stick dead zone, whether the left stick also moves the D-pad, and the controller in DOS.

With the keyboard (Super Nintendo): arrows to move, **Z** = B, **X** = A, **A** = Y, **S** = X, **Q** = L, **W** = R, **Enter** = Start, **Right Shift** or **Backspace** = Select.

In DOS, the keyboard and mouse belong to the game. Click the picture to let the game take the mouse; **Ctrl+F10** releases it. DOSBox Pure maps the controller to each known game's keys.

## Shortcuts

In DOS every shortcut takes **Ctrl+Alt** in front (Ctrl+Alt+F3, Ctrl+Alt+M…), so no keys are taken from the game. Alt+Enter works the same.

| Shortcut | What it does |
| --- | --- |
| **Game** |  |
| Ctrl+O | Open a game |
| Ctrl+R | Continue where you left off (last game) |
| Ctrl+D | Change disc (multi-disc games) |
| F1 | Reset the console |
| Ctrl+P or Pause | Pause and resume |
| Ctrl+period | Advance one frame (pauses first if needed) |
| **States** |  |
| F5 | Save state |
| F7 | Load state |
| F9 / Shift+F9 | Next / previous save slot (0 to 9) |
| **Picture** |  |
| F2 | Compare with raw pixels (no TV) |
| Ctrl+K / Ctrl+Shift+K | Next / previous cable: RGB, S-Video, composite and RF from 45 to 25 dB |
| F3 | TV settings |
| F4 | Show speed, lag and sound (in the title bar; in fullscreen, top left) |
| F6 | Controllers |
| F8 | Beam scan (experimental) |
| F11 or Alt+Enter | Fullscreen (Esc leaves) |
| Ctrl+Up / Ctrl+Down | This game's TV brightness, ±1 IRE |
| Ctrl+Left / Ctrl+Right | This game's TV contrast, ±5 % |
| Ctrl+L | Magnifier (the mouse wheel changes the zoom) |
| Ctrl+M | Beam slow motion (its keys are below) |
| **Screenshots and recording** |  |
| F12 | Screenshot (in Pictures) |
| Ctrl+F12 | Record the game to export later (in DOS: Ctrl+Alt+Shift+F12) |
| Ctrl+Shift+F12 | Record what you see on screen (in DOS, from the menu only) |
| **DOS** |  |
| Click the picture | The game takes the mouse |
| Ctrl+F10 | Release the mouse |

**From the controller**, holding the center button (PS, Xbox or Home):

| With the center button | What it does |
| --- | --- |
| R1 / L1 | Save state / load state |
| D-pad right / left | Next / previous save slot |
| D-pad down | Advance one frame |
| D-pad up | Record the game (like Ctrl+F12) |
| Left trigger (L2 / LT) | Next cable |
| Cross (A on Xbox) | Pause |
| Circle (B on Xbox) | Beam slow motion |
| Square (X on Xbox) | Screenshot |
| Triangle (Y on Xbox) | Change disc |
| Options (Start) | Continue where you left off |
| Share (Back) | Fullscreen |

The short list of shortcuts is also in the program, in **Help > Controls and shortcuts**.

## The TV

The most important choices are in two places: the **cable**, in the **Cable (consoles)** menu, and the **TV**, in the settings (**F3**). Everything else comes with that TV's factory values.

**Cable.** It changes the picture a lot:

- **RF (antenna / coax):** what almost everyone had with an old console. A softer picture and, with a weak signal, snow. Signal quality goes from 45 dB (console over coax, clean) to 25 dB (distant channel).
- **Composite:** the yellow cable. Color dots crawling along edges and colors that bleed a little.
- **S-Video:** keeps brightness and color apart. No crawling dots and sharper.
- **RGB:** the cleanest signal, like a studio monitor.

For quick comparisons, **Ctrl+K** steps through every cable, from cleanest to dirtiest: RGB, S-Video, composite and RF at 45, 35, 29 and 25 dB. **Ctrl+Shift+K** goes back; with a controller, center button + left trigger. When the cable, the TV or F2 changes, a label with the TV and cable ("Sony Trinitron KV-27S25 · RF 29 dB") shows at the bottom left for about 4 seconds and goes away by itself. The label also appears in "record what you see", so the video says what is being shown.

**TV.** Choosing a model loads its factory values: the chip that decodes color, the filter that separates brightness and color, the phosphor mask, the tube size and the beam spot. If you then change something, the TV shows as "modified by hand". **Factory defaults** (bottom right in F3) returns to that console's values with the chosen TV. Since 1.0.0-beta.3 the list also has the JVC AV-27D302 (D-Series), the Sony Trinitron KV-32XBR48 and the Commodore 1084S monitor. Since 1.0.0-beta.4 there are the RCA ColorTrak E13169GM (measured with a colorimeter) and the 1954 RCA CT-100, the first mass-produced color TV: with its phosphors, anything that moves leaves a yellow trail. Since 1.0.0-beta.5 there is the Sony Trinitron KV-13M20, the small 13" Trinitron: of the console TVs, it is the only one whose grille shows at full screen on a 1080 display. Each TV in the list ends with how its grille comes out with the picture you have right now: "sharp grille" (whole pixels per color: 3 per triad or an exact multiple), "grille visible" (drawn, not aligned) or "grille with magnifier only" (too fine). A line under the list gives the details for the chosen one: pixels per triad and from what picture height it is drawn. The first option in the list, the **hypothetical TV** (formerly "None in particular"; the default TV), uses each console's own values and an aperture grille whose pitch is worked out so that every triad is exactly 3 pixels: the grille is sharp at any resolution and window size. It is not a real model: at 1080, for example, its grille is coarser than any TV of that size had. The **hypothetical Commodore 1084S**, last in the list, is Commodore's monitor with all its values (decoder, no comb filter, cool white, 13") and its slot mask (the brick pattern) fitted to 3 pixels per triad, so it is sharp at any resolution. Among the DOS monitors, the **hypothetical Sony Multiscan 15sf** does the same with the 15sf: its values and its grille fitted to 3 pixels per triad (no real PC monitor shows its mask below about 1700 picture lines). The **hypothetical IBM 5153** is the CGA monitor with its values and a triangle dot mask, 2 × 2 pixels per dot, sharp at any resolution. On the grille one, the **Damper wires** checkbox (advanced view) draws the two fine horizontal lines that held the grille of larger Trinitrons; they barely show, as on the TV.

**Simple and advanced view.** Since 1.0.0-beta.5, F3 opens in the **simple view**, with what changes the experience most: the TV (or the PC monitor), the cable, the aspect ratio, brightness and contrast, the eye blur, the beam scan (F8), run-ahead and **Factory defaults**. Everything else is behind **Advanced…**, with the chosen TV's factory values: choosing a TV loads them as always, even when they are not on view. If you change something of the TV by hand in the advanced view, the title of the TV list says so in the simple view too. The program remembers which view you left open.

**F3 settings**, by group:

| Group | What is set |
| --- | --- |
| TV and cable | TV model, PC monitor (DOS) and its card, cable, brightness/color separator, adaptive comb |
| Color | Tube color (phosphors and white), decoder, black at 7.5 IRE, tint, tube gamma |
| Knobs | TV brightness and contrast, for this game or the whole system |
| Sharpness | Brightness and color bandwidths, spot size and its minimum at low current, edge peaking, chroma trap, scan velocity modulation (SVM) |
| Tube | Phosphor grille, glass halation, phosphor afterglow, beam current limiter (ABL), overscan, frame-by-frame chroma crawl, field-by-field interlace |
| Picture | Aspect ratio, internal resolution (PlayStation, N64, PS2), run-ahead |
| Sizes | TV size and couch distance; your monitor's size and your eye distance (for the eye blur, experimental) |
| Experimental | Beam scan (F8) and its brightness, eye blur, HDR output and its white (untested) |

**Brightness and contrast knobs.** They make up for your monitor, which is not a CRT. Changes are saved **per game**: Ctrl+arrows while playing, or the F3 controls. **Back to the system's** clears the game's values; **Use these for the whole system** applies them to every game of that console.

**Phosphor grille.** It is on for every TV where it fits on your screen: it turns itself off when each phosphor triad would take less than about 2.5 pixels. That is why professional monitors, with finer masks, do not show it.

**Phosphor afterglow.** On by default. A real tube's green and blue phosphors do not go fully dark within a frame: anything moving over a dark background leaves a faint, short blue-green trail (in Donkey Kong Country's intro, the Rare logo as it shrinks). Over bright areas it does not show. Turn it off in F3 with the "Phosphor afterglow" checkbox. On the CT-100 the trail is yellow and much stronger. Below it there is a slider marked as a **curiosity**: it multiplies phosphor persistence from ×0 to ×8. It is not physics (×1 is the measured data) and it is never saved: it returns to ×1 each time you open the program.

**F2** removes the TV and shows the pixels as they leave the console, for comparison.

**HDR output (experimental, untested).** Nobody has seen it work on a real HDR monitor yet: it was written without one to test on. It is off and is turned on in F3. It only acts if Windows HDR is on for the window's monitor; otherwise everything stays in SDR. With HDR, the picture's white sits at the nits you choose (200 by default) and the light the monitor gives above it is used for what a CRT did: the full grille on white too, and the beam scan (F8) without losing brightness. Screenshots, recordings and exported videos still come out in SDR. If you have an HDR monitor and try it, send registro.txt and a photo of the screen.

## Showing a window on the TV

Any window open in Windows (the browser with YouTube, a video player, another program) can be shown on the simulated TV, as if it were one more console.

1. Open the video or program and leave its window open. It can be covered by Retro Perceptual, but not minimized.
2. In **File > Show a window on the TV…** pick the window from the list.
3. Choose cable and TV as with any console. It has its own settings in F3, separate from the games.

The picture arrives like a DVD player's: 480 interlaced lines, 4:3. Only the inside of the window is taken, without the title bar; if it is not 4:3, black bars go above and below or at the sides. The magnifier, slow motion, F12 and recording all work.

* **Sound:** it still comes from the captured program, one or two frames ahead of the picture.
* **YouTube without fullscreen:** change `youtube.com/watch?v=CODE` to `youtube.com/embed/CODE` and maximize the browser window. The page shows only the player.
* **Black screen:** the browser's fullscreen video (F11) usually comes out black, because the browser sends it straight to the graphics card. Use the trick above, or turn off "Use graphics acceleration when available" in the browser. Copy-protected video (Netflix, Disney+ and the like) always comes out black.
* **Yellow border:** Windows draws a yellow border around the captured window to show it is being captured. It does not show on the TV.
* Windows 10 version 1903 or later is required. If the window is closed, the last picture stays.

## Beam slow motion

**Ctrl+M** (Ctrl+Alt+M in DOS) shows how the picture forms on the tube: the beam crosses the screen line by line, with each console's real timing, and each phosphor fades with its measured curve. It is like pointing a high-speed camera at the tube. It works on every console and on the PC monitors, except the CGA's composite TV.

While it lasts, the console advances one frame each time the beam finishes a scan, and controllers do not reach the game. There is sound only at the fastest step.

| Key | Controller | What it does |
| --- | --- | --- |
| + / − | R1 / L1 | Speed ×2 or ÷2. The fastest step ("eye") gathers a whole scan per refresh: what the eye sees, at real speed and with sound |
| Space | Cross (A) | Pause / resume |
| Left / Right | D-pad | One eighth of a line back / forward |
| Up / Down | D-pad | One whole line back / forward |
| E / D |  | Exposure ×2 or ÷2 (amplifies the light) |
| A |  | Automatic exposure (on by default) |
| G | Triangle (Y) | Show or hide what is already drawn |
| H | Square (X) | Show or hide the help box |
| Esc | Start, or center + circle (B) | Leave |

**Automatic exposure.** At very low speeds, each refresh gathers so little TV time that almost all the phosphor's light falls outside it, and the picture would come out almost black, as with a high-speed camera. Automatic exposure raises the gain so the spot and its trail show; the A key turns it off and leaves the real light.

To record slow motion, use **Record what you see** (Ctrl+Shift+F12).

## Pause and magnifier

**Pause.** **Ctrl+P** or the **Pause** key stops the game and leaves the picture on screen with the full TV simulation. **Ctrl+period** advances one frame; if the game was not paused, it pauses first. With a controller: center button + cross to pause, center button + D-pad down to advance. While paused, F3 settings can be changed and seen on the still picture.

**Magnifier.** **Ctrl+L** shows a square that follows the mouse with the picture enlarged. It does not blow up your screen's pixels: it redraws that part of the tube in more detail, as if you brought your eye up to the glass. That is why the phosphor grille shows inside the magnifier even where it does not fit in the normal picture (on fine-mask monitors, for example), along with the real shape of the beam spot. The **mouse wheel** changes the zoom: 2, 3, 4, 6, 8, 12 or 16 times (it starts at 4). In DOS the magnifier is Ctrl+Alt+L, and turning it on makes the game release the mouse so you can move the magnifier and use the wheel; one click gives it back to the game once the magnifier is off. With the magnifier on, F12 saves two files: the normal screenshot and another with just the magnifier square (its name ends in "lupa 4x", with the zoom). On DOS monitors the magnifier shows their mask: phosphor dots in triangles on the IBM and NEC sets, and stripes on the Sony Trinitron.

It is for looking closely at:

- the phosphor grille, complete on white too: the magnifier lowers its brightness so the phosphor stripes do not saturate, so it looks darker than the normal picture;
- the beam profile and the scanlines;
- color bleed and crawling dots over composite.

It works while playing, paused and in slow motion. In DOS it is Ctrl+Alt+L, with the mouse released (Ctrl+F10).

One way to explore: pause (Ctrl+P), magnifier (Ctrl+L), and move along a bright edge on a dark background.

## Recording video

There are two recorders. Both save in **Videos\\Retro Perceptual** and need **ffmpeg** to create the video.

|  | Record the game | Record what you see |
| --- | --- | --- |
| Shortcut | Ctrl+F12 (controller: center + D-pad up) | Ctrl+Shift+F12 |
| What it saves | The console's output: every frame and the sound | The screen as is, with the sound from the speakers |
| Slow motion, magnifier, pause, F8 | No | Yes |
| Video size | The one you choose when exporting, up to 4K | The window's size when it starts |
| Change the TV afterwards | Yes: export again with other settings | No |
| When the video is made | When exporting | When the recording stops |

The two do not run together: starting one stops the other.

### Recording the game and exporting

1. **Ctrl+F12** starts recording; the title shows "● RECORDING". Play. **Ctrl+F12** again to stop.
2. With the **same game open**, choose **Picture > Export recording…** and the .rpv file.
3. The size is chosen beforehand in **Picture > Exported video resolution**: window size, 1080p, 1440p or 4K (default). The TV is computed directly at that size, so the grille comes out at its real scale.
4. Exporting at 4K is slow, a few frames per second. Progress shows in the title and **Esc** cancels.

To compare settings on the same gameplay: change the TV, the cable or F2 and export again. Each video's name carries the TV, the cable and the size, so none overwrites another. Settings can be changed while paused, without playing.

A recording takes about 2 to 20 MB per second of play, depending on the console (estimated).

### Recording what you see

**Ctrl+Shift+F12** starts and stops it (in DOS, only from the **Picture** menu). It records at 60 frames per second. On-screen messages are left out of the video: while recording they show only in the title. With an NVIDIA card it encodes with NVENC without slowing the game; with other cards it uses libx264, which may not keep up in large windows. It then repeats frames to stay in sync with the sound.

This is the way to record slow motion and the magnifier. For YouTube, enlarge the video to double size with nearest neighbor.

### ffmpeg

When making a video, the program looks for ffmpeg next to the program, on the Windows PATH (winget, Chocolatey, Scoop) and in the usual places. If it finds none with the libx264 encoder, it offers to:

- **Download it now:** the "essentials" build from gyan.dev, about 110 MB. It is checked against the published SHA-256 checksum before use.
- **Open the page** to get it by hand and put ffmpeg.exe (from the bin folder) next to the program.
- **Export as PNG images** and the sound as WAV (game recording only).

It never downloads anything unless you choose to.

Videos come out as MP4, H.264 4:4:4, which loses no color resolution and keeps the grille. They play in VLC or mpv, and YouTube accepts them; the Windows player may not open them.

## Files and common problems

| What | Where |
| --- | --- |
| Games and BIOS (default) | Documents\\Retro Perceptual\\Juegos and \\BIOS |
| Saves, states, settings and registro.txt | %APPDATA%\\RetroPerceptual |
| Screenshots (F12) | Pictures\\Retro Perceptual |
| Recordings and videos | Videos\\Retro Perceptual |

**If something fails, the first step is registro.txt**, in %APPDATA%\\RetroPerceptual. It records the version, the graphics card, the core and its options, the chain's timings and every error. Send it when reporting a problem, along with the game, TV and cable you were using.

- **The screen stays black:** try F2 (raw pixels). If F2 shows the picture, the problem is in the simulation; if not, in the core or the graphics card. Either way, send registro.txt.
- **The game asks for a BIOS:** the message says which file is missing and where it goes. It must be exactly that file, from the game's region.
- **The controller does not respond:** check in F6 whether it is detected. If not, unplug it and plug it back in with the program open.
- **It runs slow or stutters:** F4 shows the game's speed, the graphics card's time and sound dropouts. The beam scan (F8) needs a 120 Hz or faster screen at a fixed refresh rate, and very steady pacing. If the monitor uses G-SYNC, FreeSync or Windows dynamic refresh rate, the scan loses refreshes: set a fixed refresh rate (in the NVIDIA or AMD panel, or in Settings › Display › Advanced display). If it still flickers, turn it off. It works best on 2D consoles (NES, Super Nintendo, Mega Drive, PC Engine), which emulate each frame in 1 to 2 ms. On 3D ones (PlayStation, Nintendo 64, PlayStation 2, GameCube) emulation takes longer and varies from frame to frame (PlayStation with Doom, 5 to 6 ms), and the PlayStation 2 and GameCube also draw with the same graphics card that has to deliver every refresh: more refreshes are lost and flashes show (in testing, about 10 every 10 seconds on PlayStation, against 0 to 2 on Super Nintendo). On 3D it is best left off. **F8 with its own clock (test, since 1.0.0-beta.6):** in F3's advanced view. The beam keeps its own clock instead of counting refreshes: the game runs at its exact speed, it also works on 144 or 165 Hz monitors, and a lost refresh no longer repeats a band. If you try it, tell us whether you see more or fewer flashes than without it.
- **The picture looks too dark or too bright:** adjust brightness and contrast with Ctrl+arrows. Your monitor is not a CRT and every screen responds differently.
- **The video is not created:** check the "… ffmpeg.txt" file left next to the recording. You need an ffmpeg with libx264, such as the one from gyan.dev.
