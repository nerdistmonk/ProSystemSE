# Manifest for completed work on ProSystem 3.6+

## Damaged and oversized files (`0b4ca47`, on master)
- ROMs over 512K with a partial last bank no longer read past the end of memory.
- Damaged zips are refused (CRC checked) for ROMs, BIOS and save states.
- Folders and files over 4 MiB are refused.

## First sanitizer and analyzer sweep
- All 176 `.a78` games ran under ASan/UBSan with no BIOS and with the U and E BIOSes, save/load included, with no errors.
- Remaining findings are listed in `plan.md`.

