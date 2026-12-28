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
# Version 3.5 - November 17th, 2026

![image](shot.png)

# Default Controls for gamepads (You can remap them in the menu)

**D-Pad: Joystick Direction**

**A Button (South): Button 1 (Fire)**

**X Button (West): Button 2**

**Start Button: Console Reset**

**Back Button: Console Select**

# Default Controls for Keyboard (You can remap them in the menu)

Remap keys and gamepad buttons under Controls > Configure.

**R: Restart Game**

**P: Pause**

**F11 / Alt+Enter: Toggle Borderless Fullscreen**

**O / F2: Open Native File Chooser**

**F1: Quick Save State**

**F5: Quick Load State**

**F9: Cycle Save Slot (1–9)**

**F12: Screenshot**

Save states are kept per game in `~/.config/prosystem/saves/`.

**Q / E / WASD: P1 Action / Joystick**

**N / M / Arrow Keys: P2 Action / Joystick**

**Z / X: Console Reset / Select**

# Commandline switches

```
-f = fullscreen
-r = set region (pal or ntsc)
-s = set samplerate (11025,22050,44100,48000)
-x = enable xbrz 2x filtering
```

Video, audio and region settings are remembered between runs. Switches apply to that run only.
# Build Instructions:

```
mkdir build && cd build
cmake .. && make
```
**(Requires cmake/gcc/SDL3/zlib/minizip)**

