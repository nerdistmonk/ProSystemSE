# Manifest for completed work on ProSystem 3.6+

## Damaged and oversized files (`0b4ca47`, on master)
- ROMs over 512K with a partial last bank no longer read past the end of memory.
- Damaged zips are refused (CRC checked) for ROMs, BIOS and save states.
- Folders and files over 4 MiB are refused.

## Audio and frame pacing rework (`892257b`, on dev)
- Audio takes the whole frame (524 samples NTSC, 624 PAL) instead of always 524, and nudges playback speed instead of repeating frames.
- Frame pacing counts from the previous deadline, so lateness no longer accumulates.
- Measured with a simulated 60 Hz display over 15 s: PAL repeated frames 158 to 2, NTSC 10 to 3; frame rate 59.6 to 60.0.
- Confirmed by ear.

## Region switching (`0c33df9`, on dev)
- Forced PAL/NTSC (menu or `-r`) switches the whole region (scanlines, picture area, palette, sound) and restarts a running game. Before, only the frame rate changed, which shifted the sound pitch.
- Forced PAL with the NTSC BIOS: the BIOS refuses, so the game boots without the Atari screen.
- Confirmed by the user.

## Save slots, controls screen and settings (`19b03a6`, `df3fe10`, `00a83bd`, on dev)
- Save states are per game, in `~/.config/prosystem/saves/`, named after the ROM file. All games used to share `slot_N.sav` in the launch folder; those old files still load if a game has no new save.
- Controls > Configure is one screen with Player 1, Player 2 and Hotkeys tabs, each with keyboard and gamepad columns. It replaces the four step-through prompts. Assigning a key or button already in use moves it. R now restarts the game.
- Region, aspect, fullscreen, xBRZ, sample rate, volume and mute are remembered in `prosystem.ini`. Command-line flags apply to one run only. Save slot and difficulty switches are not remembered.
- The Open dialog now lists `.zip` files.
- Confirmed by the user.

## Warning cleanup (on dev)
- Zero warnings at -O0 and -O2 with the required flags (was 30 and 55).
- Files and temporary ROM data now close and free themselves (`Core/File.h`).
- All `.a78` games, raw and zipped, gave identical output before and after, save/load included. Fuzzed loaders ran clean with leak detection.

## Display list freeze and stale cartridge settings (on dev)
- A damaged display list can no longer freeze the emulator: capped at 1024 entries per line (real games reach 137).
- A headerless ROM not in the database no longer inherits the previous game's type, POKEY, controllers or region.
- All `.a78` games gave identical output before and after.

## Save states keep the sound (on dev)
- States now include the TIA and POKEY settings. In a test across all games, sound differed after loading in 130 of 133 games with sound playing; now 4.
- Older saves still load. Older builds can't load new saves.

## First sanitizer and analyzer sweep
- All 176 `.a78` games ran under ASan/UBSan with no BIOS and with the U and E BIOSes, save/load included, with no errors.
- Remaining findings are listed in `plan.md`.

