# Master Design Plan

## Project Description

## System Requirements

## How it fits together

## Resume here

- On the `dev` branch: frame timing and sound are reworked and confirmed. Region switching is done and confirmed. Menus, input and settings are next.
- `master` is the working fallback. Rebuild the non-core code one piece at a time: timing and sound, then region switching, then menus, input and settings.
- GCC 16 Lite can be found on the MonkDevKit repo.

## Milestones

## Testing

## Open Items (Bugs/Decisions go here)

### Explained, leaving as is
- Forced PAL, Pac-Man Collection Ultimate: noise band at the bottom. The game's display list covers only the 243 NTSC lines, so past that Maria reads ordinary memory as display data. Real hardware reads it the same way.

### On `dev`, waiting for the user to test (move to `completed.md` once confirmed)
- Save states are per game, in `~/.config/prosystem/saves/`, named after the ROM file. All games used to share `slot_N.sav` in the launch folder; those old files still load if a game has no new save.
- Controls > Configure is one screen with Player 1, Player 2 and Hotkeys tabs, each with keyboard and gamepad columns. It replaces the four step-through prompts. Assigning a key or button already in use moves it. R now restarts the game.
- Region, aspect, fullscreen, xBRZ, sample rate, volume and mute are remembered in `prosystem.ini`. Command-line flags apply to one run only. Save slot and difficulty switches are not remembered.
- The Open dialog now lists `.zip` files.

### Confirmed bugs
- `maria_StoreLineRAM` can loop forever (`Core/Maria.cpp`). Only triggered with contrived memory, not seen in any game.

### Suspected (from reading the code, not yet run)
- `cartridge_region` is not cleared between games, so a headerless game not in the database may inherit the previous game's region.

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
