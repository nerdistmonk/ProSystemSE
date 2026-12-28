```text
// ----------------------------------------------------------------------------
//   ___  ___  ___  ___       ___  ____  ___  _  _
//  /__/ /__/ /  / /__  /__/ /__    /   /_   / |/ /
// /    / \  /__/ ___/ ___/ ___/   /   /__  /    /  emulator
//
// ----------------------------------------------------------------------------
// Originally designed by Greg Stanton.
// Ported to GNU/Linux by R.Shaklfrd (nerdistmonk), Gemini and Claude.
// 
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
```
# Version 3.6 - December 28th, 2026

![image](shot.png)

An Atari 7800 emulator for 64-bit GNU/Linux, built on Greg Stanton's ProSystem with an SDL3 interface. See [credits.md](credits.md).

# Getting started

Run `prosystem`, then press **O** or **F2** to open a game (`.a78`, `.bin` or `.zip`). You can also give it on the command line:

```
prosystem [options] [rom_path]
```

The five most recent games are listed in the **File** menu. A file that can't be loaded shows a message and leaves the current game running. The emulator pauses when its window loses focus.

# Controls

## Player 1 and player 2

| Action | P1 keyboard | P2 keyboard | Gamepad |
|---|---|---|---|
| Joystick | W A S D | Arrow keys | D-pad or left stick |
| Button 1 | E | N | A (South) |
| Button 2 | Q | M | X (West) |

The first gamepad is player 1, the second is player 2.

## Hotkeys

| Action | Key | Gamepad 1 |
|---|---|---|
| Console Reset | Z | Start |
| Console Select | X | Back |
| Restart game | R | |
| Pause | P | |
| Open game | O (or F2) | |
| Quick save | F1 | |
| Quick load | F5 | |
| Next save slot (1–9) | F9 | |
| Fullscreen | F11 (or Alt+Enter) | |
| Screenshot | F12 | |

## Changing controls

Open **Controls > Configure**. There are tabs for Player 1, Player 2 and Hotkeys.

- Click a box, then press the new key or gamepad button.
- Right-click a box to clear it.
- **Esc** cancels. **Defaults** resets the current tab.
- Assigning a key or button that is already in use moves it.

The menu bar is hidden in fullscreen. Press **F11** to get back to it.

# Menus

- **File:** open and close games, quick save and load, save slot, recent games.
- **Emulation:** restart, pause, region (Auto, NTSC, PAL) and the difficulty switches. Changing region restarts the game.
- **Video:** 4:3 or stretched, fullscreen, screenshot, 2x filter (xBRZ).
- **Audio:** mute, sample rate, volume (100% or 50%).

# Save states

Each game has its own nine slots in `~/.config/prosystem/saves/`, named after the ROM file, so renaming a ROM hides its saves. Saving is refused while the BIOS start-up screen is showing.

Version 3.6 loads saves from older versions, but older versions can't load 3.6 saves. An old `slot_N.sav` is still found if you start the emulator from the folder that holds it.

# Settings and files

Region, aspect, fullscreen, filter, sample rate, volume and mute are remembered. Settings are kept in `~/.config/prosystem/`.

- **BIOS (optional):** name it `7800.rom` or `bios.rom` and put it in `~/.config/prosystem/` or beside the program. Unsigned (homebrew) games start without it. With an NTSC BIOS, games forced to PAL also skip it.
- **ProSystem.dat:** the game database, kept beside the program. A copy in `~/.config/prosystem/` takes priority.
- **gamecontrollerdb.txt:** extra gamepad mappings, found the same way.
- **Screenshots** are saved in the folder the emulator was started from.

# Command line switches

```
-f, --fullscreen           start in fullscreen
-r, --region <ntsc|pal>    force NTSC (60Hz) or PAL (50Hz)
-s, --samplerate <rate>    11025, 22050, 44100 or 48000
-x, --xbrz                 enable the 2x filter
    --no-xbrz              disable the 2x filter
-h, --help                 show help
```

Switches apply to that run only.

# Build instructions

Requires GCC, CMake, pkg-config, SDL3, zlib and minizip.

```
mkdir build && cd build
cmake .. && make
```

# Not emulated

Atari 2600 games, YM2151, Banksets, BupChip music and POKEY timers. Details are in [claude/unimplemented.md](claude/unimplemented.md).

# License

GNU General Public License, version 2 or later. See [License.txt](License.txt).

