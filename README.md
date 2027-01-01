# ViceCut

**Version 0.6.2 beta**. [Download](../../releases). [Watch the video](https://youtu.be/05ISENOLfZY)

[![Watch the ViceCut video on YouTube](docs/video.jpg)](https://youtu.be/05ISENOLfZY)

ViceCut is a film editor that runs inside GTA VI. Record a scene while you play, then change everything afterwards: cameras, weather, time of day, lights, effects, speed and music. When it looks right, export it as a video.

> **ViceCut is still in beta.** Expect bugs, and the game can crash. Back up your save before you install it.

![The ViceCut editor](docs/editor.jpg)

## What you can do

- Record a scene with its characters, faces, vehicles, damage and sound, then replay it from any angle
- Place as many cameras as you like, with smooth moves, focus and background blur
- Change the weather and the time after recording: snow, thunderstorm, hurricane, sunset...
- Turn on headlights and neons, and add studio lights
- Add 61 effects: smoke, fire, sparks, explosions, water...
- Apply the photo mode filters
- Slow down or speed up a shot with speed curves
- Import your music and snap your cuts to the bass, which ViceCut detects for you
- Play over an existing scene to add another character or another car
- Export in up to 4K at 144 fps, in landscape, ultrawide (21:9, 32:9) or vertical (TikTok, Shorts), with real motion blur
- Spawn and customise vehicles from the F11 menu

The interface is available in English, French, Spanish, German, Italian and Brazilian Portuguese. You use it with mouse and keyboard, and the menu also opens from a controller.

| | |
|---|---|
| ![Weather](docs/weather.jpg) | ![Cameras](docs/cameras.jpg) |
| ![Effects](docs/vfx.jpg) | ![Speed curve](docs/speed.jpg) |
| ![Photo mode filters](docs/filters.jpg) | ![Export settings](docs/export.jpg) |

The same shot, exported without and with motion blur:

![Motion blur off and on](docs/motion-blur.jpg)

## Live and replay

On the left, the live game while recording. On the right, ViceCut replaying the same moment.

![Lips, live and replay](docs/0.6.0/1-lips.jpg)

| | |
|---|---|
| ![Hair, live and replay](docs/0.6.0/2-hair.jpg) | ![Door, live and replay](docs/0.6.0/3-door.jpg) |
| ![Bush, live and replay](docs/0.6.0/4-bush.jpg) | ![Explosion, live and replay](docs/0.6.0/5-blast.jpg) |

What ViceCut replays today, and what is still missing:

![Done and missing](docs/0.6.2/done-and-missing.png)

## Shots made with ViceCut

![An explosion in slow motion](docs/shot-explosion.jpg)

| | |
|---|---|
| ![Snow in Vice City](docs/shot-snow.jpg) | ![A night drive with neons](docs/shot-night.jpg) |

## Keys

- F12, or R1 + D-pad left on a controller: ViceCut menu
- F11, or L1 + R1 + D-pad left: vehicles

## Requirements

- A legal copy of GTA VI, Xbox Series version 1.0.2.1
- The tequila launcher. ViceCut has only been tested with tequila (1.0.0 and 1.1.0): I don't know if it works with any other launcher
- Windows 11, or Windows 10 with Microsoft's "WebView2 Runtime"
- ViceHook 0.28.1, already included in the zip

## Installation

Download `ViceCut-0.6.2-beta.zip` from the [releases](../../releases) page.

1. Back up your save, then close the game.
2. Open the tequila folder (the one that holds tequila.exe), then its "mods" folder. Create it if it is missing.
3. Extract everything from the zip into "mods".
   If Windows offers to replace ViceHook.dll, keep yours if it is newer than 0.28.1.
4. Check that you have:
   - `mods\ViceHook.dll`
   - `mods\vicecut.dll`
   - `mods\vicecut\coeur.dll`
5. Start the game and load in.
6. Press F12: the ViceCut menu opens. To change the language: F12, then Language.

**Update**: close the game and extract the new zip over the old one. Your clips and projects stay.

**Uninstall**: delete mods\vicecut.dll and the mods\vicecut folder. Careful, it also holds your clips and projects.

**Nothing opens?** Check that the files are directly in "mods", not in a "ViceCut-0.6.2-beta" subfolder. Then check that your antivirus has not blocked a .dll.

## Good to know

- Single player only
- The .dll files are not signed, so an antivirus may block them
- The heavier the export (4K, 144 fps, motion blur), the longer it takes

## Disclaimer

ViceCut is free and provided as is, without any warranty. You use it at your own risk: I am not responsible for anything, including crashes, lost saves, damage or account sanctions. The zip contains neither the game nor any way to get it. ViceCut is not made or endorsed by Rockstar Games or Take-Two.

## Source code

The full source is in this repository: `core/` (C++, runs in the game), `ui/` (HTML, CSS and JavaScript interface), `host/` (C#, shows the interface over the game), `video/` (C++, video encoder) and `tests/`. It can be ahead of the latest release.

To build it, run `build.ps1` on Windows with Visual Studio 2026 (C++ and .NET desktop). The result goes to `build/`. To also install it, run `build.ps1 -Installer -Vers <your tequila mods folder>`. Comments and identifiers in the code are in French.

The code is there to be read, not reused: see the [licence](LICENSE).

## Found a bug?

Open an issue, with your tequila version, what you were doing, and the file `mods\vicecut\journal.txt`.

## Credits

ViceHook 0.28.1, © 2026 Ethan Aldrich, MIT licence: https://github.com/0x000NULL/vicehook

NativeDB data: CC BY 4.0. Font: Outfit, SIL Open Font License. Third-party licences are in `licenses/`.

`ui/models.txt` and `ui/parts.txt` were made with data from ViceHook, under the same MIT licence.

Ultrawide export formats (21:9, 32:9): [ivan-n-d](https://github.com/ivan-n-d).

ViceCut itself: © 2026 TeyDew, all rights reserved. See [LICENSE](LICENSE).
