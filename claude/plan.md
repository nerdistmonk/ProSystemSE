# Master Design Plan

## Project Description

## System Requirements

## How it fits together

## Resume here

- In progress on the `dev` branch: rework of frame timing and sound (`SDL/Main.cpp`, `SDL/Audio.cpp`).
- `master` is the working fallback. Rebuild the non-core code one piece at a time: timing and sound, then region switching, then menus, input and settings.
- GCC 16 Lite can be found on the MonkDevKit repo.

## Milestones

## Testing

## Open Items (Bugs/Decisions go here)

### Confirmed bugs
- Forced PAL/NTSC (menu or `-r`) changes only the frame rate. `region_type` is never set, so scanlines, picture area and palette don't change, and a reset undoes the rate.
- The menu says "Reset (R)" but the R key does nothing.
- `maria_StoreLineRAM` can loop forever (`Core/Maria.cpp`). Only triggered with contrived memory, not seen in any game.

### On `dev`, waiting for the user's ears (move to `completed.md` once confirmed)
- Audio now takes the whole frame (524 samples NTSC, 624 PAL) instead of always 524, and nudges playback speed instead of repeating frames.
- Frame pacing counts from the previous deadline, so lateness no longer accumulates.
- Measured with a simulated 60 Hz display over 15 s: PAL repeated frames 158 to 2, NTSC 10 to 3; frame rate 59.6 to 60.0.

### Also
- A file that fails to load closes the running game with no message.
- Older sweep items (`$HOME`, `XDG_CONFIG_HOME`, `-s` validation, file dialog race, save state during BIOS boot, unimplemented hardware) are in `todo.txt` and were not re-checked.

### Warnings and analyzer
- 30 warnings at -O0, 55 at -O2 with the required flags:
  - 22 `-Wmissing-field-initializers` (`Core/Archive.cpp`)
  - 4 `-Wunused-parameter` (`SDL/Main.cpp`, `SDL/xbrz.cpp`)
  - 1 `-Wunused-function` (`Core/Database.cpp`), 1 `-Wunused-variable` (`Core/ProSystem.cpp`)
  - 2 analyzer leak reports at -O0, 27 at -O2. They appear to be exception-path false alarms (every normal path closes the file; LeakSanitizer found nothing).
- Extra flags add 39 `-Wconversion` and 20 `-Wold-style-cast`; no format or null-dereference warnings.

## How to work on it

- GUI testing is typically required during development so xorg and wayland (sway) should be available, pipewire is the preferred sound system.
- Ensure background tasks are closed cleanly after serving their purpose rather than being left in a hung state to ensure sandbox stability.
- Projects must build free of warnings using (-Wall -Wextra -Wshadow -Wduplicated-cond -Wduplicated-branches -Wlogical-op -fanalyzer, ASan/UBSan and undefined behavior checks/fuzzing), this includes vendored code.
- Extra warning checks are handled on a case by case basis due to noise (-Wformat=2 -Wnull-dereference -Wold-style-cast -Wuseless-cast -Wconversion, memory leak checks)
- Projects should be built with -00 at first and then ultimately -02 since it reveals more warnings, we also release using -02.
