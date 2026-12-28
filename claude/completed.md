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

## First sanitizer and analyzer sweep
- All 176 `.a78` games ran under ASan/UBSan with no BIOS and with the U and E BIOSes, save/load included, with no errors.
- Remaining findings are listed in `plan.md`.

