# Master Design Plan

## Project Description

## System Requirements

## How it fits together

## Resume here

- No task is in progress. Ask the user which item to take next.
- The toolchain can be found on the MonkDevKit repo.
- ArLeeTermy/Applebridge contain features to aid you in working in the emulated mac environment.

## Milestones

## Testing

## Open Items (Bugs/Decisions go here)

## How to work on it

- Projects built with Retro68 are to be built with FPU support by using (-m68020 -m68881) on both the compiler and linker.
- Never kill the mac emulator because it will corrupt the disk image, shutdown inside of MacOS properly.
- The Basilisk68k emulator's CPU speed governor is completely accurate to the real machines and is byte for byte accurate on the CPU/FPU level because projects are intended to run on real mac hardware as well as the emulator itself.
- GUI testing is typically required during development so xorg and wayland (sway) should be available, pipewire is the preferred sound system.
- Ensure background tasks are closed cleanly after serving their purpose rather than being left in a hung state to ensure sandbox stability.
- Projects must build free of warnings using (-Wall -Wextra -Wshadow -Wduplicated-cond -Wduplicated-branches -Wlogical-op -fanalyzer, ASan/UBSan and undefined behavior checks/fuzzing), this includes vendored code.
- Extra warning checks are handled on a case by case basis due to noise (-Wformat=2 -Wnull-dereference -Wold-style-cast -Wuseless-cast -Wconversion, memory leak checks)
- Projects should be built with -00 at first and then ultimately -02 since it reveals more warnings, we also release using -02.
- 68k projects have to handle running out of memory with grace, likewise they need to warn users without an FPU why it can't run on their machine.