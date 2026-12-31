<p align="center"><img src="docs/banner.jpg" alt="Spec Ops: The Line Recompiled, native PC port" width="100%"></p>

<h1 align="center">Spec Ops: The Line Recompiled</h1>

<p align="center">A native Windows port of <b>Spec Ops: The Line</b> (Xbox 360), built from your own disc.</p>

<p align="center">
  <a href="https://github.com/zonehammer/SpecOpsTheLine-Recomp/releases/latest"><img src="https://img.shields.io/github/v/release/zonehammer/SpecOpsTheLine-Recomp?label=release&color=b3121d" alt="Latest release"></a>
  <a href="https://github.com/zonehammer/SpecOpsTheLine-Recomp/actions/workflows/windows.yml"><img src="https://img.shields.io/github/actions/workflow/status/zonehammer/SpecOpsTheLine-Recomp/windows.yml?branch=main&label=build" alt="Build status"></a>
  <img src="https://img.shields.io/badge/Windows-10%20%7C%2011-3c3c40" alt="Windows 10 and 11">
  <a href="LICENSE"><img src="https://img.shields.io/badge/licence-MIT-8a929c" alt="MIT licence"></a>
</p>

<p align="center">
  <a href="https://github.com/zonehammer/SpecOpsTheLine-Recomp/releases/latest"><b>Download</b></a> ·
  <a href="#screenshots">Screenshots</a> ·
  <a href="#features">Features</a> ·
  <a href="#installing-windows-1011-64-bit">Installing</a> ·
  <a href="https://github.com/zonehammer/SpecOpsTheLine-Recomp/issues">Report a problem</a>
</p>

<p align="center">
  <a href="https://ko-fi.com/zonehammer"><img src="docs/ko-fi.svg" alt="Brought back a favourite? These ports are free. If you're having fun, buy me a coffee and help fuel the next one: ko-fi.com/zonehammer" width="100%"></a>
</p>

> [!IMPORTANT]
> **This repository contains no game data.** You need your own copy of Spec Ops: The Line
> for Xbox 360. Setup extracts your disc and builds the game on your PC.

## Screenshots

The launcher:

| | |
|:---:|:---:|
| <img src="docs/screenshots/launcher-general.jpg" alt="Launcher, General page"> | <img src="docs/screenshots/launcher-display.jpg" alt="Launcher, Display page"> |
| <img src="docs/screenshots/launcher-graphics.jpg" alt="Launcher, Graphics page"> | <img src="docs/screenshots/launcher-effects.jpg" alt="Launcher, Effects page"> |

The F1 menu over the running game, and the game itself:

| | |
|:---:|:---:|
| <img src="docs/screenshots/f1-menu.jpg" alt="The F1 menu over the game"> | <img src="docs/screenshots/gameplay.jpg" alt="In the desert outside Dubai"> |
| <img src="docs/screenshots/prompts.jpg" alt="Keyboard prompts in the game's own style"> | <img src="docs/screenshots/f1-effects.jpg" alt="The F1 menu, Effects page"> |

At 21:9:

<img src="docs/screenshots/ultrawide.jpg" alt="The game at 21:9">

## Features

| | |
|---|---|
| **Frame rate** | 60 by default; 30 (the game's own), 40, 120 and up to your monitor's rate, at the right game speed |
| **Resolution** | 720p, 1440p or 4K |
| **Ultrawide** | 21:9 and 32:9 with a wider view and nothing stretched, fitted to your screen or window, or chosen by hand (with bars on a 16:9 screen). The HUD and menus keep their shape in the middle. Story scenes are wide too, or stay 16:9 if you prefer |
| **Field of view** | 60 to 110 degrees (the game's own is 70), changes straight away; story scenes keep their framing. How much you see while aiming has a slider of its own |
| **V-Sync and pacing** | Each frame is shown for the same number of screen refreshes when the frame rate divides evenly into your monitor's |
| **Handheld preset** | One button: 720p with upscaling at an even 40 FPS |
| **Mouse aim** | The mouse turns the view directly, 1:1, not through a pretend stick; play with WASD or your own key bindings |
| **Button prompts** | A B X Y, PlayStation or keyboard / mouse, drawn in the style of the game's own; they follow what you are using, or you pick |
| **Game effects** | Strength of the game's glow, motion blur, distance blur, colour effects and camera shake, from none to as designed |
| **Picture** | FXAA and SMAA, AMD FSR and CAS, NVIDIA NIS, 16x texture filtering, brightness, contrast, gamma, colour and screen filters |
| **Controls** | Controllers with adjustable stick dead zones, vibration, and a controller test |
| **Cheats** | God mode for you and for your squad, one-hit kills, endless ammo and all chapters unlocked, all off unless you turn them on |
| **Launcher and F1 menu** | In the style of the game's own menus; both work with a controller (Back + Start opens the F1 menu) |
| **Saves** | Backed up when you start the game |
| **Languages** | English, German and Italian (what the disc has) |

## Status

**Version 0.1.1.** The whole campaign has been played through from start to finish, and the story runs at the same speed
at 30, 60 and 120 FPS. Please [report](https://github.com/zonehammer/SpecOpsTheLine-Recomp/issues) what you find.

Known: in the burning room on the bridge (chapter 14), big flames appear suddenly as you walk through. It isn't clear yet
whether the original does that too.

Not tested yet: a real ultrawide monitor, 32:9, DLC, handheld PCs and Linux. Online play isn't supported.

Only the European disc with English, German and Italian is supported (title ID 54540843, media ID 26721823).

## What's new in 0.1.1

- Fixed a crash after a long session (about an hour and a half)
- Fixed scrambled squares on floors and walls that stayed until a reload
- Fixed a grid of dots around sparks and flames at 1440p and 4K: the glow is smooth now
- F1, Effects has a test switch, "Test: hide flares behind things", for lights that shine through walls. It is off by
  default and isn't saved

## Installing (Windows 10/11, 64-bit)

You need your own Spec Ops: The Line disc image, or the folder of an already extracted disc, and about 12 GB of free space
(the extracted disc takes 6 GB of it), besides the disc image itself.

1. Download **SOTLSetup.exe** from the
   [latest release](https://github.com/zonehammer/SpecOpsTheLine-Recomp/releases/latest).
2. Run it, choose your disc image (or extracted folder) and a folder to install to, and press
   **Install**. It downloads the build tools it needs (Git, CMake, Ninja, Clang, Python),
   gets this source code, extracts your disc and builds the game on your PC. The first build
   takes a while (10-30 minutes).
3. Start **Spec Ops: The Line Recompiled** from the desktop shortcut: the launcher has the settings,
   then press **Play**. In game, F1 (or Back + Start on a controller) opens the settings overlay.

### Updating

The launcher's **Check for updates** / **Update now** gets and builds new releases; your
saves and settings stay.

## Building by hand

1. Install [Python 3](https://www.python.org/downloads/) (tick "Add python.exe to PATH"),
   [Git for Windows](https://git-scm.com), CMake and Ninja (`pip install cmake ninja`) and
   the latest **llvm-mingw** release (`llvm-mingw-<date>-ucrt-x86_64.zip` from
   [github.com/mstorsjo/llvm-mingw/releases](https://github.com/mstorsjo/llvm-mingw/releases)),
   unzipped with its `bin` folder on your `PATH`.
2. Build:

   ```bat
   git clone --recursive https://github.com/zonehammer/SpecOpsTheLine-Recomp.git
   cd SpecOpsTheLine-Recomp
   python tools\build.py --iso "D:\path\to\SpecOpsTheLine.iso"
   ```

   This extracts the disc into `game\extracted`, recompiles `default.xex` into
   `generated\ppc` and builds everything.
3. Run `build\runtime\SOTLLauncher.exe` (settings, then Play) or
   `build\runtime\SOTLRecomp.exe`. Problems: include `sotl.log` (next to the exe).

## How it works

The game is made native by **static recompilation**: its PowerPC code is translated to C++ and compiled
for x64, then run on a small runtime that plays the part of the console.

1. `tools/prepare_game.py` extracts the disc into `game/extracted/`.
2. A patched XenonRecomp translates `default.xex` into C++ files in `generated/ppc/`,
   guided by `config/SOTL_config.toml` and `config/SOTL_switch_tables.toml`.
3. `runtime/` provides what the console did: guest memory, threads and synchronisation,
   files, input, achievements and the kernel/XAM functions.
4. The GPU commands the game submits run through Xenia's command processor and shader
   translator; the game's own sound mix is played with XAudio2.

## Credits

- **Jeffers** on Discord: the artwork and icons.
- [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) (hedge-dev): the recompiler.
- [Xenia Canary](https://github.com/xenia-canary/xenia-canary): the resolve readback /
  downscale and the reference for host occlusion queries.
- [FNC Reborn](https://github.com/whompay/FNCReborn): fixes carried over from Fight Night
  (vector multiply-add rounding, EDRAM ranges).
- [Xenia](https://github.com/xenia-project/xenia): GPU and audio emulation, and the
  reference for the console's behaviour.
- [SDL2](https://www.libsdl.org/), [Dear ImGui](https://github.com/ocornut/imgui),
  [FFmpeg](https://ffmpeg.org/), [NVIDIA Image Scaling](https://github.com/NVIDIAGameWorks/NVIDIAImageScaling).

It is built on the runtime, launcher and tools of the earlier recomps:
[Dead to Rights: Retribution](https://github.com/zonehammer/DeadToRightsR-Recomp),
[Afro Samurai](https://github.com/zonehammer/AfroSamurai-Recomp),
[Blades of Time](https://github.com/zonehammer/BladesOfTime-Recomp),
[Viking: Battle for Asgard](https://github.com/zonehammer/VickingsBFA-Recomp),
[Quantum Theory](https://github.com/zonehammer/QuantumTheory-Recomp),
[Dynasty Warriors: Gundam 3](https://github.com/zonehammer/DWGundam3-Recomp),
[Lost Planet 2](https://github.com/zonehammer/LostPlanet2-Recomp),
[Stranglehold](https://github.com/zonehammer/Stranglehold-recomp),
[Fracture](https://github.com/zonehammer/Fracture-recomp),
[Dark Sector](https://github.com/zonehammer/darksector-recomp),
[Fight Night Champion](https://github.com/zonehammer/fightnight-recomp),
[Conan](https://github.com/zonehammer/conan-recomp) and
[WET](https://github.com/zonehammer/wet-recomp).

## Legal

The project's own code is released under the [MIT licence](LICENSE); the third-party projects keep their own
licences. It contains no game code or assets, and the icon, launcher background and banner aren't taken from the
game's files (see Credits); the screenshots show the running game. It is intended for people who own a legitimate copy of Spec Ops: The Line. It is not
affiliated with or endorsed by the game's developer or publisher. Spec Ops: The Line is a trademark of its
respective owner.
